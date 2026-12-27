#!/usr/bin/env python3
"""sincos.py: writes src/math/TrigonometricEvaluate.s, RTS6x's sine and cosine for the C674x.

The algorithm is TrigonometricEvaluate.cpp's as a graph of instructions; a list scheduler packs it into execute
packets under the C674x's rules (SPRUFE8: units and how long a double-precision instruction holds one, delay slots,
cross and data paths, write ports), many times over with other priorities, and keeps the shortest. A register takes a
new value only once the old one is read for the last time, so an interrupt may come between any two packets."""
import random
import sys

ONE = dict(lat=1, hold=1, late=0)
KIND = {
    'MPYDP': dict(units='M', lat=10, hold=4, late=3), 'ADDDP': dict(units='LS', lat=7, hold=2, late=1),
    'SUBDP': dict(units='LS', lat=7, hold=2, late=1), 'LDDW': dict(units='D', lat=5, hold=1, late=0),
}
for m in 'AND OR XOR ADD SUB'.split():
    KIND[m] = dict(ONE, units='LSD')
for m in 'MVKL MVKH MVK EXTU SHL CLR B ADDK'.split():
    KIND[m] = dict(ONE, units='S')
KIND['ADDAW'] = dict(ONE, units='D')
for m in 'CMPEQ CMPLTU CMPGTU'.split():
    KIND[m] = dict(ONE, units='L')
COMMUTES = {'MPYDP', 'ADDDP', 'AND', 'OR', 'XOR', 'ADD', 'CMPEQ'}


class Op:
    """mnem srcs -> dst. A source is a value, value.lo or value.hi, or an immediate; `into` names the value whose
    word this instruction rewrites in place, `half` the word of a pair it writes."""
    def __init__(self, dst, mnem, *srcs, half=None, into=None, pred=None):
        self.dst, self.mnem, self.srcs, self.half, self.into, self.pred = dst, mnem, srcs, half, into, pred
        self.k = KIND[mnem]


