"""Manage CDEmu virtual CD-ROM mounting, Wine MCI CD-DA probing, and asset/music extraction."""
import argparse
import ctypes
import fcntl
import hashlib
import json
import os
from pathlib import Path
import re
import shlex
import shutil
import struct
import subprocess
import sys
import wave

ROOT = Path(__file__).resolve().parents[1]
DEFAULT_CUE = ROOT.parent / 'instaladores/IGNITION.CUE'
DEFAULT_DATA_DISC = ROOT.parent / 'instaladores/extraido-linux/data/game.gog'
DEFAULT_OUT = ROOT / 'build/port-assets'
DEFAULT_PREFIX = ROOT / 'build/play-wine'
DIAG_BIN_DIR = ROOT / 'build/diag-bin'
SECTOR_SIZE = 2352
FRAMES_PER_SEC = 75

CDROMREADTOCHDR = 0x5305
CDROMREADTOCENTRY = 0x5306
CDROM_MSF = 0x02
CDROM_LEADOUT = 0xAA

EXPECTED_DATA_DISC_SHA256 = 'c807b05a06b8e0ec2b4efc72e07d98e31db62b79d60c51e186b968bb8d3fc179'
EXPECTED_BIN_SHA256 = 'a97c7dba325824a8f6db27100dd745dad6b598af71d8068f4b0d0718dd3b44a1'

_CUE_FILE_RE = re.compile(r'^\s*FILE\s+"([^"]+)"\s+(\S+)', re.IGNORECASE)
_CUE_TRACK_RE = re.compile(r'^\s*TRACK\s+(\d+)\s+(\S+)', re.IGNORECASE)
_CUE_INDEX_RE = re.compile(r'^\s*INDEX\s+(\d+)\s+(\d+):(\d+):(\d+)', re.IGNORECASE)
_CUE_PREGAP_RE = re.compile(r'^\s*PREGAP\s+(\d+):(\d+):(\d+)', re.IGNORECASE)

MCI_PROBE_C = r'''
#include <windows.h>
#include <mmsystem.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void json_escape(const char *s) {
    putchar('"');
    for (; *s; ++s) {
        if (*s == '"' || *s == '\\') putchar('\\');
        if ((unsigned char)*s >= 0x20) putchar(*s);
        else printf("\\u%04x", (unsigned char)*s);
    }
    putchar('"');
}

static MCIERROR send_cmd(const char *cmd, char *ret, DWORD ret_len) {
    ret[0] = '\0';
    return mciSendStringA(cmd, ret, ret_len, NULL);
}

int main(int argc, char **argv) {
    int test_play = 0;
    int i, tracks = 0;
    char ret[256];
    char errbuf[256] = "";
    char cmd[128];
    char t2_start[64] = "";
    MCIERROR err;

    for (i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "--test-play") == 0) test_play = 1;
    }

    printf("{\n");

    err = send_cmd("open cdaudio alias cd shareable", ret, sizeof(ret));
    if (err != 0) {
        err = send_cmd("open cdaudio alias cd", ret, sizeof(ret));
    }
    if (err != 0) mciGetErrorStringA(err, errbuf, sizeof(errbuf));
    printf("  \"open_error\": %lu, \"open_msg\": ", (unsigned long)err);
    json_escape(errbuf);
    printf(",\n");
    if (err != 0) {
        printf("  \"ok\": false\n}\n");
        return 2;
    }

    err = send_cmd("set cd time format msf", ret, sizeof(ret));
    printf("  \"time_format_error\": %lu,\n", (unsigned long)err);

    err = send_cmd("status cd media present", ret, sizeof(ret));
    printf("  \"media_present_error\": %lu, \"media_present\": ", (unsigned long)err);
    json_escape(ret);
    printf(",\n");

    err = send_cmd("status cd position", ret, sizeof(ret));
    printf("  \"position_error\": %lu, \"position_msf\": ", (unsigned long)err);
    json_escape(ret);
    printf(",\n");

    err = send_cmd("status cd current track", ret, sizeof(ret));
    printf("  \"current_track_error\": %lu, \"current_track\": ", (unsigned long)err);
    json_escape(ret);
    printf(",\n");

    err = send_cmd("status cd number of tracks", ret, sizeof(ret));
    tracks = (err == 0) ? atoi(ret) : 0;
    printf("  \"track_count_error\": %lu, \"track_count\": %d,\n", (unsigned long)err, tracks);

    err = send_cmd("status cd length", ret, sizeof(ret));
    printf("  \"length_error\": %lu, \"length\": ", (unsigned long)err);
    json_escape(ret);
    printf(",\n");

    printf("  \"tracks\": [\n");
    for (i = 1; i <= tracks && i <= 99; ++i) {
        char pos[64] = "", len[64] = "", ttype[64] = "";
        MCIERROR epos, elen, etyp;
        sprintf(cmd, "status cd position track %d", i);
        epos = send_cmd(cmd, pos, sizeof(pos));
        sprintf(cmd, "status cd length track %d", i);
        elen = send_cmd(cmd, len, sizeof(len));
        sprintf(cmd, "status cd type track %d", i);
        etyp = send_cmd(cmd, ttype, sizeof(ttype));
        if (i == 2 && epos == 0) {
            strncpy(t2_start, pos, sizeof(t2_start) - 1);
            t2_start[sizeof(t2_start) - 1] = '\0';
        }
        printf("    {\"track\": %d, \"type\": ", i);
        json_escape(etyp == 0 ? ttype : "");
        printf(", \"position_msf\": ");
        json_escape(epos == 0 ? pos : "");
        printf(", \"length_msf\": ");
        json_escape(elen == 0 ? len : "");
        printf("}%s\n", (i < tracks && i < 99) ? "," : "");
    }
    printf("  ],\n");

    if (test_play && t2_start[0] != '\0') {
        int m = 0, s = 0, f = 0;
        char mode[64] = "";
        MCIERROR eplay, emode, estop;
        sscanf(t2_start, "%d:%d:%d", &m, &s, &f);
        sprintf(cmd, "play cd from %02d:%02d:%02d to %02d:%02d:%02d",
                m, s, f, m + ((s + 2) / 60), (s + 2) % 60, f);
        eplay = send_cmd(cmd, ret, sizeof(ret));
        Sleep(250);
        emode = send_cmd("status cd mode", mode, sizeof(mode));
        estop = send_cmd("stop cd", ret, sizeof(ret));
        printf("  \"test_play\": {\"command\": ");
        json_escape(cmd);
        printf(", \"play_error\": %lu, \"mode_error\": %lu, \"mode\": ",
               (unsigned long)eplay, (unsigned long)emode);
        json_escape(mode);
        printf(", \"stop_error\": %lu},\n", (unsigned long)estop);
    }

    send_cmd("close cd", ret, sizeof(ret));
    printf("  \"ok\": %s\n}\n", tracks >= 1 ? "true" : "false");
    return tracks >= 1 ? 0 : 1;
}
'''


