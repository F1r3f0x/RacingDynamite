"""Complete original/C pause menu behavior,ordered shared state,FP and faults."""
import itertools,json,struct
from unicorn import UC_HOOK_CODE,UC_HOOK_MEM_READ,UC_HOOK_MEM_WRITE,UC_PROT_READ,UC_PROT_NONE,UcError,UC_HOOK_MEM_INVALID
from unicorn.x86_const import *
from matching_core import Coff
from port_leaf_contract import bind_body
from memory_digest import memory_digest
from table_init.contract import OriginalImage,words,digest,CANDIDATE,STACK,STOP,PRESERVED,VALUES
DATA=0xa10000;SURFACE=DATA+0x10000
public={'_g_pShadeTable5DFE64': 6159972, '_g_gameSavedSettings': 6525856, '_g_raceNetworkState': 5582608, '_g_pGameSurfaceBuffer563D40': 5651776, '_g_pauseMenuSelection': 5651460, '_g_gameWidth553000': 5582848, '??_C@_02EEGL@00?$AA@': 4822276, '_g_pCreditIconSprite': 5408744, '_g_gameSurfaceBuffer563DB0': 5651888, '_g_gameMode527F6C': 5406572, '_g_spriteRenderLookup': 6550232, '_g_logStringFormat': 4792552, '_g_CurrentCdTrackNumber': 5582420, '_g_pauseMenuStrings': 4803928, '_g_pGameColorLookup': 5398116, '_g_PlayerCarChoice': 5583016, '_g_hudPositionFormat': 4799608, '_g_IsAttractDemoMode': 6139888, '_g_ChampionshipCredits': 5582632, '_g_fonts': 6550240, '_g_gameHeight563C10': 5651472, '_g_TimeTrialActive': 5651872, '_g_SystemFonts': 5582800}
calls={'_Font_DrawText': 4548192, '_Font_GetTextWidth': 4547792, '_Gfx_ConfigureDispatch': 4549824, '_Gfx_DrawDispatch': 4549920, '_Menu_AddBackgroundNode': 4198720, '_Menu_ClearBackgroundNodes': 4198640, '_Menu_DrawBackground': 4198800, '_Race_ShadeBlit': 4481600, '_sprintf': 4625856}
nargs={'_Gfx_ConfigureDispatch':5,'_Font_GetTextWidth':2,'_Menu_AddBackgroundNode':5,'_Menu_DrawBackground':2,'_Menu_ClearBackgroundNodes':0,'_Font_DrawText':4,'_Gfx_DrawDispatch':3,'_Race_ShadeBlit':11,'_sprintf':3}

