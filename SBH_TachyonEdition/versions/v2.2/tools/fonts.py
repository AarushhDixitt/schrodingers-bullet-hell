#!/usr/bin/env python3
"""Turns the web version's font files into the game's own small format, data/fonts/*.font.

Why not read .ttf in the game? A .ttf holds hundreds of rarely used tables. The game needs four things: the outline of
each letter, how wide it is, which pairs sit closer together (kerning) and which letters melt into one (fi). This script
looks those up once, so the reader in src/draw/font.cpp can stay short.

  pip install fonttools brotli
  python3 tools/fonts.py ../../../v6/source

The format, all numbers little-endian:
  "SBHF", then f32: units per em, ascent, descent, line gap, x-height, cap height, underline position, underline thickness
  u32 glyphs      per glyph: f32 width, u32 where its outline starts, u16 outline steps, i16 box (x0 y0 x1 y1)
  u32 letters     u32 unicode, u32 glyph, sorted by unicode
  u32 kerning     u32 (left << 16 | right), f32 move, sorted
  u32 ligatures   u32 first, second, third (0xffffffff: none), result
  u32 tabular     u32 digit glyph, u32 its equally wide form
  u32 outline bytes, then steps: 0 move, 1 line, 2 curve, 3 close, followed by i16 coordinates
"""
import struct, sys, os, re, glob
from fontTools.ttLib import TTFont
from fontTools.pens.recordingPen import DecomposingRecordingPen
from fontTools.pens.boundsPen import BoundsPen
from fontTools.varLib import instancer

SRC = sys.argv[1] if len(sys.argv) > 1 else '../../../v6/source'
HERE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(HERE, 'data', 'fonts')

# every character the game's texts use, plus whole blocks, so that new texts don't need a new font
used = set()
for f in glob.glob(SRC + '/src/js/**/*.js', recursive=True) + [SRC + '/src/template.html'] + glob.glob(HERE + '/data/**/*.json', recursive=True) + glob.glob(HERE + '/src/**/*.cpp', recursive=True):
    used |= set(map(ord, open(f, encoding='utf-8').read()))
LATIN = set(range(0x20, 0x7f)) | set(range(0xa0, 0x180)) | set(range(0x2010, 0x2028)) | {0x2030, 0x2032, 0x2033, 0x2039, 0x203a, 0x2044, 0x20ac, 0x2122, 0x2212}
SCIENCE = set(range(0x370, 0x400)) | set(range(0x2070, 0x20a0)) | set(range(0x2190, 0x21b0)) | set(range(0x2200, 0x2300)) | {0x210f, 0x2102, 0x211d, 0x2124, 0x27e8, 0x27e9, 0x2020, 0x2021}

def feature_lookups(table, tag):
    seen = []
    if not table.table.FeatureList: return seen
    for fr in table.table.FeatureList.FeatureRecord:
        if fr.FeatureTag == tag:
            for i in fr.Feature.LookupListIndex:
                if i not in seen: seen.append(i)
    return [table.table.LookupList.Lookup[i] for i in sorted(seen)]

def subtables(lookup):
    for st in lookup.SubTable:
        while st.LookupType in (7, 9) and hasattr(st, 'ExtSubTable'): st = st.ExtSubTable
        yield st

def kerning(font, glyphs):
    pairs = {}
    if 'GPOS' not in font: return pairs
    for lk in feature_lookups(font['GPOS'], 'kern'):
        here = {}
        for st in subtables(lk):
            if type(st).__name__ != 'PairPos': continue
            cov = {g: i for i, g in enumerate(st.Coverage.glyphs)}
            for left in glyphs:
                if left not in cov: continue
                if st.Format == 1:
                    for r in st.PairSet[cov[left]].PairValueRecord:
                        if r.SecondGlyph in glyphs: here.setdefault((left, r.SecondGlyph), (r.Value1.XAdvance if r.Value1 and hasattr(r.Value1, 'XAdvance') else 0))
                else:
                    c1 = st.ClassDef1.classDefs.get(left, 0)
                    for right in glyphs:
                        c2 = st.ClassDef2.classDefs.get(right, 0)
                        v = st.Class1Record[c1].Class2Record[c2].Value1
                        # the first subtable that covers the left glyph and has a class for the pair decides
                        here.setdefault((left, right), getattr(v, 'XAdvance', 0) if v else 0)
        for k, v in here.items():
            if v: pairs[k] = pairs.get(k, 0) + v
    return pairs

def ligatures(font, have):
    out = []
    if 'GSUB' not in font: return out
    for lk in feature_lookups(font['GSUB'], 'liga'):
        for st in subtables(lk):
            if type(st).__name__ != 'LigatureSubst': continue
            for first, ligs in st.ligatures.items():
                for l in ligs:
                    comp = [first] + l.Component
                    if len(comp) <= 3 and all(c in have for c in comp): out.append((comp, l.LigGlyph))
    return sorted(out, key=lambda x: -len(x[0]))

