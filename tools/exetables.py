#!/usr/bin/env python3
"""Diablo I and Hellfire keep their game data (monsters, items, affixes, spells, missiles, objects, quests, text,
towners, experience) in the program, not the archives. This tool reads those tables from the player's own
Diablo.exe (1.09) and hellfire.exe (1.01) into TSV files in out/tables/ (git-ignored: Blizzard's data).

    python tools/exetables.py extract Diablo.exe hellfire.exe [--out out/tables]

Where each table is and how its records are laid out is in tools/exetables_layout.json: for each program (checked
by its SHA-256) and table, the address of the first record, the record size, the count, and each field's offset,
width and kind. That file holds no game data, only the shape of it.

The layout was worked out, not typed in: `discover` lines a reference copy of the tables (any TSV set whose rows
are the game's tables in order, such as DevilutionX's assets/txtdata, used only for this) against the program and
finds, for every column, the offset and width where the program's values agree with the reference. It reports the
agreement per field; fields under 90 % are left out.

    python tools/exetables.py discover Diablo.exe REFERENCE_TXTDATA_DIR
    python tools/exetables.py discover hellfire.exe HELLFIRE_REFERENCE_DIR --label hellfire
"""
import argparse
import collections
import hashlib
import json
import os
import struct
import sys

LAYOUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'exetables_layout.json')


class PE:
    def __init__(self, path):
        self.path = path
        self.d = open(path, 'rb').read()
        self.sha = hashlib.sha256(self.d).hexdigest()
        pe = struct.unpack_from('<I', self.d, 0x3c)[0]
        n = struct.unpack_from('<H', self.d, pe + 6)[0]
        opt = struct.unpack_from('<H', self.d, pe + 20)[0]
        self.base = struct.unpack_from('<I', self.d, pe + 24 + 28)[0]
        self.secs = []
        s = pe + 24 + opt
        for i in range(n):
            name, vs, va, rs, ra = struct.unpack_from('<8sIIII', self.d, s + i * 40)
            self.secs.append((name.rstrip(b'\0').decode(), self.base + va, vs, ra, rs))

    def off(self, va):
        for name, sva, vs, ra, rs in self.secs:
            if sva <= va < sva + max(vs, rs):
                o = va - sva
                return ra + o if o < rs else None  # None: zero-filled (uninitialised) part
        return None

    def va(self, off):
        for name, sva, vs, ra, rs in self.secs:
            if ra <= off < ra + rs:
                return sva + off - ra
        return None

    def cstr(self, va):
        o = self.off(va) if va else None
        if o is None:
            return None
        e = self.d.find(b'\0', o, o + 4096)
        if e < 0:
            return None
        try:
            return self.d[o:e].decode('latin-1')
        except Exception:
            return None

    def read(self, va, width, signed):
        o = self.off(va)
        if o is None:
            return 0
        fmt = {1: 'b', 2: 'h', 4: 'i'}[width]
        return struct.unpack_from('<' + (fmt if signed else fmt.upper()), self.d, o)[0]


# ---------------------------------------------------------------------------------------------------- extraction

def extract_value(pe, rec, f):
    kind = f['kind']
    if kind == 'array':
        return ','.join(str(pe.read(rec + f['rel'] + i * f['width'], f['width'], f['signed']))
                        for i in range(f['count']))
    v = pe.read(rec + f['rel'], f['width'], f.get('signed', False))
    if kind == 'number':
        return str(v)
    if kind == 'bool':
        return 'true' if v else 'false'
    if kind == 'string':
        return (pe.cstr(v & 0xFFFFFFFF) or '').replace('\t', ' ').replace('\r', ' ').replace('\n', '\\n')
    if kind == 'enum':
        return f['labels'].get(str(v), str(v))
    if kind == 'flags':
        return ','.join(lbl for lbl, bit in sorted(f['bits'].items(), key=lambda x: x[1]) if v & bit)
    raise ValueError(kind)