def graph():
    ops = []

    def op(dst, mnem, *srcs, **more):
        ops.append(Op(dst, mnem, *srcs, **more))
    # |x| in ax; within [2^-27, 2^13) by its exponent, else TrigonometricSpecial.cpp.
    op('ax', 'CLR', 'x.hi', 31, 31, half='hi')
    op('ax', 'ADD', 0, 'x.lo', half='lo')
    op('e', 'EXTU', 'x.hi', 1, 21)
    op('e1', 'ADDK', -996, into='e')
    op('forty', 'MVK', 40)
    op('far', 'CMPGTU', 'forty', 'e1')
    op('out1', 'B', 'slow', pred='!far')
    # n = nearest(|x| 256/pi), in the low word of the sum with 2^52 + 2^51.
    op('K', 'MVKL', 'K.lo', half='lo'); op('K', 'MVKH', 'K.lo', half='lo')
    op('K', 'MVKL', 'K.hi', half='hi'); op('K', 'MVKH', 'K.hi', half='hi')
    op('base', 'MVKL', '$constants'); op('base', 'MVKH', '$constants')
    op('table', 'MVKL', ROWS); op('table', 'MVKH', ROWS)
    for i, c in enumerate(CONSTANTS):
        op(c, 'LDDW', 'base', i)
    op('z', 'MPYDP', 'ax', 'K')
    op('m', 'ADDDP', 'z', 'magic')
    op('kd', 'SUBDP', 'm', 'magic')
    # The row and the quadrant: f the row's sine (cosine in an odd one), g the other, both with the answer's sign.
    op('j', 'EXTU', 'm.lo', 25, 20)
    op('q7', 'EXTU', 'm.lo', 16, 23)
    op('q', 'ADD', 'q7', 'shift')
    op('odd', 'AND', 1, 'q')
    op('off', 'SHL', 'odd', 4)
    op('row', 'ADD', 'table', 'j')
    op('row16', 'ADDAW', 'row', 4)
    op('fp', 'ADD', 'row', 'off')
    op('gp', 'SUB', 'row16', 'off')
    # sin(-x) = -sin x: a half turn more.
    op('neg', 'EXTU', 'x.hi', 0, 31)
    op('turn', 'CMPGTU', 'neg', 'shift')
    op('turn2', 'SHL', 'turn', 1)
    op('qs', 'XOR', 'q', 'turn2')
    op('q30', 'SHL', 'qs', 30)
    op('sf', 'CLR', 'q30', 0, 30)
    op('q31', 'SHL', 'odd', 31)
    op('sg', 'XOR', 'sf', 'q31')
    for v, p, s in (('f', 'fp', 'sf'), ('g', 'gp', 'sg')):
        for i in '01':
            op(v + i, 'LDDW', p, int(i))
            op(v + i + "'", 'XOR', v + i + '.hi', s, into=v + i)
        op(v, 'ADDDP', v + "0'", v + "1'")
    # t + r = |x| - n pi/256.
    op('k1', 'MPYDP', 'kd', 'P1'); op('y', 'SUBDP', 'ax', 'k1')
    op('k2', 'MPYDP', 'kd', 'P2'); op('t', 'SUBDP', 'y', 'k2')
    op('d1', 'SUBDP', 'y', 't'); op('d2', 'SUBDP', 'd1', 'k2')
    op('k3', 'MPYDP', 'kd', 'P3'); op('r', 'SUBDP', 'd2', 'k3')
    # A sine near a multiple of pi past the first: r is not enough there.
    op('et', 'EXTU', 't.hi', 1, 21)
    op('least', 'MVK', 1003)
    op('tiny', 'CMPGTU', 'least', 'et')
    op('jodd', 'OR', 'j', 'odd')
    op('at0', 'CMPEQ', 0, 'jodd')
    op('n0', 'CMPEQ', 0, 'm.lo')
    op('atpi', 'CMPGTU', 'at0', 'n0')
    op('near', 'AND', 'tiny', 'atpi')
    op('out2', 'B', 'slow', pred='near')
    # f0 + g0 th exactly, th the top 26 bits of t.
    op('th', 'ADD', 0, 't.hi', half='hi'); op('th', 'CLR', 't.lo', 0, 26, half='lo')
    op('p', 'MPYDP', "g0'", 'th'); op('h', 'ADDDP', "f0'", 'p')
    op('h1', 'SUBDP', 'h', "f0'"); op('l0', 'SUBDP', 'p', 'h1')
    op('tl', 'SUBDP', 't', 'th'); op('tr', 'ADDDP', 'tl', 'r'); op('l1', 'MPYDP', "g0'", 'tr')
    op('g1t', 'MPYDP', "g1'", 't'); op('l2', 'ADDDP', "f1'", 'g1t')
    op('l3', 'ADDDP', 'l0', 'l2'); op('l4', 'ADDDP', 'l3', 'l1')
    # f (cos t - 1) + g (sin t - t).
    op('t2', 'MPYDP', 't', 't'); op('t4', 'MPYDP', 't2', 't2'); op('t3', 'MPYDP', 't2', 't')
    op('c1', 'MPYDP', 't2', 'c6'); op('c2', 'ADDDP', 'c1', 'c4'); op('c3', 'MPYDP', 't4', 'c2')
    op('c5', 'MPYDP', 't2', 'half'); op('c', 'ADDDP', 'c3', 'c5'); op('fc', 'MPYDP', 'f', 'c')
    op('s1', 'MPYDP', 't2', 's7'); op('s2', 'ADDDP', 's1', 's5'); op('t5', 'MPYDP', 't2', 't3')
    op('s4', 'MPYDP', 't5', 's2'); op('s6', 'MPYDP', 't3', 's3'); op('s', 'ADDDP', 's4', 's6')
    op('gs', 'MPYDP', 'g', 's')
    op('u', 'ADDDP', 'fc', 'gs'); op('w', 'ADDDP', 'l4', 'u')
    op('result', 'ADDDP', 'h', 'w')
    return ops


ROWS = '_ZN5rts6x13Trigonometric5rows_E'
CONSTANTS = {'magic': 6755399441055744.0, 'P1': 0.012271846302610356, 'P2': 4.747734770549973e-13,
             'P3': 1.5798955068055988e-23, 'half': -0.5, 'c4': 0.041666666666666664, 'c6': -0.001388888888888889,
             's3': -0.16666666666666666, 's5': 0.008333333333333333, 's7': -0.0001984126984126984}
SCALE = 81.48733086305042


def base(src):
    return src.split('.')[0] if isinstance(src, str) else None


