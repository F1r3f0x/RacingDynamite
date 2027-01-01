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

from hd_pipeline.atlas_scanner import analyze_all_pages, load_tex_catalog  # noqa: E402
from hd_pipeline.image_ops import (  # noqa: E402
    BeveledGlyphCompositor,
    dilate_rgb_into_transparent,
    erase_car_banner_bitmap_labels,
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

            # Second run with --overwrite must hit SHA-256 cache for all 6 assets.
            res2 = subprocess.run([*cmd, "--overwrite"], check=True, capture_output=True, text=True)
            s2 = json.loads(res2.stdout[res2.stdout.index("{\n") :])
            self.assertEqual(s2["cache_hits"], 6)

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


if __name__ == "__main__":
    unittest.main()
