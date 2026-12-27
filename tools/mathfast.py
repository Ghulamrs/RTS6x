#!/usr/bin/env python3
"""mathfast.py [name ...]: writes src/math's assembly for the C674x - sin and cos, tan, atan, atan2, exp, log, pow.

Each function is a graph of instructions, its method the one its -reference.cpp has. A list scheduler packs the graph
into execute packets under the C674x's rules (SPRUFE8: units and how long a double-precision instruction holds one,
delay slots, cross and data paths, write ports), many times over with other priorities, and keeps the shortest. A
register takes a new value only once the old one is read for the last time, so an interrupt may come between any two
packets."""
import os
import random
import struct
import sys
from decimal import Decimal, getcontext

SIDES = 'AB'
INT = dict(lat=1, hold=1, late=0)
KIND = {
    'MPYDP': dict(units='M', lat=10, hold=4, late=3), 'ADDDP': dict(units='LS', lat=7, hold=2, late=1),
    'SUBDP': dict(units='LS', lat=7, hold=2, late=1), 'LDDW': dict(units='D', lat=5, hold=1, late=0),
    'RCPDP': dict(units='S', lat=2, hold=1, late=0), 'INTDP': dict(units='L', lat=5, hold=1, late=0),
    'CMPGTDP': dict(units='S', lat=2, hold=2, late=1), 'ADDAW': dict(INT, units='D'),
}
KIND.update({m: dict(INT, units='LSD') for m in 'AND OR XOR ADD SUB'.split()})
KIND.update({m: dict(INT, units='S') for m in 'MVKL MVKH MVK EXTU SHL SHR SHRU CLR B ADDK'.split()})
KIND.update({m: dict(INT, units='L') for m in 'CMPEQ CMPLTU CMPGTU'.split()})
COMMUTES = {'MPYDP', 'ADDDP', 'AND', 'OR', 'XOR', 'ADD', 'CMPEQ'}
DOUBLES = {'MPYDP', 'ADDDP', 'SUBDP', 'LDDW', 'RCPDP', 'INTDP'}


class Op:
    """mnem srcs -> dst. A source is a value, value.lo or value.hi, an immediate, or =symbol or =number. `half` is the
    word of a pair this writes; `into` the value rewritten in place under the new name dst, read by nothing else."""
    def __init__(self, dst, mnem, *srcs, half=None, into=None, pred=None):
        self.dst, self.mnem, self.srcs, self.half, self.into, self.pred = dst, mnem, srcs, half, into, pred
        self.k = KIND[mnem]

    def reads(self):
        return [s for s in self.srcs if isinstance(s, str) and s[0] != '='] + ([self.pred.strip('!')] if self.pred else [])


def base(src):
    return src.split('.')[0]


class Graph:
    def __init__(self, args, constants=()):
        self.args, self.ops, self.constants, self.sames, self.homes, self.stay = args, [], {}, [], {}, set()
        self.made = {}

    def __call__(self, dst, mnem, *srcs, **more):
        assert all(o.dst != dst or (o.half, o.mnem) != (more.get('half'), mnem) and (o.half or mnem == 'MVKH') for o in self.ops), dst
        self.ops.append(Op(dst, mnem, *srcs, **more))
        return dst

    # What the graphs are written with: doubles, constants from the function's own table, and pairs of words.
    def mul(self, d, a, b): return self(d, 'MPYDP', self.value(a), self.value(b))
    def add(self, d, a, b): return self(d, 'ADDDP', self.value(a), self.value(b))
    def sub(self, d, a, b): return self(d, 'SUBDP', self.value(a), self.value(b))

    def value(self, v):
        if isinstance(v, str):
            return v
        if v not in self.made:
            if not self.constants:
                self.address('base', '$constants')
            self.made[v] = 'number%d' % len(self.constants)
            self.constants[v] = len(self.constants)
            self(self.made[v], 'LDDW', 'base', self.constants[v])
        return self.made[v]

    def address(self, d, symbol):
        self(d, 'MVKL', '=' + symbol); self(d, 'MVKH', '=' + symbol)
        return d

    def inline(self, d, value):
        """A double made in registers, four cycles sooner than one loaded."""
        for half, w in zip(('lo', 'hi'), words(value)):
            self(d, 'MVKL', '=0x%08X' % w, half=half); self(d, 'MVKH', '=0x%08X' % w, half=half)
        return d

    def magnitude(self, d, x):
        self(d, 'CLR', x + '.hi', 31, 31, half='hi'); self(d, 'ADD', 0, x + '.lo', half='lo')
        self.stay.add(d)
        return d

    def cut(self, d, x, last):
        """x without the bits 0..last of its low word."""
        self(d, 'ADD', 0, x + '.hi', half='hi'); self(d, 'CLR', x + '.lo', 0, last, half='lo')
        self.stay.add(d)
        return d

    def flip(self, d, x, sign):
        return self(d, 'XOR', x + '.hi', sign, into=x, half='hi')

    def within(self, d, x, less, count):
        """Whether x - less, unsigned, is below count; x is used up."""
        self(d + 'v', 'ADDK', -less, into=x)
        self(d + 'n', 'MVK', count)
        return self(d, 'CMPGTU', d + 'n', d + 'v')

    def reciprocal(self, d, numerator=None):
        """1/d within 2^-32 as r, and numerator/d as closely as q: RCPDP's 8 bits, e its error, (1 + e)(1 + e^2)."""
        self('r0', 'RCPDP', d)
        self.mul('dr', d, 'r0'); self.sub('re', 1.0, 'dr')
        self.add('re1', 1.0, 're'); self.mul('re2', 're', 're'); self.add('re3', 1.0, 're2')
        self.mul('r1', 'r0', 're1'); self.mul('r', 'r1', 're3')
        self.mul('q0', numerator, 'r0'); self.mul('q1', 'q0', 're1'); self.mul('q', 'q1', 're3')


# ---- The scheduler.

