#!/usr/bin/env python3
"""filing.py: the filing rules, checked on what a commit adds or changes.

Every decompiled routine carries one header, the same in the C and the
assembly:

    @routine <bank>:<addr> <Name>     where it lives in the US ROM
                                      (@routine_jp: in the Japanese one alone)
    WHAT IT DOES:                     its purpose, in game terms
    HOW:                              how it does it
    Entry:  Exit:                     its inputs, outputs and what it clobbers
    WAITS:                            no, or what it waits on

In C the header is the comment block directly above the definition; in the
assembly it is the run of `;` comment lines directly above the label. A
routine is filed by responsibility (src/som/<area>/, asm/som/<area>/), never
in a file named for an address range.

The assembly is symbolic: an instruction's operand holds no hexadecimal
literal unless it is a constant (an immediate, PEA's word, a block move's
banks, an offset into the stack), and data is an incbin of the user's ROM,
never typed in. asm/som/include/ holds the names' values and is not judged.

No byte of the ROMs is committed: build/ and references/, ROM images and any
other binary file but a picture are refused.

The hook judges only the files a commit adds or changes, so a backlog never
blocks an unrelated commit.

    filing.py              the index (pre-commit hook)
    filing.py FILE...      these files of the work tree
Exit 1 when anything is found.
"""
import os, re, subprocess, sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
TAG = re.compile(r'@routine(?:_jp)?\s+([0-9A-Fa-f]{2}:[0-9A-Fa-f]{4})\b')
NEED = ('WHAT IT DOES:', 'HOW:', 'Entry:', 'Exit:', 'WAITS:')
ADDR_NAME = re.compile(r'(^|[_/-])(?=[a-f_:-]*[0-9])[0-9a-f]{2}[_:-]?[0-9a-f]{4}(\.|_|$)'
                       r'|^(slice|batch|bank|chunk)\w*\.(c|h|asm|spc|inc)$', re.I)
CODE_DIRS = ('src/som/', 'asm/som/')
INCLUDE = 'asm/som/include/'
NEVER_DIRS = ('build/', 'references/')
NEVER_EXT = ('.sfc', '.smc', '.swc', '.fig', '.srm')
PICTURES = ('.png', '.jpg', '.jpeg', '.gif')

MNEMONICS = set('''adc and asl bcc bcs beq bit bmi bne bpl bra brk brl bvc bvs cmp cop cpx cpy dec eor inc jml jmp jsl
    jsr lda ldx ldy lsr ora rol ror sbc sta stx sty stz trb tsb
    mov movw addw subw cmpw incw decw or cbne dbnz bbs bbc call pcall tcall set1 clr1 tset tclr
    and1 or1 eor1 not1 mov1 push pop'''.split())
DATA = {'db', 'dw', 'dl', 'dd'}
LINE = re.compile(r'^\s*(?:[.+\-A-Za-z_?][\w.+\-]*:\s*)?([A-Za-z]\w*)(?:\.[bwl])?(?:\s+(.*))?$')
HEX = re.compile(r'(?<![#\w])\$[0-9A-Fa-f]+|\b0x[0-9A-Fa-f]+', re.I)
EACH = re.compile(r'#(?:lo16\()?ver\([^()]*\)', re.I)      # an immediate that differs between the versions
STACK = re.compile(r'\$[0-9A-Fa-f]+(?=\s*,\s*s\b)', re.I)


def git(*a):
    return subprocess.run(['git', '-C', ROOT] + list(a), capture_output=True).stdout


def header_block(lines, i, asm):
    """Collect the comment block that holds line i (the @routine line)."""
    if asm:
        lo = i
        while lo > 0 and lines[lo - 1].lstrip().startswith(';'):
            lo -= 1
        hi = i
        while hi + 1 < len(lines) and lines[hi + 1].lstrip().startswith(';'):
            hi += 1
        return '\n'.join(lines[lo:hi + 1])
    lo = i
    while lo > 0 and '/*' not in lines[lo]:
        lo -= 1
    hi = i
    while hi + 1 < len(lines) and '*/' not in lines[hi]:
        hi += 1
    return '\n'.join(lines[lo:hi + 1])


def raw_operand(line):
    """What a line of assembly holds that is not symbolic, or None."""
    m = LINE.match(line.split(';')[0].rstrip())
    if not m or not m.group(2):
        return None
    op, arg = m.group(1).lower(), m.group(2)
    if op in DATA:
        return 'data typed in' if re.search(r'\$[0-9A-Fa-f]|(?<![\w+-])\d', arg) else None
    if op not in MNEMONICS:
        return None
    m = HEX.search(STACK.sub('', EACH.sub('', arg)))
    return 'raw address %s' % m.group(0) if m else None


def check(rel, data, added):
    if rel.startswith(NEVER_DIRS):
        return ['%s: %s is never committed' % (rel, rel.split('/')[0] + '/')]
    ext = os.path.splitext(rel)[1].lower()
    if ext in NEVER_EXT:
        return ['%s: a ROM or save image is never committed' % rel]
    if b'\0' in data and ext not in PICTURES:
        return ['%s: a binary file; the game\'s data stays in the user\'s ROM' % rel]
    if not rel.startswith(CODE_DIRS):
        return []
    bad = []
    if added and ADDR_NAME.search(os.path.basename(rel)):
        bad.append('%s: address-named file; file by responsibility' % rel)
    asm = ext in ('.asm', '.spc', '.inc')
    if not (asm or ext in ('.c', '.h')):
        return bad
    lines = data.decode('utf-8', 'replace').splitlines()
    seen = {}
    for i, line in enumerate(lines):
        if asm and not rel.startswith(INCLUDE):
            why = raw_operand(line)
            if why:
                bad.append('%s:%d: %s: %s' % (rel, i + 1, why, line.strip()[:100]))
        m = TAG.search(line)
        if not m:
            continue
        where = m.group(0).split()[0] + ' ' + m.group(1).upper()
        if where in seen:
            bad.append('%s:%d: %s also tagged at line %d' % (rel, i + 1, where, seen[where]))
        seen[where] = i + 1
        block = header_block(lines, i, asm)
        for need in NEED:
            if need not in block:
                bad.append('%s:%d: %s has no %s' % (rel, i + 1, where, need))
    return bad


def main(argv):
    bad = []
    if argv:
        for p in argv:
            bad += check(os.path.relpath(os.path.abspath(p), ROOT), open(p, 'rb').read(), True)
    else:
        def names(f):
            return [p for p in git('diff', '--cached', '--name-only', '--diff-filter=' + f, '-z').decode().split('\0') if p]
        added = set(names('AR'))
        for rel in names('ACMR'):
            bad += check(rel, git('show', ':' + rel), rel in added)
    for b in bad:
        print(b)
    if bad:
        print('filing: %d finding(s)' % len(bad), file=sys.stderr)
    return 1 if bad else 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
