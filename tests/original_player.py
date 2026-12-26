"""Generate numeric reference traces from the supported Hopmon 2.0 ZIP.

Only the XPac routines run in a bounded x86 emulator. Map queries, sound, frame
selection, crystal inventory and the math library are provided by this harness.
No Windows services, original process, installer or graphics stack are started.
"""
import hashlib
import math
from pathlib import Path
from struct import pack, unpack_from
import sys
import zipfile

from unicorn import Uc, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_ECX, UC_X86_REG_ESP, UC_X86_REG_EIP, UC_X86_REG_EBP

PLAYER, GAME, CHIP, STACK, END = 0x800000, 0x801000, 0x802000, 0x81f000, 0x81f800
MOVE, SLIDE, STEP = 0x427be0, 0x427d10, 0x428010


def load_image(archive):
    with zipfile.ZipFile(archive) as z:
        data = z.read(next(n for n in z.namelist() if Path(n).name.lower() == 'hopmon.exe'))
    if hashlib.sha256(data).hexdigest() != '6f4acb933e1692d97cc18819204c605287f72a71b9f62e1210ff8908be85930b':
        raise ValueError('Expected the original English Hopmon 2.0 executable')
    u = Uc(UC_ARCH_X86, UC_MODE_32)
    pe = unpack_from('<I', data, 60)[0]
    count, optional = unpack_from('<H12xH', data, pe + 6)
    start = pe + 24 + optional
    u.mem_map(0x400000, 0x400000)
    for i in range(count):
        offset, size, raw = unpack_from('<III', data, start + i*40 + 12)
        if size:
            u.mem_write(0x400000 + offset, data[raw:raw+size])
    u.mem_map(PLAYER, 0x20000)
    u.mem_write(CHIP, pack('<f', 40.0))
    return u


class Player:
    def __init__(self, machine):
        self.u = machine
        # Call sites with a predetermined callee-cleanup stack size and result.
        self.services = {
            0x427c96:(0, GAME), 0x428070:(0, GAME), 0x4285ba:(0, GAME),
            0x427c9d:(12, 0), 0x428077:(12, 0), 0x4285c1:(12, 0),
            0x427b74:(8, 0), 0x427b94:(8, 0), 0x427bb4:(8, 0), 0x427bd4:(8, 0),
            0x42811e:(0, CHIP), 0x42820c:(0, CHIP), 0x428311:(0, CHIP), 0x42832f:(0, CHIP),
            0x42861b:(8, 0), 0x4285cf:(0, 0),
        }
        self.frames = (0x427dad,0x4281d8,0x4281f0,0x4281fc,0x428227,0x4283a7,0x4285d9)
        for address in [*self.services, *self.frames, 0x427c7b,0x427d9f,0x427cd9,0x42856d,
                        0x42859f,0x4285fd,0x428194,0x42823a,0x42834b]:
            machine.hook_add(UC_HOOK_CODE, self.service, begin=address, end=address)

    def read(self, p, fmt='I'):
        return unpack_from('<'+fmt, self.u.mem_read(p, 4))[0]

    def service(self, u, addr, size, _):
        sp, bp = u.reg_read(UC_X86_REG_ESP), u.reg_read(UC_X86_REG_EBP)
        target = addr + size
        remove, result = self.services.get(addr, (0, 0))
        if addr in self.frames:
            self.frame = self.read(sp)
            remove = 4
        elif addr in (0x427c7b, 0x427d9f):
            remove, result = 8, self.blocked
        elif addr == 0x427cd9:
            result = self.carry
        elif addr == 0x42856d:
            remove, result = 8, self.warp
        elif addr == 0x42859f:
            result = self.carry
        elif addr == 0x4285fd:
            self.carry -= 1
        elif addr == 0x428194:
            u.mem_write(bp-0x34, pack('<f', math.sin(self.read(sp, 'f'))))
            target, remove = 0x42819f, 4
        elif addr in (0x42823a, 0x42834b):
            # Sample displacement before the engine applies it to the model matrix.
            jump = addr == 0x42823a
            self.distance = self.read(bp-(8 if jump else 16),'f')
            self.height = self.read(bp-12,'f') if jump else 0.
            target = 0x42828c if jump else 0x428399
            remove = 8
        u.reg_write(UC_X86_REG_EAX, int(result))
        u.reg_write(UC_X86_REG_ESP, sp+remove)
        u.reg_write(UC_X86_REG_EIP, target)

    def call(self, address, direction=0):
        self.u.reg_write(UC_X86_REG_ECX, PLAYER)
        self.u.mem_write(STACK, pack('<II', END, direction))
        self.u.reg_write(UC_X86_REG_ESP, STACK)
        self.u.emu_start(address, END, count=1000)
        if self.u.reg_read(UC_X86_REG_EIP) != END:
            raise RuntimeError('Unexpected player code path')

    def trace(self, kind, direction, count):
        self.u.mem_write(PLAYER, bytes(256))
        self.u.mem_write(PLAYER+0x5c, pack('<6I',GAME,1,0,2,2,0))
        self.frame = self.distance = self.height = 0
        self.carry = count
        self.blocked = kind == 'wall'
        self.warp = kind == 'warp'
        if kind in ('hop','wall'):
            self.call(MOVE, direction)
        elif kind == 'arrow':
            self.call(SLIDE, direction)
        for tick in range(401):
            if tick:
                self.call(STEP)
            fields = [self.read(PLAYER+x) for x in (0x60,0x64,0x68,0x6c,0x70,0x8c)]
            yield (kind, direction, count, tick, *fields, self.frame, self.carry,
                   round(self.distance,5),round(self.height,5))
            if fields[0] == 4 or (kind in ('hop','wall','arrow') and fields[0] == 1):
                break


def generate(source, target):
    player = Player(load_image(source))
    with open(target, 'w', encoding='ascii', newline='\n') as stream:
        for kind, loads in [('hop',[0,1,4,9,16]),('wall',[0]),('arrow',[0]),('warp',[0,1,4]),('idle',[0])]:
            for direction in range(1 if kind in ('warp','idle') else 4):
                for count in loads:
                    for row in player.trace(kind,direction,count):
                        print(*row,file=stream)


if __name__ == '__main__':
    generate(sys.argv[1],sys.argv[2])