def edges(ops):
    """(producer, consumer, distance): a value read, a word rewritten, a constant's second half."""
    made, out = {}, []
    for i, o in enumerate(ops):
        for s in o.reads():
            for p in made.get(base(s), []):
                early = s.endswith('.lo') and ops[p].mnem in DOUBLES and ops[p].mnem != 'LDDW'
                out.append((p, i, ops[p].k['lat'] - early))
        if o.into:
            out += [(p, i, ops[p].k['lat']) for p in made.get(o.into, [])]
        if o.mnem == 'MVKH' and not o.into:
            out += [(q, i, 1) for q in made[o.dst] if ops[q].half == o.half and ops[q].mnem == 'MVKL']
        made.setdefault(o.dst, []).append(i)
    return out


class Attempt:
    def __init__(self, g, preds, succs, height, rng, bound):
        self.g, self.ops, self.rng = g, g.ops, rng
        self.busy, self.port, self.cross, self.data, self.count = set(), set(), set(), set(), {}
        n = len(self.ops)
        self.at, self.unit, self.side, self.path, self.across = ([None] * n for _ in range(5))
        self.home = {a: s for a, (s, r) in g.args.items()}
        for same in g.sames:
            s = rng.randrange(2)
            self.home.update({v: s for v in same})
        self.home.update(g.homes)
        self.home['result'] = 0
        # The pairs alive on each side, and how many readers each still waits for: no more begun than there is room for.
        self.root, self.waits, self.live, self.room = {}, {}, [0, 0], rng.randrange(8, 13)
        for o in self.ops:
            self.root[o.dst] = self.root[o.into] if o.into else o.dst
            if o.mnem in DOUBLES or o.half:
                self.waits.setdefault(self.root[o.dst], 0)
        for o in self.ops:
            for s in o.reads():
                v = self.root.get(base(s))
                if v in self.waits:
                    self.waits[v] += 1
        self.open = set()
        self.ok = self.run(preds, succs, height, bound)

    def branches(self):
        return [self.at[i] for i, o in enumerate(self.ops) if o.mnem == 'B']

    def run(self, preds, succs, height, bound):
        n, rng = len(self.ops), self.rng
        spread = rng.choice((0, 3, 8))
        order = sorted(range(n), key=lambda i: -(height[i] + rng.random() * spread))
        left = [len(p) for p in preds]
        # Nothing issued long before it is wanted, so that fewer values wait in registers.
        end = max(height) + rng.randrange(1, 14)
        window = rng.choice((8, 14, 20, 30, 50, 900))
        ready = [max(0, end - h - window) for h in height]
        cycle = 0
        while order:
            if cycle > bound:
                return False
            kept = []
            for i in order:
                o = self.ops[i]
                if left[i] or ready[i] > cycle or self.count.get(cycle, 0) >= 8 or not self.place(i, cycle):
                    kept.append(i)
                    continue
                for c, lat in succs[i]:
                    left[c] -= 1
                    ready[c] = max(ready[c], cycle + lat)
            order = kept
            cycle += 1
        self.late(succs)
        c = self.end() - 6
        return not {(c, 'S', 1)} & (self.busy | self.port) and self.count.get(c, 0) < 8

    def place(self, i, cycle):
        o, home = self.ops[i], self.home
        if o.dst == 'result':
            b = self.branches()
            # Neither the answer nor the return, six cycles before its end, in the delay slots of a branch away.
            if None in b or cycle < max(b) + max(6, 12 - o.k['lat']):
                return False
        if o.mnem == 'B' and any(b is not None and abs(cycle - b) < 6 for b in self.branches()):
            return False
        vals = [s for s in o.srcs if isinstance(s, str) and s[0] != '=']
        if o.mnem == 'LDDW':
            sd = home[base(o.srcs[0])]
            if (cycle, 'D', sd) in self.busy or any(home[base(v)] != sd for v in vals):
                return False
            for d in sorted((0, 1), key=lambda s: self.live[s] + self.rng.random() * 4) if o.dst not in home else (home[o.dst],):
                if (cycle, d) not in self.data and not self.full(o, d):
                    self.take(i, cycle, 'D', sd, None)
                    self.data.add((cycle, d)); self.path[i] = d
                    home.setdefault(o.dst, d)
                    self.settle(o)
                    return True
            return False
        fixed = home.get(o.dst, home.get(o.into) if o.into else None)
        sides = [fixed] if fixed is not None else self.rng.sample((0, 1), 2)
        if fixed is None:
            sides.sort(key=lambda s: sum(home[base(v)] != s for v in vals) + self.rng.random() * .8 + self.live[s] * .25)
        for sd in sides:
            if self.full(o, sd):
                continue
            away = [v for v in vals if home[base(v)] != sd]
            units = o.k['units']
            if away:
                shift = o.mnem in ('SHL', 'SHR', 'SHRU')
                if (units in ('S', 'D') and not shift and o.mnem != 'CMPGTDP') or o.mnem == 'INTDP' or len(away) > 1 or o.dst in self.g.stay:
                    continue
                if o.mnem not in COMMUTES and not shift and away[0] != o.srcs[1]:
                    continue
                if any((cycle + c, sd) in self.cross for c in range(o.k['hold'])):
                    continue
                # A register written the cycle before costs the cross path a stall.
                if any(p.dst == base(away[0]) and t is not None and t + p.k['lat'] == cycle for p, t in zip(self.ops, self.at)):
                    continue
                if o.mnem in ('ADDDP', 'SUBDP'):
                    units = 'S'
            for u in self.rng.sample(units, len(units)):
                if any((cycle + c, u, sd) in self.busy for c in range(o.k['hold'])):
                    continue
                if o.k['lat'] <= 2 and any((cycle + c, u, sd) in self.port for c in range(o.k['lat'])):
                    continue
                self.take(i, cycle, u, sd, away[0] if away else None)
                if o.mnem != 'B':
                    home.setdefault(o.dst, sd)
                self.settle(o)
                return True
        return False

    def full(self, o, side):
        v = self.root[o.dst]
        if v not in self.waits or v in self.open or v == 'result':
            return False
        ends = {self.root.get(base(s)) for s in o.reads()}
        freed = sum(1 for e in ends if e in self.open and self.waits[e] == 1 and self.home[e] == side)
        return self.live[side] - freed >= self.room

    def settle(self, o):
        for s in o.reads():
            v = self.root.get(base(s))
            if v in self.waits:
                self.waits[v] -= 1
                if self.waits[v] == 0 and v in self.open:
                    self.open.discard(v); self.live[self.home[v]] -= 1
        v = self.root[o.dst]
        if v in self.waits and v not in self.open and self.waits[v]:
            self.open.add(v); self.live[self.home[v]] += 1

    def take(self, i, cycle, u, sd, away):
        o = self.ops[i]
        self.at[i], self.unit[i], self.side[i], self.across[i] = cycle, u, sd, away
        self.count[cycle] = self.count.get(cycle, 0) + 1
        for c in range(o.k['hold']):
            self.busy.add((cycle + c, u, sd))
            if away:
                self.cross.add((cycle + c, sd))
        # The cycles its results take the unit's write port.
        if u in 'LS' and o.k['lat'] > 2:
            self.port.update({(cycle + o.k['lat'] - 2, u, sd), (cycle + o.k['lat'] - 1, u, sd)})

    def late(self, succs):
        """Each constant loaded as late as its readers let it be, so that it holds its register for less."""
        for i, o in enumerate(self.ops):
            if o.mnem != 'LDDW' or o.srcs[0] != 'base':
                continue
            was, sd, d = self.at[i], self.side[i], self.path[i]
            last = min(self.at[c] - lat - (self.across[c] is not None and base(self.across[c]) == o.dst) for c, lat in succs[i])
            for c in range(last, was, -1):
                if (c, 'D', sd) not in self.busy and (c, d) not in self.data and self.count.get(c, 0) < 8:
                    self.busy.discard((was, 'D', sd)); self.data.discard((was, d)); self.count[was] -= 1
                    self.busy.add((c, 'D', sd)); self.data.add((c, d)); self.count[c] = self.count.get(c, 0) + 1
                    self.at[i] = c
                    break

    def allocate(self):
        """A register, or a pair by its even one, for every value; None where the file is too small."""
        ops, at = self.ops, self.at
        group = {}
        for o in ops:
            if o.into:
                group[o.dst] = o.into

        def root(v):
            while v in group:
                v = group[v]
            return v
        start, end, pairs = {}, {}, set()
        for i, o in enumerate(ops):
            if o.mnem == 'B':
                continue
            v = root(o.dst)
            start[v] = min(start.get(v, 10**9), at[i])
            if o.mnem in DOUBLES or o.half:
                pairs.add(v)
        for i, o in enumerate(ops):
            for s in o.reads() + ([o.into] if o.into else []):
                v = root(base(s))
                late = 0 if o.pred and base(s) == o.pred.strip('!') else o.k['late']
                end[v] = max(end.get(v, 0), at[i] + late)
        preds = {root(o.pred.strip('!')) for o in ops if o.pred}
        alive = max(self.branches()) + 6
        taken = {(1, 3): [(0, 10**9)]}
        regs = {}
        for a, (s, r) in self.g.args.items():
            regs[a] = (s, r)
            for q in (r, r + 1) if a in self.g.pairs else (r,):
                taken[s, q] = [(0, alive)]
        for q in (4, 5):
            taken.setdefault((0, q), []).append((start['result'], 10**9))
        regs['result'] = (0, 4)
        clear = lambda s, r, a, b: all(b <= x or a >= y for x, y in taken.get((s, r), []))
        for v in sorted((v for v in start if v != 'result'), key=lambda v: (v not in preds, start[v], v)):
            s, a = self.home[v], start[v]
            b = max(end.get(v, a + 1), a + 1)
            if v in preds:
                cand = [2, 1, 0]
            elif v in pairs:
                cand = list(range(16, 32, 2)) + [6, 8, 4, 0, 2]
            else:
                cand = [3, 5, 2, 1, 0] + list(range(31, 15, -1)) + [9, 8, 7, 6, 4]
            for r in cand:
                need = (r, r + 1) if v in pairs else (r,)
                if all(clear(s, q, a, b) for q in need):
                    for q in need:
                        taken.setdefault((s, q), []).append((a, b))
                    regs[v] = (s, r)
                    break
            else:
                self.failed = v
                return False
        for v in group:
            regs[v] = regs[root(v)]
        self.regs, self.pairs = regs, pairs | self.g.pairs | {v for v in group if root(v) in pairs} | {'result'}
        return True

    def end(self):
        return max(self.at[i] + o.k['lat'] for i, o in enumerate(self.ops) if o.dst == 'result')

    def text(self):
        def reg(v):
            s, r = self.regs[base(v)]
            if v.endswith('.hi'):
                return SIDES[s] + str(r + 1)
            if v.endswith('.lo') or v not in self.pairs:
                return SIDES[s] + str(r)
            return '%s%d:%s%d' % (SIDES[s], r + 1, SIDES[s], r)

        def arg(s):
            return str(s) if not isinstance(s, str) else s[1:] if s[0] == '=' else reg(s)
        lines = {}
        for i, o in enumerate(self.ops):
            srcs = list(o.srcs)
            if self.across[i] and o.mnem in COMMUTES and srcs[0] == self.across[i]:
                srcs.reverse()
            args = ['*+%s[%s]' % (arg(srcs[0]), arg(srcs[1]))] if o.mnem == 'LDDW' else [arg(s) for s in srcs]
            if o.mnem != 'B':
                args.append(reg(o.dst + ('.' + o.half if o.half else '')))
            unit = '.%s%d%s' % (self.unit[i], self.side[i] + 1, 'X' if self.across[i] else 'T%d' % (self.path[i] + 1) if o.mnem == 'LDDW' else '')
            cond = '[%s%s]\t' % ('!' * (o.pred[0] == '!'), reg(o.pred.strip('!'))) if o.pred else ''
            lines.setdefault(self.at[i], []).append('%s%s\t%s\t%s' % (cond, o.mnem, unit, ', '.join(args)))
        return lines