def cmd_extract(args):
    layout = json.load(open(LAYOUT))
    os.makedirs(args.out, exist_ok=True)
    for path in args.programs:
        pe = PE(path)
        prog = layout.get(pe.sha)
        if not prog:
            print('%s: not a program this layout knows (SHA-256 %s); skipped' % (path, pe.sha))
            continue
        odir = os.path.join(args.out, prog['name'])
        os.makedirs(odir, exist_ok=True)
        for tname, t in prog['tables'].items():
            if t.get('type') == 'drop_anims':  # cursor picture -> the drop animation shown on the ground
                names = [pe.cstr(pe.read(t['names_va'] + 4 * k, 4, False)) for k in range(t['names_count'])]
                lines = ['cursor\tanimation\tindex']
                for k in range(t['count']):
                    v = pe.read(t['va'] + k, 1, False)
                    lines.append('%d\t%s\t%d' % (k, names[v] if v < len(names) else '', v))
                open(os.path.join(odir, tname + '.tsv'), 'w', encoding='utf-8').write('\n'.join(lines) + '\n')
                print('%s %-16s %4d rows' % (prog['name'], tname, t['count']))
                continue
            if t.get('type') == 'ints':  # a plain array of numbers, e.g. experience per level
                lines = ['index\t' + t['column']]
                for k in range(t['count']):
                    lines.append('%d\t%d' % (k + t.get('first_index', 0), pe.read(t['va'] + 4 * k, 4, False)))
                open(os.path.join(odir, tname + '.tsv'), 'w', encoding='utf-8').write('\n'.join(lines) + '\n')
                print('%s %-16s %4d rows' % (prog['name'], tname, t['count']))
                continue
            fields = sorted(t['fields'], key=lambda f: f['order'])
            lines = ['\t'.join(f['name'] for f in fields)]
            for k in range(t['count']):
                rec = t['va'] + k * t['stride']
                lines.append('\t'.join(extract_value(pe, rec, f) for f in fields))
            open(os.path.join(odir, tname + '.tsv'), 'w', encoding='utf-8').write('\n'.join(lines) + '\n')
            print('%s %-16s %4d rows, %2d fields' % (prog['name'], tname, t['count'], len(fields)))


# ---------------------------------------------------------------------------------------------------- discovery

TABLES = {
    # table: (reference file, anchor column used to find the records, how anchor strings are matched)
    'monsters': ('monsters/monstdat.tsv', 'name'),
    'unique_monsters': ('monsters/unique_monstdat.tsv', 'name'),
    'items': ('items/itemdat.tsv', 'name'),
    'item_prefixes': ('items/item_prefixes.tsv', 'name'),
    'item_suffixes': ('items/item_suffixes.tsv', 'name'),
    'unique_items': ('items/unique_itemdat.tsv', 'name'),
    'spells': ('spells/spelldat.tsv', 'name'),
    'text': ('text/textdat.tsv', 'txtstr'),
    'towners': ('towners/towners.tsv', 'name'),
    'quests': ('quests/questdat.tsv', 'qlstr'),
    'missile_sprites': ('missiles/missile_sprites.tsv', 'name'),
    'sounds': ('sound/effects.tsv', 'path'),
}


# Fields the reference can't place because its values differ from the 1.09 / Hellfire 1.01 programs on purpose
# (renamed, rescaled or bug-fixed there), set from reading the records directly. Offsets are from the anchor field,
# as discovered. Each replaces a discovered field of the same name; 'drop' removes columns the reference has but
# the program doesn't.
F = lambda name, rel, width, kind='number', signed=False, **kw: dict(name=name, rel=rel, width=width, kind=kind,
                                                                     signed=signed, agreement='set by hand', **kw)
