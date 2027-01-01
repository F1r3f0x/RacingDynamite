#!/usr/bin/env python3
"""PyTorch HD upscaling & asset pack generator for Racing Dynamite (Ignition 1997).

Subcommands:
  bootstrap      Create ../runtime/hd-upscale-venv (PyTorch + spandrel) & download 4x weights.
  analyze-atlas  Scan retail .PLC/.MSH, TEST.PFM, and glide_materials into an atlas map JSON.
  build          Export retail assets and build a 4x HD asset pack with SHA-256 caching.
  qa             Generate QA metrics and side-by-side contact sheets for a built HD pack.
  render-qa      Render offscreen OpenGL 3.3 in-engine comparison sheets across tracks/menus/intro.
"""

from __future__ import annotations

import argparse
import json
import os
import shutil
import subprocess
import sys
from pathlib import Path

REPO_ROOT = Path(__file__).resolve().parent.parent


def _venv_python() -> Path:
    return REPO_ROOT.parent / "runtime" / "hd-upscale-venv" / "bin" / "python"


def _maybe_reexec_into_venv(argv: list[str]) -> None:
    if len(argv) < 2 or argv[1] == "bootstrap":
        return
    if os.environ.get("RD_HD_PIPELINE_NO_REEXEC") == "1":
        return
    vp = _venv_python()
    if not vp.is_file():
        return
    if Path(sys.executable).resolve() == vp.resolve():
        return
    env = os.environ | {"RD_HD_PIPELINE_NO_REEXEC": "1"}
    os.execve(str(vp), [str(vp), str(Path(__file__).resolve()), *argv[1:]], env)


def _ensure_import_path() -> None:
    p = str(REPO_ROOT / "port" / "tools")
    if p not in sys.path:
        sys.path.insert(0, p)


def cmd_bootstrap(args: argparse.Namespace) -> int:
    _ensure_import_path()
    venv_dir = REPO_ROOT.parent / "runtime" / "hd-upscale-venv"
    venv_py = venv_dir / "bin" / "python"
    uv = shutil.which("uv")
    if not uv:
        raise SystemExit("uv is required for bootstrap (not found on PATH).")

    if not venv_py.is_file():
        print(f"[bootstrap] Creating isolated Python 3.13 venv at {venv_dir}")
        subprocess.run([uv, "venv", "--python", "3.13", str(venv_dir)], check=True)

    print("[bootstrap] Installing torch, torchvision, spandrel, pillow, numpy, scipy, opencv-python-headless")
    subprocess.run(
        [
            uv,
            "pip",
            "install",
            "--python",
            str(venv_py),
            "torch",
            "torchvision",
            "spandrel",
            "pillow",
            "numpy",
            "scipy",
            "opencv-python-headless",
        ],
        check=True,
    )

    from hd_pipeline.models import DEFAULT_MODEL_2D, DEFAULT_MODEL_3D, default_models_dir, ensure_model_weights

    models_dir = Path(args.models_dir) if args.models_dir else default_models_dir(REPO_ROOT)
    for preset in (args.model_2d or DEFAULT_MODEL_2D, args.model_3d or DEFAULT_MODEL_3D):
        ensure_model_weights(preset, models_dir)

    subprocess.run(
        [
            str(venv_py),
            "-c",
            (
                "import torch, spandrel; "
                "print('torch:', torch.__version__, 'cuda:', torch.cuda.is_available(), "
                "'device:', torch.cuda.get_device_name(0) if torch.cuda.is_available() else 'cpu', "
                "'spandrel:', spandrel.__version__)"
            ),
        ],
        check=True,
    )
    print("[bootstrap] Ready.")
    return 0


def cmd_analyze_atlas(args: argparse.Namespace) -> int:
    _ensure_import_path()
    from hd_pipeline.atlas_scanner import analyze_all_pages

    result = analyze_all_pages(REPO_ROOT, Path(args.assets))
    if args.out:
        out_path = Path(args.out)
        out_path.parent.mkdir(parents=True, exist_ok=True)
        out_path.write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")
        print(f"Wrote atlas map ({result['page_count']} pages) -> {out_path}")
    print(json.dumps(result["summary"], indent=2))
    return 0


