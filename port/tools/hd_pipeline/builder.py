"""End-to-end HD asset pack builder with retail export, SHA-256 caching, and atomic publish."""

from __future__ import annotations

import fnmatch
import hashlib
import json
import os
import shutil
import subprocess
import tempfile
import time
from dataclasses import dataclass
from pathlib import Path
from typing import Any

import numpy as np
from PIL import Image

from . import CACHE_VERSION_2D, CACHE_VERSION_TEX, CACHE_VERSION_VIDEO
from .atlas_scanner import analyze_all_pages, load_tex_catalog, resolve_ci
from .image_ops import (
    BeveledGlyphCompositor,
    compose_tfx_page_indices,
    fit_shd_lut,
    load_col_palette,
    process_2d_sprite,
    process_tex_page,
    process_video_frame,
)
from .models import (
    DEFAULT_MODEL_2D,
    DEFAULT_MODEL_3D,
    LanczosTestUpscaler,
    SpandrelTorchUpscaler,
    UpscaleBackend,
    default_models_dir,
    ensure_model_weights,
)
from .qa import run_qa


@dataclass
class BuildOptions:
    repo_root: Path
    assets_dir: Path
    out_dir: Path
    pack_id: str = "ignition_hd"
    pack_name: str = "Ignition HD Remaster (4x)"
    categories: tuple[str, ...] = ("ui", "hud", "loading", "textures", "video")
    only_patterns: tuple[str, ...] = ()
    backend: str = "spandrel"  # "spandrel" | "lanczos"
    device: str = "auto"
    model_2d: str = DEFAULT_MODEL_2D
    model_3d: str = DEFAULT_MODEL_3D
    model_video: str | None = None
    models_dir: Path | None = None
    cache_dir: Path | None = None
    qa_dir: Path | None = None
    tools_bin: Path | None = None
    dedither_2d: float = 0.40
    dedither_3d: float = 0.45
    dedither_video: float = 0.30
    temporal_weight: float = 0.25
    motion_thresh: float = 18.0
    color_match: float = 0.65
    pad: int = 12
    overwrite: bool = False
    use_cache: bool = True
    tile_size: int = 256
    tile_overlap: int = 16
    tfx_dir: Path | None = None
    include_tfx: bool = True


def _discover_tfx_root(explicit: Path | None, assets_dir: Path, repo_root: Path) -> Path | None:
    def _is_valid_tfx_root(p: Path) -> bool:
        try:
            gen = resolve_ci(p, "GENERAL/DIVSPR.TFX")
            lvl = resolve_ci(p, "LEVELS/CANADA/CANADA.TFX")
            return gen.is_file() and lvl.is_file()
        except FileNotFoundError:
            return False

    if explicit is not None:
        if not explicit.is_dir() or not _is_valid_tfx_root(explicit):
            raise FileNotFoundError(f"Invalid --tfx-dir (missing GENERAL/ or LEVELS/ .TFX files): {explicit}")
        return explicit
    for cand in (
        assets_dir / "3dfx",
        assets_dir / "3DFX",
        repo_root.parent / "3DFX",
        repo_root.parent / "3dfx",
        repo_root / "3DFX",
        repo_root / "3dfx",
    ):
        if cand.is_dir() and _is_valid_tfx_root(cand):
            return cand
    return None


def find_tools_bin(repo_root: Path, explicit: Path | None = None) -> Path:
    if explicit is not None:
        if not explicit.is_file():
            raise FileNotFoundError(f"Tools binary not found: {explicit}")
        return explicit
    for rel in ("port/build-rel/racing_dynamite_tools", "port/build-san/racing_dynamite_tools"):
        p = repo_root / rel
        if p.is_file():
            return p
    raise FileNotFoundError("Cannot find racing_dynamite_tools. Build it first or pass --tools-bin.")


def _matches_filters(asset_id: str, categories: tuple[str, ...], only_patterns: tuple[str, ...]) -> bool:
    if only_patterns:
        if not any(fnmatch.fnmatchcase(asset_id, pat) for pat in only_patterns):
            return False
    cat = asset_id.split(".", 1)[0]
    if cat == "tex":
        return "textures" in categories
    return cat in categories


