(function (root) {
  'use strict';
  const bit = i => 1 << i;
  const pop = n => {
    let count = 0;
    for (; n; n &= n - 1) count++;
    return count;
  };
  const names = {
    latch: 'Reclosable locks',
    shift: 'Moving locks',
    share: 'Conflicting claims',
    cross: 'Neighbor flips',
    free: 'Free hands',
    freeBlocks: 'Free hands with blocks',
  };
  const freeHands = b => b.rule === 'free' || b.rule === 'freeBlocks';

  function board(level) {
    const w = level.grid[0].length, h = level.grid.length, cells = level.grid.join('');
    if (w * h > 25) throw new Error('Lab boards can have at most 25 cells.');
    let active = 0, dark = 0, pins = 0, bridges = 0;
    [...cells].forEach((c, i) => {
      if (c === '=') bridges |= bit(i);
      else if (c !== '#') active |= bit(i);
      if (c === 'b' || c === 'B') dark |= bit(i);
      if (c === 'W' || c === 'B' || c === 'S' || c === 's') pins |= bit(i);
      if (c === 'S') dark |= bit(i);
    });
    const locks = level.locks.map((l, i) => ({ ...l, id: String.fromCharCode(65 + i) }));
    const hand = [...cells].map((_, i) => bit(i));
    for (const [a, b] of level.twins || []) hand[a] = hand[b] = bit(a) | bit(b);
    const neighbors = [...cells].map((_, i) =>
      [i % w ? i - 1 : -1, (i + 1) % w ? i + 1 : -1, i - w, i + w]
        .filter(j => j >= 0 && j < cells.length && ((active | bridges) & bit(j))));
    return { ...level, w, h, cells, active, pins, bridges, hand, locks, neighbors,
      start: { dark, closed: bit(locks.length) - 1 } };
  }

  function anchor(l, s) {
    return l.shift && !(s.closed & bit(l.shift.by)) ? l.shift.to : l.at;
  }

  function group(b, s, k) {
    const i = anchor(b.locks[k], s), color = s.dark & bit(i), q = [i];
    let mask = bit(i), seen = mask;
    for (const j of q) for (const t of b.neighbors[j]) {
      const tile = bit(t);
      if (seen & tile) continue;
      const bridge = b.bridges & tile;
      if (!bridge && Boolean(s.dark & tile) !== Boolean(color)) continue;
      seen |= tile;
      if (!bridge) mask |= tile;
      q.push(t);
    }
    return mask;
  }

  function held(b, s) {
    if (freeHands(b)) return 0;
    return b.locks.reduce((mask, _, k) => s.closed & bit(k) ? mask | group(b, s, k) : mask, 0);
  }

  function move(b, s, type, i, hold = held(b, s)) {
    if (type === 'flip') {
      if (!(b.active & bit(i))) return null;
      const mask = b.rule === 'cross' ? b.neighbors[i].reduce((m, j) => m | bit(j), bit(i)) : b.hand[i];
      if (mask & (hold | b.pins)) return null;
      return { dark: s.dark ^ mask, closed: s.closed };
    }
    const lock = b.locks[i];
    if (!lock) return null;
    if (!(s.closed & bit(i))) {
      return b.rule === 'latch' ? { dark: s.dark, closed: s.closed | bit(i) } : null;
    }
    let mask = group(b, s, i);
    if (lock.count && pop(mask) !== lock.count) return null;
    if (lock.claims) {
      for (const [j, wantsDark] of lock.claims) {
        if (Boolean(s.dark & bit(j)) !== wantsDark) return null;
        mask |= bit(j);
      }
    }
    return { dark: s.dark ^ mask, closed: s.closed & ~bit(i) };
  }

  function won(b, s) {
    return s.dark === 0;
  }

  function actions(b, s) {
    const out = [], hold = held(b, s);
    for (let i = 0; i < b.cells.length; i++) {
      const next = move(b, s, 'flip', i, hold);
      if (next) out.push({ type: 'flip', i, next });
    }
    for (let i = 0; i < b.locks.length; i++) {
      const next = move(b, s, 'lock', i, hold);
      if (next) out.push({ type: 'lock', i, next });
    }
    return out;
  }

  const key = s => s.dark + 2 ** 25 * s.closed;

  function graph(b, cap = 250000) {
    const states = [b.start], seen = new Map([[key(b.start), 0]]);
    const via = [null], edges = [], winners = [];
    for (let h = 0; h < states.length; h++) {
      if (states.length > cap) throw new Error('Lab search exceeded its state cap.');
      if (won(b, states[h])) {
        winners.push(h); edges.push([]); continue;
      }
      edges.push(actions(b, states[h]).map(({ type, i, next }) => {
        const id = key(next);
        if (!seen.has(id)) {
          seen.set(id, states.length); states.push(next); via.push({ type, i, from: h });
        }
        return { type, i, to: seen.get(id) };
      }));
    }
    let h = winners[0], path = [];
    while (h) {
      const { type, i, from } = via[h];
      path.push({ type, i }); h = from;
    }
    return { states, edges, winners, path: winners.length ? path.reverse() : null };
  }

  const api = { bit, pop, names, freeHands, board, anchor, group, held, move, won, actions, graph };
  if (typeof module === 'object') module.exports = api;
  else root.RulesLab = api;
})(globalThis);
