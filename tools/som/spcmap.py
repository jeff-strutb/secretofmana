#!/usr/bin/env python3
"""spcmap.py: the code map of the sound driver.

    spcmap.py            check the map and print its totals
    spcmap.py --lives    print what each routine's callers read after it

The driver is the 0x1398 bytes at C3:074A, which the S-CPU loads to $0200 of
the sound processor's memory; both versions of the game hold the same ones.
The names are in config/som/spc: routines.csv (every routine's entry, file and,
for the equivalence check, its arguments and results), tables.csv, ram.csv,
io.csv, dsp.csv, labels.csv (the branch targets inside routines), operands.csv
(operands that are not simply the name at their address) and immediates.csv
(immediates that stand for an address or a DSP register).

The map is complete when every byte from $0200 to $1417 is an instruction that
some routine's flow reaches, every routine runs up to the next one's entry,
and the tables fill the rest.
"""
import csv, os, sys

import rom, spc700

CONFIG = os.path.join(rom.ROOT, 'config', 'som', 'spc')
BUILD = os.path.join(rom.BUILD, 'spc')
IMAGE_ROM, IMAGE, IMAGE_SIZE = 0x03074A, 0x0200, 0x1398
IMAGE_END = IMAGE + IMAGE_SIZE
FIRST_TABLE = 'TransferModes'       # the code ends where it begins

# RETs that go where two pushes before them say. RET address: table.
DISPATCH = {0x056C: 'TrackCommands', 0x100E: 'ControlCommands', 0x1213: 'TransferModes'}
# One of them serves a second routine as a plain return: RET address: the
# only entry from which it is a jump through the table.
ONLY_FROM = {0x056C: 0x054E}
# Branches to such a RET that are plain returns: nothing was pushed for them.
PLAIN = {0x0FFF, 0x11F6}
# What each PUSH P is for: the flags tested after the matching POP P.
SAVED_FLAGS = {0x04A5: 'c', 0x050B: 'n', 0x063F: 'c', 0x0686: 'c', 0x06C5: 'n', 0x06F6: 'c', 0x0AE7: 'c',
               0x0C2F: 'n', 0x0FAB: 'c', 0x103B: 'c', 0x1095: 'c', 0x10F4: 'c'}
# A pop of a return address: the entries of the routines whose caller is returned to.
DROPS = {0x09BD: (0x03B1,), 0x0FF7: (0x0E10, 0x0F11)}


def rows(name):
    path = os.path.join(CONFIG, name)
    if not os.path.exists(path):
        return []
    out = list(csv.DictReader(open(path)))
    for r in out:
        r['address'] = int(r['address'], 16)
        if 'size' in r:
            r['size'] = int(r['size'])
    return out


def image():
    """The driver's bytes, the same in both versions."""
    a, b = (rom.load(v)[IMAGE_ROM - 2:IMAGE_ROM + IMAGE_SIZE] for v in ('us', 'jp'))
    if a != b or a[0] | a[1] << 8 != IMAGE_SIZE:
        raise SystemExit('spcmap.py: the two versions do not hold the same driver')
    return a[2:]


