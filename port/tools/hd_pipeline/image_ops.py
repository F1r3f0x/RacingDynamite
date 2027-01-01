"""Alpha-safe, de-dithered, color-locked 2D sprite and atlas-aware 3D .TEX processors."""

from __future__ import annotations

import json
from pathlib import Path
from typing import Any

import cv2
import numpy as np
from PIL import Image
from scipy import ndimage

from .atlas_scanner import DIVSPR_ARROW_RECT, GENERAL_NAMES, TRACK_TFX_COPIES, resolve_ci
from .models import UpscaleBackend

# Matches port/enhanced/src/hd_in_game_menu_renderer.cpp:597-604 verbatim.
CAR_BANNER_STATS = (
    ("ACC", 31, 7),
    ("TURBO", 16, 18),
    ("SPEED", 16, 29),
    ("GRIP", 28, 40),
)
CAR_BANNER_RIGHT = 56
CAR_BANNER_ROW_HEIGHT = 10
CAR_BANNER_BG_SAMPLE_X = 58
HD_MENU_FONT_SCALE = 0.92


def load_col_palette(path: Path) -> np.ndarray:
    """Decode an Ignition 776-byte .COL palette (8-byte header + 256 RGB triplets)."""
    raw = path.read_bytes()
    if len(raw) != 776:
        raise ValueError(f"Invalid .COL palette {path}: expected 776 bytes, got {len(raw)}")
    return np.frombuffer(raw[8:776], dtype=np.uint8).reshape(256, 3).copy()


def fit_shd_lut(shd_64k: bytes, palette_256: np.ndarray) -> np.ndarray:
    """Fit per-row affine blend (add_r, add_g, add_b, mul) matching port/enhanced/src/lut_blend.cpp."""
    if len(shd_64k) < 65536:
        raise ValueError(f"Invalid .SHD table: expected 65536 bytes, got {len(shd_64k)}")
    lut = np.frombuffer(shd_64k[:65536], dtype=np.uint8).reshape(256, 256)
    pal = palette_256.astype(np.float64) / 255.0
    xm = pal.mean(axis=0)
    den = float(((pal - xm) ** 2).sum())
    identity = np.arange(256, dtype=np.uint8)
    out = np.zeros((256, 4), dtype=np.float32)
    for s in range(256):
        row = lut[s]
        if np.array_equal(row, identity):
            out[s] = (0.0, 0.0, 0.0, 1.0)
        elif np.all(row == row[0]):
            c = pal[row[0]]
            out[s] = (float(c[0]), float(c[1]), float(c[2]), 0.0)
        else:
            y = pal[row]
            ym = y.mean(axis=0)
            mul = float(np.clip(((pal - xm) * (y - ym)).sum() / den, 0.0, 1.0)) if den > 1e-9 else 0.0
            add = np.clip(ym - mul * xm, 0.0, 1.0)
            out[s] = (float(add[0]), float(add[1]), float(add[2]), mul)
    return out


def decode_shd_tile(t_idx: np.ndarray, shd_ab: np.ndarray) -> tuple[np.ndarray, np.ndarray]:
    """Decode a .SHD-row-indexed sub-tile into true foreground RGB and active-texel mask."""
    add = shd_ab[t_idx, :3]
    mul = shd_ab[t_idx, 3]
    is_transparent = (t_idx == 0) | ((mul >= 0.96) & (np.max(add, axis=-1) <= 0.025))
    opaque_mask = ~is_transparent
    denom = np.maximum(1.0 - mul[:, :, None], 1e-3)
    rgb_f = np.where(mul[:, :, None] >= 0.98, add, np.clip(add / denom, 0.0, 1.0))
    rgb_f = np.where(opaque_mask[:, :, None], rgb_f, 0.0)
    rgb_u8 = np.clip(np.rint(rgb_f * 255.0), 0, 255).astype(np.uint8)
    return rgb_u8, opaque_mask