def schedule(g, tries):
    es, n = edges(g.ops), len(g.ops)
    preds, succs, height = [[] for _ in range(n)], [[] for _ in range(n)], [0] * n
    for a, b, l in es:
        preds[b].append(a); succs[a].append((b, l))
    for i in reversed(range(n)):
        height[i] = max([l + height[c] for c, l in succs[i]] or [40 if g.ops[i].mnem == 'B' else g.ops[i].k['lat']])
    best, bound = None, 900
    rng = random.Random(6747)
    full = 0
    for _ in range(tries):
        a = Attempt(g, preds, succs, height, rng, bound)
        if not a.ok:
            continue
        if not a.allocate():
            full += 1
            continue
        if best is None or a.end() < best.end():
            best, bound = a, a.end()
    print('%d operations, longest chain %d, %s cycles; no register %d times' % (n, max(height), best and best.end(), full), file=sys.stderr)
    return best


def words(d):
    return struct.unpack('<II', struct.pack('<d', d))


def write(g, best, name, spec, symbol, special, tables=''):
    lines, end = best.text(), best.end()
    # The return's five delay slots end as the answer lands.
    c = end - 6
    lines.setdefault(c, []).append('B\t.S2\tB3')
    out = []
    cycles = sorted(lines)
    for k, c in enumerate(cycles):
        out += [('||\t' if m else '\t') + t for m, t in enumerate(lines[c])]
        gap = (cycles[k + 1] if k + 1 < len(cycles) else end) - c - 1
        while gap > 0:
            out.append('\tNOP\t%d' % min(gap, 9)); gap -= 9
    table = ['\t.word\t0x%08X, 0x%08X\t\t; %r' % (words(v) + (v,)) for v in g.constants]
    outside = sorted({s[1:] for o in g.ops for s in o.srcs if isinstance(s, str) and s.startswith('=_')} | {special})
    return '\n'.join(['; Spec: ' + spec[0] % end] + ['; ' + s for s in spec[1:]] + ['\t.global\t' + s for s in [symbol] + outside]
                     + ['\t.text', symbol + ':'] + out
                     + ['; Its arguments as they came, and the caller\'s return address; nothing of the above still on its way to a register.',
                        'special:', '\tNOP\t4', '\tB\t.S1\t' + special, '\tNOP\t5',
                        '\t.sect\t".const"', '\t.align\t8', '$constants:'] + table) + '\n' + tables