def cmd_build(args: argparse.Namespace) -> int:
    _ensure_import_path()
    from hd_pipeline.builder import BuildOptions, build_hd_pack

    cats = tuple(c.strip() for c in args.categories.split(",") if c.strip())
    only = tuple(p.strip() for p in (args.only.split(",") if args.only else []) if p.strip())
    opts = BuildOptions(
        repo_root=REPO_ROOT,
        assets_dir=Path(args.assets),
        out_dir=Path(args.out),
        pack_id=args.pack_id,
        pack_name=args.pack_name,
        categories=cats,
        only_patterns=only,
        backend=args.backend,
        device=args.device,
        model_2d=args.model_2d,
        model_3d=args.model_3d,
        model_video=args.model_video,
        models_dir=Path(args.models_dir) if args.models_dir else None,
        cache_dir=Path(args.cache_dir) if args.cache_dir else None,
        qa_dir=Path(args.qa_dir) if args.qa_dir else None,
        tools_bin=Path(args.tools_bin) if args.tools_bin else None,
        dedither_2d=args.dedither_2d,
        dedither_3d=args.dedither_3d,
        dedither_video=args.dedither_video,
        temporal_weight=args.temporal_weight,
        motion_thresh=args.motion_thresh,
        color_match=args.color_match,
        pad=args.pad,
        overwrite=args.overwrite,
        use_cache=not args.no_cache,
        tile_size=args.tile_size,
        tile_overlap=args.tile_overlap,
        tfx_dir=Path(args.tfx_dir) if args.tfx_dir else None,
        include_tfx=not args.no_tfx,
    )
    summary = build_hd_pack(opts)
    print(json.dumps(summary, indent=2))
    return 0


def cmd_qa(args: argparse.Namespace) -> int:
    _ensure_import_path()
    from hd_pipeline.atlas_scanner import analyze_all_pages
    from hd_pipeline.qa import run_qa

    atlas_map = analyze_all_pages(REPO_ROOT, Path(args.assets)) if args.assets else None
    report = run_qa(
        Path(args.pack),
        ref_2d_dir=Path(args.ref_2d) if args.ref_2d else None,
        ref_tex_dir=Path(args.ref_tex) if args.ref_tex else None,
        ref_media_dir=Path(args.ref_media) if args.ref_media else None,
        atlas_map=atlas_map,
        qa_dir=Path(args.qa_dir),
    )
    print(json.dumps(report["summary"], indent=2))
    if report["errors"]:
        print("ERRORS:", report["errors"], file=sys.stderr)
        return 1
    return 0


def cmd_render_qa(args: argparse.Namespace) -> int:
    _ensure_import_path()
    from hd_pipeline.qa import run_in_engine_qa

    rc, report = run_in_engine_qa(
        REPO_ROOT,
        Path(args.assets),
        Path(args.pack),
        Path(args.qa_dir),
        tools_bin=Path(args.tools_bin) if args.tools_bin else None,
    )
    print(json.dumps(report, indent=2))
    return rc