def tabular(font, have):
    out = {}
    if 'GSUB' not in font: return out
    for lk in feature_lookups(font['GSUB'], 'tnum'):
        for st in subtables(lk):
            if type(st).__name__ == 'SingleSubst': out.update({a: b for a, b in st.mapping.items() if a in have})
    return out

# signs that none of the fonts has. The first few are drawn here from strokes, the small letters are normal ones made smaller
def own_signs(font):
    import math; cmap = font.getBestCmap(); upm = font['head'].unitsPerEm; u = upm / 1000; signs = {}
    def bar(x0, y0, x1, y1, w0, w1):                                          # a stroke, w0 wide at one end and w1 at the other
        d = math.hypot(x1 - x0, y1 - y0); nx, ny = -(y1 - y0) / d / 2, (x1 - x0) / d / 2
        return [(x0 + nx * w0, y0 + ny * w0), (x1 + nx * w1, y1 + ny * w1), (x1 - nx * w1, y1 - ny * w1), (x0 - nx * w0, y0 - ny * w0)]
    def star(arms, r0, r1, w0, w1, side=0):
        out = []
        for i in range(arms):
            a = math.pi / 2 + i * 2 * math.pi / arms; c, s = math.cos(a), math.sin(a); out.append(bar(400 + c * r0, 340 + s * r0, 400 + c * r1, 340 + s * r1, w0, w1))
            for k in ((-1, 1) if side else ()):                                # the little branches of a snowflake
                b = a + k * math.pi / 4; x, y = 400 + c * r1 * .55, 340 + s * r1 * .55; out.append(bar(x, y, x + math.cos(b) * side, y + math.sin(b) * side, w1, w1))
        return out
    signs[0x2744] = (800, star(6, 0, 360, 52, 52, 150))                        # snowflake
    signs[0x2739] = (800, star(12, 90, 360, 90, 16) + star(6, 0, 110, 120, 120)); signs[0x273a] = (800, star(16, 110, 350, 26, 60)) # bursts
    signs[0x270e] = (800, [bar(230, 170, 600, 540, 130, 130), bar(130, 70, 220, 160, 4, 120), bar(625, 565, 670, 610, 130, 130)])    # pencil
    signs = {c: (w * u, [[(x * u, y * u) for x, y in part] for part in parts]) for c, (w, parts) in signs.items()}
    small = {0x209b: ('s', -150), 0x1d62: ('i', -150), 0x2091: ('e', -150), 0x1d3a: ('N', 330)}
    return signs, {c: (cmap[ord(l)], up * u) for c, (l, up) in small.items()}