# ---- The functions.

RTS = '_ZN5rts6x'
TRIG, ARC = RTS + '13Trigonometric', RTS + '10ArcTangent'
MAGIC = 6755399441055744.0


def quarter(g, x):
    """|x| = n pi/256 + t + r, n < 2^20; j the row's offset in bytes, `special` where |x| is outside [2^-27, 2^13)."""
    g.magnitude('ax', x)
    g('e', 'EXTU', x + '.hi', 1, 21)
    g.within('in', 'e', 996, 40)
    g('out1', 'B', '=special', pred='!in')
    g.mul('z', 'ax', g.inline('K', 81.48733086305042))
    g.add('m', 'z', MAGIC); g.sub('kd', 'm', MAGIC)
    g('j', 'EXTU', 'm.lo', 25, 20)
    g('row', 'ADD', g.address('table', TRIG + '5rows_E'), 'j')
    g('row16', 'ADDAW', 'row', 4)
    g.mul('k1', 'kd', 0.012271846302610356); g.sub('y', 'ax', 'k1')
    g.mul('k2', 'kd', 4.747734770549973e-13); g.sub('t', 'y', 'k2')
    g.sub('d1', 'y', 't'); g.sub('d2', 'd1', 'k2')
    g.mul('k3', 'kd', 1.5798955068055988e-23); g.sub('rl', 'd2', 'k3')
    # Within 2^-20 of a multiple of the period past the first, r is not enough.
    g('et', 'EXTU', 't.hi', 1, 21)
    g('least', 'MVK', 1003)
    g('tiny', 'CMPGTU', 'least', 'et')
    g('n0', 'CMPEQ', 0, 'm.lo')
    g.cut('th', 't', 26); g.sub('tl', 't', 'th'); g.add('tr', 'tl', 'rl')
    g.mul('t2', 't', 't'); g.mul('t4', 't2', 't2'); g.mul('t3', 't2', 't')
    # cos t - 1 and sin t - t.
    g.mul('c1', 't2', -0.001388888888888889); g.add('c2', 'c1', 0.041666666666666664); g.mul('c3', 't4', 'c2')
    g.mul('c5', 't2', -0.5); g.add('cos', 'c3', 'c5')
    g.mul('s1', 't2', -0.0001984126984126984); g.add('s2', 's1', 0.008333333333333333); g.mul('t5', 't2', 't3')
    g.mul('s4', 't5', 's2'); g.mul('s6', 't3', -0.16666666666666666); g.add('sin', 's4', 's6')


def near_zero(g, at):
    g('at0', 'CMPEQ', 0, at)
    g('atpi', 'CMPGTU', 'at0', 'n0')
    g('near', 'AND', 'tiny', 'atpi')
    g('out2', 'B', '=special', pred='near')


def turned(g, p, f0, f1, f, g0, g1, h, less):
    """f cos t + h sin t (less: f cos t - h sin t) as p + p's rest, the heads f0 and g0 of 26 bits."""
    plus, minus = (g.sub, g.add) if less else (g.add, g.sub)
    g.mul(p + 'p', g0, 'th'); plus(p, f0, p + 'p')
    if less:
        g.sub(p + 'h', f0, p); g.sub(p + '0', p + 'h', p + 'p')
    else:
        g.sub(p + 'h', p, f0); g.sub(p + '0', p + 'p', p + 'h')
    g.mul(p + '1', g0, 'tr'); g.mul(p + '2', g1, 't'); plus(p + '3', f1, p + '2')
    g.add(p + '4', p + '0', p + '3'); plus(p + '5', p + '4', p + '1')
    g.mul(p + '6', f, 'cos'); g.mul(p + '7', h, 'sin'); plus(p + '8', p + '6', p + '7')
    return g.add(p + 'l', p + '5', p + '8')


