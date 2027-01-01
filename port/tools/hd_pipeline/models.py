"""Model registry, atomic weight downloads, and tiled PyTorch/spandrel inference backends."""

from __future__ import annotations

import hashlib
import os
import tempfile
import urllib.request
from dataclasses import dataclass
from pathlib import Path
from typing import Protocol

import numpy as np
from PIL import Image, ImageFilter


@dataclass(frozen=True)
class ModelPreset:
    name: str
    filename: str
    url: str
    description: str


MODEL_PRESETS: dict[str, ModelPreset] = {
    "anime_6b": ModelPreset(
        name="anime_6b",
        filename="RealESRGAN_x4plus_anime_6B.pth",
        url="https://github.com/xinntao/Real-ESRGAN/releases/download/v0.2.2.4/RealESRGAN_x4plus_anime_6B.pth",
        description="Compact 4x RRDB model well-suited for crisp 2D UI, icons, and painted artwork.",
    ),
    "nomos8k_sc": ModelPreset(
        name="nomos8k_sc",
        filename="4xNomos8kSC.pth",
        url="https://github.com/Phhofm/models/releases/download/4xNomos8kSC/4xNomos8kSC.pth",
        description="4x surface/texture super-resolution model for roads, terrain, cars, and foliage.",
    ),
    "realesrgan_x4plus": ModelPreset(
        name="realesrgan_x4plus",
        filename="RealESRGAN_x4plus.pth",
        url="https://github.com/xinntao/Real-ESRGAN/releases/download/v0.1.0/RealESRGAN_x4plus.pth",
        description="General 4x photo/surface RRDB model (optional alternative).",
    ),
}

DEFAULT_MODEL_2D = "anime_6b"
DEFAULT_MODEL_3D = "nomos8k_sc"


def default_models_dir(repo_root: Path) -> Path:
    return repo_root.parent / "runtime" / "hd-upscale-models"


def default_venv_dir(repo_root: Path) -> Path:
    return repo_root.parent / "runtime" / "hd-upscale-venv"


