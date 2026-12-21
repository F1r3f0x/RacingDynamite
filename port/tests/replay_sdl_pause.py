"""Verify Spanish SDL overlays against Windows layers over a common live race."""
from functools import lru_cache, partial
from pathlib import Path
import os
import tempfile

from replay_pause_pixels import DATA, oracle, styles
from replay_presentation import display, play


def check_overlays(render, width, height, captures):
    # F12 sees the composited frame. Where the original shade LUT depends on
    # the scene, intersect the possible underlying colors across all captures.
    # This requires one consistent frozen race pixel for every menu state.
    pan = (DATA / 'LEVELS/CANADA/CANADA.PAN').read_bytes()

    @lru_cache(None)
    def backgrounds(src, result):
        row = pan[src*256:src*256+256]
        return sum(1 << i for i, v in enumerate(row) if v == result)

    left, top = width//2 - 160, height//2 - 50
    first = captures[0][2][786:]
    possible = [(1 << 256) - 1] * 32000
    for selection, prompt, image in captures:
        pixels = image[786:]
        assert len(pixels) == width*height
        assert image[:786] == captures[0][2][:786]
        layer = render(width, height, 3, selection, prompt, 0, 3)[:32000]
        for y in range(height):
            row = y * width
            if not top <= y < top + 100:
                assert pixels[row:row+width] == first[row:row+width]
                continue
            assert pixels[row:row+left] == first[row:row+left]
            assert pixels[row+left+320:row+width] == first[row+left+320:row+width]
            for x in range(320):
                i = (y - top)*320 + x
                color = pixels[row+left+x]
                if not prompt:
                    mask = backgrounds(layer[i], color)
                elif 35 <= y-top < 69:
                    mask = backgrounds(layer[i-35*320], color)
                else:
                    mask = 1 << color
                possible[i] &= mask
                assert possible[i], (width, height, selection, prompt, x+left, y, color)
    print(f'Checked Spanish pause and both prompts over the same {width}x{height} race scene')


def compare(render, tap, capture, w, h, initial):
    images = [(0, 0, initial)]
    for selection, prompt in [(1, 2), (2, 1)]:
        tap('Down')
        images.append((selection, 0, capture()))
        tap('Return')
        images.append((selection, prompt, capture()))
        tap('Escape')
    tap('Up')
    tap('Up')
    assert capture() == initial
    check_overlays(render, w, h, images)


if __name__ == '__main__':
    render = oracle(styles())
    with tempfile.TemporaryDirectory(dir=os.environ['RACING_BUILD_SCRATCH']) as tmp:
        folder = Path(tmp)
        with display(folder, 'xwayland') as screen:
            play(folder, screen, partial(compare, render))
