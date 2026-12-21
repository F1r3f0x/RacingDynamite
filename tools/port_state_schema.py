"""Canonical symbol table and runtime struct schema for IGN_WIN.EXE and qualified C builds."""
import bisect
import json
from pathlib import Path
import re
import struct
import subprocess

ROOT = Path(__file__).resolve().parents[1]
IMAGE_BASE = 0x00400000

TYPE_FORMATS = {
    'i8': ('<b', 1),
    'u8': ('<B', 1),
    'i16': ('<h', 2),
    'u16': ('<H', 2),
    'i32': ('<i', 4),
    'u32': ('<I', 4),
    'f32': ('<f', 4),
    'f64': ('<d', 8),
    'ptr32': ('<I', 4),
}

# Core scalar globals verified in decomp/src/platform.c, game_state.c, audio.c, race.c.
SCALAR_GLOBALS = [
    ('g_nativeStage', 'i32'),
    ('g_gameMainState', 'i32'),
    ('g_gameMenuState', 'i32'),
    ('g_gameMenuSelected', 'i32'),
    ('g_gameRaceLoadStage', 'i32'),
    ('g_gameInRace', 'i32'),
    ('g_IsAttractDemoMode', 'i32'),
    ('g_NumRacers', 'i32'),
    ('g_nativeLastFrameTime', 'u32'),
    ('g_racePaused', 'i32'),
    ('g_timerFrameRateEstimate', 'i32'),
    ('g_timerFrameDeltaAccumulator', 'f64'),
    ('g_gameStateFlag', 'i32'),
    ('g_cdAudioMediaPresent', 'i32'),
    ('g_cdDiscChanged', 'i32'),
    ('g_cdCurrentFrame', 'i32'),
    ('g_cdCurrentTrack', 'i32'),
    ('g_cdIsPlaying', 'i32'),
    ('g_cdTrackCount', 'i32'),
    ('g_pGameRacerStates', 'ptr32'),
    ('g_pVehicleCameraStates', 'ptr32'),
    ('g_pVehicleConfigs', 'ptr32'),
    ('g_pRacerStats', 'ptr32'),
    ('g_pGamePlayers', 'ptr32'),
]

