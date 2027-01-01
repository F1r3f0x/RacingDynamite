"""Automated QA checks and side-by-side contact sheets for generated HD asset packs."""

from __future__ import annotations

import json
import subprocess
from pathlib import Path
from typing import Any

import numpy as np
from PIL import Image, ImageDraw


def _compute_wrap_seam_ratio(tile_rgb: np.ndarray, axis: int) -> float:
    f = tile_rgb.astype(np.float32)
    if axis == 1:  # horizontal wrap (left/right edges)
        edge_diff = float(np.abs(f[:, 0, :] - f[:, -1, :]).mean())
        inner_diff = float(np.abs(f[:, 1:, :] - f[:, :-1, :]).mean())
    else:  # vertical wrap (top/bottom edges)
        edge_diff = float(np.abs(f[0, :, :] - f[-1, :, :]).mean())
        inner_diff = float(np.abs(f[1:, :, :] - f[:-1, :, :]).mean())
    return edge_diff / max(1.0, inner_diff)


def _compute_edge_halo_delta(rgba: np.ndarray) -> float | None:
    """Measure luminance drop at cutout boundary pixels vs interior opaque pixels."""
    alpha = rgba[:, :, 3]
    opaque = alpha >= 200
    if not opaque.any() or opaque.all():
        return None
    from scipy import ndimage

    dist = ndimage.distance_transform_edt(opaque)
    edge = opaque & (dist <= 2.0)
    interior = opaque & (dist >= 4.0)
    if not edge.any() or not interior.any():
        return None
    lum = (
        0.299 * rgba[:, :, 0].astype(np.float32)
        + 0.587 * rgba[:, :, 1].astype(np.float32)
        + 0.114 * rgba[:, :, 2].astype(np.float32)
    )
    return float(lum[edge].mean() - lum[interior].mean())


def _make_contact_sheet(pairs: list[tuple[str, np.ndarray, np.ndarray]], out_path: Path, cell_sz: int = 192, cols: int = 4) -> None:
    if not pairs:
        return
    pad = 8
    label_h = 18
    pair_w = cell_sz * 2 + 4
    rows = (len(pairs) + cols - 1) // cols
    canvas_w = cols * (pair_w + pad) + pad
    canvas_h = rows * (cell_sz + label_h + pad) + pad
    canvas = Image.new("RGB", (canvas_w, canvas_h), (28, 30, 36))
    draw = ImageDraw.Draw(canvas)
    checker_tile = np.indices((cell_sz, cell_sz)).sum(axis=0) // 12 % 2
    checker = np.where(checker_tile[:, :, None] == 0, 58, 86).astype(np.uint8)
    checker_rgb = np.repeat(checker, 3, axis=2)

    def place_rgba(arr: np.ndarray, ox: int, oy: int) -> None:
        im = Image.fromarray(arr, mode="RGBA")
        im.thumbnail((cell_sz, cell_sz), Image.Resampling.NEAREST)
        bg = checker_rgb.copy()
        a = np.asarray(im, dtype=np.float32)
        y0 = (cell_sz - a.shape[0]) // 2
        x0 = (cell_sz - a.shape[1]) // 2
        al = a[:, :, 3:4] / 255.0
        comp = a[:, :, :3] * al + bg[y0 : y0 + a.shape[0], x0 : x0 + a.shape[1]] * (1.0 - al)
        bg[y0 : y0 + a.shape[0], x0 : x0 + a.shape[1]] = np.clip(np.rint(comp), 0, 255).astype(np.uint8)
        canvas.paste(Image.fromarray(bg, mode="RGB"), (ox, oy))

    for i, (label, ref_rgba, hd_rgba) in enumerate(pairs):
        r, c = divmod(i, cols)
        ox = pad + c * (pair_w + pad)
        oy = pad + r * (cell_sz + label_h + pad)
        draw.text((ox, oy + 2), label[:42], fill=(235, 220, 140))
        place_rgba(ref_rgba, ox, oy + label_h)
        place_rgba(hd_rgba, ox + cell_sz + 4, oy + label_h)
    out_path.parent.mkdir(parents=True, exist_ok=True)
    canvas.save(out_path)


