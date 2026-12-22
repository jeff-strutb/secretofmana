"""final.py: between a routine's address identifier and its name.

The tools know a routine by its address (fn_C31203, fj_C35E9E, tbl_C2575D,
jmp_C31203); the C, the headers and the assembly say its name. out() turns
identifiers into names in a text, back() names into identifiers. Names come
from the @routine tags and, for the jump tables, from config/som/dispatch.csv;
while that file is missing the sources still use the identifiers and both
leave a text as it is.
"""
import csv, os, re, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import names, rom as R  # noqa: E402

DISPATCH = os.path.join(names.CFG, 'dispatch.csv')
WIDTH = r'(?:_a16x16|_[ax]16)?'
IDS = re.compile(r'\b(at_)?((?:fn|fj|tbl|jmp)_[0-9A-F]{6})(%s)\b' % WIDTH)
WORDS = re.compile(r'\b(at_)?([A-Z][A-Za-z0-9]*[a-z][A-Za-z0-9]*)(%s)\b' % WIDTH)
_maps = None


def routines(tags=None):
    """identifier -> name of every filed routine"""
    return {'%s_%06X' % ('fj' if jp else 'fn', R.addr(o)): t[0] for (jp, o), t in (tags or names.tags()).items()}


def tables():
    return {r['id']: r['name'] for r in csv.DictReader(open(DISPATCH))} if os.path.exists(DISPATCH) else {}


def maps():
    global _maps
    if _maps is None:
        to = dict(routines(), **tables()) if os.path.exists(DISPATCH) else {}
        fro = {n: k for k, n in to.items()}
        if len(fro) != len(to):
            seen = set()
            raise SystemExit('two routines share a name: ' + ' '.join(sorted(n for n in to.values() if n in seen or seen.add(n))))
        _maps = to, fro
    return _maps


def out(t):
    to = maps()[0]
    return IDS.sub(lambda m: (m.group(1) or '') + to[m.group(2)] + m.group(3) if m.group(2) in to else m.group(0), t) if to else t


def back(t):
    fro = maps()[1]
    return WORDS.sub(lambda m: (m.group(1) or '') + fro[m.group(2)] + m.group(3) if m.group(2) in fro else m.group(0), t) if fro else t