# Byte offsets match docs/ghidra/structs.md, decomp/include/race_structures.h, and surface.c.
STRUCT_DEFS = {
    'GfxSurfaceRecord': {
        'size': 48,
        'fields': [
            ('active', 0x00, 'i32'),
            ('restore_marker', 0x04, 'i32'),
            ('locked', 0x08, 'i32'),
            ('lock_mode', 0x0C, 'i32'),
            ('read_pixels', 0x10, 'ptr32'),
            ('write_pixels', 0x14, 'ptr32'),
            ('pitch_bytes', 0x18, 'i32'),
            ('width', 0x1C, 'i32'),
            ('height', 0x20, 'i32'),
            ('bit_depth', 0x24, 'i32'),
            ('storage_kind', 0x28, 'i32'),
            ('surface_ptr', 0x2C, 'ptr32'),
        ],
    },
    'RacerState': {
        'size': 0x484C,
        'fields': [
            ('pos_x', 0x0000, 'f64'),
            ('pos_y', 0x0008, 'f64'),
            ('pos_z', 0x0010, 'f64'),
            ('vel_x', 0x0018, 'f64'),
            ('vel_y', 0x0020, 'f64'),
            ('vel_z', 0x0028, 'f64'),
            ('yaw', 0x00F8, 'f64'),
            ('pitch', 0x0100, 'f64'),
            ('roll', 0x0110, 'f64'),
            ('speed_metric', 0x0118, 'f64'),
            ('ground_y', 0x0120, 'f64'),
            ('airborne', 0x0270, 'i32'),
            ('landing_impact', 0x0278, 'i32'),
            ('gear', 0x027C, 'i32'),
            ('rpm', 0x0290, 'f64'),
            ('chassis_material', 0x033C, 'i32'),
            ('road_section_index', 0x0364, 'i32'),
            ('completed_laps', 0x0374, 'i32'),
            ('current_standing_rank', 0x039C, 'i32'),
            ('race_time_snapshot', 0x03A4, 'f64'),
            ('has_quit_or_finished', 0x0528, 'i32'),
            ('turbo_charge', 0x0534, 'f64'),
            ('turbo_active', 0x053C, 'i32'),
            ('wrong_way_timer', 0x0580, 'i32'),
            ('tracking_gate', 0x4848, 'i32'),
        ],
    },
    'RacerPhysics': {
        'size': 0x1D0,
        'fields': [
            ('angle', 0x0028, 'f64'),
            ('pos_x', 0x0068, 'f64'),
            ('pos_z', 0x0070, 'f64'),
            ('velocity_x', 0x0078, 'f64'),
            ('velocity_z', 0x0080, 'f64'),
            ('speed', 0x0098, 'f64'),
            ('smoothed_steering', 0x00AC, 'f64'),
            ('impact', 0x01B8, 'f64'),
            ('contact_x', 0x01C0, 'f64'),
            ('contact_z', 0x01C8, 'f64'),
        ],
    },
    'ChaseCameraConfig': {
        'size': 0xC8,
        'fields': [
            ('cam_height', 0x00, 'f64'),
            ('camera_yaw', 0x08, 'f64'),
            ('camera_pitch', 0x28, 'f64'),
            ('chase_cam_dist_factor', 0x30, 'f64'),
            ('chase_target_height', 0x50, 'i32'),
            ('chase_camera_distance', 0x54, 'i32'),
            ('viewport_h', 0x58, 'i32'),
            ('viewport_w', 0x5C, 'i32'),
            ('camera_fov_preset', 0x64, 'i32'),
            ('yaw_lag_angle', 0x68, 'f64'),
            ('pitch_lag_angle', 0x70, 'f64'),
            ('target_pos_x', 0x78, 'f64'),
            ('target_pos_y', 0x80, 'f64'),
            ('target_pos_z', 0x88, 'f64'),
            ('cam_pos_x', 0x90, 'f64'),
            ('cam_pos_y', 0x98, 'f64'),
            ('cam_pos_z', 0xA0, 'f64'),
            ('camera_yaw_desired', 0xB8, 'f64'),
            ('elevation_smooth_offset', 0xC0, 'f64'),
        ],
    },
    'RacerAiStats': {
        'size': 0x7C,
        'fields': [
            ('curve_influence', 0x38, 'f64'),
            ('slope_influence', 0x40, 'f64'),
            ('sight_lookahead', 0x48, 'i32'),
            ('last_throttle', 0x54, 'i32'),
            ('segment_lateral_progress', 0x58, 'f64'),
            ('stuck_recovery_ticks', 0x60, 'i32'),
            ('selected_fork_rail', 0x64, 'i16'),
            ('decision_point_mode', 0x66, 'i16'),
            ('prev_section_index', 0x68, 'i32'),
            ('fork_random_roll', 0x6C, 'f64'),
            ('smoothed_steering', 0x74, 'f64'),
        ],
    },
    'GamePlayerDescriptor': {
        'size': 0x4C,
        'fields': [
            ('car_model_id', 0x00, 'i32'),
            ('controller_kind', 0x04, 'i32'),
            ('input_device', 0x08, 'i32'),
            ('gearbox_or_status', 0x0C, 'i32'),
            ('auto_accelerate', 0x18, 'i32'),
        ],
    },
}

# Pointer global -> (struct_name, max_count) for dynamic heap array address resolution.
DYNAMIC_ARRAYS = [
    ('g_pGameRacerStates', 'RacerState', 8),
    ('g_pVehicleCameraStates', 'RacerPhysics', 8),
    ('g_pVehicleConfigs', 'ChaseCameraConfig', 8),
    ('g_pRacerStats', 'RacerAiStats', 8),
    ('g_pGamePlayers', 'GamePlayerDescriptor', 8),
]


def _clean_symbol_name(name):
    return name[1:] if name.startswith('_') and len(name) > 1 and (name[1].isalpha() or name[1] == '_') else name


