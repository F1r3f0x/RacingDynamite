# Windows import jump thunks

The original executable contains three contiguous groups of six-byte x86
indirect jumps in .text. Each operand has a PE HIGHLOW relocation and
identifies a distinct slot in the authenticated .idata import address
table. Together these groups cover all 112 named imports and both DirectPlay
ordinals. The pinned import libraries supply the decorated COFF names and
the jump implementations.

| First RVA | Last thunk RVA | Count | First and last procedure |
| --- | --- | ---: | --- |
| 0x4664C | 0x466CA | 22 | QueryPerformanceCounter through timeGetTime |
| 0x77570 | 0x77756 | 82 | GlobalFree through GetDeviceCaps |
| 0x78778 | 0x787AE | 10 | DirectInputCreateA through DirectPlay ordinal 1 |

The first group ends at Lisa_RenderScene. The second follows the end of
strcat's authenticated extent. The third ends before _filelength. In the
first two cases the exact boundary and in the third case the intervening
alignment distinguish the SDK thunks from their neighbors. Two additional
indirect jumps at RVAs 0x6EE2D and 0x6EE42 use the GetOEMCP and GetACP
slots inside the CRT routine getSystemCP. Its preserved FPO extent includes
both instructions. The separate SDK entries for those slots are at RVAs
0x77660 and 0x7765A. The network callers at 0x5A696 and 0x5A851 use the
last two SDK thunks through DirectPlay ordinals 2 and 1 respectively.

LINK 4.20 accepts each decorated symbol with one leading underscore removed
in the order file. The production link places each group among the existing
source COMDATs in original RVA order. Verification checks the order of all
source functions and imports, the SDK archive owner, group contiguity,
the indirect JMP, its relocation and the resolved IAT target. Absolute
function RVAs still depend on preceding code sizes and alignment.
