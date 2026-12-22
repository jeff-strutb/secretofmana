"""names.py: every address's name, for the C and the assembly alike.

  config/som/ram/<module>.csv   work RAM and cartridge RAM: us,type,count,name,meaning
  config/som/rom/<module>.csv   ROM tables: us,type,count,name,meaning
  hardware registers            their standard names (HW below)
  routines                      @routine tags in src/som (fn_XXXXXX until filed)

An address nobody has named yet has a placeholder made from it: ram_1234
($7E), ram_7F1234, sram_6000, rom_CF0000. A place inside a named field is the
name plus a decimal offset. Addresses are the US version's; the Japanese ones
come from the matched instructions (versions.py).
"""
import bisect, collections, csv, glob, os, re, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import rom as R  # noqa: E402

CFG = os.path.join(R.ROOT, 'config', 'som')
SRC = os.path.join(R.ROOT, 'src', 'som')
# The tables of place names; a set still being worked on can be named instead.
TABLES = os.environ.get('SOM_NAMES', CFG)
SIZE = {'u8': 1, 'u16': 2, 'u24': 3, 's8': 1, 's16': 2, 'u32': 4}
_HW = """2100 INIDISP 2101 OBSEL 2102 OAMADDL 2103 OAMADDH 2104 OAMDATA 2105 BGMODE 2106 MOSAIC 2107 BG1SC 2108 BG2SC
2109 BG3SC 210A BG4SC 210B BG12NBA 210C BG34NBA 210D BG1HOFS 210E BG1VOFS 210F BG2HOFS 2110 BG2VOFS 2111 BG3HOFS
2112 BG3VOFS 2113 BG4HOFS 2114 BG4VOFS 2115 VMAIN 2116 VMADDL 2117 VMADDH 2118 VMDATAL 2119 VMDATAH 211A M7SEL
211B M7A 211C M7B 211D M7C 211E M7D 211F M7X 2120 M7Y 2121 CGADD 2122 CGDATA 2123 W12SEL 2124 W34SEL 2125 WOBJSEL
2126 WH0 2127 WH1 2128 WH2 2129 WH3 212A WBGLOG 212B WOBJLOG 212C TM 212D TS 212E TMW 212F TSW 2130 CGWSEL
2131 CGADSUB 2132 COLDATA 2133 SETINI 2134 MPYL 2135 MPYM 2136 MPYH 2137 SLHV 2138 RDOAM 2139 RDVRAML 213A RDVRAMH
213B RDCGRAM 213C OPHCT 213D OPVCT 213E STAT77 213F STAT78 2140 APUIO0 2141 APUIO1 2142 APUIO2 2143 APUIO3
2180 WMDATA 2181 WMADDL 2182 WMADDM 2183 WMADDH 4016 JOYSER0 4017 JOYSER1 4200 NMITIMEN 4201 WRIO 4202 WRMPYA
4203 WRMPYB 4204 WRDIVL 4205 WRDIVH 4206 WRDIVB 4207 HTIMEL 4208 HTIMEH 4209 VTIMEL 420A VTIMEH 420B MDMAEN
420C HDMAEN 420D MEMSEL 4210 RDNMI 4211 TIMEUP 4212 HVBJOY 4213 RDIO 4214 RDDIVL 4215 RDDIVH 4216 RDMPYL
4217 RDMPYH 4218 JOY1L 4219 JOY1H 421A JOY2L 421B JOY2H 421C JOY3L 421D JOY3H 421E JOY4L 421F JOY4H""".split()
HW = {int(a, 16): n for a, n in zip(_HW[::2], _HW[1::2])}
for _c in range(8):
    for _r, _n in enumerate('DMAP BBAD A1TL A1TH A1B DASL DASH DASB A2AL A2AH NTRL'.split()):
        HW[0x4300 + 16 * _c + _r] = '%s%d%s' % (_n.rstrip('LH') if _n in ('A1TL', 'A1TH', 'DASL', 'DASH', 'A2AL', 'A2AH')
                                               else _n, _c, _n[-1] if _n in ('A1TL', 'A1TH', 'DASL', 'DASH', 'A2AL', 'A2AH') else '')