MANUAL = {
    'monsters': {'fields': [F('soundSuffix', -64, 4, 'string'), F('hasTrans', -56, 4, 'bool'),
                            F('rate[6]', -24, 4, 'array', count=6), F('minDunLvl', 4, 1), F('maxDunLvl', 5, 1),
                            F('hitPointsMinimum', 8, 4), F('hitPointsMaximum', 12, 4), F('abilityFlags', 20, 4),
                            F('resistance', 36, 2), F('resistanceHell', 38, 2), F('treasure', 40, 2),
                            F('selectionRegion', 42, 1), F('exp', 44, 2)],
                 'drop': ['availability', 'reducePlayerStrength', 'reducePlayerMagic', 'reducePlayerDexterity',
                          'reducePlayerVitality', 'reducePlayerMaxHP', 'reducePlayerMaxMana']},
    'unique_monsters': {'fields': [F('type', -4, 4), F('level', 8, 1), F('maxHp', 10, 2), F('ai', 12, 1),
                                   F('intelligence', 13, 1), F('minDamage', 14, 1), F('maxDamage', 15, 1),
                                   F('resistance', 16, 2), F('packFlags', 18, 2), F('packVar1', 20, 1),
                                   F('packVar2', 21, 1), F('talkMessage', 24, 4, signed=True)],
                        'drop': ['monsterPack', 'customToHit', 'customArmorClass', 'reducePlayerStrength',
                                 'reducePlayerMagic', 'reducePlayerDexterity', 'reducePlayerVitality',
                                 'reducePlayerMaxHP', 'reducePlayerMaxMana']},
    'spells': {'fields': [F('id', -4, 1), F('manaCost', -3, 1), F('type', -2, 1), F('skillName', 4, 4, 'string'),
                          F('bookLevel', 8, 4, signed=True), F('staffLevel', 12, 4, signed=True),
                          F('targeted', 16, 4, 'bool'), F('townSpell', 20, 4, 'bool'), F('minIntelligence', 24, 4),
                          F('soundId', 28, 1), F('missiles', 29, 1, 'array', count=3), F('manaMultiplier', 32, 1),
                          F('minMana', 33, 1), F('staffMin', 36, 4), F('staffMax', 40, 4), F('bookCost', 44, 4),
                          F('staffCost', 48, 4)],
               'drop': ['bookCost10', 'staffCost10', 'flags']},
    'quests': {'fields': [F('qdlvl', -16, 1, signed=True), F('qdmultlvl', -15, 1, signed=True),
                          F('qlvlt', -14, 1, signed=True), F('qdtype', -13, 1), F('qdrnd', -12, 1),
                          F('qslvl', -11, 1), F('qflags', -8, 4), F('qdmsg', -4, 4)],
               'drop': ['bookOrder', 'isSinglePlayerOnly']},
    # power 44 is IPL_INVCURS (the item's inventory graphic), which DevilutionX keeps in its own column
    'unique_items': {'fields': [F('power%d' % i, 12 + 12 * i, 1, 'enum', pool='power', fixed={'44': 'INVCURS'})
                                for i in range(6)] +
                     [F('power%d.value1' % i, 16 + 12 * i, 4, signed=True) for i in range(6)] +
                     [F('power%d.value2' % i, 20 + 12 * i, 4, signed=True) for i in range(6)] +
                     [F('uniqueBaseItem', 4, 1, 'enum'), F('minLevel', 5, 1), F('powerCount', 6, 1), F('value', 8, 4)],
                     'drop': ['cursorGraphic']},
    'items': {'fields': [F('specialEffects', 36, 4), F('uniqueBaseItem', -3, 1, 'enum')], 'drop': ['id']},
    # MisFileData: graphic number, frame count, name, flags, 16 animation pointers, delays, lengths, widths
    'sounds': {'fields': [], 'drop': ['id']},     # the id is the row number (an enum), not stored
    'missile_sprites': {'fields': [F('graphic', -4, 1), F('numFrames', -3, 1), F('flags', 4, 4),
                                   F('frameDelay', 72, 1, 'array', count=16), F('frameLength', 88, 1, 'array', count=16),
                                   F('width', 104, 4), F('width2', 168, 4)],
                        'drop': ['id']},
    'text': {'fields': [F('scrlltxt', 4, 4, 'bool'), F('txtspd', 8, 4), F('sfxnr', 12, 4)],
             'drop': ['txtstrid']},
}


