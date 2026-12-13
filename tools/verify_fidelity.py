"""Audit authenticated inventory and matching evidence; behavioral history is separate."""
import json
import sys
from windows_tracking import audit

if __name__ == '__main__':
    try:
        data=audit()
        print(json.dumps(data['summary'],indent=2))
    except (ValueError,OSError,KeyError) as exc:
        print('[FAIL]',exc,file=sys.stderr)
        sys.exit(1)