def msf_to_frames(minutes, seconds, frames):
    return (int(minutes) * 60 + int(seconds)) * FRAMES_PER_SEC + int(frames)


def frames_to_msf(total_frames):
    minutes, rem = divmod(int(total_frames), 60 * FRAMES_PER_SEC)
    seconds, frames = divmod(rem, FRAMES_PER_SEC)
    return f'{minutes:02d}:{seconds:02d}:{frames:02d}'


def parse_cue(cue_path):
    """Parse a single-BIN mixed-mode CUE sheet into track descriptors."""
    cue_path = Path(cue_path).resolve()
    text = cue_path.read_text(encoding='utf-8', errors='replace')
    bin_file = None
    tracks = []
    current = None
    for raw_line in text.splitlines():
        m = _CUE_FILE_RE.match(raw_line)
        if m:
            if bin_file is not None:
                raise ValueError('Only single-FILE CUE sheets are currently supported')
            bin_file = (cue_path.parent / m.group(1)).resolve()
            continue
        m = _CUE_TRACK_RE.match(raw_line)
        if m:
            if current is not None:
                tracks.append(current)
            current = {
                'track': int(m.group(1)),
                'mode': m.group(2).upper(),
                'pregap_frames': 0,
                'indexes': {},
            }
            continue
        if current is None:
            continue
        m = _CUE_PREGAP_RE.match(raw_line)
        if m:
            current['pregap_frames'] = msf_to_frames(m.group(1), m.group(2), m.group(3))
            continue
        m = _CUE_INDEX_RE.match(raw_line)
        if m:
            idx = int(m.group(1))
            mm, ss, ff = int(m.group(2)), int(m.group(3)), int(m.group(4))
            current['indexes'][f'{idx:02d}'] = {
                'msf': f'{mm:02d}:{ss:02d}:{ff:02d}',
                'sector': msf_to_frames(mm, ss, ff),
            }
    if current is not None:
        tracks.append(current)
    if bin_file is None or not bin_file.is_file():
        raise ValueError(f'CUE referenced BIN file not found: {bin_file}')
    bin_size = bin_file.stat().st_size
    if bin_size % SECTOR_SIZE != 0:
        raise ValueError(f'BIN file size {bin_size} is not a multiple of {SECTOR_SIZE}')
    total_sectors = bin_size // SECTOR_SIZE
    for i, track in enumerate(tracks):
        if '01' not in track['indexes']:
            raise ValueError(f"Track {track['track']:02d} missing INDEX 01")
        start_sector = track['indexes']['01']['sector']
        if i + 1 < len(tracks):
            nxt = tracks[i + 1]
            end_sector = nxt['indexes']['00']['sector'] if '00' in nxt['indexes'] else nxt['indexes']['01']['sector']
        else:
            end_sector = total_sectors
        if end_sector <= start_sector:
            raise ValueError(f"Track {track['track']:02d} has invalid sector range {start_sector}..{end_sector}")
        track['file_start_sector'] = start_sector
        track['file_end_sector'] = end_sector
        track['sector_count'] = end_sector - start_sector
        track['duration_msf'] = frames_to_msf(track['sector_count'])
    return {
        'cue_path': str(cue_path),
        'bin_path': str(bin_file),
        'bin_size': bin_size,
        'total_sectors': total_sectors,
        'tracks': tracks,
    }


def sha256_file(path):
    with Path(path).open('rb') as handle:
        return hashlib.file_digest(handle, 'sha256').hexdigest()