def _load_functions(root):
    functions = []
    fn_dir = root / 'tracking/records/functions'
    for path in sorted(fn_dir.glob('*.jsonl')):
        for line in path.read_text(encoding='utf-8').splitlines():
            if not line.strip():
                continue
            row = json.loads(line)
            rva = int(row['rva'])
            functions.append({
                'name': row['symbol_name'],
                'rva': rva,
                'va': IMAGE_BASE + rva,
                'size': int(row.get('byte_size') or 0),
                'classification': row.get('classification', ''),
                'source_path': row.get('source_path') or '',
            })
    functions.sort(key=lambda item: item['va'])
    return functions


def _load_globals_original(root):
    matching = json.loads((root / 'decomp/matching.json').read_bytes())
    raw_map = matching.get('global_symbols', {})
    globals_list = []
    by_name = {}
    for raw_name, meta in raw_map.items():
        if not isinstance(meta, dict) or 'va' not in meta:
            continue
        va = int(meta['va'])
        clean = _clean_symbol_name(raw_name)
        entry = {
            'raw_name': raw_name,
            'name': clean,
            'va': va,
            'evidence': meta.get('evidence', ''),
        }
        globals_list.append(entry)
        by_name[raw_name] = entry
        if clean not in by_name:
            by_name[clean] = entry
    globals_list.sort(key=lambda item: (item['va'], item['name']))
    return globals_list, by_name


def _load_from_build_map(root):
    import sys
    sys.path.insert(0, str(root / 'tools'))
    from port_evidence import artifact, find_receipt, read_receipt
    from port_status import status
    from vendor_runtime import game_map

    tree = subprocess.check_output(['git', 'rev-parse', 'HEAD^{tree}'], cwd=root, text=True).strip()
    current = status(root)
    if current['qualification'] != 'verified' or current['tree'] != tree:
        raise ValueError('Current tree needs a qualified private receipt for --target build')
    receipt = read_receipt(find_receipt(root, tree))
    link = json.loads(Path(receipt['production_link']).read_bytes())
    image = artifact(receipt, link['image'])
    symbols = game_map(image.with_name('link.map').read_text(encoding='utf-8', errors='replace'))
    by_name = {}
    globals_list = []
    for raw_name, info in symbols.items():
        va = int(info['address'])
        clean = _clean_symbol_name(raw_name)
        entry = {'raw_name': raw_name, 'name': clean, 'va': va, 'evidence': 'link.map'}
        globals_list.append(entry)
        by_name[raw_name] = entry
        if clean not in by_name:
            by_name[clean] = entry
    globals_list.sort(key=lambda item: (item['va'], item['name']))
    return globals_list, by_name


