#!/usr/bin/env python3
"""Build installable Ignition HD TrueType fonts (color beveled CBDT/CBLC + monochrome vector).

Uses `racing_dynamite_tools --export-font-sheet` to rasterize the exact in-game beveled
glyphs and Ignition retail `.LFT` proportions, then assembles:
  - IgnitionHD-Mono.ttf    : pure monochrome TrueType vector outlines (usable anywhere & in packs)
  - IgnitionHD-Beveled.ttf : color OpenType/TrueType font (CBDT/CBLC PNG bitmaps + glyf fallback)
  - (with --all-styles)    : IgnitionHD-Beveled-Dark.ttf and IgnitionHD-Beveled-Grey.ttf
"""

from __future__ import annotations

import argparse
import json
import os
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

from fontTools.fontBuilder import FontBuilder
from fontTools.pens.cu2quPen import Cu2QuPen
from fontTools.pens.recordingPen import DecomposingRecordingPen
from fontTools.pens.transformPen import TransformPen
from fontTools.pens.ttGlyphPen import TTGlyphPen
from fontTools.ttLib import TTFont, newTable
from fontTools.ttLib.tables.C_B_D_T_ import cbdt_bitmap_format_17
from fontTools.ttLib.tables.E_B_L_C_ import (
    BitmapSizeTable,
    SbitLineMetrics,
    SmallGlyphMetrics,
    Strike,
    eblc_index_sub_table_1,
)


def find_tools_bin(explicit: str | None) -> Path:
    if explicit:
        p = Path(explicit)
        if not p.is_file():
            raise SystemExit(f"Tools binary not found: {p}")
        return p
    for cand in (
        Path("port/build-rel/racing_dynamite_tools"),
        Path("port/build-san/racing_dynamite_tools"),
    ):
        if cand.is_file():
            return cand
    raise SystemExit(
        "Could not find racing_dynamite_tools. Build it first or pass --tools-bin PATH."
    )


def build_base_font(
    metrics: dict,
    family_name: str,
    ps_name: str,
    description: str,
) -> tuple[TTFont, list[str]]:
    src_font = TTFont(metrics["source_ttf"])
    src_upm = int(src_font["head"].unitsPerEm)
    src_cmap = src_font.getBestCmap() or {}
    src_glyph_set = src_font.getGlyphSet()
    is_cff = ("CFF " in src_font) or ("CFF2" in src_font)

    upm = 1000
    cell_h = int(metrics["cell_height"])
    baseline_px = float(metrics["baseline"])
    cap_h_px = float(metrics["cap_height"])
    k = upm / float(cell_h)
    ft_scale = (64.0 * 128.0) / float(src_upm)

    ascender = int(round(baseline_px * k))
    descender = -(upm - ascender)
    cap_h_upm = int(round(cap_h_px * k))
    space_adv = max(1, int(round(float(metrics["space_advance"]) * k)))

    glyph_entries = sorted(metrics["glyphs"], key=lambda g: int(g["codepoint"]))
    bitmap_names: list[str] = []
    glyph_order = [".notdef", "space"]
    cmap: dict[int, str] = {0x20: "space"}
    glyf_dict: dict[str, object] = {}
    hmtx_dict: dict[str, tuple[int, int]] = {}

    # Empty .notdef and space
    notdef_pen = TTGlyphPen(None)
    notdef_pen.moveTo((100, 0))
    notdef_pen.lineTo((100, cap_h_upm))
    notdef_pen.lineTo((500, cap_h_upm))
    notdef_pen.lineTo((500, 0))
    notdef_pen.closePath()
    glyf_dict[".notdef"] = notdef_pen.glyph()
    hmtx_dict[".notdef"] = (600, 100)

    glyf_dict["space"] = TTGlyphPen(None).glyph()
    hmtx_dict["space"] = (space_adv, 0)

    for g in glyph_entries:
        cp = int(g["codepoint"])
        gname = f"uni{cp:04X}"
        glyph_order.append(gname)
        bitmap_names.append(gname)
        cmap[cp] = gname

        adv_upm = max(1, int(round(float(g["advance"]) * k)))
        src_name = src_cmap.get(cp)
        tt_pen = TTGlyphPen(None)
        if src_name and src_name in src_glyph_set:
            sx = float(g["sx"])
            sy = float(g["sy"])
            left = float(g["left"])
            top = float(g["top"])
            src_xmin = float(g["source_xmin"])
            src_ymax = float(g["source_ymax"])
            xx = sx * ft_scale * k
            yy = sy * ft_scale * k
            dx = (left - src_xmin * sx) * k
            dy = (baseline_px - top - src_ymax * sy) * k
            target_pen = Cu2QuPen(tt_pen, max_err=1.0, reverse_direction=False) if is_cff else tt_pen
            tpen = TransformPen(target_pen, (xx, 0.0, 0.0, yy, dx, dy))
            dpen = DecomposingRecordingPen(src_glyph_set)
            src_glyph_set[src_name].draw(dpen)
            dpen.replay(tpen)
        glyph = tt_pen.glyph()
        glyph.recalcBounds(None)
        lsb = int(glyph.xMin) if glyph.numberOfContours > 0 else 0
        glyf_dict[gname] = glyph
        hmtx_dict[gname] = (adv_upm, lsb)

    src_font.close()

    fb = FontBuilder(upm, isTTF=True)
    fb.setupGlyphOrder(glyph_order)
    fb.setupCharacterMap(cmap)
    fb.setupGlyf(glyf_dict)
    fb.setupHorizontalMetrics(hmtx_dict)
    fb.setupHorizontalHeader(ascent=ascender, descent=descender)
    fb.setupNameTable(
        {
            "familyName": family_name,
            "styleName": "Bold",
            "uniqueFontIdentifier": f"RacingDynamite-{ps_name}-1.0",
            "fullName": f"{family_name} Bold",
            "version": "Version 1.000",
            "psName": ps_name,
            "description": description,
        }
    )
    fb.setupOS2(
        sTypoAscender=ascender,
        sTypoDescender=descender,
        sTypoLineGap=0,
        usWinAscent=ascender,
        usWinDescent=max(0, -descender),
        sCapHeight=cap_h_upm,
        usWeightClass=700,
        fsSelection=0x0020,  # Bold
        achVendID="RDYN",
    )
    fb.setupHead(unitsPerEm=upm, macStyle=1)  # Bold bit matches fsSelection
    fb.setupPost()
    return fb.font, bitmap_names