def evaluate():
    g = Graph({'x': (0, 4), 'shift': (1, 4)}); g.pairs = {'x'}
    quarter(g, 'x')
    g('q7', 'EXTU', 'm.lo', 16, 23); g('qn', 'ADD', 'q7', 'shift'); g('odd', 'AND', 1, 'qn')
    g('off', 'SHL', 'odd', 4); g('fp', 'ADD', 'row', 'off'); g('gp', 'SUB', 'row16', 'off')
    # sin(-x) = -sin x: a half turn more.
    g('neg', 'EXTU', 'x.hi', 0, 31); g('turn', 'CMPGTU', 'neg', 'shift'); g('turn2', 'SHL', 'turn', 1)
    g('qs', 'XOR', 'qn', 'turn2'); g('q30', 'SHL', 'qs', 30); g('sf', 'CLR', 'q30', 0, 30)
    g('q31', 'SHL', 'odd', 31); g('sg', 'XOR', 'sf', 'q31')
    for v, p, s in (('f', 'fp', 'sf'), ('g', 'gp', 'sg')):
        for i in '01':
            g(v + 'a' + i, 'LDDW', p, int(i)); g.flip(v + i, v + 'a' + i, s)
        g.add(v, v + '0', v + '1')
    g('jodd', 'OR', 'j', 'odd')
    near_zero(g, 'jodd')
    g.add('result', 'w', turned(g, 'w', 'f0', 'f1', 'f', 'g0', 'g1', 'g', False))
    return g


def tangent():
    g = Graph({'x': (0, 4)}); g.pairs = {'x'}
    quarter(g, 'x')
    near_zero(g, 'j')
    # f the row's sine, or its cosine negated in an odd quarter, and g the other: the sum's sine over its cosine.
    g('odd', 'EXTU', 'm.lo', 24, 31); g('off', 'SHL', 'odd', 4); g('fp', 'ADD', 'row', 'off'); g('gp', 'SUB', 'row16', 'off')
    g('sf', 'SHL', 'odd', 31)
    for i in '01':
        g('fa' + i, 'LDDW', 'fp', int(i)); g.flip('f' + i, 'fa' + i, 'sf'); g('g' + i, 'LDDW', 'gp', int(i))
    g.add('f', 'f0', 'f1'); g.add('g', 'g0', 'g1')
    turned(g, 'sine', 'f0', 'f1', 'f', 'g0', 'g1', 'g', False)
    turned(g, 'cosine', 'g0', 'g1', 'g', 'f0', 'f1', 'f', True)
    for v in ('sine', 'cosine'):
        g.add(v + 'n', v, v + 'l'); g.sub(v + 'a', v, v + 'n'); g.add(v + 'r', v + 'a', v + 'l')
    g.reciprocal('cosinen', 'sinen')
    quotient(g, 'sinen', 'siner', 'cosinen', 'cosiner')
    g('sx', 'CLR', 'x.hi', 0, 30)
    g.add('v', 'qh', 'ql')
    g('result', 'XOR', 'v.hi', 'sx', half='hi'); g('result', 'ADD', 0, 'v.lo', half='lo')
    return g


def quotient(g, n, nl, d, dl):
    """(n + nl)/(d + dl) as qh + ql from q and r: qh the top 26 bits of q."""
    g.cut('qh', 'q', 26); g.cut('dh', d, 26); g.sub('dt', d, 'dh')
    g.mul('v1', 'qh', 'dh'); g.sub('v2', n, 'v1'); g.mul('v3', 'qh', 'dt'); g.sub('v4', 'v2', 'v3')
    g.mul('v5', 'qh', dl); g.sub('v6', nl, 'v5'); g.add('v7', 'v4', 'v6'); g.mul('ql', 'v7', 'r')


def ratio(g):
    """The constant at tb + atan(n/d), |n| <= d, as v: c the nearest 32nd to n/d, t = (n - c d)/(d + c n)."""
    g('est', 'RCPDP', 'd'); g.mul('ne', 'n', 'est')
    g.add('m', 'ne', MAGIC / 32); g.sub('c', 'm', MAGIC / 32)
    g('i', 'SHL', 'm.lo', 1)
    g.sames.append(('i', 'tb0', 'tb1', 'tb2', 'tb', 'tb8'))
    g('tb8', 'ADDAW', 'tb', 2)
    g('kh', 'LDDW', 'tb', 'i'); g('kl', 'LDDW', 'tb8', 'i')
    g.cut('da', 'd', 5); g.sub('db', 'd', 'da'); g.cut('na', 'n', 5); g.sub('nb', 'n', 'na')
    g.mul('p', 'c', 'da'); g.sub('s', 'n', 'p')
    g.sub('b', 's', 'n'); g.sub('b1', 's', 'b'); g.sub('b2', 'n', 'b1'); g.add('b3', 'p', 'b'); g.sub('b4', 'b2', 'b3')
    g.mul('b5', 'c', 'db'); g.sub('sl', 'b4', 'b5')
    g.mul('w', 'c', 'na'); g.add('e', 'd', 'w'); g.sub('w1', 'e', 'd'); g.sub('w2', 'w', 'w1')
    g.mul('w3', 'c', 'nb'); g.add('el', 'w2', 'w3')
    g.reciprocal('e', 's')
    quotient(g, 's', 'sl', 'e', 'el')
    # t^2 below 2^-12: atan t - t to t^9 at q, and q's own error, by e^4, times the slope.
    g.mul('re4', 're2', 're2'); g.mul('qd', 'q', 're4')
    g.mul('y', 'q', 'q'); g.mul('y2', 'y', 'y'); g.mul('q3', 'q', 'y')
    g.mul('a1', 'y', 0.1111111111111111); g.add('a2', 'a1', -0.14285714285714285); g.mul('a3', 'y2', 'a2')
    g.mul('a4', 'y', 0.2); g.add('a5', 'a4', -0.3333333333333333); g.add('a6', 'a3', 'a5'); g.mul('a7', 'q3', 'a6')
    g.mul('a8', 'qd', 'y')
    g.add('h', 'kh', 'qh'); g.sub('h1', 'h', 'kh'); g.sub('h2', 'qh', 'h1'); g.add('h3', 'h2', 'kl')
    g.sub('h4', 'h3', 'a8'); g.add('h5', 'h4', 'ql'); g.add('h6', 'h5', 'a7')
    return g.add('v', 'h', 'h6')


