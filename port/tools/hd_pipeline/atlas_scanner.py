"""Static scanner over Ignition .PLC/.MSH, TEST.PFM, and glide_materials tables.

Produces a disjoint tile partition and material/boundary map for all 164 3D .TEX pages
so the upscaler never bleeds across atlas boundaries and writes crisp HD cutout alpha
matching GlIndexedPipeline's uHdHasAlpha contract.
"""

from __future__ import annotations

import re
import struct
from dataclasses import asdict, dataclass, field
from pathlib import Path
from typing import Any

TRACK_NAMES = ("canada", "usa", "carib", "brazil", "austria", "iceland", "japan")
GENERAL_NAMES = ("divspr", "light", "smoke", "darksmok", "boom", "exsmoke")
MENU_BG_BANKS = (
    ("canada", 16),
    ("cars", 7),
    ("divspr", 1),
    ("light", 1),
    ("smoke", 1),
    ("darksmok", 1),
    ("boom", 1),
    ("exsmoke", 1),
)

# Exact copy tables from port/assets/src/tfx_patch.cpp:17-50 (dst_64x64_tile, src_tfx_slot).
# Across all 7 tracks these tiles store <TRK>.SHD row indices in retail .TEX and direct
# .COL palette indices in 3Dfx <TRK>.TFX.
TRACK_TFX_COPIES: dict[str, tuple[tuple[int, int], ...]] = {
    "canada": ((0x55, 0), (0x56, 1), (0x57, 2), (0x58, 3)),
    "usa": (
        (0xAC, 0), (0xAD, 1), (0xAE, 2), (0xAF, 3), (0xB4, 4), (0xB5, 5), (0xB6, 6),
        (0xB7, 7), (0x4A, 8), (0x52, 9), (0x5B, 10), (0x61, 11), (0x88, 12), (0xAB, 13),
    ),
    "carib": (
        (0x00, 0), (0x28, 1), (0x16, 2), (0x17, 3), (0x18, 4), (0x19, 5), (0x1A, 6),
        (0x1B, 7), (0x1C, 8), (0x1D, 9), (0x1E, 10), (0x1F, 11), (0x20, 12), (0x21, 13),
        (0x22, 14), (0x23, 15), (0x2F, 16), (0x25, 17), (0x26, 18), (0x27, 19),
    ),
    "brazil": (
        (0xA6, 0), (0x55, 1), (0x56, 2), (0x57, 3), (0x58, 4), (0x59, 5),
        (0x5A, 6), (0x5B, 7), (0x5C, 8), (0x5D, 9), (0x5E, 10), (0x5F, 11),
        (0x60, 12), (0x61, 13), (0x62, 14), (0x63, 15), (0x64, 16), (0x65, 17),
        (0x66, 18), (0x67, 19), (0x9B, 20), (0x9C, 21),
    ),
    "austria": ((0x1D, 0), (0x1E, 1), (0x1F, 2), (0x23, 3), (0x20, 4), (0x21, 5), (0x22, 6)),
    "iceland": ((0x4B, 0), (0x98, 1), (0x7F, 2), (0x80, 3), (0x47, 4), (0x48, 5), (0x49, 6), (0x4A, 7)),
    "japan": ((0x20, 0), (0x21, 1), (0x22, 2)),
}

_TEX_ENTRY_RE = re.compile(
    r'\{\s*"(tex\.[^"]+)"\s*,\s*"([^"]+)"\s*,\s*"([^"]+)"\s*,\s*(\d+)\s*\}'
)
_HEX16_RE = re.compile(r"0x([0-9A-Fa-f]{4})u")


@dataclass(frozen=True)
class TexPageSpec:
    id: str
    retail_tex: str
    retail_palette: str
    page_index: int


@dataclass
class TileSpec:
    x: int
    y: int
    w: int
    h: int
    alpha_mode: str = "opaque"  # "opaque" | "cutout" | "mixed"
    wrap_x: bool = False
    wrap_y: bool = False
    has_zero_index: bool = False
    used_opaque: bool = False
    used_cutout: bool = False
    used_blend: bool = False
    glide_classes: list[int] = field(default_factory=list)
    poly_count: int = 0
    shd_lut: str = ""


