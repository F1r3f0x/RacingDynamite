#!/usr/bin/env python3
"""Unit and integration tests for the PyTorch HD upscaling & asset pack pipeline."""

from __future__ import annotations

import json
import os
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

import numpy as np
from PIL import Image

REPO_ROOT = Path(__file__).resolve().parent.parent.parent
sys.path.insert(0, str(REPO_ROOT / "port" / "tools"))

from hd_pipeline.atlas_scanner import analyze_all_pages, load_tex_catalog, resolve_ci  # noqa: E402
from hd_pipeline.image_ops import (  # noqa: E402
    BeveledGlyphCompositor,
    compose_tfx_page_indices,
    decode_shd_tile,
    dilate_rgb_into_transparent,
    erase_car_banner_bitmap_labels,
    fit_shd_lut,
    load_col_palette,
    temporal_stabilize_rgb,
    upscale_alpha_mask_sdf,
)


def _find_tools_bin() -> Path | None:
    for rel in ("port/build-rel/racing_dynamite_tools", "port/build-san/racing_dynamite_tools"):
        p = REPO_ROOT / rel
        if p.is_file():
            return p
    return None


class HdPipelineTests(unittest.TestCase):
    def test_dilate_rgb_eliminates_black_halos(self) -> None:
        rgb = np.zeros((16, 16, 3), dtype=np.uint8)
        mask = np.zeros((16, 16), dtype=bool)
        rgb[5:11, 5:11] = (240, 200, 40)
        mask[5:11, 5:11] = True
        dilated = dilate_rgb_into_transparent(rgb, mask)
        # Adjacent transparent pixels must inherit bright gold RGB instead of (0,0,0).
        self.assertGreater(int(dilated[4, 8, 0]), 200)
        self.assertGreater(int(dilated[8, 4, 1]), 160)
        # Interior opaque pixels must stay exact.
        np.testing.assert_array_equal(dilated[6:10, 6:10], rgb[6:10, 6:10])

    def test_upscale_alpha_mask_sdf_preserves_thin_feature(self) -> None:
        mask = np.zeros((16, 16), dtype=np.uint8)
        mask[:, 8] = 255  # 1-texel vertical fence post
        up = upscale_alpha_mask_sdf(mask, scale=4)
        self.assertEqual(up.shape, (64, 64))
        self.assertEqual(int(up[:, 33].min()), 255)
        self.assertEqual(int(up[:, 0].max()), 0)

    def test_erase_car_banner_bitmap_labels(self) -> None:
        rgba = np.zeros((61, 186, 4), dtype=np.uint8)
        rgba[:, :, :3] = (10, 20, 30)
        rgba[:, :, 3] = 255
        # Paint distinct background marker at x=58 and bright bitmap text inside label boxes.
        rgba[:, 58, :] = (100, 110, 120, 255)
        rgba[8:16, 32:54, :] = (255, 255, 0, 255)
        rgba[19:27, 17:55, :] = (255, 255, 0, 255)
        cleaned = erase_car_banner_bitmap_labels(rgba)
        np.testing.assert_array_equal(cleaned[8:16, 32:54], np.broadcast_to((100, 110, 120, 255), (8, 22, 4)))
        np.testing.assert_array_equal(cleaned[19:27, 17:55], np.broadcast_to((100, 110, 120, 255), (8, 38, 4)))
        # Column 58 and pixels right of it stay untouched.
        np.testing.assert_array_equal(cleaned[:, 58:], rgba[:, 58:])

    def test_temporal_stabilize_calms_static_and_preserves_motion(self) -> None:
        base = np.full((16, 16, 3), 100, dtype=np.uint8)
        prev_f = base.copy()
        curr_f = base.copy()
        next_f = base.copy()
        # Small static dither flicker (delta=6 < motion_thresh=18) on left half.
        prev_f[:, :8] = 94
        curr_f[:, :8] = 106
        next_f[:, :8] = 94
        # Fast-moving bright object (delta=155 > motion_thresh=18) only in curr_f on right half.
        curr_f[4:10, 10:14] = 255
        out = temporal_stabilize_rgb(prev_f, curr_f, next_f, weight=0.25, motion_thresh=18.0)
        # Static half moves closer to 100 than curr_f's 106.
        self.assertLess(abs(int(out[2, 2, 0]) - 100), abs(int(curr_f[2, 2, 0]) - 100))
        # Fast-moving object stays exact (255) with zero ghosting.
        self.assertEqual(int(out[6, 12, 0]), 255)
        self.assertEqual(int(out[6, 12, 1]), 255)

    def test_shd_lut_decode_and_tfx_composition(self) -> None:
        assets = REPO_ROOT / "build" / "port-assets"
        data_root = assets / "data"
        if not data_root.is_dir():
            self.skipTest("build/port-assets/data not present")

        # BRAZIL 0x55 (treeline) must decode to deep jungle green via BRAZIL.SHD, not yellow.
        br_pal = load_col_palette(resolve_ci(data_root, "LEVELS/BRAZIL/BRAZIL.COL"))
        br_shd = fit_shd_lut(resolve_ci(data_root, "LEVELS/BRAZIL/BRAZIL.SHD").read_bytes(), br_pal)
        br_tex = resolve_ci(data_root, "LEVELS/BRAZIL/BRAZIL.TEX").read_bytes()
        br_p5 = np.frombuffer(br_tex[5 * 65536 : 6 * 65536], dtype=np.uint8).reshape(256, 256)
        rgb55, mask55 = decode_shd_tile(br_p5[64:128, 64:128], br_shd)
        mean55 = rgb55[mask55].mean(axis=0)
        self.assertGreater(float(mean55[1]), float(mean55[0]) * 2.0, f"BRAZIL 0x55 not green: {mean55}")

        # JAPAN 0x21 (chainlink fence) must mark identity .SHD rows transparent despite zero 0-bytes.
        jp_pal = load_col_palette(resolve_ci(data_root, "LEVELS/JAPAN/JAPAN.COL"))
        jp_shd = fit_shd_lut(resolve_ci(data_root, "LEVELS/JAPAN/JAPAN.SHD").read_bytes(), jp_pal)
        jp_tex = resolve_ci(data_root, "LEVELS/JAPAN/JAPAN.TEX").read_bytes()
        jp_p2 = np.frombuffer(jp_tex[2 * 65536 : 3 * 65536], dtype=np.uint8).reshape(256, 256)
        _rgb21, mask21 = decode_shd_tile(jp_p2[0:64, 64:128], jp_shd)
        self.assertGreater(int((~mask21).sum()), 300, "JAPAN 0x21 must have transparent see-through rows")
        self.assertGreater(int(mask21.sum()), 1000)

        # MENU SMOKE must decode to neutral grey/white smoke, not peach.
        can_pal = load_col_palette(resolve_ci(data_root, "LEVELS/CANADA/CANADA.COL"))
        can_shd = fit_shd_lut(resolve_ci(data_root, "LEVELS/CANADA/CANADA.SHD").read_bytes(), can_pal)
        sm_tex = resolve_ci(data_root, "BALTAZAR/DATA/TEXTURES/SMOKE.TEX").read_bytes()
        sm_p0 = np.frombuffer(sm_tex[:65536], dtype=np.uint8).reshape(256, 256)
        rgb_sm, mask_sm = decode_shd_tile(sm_p0[0:64, 0:64], can_shd)
        mean_sm = rgb_sm[mask_sm].mean(axis=0)
        self.assertLess(abs(float(mean_sm[0]) - float(mean_sm[2])), 30.0, f"SMOKE not neutral: {mean_sm}")

        # Verify DIVSPR arrow decoded with CANADA.PAN yields bright golden-yellow interior + alpha=0 background.
        can_pan = fit_shd_lut(resolve_ci(data_root, "LEVELS/CANADA/CANADA.PAN").read_bytes(), can_pal)
        div_tex = resolve_ci(data_root, "GENERAL/DIVSPR.TEX").read_bytes()
        div_p0 = np.frombuffer(div_tex[:65536], dtype=np.uint8).reshape(256, 256)
        rgb_arr, mask_arr = decode_shd_tile(div_p0[117:153, 31:74], can_pan)
        bright_yellow = (rgb_arr[:, :, 0] > 200) & (rgb_arr[:, :, 1] > 170) & (rgb_arr[:, :, 2] < 30) & mask_arr
        self.assertGreater(int(bright_yellow.sum()), 200, "DIVSPR arrow missing golden-yellow interior")
        self.assertGreater(int((~mask_arr).sum()), 400, "DIVSPR arrow missing transparent background")

        # Verify USA 0xAB (checkered start banner at page 10 cell (192,128)) uses direct .COL (shd_lut == "").
        atlas = analyze_all_pages(REPO_ROOT, assets)
        t_ab = next(
            t
            for t in atlas["pages"]["tex.track.usa.page.10"]["tiles"]
            if t["x"] <= 192 < t["x"] + t["w"] and t["y"] <= 128 < t["y"] + t["h"]
        )
        self.assertEqual(t_ab.get("shd_lut", ""), "", f"USA 0xAB banner must not use .SHD: {t_ab}")

        # Verify compose_tfx_page_indices returns patched bytes iff ../3DFX exists.
        tfx_root = REPO_ROOT.parent / "3DFX"
        if tfx_root.is_dir():
            patched = compose_tfx_page_indices("tex.track.japan.page.2", 2, jp_tex[2 * 65536 : 3 * 65536], tfx_root)
            self.assertIsNotNone(patched)
            self.assertNotEqual(patched, jp_tex[2 * 65536 : 3 * 65536])
            self.assertIsNone(compose_tfx_page_indices("tex.track.japan.page.0", 0, jp_tex[:65536], tfx_root))

    def test_atlas_scanner_retail_invariants(self) -> None:
        assets = REPO_ROOT / "build" / "port-assets"
        if not (assets / "data").is_dir():
            self.skipTest("build/port-assets/data not present")
        catalog = load_tex_catalog(REPO_ROOT)
        self.assertEqual(len(catalog), 164)
        atlas = analyze_all_pages(REPO_ROOT, assets)
        self.assertEqual(atlas["page_count"], 164)

        for pid, page in atlas["pages"].items():
            tiles = page["tiles"]
            self.assertGreater(len(tiles), 0, pid)
            grid = np.zeros((256, 256), dtype=np.uint8)
            for t in tiles:
                x, y, w, h = int(t["x"]), int(t["y"]), int(t["w"]), int(t["h"])
                self.assertGreater(w, 0, pid)
                self.assertGreater(h, 0, pid)
                self.assertGreaterEqual(x, 0, pid)
                self.assertGreaterEqual(y, 0, pid)
                self.assertLessEqual(x + w, 256, pid)
                self.assertLessEqual(y + h, 256, pid)
                self.assertIn(t["alpha_mode"], ("opaque", "cutout", "mixed"), pid)
                # Ensure strictly disjoint tiling.
                self.assertEqual(int(grid[y : y + h, x : x + w].sum()), 0, f"Overlap in {pid}")
                grid[y : y + h, x : x + w] = 1
            self.assertEqual(int(grid.sum()), 65536, f"Incomplete coverage in {pid}")

        # Verify DIVSPR uses exact 42x42 cells.
        for div_id in ("tex.general.divspr", "tex.menu_bg.divspr.page.0"):
            rects = {(t["x"], t["y"], t["w"], t["h"]) for t in atlas["pages"][div_id]["tiles"]}
            self.assertIn((0, 0, 42, 42), rects)
            self.assertIn((42, 0, 42, 42), rects)
            self.assertIn((126, 168, 42, 42), rects)

        # Ensure at least some track tiles are classified cutout/mixed (trees, fences, railings).
        summary = atlas["summary"]
        self.assertGreater(summary["cutout"] + summary["mixed"], 0)
        self.assertGreater(summary["opaque"], 0)

    def test_end_to_end_mini_pack_and_cache(self) -> None:
        assets = REPO_ROOT / "build" / "port-assets"
        tools_bin = _find_tools_bin()
        if not (assets / "data").is_dir() or tools_bin is None:
            self.skipTest("retail assets or racing_dynamite_tools not present")

        scratch = os.environ.get("RACING_BUILD_SCRATCH")
        parent = scratch if scratch and Path(scratch).is_dir() else None
        with tempfile.TemporaryDirectory(dir=parent, prefix="rd-hd-test-") as tmp_str:
            tmp = Path(tmp_str)
            out_pack = tmp / "mini_pack"
            cache_dir = tmp / "cache"
            qa_dir = tmp / "qa"
            only = "ui.logo,ui.car_banner.0,loading.track.0,hud.dial,tex.track.canada.page.0,tex.general.divspr"
            cmd = [
                sys.executable,
                str(REPO_ROOT / "tools" / "build_hd_pack.py"),
                "build",
                "--assets",
                str(assets),
                "--out",
                str(out_pack),
                "--cache-dir",
                str(cache_dir),
                "--qa-dir",
                str(qa_dir),
                "--backend",
                "lanczos",
                "--only",
                only,
                "--tools-bin",
                str(tools_bin),
            ]
            res1 = subprocess.run(cmd, check=True, capture_output=True, text=True)
            s1 = json.loads(res1.stdout[res1.stdout.index("{\n") :])
            self.assertEqual(s1["built_2d"], 4)
            self.assertEqual(s1["built_3d"], 2)
            self.assertEqual(s1["cache_hits"], 0)
            self.assertEqual(s1["qa_summary"]["checked"], 6)

            # Check dimensions & opacity contracts.
            loading = np.asarray(Image.open(out_pack / "loading/track.0.png").convert("RGBA"))
            self.assertEqual(loading.shape, (800, 1280, 4))
            self.assertEqual(int(loading[:, :, 3].min()), 255)
            banner = np.asarray(Image.open(out_pack / "ui/car_banner.0.png").convert("RGBA"))
            self.assertEqual(banner.shape, (244, 744, 4))
            # Verify beveled yellow ACC/TURBO/SPEED/GRIP labels were actually composited.
            lbl_box = banner[28:200, 64:224, :]
            yellow_px = int(((lbl_box[:, :, 0] > 200) & (lbl_box[:, :, 1] > 180) & (lbl_box[:, :, 2] < 80)).sum())
            self.assertGreater(yellow_px, 400, f"car_banner.0 missing beveled stat labels ({yellow_px} px)")
            can0 = np.asarray(Image.open(out_pack / "textures/track/canada/page/0.png").convert("RGBA"))
            self.assertEqual(can0.shape, (1024, 1024, 4))
            divspr = np.asarray(Image.open(out_pack / "textures/general/divspr.png").convert("RGBA"))
            self.assertEqual(divspr.shape, (1024, 1024, 4))
            self.assertLess(int(divspr[:, :, 3].min()), 255)

            # Second run with --overwrite must hit SHA-256 cache for all 6 assets + any 3Dfx variants.
            res2 = subprocess.run([*cmd, "--overwrite"], check=True, capture_output=True, text=True)
            s2 = json.loads(res2.stdout[res2.stdout.index("{\n") :])
            self.assertEqual(s2["cache_hits"], 6 + s1["built_3d_tfx"])

    def test_video_category_and_render_qa(self) -> None:
        assets = REPO_ROOT / "build" / "port-assets"
        tools_bin = _find_tools_bin()
        if not (assets / "data").is_dir() or tools_bin is None:
            self.skipTest("retail assets or racing_dynamite_tools not present")

        scratch = os.environ.get("RACING_BUILD_SCRATCH")
        parent = scratch if scratch and Path(scratch).is_dir() else None
        with tempfile.TemporaryDirectory(dir=parent, prefix="rd-hd-vidtest-") as tmp_str:
            tmp = Path(tmp_str)
            out_pack = tmp / "vid_pack"
            cache_dir = tmp / "cache"
            qa_dir = tmp / "qa"
            cmd = [
                sys.executable,
                str(REPO_ROOT / "tools" / "build_hd_pack.py"),
                "build",
                "--assets",
                str(assets),
                "--out",
                str(out_pack),
                "--cache-dir",
                str(cache_dir),
                "--qa-dir",
                str(qa_dir),
                "--backend",
                "lanczos",
                "--categories",
                "video",
                "--only",
                "video.intro.ign3_2",
                "--tools-bin",
                str(tools_bin),
            ]
            res1 = subprocess.run(cmd, check=True, capture_output=True, text=True)
            s1 = json.loads(res1.stdout[res1.stdout.index("{\n") :])
            self.assertEqual(s1["built_video_clips"], 1)
            self.assertEqual(s1["built_video_frames"], 40)
            self.assertEqual(s1["cache_hits"], 0)
            self.assertEqual(s1["qa_summary"]["video_clips_checked"], 1)
            self.assertEqual(s1["qa_summary"]["video_frames_verified"], 40)
            self.assertTrue((qa_dir / "qa_video_sheet.png").is_file())

            manifest = json.loads((out_pack / "pack.json").read_text(encoding="utf-8"))
            entry = manifest["video"]["video.intro.ign3_2"]
            self.assertEqual(entry["kind"], "png_sequence")
            self.assertEqual(entry["frame_count"], 40)
            f0 = np.asarray(Image.open(out_pack / entry["dir"] / "frame_0000.png").convert("RGBA"))
            self.assertEqual(f0.shape, (800, 1280, 4))
            self.assertEqual(int(f0[:, :, 3].min()), 255)

            res2 = subprocess.run([*cmd, "--overwrite"], check=True, capture_output=True, text=True)
            s2 = json.loads(res2.stdout[res2.stdout.index("{\n") :])
            self.assertEqual(s2["cache_hits"], 40)

            rqa_cmd = [
                sys.executable,
                str(REPO_ROOT / "tools" / "build_hd_pack.py"),
                "render-qa",
                "--assets",
                str(assets),
                "--pack",
                str(out_pack),
                "--qa-dir",
                str(qa_dir),
                "--tools-bin",
                str(tools_bin),
            ]
            rqa = subprocess.run(rqa_cmd, check=False, capture_output=True, text=True)
            self.assertIn(rqa.returncode, (0, 77), rqa.stderr + rqa.stdout)
            if rqa.returncode == 0:
                self.assertTrue((qa_dir / "qa_in_engine_tracks.png").is_file())
                self.assertTrue((qa_dir / "qa_in_engine_menus_intro.png").is_file())

    def test_validate_full_hd_pack_if_built(self) -> None:
        full_pack = REPO_ROOT / "build" / "packs" / "ignition_hd"
        manifest_path = full_pack / "pack.json"
        if not manifest_path.is_file():
            self.skipTest("build/packs/ignition_hd not yet built")
        manifest = json.loads(manifest_path.read_text(encoding="utf-8"))
        self.assertEqual(manifest.get("schema_version"), 1)
        self.assertEqual(len(manifest.get("overrides", {})), 128)
        self.assertEqual(len(manifest.get("textures", {})), 164)
        for sec in ("overrides", "textures"):
            lim = 4096 if sec == "textures" else 8192
            for aid, entry in manifest[sec].items():
                rel = entry["path"] if isinstance(entry, dict) else entry
                p = full_pack / rel
                self.assertTrue(p.is_file() and not p.is_symlink(), f"{aid}: bad file {rel}")
                with Image.open(p) as im:
                    w, h = im.size
                self.assertTrue(1 <= w <= lim and 1 <= h <= lim, f"{aid}: bad dims {w}x{h}")
                if sec == "textures":
                    self.assertEqual((w, h), (1024, 1024), f"{aid}: expected 1024x1024")
        if "video" in manifest:
            self.assertEqual(len(manifest["video"]), 6)
            total_frames = 0
            for aid, entry in manifest["video"].items():
                self.assertEqual(entry.get("kind"), "png_sequence", aid)
                fc = int(entry.get("frame_count", 0))
                self.assertGreater(fc, 0, aid)
                total_frames += fc
                p0 = full_pack / entry["dir"] / "frame_0000.png"
                self.assertTrue(p0.is_file() and not p0.is_symlink(), aid)
                with Image.open(p0) as im:
                    self.assertEqual(im.size, (1280, 800), aid)
            self.assertEqual(total_frames, 522)


if __name__ == "__main__":
    unittest.main()