def read_kernel_toc(dev_path):
    """Query Linux CDROMREADTOCHDR / CDROMREADTOCENTRY in MSF mode."""
    class CdromTocHdr(ctypes.Structure):
        _fields_ = [('cdth_trk0', ctypes.c_ubyte), ('cdth_trk1', ctypes.c_ubyte)]

    class CdromMsf0(ctypes.Structure):
        _fields_ = [('minute', ctypes.c_ubyte), ('second', ctypes.c_ubyte), ('frame', ctypes.c_ubyte)]

    class CdromAddr(ctypes.Union):
        _fields_ = [('msf', CdromMsf0), ('lba', ctypes.c_int)]

    class CdromTocEntry(ctypes.Structure):
        _fields_ = [
            ('cdte_track', ctypes.c_ubyte),
            ('cdte_adr_ctrl', ctypes.c_ubyte),
            ('cdte_format', ctypes.c_ubyte),
            ('cdte_addr', CdromAddr),
            ('cdte_datamode', ctypes.c_ubyte),
        ]

    fd = os.open(str(dev_path), os.O_RDONLY | os.O_NONBLOCK)
    try:
        hdr = CdromTocHdr()
        fcntl.ioctl(fd, CDROMREADTOCHDR, hdr)
        entries = []
        for t in range(hdr.cdth_trk0, hdr.cdth_trk1 + 1):
            ent = CdromTocEntry()
            ent.cdte_track = t
            ent.cdte_format = CDROM_MSF
            fcntl.ioctl(fd, CDROMREADTOCENTRY, ent)
            msf = ent.cdte_addr.msf
            entries.append({
                'track': t,
                'ctrl': (ent.cdte_adr_ctrl >> 4) & 0x0F,
                'type': 'data' if (((ent.cdte_adr_ctrl >> 4) & 0x0F) & 0x04) else 'audio',
                'msf': f'{msf.minute:02d}:{msf.second:02d}:{msf.frame:02d}',
                'frame': msf_to_frames(msf.minute, msf.second, msf.frame),
            })
        lead = CdromTocEntry()
        lead.cdte_track = CDROM_LEADOUT
        lead.cdte_format = CDROM_MSF
        fcntl.ioctl(fd, CDROMREADTOCENTRY, lead)
        lmsf = lead.cdte_addr.msf
        leadout_frame = msf_to_frames(lmsf.minute, lmsf.second, lmsf.frame)
        return {
            'device': str(dev_path),
            'first_track': int(hdr.cdth_trk0),
            'last_track': int(hdr.cdth_trk1),
            'leadout_msf': f'{lmsf.minute:02d}:{lmsf.second:02d}:{lmsf.frame:02d}',
            'leadout_frame': leadout_frame,
            'tracks': entries,
        }
    finally:
        os.close(fd)


def _cdemu_cmd(*args):
    """Build a command line invoking cdemu with system Python, bypassing any active uv .venv."""
    exe = shutil.which('cdemu')
    if not exe:
        raise RuntimeError('cdemu client not found in PATH; install cdemu-client/cdemu-daemon/vhba-module-dkms')
    sys_py = Path('/usr/bin/python3')
    if sys_py.is_file():
        return [str(sys_py), exe, *args]
    return [exe, *args]


def resolve_cdemu_device(dev_index=0):
    """Find /dev/srX for CDEmu device dev_index, even when kernel sg module is absent."""
    out = subprocess.check_output(_cdemu_cmd('device-mapping'), text=True, stderr=subprocess.STDOUT)
    for line in out.splitlines():
        parts = line.split()
        if parts and parts[0] == str(dev_index):
            for tok in parts[1:]:
                if tok.startswith('/dev/sr'):
                    return Path(tok)
    # Fallback when sg is not loaded: inspect sysfs vhba block nodes.
    vhba_root = Path('/sys/devices/platform/vhba')
    if vhba_root.is_dir():
        candidates = sorted(vhba_root.glob('host*/target*/*/block/sr*'))
        if dev_index < len(candidates):
            dev = Path('/dev') / candidates[dev_index].name
            if dev.exists():
                return dev
    raise RuntimeError(f'Could not resolve /dev/srX block device for CDEmu device {dev_index}')


def ensure_cdemu_loaded(cue_path, dev_index=0):
    """Ensure cue_path is loaded on CDEmu device dev_index and return its /dev/srX path."""
    cue_path = Path(cue_path).resolve()
    if not cue_path.is_file():
        raise FileNotFoundError(f'CUE file not found: {cue_path}')
    status_out = subprocess.check_output(_cdemu_cmd('status'), text=True, stderr=subprocess.STDOUT)
    already_loaded = False
    for line in status_out.splitlines():
        m = re.match(rf'^\s*{dev_index}\s+(True|False)\s*(.*)$', line)
        if m:
            if m.group(1) == 'True' and m.group(2).strip():
                loaded_path = Path(m.group(2).strip()).resolve()
                if loaded_path == cue_path:
                    already_loaded = True
            break
    if not already_loaded:
        subprocess.run(_cdemu_cmd('load', str(dev_index), str(cue_path)), check=True)
    return resolve_cdemu_device(dev_index)


def _get_mountpoint(dev_path):
    try:
        out = subprocess.check_output(['lsblk', '-no', 'MOUNTPOINT', str(dev_path)], text=True).strip()
    except (OSError, subprocess.CalledProcessError):
        return None
    for line in out.splitlines():
        line = line.strip()
        if line:
            return Path(line)
    return None


