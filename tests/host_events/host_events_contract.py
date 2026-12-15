"""Compare the Windows race notice handler and its live publication order."""
from dataclasses import dataclass
import struct

from table_init.contract import BASE, PRESERVED, STACK, OriginalImage, read_word, row, words
from unicorn import UC_HOOK_CODE, UC_HOOK_MEM_INVALID, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE, UcError
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_ECX, UC_X86_REG_EDX, UC_X86_REG_EFLAGS, UC_X86_REG_ESP

ENTRY, CALLER, SITE = 0x417D20, 0x4172B0, 0x4174FF
NOTIFY, FORMAT = 0x441170, 0x4695C0
EVENT, HOST_QUIT, HOST_RESTART, INDEX = 0x54F97C, 0x5532AC, 0x563CE4, 0x54F9A8
FLAGS, PLAYER_SLOT, RACER_SLOT = 0x6036F0, 0x552FFC, 0x5DAFFC
SETTINGS, LANGUAGE, MESSAGES = 0x6393A0, 0x639933, 0x495BE8
PLAYERS, PEERS, RACERS, ALTERNATE = 0x741000, 0x742000, 0x751000, 0x771000
INVALID, PLAYER_BYTES, RACER_BYTES = 0x790000, 0x4C, 0x484C
CALLS = dict(_Race_AddNotification=NOTIFY, _sprintf=FORMAT)
DATA = dict(_g_gameNetworkEventCode=EVENT, _g_gameHostQuitFlag=HOST_QUIT,
            _g_gameHostRestartFlag=HOST_RESTART, _g_gameQuittingPlayerIndex=INDEX,
            _g_gamePlayerQuitFlags=FLAGS, _g_pGamePlayers=PLAYER_SLOT, _g_pGameRacerStates=RACER_SLOT,
            _g_gameSavedSettings=SETTINGS, _g_networkEventMessages=MESSAGES)
GLOBALS = (EVENT, HOST_QUIT, HOST_RESTART, INDEX, PLAYER_SLOT, RACER_SLOT, LANGUAGE)


@dataclass(frozen=True)
class Scenario:
    event: int
    language: int = 0
    quitter: int = 1
    quit: int = 0
    restart: int = 0
    departed: int = 0
    replace: str = ''
    fault: str = ''
    direction: int = 0