def sha256_file(path: Path) -> str:
    h = hashlib.sha256()
    with path.open("rb") as f:
        for chunk in iter(lambda: f.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()


def ensure_model_weights(name_or_path: str, models_dir: Path) -> Path:
    """Resolve a preset name or explicit model path, downloading preset weights atomically."""
    candidate = Path(name_or_path)
    if candidate.is_file():
        return candidate
    if name_or_path not in MODEL_PRESETS:
        raise ValueError(
            f"Unknown model preset '{name_or_path}' and file not found. "
            f"Available presets: {', '.join(sorted(MODEL_PRESETS))}"
        )
    preset = MODEL_PRESETS[name_or_path]
    models_dir.mkdir(parents=True, exist_ok=True)
    target = models_dir / preset.filename
    if target.is_file() and target.stat().st_size > 1_000_000:
        return target

    print(f"[hd-pipeline] Downloading {preset.filename} -> {target}")
    req = urllib.request.Request(preset.url, headers={"User-Agent": "RacingDynamite-HDPipeline/1.0"})
    fd, tmp_name = tempfile.mkstemp(dir=models_dir, prefix=f".{preset.filename}.", suffix=".tmp")
    os.close(fd)
    tmp_path = Path(tmp_name)
    try:
        with urllib.request.urlopen(req, timeout=60) as resp, tmp_path.open("wb") as out:
            total = int(resp.headers.get("Content-Length", "0") or "0")
            downloaded = 0
            while True:
                chunk = resp.read(1 << 18)
                if not chunk:
                    break
                out.write(chunk)
                downloaded += len(chunk)
            if total > 0 and downloaded != total:
                raise RuntimeError(f"Short download for {preset.filename}: {downloaded}/{total}")
            if downloaded < 1_000_000:
                raise RuntimeError(f"Downloaded file unexpectedly small: {downloaded} bytes")
        tmp_path.replace(target)
    except Exception:
        tmp_path.unlink(missing_ok=True)
        raise
    print(f"[hd-pipeline] Downloaded {preset.filename} ({target.stat().st_size / (1024*1024):.1f} MiB)")
    return target


class UpscaleBackend(Protocol):
    scale: int
    cache_tag: str

    def upscale_rgb(self, rgb: np.ndarray) -> np.ndarray:
        ...


class LanczosTestUpscaler:
    """Deterministic zero-download 4x Lanczos + mild unsharp mask backend for tests/offline runs."""

    def __init__(self, scale: int = 4) -> None:
        self.scale = scale
        self.cache_tag = f"lanczos-{scale}x"

    def upscale_rgb(self, rgb: np.ndarray) -> np.ndarray:
        if rgb.ndim != 3 or rgb.shape[2] != 3 or rgb.dtype != np.uint8:
            raise ValueError(f"Expected uint8 (H, W, 3) RGB array, got {rgb.shape} {rgb.dtype}")
        h, w, _ = rgb.shape
        img = Image.fromarray(rgb, mode="RGB")
        up = img.resize((w * self.scale, h * self.scale), Image.Resampling.LANCZOS)
        up = up.filter(ImageFilter.UnsharpMask(radius=1.0, percent=80, threshold=2))
        return np.asarray(up, dtype=np.uint8)


class SpandrelTorchUpscaler:
    """Tiled PyTorch + spandrel 4x image upscaler (CUDA fp16 with fp32 fallback)."""

    def __init__(
        self,
        weights_path: Path,
        device: str = "auto",
        tile_size: int = 256,
        tile_overlap: int = 16,
        prefer_half: bool = True,
    ) -> None:
        import spandrel
        import torch

        self._torch = torch
        self.weights_path = weights_path.resolve()
        if device == "auto":
            self.device = torch.device("cuda" if torch.cuda.is_available() else "cpu")
        else:
            self.device = torch.device(device)
        self.tile_size = max(64, int(tile_size))
        self.tile_overlap = max(8, int(tile_overlap))

        loader = spandrel.ModelLoader(device=self.device)
        desc = loader.load_from_file(str(self.weights_path))
        if not isinstance(desc, spandrel.ImageModelDescriptor):
            raise TypeError(f"Model {self.weights_path} is not a single-image super-resolution model")
        self._desc = desc
        self.scale = int(desc.scale)
        self._model = desc.model.eval().to(self.device)
        self._use_half = (
            prefer_half and self.device.type == "cuda" and bool(getattr(desc, "supports_half", True))
        )
        if self._use_half:
            try:
                self._model = self._model.half()
            except Exception:
                self._use_half = False
                self._model = self._model.float()

        self.cache_tag = f"spandrel-{self.weights_path.name}-{sha256_file(self.weights_path)[:12]}-{self.scale}x"

    def _run_tensor(self, patch_rgb_u8: np.ndarray) -> np.ndarray:
        torch = self._torch
        arr = np.ascontiguousarray(patch_rgb_u8, dtype=np.float32) / 255.0
        t = torch.from_numpy(arr).permute(2, 0, 1).unsqueeze(0).to(self.device)
        if self._use_half:
            t = t.half()
        with torch.inference_mode():
            try:
                out = self._model(t)
            except RuntimeError:
                if not self._use_half:
                    raise
                self._use_half = False
                self._model = self._model.float()
                out = self._model(t.float())
        out = out.squeeze(0).float().clamp(0.0, 1.0).permute(1, 2, 0).cpu().numpy()
        return np.rint(out * 255.0).astype(np.uint8)

    def upscale_rgb(self, rgb: np.ndarray) -> np.ndarray:
        if rgb.ndim != 3 or rgb.shape[2] != 3 or rgb.dtype != np.uint8:
            raise ValueError(f"Expected uint8 (H, W, 3) RGB array, got {rgb.shape} {rgb.dtype}")
        h, w, _ = rgb.shape
        scale = self.scale

        # Fast path when input fits in a single tile.
        if h <= self.tile_size and w <= self.tile_size:
            return self._run_tensor(rgb)

        out = np.zeros((h * scale, w * scale, 3), dtype=np.uint8)
        stride = max(16, self.tile_size - 2 * self.tile_overlap)
        for y0 in range(0, h, stride):
            y1 = min(h, y0 + stride)
            py0 = max(0, y0 - self.tile_overlap)
            py1 = min(h, y1 + self.tile_overlap)
            for x0 in range(0, w, stride):
                x1 = min(w, x0 + stride)
                px0 = max(0, x0 - self.tile_overlap)
                px1 = min(w, x1 + self.tile_overlap)

                patch = rgb[py0:py1, px0:px1]
                up_patch = self._run_tensor(patch)

                cy0 = (y0 - py0) * scale
                cy1 = cy0 + (y1 - y0) * scale
                cx0 = (x0 - px0) * scale
                cx1 = cx0 + (x1 - x0) * scale
                out[y0 * scale : y1 * scale, x0 * scale : x1 * scale] = up_patch[cy0:cy1, cx0:cx1]
        return out