def bake(font, name, chars, equal_digits=False, kern=True, own=False):
    cmap = font.getBestCmap(); upm = font['head'].unitsPerEm; os2, hhea = font['OS/2'], font['hhea']; post = font['post']
    letters = {c: cmap[c] for c in sorted(chars) if c in cmap and c >= 32}
    order = ['.notdef'] + sorted(set(letters.values()) - {'.notdef'})
    have = set(order)
    ligs = ligatures(font, have) if kern else []
    tab = tabular(font, have)
    for g in [l[1] for l in ligs] + list(tab.values()):
        if g not in have: have.add(g); order.append(g)
    index = {g: i for i, g in enumerate(order)}
    gs = font.getGlyphSet(); hmtx = font['hmtx']
    digits = [cmap[c] for c in range(48, 58) if c in cmap]; widest = max((hmtx[d][0] for d in digits), default=0)
    outline, rows = bytearray(), []
    for g in order:
        pen = DecomposingRecordingPen(gs); gs[g].draw(pen)
        w = hmtx[g][0]; dx = 0
        if equal_digits and g in digits: dx = (widest - w) // 2; w = widest
        start, steps = len(outline), 0
        def put(op, *pts):
            nonlocal steps
            outline.append(op); steps += 1
            for x, y in pts: outline.extend(struct.pack('<hh', round(x + dx), round(y)))
        at = (0, 0)
        for op, args in pen.value:
            if op == 'moveTo': at = args[0]; put(0, at)
            elif op == 'lineTo': at = args[0]; put(1, at)
            elif op == 'qCurveTo':
                pts = list(args)
                if pts[-1] is None:                       # a contour made of control points only
                    pts = pts[:-1]; at = ((pts[-1][0] + pts[0][0]) / 2, (pts[-1][1] + pts[0][1]) / 2); put(0, at); pts.append(at)
                for i in range(len(pts) - 1):
                    c = pts[i]; to = pts[-1] if i == len(pts) - 2 else ((c[0] + pts[i + 1][0]) / 2, (c[1] + pts[i + 1][1]) / 2)
                    put(2, c, to); at = to
            elif op in ('closePath', 'endPath'): put(3)
        bp = BoundsPen(gs); gs[g].draw(bp); b = bp.bounds or (0, 0, 0, 0)
        rows.append((w, start, steps, [round(b[0] + dx), round(b[1]), round(b[2] + dx), round(b[3])]))
    more = {}
    if own:
        signs, small = own_signs(font)
        for c, (w, parts) in signs.items():
            start, steps, dx = len(outline), 0, 0
            for part in parts:
                put(0, part[0]); [put(1, q) for q in part[1:]]; put(3)
            xs, ys = [x for part in parts for x, _ in part], [y for part in parts for _, y in part]
            more[c] = len(rows); rows.append((w, start, steps, [round(v) for v in (min(xs), min(ys), max(xs), max(ys))]))
        for c, (g, up) in small.items():
            w, at, n, box = rows[index[g]]; start = len(outline); p = at; k = 0.62
            for _ in range(n):
                op = outline[p]; outline.append(op); p += 1
                for _ in range((1, 1, 2, 0)[op]): x, y = struct.unpack_from('<hh', outline, p); outline.extend(struct.pack('<hh', round(x * k), round(y * k + up))); p += 4
            more[c] = len(rows); rows.append((w * k, start, n, [round(box[0] * k), round(box[1] * k + up), round(box[2] * k), round(box[3] * k + up)]))
    pairs = kerning(font, have) if kern else {}
    if len(outline) > 0xffffffff: raise SystemExit('too big')
    out = bytearray(b'SBHF')
    # Chromium takes the typographic line height when the font asks for it, else the other one. Here they are always equal
    out += struct.pack('<8f', upm, hhea.ascent, -hhea.descent, hhea.lineGap, getattr(os2, 'sxHeight', 0) or upm * .5, getattr(os2, 'sCapHeight', 0) or upm * .7, post.underlinePosition, post.underlineThickness)
    out += struct.pack('<I', len(rows)); 
    for w, s, n, b in rows: out += struct.pack('<fIH4h', w, s, n, *b)
    where = {c: index[g] for c, g in letters.items()}; where.update({c: i for c, i in more.items() if c not in where})
    out += struct.pack('<I', len(where)); 
    for c, i in sorted(where.items()): out += struct.pack('<II', c, i)
    ks = sorted(((index[a] << 16 | index[b]), v) for (a, b), v in pairs.items())
    out += struct.pack('<I', len(ks)); 
    for k, v in ks: out += struct.pack('<If', k, v)
    out += struct.pack('<I', len(ligs)); 
    for comp, g in ligs: out += struct.pack('<4I', *([index[c] for c in comp] + [0xffffffff] * (3 - len(comp))), index[g])
    out += struct.pack('<I', len(tab)); 
    for a, b in tab.items(): out += struct.pack('<II', index[a], index[b])
    out += struct.pack('<I', len(outline)) + outline
    open(os.path.join(OUT, name + '.font'), 'wb').write(out)
    print(f'{name:16} {len(rows):5} letters {len(ks):6} pairs {len(ligs):3} ligatures {len(out) // 1024:5} KB')

os.makedirs(OUT, exist_ok=True)
F = SRC + '/fonts/'
text = LATIN | SCIENCE | used
for n, f in [('text', 'Regular'), ('text-italic', 'Italic'), ('text-bold', 'Bold'), ('text-bolditalic', 'BoldItalic')]:
    bake(TTFont(F + f'STIXTwoText-{f}.input.ttf'), n, text)
bake(TTFont(F + 'STIXTwoMath.input.ttf'), 'math', SCIENCE | used | set(map(ord, 'sieN')), kern=False, own=True)
bake(TTFont(F + 'hand.input.woff2'), 'hand', LATIN | used)
bake(TTFont(F + 'hand-bold.input.woff2'), 'hand-bold', LATIN | used)
bake(TTFont(F + 'scrawl.input.woff2'), 'scrawl', LATIN | used)
# in the score, every digit is equally wide, or the number shakes while it counts
bake(TTFont(F + 'hud.input.woff2'), 'hud', LATIN | used, equal_digits=True, kern=False)
bake(TTFont(F + 'hud-bold.input.woff2'), 'hud-bold', LATIN | used, equal_digits=True, kern=False)
for w in (400, 600, 700): bake(instancer.instantiateVariableFont(TTFont(F + 'martian-mono.input.woff2'), {'wght': w}), f'mono-{w}', LATIN | used)
for w in (500, 700, 900): bake(instancer.instantiateVariableFont(TTFont(F + 'title.input.woff2'), {'wght': w}), f'title-{w}', set(range(32, 127)) | {0xf6, 0x2019})
for f in glob.glob(F + '*OFL.txt'): open(os.path.join(OUT, 'licence-' + os.path.basename(f).replace('-OFL', '').lower()), 'w', encoding='utf-8').write(open(f, encoding='utf-8').read())
