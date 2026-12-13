# Windows Menu: Menu_PlaySound (0x00403D40)

## Binary Provenance

- **Executable**: `Ignition/Ignition/IGN_WIN.EXE`
- **SHA-256**: `7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`
- **Virtual Address**: `0x00403D40`
- **Relative Virtual Address (RVA)**: `0x3D40`
- **Byte Size**: `96` bytes
- **FPO Record**: `(96, 0, 4, 262)` -> 96 bytes, 0 locals, 4 parameters, flags 262 (uses ebx)
- **SHA-256 Digest**: `d4bf7c2a1ba6672dc4778d09af3e70fae8a2876c8a222c3b87c0412550aa4a9f`
- **Fidelity**: `EXACT`

## Architecture & Subsystem Role

`Menu_PlaySound` (`0x00403D40`) is the menu subsystem sound effect dispatcher. When UI navigation, button presses, vehicle selection, or error events occur in the menus, `Menu_PlaySound` packages the request into the global scratch buffer `g_menuSoundRequest` (`0x004BE638`) and submits it to the audio playback subsystem via `Audio_PlaySoundRequest` (`0x004579B0`).

If menu audio is toggled off (`g_menuAudioEnabled == 0` at `0x004BE874`), the function exits early returning `-1` without issuing a request.

### Disassembly

```x86asm
00403D40  push  ebx
00403D41  mov   eax, dword ptr [0x004BE874] ; g_menuAudioEnabled
00403D46  test  eax, eax
00403D48  jne   0x00403D51
00403D4A  mov   eax, 0xFFFFFFFF            ; return -1
00403D4F  pop   ebx
00403D50  ret
00403D51  xor   ecx, ecx
00403D53  mov   eax, dword ptr [esp+8]      ; sample_id
00403D57  mov   edx, dword ptr [esp+0xC]    ; priority
00403D5B  mov   ebx, dword ptr [esp+0x10]   ; volume_or_pan
00403D5F  mov   dword ptr [0x004BE638], ecx ; g_menuSoundRequest.field_0 = 0
00403D65  mov   dword ptr [0x004BE63C], eax ; g_menuSoundRequest.sample_id = sample_id
00403D6A  mov   eax, dword ptr [esp+0x14]   ; frequency
00403D6E  mov   dword ptr [0x004BE640], edx ; g_menuSoundRequest.priority = priority
00403D74  mov   dword ptr [0x004BE644], ecx ; g_menuSoundRequest.field_c = 0
00403D7A  mov   dword ptr [0x004BE648], ebx ; g_menuSoundRequest.volume_or_pan = volume_or_pan
00403D80  push  0x004BE638                 ; &g_menuSoundRequest
00403D85  mov   dword ptr [0x004BE64C], eax ; g_menuSoundRequest.frequency = frequency
00403D8A  mov   dword ptr [0x004BE650], ecx ; g_menuSoundRequest.field_18 = 0
00403D90  mov   dword ptr [0x004BE654], ecx ; g_menuSoundRequest.field_1c = 0
00403D96  call  0x004579B0                 ; Audio_PlaySoundRequest(&g_menuSoundRequest)
00403D9B  add   esp, 4
00403D9E  pop   ebx
00403D9F  ret
```

### Behavior

1. Inspects `g_menuAudioEnabled` (`0x004BE874`). If zero, returns `-1` immediately.
2. If non-zero, zero-initializes reserved/header fields in `g_menuSoundRequest` (`0x004BE638`):
   - `field_0 = 0`
   - `sample_id = sample_id`
   - `priority = priority`
   - `field_c = 0`
   - `volume_or_pan = volume_or_pan`
   - `frequency = frequency`
   - `field_18 = 0`
   - `field_1c = 0`
3. Calls `Audio_PlaySoundRequest(&g_menuSoundRequest)` (`0x004579B0`).
4. Returns the result code from `Audio_PlaySoundRequest`.

### Signature

```c
int32_t Menu_PlaySound(int32_t sample_id, int32_t priority, int32_t volume_or_pan, int32_t frequency);
```

### Parameters & Calling Convention

- Calling convention: `__cdecl`
- Parameters:
  - `sample_id`: Audio sample identifier index.
  - `priority`: Playback channel/mixing priority.
  - `volume_or_pan`: Attenuation / panning parameter.
  - `frequency`: Sample playback rate in Hertz.
- Return value: Status code or voice handle from `Audio_PlaySoundRequest`, or `-1` if audio disabled.