def signed(g, x):
    g.homes['sx'] = 0 if x == 'y1' else g.args[x][0]
    g('sx', 'CLR', x + '.hi', 0, 30)
    g('result', 'XOR', 'v.hi', 'sx', half='hi'); g('result', 'ADD', 0, 'v.lo', half='lo')


def arctangent():
    g = Graph({'x': (0, 4)}); g.pairs = {'x'}
    g('ex', 'EXTU', 'x.hi', 1, 21); g('ey', 'ADD', 0, 'ex')
    g.within('in', 'ey', 996, 87)
    g('out', 'B', '=special', pred='!in')
    # Above 1, pi/2 + atan(-1/|x|).
    g('limit', 'MVK', 1022); g('big', 'CMPGTU', 'ex', 'limit')
    g.address('tb0', '$angles'); g('tb', 'ADDK', 1040, into='tb0', pred='big')
    g.magnitude('n0', 'x'); g.magnitude('d0', 'x')
    g('n1', 'MVKL', '=0xBFF00000', into='n0', half='hi', pred='big'); g('n2', 'MVKH', '=0xBFF00000', into='n1', half='hi', pred='big')
    g('n', 'MVK', 0, into='n2', half='lo', pred='big')
    g('d1', 'MVKL', '=0x3FF00000', into='d0', half='hi', pred='!big'); g('d2', 'MVKH', '=0x3FF00000', into='d1', half='hi', pred='!big')
    g('d', 'MVK', 0, into='d2', half='lo', pred='!big')
    ratio(g)
    signed(g, 'x')
    return g


def arctangent2():
    g = Graph({'y1': (0, 4), 'x': (1, 4)}); g.pairs = {'y1', 'x'}
    # Exponents within 450 of 1 and 60 of each other.
    for v, a in (('fy', 'y1'), ('fx', 'x')):
        g(v, 'EXTU', a + '.hi', 1, 21); g(v + 'a', 'ADD', 0, v)
        g.within(v + 'i', v + 'a', 573, 901)
    g('apart', 'SUB', 'fy', 'fx')
    g.within('close', 'apart', -60, 121)
    g('both', 'AND', 'fyi', 'fxi'); g('in', 'AND', 'both', 'close')
    g('out', 'B', '=special', pred='!in')
    g.magnitude('ay', 'y1'); g.magnitude('ax', 'x')
    g('swap', 'CMPGTDP', 'ay', 'ax')
    g('left', 'EXTU', 'x.hi', 0, 31)
    g('minus', 'XOR', 'swap', 'left'); g('sn', 'SHL', 'minus', 31)
    for v, a, b in (('n', 'ay', 'ax'), ('d', 'ax', 'ay')):
        g(v + '0', 'ADD', 0, a + '.hi', half='hi'); g(v + '0', 'ADD', 0, a + '.lo', half='lo')
        g(v + '1', 'ADD', 0, b + '.hi', into=v + '0', half='hi', pred='swap')
        g('n2' if v == 'n' else 'd', 'ADD', 0, b + '.lo', into=v + '1', half='lo', pred='swap')
    g.flip('n', 'n2', 'sn')
    # The angles' four tables: atan c, pi/2 - it, pi - it, pi/2 + it.
    g('leftp', 'ADD', 0, 'left'); g('third', 'AND', 'swap', 'left')
    g.address('tb0', '$angles'); g('tb1', 'ADDK', 1040, into='tb0', pred='swap'); g('tb2', 'ADDK', 1568, into='tb1', pred='leftp')
    g('tb', 'ADDK', -1024, into='tb2', pred='third')
    ratio(g)
    signed(g, 'y1')
    return g


def power_of_two(g, z, rest=None):
    """e^(z + rest) = (mh + ml) 2^k: Cody and Waite's reduction by ln2/128, 2^(j/128) from the table, e^a - 1 - a to a^6."""
    g.mul('ez', z, 184.6649652337873); g.add('em', 'ez', MAGIC); g.sub('nd', 'em', MAGIC)
    g.mul('e1', 'nd', LN2_128[0]); g.sub('a', z, 'e1'); g.mul('e2', 'nd', LN2_128[1])
    if rest:
        g.sub('ec', rest, 'e2')
    else:
        g.mul('ec', 'nd', -LN2_128[1])
    g('ej', 'EXTU', 'em.lo', 25, 25)
    g.sames.append(('em', 'ej', 'tt', 'tr0'))
    g.address('tt', RTS + '9ExpKernel9powerTop_E'); g.address('tr0', RTS + '9ExpKernel10powerRest_E')
    g('top', 'LDDW', 'tt', 'ej'); g('low', 'LDDW', 'tr0', 'ej'); g.add('all', 'top', 'low')
    g.mul('a2', 'a', 'a')
    g.mul('f1', 'a', 0.16666666666666666); g.add('f2', 'f1', 0.5)
    g.mul('f3', 'a', 0.008333333333333333); g.add('f4', 'f3', 0.041666666666666664); g.mul('f5', 'a2', 0.001388888888888889)
    g.add('f6', 'f4', 'f5'); g.mul('f7', 'a2', 'f6'); g.add('f8', 'f2', 'f7'); g.mul('eq', 'a2', 'f8'); g.mul('tq', 'all', 'eq')
    # a = ah + al, ah of 25 bits: top ah is exact. The rest c times e^(a + c/2), which c^2 needs at n = 2^17.
    g.add('ah1', 'a', 786432.0); g.sub('ah', 'ah1', 786432.0); g.sub('al', 'a', 'ah')
    g.add('one', 1.0, 'a'); g.mul('hc', 'ec', 0.5); g.add('ahc', 'a', 'hc'); g.mul('ha', 'a2', 'f2')
    g.add('eam', 'ahc', 'ha'); g.mul('cc', 'ec', 'eam'); g.add('alc', 'al', 'ec')
    g.mul('ep', 'top', 'ah'); g.add('mh', 'top', 'ep'); g.sub('g1', 'mh', 'top'); g.sub('g2', 'ep', 'g1')
    g.mul('g3', 'low', 'one'); g.add('g4', 'g2', 'g3'); g.add('g5', 'alc', 'cc'); g.mul('g6', 'all', 'g5')
    g.add('g7', 'g4', 'g6'); g.add('ml', 'g7', 'tq')
    g.add('v', 'mh', 'ml')
    g('k7', 'SHR', 'em.lo', 7); g('k20', 'SHL', 'k7', 20); g.homes['k20'] = 0
    g('result', 'ADD', 'v.hi', 'k20', half='hi'); g('result', 'ADD', 0, 'v.lo', half='lo')