def edges(ops):
    """(producer, consumer, distance): a result read, a word rewritten after its readers and its first writer."""
    made, out = {}, []
    for i, o in enumerate(ops):
        need = [s for s in o.srcs if isinstance(s, str)] + ([o.pred.strip('!')] if o.pred else [])
        for s in need:
            v = base(s)
            for p in made.get(v, []):
                lat = ops[p].k['lat'] - (1 if s.endswith('.lo') and ops[p].mnem in ('ADDDP', 'MPYDP') else 0)
                out.append((p, i, lat))
        if o.into:
            for p in made[o.into]:
                out.append((p, i, ops[p].k['lat']))
        if o.mnem == 'MVKH':
            p = [q for q in made[o.dst] if ops[q].half == o.half and ops[q].mnem == 'MVKL'][0]
            out.append((p, i, 1))
        made.setdefault(o.dst, []).append(i)
    return out


SIDES = 'AB'


def attempt(ops, preds, succs, height, rng, bound):
    n = len(ops)
    noise = [height[i] + rng.random() * rng.choice((0, 3, 8)) for i in range(n)]
    order = sorted(range(n), key=lambda i: -noise[i])
    left = [len(preds[i]) for i in range(n)]
    ready = [0] * n
    done, at, side, unit, tpath, xs = 0, [None] * n, [None] * n, [None] * n, [None] * n, [None] * n
    home = {'x': 0, 'shift': 1}
    if rng.random() < .5:
        home['ax'] = 0
    busy, port, cross, count, tbusy = set(), set(), set(), {}, set()
    cycle = 0
    last_branch = -1
    while done < n:
        if cycle > bound:
            return None
        for i in order:
            if at[i] is not None or left[i] or ready[i] > cycle:
                continue
            o = ops[i]
            if o.dst == 'result' and (at_branch(ops, at) is None or cycle < at_branch(ops, at) + 6):
                continue
            if count.get(cycle, 0) >= 8:
                break
            choice = place(ops, i, cycle, home, busy, port, cross, tbusy, at, rng)
            if choice is None:
                continue
            u, sd, d, xsrc = choice
            at[i], unit[i], side[i], xs[i] = cycle, u, sd, xsrc
            for c in range(o.k['hold']):
                busy.add((cycle + c, u, sd))
                if xsrc is not None:
                    cross.add((cycle + c, sd))
            if o.mnem in ('ADDDP', 'SUBDP'):
                port.add((cycle + 5, u, sd)); port.add((cycle + 6, u, sd))
            if o.mnem == 'LDDW':
                tbusy.add((cycle, d)); tpath[i] = d
            home.setdefault(o.dst, d)
            count[cycle] = count.get(cycle, 0) + 1
            done += 1
            for (c, lat) in succs[i]:
                left[c] -= 1
                ready[c] = max(ready[c], cycle + lat)
        cycle += 1
    return at, side, unit, tpath, xs, home


def at_branch(ops, at):
    b = [at[i] for i, o in enumerate(ops) if o.mnem == 'B']
    return None if None in b else max(b)


def place(ops, i, cycle, home, busy, port, cross, tbusy, at, rng):
    o = ops[i]
    vals = [s for s in o.srcs if isinstance(s, str) and base(s) in home]
    fixed = home.get(o.dst) if o.dst in home else home.get(o.into) if o.into else None
    if o.dst == 'result':
        fixed = 0
    if o.mnem == 'LDDW':
        sd = home[base(o.srcs[0])]
        if (cycle, 'D', sd) in busy:
            return None
        ds = [0, 1] if rng.random() < .5 else [1, 0]
        for d in ds:
            if (cycle, d) not in tbusy:
                return 'D', sd, d, None
        return None
    sides = [fixed] if fixed is not None else ([0, 1] if rng.random() < .5 else [1, 0])
    if fixed is None and vals:
        sides.sort(key=lambda s: sum(home[base(v)] != s for v in vals) + rng.random() * .8)
    if o.mnem == 'B':
        sides = [home[o.pred.strip('!')]] + [1 - home[o.pred.strip('!')]]
    for sd in sides:
        away = [v for v in vals if home[base(v)] != sd]
        if away:
            dp = o.mnem in ('MPYDP', 'ADDDP', 'SUBDP')
            if o.k['units'] == 'S' or o.mnem == 'ADDAW' or len(set(base(v) for v in away)) > 1:
                continue
            if o.mnem not in COMMUTES and away[0] != o.srcs[1]:
                continue
            if len(away) == 2 and dp:
                continue
            if len(away) == 2 or any((cycle + c, sd) in cross for c in range(o.k['hold'])):
                continue
            # A register written the cycle before costs the cross path a stall.
            if any(ops[p].dst == base(away[0]) and at[p] is not None and at[p] + ops[p].k['lat'] == cycle for p in range(len(ops))):
                continue
        units = o.k['units']
        if away and o.mnem in ('ADDDP', 'SUBDP'):
            units = 'S'
        for u in sorted(units, key=lambda _: rng.random()):
            if any((cycle + c, u, sd) in busy for c in range(o.k['hold'])):
                continue
            if o.k['lat'] == 1 and (cycle, u, sd) in port:
                continue
            return u, sd, sd, away[0] if away else None
    return None