def main(argv: list[str] | None = None) -> int:
    argv = list(sys.argv if argv is None else argv)
    _maybe_reexec_into_venv(argv)

    parser = argparse.ArgumentParser(description=__doc__)
    sub = parser.add_subparsers(dest="command", required=True)

    p_boot = sub.add_parser("bootstrap", help="Provision PyTorch + spandrel venv and download models")
    p_boot.add_argument("--models-dir", help="Override model cache directory")
    p_boot.add_argument("--model-2d", default="anime_6b", help="2D model preset (default: anime_6b)")
    p_boot.add_argument("--model-3d", default="nomos8k_sc", help="3D model preset (default: nomos8k_sc)")
    p_boot.set_defaults(func=cmd_bootstrap)

    p_atlas = sub.add_parser("analyze-atlas", help="Scan retail .MSH/.PLC/TEST.PFM atlas layout")
    p_atlas.add_argument("--assets", default="build/port-assets", help="Retail assets directory")
    p_atlas.add_argument("--out", help="Write full atlas JSON to this path")
    p_atlas.set_defaults(func=cmd_analyze_atlas)

    p_build = sub.add_parser("build", help="Build a 4x HD asset pack")
    p_build.add_argument("--assets", default="build/port-assets", help="Retail assets directory")
    p_build.add_argument("--out", default="build/packs/ignition_hd", help="Output pack directory")
    p_build.add_argument("--pack-id", default="ignition_hd", help="Manifest pack id")
    p_build.add_argument("--pack-name", default="Ignition HD Remaster (4x)", help="Manifest pack name")
    p_build.add_argument("--categories", default="ui,hud,loading,textures,video", help="Comma-separated categories")
    p_build.add_argument("--only", help="Optional comma-separated glob filters on Asset IDs")
    p_build.add_argument("--backend", choices=("spandrel", "lanczos"), default="spandrel")
    p_build.add_argument("--device", choices=("auto", "cuda", "cpu"), default="auto")
    p_build.add_argument("--model-2d", default="anime_6b", help="2D preset name or .pth/.safetensors path")
    p_build.add_argument("--model-3d", default="nomos8k_sc", help="3D preset name or .pth/.safetensors path")
    p_build.add_argument("--model-video", help="Intro video preset name or path (defaults to --model-2d)")
    p_build.add_argument("--models-dir", help="Override model cache directory")
    p_build.add_argument("--cache-dir", help="Override SHA-256 disk cache directory")
    p_build.add_argument("--qa-dir", help="Generate QA report & contact sheets in this directory")
    p_build.add_argument("--tools-bin", help="Path to racing_dynamite_tools executable")
    p_build.add_argument("--dedither-2d", type=float, default=0.40)
    p_build.add_argument("--dedither-3d", type=float, default=0.45)
    p_build.add_argument("--dedither-video", type=float, default=0.30)
    p_build.add_argument("--temporal-weight", type=float, default=0.25)
    p_build.add_argument("--motion-thresh", type=float, default=18.0)
    p_build.add_argument("--color-match", type=float, default=0.65)
    p_build.add_argument("--pad", type=int, default=12)
    p_build.add_argument("--tile-size", type=int, default=256)
    p_build.add_argument("--tile-overlap", type=int, default=16)
    p_build.add_argument("--no-cache", action="store_true")
    p_build.add_argument("--overwrite", action="store_true")
    p_build.add_argument("--tfx-dir", help="Optional 3Dfx .TFX patch root for 4x tfx_path variants")
    p_build.add_argument("--no-tfx", action="store_true", help="Skip generating 3Dfx tfx_path variants")
    p_build.set_defaults(func=cmd_build)

    p_qa = sub.add_parser("qa", help="Run QA checks and contact sheets on an existing pack")
    p_qa.add_argument("--pack", required=True, help="Built HD pack directory")
    p_qa.add_argument("--assets", help="Retail assets directory (for wrap-seam checks)")
    p_qa.add_argument("--ref-2d", help="Exported retail 2D directory")
    p_qa.add_argument("--ref-tex", help="Exported retail .TEX PNG directory")
    p_qa.add_argument("--ref-media", help="Exported retail media directory (for intro video QA)")
    p_qa.add_argument("--qa-dir", required=True, help="Output directory for QA report and sheets")
    p_qa.set_defaults(func=cmd_qa)

    p_rqa = sub.add_parser("render-qa", help="Render offscreen GL 3.3 in-engine comparison sheets")
    p_rqa.add_argument("--assets", default="build/port-assets", help="Retail assets directory")
    p_rqa.add_argument("--pack", required=True, help="Built HD pack directory")
    p_rqa.add_argument("--qa-dir", required=True, help="Output directory for frames, report, and sheets")
    p_rqa.add_argument("--tools-bin", help="Path to racing_dynamite_tools executable")
    p_rqa.set_defaults(func=cmd_render_qa)

    args = parser.parse_args(argv[1:])
    return int(args.func(args))


if __name__ == "__main__":
    raise SystemExit(main())
