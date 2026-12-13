"""Build whole production modules with the pinned matching compiler candidate."""
import argparse
import json
import sys
from matching_build import build

if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--profile', choices=['matching'], default='matching')
    parser.add_argument('--source', action='append', help='Complete production module; default all reconstructed modules')
    args = parser.parse_args()
    try:
        manifest = build(sources=args.source)
        data = json.loads(manifest.read_text(encoding='utf-8'))
        sys.exit(1 if any(v['sha256'] is None for v in data['objects'].values()) else 0)
    except (ValueError, OSError) as exc:
        print('[BLOCKED]',exc,file=sys.stderr)
        sys.exit(2)