class Map:
    def __init__(self):
        self.bytes = image()
        self.mem = bytearray(0x10000)
        self.mem[IMAGE:IMAGE_END] = self.bytes
        self.routines = rows('routines.csv')
        self.tables = rows('tables.csv')
        self.ram = rows('ram.csv')
        self.io = rows('io.csv')
        self.labels = rows('labels.csv')
        self.entry = {r['address']: r for r in self.routines}
        self.table = {t['name']: t for t in self.tables}
        self.code_end = self.table[FIRST_TABLE]['address']
        starts = sorted(self.entry) + [self.code_end]
        for a, b in zip(starts, starts[1:]):
            self.entry[a]['size'] = b - a
        self.trace()

    def word(self, a):
        return self.mem[a] | self.mem[a + 1] << 8

    def targets(self, name):
        t = self.table[name]
        return [self.word(t['address'] + k) for k in range(0, t['size'], 2)]

    def flow(self, a):
        """(successors within the routine, called address or None)."""
        op = self.mem[a]
        v = spc700.operands(op, self.mem[a + 1:a + 3], a)
        n = spc700.length(op)
        if op == 0x6F:
            return [], None
        if op == 0x5F:
            return [v['a']], None
        if op == 0x2F:
            return [v['r']], None
        if op == 0x3F:
            return [a + n], v['a']
        return [a + n] + ([v['r']] if 'r' in v else []), None

    def trace(self):
        self.code, work = {}, [IMAGE] + sum((self.targets(t) for t in DISPATCH.values()), [])
        self.branch_targets = set()
        while work:
            a = work.pop()
            if a in self.code or not IMAGE <= a < IMAGE_END:
                continue
            succ, call = self.flow(a)
            self.code[a] = spc700.length(self.mem[a])
            if self.mem[a] != 0x6F:
                self.branch_targets.update(s for s in succ if s != a + self.code[a])
            work += succ + ([call] if call else [])

    def problems(self):
        out = []
        owner = {}
        for a, n in self.code.items():
            for b in range(a, a + n):
                if b in owner:
                    out.append('$%04X lies in two instructions' % b)
                owner[b] = a
        for b in range(IMAGE, self.code_end):
            if b not in owner:
                out.append('$%04X is neither code nor table' % b)
        for b in owner:
            if b >= self.code_end:
                out.append('$%04X is both code and table' % b)
        called = {self.flow(a)[1] for a in self.code} - {None}
        for t in DISPATCH.values():
            called |= set(self.targets(t))
        for a in sorted(called):
            if a not in self.entry:
                out.append('$%04X is called but is no routine' % a)
        for a in self.entry:
            if a not in self.code:
                out.append('$%04X is no instruction' % a)
        at = self.code_end
        for t in self.tables:
            if t['address'] != at:
                out.append('%s does not start where the table before it ends' % t['name'])
            at = t['address'] + t['size']
        if at != IMAGE_END:
            out.append('the tables end at $%04X' % at)
        return out

    def owner(self, a):
        """The routine a code address lies in."""
        e = max(x for x in self.entry if x <= a)
        return self.entry[e]

    # ------------------------------------------------- what callers read
    def jumps(self, a, entry):
        """The routines a RET goes to through its table, in a flow from entry."""
        if a in DISPATCH and ONLY_FROM.get(a, entry) == entry:
            return self.targets(DISPATCH[a])
        return []

    def reach(self, entry):
        """The instructions run from an entry on up to its return, calls stepped over."""
        seen, work = set(), [entry]
        while work:
            a = work.pop()
            if a in seen or a not in self.code:
                continue
            seen.add(a)
            work += self.flow(a)[0] + self.jumps(a, entry)
        return seen

    def solve(self, entry, after):
        """What each instruction from an entry on finds in use, given what is
        in use after its return. A call takes what its routine reads, and
        passes on what the routine leaves alone."""
        nodes = self.reached[entry]
        live = dict.fromkeys(nodes, frozenset())
        changed = True
        while changed:
            changed = False
            for a in nodes:
                succ, call = self.flow(a)
                out = after if self.mem[a] == 0x6F else frozenset()
                for x in succ + self.jumps(a, entry):
                    out |= after if a in PLAIN and x in DISPATCH else live.get(x, frozenset())
                if call:
                    now = self.reads.get(call, frozenset()) | (out & self.passes.get(call, frozenset()))
                else:
                    uses, sets = self.effects[self.mem[a]]
                    if self.mem[a] == 0x0D:
                        uses = frozenset(SAVED_FLAGS[a])
                    now = uses | (out - sets)
                if now != live[a]:
                    live[a] = now
                    changed = True
        return live

    def lives(self):
        """Routine entry -> the registers and flags some caller reads after it."""
        every = frozenset('axynzc')
        self.effects = {op: registers(op) for op in range(256)}
        self.reached = {e: sorted(self.reach(e), reverse=True) for e in self.entry}
        self.reads, self.passes = {}, {}
        while True:
            before = dict(self.reads), dict(self.passes)
            for e in self.entry:
                self.reads[e] = self.solve(e, frozenset())[e]
                self.passes[e] = self.solve(e, every)[e]
            if before == (self.reads, self.passes):
                break
        out = {e: frozenset() for e in self.entry}
        solved = {}
        while True:
            before = dict(out)
            for e in self.entry:
                if solved.get(e, (None,))[0] != out[e]:
                    solved[e] = out[e], self.solve(e, out[e])
                live = solved[e][1]
                for a in self.reached[e]:
                    call = self.flow(a)[1]
                    if call:
                        out[call] |= live[a + 3]
                    for t in self.jumps(a, e) + ([] if call else self.flow(a)[0]):
                        if t in self.entry:
                            out[t] |= out[e]
                    for t in DROPS.get(a, ()):
                        out[e] |= out[t]
            if before == out:
                return out