def _sha256_bytes(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def _make_cache_key(payload: dict[str, Any]) -> str:
    raw = json.dumps(payload, sort_keys=True, separators=(",", ":")).encode("utf-8")
    return _sha256_bytes(raw)


def _save_rgba_png(rgba: np.ndarray, path: Path, compress_level: int = 6) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    Image.fromarray(rgba, mode="RGBA").save(path, format="PNG", compress_level=compress_level)


def _validate_output_dir(out_dir: Path, assets_dir: Path, overwrite: bool) -> None:
    out_r = out_dir.resolve()
    assets_r = assets_dir.resolve()
    if out_r == assets_r or assets_r in out_r.parents:
        raise ValueError(f"Refusing to write pack inside retail assets directory: {out_dir}")
    if out_dir.exists() or out_dir.is_symlink():
        if not overwrite:
            raise FileExistsError(f"Output directory already exists (pass --overwrite): {out_dir}")


def _publish_atomic(staging: Path, out_dir: Path, overwrite: bool) -> None:
    if out_dir.exists() or out_dir.is_symlink():
        if not overwrite:
            raise FileExistsError(f"Output directory already exists: {out_dir}")
        backup = out_dir.with_name(f".{out_dir.name}.old-{os.getpid()}")
        if backup.exists():
            shutil.rmtree(backup)
        out_dir.rename(backup)
        try:
            staging.rename(out_dir)
        except Exception:
            backup.rename(out_dir)
            raise
        shutil.rmtree(backup, ignore_errors=True)
    else:
        staging.rename(out_dir)


def _run_tool(cmd: list[str]) -> None:
    res = subprocess.run(cmd, check=False, capture_output=True, text=True)
    if res.returncode != 0:
        raise RuntimeError(
            f"Command failed ({res.returncode}): {' '.join(cmd)}\nstdout: {res.stdout}\nstderr: {res.stderr}"
        )


def build_hd_pack(opts: BuildOptions) -> dict[str, Any]:
    t0 = time.monotonic()
    _validate_output_dir(opts.out_dir, opts.assets_dir, opts.overwrite)
    tools_bin = find_tools_bin(opts.repo_root, opts.tools_bin)
    models_dir = opts.models_dir or default_models_dir(opts.repo_root)
    cache_dir = opts.cache_dir or (opts.repo_root / "build" / "hd-pack-cache")
    if opts.use_cache:
        cache_dir.mkdir(parents=True, exist_ok=True)

    want_2d = any(c in opts.categories for c in ("ui", "hud", "loading"))
    want_3d = "textures" in opts.categories
    want_video = "video" in opts.categories
    model_video = opts.model_video or opts.model_2d

    # Initialize upscaler backend(s).
    upscaler_2d: UpscaleBackend | None = None
    upscaler_3d: UpscaleBackend | None = None
    upscaler_video: UpscaleBackend | None = None
    if opts.backend == "lanczos":
        if want_2d:
            upscaler_2d = LanczosTestUpscaler(scale=4)
        if want_3d:
            upscaler_3d = LanczosTestUpscaler(scale=4)
        if want_video:
            upscaler_video = LanczosTestUpscaler(scale=4)
    elif opts.backend == "spandrel":
        if want_2d:
            w2d = ensure_model_weights(opts.model_2d, models_dir)
            upscaler_2d = SpandrelTorchUpscaler(
                w2d, device=opts.device, tile_size=opts.tile_size, tile_overlap=opts.tile_overlap
            )
        if want_3d:
            w3d = ensure_model_weights(opts.model_3d, models_dir)
            if want_2d and opts.model_3d == opts.model_2d and upscaler_2d is not None:
                upscaler_3d = upscaler_2d
            else:
                upscaler_3d = SpandrelTorchUpscaler(
                    w3d, device=opts.device, tile_size=opts.tile_size, tile_overlap=opts.tile_overlap
                )
        if want_video:
            if want_2d and model_video == opts.model_2d and upscaler_2d is not None:
                upscaler_video = upscaler_2d
            elif want_3d and model_video == opts.model_3d and upscaler_3d is not None:
                upscaler_video = upscaler_3d
            else:
                wv = ensure_model_weights(model_video, models_dir)
                upscaler_video = SpandrelTorchUpscaler(
                    wv, device=opts.device, tile_size=opts.tile_size, tile_overlap=opts.tile_overlap
                )
    else:
        raise ValueError(f"Unsupported backend: {opts.backend}")

    scratch_parent = os.environ.get("RACING_BUILD_SCRATCH")
    if scratch_parent and not Path(scratch_parent).is_dir():
        scratch_parent = None

    with tempfile.TemporaryDirectory(dir=scratch_parent, prefix="rd-hd-export-") as tmp_str:
        tmp = Path(tmp_str)
        exp_2d = tmp / "retail_2d"
        exp_tex = tmp / "retail_tex"
        exp_fonts = tmp / "retail_fonts"
        exp_media = tmp / "retail_media"

        if want_2d:
            _run_tool([str(tools_bin), "--assets", str(opts.assets_dir), "--export-assets", str(exp_2d)])
            _run_tool(
                [
                    str(tools_bin),
                    "--assets",
                    str(opts.assets_dir),
                    "--export-font-sheet",
                    str(exp_fonts),
                    "--font-scale",
                    "8",
                ]
            )
        if want_3d:
            _run_tool([str(tools_bin), "--assets", str(opts.assets_dir), "--export-textures", str(exp_tex)])
        if want_video:
            _run_tool([str(tools_bin), "--assets", str(opts.assets_dir), "--export-media", str(exp_media)])

        glyph_comp = BeveledGlyphCompositor(exp_fonts) if want_2d else None
        atlas_map = analyze_all_pages(opts.repo_root, opts.assets_dir) if want_3d else None
        data_root = opts.assets_dir / "data" if (opts.assets_dir / "data").is_dir() else opts.assets_dir

        opts.out_dir.parent.mkdir(parents=True, exist_ok=True)
        staging = Path(tempfile.mkdtemp(dir=opts.out_dir.parent, prefix=f".{opts.out_dir.name}-stage-"))
        built_2d = 0
        built_3d = 0
        built_3d_tfx = 0
        built_video_clips = 0
        built_video_frames = 0
        cache_hits = 0
        out_overrides: dict[str, Any] = {}
        out_textures: dict[str, Any] = {}
        out_video: dict[str, Any] = {}

        try:
            # 1. Process 2D UI / HUD / Loading sprites.
            if want_2d and upscaler_2d is not None:
                ref_manifest = json.loads((exp_2d / "pack.json").read_text(encoding="utf-8"))
                font_metrics_hash = _sha256_bytes((exp_fonts / "metrics.json").read_bytes())
                items = [
                    (aid, entry)
                    for aid, entry in sorted(ref_manifest.get("overrides", {}).items())
                    if _matches_filters(aid, opts.categories, opts.only_patterns)
                ]
                for idx, (aid, entry) in enumerate(items, 1):
                    rel = entry if isinstance(entry, str) else entry["path"]
                    src_path = exp_2d / rel
                    dst_path = staging / rel
                    src_bytes = src_path.read_bytes()
                    ckey = _make_cache_key(
                        {
                            "v": CACHE_VERSION_2D,
                            "kind": "2d",
                            "id": aid,
                            "src": _sha256_bytes(src_bytes),
                            "backend": upscaler_2d.cache_tag,
                            "dedither": opts.dedither_2d,
                            "color_match": opts.color_match,
                            "pad": opts.pad,
                            "font": font_metrics_hash if aid.startswith("ui.car_banner.") else "",
                        }
                    )
                    cfile = cache_dir / f"{ckey}.png"
                    if opts.use_cache and cfile.is_file():
                        dst_path.parent.mkdir(parents=True, exist_ok=True)
                        shutil.copyfile(cfile, dst_path)
                        cache_hits += 1
                    else:
                        rgba_in = np.asarray(Image.open(src_path).convert("RGBA"), dtype=np.uint8)
                        rgba_out = process_2d_sprite(
                            aid,
                            rgba_in,
                            upscaler_2d,
                            glyph_compositor=glyph_comp,
                            dedither_strength=opts.dedither_2d,
                            color_match_strength=opts.color_match,
                            pad=opts.pad,
                        )
                        _save_rgba_png(rgba_out, dst_path)
                        if opts.use_cache:
                            tmp_c = cfile.with_suffix(".tmp")
                            shutil.copyfile(dst_path, tmp_c)
                            tmp_c.replace(cfile)
                    out_entry: dict[str, Any] = {"path": rel}
                    if isinstance(entry, dict) and "logical_size" in entry:
                        out_entry["logical_size"] = entry["logical_size"]
                    out_overrides[aid] = out_entry
                    built_2d += 1
                    if idx % 16 == 0 or idx == len(items):
                        print(f"[hd-pipeline] 2D {idx}/{len(items)} ({aid})")

            # 2. Process 3D .TEX pages with atlas isolation, .SHD decoding, and optional .TFX variants.
            if want_3d and upscaler_3d is not None and atlas_map is not None:
                ref_tex_manifest = json.loads((exp_tex / "pack.json").read_text(encoding="utf-8"))
                catalog_by_id = {s.id: s for s in load_tex_catalog(opts.repo_root)}
                tex_cache: dict[str, bytes] = {}
                pal_cache: dict[str, np.ndarray] = {}
                shd_raw_cache: dict[str, bytes] = {}
                shd_fit_cache: dict[tuple[str, str], np.ndarray] = {}
                tfx_root = _discover_tfx_root(opts.tfx_dir, opts.assets_dir, opts.repo_root) if opts.include_tfx else None
                if tfx_root is not None:
                    print(f"[hd-pipeline] Using 3Dfx .TFX patch root: {tfx_root}")

                tex_items = [
                    (aid, entry)
                    for aid, entry in sorted(ref_tex_manifest.get("textures", {}).items())
                    if _matches_filters(aid, opts.categories, opts.only_patterns)
                ]
                for idx, (aid, entry) in enumerate(tex_items, 1):
                    spec = catalog_by_id[aid]
                    page_spec = atlas_map["pages"][aid]
                    rel = entry if isinstance(entry, str) else entry["path"]
                    dst_path = staging / rel

                    if spec.retail_tex not in tex_cache:
                        tex_cache[spec.retail_tex] = resolve_ci(data_root, spec.retail_tex).read_bytes()
                    if spec.retail_palette not in pal_cache:
                        pal_cache[spec.retail_palette] = load_col_palette(resolve_ci(data_root, spec.retail_palette))

                    raw_full = tex_cache[spec.retail_tex]
                    off = spec.page_index * 65536
                    raw_64k = raw_full[off : off + 65536]
                    if len(raw_64k) < 65536:
                        raw_64k = raw_64k + b"\x00" * (65536 - len(raw_64k))
                    pal_256 = pal_cache[spec.retail_palette]

                    shd_paths = sorted({str(t.get("shd_lut", "")) for t in page_spec["tiles"] if t.get("shd_lut")})
                    shd_luts: dict[str, np.ndarray] = {}
                    shd_hashes: dict[str, str] = {}
                    for sp in shd_paths:
                        if sp not in shd_raw_cache:
                            shd_raw_cache[sp] = resolve_ci(data_root, sp).read_bytes()
                        skey = (sp, spec.retail_palette)
                        if skey not in shd_fit_cache:
                            shd_fit_cache[skey] = fit_shd_lut(shd_raw_cache[sp], pal_256)
                        shd_luts[sp] = shd_fit_cache[skey]
                        shd_hashes[sp] = _sha256_bytes(shd_raw_cache[sp])

                    tiles_for_key = (
                        page_spec["tiles"]
                        if shd_hashes
                        else [{k: v for k, v in t.items() if k != "shd_lut"} for t in page_spec["tiles"]]
                    )
                    ckey_payload: dict[str, Any] = {
                        "v": CACHE_VERSION_TEX,
                        "kind": "tex",
                        "id": aid,
                        "raw": _sha256_bytes(raw_64k),
                        "pal": _sha256_bytes(pal_256.tobytes()),
                        "tiles": tiles_for_key,
                        "backend": upscaler_3d.cache_tag,
                        "dedither": opts.dedither_3d,
                        "color_match": opts.color_match,
                        "pad": opts.pad,
                    }
                    # Only include "shd" when present so all 134 non-.SHD pages keep existing cache hits.
                    if shd_hashes:
                        ckey_payload["shd"] = shd_hashes
                    ckey = _make_cache_key(ckey_payload)
                    cfile = cache_dir / f"{ckey}.png"
                    if opts.use_cache and cfile.is_file():
                        dst_path.parent.mkdir(parents=True, exist_ok=True)
                        shutil.copyfile(cfile, dst_path)
                        cache_hits += 1
                    else:
                        rgba_out = process_tex_page(
                            raw_64k,
                            pal_256,
                            page_spec,
                            upscaler_3d,
                            dedither_strength=opts.dedither_3d,
                            color_match_strength=opts.color_match,
                            pad=opts.pad,
                            shd_luts=shd_luts if shd_luts else None,
                        )
                        _save_rgba_png(rgba_out, dst_path)
                        if opts.use_cache:
                            tmp_c = cfile.with_suffix(".tmp")
                            shutil.copyfile(dst_path, tmp_c)
                            tmp_c.replace(cfile)

                    tex_entry: dict[str, Any] = {"path": rel, "mipmaps": True, "anisotropy": 8}

                    if tfx_root is not None:
                        tfx_raw = compose_tfx_page_indices(aid, spec.page_index, raw_64k, tfx_root)
                        if tfx_raw is not None:
                            tfx_rel = "textures_tfx/" + rel.removeprefix("textures/")
                            tfx_dst = staging / tfx_rel
                            tkey_payload: dict[str, Any] = {
                                "v": "1.1.0",
                                "kind": "tex_tfx",
                                "id": aid,
                                "raw": _sha256_bytes(tfx_raw),
                                "pal": _sha256_bytes(pal_256.tobytes()),
                                "tiles": page_spec["tiles"],
                                "backend": upscaler_3d.cache_tag,
                                "dedither": opts.dedither_3d,
                                "color_match": opts.color_match,
                                "pad": opts.pad,
                            }
                            pan_hashes = {k: v for k, v in shd_hashes.items() if k.endswith(".PAN")}
                            if pan_hashes:
                                tkey_payload["pan"] = pan_hashes
                            tkey = _make_cache_key(tkey_payload)
                            tcfile = cache_dir / f"{tkey}.png"
                            if opts.use_cache and tcfile.is_file():
                                tfx_dst.parent.mkdir(parents=True, exist_ok=True)
                                shutil.copyfile(tcfile, tfx_dst)
                                cache_hits += 1
                            else:
                                tfx_rgba = process_tex_page(
                                    tfx_raw,
                                    pal_256,
                                    page_spec,
                                    upscaler_3d,
                                    dedither_strength=opts.dedither_3d,
                                    color_match_strength=opts.color_match,
                                    pad=opts.pad,
                                    shd_luts=shd_luts if shd_luts else None,
                                    is_tfx_variant=True,
                                )
                                _save_rgba_png(tfx_rgba, tfx_dst)
                                if opts.use_cache:
                                    tmp_c = tcfile.with_suffix(".tmp")
                                    shutil.copyfile(tfx_dst, tmp_c)
                                    tmp_c.replace(tcfile)
                            tex_entry["tfx_path"] = tfx_rel
                            built_3d_tfx += 1

                    out_textures[aid] = tex_entry
                    built_3d += 1
                    if idx % 16 == 0 or idx == len(tex_items):
                        print(f"[hd-pipeline] 3D .TEX {idx}/{len(tex_items)} ({aid})")

            # 3. Process intro .CDP video sequences with motion-gated temporal stabilization.
            if want_video and upscaler_video is not None:
                ref_media_manifest = json.loads((exp_media / "pack.json").read_text(encoding="utf-8"))
                video_items = [
                    (aid, entry)
                    for aid, entry in sorted(ref_media_manifest.get("video", {}).items())
                    if _matches_filters(aid, opts.categories, opts.only_patterns)
                ]
                for aid, entry in video_items:
                    rel_dir = str(entry["dir"])
                    pattern = str(entry.get("pattern", "frame_{index:04d}.png"))
                    frame_count = int(entry["frame_count"])
                    fps = float(entry.get("fps", 18.0))
                    src_dir = exp_media / rel_dir
                    dst_dir = staging / rel_dir
                    dst_dir.mkdir(parents=True, exist_ok=True)

                    frames_rgb: list[np.ndarray] = []
                    frame_hashes: list[str] = []
                    for f in range(frame_count):
                        fname = pattern.replace("{index:04d}", f"{f:04d}")
                        fpath = src_dir / fname
                        raw_bytes = fpath.read_bytes()
                        frame_hashes.append(_sha256_bytes(raw_bytes))
                        frames_rgb.append(np.asarray(Image.open(fpath).convert("RGB"), dtype=np.uint8))

                    for f in range(frame_count):
                        fname = pattern.replace("{index:04d}", f"{f:04d}")
                        dst_path = dst_dir / fname
                        p_idx = max(0, f - 1)
                        n_idx = min(frame_count - 1, f + 1)
                        ckey = _make_cache_key(
                            {
                                "v": CACHE_VERSION_VIDEO,
                                "kind": "video",
                                "id": aid,
                                "frame": f,
                                "prev": frame_hashes[p_idx],
                                "curr": frame_hashes[f],
                                "next": frame_hashes[n_idx],
                                "backend": upscaler_video.cache_tag,
                                "dedither": opts.dedither_video,
                                "temporal": opts.temporal_weight,
                                "mthresh": opts.motion_thresh,
                                "color_match": opts.color_match,
                            }
                        )
                        cfile = cache_dir / f"{ckey}.png"
                        if opts.use_cache and cfile.is_file():
                            shutil.copyfile(cfile, dst_path)
                            cache_hits += 1
                        else:
                            rgba_out = process_video_frame(
                                frames_rgb[p_idx],
                                frames_rgb[f],
                                frames_rgb[n_idx],
                                upscaler_video,
                                dedither_strength=opts.dedither_video,
                                temporal_weight=opts.temporal_weight,
                                motion_thresh=opts.motion_thresh,
                                color_match_strength=opts.color_match,
                                pad=min(opts.pad, 8),
                            )
                            _save_rgba_png(rgba_out, dst_path, compress_level=4)
                            if opts.use_cache:
                                tmp_c = cfile.with_suffix(".tmp")
                                shutil.copyfile(dst_path, tmp_c)
                                tmp_c.replace(cfile)
                        built_video_frames += 1
                        if (f + 1) % 30 == 0 or (f + 1) == frame_count:
                            print(f"[hd-pipeline] video {aid} {f + 1}/{frame_count}")

                    out_video[aid] = {
                        "kind": "png_sequence",
                        "dir": rel_dir,
                        "pattern": pattern,
                        "frame_count": frame_count,
                        "fps": fps,
                    }
                    built_video_clips += 1

            manifest: dict[str, Any] = {
                "schema_version": 1,
                "id": opts.pack_id,
                "name": opts.pack_name,
                "version": "1.0.0",
                "description": "4x atlas-aware HD remaster pack generated locally from retail Ignition assets.",
            }
            if out_overrides:
                manifest["overrides"] = out_overrides
            if out_textures:
                manifest["textures"] = out_textures
            if out_video:
                manifest["video"] = out_video
            if not out_overrides and not out_textures and not out_video:
                raise RuntimeError("No assets matched the selected categories/--only filters.")

            (staging / "pack.json").write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf-8")
            _publish_atomic(staging, opts.out_dir, opts.overwrite)
        except Exception:
            shutil.rmtree(staging, ignore_errors=True)
            raise

        qa_summary = None
        if opts.qa_dir is not None:
            qa_report = run_qa(
                opts.out_dir,
                ref_2d_dir=exp_2d if want_2d else None,
                ref_tex_dir=exp_tex if want_3d else None,
                ref_media_dir=exp_media if want_video else None,
                atlas_map=atlas_map,
                qa_dir=opts.qa_dir,
            )
            qa_summary = qa_report["summary"]
            if qa_report["errors"]:
                raise RuntimeError(f"QA reported {len(qa_report['errors'])} errors: {qa_report['errors'][:5]}")

    elapsed = time.monotonic() - t0
    return {
        "out_dir": str(opts.out_dir),
        "built_2d": built_2d,
        "built_3d": built_3d,
        "built_3d_tfx": built_3d_tfx,
        "built_video_clips": built_video_clips,
        "built_video_frames": built_video_frames,
        "cache_hits": cache_hits,
        "elapsed_s": round(elapsed, 2),
        "qa_summary": qa_summary,
    }
