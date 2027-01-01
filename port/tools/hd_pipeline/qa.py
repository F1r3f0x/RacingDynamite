"""Automated QA checks and side-by-side contact sheets for generated HD asset packs."""

from __future__ import annotations

import json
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
) -> dict[str, Any]:
    """Validate built pack PNGs, measure color/seam/halo metrics, and render contact sheets."""
    manifest = json.loads((pack_dir / "pack.json").read_text(encoding="utf-8"))
    qa_dir.mkdir(parents=True, exist_ok=True)

    report: dict[str, Any] = {
        "pack_dir": str(pack_dir),
        "pack_id": manifest.get("id", ""),
        "assets": {},
        "errors": [],
        "summary": {"checked": 0, "max_mae": 0.0, "avg_mae": 0.0, "wrap_seam_warnings": 0},
    }
    maes: list[float] = []
    ui_pairs: list[tuple[str, np.ndarray, np.ndarray]] = []
    tex_pairs: list[tuple[str, np.ndarray, np.ndarray]] = []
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

    if maes:
        report["summary"]["max_mae"] = round(max(maes), 2)
        report["summary"]["avg_mae"] = round(sum(maes) / len(maes), 2)

    (qa_dir / "qa_report.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    _make_contact_sheet(ui_pairs, qa_dir / "qa_ui_sheet.png", cell_sz=224, cols=4)
    _make_contact_sheet(tex_pairs, qa_dir / "qa_tex_sheet.png", cell_sz=256, cols=4)
    return report