def apply_manual(tname, t, head, pe=None, rows=None):
    """Put the hand-checked fields in. An enum field set by hand gets its labels from the reference rows the
    records were paired with (fields with the same 'pool' share one set of labels, e.g. the six powers)."""
    pairs = t.pop('pairs', [])
    m = MANUAL.get(tname)
    if not m:
        return
    names = {f['name'] for f in m['fields']}
    t['fields'] = [f for f in t['fields'] if f['name'] not in names and f['name'] not in m['drop']]
    order = {c: i for i, c in enumerate(head)}
    votes = {}
    for i, f in enumerate(m['fields']):
        if f['kind'] == 'enum' and pe and rows:
            box = votes.setdefault(f.get('pool', f['name']), {})
            for k, r in pairs:
                lbl = rows[r].get(f['name'], '')
                if lbl:
                    v = str(pe.read(t['va'] + k * t['stride'] + f['rel'], f['width'], False))
                    box.setdefault(v, collections.Counter())[lbl] += 1
    pools = {}
    for pool, box in votes.items():
        labels = pools[pool] = {}
        for v, c in box.items():
            lbl, n = c.most_common(1)[0]
            if n >= 0.75 * sum(c.values()):
                labels[v] = lbl
            else:
                print('   %s value %s: labels disagree %s; left as a number' % (pool, v, dict(c)))
    for i, f in enumerate(m['fields']):
        g = dict(f)
        g['order'] = order.get(f['name'], 1000 + i)
        if g['kind'] == 'enum':
            pool = g.pop('pool', g['name'])
            labels = dict(pools.get(pool, {}))
            labels.update(g.pop('fixed', {}))
            g['labels'] = labels
        t['fields'].append(g)


def read_tsv(path):
    rows = [l.rstrip('\n').split('\t') for l in open(path, encoding='utf-8-sig')]
    head = rows[0]
    return head, [dict(zip(head, r + [''] * (len(head) - len(r)))) for r in rows[1:] if any(r)]


def norm(s):
    s = ' '.join(s.replace('/', '\\').lower().split())
    return s[:60]


def find_pointer_sites(pe, s):
    """All positions (VAs) holding a pointer to a string that starts like s (NUL-terminated if s is short).
    A reference name in lower case also matches the program's capitalised spelling (missile graphics)."""
    sites = _pointer_sites(pe, s)
    if not sites:
        sites = _pointer_sites(pe, s, fold=True)
    return sites


def _pointer_sites(pe, s, fold=False):
    """fold: compare without case (the program spells paths Sfx\\Misc\\Walk1.wav, the reference sfx\\misc\\walk1.wav)."""
    sites = []
    hay = pe.d
    if fold:
        if not hasattr(pe, 'dl'):
            pe.dl = pe.d.lower()
        hay = pe.dl
        s = s.lower()
    s = ' '.join(s.split())
    needle = s.encode('latin-1')
    if len(needle) < 40:
        needle += b'\0'
    else:
        needle = needle[:40]
    start = 0
    while True:
        o = hay.find(needle, start)
        if o < 0:
            break
        start = o + 1
        if o and pe.d[o - 1] not in (0, 32):
            continue
        while o and pe.d[o - 1] == 32:  # the string may begin with spaces
            o -= 1
        va = pe.va(o)
        if va is None:
            continue
        p = struct.pack('<I', va)
        q = 0
        while True:
            q = pe.d.find(p, q)
            if q < 0:
                break
            if q % 4 == 0 and pe.va(q):
                sites.append(pe.va(q))
            q += 1
    return sites


def walk(pe, x, stride, limit):
    """Names of the records at x, x+stride, ... while the anchor points to text; -> (first va, names)."""
    def name_at(v):
        s = pe.cstr(pe.read(v, 4, False))
        return s if s is not None and s.strip() and all(31 < ord(c) < 256 or c in '\n\r\t' for c in s) else None
    a = x
    while name_at(a - stride) is not None and (x - a) // stride < limit:
        a -= stride
    names = []
    v = a
    while len(names) < limit:
        n = name_at(v)
        if n is None:  # a record may have no name (the item table has 13 empty slots); stop after 16 in a row
            if all(name_at(v + q * stride) is None for q in range(1, 17)):
                break
        names.append(n)
        v += stride
    while names and names[-1] is None:
        names.pop()
    return a, names


def align(a, b):
    """Longest common subsequence of two name lists -> [(index in a, index in b)]."""
    n, m = len(a), len(b)
    L = [[0] * (m + 1) for _ in range(n + 1)]
    for i in range(n - 1, -1, -1):
        for j in range(m - 1, -1, -1):
            L[i][j] = L[i + 1][j + 1] + 1 if a[i] is not None and a[i] == b[j] else max(L[i + 1][j], L[i][j + 1])
    out, i, j = [], 0, 0
    while i < n and j < m:
        if a[i] is not None and a[i] == b[j]:
            out.append((i, j))
            i += 1
            j += 1
        elif L[i + 1][j] >= L[i][j + 1]:
            i += 1
        else:
            j += 1
    return out