def allocate(ops, at, side, home, tpath):
    """A register, or a pair by its even one, for every value; None where the file is too small."""
    group = {}
    for o in ops:
        if o.into:
            group[o.dst] = group.get(o.into, o.into)
    root = lambda v: group.get(v, v)
    start, end, pair = {}, {}, set()
    for i, o in enumerate(ops):
        if o.mnem == 'B':
            continue
        v = root(o.dst)
        start[v] = min(start.get(v, 10**9), at[i])
        if o.k['units'] == 'M' or o.mnem in ('ADDDP', 'SUBDP', 'LDDW') or o.half:
            pair.add(v)
    for i, o in enumerate(ops):
        for s in [s for s in o.srcs if isinstance(s, str)] + ([o.pred.strip('!')] if o.pred else []) + ([o.into] if o.into else []):
            v = root(base(s))
            if v in start:
                end[v] = max(end.get(v, 0), at[i] + (0 if o.pred else o.k['late']))
    preds = {o.pred.strip('!') for o in ops if o.pred}
    regs = {'x': (0, 4), 'shift': (1, 4), 'result': (0, 4)}
    alive = at_branch(ops, at) + 6
    taken = {0: {}, 1: {}}
    for r in (4, 5):
        taken[0][r] = [(0, alive), (at[[i for i, o in enumerate(ops) if o.dst == 'result'][0]], 10**9)]
    taken[1][4] = [(0, alive)]; taken[1][3] = [(0, 10**9)]
    free = {0: [0, 1, 2, 3, 4, 5, 6, 7, 8, 9] + list(range(16, 32)), 1: [0, 1, 2, 4, 5, 6, 7, 8, 9] + list(range(16, 32))}
    clear = lambda s, r, a, b: r in free[s] and all(b <= x or a >= y for x, y in taken[s].get(r, []))
    for v in sorted((v for v in start if v != 'result'), key=lambda v: (v not in preds, start[v], v)):
        s, a, b = home[v], start[v], max(end.get(v, start[v] + 1), start[v] + 1)
        names = [root(p) for p in preds]
        if v in names:
            cand = [2, 1, 0]
        elif v in pair:
            cand = [r for r in list(range(16, 32, 2)) + [6, 8, 0, 2, 4]]
        else:
            cand = [2, 5, 1, 0, 3] + list(range(31, 15, -1)) + [9, 8, 7, 6, 4]
        for r in cand:
            need = (r, r + 1) if v in pair else (r,)
            if all(clear(s, q, a, b) for q in need):
                for q in need:
                    taken[s].setdefault(q, []).append((a, b))
                regs[v] = (s, r)
                break
        else:
            return None
    for v, r in group.items():
        while r in group:
            r = group[r]
        regs[v] = regs[r]
    return regs, pair