def attach_cbdt_cblc(tt: TTFont, metrics: dict, style_dir: Path, bitmap_names: list[str]) -> None:
    cell_h = int(metrics["cell_height"])
    baseline_px = int(round(float(metrics["baseline"])))
    asc_px = min(127, max(1, baseline_px))
    desc_px = max(-128, min(0, baseline_px - cell_h))

    glyph_by_name = {f"uni{int(g['codepoint']):04X}": g for g in metrics["glyphs"]}
    max_w = max(int(g["width"]) for g in metrics["glyphs"])

    cblc = newTable("CBLC")
    cblc.version = 3.0
    cblc.strikes = []

    cbdt = newTable("CBDT")
    cbdt.version = 3.0
    cbdt.strikeData = []

    strike = Strike()
    bst = BitmapSizeTable()
    bst.indexSubTableArrayOffset = 0
    bst.indexTablesSize = 0
    bst.numberOfIndexSubTables = 0
    bst.colorRef = 0

    for attr in ("hori", "vert"):
        lm = SbitLineMetrics()
        lm.ascender = asc_px
        lm.descender = desc_px
        lm.widthMax = min(255, max_w)
        lm.caretSlopeNumerator = 1
        lm.caretSlopeDenominator = 0
        lm.caretOffset = 0
        lm.minOriginSB = 0
        lm.minAdvanceSB = 0
        lm.maxBeforeBL = asc_px
        lm.minAfterBL = desc_px
        lm.pad1 = 0
        lm.pad2 = 0
        setattr(bst, attr, lm)

    bst.startGlyphIndex = 0
    bst.endGlyphIndex = 0
    bst.ppemX = min(255, cell_h)
    bst.ppemY = min(255, cell_h)
    bst.bitDepth = 32
    bst.flags = 1

    sub = eblc_index_sub_table_1(b"", tt)
    sub.indexFormat = 1
    sub.imageFormat = 17
    sub.names = list(bitmap_names)

    strike.bitmapSizeTable = bst
    strike.indexSubTables = [sub]
    cblc.strikes.append(strike)

    strike_data: dict[str, cbdt_bitmap_format_17] = {}
    for gname in bitmap_names:
        g = glyph_by_name[gname]
        png_path = style_dir / f"{g['hex']}.png"
        png_bytes = png_path.read_bytes()
        bmp = cbdt_bitmap_format_17(b"", tt)
        m = SmallGlyphMetrics()
        m.height = min(255, int(g["height"]))
        m.width = min(255, int(g["width"]))
        m.BearingX = 0
        m.BearingY = asc_px
        m.Advance = min(255, int(g["advance"]))
        bmp.metrics = m
        bmp.imageData = png_bytes
        strike_data[gname] = bmp

    cbdt.strikeData.append(strike_data)
    tt["CBLC"] = cblc
    tt["CBDT"] = cbdt