def compose_tfx_page_indices(
    page_id: str,
    page_index: int,
    raw_indices_64k: bytes,
    tfx_root: Path,
) -> bytes | None:
    """Return 64 KiB .TFX-patched indices for pages modified by 3Dfx, else None."""
    if page_id.startswith("tex.general.") or (
        page_id.startswith("tex.menu_bg.")
        and not page_id.startswith("tex.menu_bg.canada.")
        and not page_id.startswith("tex.menu_bg.cars.")
    ):
        gname = page_id.split(".")[2].upper()
        tfx_bytes = resolve_ci(tfx_root, f"GENERAL/{gname}.TFX").read_bytes()
        out = bytearray(tfx_bytes[:65536].ljust(65536, b"\x00"))
        if gname == "DIVSPR":
            # Preserve the retail op=8 starting-grid arrow rect where DIVSPR.TFX stores a 32x32 square.
            ax, ay, aw, ah = DIVSPR_ARROW_RECT
            raw_padded = raw_indices_64k[:65536].ljust(65536, b"\x00")
            for row in range(ay, ay + ah):
                s0 = row * 256 + ax
                out[s0 : s0 + aw] = raw_padded[s0 : s0 + aw]
        return bytes(out)
    if page_id.startswith("tex.track."):
        trk = page_id.split(".")[2]
        copies = [(dst, src) for dst, src in TRACK_TFX_COPIES.get(trk, ()) if (dst >> 4) == page_index]
        if not copies:
            return None
        tu = trk.upper()
        tfx_bytes = resolve_ci(tfx_root, f"LEVELS/{tu}/{tu}.TFX").read_bytes()
        out = bytearray(raw_indices_64k[:65536].ljust(65536, b"\x00"))
        for dst, src in copies:
            cell = dst & 15
            dx = (cell % 4) * 64
            dy = (cell // 4) * 64
            soff = (((src & 0xFFFC) << 6) + (src & 3)) << 6
            for row in range(64):
                s0 = soff + row * 256
                d0 = (dy + row) * 256 + dx
                out[d0 : d0 + 64] = tfx_bytes[s0 : s0 + 64]
        return bytes(out)
    return None


def dilate_rgb_into_transparent(rgb: np.ndarray, opaque_mask: np.ndarray) -> np.ndarray:
    """Fill transparent pixels with nearest opaque RGB + gentle blur to prevent dark edge halos."""
    if opaque_mask.all() or not opaque_mask.any():
        return rgb.copy()
    out = rgb.copy()
    inv = ~opaque_mask
    _, indices = ndimage.distance_transform_edt(inv, return_indices=True)
    nearest = rgb[indices[0], indices[1]]
    # Mild blur only in transparent region so upscaler receptive fields see smooth border colors.
    blurred = cv2.GaussianBlur(nearest, (0, 0), sigmaX=1.0, sigmaY=1.0)
    out[inv] = blurred[inv]
    return out


def dedither_rgb(rgb: np.ndarray, strength: float = 0.45) -> np.ndarray:
    """Light edge-preserving bilateral pass to calm 2x2 palette checkerboard dithering."""
    if strength <= 0.0:
        return rgb
    sigma_col = 8.0 + 28.0 * min(1.0, max(0.0, strength))
    filtered = cv2.bilateralFilter(rgb, d=5, sigmaColor=sigma_col, sigmaSpace=2.5)
    blend = min(0.85, max(0.0, strength))
    out = rgb.astype(np.float32) * (1.0 - blend) + filtered.astype(np.float32) * blend
    return np.clip(np.rint(out), 0, 255).astype(np.uint8)


def pad_rgb(rgb: np.ndarray, pad: int, wrap_x: bool, wrap_y: bool) -> np.ndarray:
    if pad <= 0:
        return rgb
    h, w, _ = rgb.shape
    mode_x = "wrap" if wrap_x else "edge"
    mode_y = "wrap" if wrap_y else "edge"
    if not wrap_x and w >= 2:
        mode_x = "reflect"
    if not wrap_y and h >= 2:
        mode_y = "reflect"
    # Pad Y first, then X with independent boundary rules.
    padded = np.pad(rgb, ((pad, pad), (0, 0), (0, 0)), mode=mode_y)
    padded = np.pad(padded, ((0, 0), (pad, pad), (0, 0)), mode=mode_x)
    return np.ascontiguousarray(padded)


def upscale_alpha_mask_sdf(mask_u8: np.ndarray, scale: int = 4, wrap_x: bool = False, wrap_y: bool = False) -> np.ndarray:
    """Upscale binary/soft alpha via signed-distance contour interpolation to keep thin features crisp."""
    if mask_u8.size == 0:
        return mask_u8
    if int(mask_u8.min()) == 255:
        return np.full((mask_u8.shape[0] * scale, mask_u8.shape[1] * scale), 255, dtype=np.uint8)
    if int(mask_u8.max()) == 0:
        return np.zeros((mask_u8.shape[0] * scale, mask_u8.shape[1] * scale), dtype=np.uint8)

    binary = mask_u8 >= 128
    pad = 4
    py = np.pad(binary, ((pad, pad), (0, 0)), mode="wrap" if wrap_y else "edge")
    px = np.pad(py, ((0, 0), (pad, pad)), mode="wrap" if wrap_x else "edge")

    dist_in = ndimage.distance_transform_edt(px)
    dist_out = ndimage.distance_transform_edt(~px)
    # Positive inside opaque region, negative outside; shift by 0.5 px for true pixel edges.
    sdf = (dist_in - dist_out).astype(np.float32)

    zoomed = ndimage.zoom(sdf, zoom=scale, order=3)
    margin = pad * scale
    cropped = zoomed[margin : margin + mask_u8.shape[0] * scale, margin : margin + mask_u8.shape[1] * scale]
    # Tight anti-aliased edge ramp around 0 (~1.0 HD texel transition width).
    alpha = np.clip((cropped + 0.35) / 0.70, 0.0, 1.0)
    return np.rint(alpha * 255.0).astype(np.uint8)


def match_color_to_reference(
    up_rgb: np.ndarray,
    ref_rgb: np.ndarray,
    ref_mask: np.ndarray | None = None,
    up_mask: np.ndarray | None = None,
    strength: float = 0.65,
) -> np.ndarray:
    """Anchor per-channel mean & softly bound contrast ratio to keep palette/weather tint fidelity."""
    if strength <= 0.0:
        return up_rgb
    r_px = ref_rgb[ref_mask] if (ref_mask is not None and ref_mask.any()) else ref_rgb.reshape(-1, 3)
    u_px = up_rgb[up_mask] if (up_mask is not None and up_mask.any()) else up_rgb.reshape(-1, 3)
    if r_px.shape[0] < 4 or u_px.shape[0] < 4:
        return up_rgb

    out = up_rgb.astype(np.float32)
    r_f = r_px.astype(np.float32)
    u_f = u_px.astype(np.float32)
    for c in range(3):
        rm, rs = float(r_f[:, c].mean()), float(r_f[:, c].std())
        um, us = float(u_f[:, c].mean()), float(u_f[:, c].std())
        ratio = 1.0 if us < 1.0 else float(np.clip(rs / us, 0.85, 1.15))
        matched = (out[:, :, c] - um) * ratio + rm
        out[:, :, c] = out[:, :, c] * (1.0 - strength) + matched * strength
    return np.clip(np.rint(out), 0, 255).astype(np.uint8)


class BeveledGlyphCompositor:
    """Renders crisp beveled red_lite labels exported by --export-font-sheet onto 4x car banners."""

    def __init__(self, font_sheet_dir: Path) -> None:
        metrics_path = font_sheet_dir / "metrics.json"
        if not metrics_path.is_file():
            raise FileNotFoundError(f"Missing font sheet metrics.json: {metrics_path}")
        self.metrics = json.loads(metrics_path.read_text(encoding="utf-8"))
        self.glyph_dir = font_sheet_dir / "glyphs" / "lite"
        self.glyph_by_cp: dict[int, tuple[dict[str, Any], np.ndarray]] = {}
        self.space_adv = float(self.metrics.get("space_advance", 16.0))
        for g in self.metrics.get("glyphs", []):
            cp = int(g["codepoint"])
            gpath = self.glyph_dir / f"{g['hex']}.png"
            if gpath.is_file():
                rgba = np.asarray(Image.open(gpath).convert("RGBA"), dtype=np.uint8)
                self.glyph_by_cp[cp] = (g, rgba)

    def render_label_rgba(self, text: str) -> np.ndarray | None:
        placed: list[tuple[int, int, np.ndarray]] = []
        cursor_x = 0.0
        min_x, min_y = 10**9, 10**9
        max_x, max_y = -10**9, -10**9
        for ch in text:
            if ch == " ":
                cursor_x += self.space_adv
                continue
            entry = self.glyph_by_cp.get(ord(ch))
            if entry is None:
                continue
            meta, rgba = entry
            alpha_pts = np.argwhere(rgba[:, :, 3] > 8)
            gx = int(round(cursor_x))
            gy = 0
            placed.append((gx, gy, rgba))
            if alpha_pts.size > 0:
                min_y = min(min_y, gy + int(alpha_pts[:, 0].min()))
                max_y = max(max_y, gy + int(alpha_pts[:, 0].max()) + 1)
                min_x = min(min_x, gx + int(alpha_pts[:, 1].min()))
                max_x = max(max_x, gx + int(alpha_pts[:, 1].max()) + 1)
            cursor_x += float(meta["advance"])
        if not placed or max_x <= min_x or max_y <= min_y:
            return None
        canvas = np.zeros((max_y - min_y, max_x - min_x, 4), dtype=np.uint8)
        for gx, gy, rgba in placed:
            h, w, _ = rgba.shape
            for y in range(h):
                dy = gy + y - min_y
                if dy < 0 or dy >= canvas.shape[0]:
                    continue
                for x in range(w):
                    dx = gx + x - min_x
                    if dx < 0 or dx >= canvas.shape[1]:
                        continue
                    sa = rgba[y, x, 3] / 255.0
                    if sa <= 0.0:
                        continue
                    da = canvas[dy, dx, 3] / 255.0
                    oa = sa + da * (1.0 - sa)
                    if oa > 1e-6:
                        for c in range(3):
                            canvas[dy, dx, c] = int(
                                round(
                                    (rgba[y, x, c] * sa + canvas[dy, dx, c] * da * (1.0 - sa)) / oa
                                )
                            )
                        canvas[dy, dx, 3] = int(round(oa * 255.0))
        return canvas

    def composite_car_banner_labels(self, banner_rgba: np.ndarray, scale: int = 4) -> np.ndarray:
        out = banner_rgba.copy()
        bh, bw, _ = out.shape
        for text, sx, sy in CAR_BANNER_STATS:
            label = self.render_label_rgba(text)
            if label is None:
                continue
            fit_w = (CAR_BANNER_RIGHT - sx) * HD_MENU_FONT_SCALE * scale
            fit_h = CAR_BANNER_ROW_HEIGHT * HD_MENU_FONT_SCALE * scale
            lh, lw, _ = label.shape
            s = min(fit_w / float(lw), fit_h / float(lh))
            dw = max(1, int(round(lw * s)))
            dh = max(1, int(round(lh * s)))
            resized = np.asarray(
                Image.fromarray(label, mode="RGBA").resize((dw, dh), Image.Resampling.LANCZOS),
                dtype=np.uint8,
            )
            dst_x = int(round(CAR_BANNER_RIGHT * scale - dw))
            dst_y = int(round((sy + (CAR_BANNER_ROW_HEIGHT - dh / float(scale)) * 0.5) * scale))

            x0, y0 = max(0, dst_x), max(0, dst_y)
            x1, y1 = min(bw, dst_x + dw), min(bh, dst_y + dh)
            if x1 <= x0 or y1 <= y0:
                continue
            src_crop = resized[y0 - dst_y : y1 - dst_y, x0 - dst_x : x1 - dst_x].astype(np.float32)
            dst_crop = out[y0:y1, x0:x1].astype(np.float32)
            sa = src_crop[:, :, 3:4] / 255.0
            da = dst_crop[:, :, 3:4] / 255.0
            oa = sa + da * (1.0 - sa)
            safe_oa = np.where(oa > 1e-6, oa, 1.0)
            rgb = (src_crop[:, :, :3] * sa + dst_crop[:, :, :3] * da * (1.0 - sa)) / safe_oa
            out[y0:y1, x0:x1, :3] = np.clip(np.rint(rgb), 0, 255).astype(np.uint8)
            out[y0:y1, x0:x1, 3:4] = np.clip(np.rint(oa * 255.0), 0, 255).astype(np.uint8)
        return out


def erase_car_banner_bitmap_labels(rgba: np.ndarray) -> np.ndarray:
    """Erase the 4 bitmap English stat labels on a 186x61 BILAR.PIC card before 4x upscaling."""
    h, w, _ = rgba.shape
    if w != 186 or h != 61:
        return rgba
    out = rgba.copy()
    for _text, sx, sy in CAR_BANNER_STATS:
        for y in range(sy, min(h, sy + CAR_BANNER_ROW_HEIGHT)):
            out[y, sx:CAR_BANNER_RIGHT, :] = out[y, CAR_BANNER_BG_SAMPLE_X, :]
    return out


def process_2d_sprite(
    asset_id: str,
    rgba_in: np.ndarray,
    upscaler: UpscaleBackend,
    glyph_compositor: BeveledGlyphCompositor | None = None,
    dedither_strength: float = 0.4,
    color_match_strength: float = 0.65,
    pad: int = 12,
) -> np.ndarray:
    """Process one 2D ui.*, hud.*, or loading.* sprite to 4x RGBA8."""
    scale = upscaler.scale
    is_loading = asset_id.startswith("loading.")
    is_car_banner = asset_id.startswith("ui.car_banner.")

    src = rgba_in.copy()
    if is_car_banner:
        src = erase_car_banner_bitmap_labels(src)

    h, w, _ = src.shape
    rgb = src[:, :, :3]
    alpha = src[:, :, 3]
    has_transparency = (not is_loading) and (int(alpha.min()) < 255)
    opaque_mask = alpha >= 128

    prep_rgb = dilate_rgb_into_transparent(rgb, opaque_mask) if has_transparency else rgb
    if dedither_strength > 0.0:
        prep_rgb = dedither_rgb(prep_rgb, dedither_strength * (0.75 if has_transparency else 1.0))

    padded = pad_rgb(prep_rgb, pad, wrap_x=False, wrap_y=False)
    up_padded = upscaler.upscale_rgb(padded)
    p4 = pad * scale
    up_rgb = np.ascontiguousarray(up_padded[p4 : p4 + h * scale, p4 : p4 + w * scale])

    if is_loading:
        up_rgb = match_color_to_reference(up_rgb, rgb, strength=color_match_strength)
        up_alpha = np.full((h * scale, w * scale), 255, dtype=np.uint8)
    elif has_transparency:
        up_alpha = upscale_alpha_mask_sdf(alpha, scale=scale)
        up_rgb = match_color_to_reference(
            up_rgb,
            rgb,
            ref_mask=opaque_mask,
            up_mask=(up_alpha >= 128),
            strength=color_match_strength,
        )
    else:
        up_rgb = match_color_to_reference(up_rgb, rgb, strength=color_match_strength)
        up_alpha = np.full((h * scale, w * scale), 255, dtype=np.uint8)

    out_rgba = np.dstack([up_rgb, up_alpha])
    if is_car_banner and glyph_compositor is not None:
        out_rgba = glyph_compositor.composite_car_banner_labels(out_rgba, scale=scale)
    return out_rgba


def process_tex_page(
    raw_indices_64k: bytes,
    palette_256: np.ndarray,
    page_spec: dict[str, Any],
    upscaler: UpscaleBackend,
    dedither_strength: float = 0.45,
    color_match_strength: float = 0.65,
    pad: int = 12,
    shd_luts: dict[str, np.ndarray] | None = None,
    is_tfx_variant: bool = False,
) -> np.ndarray:
    """Upscale one 256x256 indexed .TEX (or .TFX variant) page tile-by-tile to 1024x1024 RGBA8."""
    scale = upscaler.scale
    idx_map = np.frombuffer(raw_indices_64k[:65536], dtype=np.uint8).reshape(256, 256)
    page_rgb = palette_256[idx_map]
    out_dim = 256 * scale
    out_rgba = np.empty((out_dim, out_dim, 4), dtype=np.uint8)
    out_rgba[:, :, :3] = 0
    out_rgba[:, :, 3] = 255

    for tile in page_spec["tiles"]:
        tx, ty, tw, th = int(tile["x"]), int(tile["y"]), int(tile["w"]), int(tile["h"])
        alpha_mode = str(tile["alpha_mode"])
        wrap_x = bool(tile["wrap_x"])
        wrap_y = bool(tile["wrap_y"])
        tile_shd = str(tile.get("shd_lut", ""))

        t_idx = idx_map[ty : ty + th, tx : tx + tw]
        if tile_shd and shd_luts and tile_shd in shd_luts and ((not is_tfx_variant) or tile_shd.endswith(".PAN")):
            t_rgb, opaque_mask = decode_shd_tile(t_idx, shd_luts[tile_shd])
            alpha_mode = "cutout" if (not opaque_mask.all()) else "opaque"
        else:
            t_rgb = page_rgb[ty : ty + th, tx : tx + tw]
            opaque_mask = t_idx != 0
            if is_tfx_variant and tile_shd:
                alpha_mode = "cutout" if (not opaque_mask.all()) else "opaque"

        if alpha_mode in ("cutout", "mixed"):
            prep_rgb = dilate_rgb_into_transparent(t_rgb, opaque_mask)
        else:
            prep_rgb = t_rgb

        if dedither_strength > 0.0:
            prep_rgb = dedither_rgb(prep_rgb, dedither_strength)

        padded = pad_rgb(prep_rgb, pad, wrap_x=wrap_x, wrap_y=wrap_y)
        up_padded = upscaler.upscale_rgb(padded)
        p4 = pad * scale
        up_rgb = np.ascontiguousarray(up_padded[p4 : p4 + th * scale, p4 : p4 + tw * scale])

        if alpha_mode == "opaque":
            up_rgb = match_color_to_reference(up_rgb, t_rgb, strength=color_match_strength)
            up_alpha = np.full((th * scale, tw * scale), 255, dtype=np.uint8)
        else:
            mask_u8 = (opaque_mask.astype(np.uint8)) * 255
            up_alpha = upscale_alpha_mask_sdf(mask_u8, scale=scale, wrap_x=wrap_x, wrap_y=wrap_y)
            up_rgb = match_color_to_reference(
                up_rgb,
                t_rgb,
                ref_mask=opaque_mask,
                up_mask=(up_alpha >= 128),
                strength=color_match_strength,
            )
            if alpha_mode == "mixed":
                # Keep palette[0] RGB deep inside index-0 holes so opaque callers sharing this
                # tile keep dark interior fills while cutout callers still get crisp HD borders.
                interior_zero = ndimage.distance_transform_edt(up_alpha < 32) > (4.0 * scale / 4.0)
                if interior_zero.any():
                    up_rgb[interior_zero] = palette_256[0]

        dy0, dy1 = ty * scale, (ty + th) * scale
        dx0, dx1 = tx * scale, (tx + tw) * scale
        out_rgba[dy0:dy1, dx0:dx1, :3] = up_rgb
        out_rgba[dy0:dy1, dx0:dx1, 3] = up_alpha

    return out_rgba


def temporal_stabilize_rgb(
    prev_rgb: np.ndarray,
    curr_rgb: np.ndarray,
    next_rgb: np.ndarray,
    weight: float = 0.25,
    motion_thresh: float = 18.0,
) -> np.ndarray:
    """Motion-gated 3-frame temporal blend to calm static RLE/dither flicker without ghosting."""
    if weight <= 0.0:
        return curr_rgb
    w_clamped = float(min(0.5, max(0.0, weight)))
    thresh = max(1e-3, float(motion_thresh))
    pf = prev_rgb.astype(np.float32)
    cf = curr_rgb.astype(np.float32)
    nf = next_rgb.astype(np.float32)
    d_prev = np.max(np.abs(cf - pf), axis=2)
    d_next = np.max(np.abs(cf - nf), axis=2)
    w_prev = w_clamped * np.clip(1.0 - d_prev / thresh, 0.0, 1.0)
    w_next = w_clamped * np.clip(1.0 - d_next / thresh, 0.0, 1.0)
    denom = 1.0 + w_prev + w_next
    blended = (cf + w_prev[:, :, None] * pf + w_next[:, :, None] * nf) / denom[:, :, None]
    return np.clip(np.rint(blended), 0, 255).astype(np.uint8)


def process_video_frame(
    prev_rgb: np.ndarray,
    curr_rgb: np.ndarray,
    next_rgb: np.ndarray,
    upscaler: UpscaleBackend,
    dedither_strength: float = 0.30,
    temporal_weight: float = 0.25,
    motion_thresh: float = 18.0,
    color_match_strength: float = 0.65,
    pad: int = 8,
) -> np.ndarray:
    """Stabilize, de-dither, upscale 4x, and color-anchor one opaque .CDP intro video frame."""
    scale = upscaler.scale
    h, w, _ = curr_rgb.shape
    prep = (
        temporal_stabilize_rgb(prev_rgb, curr_rgb, next_rgb, weight=temporal_weight, motion_thresh=motion_thresh)
        if temporal_weight > 0.0
        else curr_rgb
    )
    if dedither_strength > 0.0:
        prep = dedither_rgb(prep, dedither_strength)
    padded = pad_rgb(prep, pad, wrap_x=False, wrap_y=False) if pad > 0 else prep
    up_padded = upscaler.upscale_rgb(padded)
    p4 = pad * scale
    up_rgb = np.ascontiguousarray(up_padded[p4 : p4 + h * scale, p4 : p4 + w * scale]) if pad > 0 else up_padded
    up_rgb = match_color_to_reference(up_rgb, curr_rgb, strength=color_match_strength)
    up_alpha = np.full((h * scale, w * scale), 255, dtype=np.uint8)
    return np.dstack([up_rgb, up_alpha])