def run_qa(
    pack_dir: Path,
    ref_2d_dir: Path | None,
    ref_tex_dir: Path | None,
    atlas_map: dict[str, Any] | None,
    qa_dir: Path,
    ref_media_dir: Path | None = None,
) -> dict[str, Any]:
    """Validate built pack PNGs, measure color/seam/halo/flicker metrics, and render contact sheets."""
    manifest = json.loads((pack_dir / "pack.json").read_text(encoding="utf-8"))
    qa_dir.mkdir(parents=True, exist_ok=True)

    report: dict[str, Any] = {
        "pack_dir": str(pack_dir),
        "pack_id": manifest.get("id", ""),
        "assets": {},
        "video": {},
        "errors": [],
        "summary": {
            "checked": 0,
            "video_clips_checked": 0,
            "video_frames_verified": 0,
            "max_mae": 0.0,
            "avg_mae": 0.0,
            "wrap_seam_warnings": 0,
        },
    }
    maes: list[float] = []
    ui_pairs: list[tuple[str, np.ndarray, np.ndarray]] = []
    tex_pairs: list[tuple[str, np.ndarray, np.ndarray]] = []
    video_pairs: list[tuple[str, np.ndarray, np.ndarray]] = []
    want_ui_sheet = {
        "ui.logo",
        "ui.car_banner.0",
        "ui.car_banner.4",
        "ui.track_card.0",
        "ui.flag.6",
        "hud.dial",
        "hud.sign.15",
        "loading.track.0",
    }
    want_tex_sheet = {
        "tex.track.canada.page.0",
        "tex.track.canada.page.5",
        "tex.track.usa.page.0",
        "tex.track.japan.page.0",
        "tex.cars.page.0",
        "tex.menucar.page.0",
        "tex.general.divspr",
        "tex.general.smoke",
    }

    def inspect_entry(asset_id: str, rel_path: str, ref_root: Path | None, is_tex: bool) -> None:
        p = pack_dir / rel_path
        if not p.is_file() or p.is_symlink():
            report["errors"].append(f"{asset_id}: missing or symlinked file {rel_path}")
            return
        hd_rgba = np.asarray(Image.open(p).convert("RGBA"), dtype=np.uint8)
        h, w, _ = hd_rgba.shape
        lim = 4096 if is_tex else 8192
        if w <= 0 or h <= 0 or w > lim or h > lim:
            report["errors"].append(f"{asset_id}: invalid dimensions {w}x{h}")
            return

        info: dict[str, Any] = {
            "path": rel_path,
            "width": w,
            "height": h,
            "min_alpha": int(hd_rgba[:, :, 3].min()),
            "max_alpha": int(hd_rgba[:, :, 3].max()),
        }

        if asset_id.startswith("loading.") and info["min_alpha"] < 255:
            report["errors"].append(f"{asset_id}: loading screen must be fully opaque")

        halo = _compute_edge_halo_delta(hd_rgba)
        if halo is not None:
            info["edge_halo_lum_delta"] = round(halo, 2)

        if ref_root is not None and (ref_root / rel_path).is_file():
            ref_rgba = np.asarray(Image.open(ref_root / rel_path).convert("RGBA"), dtype=np.uint8)
            nearest = np.asarray(
                Image.fromarray(ref_rgba, mode="RGBA").resize((w, h), Image.Resampling.NEAREST),
                dtype=np.uint8,
            )
            diff = np.abs(hd_rgba[:, :, :3].astype(np.float32) - nearest[:, :, :3].astype(np.float32))
            vis_mask = (nearest[:, :, 3] >= 128) & (hd_rgba[:, :, 3] >= 128)
            mae = float(diff[vis_mask].mean()) if vis_mask.any() else float(diff.mean())
            info["mae_vs_nearest"] = round(mae, 2)
            maes.append(mae)
            if asset_id in want_ui_sheet or (not is_tex and len(ui_pairs) < 8 and asset_id in want_ui_sheet):
                ui_pairs.append((asset_id, nearest, hd_rgba))
            if asset_id in want_tex_sheet:
                tex_pairs.append((asset_id, nearest, hd_rgba))

        if is_tex and atlas_map and asset_id in atlas_map.get("pages", {}):
            seam_max = 0.0
            scale = max(1, w // 256)
            for t in atlas_map["pages"][asset_id]["tiles"]:
                if not (t["wrap_x"] or t["wrap_y"]):
                    continue
                x0, y0 = int(t["x"]) * scale, int(t["y"]) * scale
                x1, y1 = x0 + int(t["w"]) * scale, y0 + int(t["h"]) * scale
                sub = hd_rgba[y0:y1, x0:x1, :3]
                if t["wrap_x"]:
                    seam_max = max(seam_max, _compute_wrap_seam_ratio(sub, axis=1))
                if t["wrap_y"]:
                    seam_max = max(seam_max, _compute_wrap_seam_ratio(sub, axis=0))
            if seam_max > 0.0:
                info["wrap_seam_ratio_max"] = round(seam_max, 2)
                if seam_max > 8.0:
                    report["summary"]["wrap_seam_warnings"] += 1

        report["assets"][asset_id] = info
        report["summary"]["checked"] += 1

    for aid, entry in sorted(manifest.get("overrides", {}).items()):
        rel = entry if isinstance(entry, str) else entry.get("path", "")
        inspect_entry(aid, rel, ref_2d_dir, is_tex=False)

    for aid, entry in sorted(manifest.get("textures", {}).items()):
        rel = entry if isinstance(entry, str) else entry.get("path", "")
        inspect_entry(aid, rel, ref_tex_dir, is_tex=True)
        if isinstance(entry, dict) and entry.get("tfx_path"):
            tfx_rel = str(entry["tfx_path"])
            tp = pack_dir / tfx_rel
            if not tp.is_file() or tp.is_symlink():
                report["errors"].append(f"{aid}: missing or symlinked tfx_path {tfx_rel}")
            else:
                with Image.open(tp) as im:
                    tw, th = im.size
                if tw <= 0 or th <= 0 or tw > 4096 or th > 4096:
                    report["errors"].append(f"{aid}: invalid tfx_path dimensions {tw}x{th}")

    for aid, entry in sorted(manifest.get("video", {}).items()):
        if not isinstance(entry, dict) or entry.get("kind") != "png_sequence":
            report["errors"].append(f"{aid}: invalid video entry (expected kind=png_sequence)")
            continue
        rel_dir = str(entry.get("dir", ""))
        pattern = str(entry.get("pattern", "frame_{index:04d}.png"))
        frame_count = int(entry.get("frame_count", 0))
        if frame_count <= 0:
            report["errors"].append(f"{aid}: frame_count must be > 0")
            continue
        clip_dir = pack_dir / rel_dir
        missing = 0
        for f in range(frame_count):
            fname = pattern.replace("{index:04d}", f"{f:04d}")
            fp = clip_dir / fname
            if not fp.is_file() or fp.is_symlink():
                missing += 1
        if missing > 0:
            report["errors"].append(f"{aid}: missing or symlinked {missing}/{frame_count} frames in {rel_dir}")
            continue

        mid = frame_count // 2
        nxt = min(frame_count - 1, mid + 1)
        sample_indices = sorted({0, mid, nxt, frame_count - 1})
        expected_dims: tuple[int, int] | None = None
        decoded_hd: dict[int, np.ndarray] = {}
        decoded_ref_nearest: dict[int, np.ndarray] = {}
        clip_ok = True
        min_alpha = 255
        for f in sample_indices:
            fname = pattern.replace("{index:04d}", f"{f:04d}")
            arr = np.asarray(Image.open(clip_dir / fname).convert("RGBA"), dtype=np.uint8)
            h, w, _ = arr.shape
            if w <= 0 or h <= 0 or w > 8192 or h > 8192 or w * h > 16_777_216:
                report["errors"].append(f"{aid}[{f}]: invalid video dimensions {w}x{h}")
                clip_ok = False
                break
            if expected_dims is None:
                expected_dims = (w, h)
            elif (w, h) != expected_dims:
                report["errors"].append(f"{aid}[{f}]: inconsistent dims {w}x{h} != {expected_dims[0]}x{expected_dims[1]}")
                clip_ok = False
                break
            min_alpha = min(min_alpha, int(arr[:, :, 3].min()))
            decoded_hd[f] = arr
            if ref_media_dir is not None:
                rf = ref_media_dir / rel_dir / fname
                if rf.is_file():
                    ref_arr = np.asarray(Image.open(rf).convert("RGBA"), dtype=np.uint8)
                    decoded_ref_nearest[f] = np.asarray(
                        Image.fromarray(ref_arr, mode="RGBA").resize((w, h), Image.Resampling.NEAREST),
                        dtype=np.uint8,
                    )
        if not clip_ok or expected_dims is None:
            continue
        if min_alpha < 255:
            report["errors"].append(f"{aid}: intro video frames must be fully opaque (min_alpha={min_alpha})")

        vinfo: dict[str, Any] = {
            "dir": rel_dir,
            "frame_count": frame_count,
            "width": expected_dims[0],
            "height": expected_dims[1],
            "min_alpha": min_alpha,
        }
        if mid in decoded_hd and mid in decoded_ref_nearest:
            hd_m = decoded_hd[mid]
            ref_m = decoded_ref_nearest[mid]
            mae = float(np.abs(hd_m[:, :, :3].astype(np.float32) - ref_m[:, :, :3].astype(np.float32)).mean())
            vinfo["mid_mae_vs_nearest"] = round(mae, 2)
            maes.append(mae)
            video_pairs.append((f"{aid}[{mid}]", ref_m, hd_m))

            if nxt != mid and nxt in decoded_hd and nxt in decoded_ref_nearest:
                hd_n = decoded_hd[nxt]
                ref_n = decoded_ref_nearest[nxt]
                ref_diff = np.abs(ref_n[:, :, :3].astype(np.float32) - ref_m[:, :, :3].astype(np.float32))
                hd_diff = np.abs(hd_n[:, :, :3].astype(np.float32) - hd_m[:, :, :3].astype(np.float32))
                static_mask = np.max(ref_diff, axis=2) <= 8.0
                if static_mask.any():
                    vinfo["temporal_static_diff_ref"] = round(float(ref_diff[static_mask].mean()), 2)
                    vinfo["temporal_static_diff_hd"] = round(float(hd_diff[static_mask].mean()), 2)

        report["video"][aid] = vinfo
        report["summary"]["video_clips_checked"] += 1
        report["summary"]["video_frames_verified"] += frame_count

    if maes:
        report["summary"]["max_mae"] = round(max(maes), 2)
        report["summary"]["avg_mae"] = round(sum(maes) / len(maes), 2)

    (qa_dir / "qa_report.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    _make_contact_sheet(ui_pairs, qa_dir / "qa_ui_sheet.png", cell_sz=224, cols=4)
    _make_contact_sheet(tex_pairs, qa_dir / "qa_tex_sheet.png", cell_sz=256, cols=4)
    _make_contact_sheet(video_pairs, qa_dir / "qa_video_sheet.png", cell_sz=320, cols=2)
    return report


def _stitch_comparison_grid(
    rows: list[tuple[str, list[tuple[str, Path]]]],
    out_path: Path,
    cell_w: int = 480,
    cell_h: int = 270,
) -> None:
    if not rows:
        return
    cols = max(len(r[1]) for r in rows)
    pad = 10
    row_label_h = 22
    col_header_h = 26
    canvas_w = pad + cols * (cell_w + pad)
    canvas_h = col_header_h + pad + len(rows) * (row_label_h + cell_h + pad)
    canvas = Image.new("RGB", (canvas_w, canvas_h), (20, 22, 28))
    draw = ImageDraw.Draw(canvas)

    # Column headers from first row with max columns.
    header_row = max(rows, key=lambda r: len(r[1]))[1]
    for c, (col_title, _) in enumerate(header_row):
        ox = pad + c * (cell_w + pad)
        draw.text((ox + 4, 6), col_title, fill=(180, 220, 255))

    for r_idx, (row_title, items) in enumerate(rows):
        oy = col_header_h + pad + r_idx * (row_label_h + cell_h + pad)
        draw.text((pad + 2, oy + 4), row_title, fill=(245, 220, 120))
        for c_idx, (_col_title, img_path) in enumerate(items):
            ox = pad + c_idx * (cell_w + pad)
            if img_path.is_file():
                im = Image.open(img_path).convert("RGB").resize((cell_w, cell_h), Image.Resampling.LANCZOS)
                canvas.paste(im, (ox, oy + row_label_h))
            else:
                draw.rectangle((ox, oy + row_label_h, ox + cell_w - 1, oy + row_label_h + cell_h - 1), outline=(140, 60, 60))
                draw.text((ox + 12, oy + row_label_h + 12), f"Missing: {img_path.name}", fill=(255, 120, 120))

    out_path.parent.mkdir(parents=True, exist_ok=True)
    canvas.save(out_path)


def run_in_engine_qa(
    repo_root: Path,
    assets_dir: Path,
    pack_dir: Path,
    qa_dir: Path,
    tools_bin: Path | None = None,
) -> tuple[int, dict[str, Any]]:
    """Invoke racing_dynamite_tools --render-pack-qa and stitch labeled comparison contact sheets."""
    if tools_bin is None:
        for rel in ("port/build-rel/racing_dynamite_tools", "port/build-san/racing_dynamite_tools"):
            p = repo_root / rel
            if p.is_file():
                tools_bin = p
                break
    if tools_bin is None or not tools_bin.is_file():
        raise FileNotFoundError("Cannot find racing_dynamite_tools. Build it first or pass --tools-bin.")

    in_engine_dir = qa_dir / "in_engine"
    in_engine_dir.mkdir(parents=True, exist_ok=True)
    cmd = [
        str(tools_bin),
        "--assets",
        str(assets_dir),
        "--pack",
        str(pack_dir),
        "--render-pack-qa",
        str(in_engine_dir),
    ]
    res = subprocess.run(cmd, check=False, capture_output=True, text=True)
    if res.returncode == 77:
        return 77, {"skipped": True, "reason": res.stdout.strip() or res.stderr.strip() or "OpenGL unavailable"}
    if res.returncode != 0:
        raise RuntimeError(
            f"render-pack-qa failed ({res.returncode}): {' '.join(cmd)}\nstdout: {res.stdout}\nstderr: {res.stderr}"
        )

    report_path = in_engine_dir / "render_qa_report.json"
    report = json.loads(report_path.read_text(encoding="utf-8"))
    frames_dir = in_engine_dir / "frames"

    track_rows: list[tuple[str, list[tuple[str, Path]]]] = []
    for t in report.get("tracks", []):
        name = t["name"].upper()
        cols = [
            ("Retail Enhanced (1280x720)", frames_dir / t["retail"]),
            ("4x HD Pack", frames_dir / t["hd"]),
        ]
        if t.get("hd_3dfx"):
            cols.append(("4x HD Pack + 3Dfx", frames_dir / t["hd_3dfx"]))
        label = (
            f"TRACK {t['index']} {name}  "
            f"(hd_diff={t.get('hd_diff_pct', 0):.1f}%"
            + (f", 3dfx_diff={t.get('tfx_diff_pct', 0):.1f}%" if t.get("hd_3dfx") else "")
            + ")"
        )
        track_rows.append((label, cols))
    _stitch_comparison_grid(track_rows, qa_dir / "qa_in_engine_tracks.png", cell_w=480, cell_h=270)

    mi_rows: list[tuple[str, list[tuple[str, Path]]]] = []
    for item in [*report.get("menus", []), *report.get("intro", [])]:
        label = f"{item['label']}  (hd_diff={item.get('hd_diff_pct', 0):.1f}%)"
        cols = [
            ("Retail Enhanced (1280x720)", frames_dir / item["retail"]),
            ("4x HD Pack", frames_dir / item["hd"]),
        ]
        mi_rows.append((label, cols))
    _stitch_comparison_grid(mi_rows, qa_dir / "qa_in_engine_menus_intro.png", cell_w=560, cell_h=315)
    return 0, report