class HostOracle(OriginalImage):
    def __init__(self, root):
        super().__init__(root, ENTRY, 366, 'ae3c731397a3bd4937f018017d5142961d0d0963b708aa18072e398beb4075a8',
                         CALLER, SITE, 2664, 'cede02b6a866b89a80c5459fdda69148eaa8ee5a1fcfc73e5493cd5a614987f2')
        assert self.image[MESSAGES-BASE:MESSAGES-BASE+21] == b'%s HAS QUIT THE GAME\0'

    def observe(self, code, case):
        e = self.mapped((), code, caller=True)
        e.reg_write(UC_X86_REG_EFLAGS, 0x202 | (case.direction << 10))
        e.mem_map(PLAYERS, 0x2000)
        for address in (RACERS, ALTERNATE):
            e.mem_map(address, 0x20000)
            e.mem_write(address, b'\x6D' * 0x20000)
        for bank, prefix in ((PLAYERS, b'P'),(PEERS,b'Q')):
            for i in range(8):
                label = prefix + b'LAYER ' + str(i).encode() + b'\0'
                e.mem_write(bank + PLAYER_BYTES * i + 60, label)
        for address, value in ((EVENT, case.event), (HOST_QUIT, case.quit), (HOST_RESTART, case.restart),
                               (INDEX, 0x100000 if case.fault == 'flags' else case.quitter),
                               (PLAYER_SLOT, PLAYERS), (RACER_SLOT, INVALID if case.fault == 'racer' else RACERS),
                               (LANGUAGE, case.language)):
            e.mem_write(address, words(value))
        e.mem_write(FLAGS - 4, words(0x5A5A, *([case.departed] * 8), 0x6B6B))
        e.mem_write(NOTIFY,b'\xc3')
        e.mem_write(FORMAT,b'\xc3')
        trace, faults, notifications = [], [], []

        def text(uc, ptr):
            return bytes(uc.mem_read(ptr, 100)).split(b'\0', 1)[0]

        def service(uc, address, size, data):
            sp = uc.reg_read(UC_X86_REG_ESP)
            args = [read_word(uc, sp + 4 + 4 * i) for i in range(3 if address == FORMAT else 4)]
            if address == FORMAT:
                buffer, fmt, name = args
                output = text(uc,fmt) % text(uc,name)
                assert STACK - 140 <= buffer < STACK and len(output) < 100
                uc.mem_write(buffer, output + b'\0')
                trace.append(('format',fmt,name,output.hex()))
                if case.replace == 'after-format':
                    uc.mem_write(INDEX,words(2))
                result = len(output)
            else:
                ptr, duration, dy, target = args
                message = text(uc,ptr)
                trace.append(('notification','stack' if STACK - 140 <= ptr < STACK else ptr,
                              message.hex(),duration,dy,target))
                notifications.append(message.hex())
                result = -1 if case.replace == 'notification-full' else len(notifications)-1
                if case.replace == 'after-notify':
                    uc.mem_write(INDEX, words(3))
                    uc.mem_write(RACER_SLOT, words(ALTERNATE))
                elif case.replace == 'chain' and case.event == 100 and len(notifications) == 1:
                    uc.mem_write(EVENT,words(101))
                    uc.mem_write(LANGUAGE,words(5))
                elif case.replace == 'chain-player' and case.event == 101 and len(notifications) == 1:
                    uc.mem_write(EVENT,words(102))
            uc.reg_write(UC_X86_REG_EAX,result)
            uc.reg_write(UC_X86_REG_ECX,0x13579BDF)
            uc.reg_write(UC_X86_REG_EDX,0x2468ACE0)

        def memory(uc, kind, address, size, value, operation):
            in_flags = FLAGS - 4 <= address < FLAGS + 36
            in_racers = any(bank <= address < bank + 0x20000 for bank in (RACERS, ALTERNATE))
            if address not in GLOBALS and not in_flags and not in_racers:
                return
            if operation == 'read':
                value = int.from_bytes(uc.mem_read(address,size),'little')
            trace.append((operation,address,size,value))
            if case.replace == 'after-first-racer-store' and operation == 'write' and in_racers:
                if address == RACERS + case.quitter * RACER_BYTES + 0x528:
                    uc.mem_write(INDEX,words(0))
                    uc.mem_write(RACER_SLOT,words(ALTERNATE))
            if case.replace == 'player-after-index' and operation == 'read' and address == INDEX:
                uc.mem_write(PLAYER_SLOT,words(PEERS))

        def fault(uc, kind, address, size, value, data):
            faults.append((kind,address,size))
            return False

        for address in (NOTIFY,FORMAT):
            e.hook_add(UC_HOOK_CODE,service,begin=address,end=address)
        e.hook_add(UC_HOOK_MEM_READ,memory,'read')
        e.hook_add(UC_HOOK_MEM_WRITE,memory,'write')
        e.hook_add(UC_HOOK_MEM_INVALID,fault)
        regs = tuple(e.reg_read(reg) for reg in PRESERVED)
        try:
            e.emu_start(SITE,SITE+5,count=2000)
        except UcError:
            if not faults:
                raise
        if not faults:
            assert e.reg_read(UC_X86_REG_ESP)==STACK
            assert tuple(e.reg_read(reg) for reg in PRESERVED) == regs
            assert (e.reg_read(UC_X86_REG_EFLAGS)>>10)&1==case.direction
        elif code is None:
            wanted = FLAGS + 4 * 0x100000 if case.fault == 'flags' else INVALID + RACER_BYTES + 0x528
            assert faults[0][1:] == (wanted,4)
        final_globals=[read_word(e,address) for address in (*GLOBALS, *(FLAGS+4*i for i in range(8)))]
        vehicles=[struct.unpack('<3I',e.mem_read(bank+RACER_BYTES*i+0x374,12)) +
                  (read_word(e,bank+RACER_BYTES*i+0x528),) for bank in (RACERS,ALTERNATE) for i in range(6)]
        return dict(final=dict(words=final_globals, vehicles=vehicles, faults=faults, notifications=notifications),
                    accesses=trace)

    def compare(self,bodies):
        inputs=[
            *({'event':event,'language':language} for event in (100,101,102) for language in range(6)),
            {'event':100,'quit':9}, {'event':101,'restart':-2}, {'event':102,'quit':1},
            {'event':102,'departed':-1}, {'event':102,'quitter':0}, {'event':102,'quitter':7},
            {'event':99}, {'event':-1}, {'event':103}, {'event':102,'fault':'flags'}, {'event':102,'fault':'racer'},
            {'event':102,'replace':'after-format'}, {'event':102,'replace':'after-notify'},
            {'event':102,'replace':'after-first-racer-store'}, {'event':102,'replace':'player-after-index'},
            {'event':102,'replace':'notification-full'}, {'event':100,'replace':'chain'},
            {'event':101,'replace':'chain-player'},
        ]
        cases=(Scenario(**data,direction=flag) for flag in (0,1) for data in inputs)
        return [row(str(case), self.observe(None,case),
                    {role:self.observe(body,case) for role,body in bodies.items()}) for case in cases]