class StateSchema:
    def __init__(self, target='original', root=ROOT):
        self.root = Path(root)
        self.target = target
        self.functions = _load_functions(self.root)
        self.func_by_name = {f['name']: f for f in self.functions}
        self._func_vas = [f['va'] for f in self.functions]
        if target == 'original':
            self.globals, self.global_by_name = _load_globals_original(self.root)
        elif target == 'build':
            self.globals, self.global_by_name = _load_from_build_map(self.root)
            for fn in self.functions:
                hit = self.global_by_name.get('_' + fn['name']) or self.global_by_name.get(fn['name'])
                if hit:
                    fn['va'] = hit['va']
                    fn['rva'] = hit['va'] - IMAGE_BASE
            self.functions.sort(key=lambda item: item['va'])
            self._func_vas = [f['va'] for f in self.functions]
        else:
            raise ValueError(f'Unknown target: {target!r}')
        self._global_vas = [g['va'] for g in self.globals]

    def symbol_va(self, name):
        fn = self.func_by_name.get(name)
        if fn is not None:
            return fn['va']
        g = self.global_by_name.get(name) or self.global_by_name.get('_' + name)
        if g is not None:
            return g['va']
        return None

    def scalar_specs(self):
        out = []
        for name, dtype in SCALAR_GLOBALS:
            va = self.symbol_va(name)
            if va is not None:
                out.append((name, va, dtype))
        return out

    def search(self, query, limit=30):
        q = query.lower()
        hits = []
        for fn in self.functions:
            if q in fn['name'].lower():
                hits.append({'kind': 'function', 'name': fn['name'], 'va': f"0x{fn['va']:08x}",
                             'rva': f"0x{fn['rva']:06x}", 'size': fn['size'], 'source': fn['source_path']})
                if len(hits) >= limit:
                    return hits
        seen = set()
        for g in self.globals:
            if q in g['name'].lower() and g['name'] not in seen:
                seen.add(g['name'])
                hits.append({'kind': 'global', 'name': g['name'], 'va': f"0x{g['va']:08x}",
                             'evidence': g['evidence']})
                if len(hits) >= limit:
                    return hits
        return hits

    def resolve_address(self, va, dynamic_bases=None):
        """Resolve a VA (or heap pointer inside a known dynamic array) to a human label."""
        va = int(va)
        if dynamic_bases:
            for ptr_name, struct_name, max_count in DYNAMIC_ARRAYS:
                base = dynamic_bases.get(ptr_name)
                if not base:
                    continue
                sdef = STRUCT_DEFS[struct_name]
                stride = sdef['size']
                if base <= va < base + stride * max_count:
                    idx, off = divmod(va - base, stride)
                    field_match = None
                    for fname, foff, ftype in sdef['fields']:
                        _, fsize = TYPE_FORMATS[ftype]
                        if foff <= off < foff + fsize:
                            sub = f'+0x{off - foff:x}' if off != foff else ''
                            field_match = f'{fname}{sub} ({ftype})'
                            break
                    if field_match:
                        return f'{ptr_name}[{idx}].{field_match}'
                    return f'{ptr_name}[{idx}]+0x{off:x}'

        # Exact or containing function.
        fidx = bisect.bisect_right(self._func_vas, va) - 1
        if fidx >= 0:
            fn = self.functions[fidx]
            end = fn['va'] + max(fn['size'], 1)
            if fn['va'] <= va < end:
                off = va - fn['va']
                return fn['name'] if off == 0 else f"{fn['name']}+0x{off:x}"

        # Primary surface record special case.
        surf_va = self.symbol_va('g_nativePrimarySurface')
        if surf_va is not None and surf_va <= va < surf_va + STRUCT_DEFS['GfxSurfaceRecord']['size']:
            off = va - surf_va
            for fname, foff, ftype in STRUCT_DEFS['GfxSurfaceRecord']['fields']:
                _, fsize = TYPE_FORMATS[ftype]
                if foff <= off < foff + fsize:
                    return f'g_nativePrimarySurface.{fname}'
            return f'g_nativePrimarySurface+0x{off:x}'

        # Nearest preceding global within 64 KB.
        gidx = bisect.bisect_right(self._global_vas, va) - 1
        if gidx >= 0:
            g = self.globals[gidx]
            off = va - g['va']
            if off == 0:
                return g['name']
            if 0 < off <= 0x10000:
                return f"{g['name']}+0x{off:x}"
        return f'0x{va:08x}'


def decode_value(data, offset, dtype):
    fmt, size = TYPE_FORMATS[dtype]
    return struct.unpack_from(fmt, data, offset)[0]


def decode_struct(data, struct_name):
    sdef = STRUCT_DEFS[struct_name]
    if len(data) < sdef['size']:
        raise ValueError(f'Short buffer for {struct_name}: {len(data)} < {sdef["size"]}')
    out = {}
    for fname, foff, ftype in sdef['fields']:
        val = decode_value(data, foff, ftype)
        if ftype == 'ptr32':
            out[fname] = f'0x{val:08x}'
        else:
            out[fname] = val
    return out


def load_schema(target='original', root=ROOT):
    return StateSchema(target=target, root=root)


def parse_address_expr(expr, schema):
    """Parse '0x005daffc', 'g_pGameRacerStates+0x290', or 'WinMain'."""
    expr = expr.strip()
    m = re.match(r'^([A-Za-z_?@][A-Za-z0-9_?@]*)(?:\s*([+-])\s*(0x[0-9a-fA-F]+|\d+))?$', expr)
    if m:
        base = schema.symbol_va(m.group(1))
        if base is None:
            raise ValueError(f'Unknown symbol: {m.group(1)}')
        if m.group(2):
            delta = int(m.group(3), 0)
            return base + delta if m.group(2) == '+' else base - delta
        return base
    return int(expr, 0)
