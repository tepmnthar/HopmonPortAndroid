"""Check XPacFireList 0x426DC0 behavior directly in the supplied x86 image.

The real slot loops, sphere checks, shield decrement, state reads and projectile
consumption run in Unicorn. Provide only point distance math and UI/game side
effects (death animation and particle creation) at their call sites.
"""
import math
from struct import pack, unpack
import sys

from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_EBP, UC_X86_REG_ECX, UC_X86_REG_EIP, UC_X86_REG_ESP

from original_player import END, GAME, STACK, load_image

SHOTS, LIST, ENEMY, SHOT = 0x802000, 0x803000, 0x804000, 0x805000
COLLIDE = 0x426DC0


def check(machine, enemies, directions, expected):
    def put(address, fmt, *values):
        machine.mem_write(address, pack('<' + fmt, *values))

    def read(address):
        return unpack('<I', machine.mem_read(address, 4))[0]

    def position(address):
        return unpack('<3f', machine.mem_read(address + 8, 12))

    machine.mem_write(SHOTS, bytes(0x4000))
    put(SHOTS + 4, 'I', GAME)
    put(GAME + 0x2c, 'I', LIST)
    for i, (breakable, hp) in enumerate(enemies):
        enemy = ENEMY + i * 256
        put(LIST + 8 + 4 * i, 'I', enemy)
        put(enemy + 8, '4f', 80, 20, 0, 15)
        put(enemy + 0x60, 'I', 1)
        put(enemy + 0x88, 'II', breakable, hp)
    for i, direction in enumerate(directions):
        shot = SHOT + i * 256
        put(SHOTS + 8 + 4 * i, 'I', shot)
        put(shot + 8, '4f', 80, 20, 0, 8)
        put(shot + 0x8c, 'III', 1, 0, direction)

    deaths, hits = [], []

    def service(u, address, size, _):
        sp, bp = u.reg_read(UC_X86_REG_ESP), u.reg_read(UC_X86_REG_EBP)
        if address == 0x40F8F7:
            # Replace D3DFindDistance and fstp with their scalar result.
            p, q = read(sp), read(sp + 4)
            put(bp - 12, 'f', math.dist(position(p - 8), position(q - 8)))
            target, remove = 0x40F902, 8
        elif address == 0x41C50F:
            enemy = u.reg_read(UC_X86_REG_ECX)
            deaths.append(((enemy - ENEMY) // 256, read(sp)))
            put(enemy + 0x60, 'I', 4)
            target, remove = address + size, 4
        else:
            # Record the projectile and enemy indices at CreatePacFireHit.
            hits.append((read(bp - 4), read(bp - 0x10)))
            target, remove = address + size, 12
        u.reg_write(UC_X86_REG_EIP, target)
        u.reg_write(UC_X86_REG_ESP, sp + remove)

    hooks = [machine.hook_add(UC_HOOK_CODE, service, begin=address, end=address)
             for address in (0x40F8F7, 0x41C50F, 0x426ECB)]
    machine.reg_write(UC_X86_REG_ECX, SHOTS)
    put(STACK, 'I', END)
    machine.reg_write(UC_X86_REG_ESP, STACK)
    machine.emu_start(COLLIDE, END, count=10000)
    if machine.reg_read(UC_X86_REG_EIP) != END:
        raise RuntimeError('Incomplete collision pass')
    for hook in hooks:
        machine.hook_del(hook)
    states = [read(SHOT + i * 256 + 0x8c) for i in range(len(directions))]
    if (hits, deaths, states) != expected:
        raise RuntimeError((enemies, directions, hits, deaths, states))


def main(source):
    machine = load_image(source)
    fragile, immune, shield = (1, 1), (0, 1), (1, 2)
    check(machine, [fragile, fragile], [1], ([(0, 0), (0, 1)], [(0, 1), (1, 1)], [0]))
    check(machine, [immune, fragile], [1], ([(0, 1)], [(1, 1)], [0]))
    check(machine, [immune], [1], ([], [], [0]))
    check(machine, [shield], [1, 0, 3], ([(0, 0), (1, 0)], [(0, 0)], [0, 0, 1]))
    print('XPacFireList: overlap, mixed, immune and shield cases passed')


if __name__ == '__main__':
    main(sys.argv[1])