class Oracle(OriginalImage):
    def __init__(self,root):
        super().__init__(root,0x4383b0,1228,'cdd008492d4fd90fb00d1920ded238b59f37e9e07408cdbe5956db87dcbb27e4',4289200,4291611,2664,'cede02b6a866b89a80c5459fdda69148eaa8ee5a1fcfc73e5493cd5a614987f2')
        op,displacement=struct.unpack("<Bi",self.image[97389:97394]);assert op==0xe8 and 4291698+displacement==0x4383b0

    def observe(self, code, c):
        e = self.mapped((), code)
        e.mem_map(DATA, 327680)
        e.mem_write(DATA, b'\x9b' * 327680)
        for n, v in [('_g_pGameSurfaceBuffer563D40', DATA), ('_g_pGameColorLookup', DATA + 8192), ('_g_pShadeTable5DFE64', DATA + 12288), ('_g_pCreditIconSprite', DATA + 16384), ('_g_gameWidth553000', 320), ('_g_gameHeight563C10', 200), ('_g_pauseMenuSelection', c['selection']), ('_g_gameMode527F6C', c['mode']), ('_g_ChampionshipCredits', c['credits']), ('_g_CurrentCdTrackNumber', 7), ('_g_TimeTrialActive', c.get('tt', 0)), ('_g_IsAttractDemoMode', c.get('demo', 0)), ('_g_PlayerCarChoice', c.get('car', 0)), ('_g_raceNetworkState', c.get('network', 2))]:
            e.mem_write(public[n], words(v))
        if c.get('fault') == 'surface':
            e.mem_write(public['_g_pGameSurfaceBuffer563D40'], words(11534336 - 153600))
        e.mem_write(6527283, words(c['language']))
        e.mem_write(6526103, words(c['cd']))
        e.mem_write(public['_g_SystemFonts'], words(*range(8)))
        e.mem_write(public['_g_fonts'], b'\x00' * (30 * 1600))
        e.reg_write(UC_X86_REG_FPTAG, 65535)
        e.reg_write(UC_X86_REG_FPSW, 0)
        e.reg_write(UC_X86_REG_FPCW, c.get('cw', 895))
        e.reg_write(UC_X86_REG_EFLAGS, 1538 if c.get('df') else 514)
        if c.get('fault') in ('font', 'font-high'):
            e.mem_write(public['_g_SystemFonts'] + 12, words(1073741824 if c['fault'] == 'font' else 65536))
        if c.get('fault') == 'scratch':
            e.mem_protect(DATA + 153600 & ~4095, 4096, UC_PROT_READ)
        if c.get('fault') == 'lookup':
            e.mem_protect(public['_g_spriteRenderLookup'] & ~4095, 4096, UC_PROT_READ)
        if c.get('depth'):
            e.reg_write(UC_X86_REG_FP7, (13835058055282163712, 16383))
            e.reg_write(UC_X86_REG_FP6, (13835058055282163712, 16384))
            e.reg_write(UC_X86_REG_FPTAG, 4095)
            e.reg_write(UC_X86_REG_FPSW, 6 << 11)
        trace = []
        fault = []
        language_reads = 0
        credit_reads = 0
        fired = False
        draw_count = 0

        def access(uc, k, a, n, v, op):
            nonlocal language_reads, credit_reads
            if op == 'read' and a == 5582632:
                credit_reads += 1
                if c.get('effect') == 'third-credit-read' and credit_reads == 3:
                    uc.mem_write(a, words(0))
                    trace.append(['external-effect', a, 4, 0])
            if op == 'read' and a == 6527283:
                language_reads += 1
                if c.get('effect') == 'fifth-language-read' and language_reads == 5:
                    uc.mem_write(public['_g_SystemFonts'] + 12, words(5))
                    trace.append(['external-effect', public['_g_SystemFonts'] + 12, 4, 5])
            if op == 'read':
                v = int.from_bytes(uc.mem_read(a, n), 'little')
            else:
                v &= (1 << 8 * n) - 1
            trace.append([op, a, n, v])

        def helper(uc, a, n, u):
            nonlocal fired, draw_count
            names = [x for x, v in calls.items() if v == a]
            if not names:
                return
            name, = names
            sp = uc.reg_read(UC_X86_REG_ESP)
            args = list(struct.unpack('<' + 'I' * nargs[name], uc.mem_read(sp + 4, 4 * nargs[name])))
            if name == '_sprintf':
                uc.mem_write(args[0], b'CD\x00')
                args[0] = 'private-output'
            if name == '_Font_DrawText' and 9437184 <= args[0] < 9441280:
                pointer = args[0]
                value = bytearray()
                for j in range(32):
                    ch = bytes(uc.mem_read(pointer + j, 1))
                    value.extend(ch)
                    if ch == b'\x00':
                        break
                else:
                    raise AssertionError('unterminated private text')
                args[0] = ['private-text', value.hex()]
            if name == '_Gfx_DrawDispatch' and 9437184 <= args[1] < 9441280:
                args[1] = ['private-position', bytes(uc.mem_read(args[1], 8)).hex()]
            trace.append(['call', name, args])
            if name == '_Gfx_DrawDispatch':
                assert isinstance(args[1], list) and args[1][0] == 'private-position'
                pos = bytes.fromhex(args[1][1])
                at = DATA + 17664 + 8 * draw_count
                assert draw_count < 32
                draw_count += 1
                uc.mem_write(at, pos)
                trace.append(['external-effect', at, 8, pos.hex()])
            effect = c.get('effect')
            changes = {'configure-change': ('_Gfx_ConfigureDispatch', [(6527283, 1), (5582632, 2)]), 'first-width-change': ('_Font_GetTextWidth', [(6527283, 1), (public['_g_SystemFonts'] + 12, 5)]), 'background-change': ('_Menu_DrawBackground', [(6526103, 4294967295), (6527283, 1)]), 'draw-change': ('_Font_DrawText', [(5651460, 3), (5582632, 1)])}
            if not fired and effect in changes and (name == changes[effect][0]):
                fired = True
                for at, value in changes[effect][1]:
                    uc.mem_write(at, words(value))
                    trace.append(['external-effect', at, 4, value])
            uc.reg_write(UC_X86_REG_EAX, 17 if name == '_Font_GetTextWidth' else 0)
            uc.reg_write(UC_X86_REG_ECX, 3735928559)
            uc.reg_write(UC_X86_REG_EDX, 3405691582)
            uc.reg_write(UC_X86_REG_ESP, sp + 4)
            uc.reg_write(UC_X86_REG_EIP, int.from_bytes(uc.mem_read(sp, 4), 'little'))

        def invalid(uc, k, a, n, v, u):
            fault.append([k, a, n])
            return False
        for start, end in ((4653056, 4194304 + self.size - 1), (DATA, DATA + 327679)):
            e.hook_add(UC_HOOK_MEM_READ, access, 'read', begin=start, end=end)
            e.hook_add(UC_HOOK_MEM_WRITE, access, 'write', begin=start, end=end)
        e.hook_add(UC_HOOK_CODE, helper)
        e.hook_add(__import__('unicorn').UC_HOOK_MEM_INVALID, invalid)
        try:
            e.emu_start(CANDIDATE if code is not None else 4424624, STOP, count=2000000)
        except __import__('unicorn').UcError:
            if not fault:
                raise
        returned = e.reg_read(UC_X86_REG_EIP) == STOP and (not fault)
        assert returned or fault, ('unexpected safety cap', c)
        if returned:
            assert e.reg_read(UC_X86_REG_ESP) == STACK + 4 and tuple((e.reg_read(r) for r in PRESERVED)) == VALUES and (bool(e.reg_read(UC_X86_REG_EFLAGS) & 1024) == bool(c.get('df')))
        return dict(final=dict(returned=returned, faults=fault, image=memory_digest(e, 4653056, self.size - 458752), data=memory_digest(e, DATA, 327680), fp=[e.reg_read(r) for r in (UC_X86_REG_FPCW, UC_X86_REG_FPSW, UC_X86_REG_FPTAG)] + [e.reg_read(UC_X86_REG_FP7 - i) for i in range(c.get('depth', 0))] if returned else None, df=bool(e.reg_read(UC_X86_REG_EFLAGS) & 1024) if returned else None), accesses=trace)

    def cases(self):
        cases=[dict(language=lang,selection=sel,cd=cd,mode=mode,credits=2,effect=None) for lang,sel,cd,mode in itertools.product(range(6),range(4),(0,-1,2),(0,1))]
        cases += [dict(language=0,selection=0,cd=0,mode=0,credits=2,effect=effect) for effect in ('fifth-language-read','third-credit-read','configure-change','first-width-change','background-change','draw-change')]
        cases += [dict(language=0,selection=1,cd=0,mode=0,credits=2,network=network,tt=tt,demo=demo,car=car) for network,tt,demo,car in ((0,0,0,0),(3,0,0,5),(2,1,0,0),(2,0,1,0),(2,0,0,6))]
        cases += [dict(language=0,selection=0,cd=0,mode=0,credits=0,cw=0x7f|pc|(rc<<10),depth=depth) for pc,rc,depth in itertools.product((0,0x200,0x300),range(4),(0,2))]
        cases += [dict(language=0,selection=0,cd=0,mode=0,credits=0,df=1)]
        cases += [dict(language=0,selection=0,cd=0,mode=0,credits=0,fault=fault,df=df) for fault,df in itertools.product(('surface','scratch','lookup','font','font-high'),(0,1))]
        return cases

def linked_body(raw):
    return bind_body(Coff(raw).function('_Race_DrawPauseMenu'),CANDIDATE,calls,public)