def verify_ttf(path: Path, expect_color: bool) -> None:
    font = TTFont(path)
    try:
        assert "glyf" in font and "cmap" in font
        if expect_color:
            assert "CBDT" in font and "CBLC" in font
    finally:
        font.close()


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--out-dir", required=True, help="Directory to write generated .ttf files")
    parser.add_argument("--tools-bin", help="Path to racing_dynamite_tools executable")
    parser.add_argument("--assets", default="build/port-assets", help="Retail assets directory")
    parser.add_argument("--source-ttf", help="Optional custom source bold TTF/OTF")
    parser.add_argument("--scale", type=int, default=8, help="Raster scale 2..10 (default: 8)")
    parser.add_argument("--all-styles", action="store_true", help="Also build Dark and Grey color TTFs")
    parser.add_argument("--keep-sheets", action="store_true", help="Copy PNG contact sheets to --out-dir")
    parser.add_argument("--glyphs-dir", help="Reuse an existing --export-font-sheet directory")
    args = parser.parse_args()

    if args.scale < 2 or args.scale > 10:
        raise SystemExit("--scale must be between 2 and 10 (keeps CBDT metrics within uint8/int8)")

    out_dir = Path(args.out_dir)
    out_dir.mkdir(parents=True, exist_ok=True)

    scratch_root = os.environ.get("RACING_BUILD_SCRATCH") or None
    temp_ctx = None
    if args.glyphs_dir:
        glyphs_dir = Path(args.glyphs_dir)
    else:
        tools_bin = find_tools_bin(args.tools_bin)
        temp_ctx = tempfile.TemporaryDirectory(prefix="rd-font-export-", dir=scratch_root)
        glyphs_dir = Path(temp_ctx.name) / "sheet"
        cmd = [
            str(tools_bin),
            "--assets",
            str(args.assets),
            "--export-font-sheet",
            str(glyphs_dir),
            "--font-scale",
            str(args.scale),
        ]
        if args.source_ttf:
            cmd += ["--font-ttf", args.source_ttf]
        subprocess.run(cmd, check=True)

    try:
        metrics = json.loads((glyphs_dir / "metrics.json").read_text(encoding="utf-8"))

        # 1. Monochrome vector TTF
        mono_tt, bitmap_names = build_base_font(
            metrics,
            family_name="Ignition HD Mono",
            ps_name="IgnitionHD-Mono",
            description="Ignition HD monochrome vector font with retail glyph proportions.",
        )
        mono_path = out_dir / "IgnitionHD-Mono.ttf"
        mono_tt.save(mono_path)
        mono_tt.close()
        verify_ttf(mono_path, expect_color=False)
        written = [mono_path]

        # 2. Color beveled CBDT/CBLC TTF(s) with monochrome glyf fallback
        styles = [("lite", "Ignition HD Beveled", "IgnitionHD-Beveled", "IgnitionHD-Beveled.ttf")]
        if args.all_styles:
            styles.extend(
                [
                    (
                        "dark",
                        "Ignition HD Beveled Dark",
                        "IgnitionHD-Beveled-Dark",
                        "IgnitionHD-Beveled-Dark.ttf",
                    ),
                    (
                        "grey",
                        "Ignition HD Beveled Grey",
                        "IgnitionHD-Beveled-Grey",
                        "IgnitionHD-Beveled-Grey.ttf",
                    ),
                ]
            )

        for style_key, family, ps_name, filename in styles:
            color_tt, color_names = build_base_font(
                metrics,
                family_name=family,
                ps_name=ps_name,
                description=f"Ignition HD metallic beveled color font ({style_key} style) with monochrome fallback.",
            )
            attach_cbdt_cblc(color_tt, metrics, glyphs_dir / "glyphs" / style_key, color_names)
            color_path = out_dir / filename
            color_tt.save(color_path)
            color_tt.close()
            verify_ttf(color_path, expect_color=True)
            written.append(color_path)

        if args.keep_sheets:
            for style_key in ("lite", "dark", "grey"):
                src_sheet = glyphs_dir / f"beveled_{style_key}_sheet.png"
                if src_sheet.is_file():
                    shutil.copy2(src_sheet, out_dir / src_sheet.name)

        for p in written:
            print(f"Wrote {p} ({p.stat().st_size} bytes)")
    finally:
        if temp_ctx is not None:
            temp_ctx.cleanup()
    return 0


if __name__ == "__main__":
    sys.exit(main())
