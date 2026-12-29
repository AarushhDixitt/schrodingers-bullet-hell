// ---------- the spring grid (spacetime, roughly) ----------
const Grid = {
  sp: 50, cols: 0, rows: 0, n: 0, kA: 26, kN: 520, damp: 4.2,
  init() {
    this.cols = Math.round(W / this.sp) + 1; this.rows = Math.round(H / this.sp) + 1; this.n = this.cols * this.rows;
    for (const k of ['x', 'y', 'ox', 'oy', 'vx', 'vy', 'ax', 'ay']) this[k] = new Float32Array(this.n);
    for (let j = 0; j < this.rows; j++) for (let i = 0; i < this.cols; i++) { const k = j * this.cols + i; this.x[k] = this.ox[k] = i * this.sp; this.y[k] = this.oy[k] = j * this.sp; }
  },
  reset() { this.x.set(this.ox); this.y.set(this.oy); this.vx.fill(0); this.vy.fill(0); },
  update(dt) {
    const steps = dt > 1 / 50 ? 2 : 1, h = Math.min(dt, 1 / 20) / steps;
    const { cols, rows, x, y, ox, oy, vx, vy, ax, ay, kA, kN } = this, dmp = Math.exp(-this.damp * h);
    for (let s = 0; s < steps; s++) {
      for (let j = 1; j < rows - 1; j++) for (let i = 1; i < cols - 1; i++) {
        const k = j * cols + i, dx = x[k] - ox[k], dy = y[k] - oy[k], l = k - 1, r = k + 1, u = k - cols, d = k + cols;
        ax[k] = -kA * dx + kN * ((x[l] - ox[l]) + (x[r] - ox[r]) + (x[u] - ox[u]) + (x[d] - ox[d]) - 4 * dx);
        ay[k] = -kA * dy + kN * ((y[l] - oy[l]) + (y[r] - oy[r]) + (y[u] - oy[u]) + (y[d] - oy[d]) - 4 * dy);
      }
      for (let k = 0; k < this.n; k++) {
        vx[k] = (vx[k] + ax[k] * h) * dmp; vy[k] = (vy[k] + ay[k] * h) * dmp;
        x[k] += vx[k] * h; y[k] += vy[k] * h;
        const dx = x[k] - ox[k], dy = y[k] - oy[k], m = dx * dx + dy * dy; // keep displacement sane
        if (m > 3600) { const s2 = 60 / Math.sqrt(m); x[k] = ox[k] + dx * s2; y[k] = oy[k] + dy * s2; vx[k] *= 0.5; vy[k] *= 0.5; }
      }
    }
  },
  // visit interior nodes within radius r of (cx, cy): fn(k, dx, dy, d) with d from the node's current position
  near(cx, cy, r, fn, rest) {
    if (Settings.gridWarp === false) return;
    const sp = this.sp, cols = this.cols, X = rest ? this.ox : this.x, Y = rest ? this.oy : this.y;
    if (World.wrap) { // tunnelling: a disturbance near one edge carries on from the opposite edge
      const nc = cols - 1, nr = this.rows - 1, rx = Math.min(r, nc * sp / 2 - 1), ry = Math.min(r, nr * sp / 2 - 1); // never visit a node twice
      for (let jj = Math.ceil((cy - ry) / sp); jj <= Math.floor((cy + ry) / sp); jj++) for (let ii = Math.ceil((cx - rx) / sp); ii <= Math.floor((cx + rx) / sp); ii++) {
        const i = ((ii % nc) + nc) % nc, j = ((jj % nr) + nr) % nr; if (i < 1 || j < 1) continue;
        const k = j * cols + i, dx = wdx(X[k] - cx), dy = wdy(Y[k] - cy), d2 = dx * dx + dy * dy;
        if (d2 < r * r && d2 > 1e-3) fn(k, dx, dy, Math.sqrt(d2));
      }
      return;
    }
    const i0 = Math.max(1, Math.floor((cx - r) / sp)), i1 = Math.min(cols - 2, Math.ceil((cx + r) / sp));
    const j0 = Math.max(1, Math.floor((cy - r) / sp)), j1 = Math.min(this.rows - 2, Math.ceil((cy + r) / sp));
    for (let j = j0; j <= j1; j++) for (let i = i0; i <= i1; i++) {
      const k = j * cols + i, dx = X[k] - cx, dy = Y[k] - cy, d2 = dx * dx + dy * dy;
      if (d2 < r * r && d2 > 1e-3) fn(k, dx, dy, Math.sqrt(d2));
    }
  },
  // + pushes away, - pulls in
  impulse(cx, cy, force, r) { if (Game.mode === 'attract') force *= 0.55; this.near(cx, cy, r, (k, dx, dy, d) => { const f = force * (1 - d / r) ** 2 / d; this.vx[k] += dx * f; this.vy[k] += dy * f; }); },
  attract(cx, cy, strength, r, dt) { this.near(cx, cy, r, (k, dx, dy, d) => { const f = strength * (1 - d / r) / (1 + d * 0.02) * dt / (d + 1); this.vx[k] -= dx * f; this.vy[k] -= dy * f; }, true); },
  wake(cx, cy, vx, vy, r) { this.near(cx, cy, r, (k, dx, dy, d) => { const f = 1 - d / r; this.vx[k] += vx * f; this.vy[k] += vy * f; }); },
  // Gravity wells: how space itself is curved around every black hole and every heavy thing (Mass.wells), by Schwarzschild's
  // solution of Einstein's equations. A slice through curved space has the shape of a funnel (Flamm's paraboloid), whose depth
  // at a distance r is z = 2·√(rs·(r − rs)) outside a body, and a round bowl inside one (the interior solution). The arena is
  // that sheet seen from straight above, at a height CAM: what lies deeper looks smaller, so it moves toward the middle.
  // rs is the Schwarzschild radius, R the body's own radius, rim how far out the sheet is flat again (real funnels never end).
  CAM: 320, PIN: 300, SUB: 5,
  depth(r, rs, R, rim) {
    const out = q => 2 * Math.sqrt(rs * Math.max(0, q - rs)), z = r >= R ? out(rim) - out(r) : out(rim) - out(R) + Math.sqrt(R * R * R / rs) * (Math.sqrt(1 - rs * r * r / (R * R * R)) - Math.sqrt(1 - rs / R));
    return z <= 0 ? 0 : z * z / (z + 2 * rs); // the last term rounds the rim off, so no line has a kink there
  },
  // a point of the sheet as you see it. Leaves the result in bx, by, and in bq how far it moved (squared)
  bx: 0, by: 0, bq: 0,
  bend(px, py, wells) {
    let X = px, Y = py, q = 0, pin = 1;
    if (!World.wrap) { const e = v => { const t = clamp(v / this.PIN, 0, 1); return t * t * t * (t * (6 * t - 15) + 10); }; pin = e(Math.min(px, W - px)) * e(Math.min(py, H - py)); } // the arena's own edge stays put
    for (const [hx, hy, rs, R, rim, k] of wells) {
      const dx = wdx(px - hx), dy = wdy(py - hy), d2 = dx * dx + dy * dy; if (d2 >= rim * rim) continue;
      const z = this.depth(Math.sqrt(d2), rs, R, rim) * k * pin, f = z / (this.CAM + z);
      X -= dx * f; Y -= dy * f; q = Math.max(q, f * f * d2);
    }
    this.bx = X; this.by = Y; this.bq = q;
  },
  // One grid line as points along the bent sheet: n segments from node k0, `step` apart. Near a well every segment is cut into
  // SUB pieces, each bent by itself, so the line follows the real curve. at[m] is where segment m starts, hot[m] how excited it is.
  pts: new Float32Array(4096), at: new Int32Array(128), hot: new Float32Array(128),
  line(k0, step, n, wells) {
    const { x, y, ox, oy, pts, at, hot, SUB } = this; let c = 0;
    const put = (px, py) => { this.bend(px, py, wells); pts[c++] = this.bx; pts[c++] = this.by; return this.bq * 0.07; };
    const ex = k => (x[k] - ox[k]) ** 2 + (y[k] - oy[k]) ** 2;
    const close = k => { for (const w of wells) if (wdx(x[k] - w[0]) ** 2 + wdy(y[k] - w[1]) ** 2 < (w[4] + this.sp) ** 2) return true; return false; };
    for (let m = 0; m < n; m++) {
      const k = k0 + m * step, k2 = k + step; at[m] = c / 2; hot[m] = Math.max(ex(k), ex(k2));
      if (!wells.length || !(close(k) || close(k2))) { pts[c++] = x[k]; pts[c++] = y[k]; continue; }
      const a = m ? k - step : k, b = m < n - 1 ? k2 + step : k2; let q = put(x[k], y[k]);
      for (let i = 1; i < SUB; i++) { // the springs' own ripple, smoothly between the nodes (Catmull-Rom)
        const t = i / SUB, t2 = t * t, t3 = t2 * t, A = (-t3 + 2 * t2 - t) / 2, B = (3 * t3 - 5 * t2 + 2) / 2, C = (-3 * t3 + 4 * t2 + t) / 2, D = (t3 - t2) / 2;
        q = Math.max(q, put(A * (a === k ? 2 * x[k] - x[k2] : x[a]) + B * x[k] + C * x[k2] + D * (b === k2 ? 2 * x[k2] - x[k] : x[b]), A * (a === k ? 2 * y[k] - y[k2] : y[a]) + B * y[k] + C * y[k2] + D * (b === k2 ? 2 * y[k2] - y[k] : y[b])));
      }
      hot[m] += q;
    }
    const kn = k0 + n * step; at[n] = c / 2; put(x[kn], y[kn]);
  },
  draw(ctx, vr, tint) {
    const { cols, rows, sp, pts, at, hot } = this, lw = 1.15 * R.rs / cam.zoom;
    const i0 = Math.max(0, Math.floor(vr.x0 / sp) - 1), i1 = Math.min(cols - 1, Math.ceil(vr.x1 / sp) + 1);
    const j0 = Math.max(0, Math.floor(vr.y0 / sp) - 1), j1 = Math.min(rows - 1, Math.ceil(vr.y1 / sp) + 1);
    if (i0 >= i1 || j0 >= j1) return;
    const wells = Mass.wells([]), minor = new Path2D(), major = new Path2D(), glow = [];
    const trace = (k0, step, n, path) => {
      this.line(k0, step, n, wells); const last = at[n];
      // a smooth curve through the points (midpoint quadratics)
      path.moveTo(pts[0], pts[1]);
      for (let m = 1; m < last; m++) { const x = pts[2 * m], y = pts[2 * m + 1]; path.quadraticCurveTo(x, y, (x + pts[2 * m + 2]) / 2, (y + pts[2 * m + 3]) / 2); }
      path.lineTo(pts[2 * last], pts[2 * last + 1]);
      // excited parts glow. Ten steps of brightness, and the heat runs on evenly from segment to segment, so no step shows
      for (let m = 0, was = -1; m < n; m++) {
        const e = hot[m], a = m ? (hot[m - 1] + e) / 2 : e, z = m < n - 1 ? (hot[m + 1] + e) / 2 : e, q0 = at[m], len = at[m + 1] - q0;
        for (let q = q0; q < at[m + 1]; q++) {
          const h = a + (z - a) * (q - q0 + 0.5) / len, b = h < 2 ? -1 : Math.min(9, Math.floor((Math.log2(h) - 1) * 1.25));
          if (b >= 0) { const g = glow[b] || (glow[b] = new Path2D()); if (b !== was) g.moveTo(pts[2 * q], pts[2 * q + 1]); g.lineTo(pts[2 * q + 2], pts[2 * q + 3]); }
          was = b;
        }
      }
    };
    for (let j = j0; j <= j1; j++) trace(j * cols + i0, 1, i1 - i0, j % 5 ? minor : major);
    for (let i = i0; i <= i1; i++) trace(j0 * cols + i, cols, j1 - j0, i % 5 ? minor : major);
    const base = tint || Theme.c.grid, calm = 1 - 0.6 * (typeof Calm !== 'undefined' ? Calm.k : 0);
    ctx.lineWidth = lw; ctx.strokeStyle = rgba(base, 0.5 * calm); ctx.stroke(minor);
    ctx.lineWidth = lw * 1.6; ctx.strokeStyle = rgba(base, 0.85 * calm); ctx.stroke(major);
    const prev = ctx.globalCompositeOperation; ctx.globalCompositeOperation = 'lighter';
    const cap = ctx.lineCap; ctx.lineCap = 'butt'; // round ends would lie over each other as dots
    glow.forEach((g, b) => { ctx.strokeStyle = rgba(Theme.c.hot, [0.03, 0.07, 0.11, 0.16, 0.22, 0.29, 0.38, 0.49, 0.64, 0.85][b]); ctx.lineWidth = lw * (1.1 + b * 0.13); ctx.stroke(g); }); ctx.lineCap = cap;
    ctx.globalCompositeOperation = prev;
  },
};