def load_tex_catalog(repo_root: Path) -> list[TexPageSpec]:
    """Read the authoritative 164-page catalog directly from port/assets/src/tex_catalog.hpp."""
    src = (repo_root / "port/assets/src/tex_catalog.hpp").read_text(encoding="utf-8")
    specs = [
        TexPageSpec(id=m.group(1), retail_tex=m.group(2), retail_palette=m.group(3), page_index=int(m.group(4)))
        for m in _TEX_ENTRY_RE.finditer(src)
    ]
    if len(specs) != 164:
        raise RuntimeError(f"Expected 164 entries in tex_catalog.hpp, parsed {len(specs)}")
    return specs


def _parse_hex_array_section(text: str, start_marker: str, expected_count: int) -> list[int]:
    idx = text.index(start_marker)
    brace = text.index("{", idx)
    end = text.index("};", brace)
    vals = [int(m.group(1), 16) for m in _HEX16_RE.finditer(text[brace:end])]
    if len(vals) != expected_count:
        raise RuntimeError(f"Expected {expected_count} entries in {start_marker}, got {len(vals)}")
    return vals


def load_glide_tables(repo_root: Path) -> dict[str, Any]:
    """Parse exact 3Dfx Glide material tables from port/ui/src/glide_materials.cpp."""
    text = (repo_root / "port/ui/src/glide_materials.cpp").read_text(encoding="utf-8")
    race_sprite = _parse_hex_array_section(text, "kGlideRaceSpriteBlend", 8 * 16)
    race_track = _parse_hex_array_section(text, "kGlideRaceTrackBlend", 7 * 256)
    menu_sprite = _parse_hex_array_section(text, "kGlideMenuSpriteBlend", 8 * 16)
    menu_track = _parse_hex_array_section(text, "kGlideMenuTrackBlend", 256)
    return {
        "race_sprite": [race_sprite[i * 16 : (i + 1) * 16] for i in range(8)],
        "race_track": [race_track[i * 256 : (i + 1) * 256] for i in range(7)],
        "menu_sprite": [menu_sprite[i * 16 : (i + 1) * 16] for i in range(8)],
        "menu_track": menu_track,
    }


def _classify_tile_64(u_px: float, v_px: float, page: int) -> int:
    col = 0 if u_px < 64 else (1 if u_px < 128 else (2 if u_px < 192 else 3))
    row = 0 if v_px < 64 else (1 if v_px < 128 else (2 if v_px < 192 else 3))
    return (page << 4) + row * 4 + col


def _classify_divspr_42(u_px: float, v_px: float) -> int:
    col = 0 if u_px < 42 else (1 if u_px < 84 else (2 if u_px < 126 else (3 if u_px < 168 else 4)))
    if v_px < 42:
        row = 0
    elif v_px < 84:
        row = 1
    elif v_px < 126:
        row = 2
    elif v_px < 168:
        row = 3
    else:
        row = 4
    if row == 3:
        return 12
    if row == 4:
        return 13
    return min(15, row * 4 + min(3, col))


def resolve_ci(root: Path, rel_posix: str) -> Path:
    cur = root
    for part in rel_posix.split("/"):
        if not part:
            continue
        direct = cur / part
        if direct.exists():
            cur = direct
            continue
        lower = part.lower()
        found = None
        for entry in cur.iterdir():
            if entry.name.lower() == lower:
                found = entry
                break
        if found is None:
            raise FileNotFoundError(f"Asset not found (case-insensitive): {rel_posix} under {root}")
        cur = found
    return cur


def _read_page_indices(data_root: Path, retail_tex: str, page_index: int) -> bytes:
    raw = resolve_ci(data_root, retail_tex).read_bytes()
    off = page_index * 65536
    if off >= len(raw):
        raise ValueError(f"Page {page_index} out of range for {retail_tex} ({len(raw)} bytes)")
    chunk = raw[off : off + 65536]
    if len(chunk) < 65536:
        chunk = chunk + b"\x00" * (65536 - len(chunk))
    return chunk