LN2_128 = None


def exponential():
    g = Graph({'x': (0, 4)}); g.pairs = {'x'}
    # 2^-54 <= |x| < 704, where e^x is normal.
    g('e', 'EXTU', 'x.hi', 1, 17); g.within('in', 'e', 0x3C90, 0x03F6)
    g('out', 'B', '=special', pred='!in')
    power_of_two(g, 'x')
    return g


def natural(g, x):
    """ln x = v + w: m = x 2^-e, m r_j - 1 = u exactly from two products, e ln2 - ln r_j + ln(1 + u) to u^10."""
    g('e0', 'SHRU', x + '.hi', 20); g('e9', 'ADD', 0, 'e0')
    g.within('in', 'e9', 1, 2046)
    g('out1', 'B', '=special', pred='!in')
    # j the fraction to the nearest 128th; at 128, m/2 against r_0.
    g('j1', 'EXTU', x + '.hi', 12, 25); g('j2', 'EXTU', x + '.hi', 19, 31); g('j3', 'ADD', 'j1', 'j2')
    g('over', 'SHRU', 'j3', 7); g('j', 'EXTU', 'j3', 25, 25)
    g('e3', 'ADD', 'e0', 'over'); g('e4', 'ADDK', -1023, into='e3'); g('ed', 'INTDP', 'e4')
    g('over20', 'SHL', 'over', 20); g('mf', 'EXTU', x + '.hi', 12, 12)
    g('mo', 'MVKL', '=0x3FF00000'); g('mo', 'MVKH', '=0x3FF00000'); g('mf1', 'OR', 'mf', 'mo')
    g('m', 'SUB', 'mf1', 'over20', half='hi'); g('m', 'ADD', 0, x + '.lo', half='lo')
    g.sames.append(('j3', 'j', 'tr', 'th', 'tl'))
    for v, t, s in (('r', 'tr', '11reciprocal_E'), ('lh', 'th', '6logHi_E'), ('ll', 'tl', '6logLo_E')):
        g(v, 'LDDW', g.address(t, RTS + '9Logarithm' + s), 'j')
    g.cut('ma', 'm', 7); g.sub('mb', 'm', 'ma'); g.mul('u1', 'ma', 'r'); g.sub('u2', 'u1', 1.0); g.mul('u3', 'mb', 'r'); g.add('u', 'u2', 'u3')
    g.mul('s1', 'ed', LN2[0]); g.add('big', 's1', 'lh'); g.mul('s2', 'ed', LN2[1]); g.add('s3', 's2', 'll')
    # u = uh + ul, uh of 26 bits; u^2 = uh^2 + (u + uh) ul.
    g.cut('uh', 'u', 26); g.sub('ul', 'u', 'uh'); g.mul('hu', 'uh', 0.5); g.mul('sq', 'uh', 'hu')
    g.add('u4', 'u', 'uh'); g.mul('u5', 'u4', 'ul'); g.mul('u6', 'u5', 0.5)
    g.add('s', 'big', 'u'); g.sub('s4', 's', 'big'); g.sub('s5', 'u', 's4')
    g.sub('v', 's', 'sq'); g.sub('s6', 's', 'v'); g.sub('s7', 's6', 'sq')
    g.mul('z', 'u', 'u'); g.mul('z2', 'z', 'z'); g.mul('uz', 'u', 'z')
    third = lambda a, b, d: (g.mul(d + '_', 'u', b), g.add(d, d + '_', a))
    third(0.3333333333333333, -0.25, 'p1'); third(0.2, -0.16666666666666666, 'p2')
    third(0.14285714285714285, -0.125, 'p3'); third(0.1111111111111111, -0.1, 'p4')
    g.mul('p5', 'z', 'p2'); g.add('p6', 'p1', 'p5'); g.mul('p7', 'z', 'p4'); g.add('p8', 'p3', 'p7'); g.mul('p9', 'z2', 'p8')
    g.add('p10', 'p6', 'p9'); g.mul('p11', 'uz', 'p10')
    g.sub('w1', 's3', 'u6'); g.add('w2', 's5', 'w1'); g.add('w3', 'w2', 's7'); g.add('w', 'w3', 'p11')


LN2 = None


def logarithm():
    g = Graph({'x': (0, 4)}); g.pairs = {'x'}
    natural(g, 'x')
    g.add('result', 'v', 'w')
    return g


def power():
    g = Graph({'x': (0, 4), 'yy': (1, 4)}); g.pairs = {'x', 'yy'}
    natural(g, 'x')
    g('ye', 'EXTU', 'yy.hi', 1, 21); g.within('yin', 'ye', 1, 1086)
    g('out2', 'B', '=special', pred='!yin')
    # ln x normalised, l + k; y l exactly as yh lh + the rest, and that normalised, zh + zl.
    g.add('l', 'v', 'w'); g.sub('l1', 'l', 'v'); g.sub('k', 'w', 'l1')
    g.cut('yh', 'yy', 26); g.sub('yl', 'yy', 'yh'); g.cut('lhh', 'l', 26); g.sub('lhl', 'l', 'lhh')
    g.mul('zp', 'yh', 'lhh'); g.mul('z3', 'yh', 'lhl'); g.mul('z4', 'yl', 'l'); g.add('z5', 'z3', 'z4')
    g.add('zh', 'zp', 'z5'); g.sub('z6', 'zp', 'zh'); g.add('z7', 'z6', 'z5'); g.mul('z8', 'yy', 'k'); g.add('zl', 'z7', 'z8')
    # |zh| < 704, or past the normal results.
    g('zt', 'EXTU', 'zh.hi', 1, 17); g('zm', 'MVK', 0x4086); g('zin', 'CMPGTU', 'zm', 'zt')
    g('out3', 'B', '=special', pred='!zin')
    power_of_two(rename(g), 'zh', 'zl')
    return g


