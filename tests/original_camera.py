"""Check the original Hopmon 2.0 camera and its input dispatcher in isolation."""
import math
import sys
from struct import pack, unpack_from

from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_EBP, UC_X86_REG_ECX, UC_X86_REG_EIP, UC_X86_REG_ESP

from original_player import load_image, END, GAME, PLAYER, STACK

CAMERA = PLAYER + 0x3000
RESET, ADVANCE, INPUT, INPUT_END = 0x421370, 0x421790, 0x4209A3, 0x420ABC


class Camera:
    def __init__(self, archive):
        self.u = load_image(archive)
        self.u.mem_write(GAME+0x20, pack('<III', CAMERA, 0, PLAYER))
        self.u.mem_write(PLAYER+0x60, pack('<I', 1))  # XPac is idle.
        # Omit only the player position and D3D matrix computations. Capture the
        # direction that would be sent to XPac::StartMoving without moving it.
        for pc, stop in [(0x4213B3, 0x421441), (0x4217B5, 0x421ADE),
                         (0x4218A8, 0x421936), (0x420A96, INPUT_END)]:
            self.u.hook_add(UC_HOOK_CODE, self.skip, stop, begin=pc, end=pc)

    def skip(self, u, address, size, stop):
        if address == 0x420A96:
            sp = u.reg_read(UC_X86_REG_ESP)
            self.move, = unpack_from('<I', u.mem_read(sp, 4))
        u.reg_write(UC_X86_REG_EIP, stop)

    def run(self, pc, end=END):
        self.u.reg_write(UC_X86_REG_ECX, CAMERA)
        self.u.reg_write(UC_X86_REG_EBP, STACK)
        self.u.reg_write(UC_X86_REG_ESP, STACK-0x60 if pc == INPUT else STACK)
        self.u.emu_start(pc, end, count=400)
        if self.u.reg_read(UC_X86_REG_EIP) != end:
            raise RuntimeError('Unexpected camera code path')

    def advance(self, pc=ADVANCE):
        self.u.mem_write(STACK, pack('<II', END, PLAYER))
        self.run(pc)

    def tick(self, keys='', steps=1):
        # The game runs ProcessFrame once per step, then polls input once.
        for _ in range(steps):
            self.advance()
        self.move = -1
        self.u.mem_write(STACK-4, pack('<I', GAME))
        self.u.mem_write(STACK+8, pack('<I', steps))
        for i, key in enumerate('CURDL'):
            self.u.mem_write(STACK-0x28-i*4, pack('<I', int(key in keys)))
        self.run(INPUT, INPUT_END)
        self.state, self.age = unpack_from('<II', self.u.mem_read(CAMERA+8, 8))
        self.pitch, self.yaw, self.view = unpack_from('<ffI', self.u.mem_read(CAMERA+0x2C, 12))


def check(archive):
    c = Camera(archive)
    for keys, state, view, spin in [('CR', 2, 3, -1), ('CL', 3, 1, 1), ('CRL', 2, 3, -1)]:
        c.advance(RESET)
        c.tick(keys)
        assert (c.state, c.age, c.view) == (state, 0, view)
        origin = c.yaw
        assert abs(origin - math.pi) < 1e-6
        for n in range(1, 61):
            c.tick('CURL' if n == 2 else 'U')
            assert (c.state, c.age) == ((state, n) if n < 60 else (1, 0))
            assert c.view == view and c.move == (-1 if n < 60 else view)
            assert abs(math.degrees(c.yaw - origin) - spin*1.5*n) < .001
            assert abs(math.degrees(c.pitch) - (45 if n == 1 else 45.5)) < .0001
        print(keys, 'view', view, 'turn steps', n, 'delta degrees', math.degrees(c.yaw-origin))

    # A held key can begin another turn on the final tick.
    c.advance(RESET)
    c.tick('CR')
    for _ in range(3):
        c.tick('CR', 20)
    assert (c.state, c.age, c.view) == (2, 0, 2)
    for keys, direction, limit in [('CU', 1, 1.4207963943481445), ('CD', -1, 0.20000000298023224),
                                   ('CUD', 1, 1.4207963943481445)]:
        c.advance(RESET)
        c.tick(keys)
        first = math.degrees(c.pitch)
        assert abs(first - (45 + direction*.5)) < .0001
        c.tick(keys, 10)
        assert abs(math.degrees(c.pitch) - (45 + direction*5.5)) < .0001
        for _ in range(5):
            c.tick(keys, 20)
        print(keys, 'first pitch', first, 'limit radians', c.pitch)
        assert c.pitch == limit


if __name__ == '__main__':
    check(sys.argv[1])
