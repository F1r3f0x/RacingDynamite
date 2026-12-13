"""Read-only authenticated Windows binary access for inspection and asset tools."""
from pathlib import Path
import hashlib
ROOT = Path(__file__).resolve().parents[1]
TARGET = ROOT / 'Ignition/Ignition/IGN_WIN.EXE'
SHA256 = '7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782'
ROUTINE_SHA256 = 'bed1560d41e6ae198b393b26af425505bdae1eb3fb6f4169f6bb89267019cf8c'
def verify_target(path=TARGET):
    data=Path(path).read_bytes()
    if hashlib.sha256(data).hexdigest()!=SHA256:
        raise ValueError('Authentic IGN_WIN.EXE fingerprint mismatch')
    return data
