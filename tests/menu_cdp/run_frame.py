"""Exercise Menu_CdpDecodeFrame through the menu tick."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from contract import run_cdp


if __name__ == '__main__':
    run_cdp(ROOT, 1)