def locate(pe, rows, anchor):
    """Find the record array and pair its records with the reference rows by name.
    -> (va of record 0's anchor field, stride, count, pairs [(record index, reference row index)])."""
    ref = [norm(r[anchor]) for r in rows]
    best = None
    tried = set()
    for i in range(min(len(rows), 40)):
        if not ref[i]:
            continue
        a = find_pointer_sites(pe, rows[i][anchor])
        for j in range(i + 1, min(len(rows), i + 6)):
            if not ref[j]:
                continue
            b = find_pointer_sites(pe, rows[j][anchor])
            for x in a:
                for y in b:
                    if (y - x) % (j - i):
                        continue
                    stride = (y - x) // (j - i)
                    if not 4 <= stride <= 4096 or (x, stride) in tried:
                        continue
                    tried.add((x, stride))
                    a0, names = walk(pe, x, stride, 4 * len(rows) + 50)
                    pairs = align([norm(n) if n else None for n in names], ref)
                    if pairs:
                        # the table ends after its last paired record and any named records right after it
                        end = pairs[-1][0] + 1
                        while end < len(names) and names[end] is not None:
                            end += 1
                        if not best or len(pairs) > len(best[3]):
                            best = (a0, stride, end, pairs)
        if best and len(best[3]) >= 0.5 * len(rows):
            break
    return best if best and len(best[3]) >= 0.5 * len(rows) else None


def num(s):
    s = s.strip()
    if s in ('true', 'false'):
        return 1 if s == 'true' else 0
    try:
        return int(s)
    except ValueError:
        return None


