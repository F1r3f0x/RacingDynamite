"""Exercise Audio_MixVoiceIntoBuffer via the public voice mixer and native pool tick."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from contract import run_mix


if __name__ == '__main__':
    run_mix(ROOT, 0)