MODULES = ('common', 'engine', 'actor', 'menu', 'sprite', 'mode7', 'title', 'sound')


def module(o):
    """The part of the game an instruction belongs to: its work RAM's meaning."""
    b, a = o >> 16, o & 0xFFFF
    if b in (0, 1, 2):
        return 'engine' if a >= 0x8000 and (b != 2 or a >= 0xA000) else ('menu', 'sprite', 'actor')[b]
    return {3: 'sound', 6: 'mode7', 7: 'menu', 8: 'engine', 9: 'menu', 0xA: 'engine', 0xC: 'menu', 0xF: 'engine', 0x10: 'menu' if a >= 0x8000 else 'engine',
            0x13: 'sprite', 0x19: 'menu', 0x1B: 'actor', 0x1C: 'sprite', 0x20: 'title'}[b]


class Table:
    """Named spans, found by address."""

    def __init__(self):
        self.at, self.keys = {}, None

    def add(self, a, size, name, row):
        if a in self.at and self.at[a][1] != name:
            raise SystemExit('names: %06X is both %s and %s' % (a, self.at[a][1], name))
        self.at[a] = (size, name, row)
        self.keys = None

    def find(self, a):
        if self.keys is None:
            self.keys = sorted(self.at)
        i = bisect.bisect_right(self.keys, a) - 1
        for k in self.keys[max(0, i - 64):i + 1][::-1]:
            if k <= a < k + self.at[k][0]:
                return self.at[k][1], a - k
        return None


def read(kind):
    """module -> Table; a row whose address starts with JP: is a place only the
    Japanese version has, in the table 'jp' by its Japanese address."""
    out, jp = {}, Table()
    for m in MODULES + ('jp',):
        t = Table()
        for p in sorted(glob.glob(os.path.join(TABLES, kind, m + '*.csv'))):
            for r in csv.DictReader(l for l in open(p) if not l.startswith('#')):
                own = r['us'].startswith('JP:')
                a = int(r['us'].replace('JP:', '').replace(':', ''), 16)
                if a < 0x10000:
                    a |= 0x7E0000
                n = max(1, int(r['count'] or 1)) * SIZE[r['type']]
                (jp if own else t).add(a, n, r['name'], r)
        out[m] = t
    out['jp'] = jp
    return out


TAG = re.compile(r'@routine(_jp)?\s+([0-9A-Fa-f]{2}):([0-9A-Fa-f]{4})\s+(\w+)')


def tags():
    """(jp only, offset) -> (name, file, header text) of every filed routine."""
    out = {}
    for p in sorted(glob.glob(os.path.join(SRC, '**', '*.c'), recursive=True)):
        t = open(p).read()
        for m in TAG.finditer(t):
            a = int(m.group(2) + m.group(3), 16)
            o = R.off(a)
            s, e = t.rfind('/*', 0, m.start()), t.find('*/', m.end())
            k = (bool(m.group(1)), o)
            if k in out:
                raise SystemExit('names: %s tagged twice: %s and %s' % (m.group(0), out[k][1], p))
            out[k] = (m.group(4), os.path.relpath(p, SRC), t[s + 2:e])
    # pieces of another routine: filed with it
    with open(os.path.join(CFG, 'parts.csv')) as f:
        for r in csv.DictReader(l for l in f if not l.startswith('#')):
            o, of = R.off(int(r['us'], 16)), R.off(int(r['of_us'], 16))
            if (False, of) in out:
                n, p, _ = out[False, of]
                out[False, o] = (r['name'], p, '\n * @routine %s:%s %s\n * WHAT IT DOES: a piece of %s: %s.\n * HOW: it only runs as the copy that routine makes in its stack frame; the C of that routine does its work.\n * WAITS: no.\n * Entry: the frame and the registers as the copied loop has them. Exit: the same.\n ' % (
                    r['us'][:2], r['us'][2:], r['name'], n, r['why']))
    return out