def discover_table(pe, head, rows, anchor):
    loc = locate(pe, rows, anchor)
    if not loc:
        return None, 'records not found'
    a0, stride, count, pairs = loc
    rows = [rows[r] for _, r in pairs]
    recs = [k for k, _ in pairs]
    ok = len(pairs)
    n = len(rows)
    rels = [r for r in range(-stride + 1, stride) if r >= 4 or r <= -4]
    # each record's neighbourhood as bytes, so fields are read without going through the section table
    win = []
    for k in range(n):
        o = pe.off(a0 + recs[k] * stride - stride)
        win.append(pe.d[o:o + 3 * stride + 64] if o is not None else bytes(3 * stride + 64))
    fmts = {(1, False): 'B', (1, True): 'b', (2, False): 'H', (2, True): 'h', (4, False): 'I', (4, True): 'i'}

    def rd(k, rel, w, sg):
        return struct.unpack_from('<' + fmts[(w, sg)], win[k], stride + rel)[0]
    fields = []
    for order, col in enumerate(head):
        vals = [r[col] for r in rows]
        if col.startswith('_'):
            continue
        if len(set(vals)) < 2:
            print('   %-22s the same in every row: not placed' % col)
            continue
        best = None
        if col == anchor:
            best = (1.0, {'name': col, 'rel': 0, 'width': 4, 'kind': 'string'})
        elif all(',' in v or num(v) is not None or v == '' for v in vals) and any(',' in v for v in vals) and \
                all(num(x) is not None for v in vals for x in v.split(',') if v):
            cnt = max(len(v.split(',')) for v in vals)
            for w in (1, 2, 4):
                for sg in (False, True):
                    for rel in rels:
                        hit = 0
                        for k, v in enumerate(vals):
                            got = [rd(k, rel + i * w, w, sg) for i in range(cnt)]
                            if [num(x) for x in v.split(',')] == got:
                                hit += 1
                        sc = hit / n
                        if not best or sc > best[0] or (sc == best[0] and w > best[1]['width']):
                            best = (sc, {'name': col, 'rel': rel, 'width': w, 'signed': sg, 'kind': 'array',
                                         'count': cnt})
        elif all(num(v) is not None or v == '' for v in vals):
            isbool = all(v in ('true', 'false', '') for v in vals)
            for w in (1, 2, 4):
                for sg in (False, True):
                    for rel in rels:
                        hit = sum(1 for k, v in enumerate(vals)
                                  if num(v or '0') == rd(k, rel, w, sg))
                        sc = hit / n
                        if not best or sc > best[0] or (sc == best[0] and w > best[1]['width']):
                            best = (sc, {'name': col, 'rel': rel, 'width': w, 'signed': sg,
                                         'kind': 'bool' if isbool else 'number'})
        else:
            # string pointer?
            for rel in rels:
                if rel % 4:
                    continue
                hit = cnt = 0
                for k, v in enumerate(vals):
                    if not v:
                        continue
                    cnt += 1
                    s = pe.cstr(rd(k, rel, 4, False))
                    vv = norm(v)
                    if s is not None and (norm(s) == vv or (len(vv) > 3 and vv in norm(s))):
                        hit += 1
                if cnt and (not best or hit / cnt > best[0]):
                    best = (hit / cnt, {'name': col, 'rel': rel, 'width': 4, 'kind': 'string'})
            if not best or best[0] < 0.9:
                # enum (one label per value) or flags (labels are bits)
                for w in (1, 2, 4):
                    for rel in rels:
                        got = [rd(k, rel, w, False) for k in range(n)]
                        if all(',' not in v for v in vals):
                            m, inv, bad = {}, {}, 0
                            for v, g in zip(vals, got):
                                if m.setdefault(v, g) != g or inv.setdefault(g, v) != v:
                                    bad += 1
                            sc = 1 - bad / n
                            distinct = len(set(vals))
                            if distinct > 2 and sum(1 for v in vals if v) > n / 2 and (not best or sc > best[0]):
                                best = (sc, {'name': col, 'rel': rel, 'width': w, 'signed': False, 'kind': 'enum',
                                             'labels': {str(g): v for v, g in m.items()}})
                        else:
                            # flags: every label is one bit; bits no label explains are kept as BIT_0x..
                            labels = sorted({x for v in vals for x in v.split(',') if x})
                            sets = [set(x for x in v.split(',') if x) for v in vals]
                            bits = {}
                            for lb in labels:
                                agree = [(sum(1 for st, g in zip(sets, got) if (lb in st) == bool(g >> b & 1)), b)
                                         for b in range(8 * w)]
                                a, b = max(agree)
                                if a >= 0.95 * n and any(lb in st for st in sets):
                                    bits[lb] = 1 << b
                            if len(bits) < len(labels) * 0.5 or not bits:
                                continue
                            hit = sum(1 for st, g in zip(sets, got)
                                      if {lb for lb, b in bits.items() if g & b} == st & set(bits))
                            sc = hit / n * len(bits) / len(labels)
                            if not best or sc > best[0]:
                                best = (sc, {'name': col, 'rel': rel, 'width': w, 'signed': False, 'kind': 'flags',
                                             'bits': bits})
        if best and best[0] >= 0.9 and best[1]['kind'] in ('number', 'bool', 'array'):
            f = best[1]
            common = max(set(vals), key=vals.count)
            odd = [k for k, v in enumerate(vals) if v != common]
            if len(odd) < 3 or col == anchor:
                best = None if col != anchor else best
            elif f['kind'] != 'array':
                hit = sum(1 for k in odd if num(vals[k] or '0') == rd(k, f['rel'], f['width'], f['signed']))
                if hit < 0.9 * len(odd):
                    best = None
        if best and best[0] >= 0.9:
            best[1]['order'] = order
            best[1]['agreement'] = round(best[0], 3)
            fields.append(best[1])
        else:
            print('   %-22s not found (best %.0f%%)' % (col, 100 * (best[0] if best else 0)))
    return {'va': a0, 'stride': stride, 'count': count, 'fields': fields, 'pairs': pairs}, \
        '%d records in the program, %d paired with reference rows by name' % (count, ok)