def text(ops, at, side, unit, tpath, xs, regs, pair, words):
    def reg(v):
        n = base(v)
        s, r = regs[n]
        if v.endswith('.hi'):
            return SIDES[s] + str(r + 1)
        if v.endswith('.lo') or not (n in pair or n in ('x',) or n.endswith("'")):
            return SIDES[s] + str(r)
        return '%s%d:%s%d' % (SIDES[s], r + 1, SIDES[s], r)
    lines = {}
    for i, o in enumerate(ops):
        srcs = list(o.srcs)
        if xs[i] is not None and o.mnem in COMMUTES and srcs[0] == xs[i]:
            srcs.reverse()
        dst = o.dst if o.mnem != 'B' else None
        if o.into:
            dst = o.into + '.hi' if o.into in pair else o.into
        elif o.half:
            dst = o.dst + '.' + o.half
        args = []
        if o.mnem == 'LDDW':
            args = ['*+%s[%d]' % (reg(srcs[0]), srcs[1])]
        else:
            for s in srcs:
                args.append(words[s] if isinstance(s, str) and s in words else s if s in ('$constants', ROWS) else reg(s) if isinstance(s, str) else str(s))
        if dst:
            args.append(reg(dst) if '.' in dst or dst != 'result' else 'A5:A4')
        u = '.%s%d%s' % (unit[i], side[i] + 1, 'X' if xs[i] is not None else '')
        if o.mnem == 'LDDW':
            u += 'T%d' % (tpath[i] + 1)
        cond = '[%s]' % ((('!' if o.pred[0] == '!' else '') + reg(o.pred.strip('!')))) if o.pred else ''
        lines.setdefault(at[i], []).append((cond, o.mnem, u, ', '.join(args)))
    r = [i for i, o in enumerate(ops) if o.dst == 'result'][0]
    lines.setdefault(at[r] + 1, []).append(('', 'B', '.S2', 'B3'))
    out, last = [], at[r] + 7
    cycles = sorted(lines)
    for k, c in enumerate(cycles):
        for m, (cond, mn, u, a) in enumerate(lines[c]):
            out.append('%s\t%s%s\t%s\t%s' % ('||' if m else '', (cond + '\t') if cond else '', mn, u, a))
        gap = (cycles[k + 1] if k + 1 < len(cycles) else last) - c - 1
        while gap > 0:
            out.append('\tNOP\t%d' % min(gap, 9)); gap -= 9
    return '\n'.join(out), last


def word(d):
    import struct
    lo, hi = struct.unpack('<II', struct.pack('<d', d))
    return lo, hi


def main():
    global CONSTANTS
    values = CONSTANTS
    CONSTANTS = list(values)
    ops = graph()
    lo, hi = word(SCALE)
    words = {'K.lo': '0x%08X' % lo, 'K.hi': '0x%08X' % hi, 'slow': 'slow'}
    es = edges(ops)
    n = len(ops)
    preds, succs = [[] for _ in ops], [[] for _ in ops]
    for a, b, l in es:
        preds[b].append((a, l)); succs[a].append((b, l))
    height = [0] * n
    for i in reversed(range(n)):
        height[i] = max([l + height[c] for c, l in succs[i]] or [ops[i].k['lat']])
    print('critical path', max(height), 'operations', n, file=sys.stderr)
    best, bound = None, 400
    rng = random.Random(6747)
    for tries in range(int(sys.argv[1]) if len(sys.argv) > 1 else 2000):
        got = attempt(ops, preds, succs, height, rng, bound)
        if not got:
            continue
        at, side, unit, tpath, xs, home = got
        a = allocate(ops, at, side, home, tpath)
        end = max(at)
        if a is None:
            continue
        if end < bound:
            bound = end
            best = text(ops, at, side, unit, tpath, xs, a[0], a[1], words)
            print(tries, best[1], file=sys.stderr)
    body, cycles = best
    table = '\n'.join('\t.word\t0x%08X, 0x%08X\t\t; %s, %r' % (word(values[c]) + (c, values[c])) for c in CONSTANTS)
    print(HEAD % cycles + body + TAIL % table)


HEAD = '''; Spec: ISO C 7.12.4.5 cos, 7.12.4.6 sin - Trigonometric::evaluate(x in A5:A4, shift in B4): the method of
; TrigonometricEvaluate.cpp, which is its reference, in %d cycles. Outside [2^-27, 2^13), and for a sine within
; 2^-20 of a multiple of pi, Trigonometric::special. Written by tools/sincos.py; change that, not this.
\t.global\t_ZN5rts6x13Trigonometric8evaluateEdi
\t.global\t_ZN5rts6x13Trigonometric7specialEdi
\t.global\t_ZN5rts6x13Trigonometric5rows_E
\t.text
_ZN5rts6x13Trigonometric8evaluateEdi:
'''
TAIL = '''
; Its arguments as they came, and the caller's return address.
slow:
\tB\t.S1\t_ZN5rts6x13Trigonometric7specialEdi
\tNOP\t5
\t.sect\t".const"
\t.align\t8
$constants:
%s
'''
if __name__ == '__main__':
    main()