def _ensure_mounted(dev_path, fallback_dir=None):
    mp = _get_mountpoint(dev_path)
    if mp is not None and mp.is_dir():
        return mp
    if shutil.which('udisksctl'):
        res = subprocess.run(
            ['udisksctl', 'mount', '-b', str(dev_path), '--no-user-interaction'],
            capture_output=True, text=True, check=False,
        )
        if res.returncode == 0:
            mp = _get_mountpoint(dev_path)
            if mp is not None and mp.is_dir():
                return mp
            m = re.search(r'Mounted\s+\S+\s+at\s+(.+?)\.?\s*$', res.stdout)
            if m:
                cand = Path(m.group(1))
                if cand.is_dir():
                    return cand
    if fallback_dir is not None and Path(fallback_dir).is_dir():
        return Path(fallback_dir).resolve()
    return None


def _replace_symlink(link_path, target_path):
    if link_path.is_symlink() or link_path.exists():
        link_path.unlink()
    link_path.symlink_to(str(target_path))


def setup_wine_cd(cue_path, prefix, *, dev_index=0, drive='d', fallback_dir=None, env=None):
    """Load cue_path in CDEmu and bind <drive>: / <drive>:: in an isolated Wine prefix."""
    compiler_prefix = (ROOT.parent / 'runtime/wine-msvc420').resolve()
    prefix = Path(prefix).resolve()
    if prefix == compiler_prefix:
        raise ValueError('Refusing to modify compiler Wine prefix runtime/wine-msvc420')
    drive = drive.lower().rstrip(':')
    if len(drive) != 1 or not drive.isalpha():
        raise ValueError(f'Invalid Wine drive letter: {drive!r}')

    dev_path = ensure_cdemu_loaded(cue_path, dev_index=dev_index)
    mount_point = _ensure_mounted(dev_path, fallback_dir=fallback_dir)
    prefix.mkdir(parents=True, exist_ok=True)
    dosdevices = prefix / 'dosdevices'
    env = dict(os.environ if env is None else env, WINEPREFIX=str(prefix), WINEDEBUG='-all')
    env.pop('WAYLAND_DISPLAY', None)
    if not dosdevices.is_dir():
        subprocess.run(['wineboot', '-u'], env=env, check=True, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        dosdevices.mkdir(parents=True, exist_ok=True)

    _replace_symlink(dosdevices / f'{drive}::', dev_path)
    if mount_point is not None:
        _replace_symlink(dosdevices / f'{drive}:', mount_point)

    subprocess.run(
        ['wine', 'reg', 'add', r'HKLM\Software\Wine\Drives', '/v', f'{drive}:', '/t', 'REG_SZ', '/d', 'cdrom', '/f'],
        env=env, check=True, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL,
    )
    subprocess.run(['wineserver', '-w'], env=env, check=False, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    return {
        'cue_path': str(Path(cue_path).resolve()),
        'device': str(dev_path),
        'mount_point': str(mount_point) if mount_point else None,
        'prefix': str(prefix),
        'drive': f'{drive.upper()}:',
    }


def compile_win32_helper(name, c_source, libs):
    """Compile a small Win32 diagnostic helper into build/diag-bin/<name>.exe via VC4.2."""
    DIAG_BIN_DIR.mkdir(parents=True, exist_ok=True)
    src_path = DIAG_BIN_DIR / f'{name}.c'
    exe_path = DIAG_BIN_DIR / f'{name}.exe'
    src_sha = hashlib.sha256(c_source.encode('utf-8')).hexdigest()
    stamp_path = DIAG_BIN_DIR / f'{name}.sha256'
    if exe_path.is_file() and stamp_path.is_file() and stamp_path.read_text().strip() == src_sha:
        return exe_path
    src_path.write_text(c_source, encoding='utf-8')

    launcher = ROOT.parent / 'run-build-scratch.py'
    if not launcher.is_file():
        raise FileNotFoundError(f'Expected workspace launcher at {launcher}')

    # Run inside run-build-scratch.py --private-wine so compiler Wine prefix stays isolated.
    inner_code = (
        'import os, subprocess, sys\n'
        'from pathlib import Path\n'
        'sys.path.insert(0, str(Path("tools").resolve()))\n'
        'from build_link_host import verified_host\n'
        'from lisa_port_contract import compiler_environment\n'
        'from matching_build import toolchain, windows_path\n'
        'root = Path(".").resolve()\n'
        'compiler = toolchain(root)\n'
        'host, _ = verified_host(root, compiler)\n'
        'env = compiler_environment(compiler)\n'
        'scratch = Path(os.environ["RACING_BUILD_SCRATCH"]).resolve()\n'
        f'src = Path({str(src_path)!r})\n'
        f'out = Path({str(exe_path)!r})\n'
        f'obj = scratch / "{name}.obj"\n'
        f'libs = {list(libs)!r}\n'
        'subprocess.run(["wine", str(compiler / "bin/CL.EXE"), "/nologo", "/TC", "/c", "/O2",\n'
        '                f"/Fo{windows_path(obj)}", windows_path(src)], env=env, cwd=scratch, check=True)\n'
        'subprocess.run([str(host), str(compiler / "bin/LINK.EXE"), "/NOLOGO", "/SUBSYSTEM:CONSOLE",\n'
        '                "/MACHINE:I386", f"/OUT:{windows_path(out)}", windows_path(obj), *libs],\n'
        '               env=env, cwd=scratch, check=True)\n'
    )
    subprocess.run(
        [sys.executable, str(launcher), '--private-wine', '--', sys.executable, '-c', inner_code],
        cwd=ROOT, check=True, stdout=sys.stderr,
    )
    stamp_path.write_text(src_sha + '\n', encoding='utf-8')
    return exe_path


def extract_assets(out_dir, data_disc, cue_path, *, skip_data=False, skip_audio=False):
    """Extract Track 01 game files from clean game.gog and FLAC Tracks 02-08 from IGNITION.BIN."""
    out_dir = Path(out_dir).resolve()
    data_disc = Path(data_disc).resolve()
    cue_path = Path(cue_path).resolve()

    if not shutil.which('flac'):
        raise RuntimeError('flac encoder not found in PATH')

    sys.path.insert(0, str(ROOT / 'tools'))
    from windows_assets import IgnitionDisc, relative_asset

    cue = parse_cue(cue_path)
    bin_path = Path(cue['bin_path'])
    data_dir = out_dir / 'data'
    music_dir = out_dir / 'music'
    out_dir.mkdir(parents=True, exist_ok=True)

    extracted_files = 0
    disc_sha = None
    if not skip_data:
        original = Path(os.environ.get('IGNITION_ORIGINAL', ROOT / 'Ignition/Ignition/IGN_WIN.EXE'))
        disc = IgnitionDisc(data_disc, target=original)
        disc_sha = disc.sha256
        if disc_sha != EXPECTED_DATA_DISC_SHA256:
            raise ValueError(
                f'Refusing to extract data track from unverified disc {disc_sha}; '
                f'expected clean game.gog {EXPECTED_DATA_DISC_SHA256}'
            )
        if data_dir.exists():
            shutil.rmtree(data_dir)

        def copy_tree(entry, dest):
            nonlocal extracted_files
            dest.mkdir(parents=True, exist_ok=True)
            for name, item in sorted(disc.children(entry).items()):
                part = relative_asset(name)
                if item['directory']:
                    if name != 'DIRECTX':
                        copy_tree(item, dest / name)
                elif part.suffix not in ('.EXE', '.DLL', '.BAT') and name != 'AUTORUN.INF':
                    (dest / name).write_bytes(disc.read(item['lba'] * 2048, item['size']))
                    extracted_files += 1

        copy_tree(disc.root, data_dir)

    kernel_toc = None
    try:
        dev = ensure_cdemu_loaded(cue_path, dev_index=0)
        kernel_toc = read_kernel_toc(dev)
    except Exception as exc:
        print(f'Note: live kernel TOC query skipped ({exc})', file=sys.stderr)

    music_tracks = []
    if not skip_audio:
        music_dir.mkdir(parents=True, exist_ok=True)
        with bin_path.open('rb') as bin_fh:
            for track in cue['tracks']:
                if track['mode'] != 'AUDIO':
                    continue
                tnum = track['track']
                flac_path = music_dir / f'track{tnum:02d}.flac'
                byte_start = track['file_start_sector'] * SECTOR_SIZE
                byte_len = track['sector_count'] * SECTOR_SIZE
                bin_fh.seek(byte_start)
                pcm_hasher = hashlib.sha256()
                proc = subprocess.Popen(
                    [
                        'flac', '--silent', '--force', '-5',
                        '--endian=little', '--sign=signed', '--channels=2',
                        '--bps=16', '--sample-rate=44100',
                        '--force-raw-format',
                        '-o', str(flac_path), '-',
                    ],
                    stdin=subprocess.PIPE,
                )
                remaining = byte_len
                bad_db_sectors = 0
                try:
                    while remaining > 0:
                        chunk_bytes = min(remaining, SECTOR_SIZE * 64)
                        buf = bin_fh.read(chunk_bytes)
                        if len(buf) != chunk_bytes:
                            raise ValueError(f'Short read extracting audio track {tnum:02d}')
                        for off in range(0, len(buf), SECTOR_SIZE):
                            sec = buf[off:off + SECTOR_SIZE]
                            if sec == b'\xdb' * SECTOR_SIZE:
                                bad_db_sectors += 1
                        pcm_hasher.update(buf)
                        proc.stdin.write(buf)
                        remaining -= chunk_bytes
                finally:
                    proc.stdin.close()
                rc = proc.wait()
                if rc != 0:
                    raise RuntimeError(f'flac encoding failed for track {tnum:02d} (exit {rc})')
                if bad_db_sectors:
                    raise ValueError(f'Audio track {tnum:02d} contains {bad_db_sectors} 0xDB dump-error sectors')
                sample_frames = byte_len // 4
                music_tracks.append({
                    'track': tnum,
                    'file': flac_path.relative_to(out_dir).as_posix(),
                    'file_start_sector': track['file_start_sector'],
                    'file_end_sector': track['file_end_sector'],
                    'sector_count': track['sector_count'],
                    'cue_index01_msf': track['indexes']['01']['msf'],
                    'duration_msf': track['duration_msf'],
                    'pcm_bytes': byte_len,
                    'sample_frames': sample_frames,
                    'duration_seconds': round(sample_frames / 44100.0, 6),
                    'pcm_sha256': pcm_hasher.hexdigest(),
                    'flac_bytes': flac_path.stat().st_size,
                    'flac_sha256': sha256_file(flac_path),
                })

    bin_sha = sha256_file(bin_path)
    toc_payload = {
        'schema_version': 1,
        'data_disc_path': str(data_disc),
        'data_disc_sha256': disc_sha,
        'extracted_data_files': extracted_files,
        'cue_path': str(cue_path),
        'bin_path': str(bin_path),
        'bin_sha256': bin_sha,
        'bin_matches_expected': bin_sha == EXPECTED_BIN_SHA256,
        'note': (
            'Track 01 game data extracted from clean game.gog; IGNITION.BIN has 9 0xDB-corrupted '
            'sectors in Track 01 (9860..9863 JAPAN.TEX, 10472..10476 USA.MSH) and 0 corrupt sectors '
            'in Red Book audio Tracks 02-08.'
        ),
        'cue_tracks': cue['tracks'],
        'kernel_toc': kernel_toc,
        'music_tracks': music_tracks,
    }
    toc_path = out_dir / 'toc.json'
    toc_path.write_text(json.dumps(toc_payload, indent=2) + '\n', encoding='utf-8')
    return toc_payload


AUDIO_EXTS = ('.flac', '.ogg', '.wav', '.mp3')
_TRACK_NUM_PATTERNS = (
    re.compile(r'^(?:track|ignition)[_-]?(\d{1,2})$', re.IGNORECASE),
    re.compile(r'^(\d{1,2})$'),
)


def _probe_audio_duration(path):
    """Return (sample_rate, sample_frames) for a local audio file via ffprobe or wave."""
    path = Path(path)
    if path.suffix.lower() == '.wav':
        with wave.open(str(path), 'rb') as wf:
            return wf.getframerate(), wf.getnframes()
    ffprobe = shutil.which('ffprobe')
    if not ffprobe:
        raise RuntimeError(f'ffprobe is required to inspect non-WAV file {path.name}')
    out = subprocess.check_output(
        [ffprobe, '-v', 'error', '-select_streams', 'a:0',
         '-show_entries', 'stream=sample_rate,duration_ts,duration',
         '-of', 'json', str(path)],
        text=True,
    )
    streams = json.loads(out).get('streams', [])
    if not streams:
        raise RuntimeError(f'No audio stream found in {path}')
    st = streams[0]
    rate = int(st['sample_rate'])
    if st.get('duration_ts') is not None:
        frames = int(st['duration_ts'])
    else:
        frames = max(1, int(round(float(st['duration']) * rate)))
    return rate, frames


def _find_optical_device():
    for candidate in sorted(Path('/dev').glob('sr*')):
        if candidate.exists():
            return candidate
    return Path('/dev/sr0')


def rip_cd(out_dir, *, device=None, fmt='flac', tracks=None, dry_run=False):
    """Rip Red Book audio tracks from a physical/virtual CD-ROM device and write toc.json."""
    dev = Path(device) if device else _find_optical_device()
    out_dir = Path(out_dir).resolve()
    music_dir = out_dir / 'music'
    if fmt not in ('flac', 'ogg', 'wav'):
        raise ValueError(f'Unsupported format: {fmt}')
    if dry_run and not dev.exists():
        return {
            'dry_run': True,
            'device': str(dev),
            'device_present': False,
            'format': fmt,
            'out': str(out_dir),
            'note': 'Optical device not present; connect a CD drive or pass --device /dev/srX.',
        }
    kernel_toc = read_kernel_toc(dev)
    audio_tracks = [t for t in kernel_toc['tracks'] if t['type'] == 'audio']
    if tracks:
        wanted = set(tracks)
        audio_tracks = [t for t in audio_tracks if t['track'] in wanted]
    if not audio_tracks:
        raise RuntimeError(f'No audio tracks found on {dev}')

    plan = []
    for entry in audio_tracks:
        tnum = entry['track']
        dest = music_dir / f'track{tnum:02d}.{fmt}'
        plan.append({'track': tnum, 'file': dest.relative_to(out_dir).as_posix()})
    if dry_run:
        return {
            'dry_run': True,
            'device': str(dev),
            'format': fmt,
            'out': str(out_dir),
            'kernel_toc': kernel_toc,
            'planned_tracks': plan,
        }

    cdparanoia = shutil.which('cdparanoia')
    if not cdparanoia:
        raise RuntimeError('cdparanoia not found in PATH; install cdparanoia to rip physical CDs')
    if fmt == 'flac' and not shutil.which('flac'):
        raise RuntimeError('flac encoder not found in PATH')
    if fmt == 'ogg' and not shutil.which('ffmpeg'):
        raise RuntimeError('ffmpeg not found in PATH (required for --format ogg)')

    music_dir.mkdir(parents=True, exist_ok=True)
    music_tracks = []
    for entry in audio_tracks:
        tnum = entry['track']
        wav_path = music_dir / f'track{tnum:02d}.wav'
        subprocess.run([cdparanoia, '-d', str(dev), '-w', str(tnum), str(wav_path)], check=True)
        final_path = wav_path
        if fmt == 'flac':
            final_path = music_dir / f'track{tnum:02d}.flac'
            subprocess.run(['flac', '-f', '--best', '-o', str(final_path), str(wav_path)], check=True)
            wav_path.unlink()
        elif fmt == 'ogg':
            final_path = music_dir / f'track{tnum:02d}.ogg'
            subprocess.run(
                ['ffmpeg', '-y', '-v', 'error', '-i', str(wav_path),
                 '-c:a', 'libvorbis', '-q:a', '6', str(final_path)],
                check=True,
            )
            wav_path.unlink()
        rate, sample_frames = _probe_audio_duration(final_path)
        music_tracks.append({
            'track': tnum,
            'file': final_path.relative_to(out_dir).as_posix(),
            'sample_rate': rate,
            'sample_frames': sample_frames,
            'duration_seconds': round(sample_frames / float(rate), 6),
            'file_bytes': final_path.stat().st_size,
            'file_sha256': sha256_file(final_path),
        })

    toc_payload = {
        'schema_version': 1,
        'source': f'cdrom:{dev}',
        'kernel_toc': kernel_toc,
        'music_tracks': music_tracks,
    }
    toc_path = out_dir / 'toc.json'
    toc_path.write_text(json.dumps(toc_payload, indent=2) + '\n', encoding='utf-8')
    return toc_payload


def _match_track_number(stem):
    for pat in _TRACK_NUM_PATTERNS:
        m = pat.match(stem)
        if m:
            return int(m.group(1))
    return None


def import_music(src_dir, out_dir, *, convert='copy', auto_order=False):
    """Import an existing folder of audio tracks (GOG OGG, FLAC, WAV, MP3) and synthesize toc.json."""
    src_dir = Path(src_dir).resolve()
    out_dir = Path(out_dir).resolve()
    if not src_dir.is_dir():
        raise FileNotFoundError(f'Source music directory not found: {src_dir}')
    if convert not in ('copy', 'flac', 'ogg', 'wav'):
        raise ValueError(f'Unsupported --convert mode: {convert}')
    if convert != 'copy' and not shutil.which('ffmpeg'):
        raise RuntimeError(f'ffmpeg is required for --convert {convert}')

    candidates = sorted(
        p for p in src_dir.iterdir()
        if p.is_file() and p.suffix.lower() in AUDIO_EXTS
    )
    if not candidates:
        raise RuntimeError(f'No supported audio files ({", ".join(AUDIO_EXTS)}) found in {src_dir}')

    mapped = {}
    unmatched = []
    for p in candidates:
        tnum = _match_track_number(p.stem)
        if tnum is not None and 2 <= tnum <= 99:
            # Prefer higher-priority extension if duplicate track numbers exist.
            if tnum not in mapped or AUDIO_EXTS.index(p.suffix.lower()) < AUDIO_EXTS.index(mapped[tnum].suffix.lower()):
                mapped[tnum] = p
        else:
            unmatched.append(p)

    if not mapped:
        if not auto_order:
            raise RuntimeError(
                f'Could not infer track numbers (02..99) from filenames in {src_dir}; '
                'rename files to track02.<ext>..track08.<ext> or pass --auto-order.'
            )
        for idx, p in enumerate(candidates, start=2):
            mapped[idx] = p

    music_dir = out_dir / 'music'
    music_dir.mkdir(parents=True, exist_ok=True)

    # Synthesize Red Book CD TOC: Track 1 data placeholder + contiguous audio tracks 2..N.
    cursor = 300
    toc_tracks = [{'track': 1, 'type': 'data', 'msf': frames_to_msf(150), 'frame': 150}]
    music_tracks = []
    for tnum in sorted(mapped):
        src_file = mapped[tnum]
        if convert == 'copy':
            dest_ext = src_file.suffix.lower()
            dest = music_dir / f'track{tnum:02d}{dest_ext}'
            if src_file.resolve() != dest.resolve():
                shutil.copy2(src_file, dest)
        else:
            dest = music_dir / f'track{tnum:02d}.{convert}'
            cmd = ['ffmpeg', '-y', '-v', 'error', '-i', str(src_file)]
            if convert == 'flac':
                cmd += ['-ar', '44100', '-ac', '2', '-sample_fmt', 's16', '-c:a', 'flac', str(dest)]
            elif convert == 'ogg':
                cmd += ['-c:a', 'libvorbis', '-q:a', '6', str(dest)]
            else:
                cmd += ['-ar', '44100', '-ac', '2', '-c:a', 'pcm_s16le', str(dest)]
            subprocess.run(cmd, check=True)

        rate, sample_frames = _probe_audio_duration(dest)
        frames_44k = (sample_frames * 44100 + rate - 1) // rate
        cd_frames = max(1, (frames_44k + 587) // 588)
        toc_tracks.append({
            'track': tnum,
            'type': 'audio',
            'msf': frames_to_msf(cursor),
            'frame': cursor,
        })
        music_tracks.append({
            'track': tnum,
            'file': dest.relative_to(out_dir).as_posix(),
            'source_file': str(src_file),
            'sample_rate': rate,
            'sample_frames': sample_frames,
            'duration_seconds': round(sample_frames / float(rate), 6),
            'file_bytes': dest.stat().st_size,
            'file_sha256': sha256_file(dest),
        })
        cursor += cd_frames

    toc_payload = {
        'schema_version': 1,
        'source': f'import:{src_dir}',
        'kernel_toc': {
            'device': 'imported-folder',
            'first_track': 1,
            'last_track': toc_tracks[-1]['track'],
            'leadout_msf': frames_to_msf(cursor),
            'leadout_frame': cursor,
            'tracks': toc_tracks,
        },
        'music_tracks': music_tracks,
    }
    toc_path = out_dir / 'toc.json'
    toc_path.write_text(json.dumps(toc_payload, indent=2) + '\n', encoding='utf-8')
    return toc_payload


def probe_mci(cue_path, prefix, *, dev_index=0, test_play=False):
    setup = setup_wine_cd(cue_path, prefix, dev_index=dev_index)
    exe = compile_win32_helper('mci_probe_position', MCI_PROBE_C, ['WINMM.LIB', 'KERNEL32.LIB'])
    env = dict(os.environ, WINEPREFIX=str(Path(prefix).resolve()), WINEDEBUG='-all')
    env.pop('WAYLAND_DISPLAY', None)
    cmd = ['wine', str(exe)]
    if test_play:
        cmd.append('--test-play')
    res = subprocess.run(cmd, env=env, capture_output=True, text=True, encoding='cp1252', errors='replace', check=False)
    output = res.stdout.strip()
    if not output:
        raise RuntimeError(f'mci_probe produced no output (rc={res.returncode}): {res.stderr}')
    payload = json.loads(output)
    payload['wine_setup'] = setup
    return payload, res.returncode


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    sub = cli.add_subparsers(dest='cmd', required=True)

    p_mount = sub.add_parser('mount', help='Load CUE in CDEmu and bind Wine D: CD-ROM drive')
    p_mount.add_argument('--cue', type=Path, default=DEFAULT_CUE)
    p_mount.add_argument('--prefix', type=Path, default=DEFAULT_PREFIX)
    p_mount.add_argument('--dev-index', type=int, default=0)

    p_toc = sub.add_parser('toc', help='Print parsed CUE and live Linux /dev/srX CD-ROM TOC')
    p_toc.add_argument('--cue', type=Path, default=DEFAULT_CUE)
    p_toc.add_argument('--dev-index', type=int, default=0)

    p_probe = sub.add_parser('probe-mci', help='Query Wine mcicda.dll via VC4.2 mci_probe.exe')
    p_probe.add_argument('--cue', type=Path, default=DEFAULT_CUE)
    p_probe.add_argument('--prefix', type=Path, default=DEFAULT_PREFIX)
    p_probe.add_argument('--dev-index', type=int, default=0)
    p_probe.add_argument('--test-play', action='store_true')

    p_ext = sub.add_parser('extract', help='Extract clean Track 01 data + lossless FLAC Tracks 02-08')
    p_ext.add_argument('--out', type=Path, default=DEFAULT_OUT)
    p_ext.add_argument('--data-disc', type=Path, default=DEFAULT_DATA_DISC)
    p_ext.add_argument('--cue', type=Path, default=DEFAULT_CUE)
    p_ext.add_argument('--skip-data', action='store_true')
    p_ext.add_argument('--skip-audio', action='store_true')

    p_rip = sub.add_parser('rip-cd', help='Rip Red Book audio tracks directly from a physical/virtual CD drive')
    p_rip.add_argument('--device', type=Path, default=None, help='Optical drive path (default: auto-detect /dev/sr*)')
    p_rip.add_argument('--out', type=Path, default=DEFAULT_OUT)
    p_rip.add_argument('--format', choices=('flac', 'ogg', 'wav'), default='flac')
    p_rip.add_argument('--tracks', type=str, default=None, help='Optional comma-separated track numbers (e.g. 2,3,4)')
    p_rip.add_argument('--dry-run', action='store_true', help='Inspect TOC and print rip plan without reading audio')

    p_imp = sub.add_parser('import-music', help='Import existing disk audio files (GOG OGG, FLAC, WAV, MP3) and write toc.json')
    p_imp.add_argument('--src', type=Path, required=True, help='Source folder containing audio tracks')
    p_imp.add_argument('--out', type=Path, default=DEFAULT_OUT)
    p_imp.add_argument('--convert', choices=('copy', 'flac', 'ogg', 'wav'), default='copy')
    p_imp.add_argument('--auto-order', action='store_true', help='Assign tracks 2..N alphabetically if filenames lack numbers')

    args = cli.parse_args()
    if args.cmd == 'mount':
        print(json.dumps(setup_wine_cd(args.cue, args.prefix, dev_index=args.dev_index), indent=2))
        return 0
    if args.cmd == 'toc':
        cue = parse_cue(args.cue)
        dev = ensure_cdemu_loaded(args.cue, dev_index=args.dev_index)
        print(json.dumps({'cue': cue, 'kernel_toc': read_kernel_toc(dev)}, indent=2))
        return 0
    if args.cmd == 'probe-mci':
        payload, rc = probe_mci(args.cue, args.prefix, dev_index=args.dev_index, test_play=args.test_play)
        print(json.dumps(payload, indent=2))
        return rc
    if args.cmd == 'extract':
        payload = extract_assets(
            args.out, args.data_disc, args.cue,
            skip_data=args.skip_data, skip_audio=args.skip_audio,
        )
        print(json.dumps({
            'out': str(args.out.resolve()),
            'extracted_data_files': payload['extracted_data_files'],
            'music_tracks': len(payload['music_tracks']),
            'toc': str((args.out / 'toc.json').resolve()),
        }, indent=2))
        return 0
    if args.cmd == 'rip-cd':
        tracks = [int(tok.strip()) for tok in args.tracks.split(',') if tok.strip()] if args.tracks else None
        payload = rip_cd(args.out, device=args.device, fmt=args.format, tracks=tracks, dry_run=args.dry_run)
        print(json.dumps(payload, indent=2))
        return 0
    if args.cmd == 'import-music':
        payload = import_music(args.src, args.out, convert=args.convert, auto_order=args.auto_order)
        print(json.dumps({
            'out': str(args.out.resolve()),
            'music_tracks': len(payload['music_tracks']),
            'toc': str((args.out / 'toc.json').resolve()),
        }, indent=2))
        return 0
    return 1


if __name__ == '__main__':
    sys.exit(main())