def cmd_discover(args):
    layout = json.load(open(LAYOUT)) if os.path.exists(LAYOUT) else {}
    jobs = [(args.program, args.reference, args.label)]
    if args.hellfire:
        jobs.append((args.hellfire[0], args.hellfire[1], 'hellfire'))
    for path, ref, name in jobs:
        pe = PE(path)
        prog = layout.setdefault(pe.sha, {'name': name, 'file': os.path.basename(path), 'tables': {}})
        for tname, (fn, anchor) in TABLES.items():
            if args.only and tname not in args.only:
                continue
            p = os.path.join(ref, fn)
            if not os.path.exists(p):
                continue
            head, rows = read_tsv(p)
            print('%s %s:' % (name, tname))
            t, msg = discover_table(pe, head, rows, anchor)
            print('   ' + msg)
            if t:
                apply_manual(tname, t, head, pe, rows)
                t['va_hex'] = hex(t['va'])
                prog['tables'][tname] = t
                print('   record %d bytes at %s; %d of %d columns placed' % (t['stride'], hex(t['va']),
                                                                         len(t['fields']), len(head)))
        # experience needed per level: a plain int array, found by the reference's first values
        p = os.path.join(ref, 'Experience.tsv')
        if os.path.exists(p) and (not args.only or 'experience' in args.only):
            head, rows = read_tsv(p)
            vals = [int(r['Experience']) for r in rows]
            o = pe.d.find(struct.pack('<4I', *vals[:4]))
            if o >= 4:
                prog['tables']['experience'] = {'type': 'ints', 'va': pe.va(o - 4), 'va_hex': hex(pe.va(o - 4)),
                                                'count': len(vals) + 1, 'column': 'experience', 'first_index': 0}
                print('%s experience: %d levels at %s' % (name, len(vals) + 1, hex(pe.va(o - 4))))
    json.dump(layout, open(LAYOUT, 'w'), indent=1, sort_keys=True)
    print('wrote', LAYOUT)


def cmd_discover_anims(args):
    """Where the program keeps the cursor -> drop animation table (ItemCAnimTbl) and the animation names
    (ItemDropNames). The names are found as a run of pointers to strings starting with the first name;
    the table, as the place whose bytes best match the start of DevilutionX's copy (read from its source,
    as a reference only). Stores offsets and counts only."""
    import re
    import zipfile
    layout = json.load(open(LAYOUT))
    pe = PE(args.program)
    prog = layout.setdefault(pe.sha, {'name': args.label, 'file': os.path.basename(args.program), 'tables': {}})
    src = zipfile.ZipFile(args.source).read(args.source_file).decode('utf-8', 'ignore') \
        if args.source.endswith('.zip') else open(args.source, encoding='utf-8').read()
    body = src[src.index('ItemCAnimTbl[] = {'):]
    body = body[body.index('{') + 1:body.index('};')]
    ref = [int(x) for x in re.findall(r'\d+', body)]
    d = pe.d
    first = args.first_name.encode() + b'\0'
    best = None
    o = d.find(first)
    while o >= 0:
        va = pe.va(o)
        p = d.find(struct.pack('<I', va))
        while p >= 0:
            n, q = 0, p
            while True:
                s = pe.cstr(struct.unpack_from('<I', d, q)[0])
                if not s or not s.isprintable() or len(s) > 12:
                    break
                n += 1
                q += 4
            if n > 5 and (not best or n > best[1]):
                best = (p, n)
            p = d.find(struct.pack('<I', va), p + 1)
        o = d.find(first, o + 1)
    if not best:
        raise SystemExit('animation names not found')
    names_off, names_count = best
    k = min(150, len(ref))
    score, start = max((sum(1 for i in range(k) if d[s0 + i] == ref[i]), s0)
                       for s0 in range(max(0, names_off - 1024), names_off - k))
    count = names_off - start
    while count and d[start + count - 1] == 0 and count > len(ref):
        count -= 1
    prog['tables']['item_drop_anims'] = {'type': 'drop_anims', 'va': pe.va(start), 'va_hex': hex(pe.va(start)),
                                          'count': count, 'names_va': pe.va(names_off), 'names_count': names_count}
    json.dump(layout, open(LAYOUT, 'w'), indent=1, sort_keys=True)
    print('%s: %d animation names at %s; table of %d at %s (%d of the first %d bytes match the reference)' % (
        args.label, names_count, hex(pe.va(names_off)), count, hex(pe.va(start)), score, k))