def registers(op):
    """(registers and flags an instruction reads, those it sets). V and H are
    left out: the driver has no instruction that tests them."""
    t = spc700.OPS[op][0]
    m, _, args = t.partition(' ')
    m = m.split('.')[0]
    first = args.split(',')[0]
    uses, sets = set(), set()
    if '+x' in args or '(x' in args:
        uses.add('x')
    if '+y' in args or '(y' in args:
        uses.add('y')
    if '(x+)' in args:
        sets.add('x')
    reg = {'a': 'a', 'x': 'x', 'y': 'y'}
    last = args.split(',')[-1]
    nz = {'n', 'z'}
    if m in ('or', 'and', 'eor', 'adc', 'sbc'):
        if first == 'a':
            uses.add('a'); sets.add('a')
        sets |= nz
        if m in ('adc', 'sbc'):
            uses.add('c'); sets.add('c')
    elif m == 'cmp':
        if first in reg:
            uses.add(first)
        sets |= nz | {'c'}
    elif m == 'mov':
        if last in reg:
            uses.add(last)
        if first in reg:
            sets |= {first} | nz
    elif m == 'movw':
        if first == 'ya':
            sets |= {'a', 'y'} | nz
        else:
            uses |= {'a', 'y'}
    elif m in ('addw', 'subw', 'cmpw'):
        uses |= {'a', 'y'}
        sets |= nz | {'c'}
        if m != 'cmpw':
            sets |= {'a', 'y'}
    elif m == 'mul':
        uses |= {'a', 'y'}; sets |= {'a', 'y'} | nz
    elif m == 'div':
        uses |= {'a', 'y', 'x'}; sets |= {'a', 'y'} | nz
    elif m in ('asl', 'lsr', 'rol', 'ror', 'xcn', 'inc', 'dec'):
        if first in reg:
            uses.add(first); sets.add(first)
        if m in ('rol', 'ror'):
            uses.add('c')
        sets |= nz
        if m in ('asl', 'lsr', 'rol', 'ror'):
            sets.add('c')
    elif m in ('incw', 'decw'):
        sets |= nz
    elif m in ('tset', 'tclr'):
        uses.add('a'); sets |= nz
    elif m == 'push':
        uses |= {'n', 'z', 'c'} if first == 'p' else {first}
    elif m == 'pop':
        sets |= {'n', 'z', 'c'} if first == 'p' else {first}
    elif m in ('bpl', 'bmi'):
        uses.add('n')
    elif m in ('beq', 'bne'):
        uses.add('z')
    elif m in ('bcc', 'bcs'):
        uses.add('c')
    elif m == 'cbne':
        uses.add('a')
    elif m == 'dbnz' and first == 'y':
        uses.add('y'); sets.add('y')
    elif m == 'mov1':
        (sets if first == 'c' else uses).add('c')
    elif m in ('clrc', 'setc'):
        sets.add('c')
    return frozenset(uses), frozenset(sets)


RESULTS = {'': '', 'a': 'a', 'slot': 'y', 'ended': '', 'restart': ''}


def undeclared(m):
    """Registers a caller reads that a routine's row does not vouch for."""
    out = []
    for e, live in sorted(m.lives().items()):
        r = m.entry[e]
        held = set(RESULTS[r['returns']]) | set(r['keeps'].split())
        if '&x' in r['args'] or r['ends'] == 'block':
            held.add('x')
        if r['ends'] in ('never', 'main'):
            continue
        missing = live - held
        if missing:
            out.append((e, r['name'], ' '.join(sorted(missing))))
    return out


def main(argv):
    m = Map()
    if '--lives' in argv:
        for e, live in sorted(m.lives().items()):
            print('%04X %-22s %s' % (e, m.entry[e]['name'], ' '.join(sorted(live))))
        return 0
    bad = m.problems() + ['%04X %s: callers read %s' % x for x in undeclared(m)]
    for b in bad:
        print(b)
    code = sum(r['size'] for r in m.routines)
    print('%d routines, %d code bytes; %d tables, %d bytes; %d in all' % (
        len(m.routines), code, len(m.tables), sum(t['size'] for t in m.tables),
        code + sum(t['size'] for t in m.tables)))
    return 1 if bad else 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
