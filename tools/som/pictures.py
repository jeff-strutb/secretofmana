#!/usr/bin/env python3
"""pictures.py: the README's two pictures, drawn by progress.py.

bars()     one bar for each version and part of the game: docs/som/progress.svg
treemap()  one box for each routine: docs/som/progress-map.svg

Blue is M2, light blue M1 alone, amber C that is written and not certified,
grey not done.
"""
import html

INK, SUB, TRACK = '#24292f', '#57606a', '#e6e9ed'
M2, M1, WRITTEN, TODO = 'M2', 'M1', 'written', 'to do'
ORDER = (M2, M1, WRITTEN, TODO)
COLOUR = {M2: '#1f6feb', M1: '#8cb4f5', WRITTEN: '#e3b341', TODO: '#d0d7de'}
LEGEND = {M2: 'M2 (counts in M1 too)', M1: 'M1, not yet M2', WRITTEN: 'C written, not certified', TODO: 'to do'}


def head(w, h):
    return ['<svg xmlns="http://www.w3.org/2000/svg" width="%d" height="%d" viewBox="0 0 %d %d" '
            'font-family="-apple-system,Segoe UI,Helvetica,Arial,sans-serif">' % (w, h, w, h),
            '<rect width="%d" height="%d" fill="#ffffff"/>' % (w, h)]


def text(x, y, size, s, fill=INK, more=''):
    return '<text x="%g" y="%g" font-size="%d" fill="%s"%s>%s</text>' % (x, y, size, fill, more, html.escape(s))


def bars(title, note, groups, pct):
    """groups: [(heading, [(name, code, m1, m2)])]; the first row of each is its total."""
    W, L, H, STEP = 760, 190, 16, 22
    BOLD = ' font-weight="600"'
    w = W - L - 110
    y = 74
    body = []
    for heading, rows in groups:
        body.append(text(16, y + 4, 14, heading, INK, BOLD))
        y += 16
        for i, (name, code, m1, m2) in enumerate(rows):
            body.append(text(L - 8, y + 12, 12, name, INK, ' text-anchor="end"' + ('' if i else BOLD)))
            body.append('<rect x="%d" y="%d" width="%d" height="%d" rx="3" fill="%s"/>' % (L, y, w, H, TRACK))
            for n, k in ((m1, M1), (m2, M2)):
                if n and code:
                    body.append('<rect x="%d" y="%d" width="%.1f" height="%d" rx="3" fill="%s"/>' % (
                        L, y, w * n / code, H, COLOUR[k]))
            body.append(text(L + w + 8, y + 12, 11, '%s of %s KB' % (pct(m1 or 0, code), format(code / 1024, ',.1f')), SUB))
            y += STEP if i else STEP + 6
        y += 24
    out = head(W, y - 8)
    out += [text(16, 28, 17, title, INK, BOLD), text(16, 48, 12, note, SUB)]
    return '\n'.join(out + body + ['</svg>']) + '\n'


def squarify(items, x, y, w, h):
    """[(weight, thing)], largest first -> (x, y, w, h, thing), filling the rectangle with near squares."""
    items = [i for i in items if i[0] > 0]
    if not items or w <= 0 or h <= 0:
        return
    scale = w * h / sum(i[0] for i in items)
    i = 0
    while i < len(items):
        side = min(w, h)
        row, area, worst = [], 0.0, None
        for weight, thing in items[i:]:
            a = weight * scale
            thick = (area + a) / side
            now = max(max(b * scale / thick ** 2, thick ** 2 / (b * scale)) for b, _ in row + [(weight, thing)])
            if worst is not None and now > worst:
                break
            row.append((weight, thing))
            area, worst = area + a, now
        i += len(row)
        thick, off = area / side, 0.0
        for weight, thing in row:
            length = weight * scale / thick
            yield (x + off, y, length, thick, thing) if w < h else (x, y + off, thick, length, thing)
            off += length
        if w < h:
            y, h = y + thick, h - thick
        else:
            x, w = x + thick, w - thick


def treemap(title, boxes):
    """boxes: [(part, name, place, bytes, status)]."""
    W, H, T, PAD = 1200, 760, 52, 1.5
    out = head(W, H + T) + [text(8, 22, 16, title, INK, ' font-weight="600"')]
    x = 8
    for k in ORDER:
        out.append('<rect x="%d" y="32" width="12" height="12" fill="%s"/>' % (x, COLOUR[k]))
        out.append(text(x + 16, 42, 12, LEGEND[k], SUB))
        x += 30 + 7 * len(LEGEND[k])
    parts = {}
    for b in boxes:
        parts.setdefault(b[0], []).append(b)
    big_first = sorted(((sum(b[3] for b in bs), (part, bs)) for part, bs in parts.items()), key=lambda i: (-i[0], i[1][0]))
    for gx, gy, gw, gh, (part, bs) in squarify(big_first, 0, T, W, H):
        label = 14 if gw > 60 and gh > 24 else 0
        out.append('<rect x="%.1f" y="%.1f" width="%.1f" height="%.1f" fill="#f6f8fa" stroke="#ffffff"/>' % (gx, gy, gw, gh))
        if label:
            out.append(text(round(gx + 3, 1), round(gy + 11, 1), 10, part))
        items = sorted(((b[3], b) for b in bs), key=lambda i: (-i[0], i[1][2]))
        for bx, by, bw, bh, (_, name, place, size, status) in squarify(
                items, gx + PAD, gy + PAD + label, gw - 2 * PAD, gh - 2 * PAD - label):
            out.append('<rect x="%.1f" y="%.1f" width="%.1f" height="%.1f" fill="%s"><title>%s</title></rect>' % (
                bx, by, max(bw - .5, .3), max(bh - .5, .3), COLOUR[status],
                html.escape('%s  %s  %s B  %s  [%s]' % (name, place, format(size, ','), status, part))))
    return '\n'.join(out + ['</svg>']) + '\n'