def cmd_discover_missiles(args):
    """Where the program keeps its missile table (MissileData: id, add and process functions, draw flag,
    type, element, graphic, cast and hit sounds; 28 bytes a record). It has no strings, so it is found by
    shape: a run of records whose first byte counts 0, 1, 2... and whose next two fields point into the
    program's code. Row names are DevilutionX's ids in the same order (labels only)."""
    layout = json.load(open(LAYOUT))
    pe = PE(args.program)
    prog = layout.setdefault(pe.sha, {'name': args.label, 'file': os.path.basename(args.program), 'tables': {}})
    head, rows = read_tsv(os.path.join(args.reference, 'missiles', 'misdat.tsv'))
    d, stride = pe.d, 28
    text = [(sva, sva + vs) for name, sva, vs, ra, rs in pe.secs if name.startswith('.text')]

    def is_code(v):
        if text:
            return any(a <= v < b for a, b in text)
        return pe.off(v) is not None

    best = None
    data = [(ra, ra + rs) for name, sva, vs, ra, rs in pe.secs if name.startswith('.data') or name.startswith('.rdata')]
    for o in (x for a, b in data for x in range(a, b - stride * 8, 4)):
        if d[o] != 0 or d[o + stride] != 1 or d[o + 2 * stride] != 2:
            continue
        n = 0
        while o + (n + 1) * stride <= len(d) and d[o + n * stride] == n:
            a, b = struct.unpack_from('<2I', d, o + n * stride + 4)
            if not ((is_code(a) or a == 0) and (is_code(b) or b == 0)):   # unused rows have no functions
                break
            n += 1
        if n > 10 and (not best or n > best[1]):
            best = (o, n)
    if not best:
        raise SystemExit('missile table not found')
    o, n = best
    resist = {'0': 'None', '1': 'Fire', '2': 'Lightning', '3': 'Magic', '4': 'Acid'}
    prog['tables']['missiles'] = {
        'va': pe.va(o), 'va_hex': hex(pe.va(o)), 'stride': stride, 'count': n,
        'fields': [dict(name='id', rel=0, width=1, kind='enum', order=0, agreement='set by hand',
                        labels={str(i): r['id'] for i, r in enumerate(rows)}),
                   dict(name='draw', rel=12, width=4, kind='bool', order=1, agreement='set by hand'),
                   dict(name='type', rel=16, width=1, kind='number', order=2, agreement='set by hand'),
                   dict(name='element', rel=17, width=1, kind='enum', order=3, agreement='set by hand', labels=resist),
                   dict(name='graphic', rel=18, width=1, kind='number', order=4, agreement='set by hand'),
                   dict(name='castSound', rel=20, width=4, kind='number', signed=True, order=5, agreement='set by hand'),
                   dict(name='hitSound', rel=24, width=4, kind='number', signed=True, order=6, agreement='set by hand')]}
    json.dump(layout, open(LAYOUT, 'w'), indent=1, sort_keys=True)
    print('%s: %d missiles at %s (reference has %d)' % (args.label, n, hex(pe.va(o)), len(rows)))


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest='cmd', required=True)
    e = sub.add_parser('extract')
    e.add_argument('programs', nargs='+')
    e.add_argument('--out', default='out/tables')
    d = sub.add_parser('discover')
    d.add_argument('program')
    d.add_argument('reference')
    d.add_argument('--hellfire', nargs=2)
    d.add_argument('--only', nargs='*')
    d.add_argument('--label', default='diablo', help='name for the program in the layout (diablo, hellfire)')
    a = sub.add_parser('discover-anims')
    a.add_argument('program')
    a.add_argument('source', help="DevilutionX's items.cpp, or its source zip")
    a.add_argument('--source-file', default='DevilutionX-master/Source/items.cpp')
    a.add_argument('--first-name', default='Armor2')
    a.add_argument('--label', default='diablo')
    m = sub.add_parser('discover-missiles')
    m.add_argument('program')
    m.add_argument('reference', help="DevilutionX's assets/txtdata (for the row names)")
    m.add_argument('--label', default='diablo')
    args = ap.parse_args()
    {'extract': cmd_extract, 'discover': cmd_discover, 'discover-anims': cmd_discover_anims,
     'discover-missiles': cmd_discover_missiles}[args.cmd](args)


if __name__ == '__main__':
    main()