DIVSPR_ARROW_RECT = (31, 116, 65, 38)


def _build_divspr_rects() -> list[tuple[int, int, int, int]]:
    """Disjoint partition of 256x256 keeping exact 42x42 cells and the unsplit op=8 arrow rect."""
    rects: list[tuple[int, int, int, int]] = []
    for y in (0, 42):
        for x in (0, 42, 84, 126):
            rects.append((x, y, 42, 42))
    for x in (0, 42, 84, 126):
        rects.append((x, 84, 42, 32))
    rects.append((0, 116, 31, 38))       # star flare 1 (op=7, y=117..148)
    rects.append(DIVSPR_ARROW_RECT)      # starting-grid player arrows (op=8, .PAN LUT)
    rects.append((96, 116, 72, 38))
    rects.append((0, 154, 31, 56))       # star flare 2 (op=7, y=155..180)
    rects.append((31, 154, 95, 56))
    rects.append((126, 154, 42, 14))
    rects.append((126, 168, 42, 42))
    rects.append((168, 0, 88, 210))
    rects.append((0, 210, 256, 46))
    return rects


class _PageAccumulator:
    def __init__(self, page_id: str, is_divspr: bool, shd_lut_path: str = "", shd_cells: set[int] | None = None) -> None:
        self.page_id = page_id
        self.is_divspr = is_divspr
        self.shd_lut_path = shd_lut_path
        self.shd_cells = set(shd_cells) if shd_cells else set()
        # For standard pages, track union-find over the 16 64x64 cells [0..15].
        self.parent = list(range(16))
        self.cell_opaque = [False] * 16
        self.cell_cutout = [False] * 16
        self.cell_blend = [False] * 16
        self.cell_wrap_x = [False] * 16
        self.cell_wrap_y = [False] * 16
        self.cell_polys = [0] * 16
        self.cell_glide: list[set[int]] = [set() for _ in range(16)]
        # For DIVSPR pages, track per-rect flags keyed by index in _build_divspr_rects().
        self.div_rects = _build_divspr_rects() if is_divspr else []
        self.div_opaque = [False] * len(self.div_rects)
        self.div_cutout = [False] * len(self.div_rects)
        self.div_blend = [False] * len(self.div_rects)
        self.div_polys = [0] * len(self.div_rects)
        self.div_glide: list[set[int]] = [set() for _ in range(len(self.div_rects))]

    def _find(self, a: int) -> int:
        while self.parent[a] != a:
            self.parent[a] = self.parent[self.parent[a]]
            a = self.parent[a]
        return a

    def _union(self, a: int, b: int) -> None:
        # Never merge a .SHD-indexed cell with a direct-.COL cell.
        if (a in self.shd_cells) != (b in self.shd_cells):
            return
        if a in self.shd_cells or b in self.shd_cells:
            return
        ra, rb = self._find(a), self._find(b)
        if ra != rb:
            self.parent[rb] = ra

    def record_uv(
        self,
        us: list[float],
        vs: list[float],
        is_opaque: bool,
        is_cutout: bool,
        is_blend: bool,
        glide_cls: int | None = None,
    ) -> None:
        u_min, u_max = min(us), max(us)
        v_min, v_max = min(vs), max(vs)
        if self.is_divspr:
            for idx, (rx, ry, rw, rh) in enumerate(self.div_rects):
                if u_max > rx + 0.01 and u_min < rx + rw - 0.01 and v_max > ry + 0.01 and v_min < ry + rh - 0.01:
                    self.div_opaque[idx] |= is_opaque
                    self.div_cutout[idx] |= is_cutout
                    self.div_blend[idx] |= is_blend
                    self.div_polys[idx] += 1
                    if glide_cls is not None:
                        self.div_glide[idx].add(glide_cls)
            return

        wrap_x = (u_min < -0.5) or (u_max > 256.5)
        wrap_y = (v_min < -0.5) or (v_max > 256.5)

        if wrap_x or wrap_y:
            # Wrap-spanning polygons mark wrapped cells without merging the entire page.
            cu0 = 0 if wrap_x else max(0, min(3, int(u_min) // 64))
            cu1 = 3 if wrap_x else max(0, min(3, int(max(0.0, u_max - 1e-3)) // 64))
            cv0 = 0 if wrap_y else max(0, min(3, int(v_min) // 64))
            cv1 = 3 if wrap_y else max(0, min(3, int(max(0.0, v_max - 1e-3)) // 64))
            for cy in range(cv0, cv1 + 1):
                for cx in range(cu0, cu1 + 1):
                    c = cy * 4 + cx
                    self.cell_wrap_x[c] |= wrap_x
                    self.cell_wrap_y[c] |= wrap_y
                    self.cell_opaque[c] |= is_opaque
                    self.cell_cutout[c] |= is_cutout
                    self.cell_blend[c] |= is_blend
                    self.cell_polys[c] += 1
                    if glide_cls is not None:
                        self.cell_glide[c].add(glide_cls)
            return

        # Clamp strictly inside [0, 256] and find overlapped 64x64 base cells.
        # Use a small inset (0.75 texel) so UV edges grazing a 64px border do not force spurious merges.
        u0 = max(0.0, min(255.999, u_min + 0.75 if (u_max - u_min) > 2.0 else u_min))
        u1 = max(u0, min(255.999, u_max - 0.75 if (u_max - u_min) > 2.0 else u_max))
        v0 = max(0.0, min(255.999, v_min + 0.75 if (v_max - v_min) > 2.0 else v_min))
        v1 = max(v0, min(255.999, v_max - 0.75 if (v_max - v_min) > 2.0 else v_max))
        cx0, cx1 = int(u0) // 64, int(u1) // 64
        cy0, cy1 = int(v0) // 64, int(v1) // 64

        cells = [cy * 4 + cx for cy in range(cy0, cy1 + 1) for cx in range(cx0, cx1 + 1)]
        for c in cells:
            self.cell_opaque[c] |= is_opaque
            self.cell_cutout[c] |= is_cutout
            self.cell_blend[c] |= is_blend
            self.cell_polys[c] += 1
            if glide_cls is not None:
                self.cell_glide[c].add(glide_cls)
        # Only union cells if the polygon genuinely spans multiple 64x64 cells (and not a full 4x4 wrap).
        if len(cells) > 1 and len(cells) <= 8:
            for c in cells[1:]:
                self._union(cells[0], c)
        elif len(cells) > 8:
            # Large quads spanning >half a page treat borders as wrap-friendly rather than merging all 16.
            for c in cells:
                self.cell_wrap_x[c] |= (cx1 - cx0) >= 3
                self.cell_wrap_y[c] |= (cy1 - cy0) >= 3

    def _merge_groups_to_disjoint_rects(self) -> list[list[int]]:
        """Close union-find components to rectangular bounding boxes until strictly disjoint."""
        changed = True
        while changed:
            changed = False
            groups: dict[int, list[int]] = {}
            for c in range(16):
                groups.setdefault(self._find(c), []).append(c)
            for root_id, members in list(groups.items()):
                xs = [c % 4 for c in members]
                ys = [c // 4 for c in members]
                x0, x1 = min(xs), max(xs)
                y0, y1 = min(ys), max(ys)
                for cy in range(y0, y1 + 1):
                    for cx in range(x0, x1 + 1):
                        c = cy * 4 + cx
                        if self._find(c) != self._find(root_id):
                            self._union(root_id, c)
                            changed = True
        groups = {}
        for c in range(16):
            groups.setdefault(self._find(c), []).append(c)
        result: list[list[int]] = []
        for members in groups.values():
            if any(c in self.shd_cells for c in members) and len(members) > 1:
                for c in members:
                    result.append([c])
            else:
                result.append(members)
        return sorted(result, key=lambda m: (min(c // 4 for c in m), min(c % 4 for c in m)))

    def finalize(self, raw_indices_64k: bytes, default_glide_for_cell: list[int] | None = None) -> list[TileSpec]:
        tiles: list[TileSpec] = []
        if self.is_divspr:
            for idx, (rx, ry, rw, rh) in enumerate(self.div_rects):
                has_zero = _rect_has_zero(raw_indices_64k, rx, ry, rw, rh)
                g_set = set(self.div_glide[idx])
                if default_glide_for_cell and idx < len(default_glide_for_cell):
                    g_set.add(default_glide_for_cell[idx])
                used_cut = self.div_cutout[idx] or any(c in (2, 3, 4, 5) for c in g_set)
                used_bl = self.div_blend[idx] or any(c in (3, 4, 5) for c in g_set)
                used_op = self.div_opaque[idx]
                tile_shd = (
                    "LEVELS/CANADA/CANADA.PAN"
                    if (rx, ry, rw, rh) == DIVSPR_ARROW_RECT
                    else self.shd_lut_path
                )
                mode = "cutout" if tile_shd else _resolve_alpha_mode(used_op, used_cut or used_bl, has_zero, is_sprite_bank=True)
                tiles.append(
                    TileSpec(
                        x=rx,
                        y=ry,
                        w=rw,
                        h=rh,
                        alpha_mode=mode,
                        wrap_x=False,
                        wrap_y=False,
                        has_zero_index=has_zero,
                        used_opaque=used_op,
                        used_cutout=used_cut,
                        used_blend=used_bl,
                        glide_classes=sorted(g_set),
                        poly_count=self.div_polys[idx],
                        shd_lut=tile_shd,
                    )
                )
            return tiles

        groups = self._merge_groups_to_disjoint_rects()
        for members in groups:
            x0 = min(c % 4 for c in members) * 64
            x1 = (max(c % 4 for c in members) + 1) * 64
            y0 = min(c // 4 for c in members) * 64
            y1 = (max(c // 4 for c in members) + 1) * 64
            w, h = x1 - x0, y1 - y0
            has_zero = _rect_has_zero(raw_indices_64k, x0, y0, w, h)
            used_op = any(self.cell_opaque[c] for c in members)
            used_cut = any(self.cell_cutout[c] for c in members)
            used_bl = any(self.cell_blend[c] for c in members)
            wrap_x = any(self.cell_wrap_x[c] for c in members)
            wrap_y = any(self.cell_wrap_y[c] for c in members)
            polys = sum(self.cell_polys[c] for c in members)
            g_set: set[int] = set()
            for c in members:
                g_set.update(self.cell_glide[c])
                if default_glide_for_cell:
                    g_set.add(default_glide_for_cell[c])
            # Glide class 2 = cutout, 3 = translucent, 4 = additive, 5 = darken
            glide_needs_alpha = any(c in (2, 3, 4, 5) for c in g_set)
            is_sprite_bank = self.page_id.startswith("tex.general.") or (
                self.page_id.startswith("tex.menu_bg.")
                and not self.page_id.startswith("tex.menu_bg.canada.")
                and not self.page_id.startswith("tex.menu_bg.cars.")
            )
            is_shd_track_cell = (
                self.shd_lut_path
                and all(c in self.shd_cells for c in members)
                and (not used_op and not used_cut)
                and (
                    used_bl
                    or (self.page_id == "tex.track.brazil.page.5" and members == [6])
                    or (self.page_id == "tex.track.usa.page.6" and members == [1])
                )
            )
            tile_shd = self.shd_lut_path if (self.shd_lut_path and (is_sprite_bank or is_shd_track_cell)) else ""
            if tile_shd:
                mode = "cutout"
            else:
                mode = _resolve_alpha_mode(
                    used_op,
                    used_cut or used_bl or glide_needs_alpha,
                    has_zero,
                    is_sprite_bank=is_sprite_bank,
                )
            tiles.append(
                TileSpec(
                    x=x0,
                    y=y0,
                    w=w,
                    h=h,
                    alpha_mode=mode,
                    wrap_x=wrap_x,
                    wrap_y=wrap_y,
                    has_zero_index=has_zero,
                    used_opaque=used_op,
                    used_cutout=used_cut,
                    used_blend=used_bl,
                    glide_classes=sorted(g_set),
                    poly_count=polys,
                    shd_lut=tile_shd,
                )
            )
        return tiles


def _rect_has_zero(raw_64k: bytes, x: int, y: int, w: int, h: int) -> bool:
    for row in range(y, y + h):
        base = row * 256 + x
        if 0 in raw_64k[base : base + w]:
            return True
    return False


def _resolve_alpha_mode(
    used_opaque: bool,
    used_alpha: bool,
    has_zero_index: bool,
    is_sprite_bank: bool,
) -> str:
    if not has_zero_index:
        return "opaque"
    if is_sprite_bank:
        return "cutout"
    if used_alpha and used_opaque:
        return "mixed"
    if used_alpha:
        return "cutout"
    return "opaque"


def _scan_plc_msh(
    data_root: Path,
    plc_rel: str,
    msh_rel: str,
    page_id_fn,
    accs: dict[str, _PageAccumulator],
    glide_track_table: list[int] | None = None,
    track_idx: int = -1,
) -> None:
    plc = resolve_ci(data_root, plc_rel).read_bytes()
    msh = resolve_ci(data_root, msh_rel).read_bytes()
    if len(plc) < 4:
        return
    (obj_count,) = struct.unpack_from("<I", plc, 0)
    seen_offsets: set[int] = set()
    for i in range(obj_count):
        off = 4 + i * 20
        if off + 20 > len(plc):
            break
        sub_off = struct.unpack_from("<i", plc, off)[0]
        if sub_off >= 0:
            seen_offsets.add(sub_off)

    for sub_off in sorted(seen_offsets):
        boff = sub_off * 4
        if boff + 8 > len(msh):
            continue
        vcount, pcount = struct.unpack_from("<ii", msh, boff)
        if vcount < 0 or pcount < 0:
            continue
        pbase = boff + 8 + vcount * 12
        if pbase + pcount * 44 > len(msh):
            continue
        for pi in range(pcount):
            header, _vi0, _vi1, _vi2, tu0, tv0, tu1, tv1, tu2, tv2, page_offset = struct.unpack_from(
                "<IIIIiiiiiiI", msh, pbase + pi * 44
            )
            op = header & 0xFF
            if op not in (8, 17, 18, 19, 21, 22, 23):
                continue
            page = page_offset >> 16
            pid = page_id_fn(page)
            if pid not in accs:
                continue
            sub_x = page_offset & 0xFF
            sub_y = (page_offset >> 8) & 0xFF
            us = [sub_x + tu0 / 256.0, sub_x + tu1 / 256.0, sub_x + tu2 / 256.0]
            vs = [sub_y + tv0 / 256.0, sub_y + tv1 / 256.0, sub_y + tv2 / 256.0]
            is_op = op in (17, 21)
            is_cut = op in (18, 22)
            is_bl = op in (8, 19, 23)
            g_cls = None
            if glide_track_table is not None:
                uc = (tu0 + tu1 + tu2) / 3.0 / 256.0
                vc = (tv0 + tv1 + tv2) / 3.0 / 256.0
                tile = _classify_tile_64(uc, vc, page)
                if 0 <= tile < len(glide_track_table):
                    if track_idx == 6 and tile == 0x20:
                        g_cls = 4
                    else:
                        g_cls = glide_track_table[tile] & 0xFF
            accs[pid].record_uv(us, vs, is_op, is_cut, is_bl, g_cls)


def _menu_sheet_to_id(sheet: int) -> str | None:
    if 0 <= sheet < 16:
        return f"tex.menu_bg.canada.page.{sheet}"
    if 16 <= sheet < 23:
        return f"tex.menu_bg.cars.page.{sheet - 16}"
    if 23 <= sheet < 29:
        return f"tex.menu_bg.{GENERAL_NAMES[sheet - 23]}.page.0"
    return None


def _scan_test_pfm(data_root: Path, accs: dict[str, _PageAccumulator], glide: dict[str, Any]) -> None:
    pfm = resolve_ci(data_root, "BALTAZAR/DATA/TEST.PFM").read_bytes()
    pos = 0
    while pos + 8 <= len(pfm):
        tag, length = struct.unpack_from("<II", pfm, pos)
        pos += 8
        if pos + length > len(pfm):
            break
        body = pfm[pos : pos + length]
        pos += length
        if tag == 0x7878696C:  # lixx
            break
        if tag == 0x3230696C:  # li02 triangles (16 bytes each)
            for off in range(0, len(body) - (len(body) % 16), 16):
                u0, v0, u1, v1, u2, v2, s_lo, s_hi = struct.unpack_from("<HHHHHHHH", body, off)
                sheet = s_lo | (s_hi << 16)
                if sheet > 30:
                    sheet = 0
                pid = _menu_sheet_to_id(sheet)
                if pid not in accs:
                    continue
                us = [u0 / 256.0, u1 / 256.0, u2 / 256.0]
                vs = [v0 / 256.0, v1 / 256.0, v2 / 256.0]
                g_cls = None
                if 0 <= sheet < 16:
                    t = _classify_tile_64(sum(us) / 3.0, sum(vs) / 3.0, sheet)
                    if 0 <= t < len(glide["menu_track"]):
                        g_cls = glide["menu_track"][t] & 0xFF
                accs[pid].record_uv(us, vs, is_opaque=True, is_cutout=False, is_blend=False, glide_cls=g_cls)
        elif tag == 0x3330696C:  # li03 quads (16 bytes each)
            for off in range(0, len(body) - (len(body) % 16), 16):
                _hu, _hv, u0, v0, u1, v1, sheet, table = struct.unpack_from("<HHHHHHHH", body, off)
                pid = _menu_sheet_to_id(sheet)
                if pid not in accs:
                    continue
                us = [float(u0), float(u1)]
                vs = [float(v0), float(v1)]
                g_cls = None
                if 23 <= sheet <= 28:
                    row = sheet - 21
                    uc, vc = (u0 + u1) * 0.5, (v0 + v1) * 0.5
                    t = _classify_divspr_42(uc, vc) if sheet == 23 else _classify_tile_64(uc, vc, 0) & 15
                    g_cls = glide["menu_sprite"][row][t] & 0xFF
                is_cut = table == 1
                is_bl = table == 0
                accs[pid].record_uv(us, vs, is_opaque=False, is_cutout=is_cut, is_blend=is_bl, glide_cls=g_cls)


def analyze_all_pages(repo_root: Path, assets_dir: Path) -> dict[str, Any]:
    """Scan all retail meshes/scripts and return a complete 164-page atlas specification."""
    data_root = assets_dir / "data" if (assets_dir / "data").is_dir() else assets_dir
    catalog = load_tex_catalog(repo_root)
    glide = load_glide_tables(repo_root)

    def _make_acc(spec: TexPageSpec) -> _PageAccumulator:
        is_div = spec.id in ("tex.general.divspr", "tex.menu_bg.divspr.page.0")
        if spec.id.startswith("tex.general.") or (
            spec.id.startswith("tex.menu_bg.")
            and not spec.id.startswith("tex.menu_bg.canada.")
            and not spec.id.startswith("tex.menu_bg.cars.")
        ):
            return _PageAccumulator(
                spec.id,
                is_divspr=is_div,
                shd_lut_path="LEVELS/CANADA/CANADA.SHD",
                shd_cells=set(range(16)),
            )
        if spec.id.startswith("tex.track."):
            trk = spec.id.split(".")[2]
            cells = {
                dst & 15
                for dst, _src in TRACK_TFX_COPIES.get(trk, ())
                if (dst >> 4) == spec.page_index
            }
            if cells:
                tu = trk.upper()
                return _PageAccumulator(
                    spec.id,
                    is_divspr=False,
                    shd_lut_path=f"LEVELS/{tu}/{tu}.SHD",
                    shd_cells=cells,
                )
        return _PageAccumulator(spec.id, is_divspr=is_div)

    accs = {spec.id: _make_acc(spec) for spec in catalog}

    # Scan all 7 tracks
    for ti, tname in enumerate(TRACK_NAMES):
        tu = tname.upper()
        _scan_plc_msh(
            data_root,
            f"LEVELS/{tu}/{tu}.PLC",
            f"LEVELS/{tu}/{tu}.MSH",
            lambda p, tn=tname: f"tex.track.{tn}.page.{p}",
            accs,
            glide_track_table=glide["race_track"][ti],
            track_idx=ti,
        )

    # Scan race cars and menu showcase cars
    _scan_plc_msh(
        data_root,
        "CARS/CARS.PLC",
        "CARS/CARS.MSH",
        lambda p: f"tex.cars.page.{p}",
        accs,
    )
    _scan_plc_msh(
        data_root,
        "BALTAZAR/DATA/MENUCAR.PLC",
        "BALTAZAR/DATA/MENUCAR.MSH",
        lambda p: f"tex.menucar.page.{p}",
        accs,
    )

    # Scan TEST.PFM menu backdrop
    _scan_test_pfm(data_root, accs, glide)

    # Finalize all 164 pages with exact index-0 checks and glide defaults.
    pages_out: dict[str, Any] = {}
    counts = {"opaque": 0, "cutout": 0, "mixed": 0, "wrapped_tiles": 0, "merged_tiles": 0}
    for spec in catalog:
        raw_64k = _read_page_indices(data_root, spec.retail_tex, spec.page_index)
        default_glide: list[int] | None = None
        if spec.id.startswith("tex.track."):
            parts = spec.id.split(".")
            ti = TRACK_NAMES.index(parts[2])
            if 0 <= spec.page_index < 16:
                base = spec.page_index * 16
                default_glide = [v & 0xFF for v in glide["race_track"][ti][base : base + 16]]
        elif spec.id.startswith("tex.menu_bg.canada.page."):
            if 0 <= spec.page_index < 16:
                base = spec.page_index * 16
                default_glide = [v & 0xFF for v in glide["menu_track"][base : base + 16]]
        elif spec.id.startswith("tex.general."):
            gname = spec.id.split(".")[2]
            row = 2 + GENERAL_NAMES.index(gname)
            default_glide = [v & 0xFF for v in glide["race_sprite"][row]]
        elif spec.id.startswith("tex.menu_bg.") and not spec.id.startswith("tex.menu_bg.cars."):
            gname = spec.id.split(".")[2]
            row = 2 + GENERAL_NAMES.index(gname)
            default_glide = [v & 0xFF for v in glide["menu_sprite"][row]]

        tiles = accs[spec.id].finalize(raw_64k, default_glide)
        # Validate invariant: strictly disjoint and exact 256x256 coverage.
        cov_area = sum(t.w * t.h for t in tiles)
        if cov_area != 65536:
            raise RuntimeError(f"Atlas partition area mismatch for {spec.id}: {cov_area} != 65536")
        for t in tiles:
            counts[t.alpha_mode] += 1
            if t.wrap_x or t.wrap_y:
                counts["wrapped_tiles"] += 1
            if not accs[spec.id].is_divspr and (t.w > 64 or t.h > 64):
                counts["merged_tiles"] += 1

        pages_out[spec.id] = {
            "id": spec.id,
            "retail_tex": spec.retail_tex,
            "retail_palette": spec.retail_palette,
            "page_index": spec.page_index,
            "is_divspr": accs[spec.id].is_divspr,
            "tiles": [asdict(t) for t in tiles],
        }

    return {
        "schema_version": 1,
        "page_count": len(pages_out),
        "summary": counts,
        "pages": pages_out,
    }