def rename(g):
    """The exponential's names apart from the logarithm's in one graph."""
    class Other:
        constants = g.constants
        homes = Homes(g)

        def __getattr__(self, m):
            f = getattr(g, m)
            return (lambda *a: f(*[self.n(x) for x in a])) if m != 'address' else (lambda d, s: g.address(self.n(d), s))

        @staticmethod
        def n(x):
            keep = ('result', 'zh', 'zl')
            return x if not isinstance(x, str) or x[0] == '=' or base(x) in keep else 'e_' + x

        def __call__(self, dst, mnem, *srcs, half=None):
            return g(self.n(dst), mnem, *[self.n(s) for s in srcs], half=half)
    o = Other()
    o.sames = Sames(g, o)
    return o


class Homes:
    def __init__(self, g):
        self.g = g

    def __setitem__(self, name, side):
        self.g.homes['e_' + name] = side


class Sames:
    def __init__(self, g, o):
        self.g, self.o = g, o

    def append(self, names):
        self.g.sames.append(tuple(self.o.n(n) for n in names))


# ---- The tables, and what is written.

def angles():
    """atan(j/32), pi/2 - it, pi - it and pi/2 + it for j = 0..32, each a double and the nearest to its rest: the
    second and third in j's falling order, their index being -j."""
    getcontext().prec = 60

    def arc(x):
        s = t = x; k = 1
        if x > Decimal('0.4'):       # half the angle
            r = x / (1 + (1 + x * x).sqrt())
            return 2 * arc(r)
        while abs(t) > Decimal(10) ** -55:
            t = -t * x * x; k += 2; s += t / k
        return s
    pi = 4 * (4 * arc(Decimal(1) / 5) - arc(Decimal(1) / 239))
    a = [arc(Decimal(j) / 32) for j in range(33)]
    rows = a + [pi / 2 - v for v in reversed(a)] + [pi - v for v in reversed(a)] + [pi / 2 + v for v in a]
    out = ['$angles:']
    for v in rows:
        hi = float(v)
        out.append('\t.word\t0x%08X, 0x%08X, 0x%08X, 0x%08X\t; %r' % (words(hi) + words(float(v - Decimal(hi))) + (hi,)))
    return '\n'.join(out) + '\n'


FUNCTIONS = {
    'TrigonometricEvaluate': (evaluate, TRIG + '8evaluateEdi', TRIG + '7specialEdi', [
        'ISO C 7.12.4.5 cos, 7.12.4.6 sin - Trigonometric::evaluate(x, shift) in %d cycles: outside [2^-27, 2^13), and',
        'for a sine within 2^-20 of a multiple of pi, Trigonometric::special.']),
    'TrigonometricTangent': (tangent, TRIG + '7tangentEd', TRIG + '14tangentSpecialEd', [
        'ISO C 7.12.4.7 tan - Trigonometric::tangent(x) in %d cycles: outside [2^-27, 2^13), and within 2^-20 of a',
        'multiple of pi/2, Trigonometric::tangentSpecial.']),
    'ArcTangentArcTangent': (arctangent, ARC + '10arcTangentEd', ARC + '17arcTangentSpecialEd', [
        'ISO C 7.12.4.3 atan - ArcTangent::arcTangent(x) in %d cycles: outside [2^-27, 2^60),',
        'ArcTangent::arcTangentSpecial.']),
    'ArcTangentArcTangent2': (arctangent2, ARC + '11arcTangent2Edd', ARC + '4edgeEdd', [
        'ISO C 7.12.4.4 atan2 - ArcTangent::arcTangent2(y, x) in %d cycles: where an exponent is past 450, or the two',
        'more than 60 apart, ArcTangent::edge.']),
    'ExponentialNatural': (exponential, RTS + '11Exponential7naturalEd', RTS + '11Exponential7specialEd', [
        'ISO C 7.12.6.1 exp - Exponential::natural(x) in %d cycles: outside 2^-54 <= |x| < 704, Exponential::special.']),
    'LogarithmNatural': (logarithm, RTS + '9Logarithm7naturalEd', RTS + '9Logarithm14naturalSpecialEd', [
        'ISO C 7.12.6.7 log - Logarithm::natural(x) in %d cycles: x not positive, normal and finite,',
        'Logarithm::naturalSpecial.']),
    'PowerRaise': (power, RTS + '5Power5raiseEdd', RTS + '5Power7specialEdd', [
        'ISO C 7.12.7.4 pow - Power::raise(x, y) in %d cycles: x not positive and normal, y not normal or past 2^64, or',
        '|y ln x| >= 704, Power::special.']),
}


def main():
    global LN2, LN2_128
    here = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'src', 'math')
    constants = {}
    for line in open(os.path.join(here, 'MathConstants.cpp')):
        if line.startswith('const double MathConstants::'):
            name, value = line.split('::')[1].rstrip(';\r\n').split(' = ')
            constants[name] = float(value)
    LN2 = constants['ln2Hi'], constants['ln2Lo']
    LN2_128 = constants['ln2By128Hi'], constants['ln2By128Lo']
    assert constants['oneTwentyEightByLn2'] == 184.6649652337873
    tries = int(os.environ.get('TRIES', 2000))
    for name in sys.argv[1:] or FUNCTIONS:
        build, symbol, special, spec = FUNCTIONS[name]
        print(name, end=': ', file=sys.stderr, flush=True)
        g = build()
        best = schedule(g, tries)
        spec = spec + ['Its method is ' + name + '-reference.cpp\'s. Written by tools/mathfast.py; change that, not this.']
        text = write(g, best, name, spec, symbol, special, angles() if name.startswith('Arc') else '')
        with open(os.path.join(here, name + '.s'), 'w', newline='') as f:
            f.write(text)


if __name__ == '__main__':
    main()
