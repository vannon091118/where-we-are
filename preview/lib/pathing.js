/* Wegsuche auf der Kachelkarte. Die Handlung kommt aus dem Kern, nur der Weg
   dorthin wird hier gerechnet. Acht Richtungen, keine Ecken durch Wände. */
const DIRS = [[1, 0, 1], [-1, 0, 1], [0, 1, 1], [0, -1, 1], [1, 1, 1.41], [1, -1, 1.41], [-1, 1, 1.41], [-1, -1, 1.41]];

export function inGrid(grid, x, y) {
  return y >= 0 && y < grid.length && x >= 0 && x < grid[0].length;
}

export function walkable(grid, x, y) {
  return inGrid(grid, x, y) && !grid[y][x];
}

/* Nächste begehbare Zelle, wenn das Ziel selbst blockiert ist. */
export function nearestOpen(grid, x, y, limit = 12) {
  if (walkable(grid, x, y)) return { x, y };
  for (let r = 1; r <= limit; r++) {
    let best = null;
    for (let dy = -r; dy <= r; dy++) {
      for (let dx = -r; dx <= r; dx++) {
        if (Math.abs(dx) !== r && Math.abs(dy) !== r) continue;
        if (!walkable(grid, x + dx, y + dy)) continue;
        const d = dx * dx + dy * dy;
        if (!best || d < best.d) best = { x: x + dx, y: y + dy, d };
      }
    }
    if (best) return { x: best.x, y: best.y };
  }
  return null;
}

/* A* mit Manhattan-Heuristik. Gibt Zellen von Start bis Ziel zurück. */
export function findPath(grid, from, to) {
  const rows = grid.length;
  const cols = grid[0].length;
  const key = (x, y) => y * cols + x;
  const start = nearestOpen(grid, from.x, from.y);
  const goal = nearestOpen(grid, to.x, to.y);
  if (!start || !goal) return [];
  if (start.x === goal.x && start.y === goal.y) return [start];

  const open = [{ x: start.x, y: start.y, g: 0, f: 0 }];
  const cost = new Map([[key(start.x, start.y), 0]]);
  const came = new Map();
  const closed = new Set();

  while (open.length) {
    let bestIndex = 0;
    for (let i = 1; i < open.length; i++) if (open[i].f < open[bestIndex].f) bestIndex = i;
    const current = open.splice(bestIndex, 1)[0];
    const currentKey = key(current.x, current.y);
    if (closed.has(currentKey)) continue;
    closed.add(currentKey);
    if (current.x === goal.x && current.y === goal.y) {
      const path = [{ x: current.x, y: current.y }];
      let cursor = currentKey;
      while (came.has(cursor)) {
        const prev = came.get(cursor);
        path.push({ x: prev.x, y: prev.y });
        cursor = key(prev.x, prev.y);
      }
      return path.reverse();
    }
    for (const [dx, dy, step] of DIRS) {
      const x = current.x + dx;
      const y = current.y + dy;
      if (!walkable(grid, x, y)) continue;
      if (dx && dy && (!walkable(grid, current.x + dx, current.y) || !walkable(grid, current.x, current.y + dy))) continue;
      const nextKey = key(x, y);
      if (closed.has(nextKey)) continue;
      const g = current.g + step;
      if (g >= (cost.get(nextKey) ?? Infinity)) continue;
      cost.set(nextKey, g);
      came.set(nextKey, { x: current.x, y: current.y });
      open.push({ x, y, g, f: g + Math.abs(goal.x - x) + Math.abs(goal.y - y) });
    }
  }
  return [];
}

export function pathLength(path) {
  return path.reduce((sum, cell, index) => {
    if (!index) return 0;
    const prev = path[index - 1];
    return sum + Math.hypot(cell.x - prev.x, cell.y - prev.y);
  }, 0);
}
