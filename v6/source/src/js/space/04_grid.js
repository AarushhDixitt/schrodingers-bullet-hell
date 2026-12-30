// ---------- the spring grid (spacetime, roughly) ----------
const Grid = {
  // The sheet is bigger than the arena: MORE rows of springs lie past each border, so a blast or a hole at the border moves what is
  // beyond it too. Further out nothing ever ripples, but the lines still go on, as far as you can see (see node).
  sp: 50, MORE: 20, cols: 0, rows: 0, n: 0, kA: 26, kN: 520, damp: 4.2,
  init() {
    this.nx = Math.round(W / this.sp); this.ny = Math.round(H / this.sp); // squares across the arena
    this.cols = this.nx + 1 + 2 * this.MORE; this.rows = this.ny + 1 + 2 * this.MORE; this.n = this.cols * this.rows;
    for (const k of ['x', 'y', 'ox', 'oy', 'vx', 'vy', 'ax', 'ay']) this[k] = new Float32Array(this.n);
    for (let j = 0; j < this.rows; j++) for (let i = 0; i < this.cols; i++) { const k = j * this.cols + i; this.x[k] = this.ox[k] = (i - this.MORE) * this.sp; this.y[k] = this.oy[k] = (j - this.MORE) * this.sp; }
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
    if (World.wrap) { for (const ox of [-W, 0, W]) for (const oy of [-H, 0, H]) this.visit(cx + ox, cy + oy, r, fn, rest); } // tunnelling: it happens in every copy of the arena
    else this.visit(cx, cy, r, fn, rest);
  },
  visit(cx, cy, r, fn, rest) {
    const { sp, cols, rows, MORE } = this, X = rest ? this.ox : this.x, Y = rest ? this.oy : this.y;
    const i0 = Math.max(1, Math.floor((cx - r) / sp) + MORE), i1 = Math.min(cols - 2, Math.ceil((cx + r) / sp) + MORE);
    const j0 = Math.max(1, Math.floor((cy - r) / sp) + MORE), j1 = Math.min(rows - 2, Math.ceil((cy + r) / sp) + MORE);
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
  CAM: 320, SUB: 5,
  depth(r, rs, R, rim) {
    const out = q => 2 * Math.sqrt(rs * Math.max(0, q - rs)), z = r >= R ? out(rim) - out(r) : out(rim) - out(R) + Math.sqrt(R * R * R / rs) * (Math.sqrt(1 - rs * r * r / (R * R * R)) - Math.sqrt(1 - rs / R));
    return z <= 0 ? 0 : z * z / (z + 2 * rs); // the last term rounds the rim off, so no line has a kink there
  },
  // a point of the sheet as you see it. Leaves the result in bx, by, and in bq how far it moved (squared), as far as that glows
  bx: 0, by: 0, bq: 0,
  bend(px, py, wells) {
    let X = px, Y = py, q = 0;
    for (const [hx, hy, rs, R, rim, k, wobX, wobY, glow] of wells) {
      const dx = wdx(px - hx), dy = wdy(py - hy), d2 = dx * dx + dy * dy; if (d2 >= rim * rim) continue;
      let r = Math.sqrt(d2); if ((wobX || wobY) && d2 > 1) r /= 1 + (wobX * (dx * dx - dy * dy) + wobY * 2 * dx * dy) / d2 * Math.min(1, 9 * rs * rs / d2); // a new hole swings between long and wide. Far away it is round all the same
      const z = this.depth(r, rs, R, rim) * k, f = z / (this.CAM + z);
      X -= dx * f; Y -= dy * f; q = Math.max(q, f * f * d2 * glow);
    }
    this.bx = X; this.by = Y; this.bq = q;
  },
  // Grid point (i, j) counted from the arena's corner, for any i and j: where it is now (px, py) and how far from its place (pe,
  // squared). With tunnelling it is the same point of the next copy of the arena; beyond the springs it is at rest.
  px: 0, py: 0, pe: 0,
  node(i, j) {
    const { sp, cols, rows, MORE, nx, ny } = this; let a = i, b = j;
    if (World.wrap) { a = ((i % nx) + nx) % nx; b = ((j % ny) + ny) % ny; }
    this.px = i * sp; this.py = j * sp; this.pe = 0; a += MORE; b += MORE;
    if (a >= 0 && b >= 0 && a < cols && b < rows) { const k = b * cols + a, dx = this.x[k] - this.ox[k], dy = this.y[k] - this.oy[k]; this.px += dx; this.py += dy; this.pe = dx * dx + dy * dy; }
    if (Gravity.waves.length) { const G = Gravity, h = Math.max(0, G.height(this.px, this.py)); G.ripple(this.px, this.py); this.px += G.wx; this.py += G.wy; this.pe += G.wx * G.wx + G.wy * G.wy + 45 * h * h; } // the same wave that moves everything else
  },
  // One grid line as points along the bent sheet: n segments from point (i, j) to the right, or down. Near a well every segment is
  // cut into SUB pieces, each bent by itself, so the line follows the real curve. at[m] is where segment m starts, hot[m] how excited it is.
  LONG: 400, pts: new Float32Array(4096), at: new Int32Array(402), hot: new Float32Array(402), lx: new Float32Array(404), ly: new Float32Array(404), le: new Float32Array(404), lc: new Uint8Array(404),
  line(i, j, down, n, wells) {
    const { pts, at, hot, lx, ly, le, lc, SUB, sp } = this; let c = 0;
    const put = (px, py) => { this.bend(px, py, wells); pts[c++] = this.bx; pts[c++] = this.by; return this.bq * 0.07; };
    for (let m = 0; m < n + 3; m++) { // the points themselves, and one more at each end for the curve
      if (down) this.node(i, j + m - 1); else this.node(i + m - 1, j);
      const x = lx[m] = this.px, y = ly[m] = this.py; le[m] = this.pe; lc[m] = 0;
      for (const w of wells) if (wdx(x - w[0]) ** 2 + wdy(y - w[1]) ** 2 < (w[4] + sp) ** 2) { lc[m] = 1; break; }
    }
    for (let m = 0; m < n; m++) {
      const k = m + 1; at[m] = c / 2; hot[m] = Math.max(le[k], le[k + 1]);
      if (!lc[k] && !lc[k + 1]) { pts[c++] = lx[k]; pts[c++] = ly[k]; continue; }
      let q = put(lx[k], ly[k]);
      for (let i = 1; i < SUB; i++) { // the springs' own ripple, smoothly between the points (Catmull-Rom)
        const t = i / SUB, t2 = t * t, t3 = t2 * t, A = (-t3 + 2 * t2 - t) / 2, B = (3 * t3 - 5 * t2 + 2) / 2, C = (-3 * t3 + 4 * t2 + t) / 2, D = (t3 - t2) / 2;
        q = Math.max(q, put(A * lx[k - 1] + B * lx[k] + C * lx[k + 1] + D * lx[k + 2], A * ly[k - 1] + B * ly[k] + C * ly[k + 1] + D * ly[k + 2]));
      }
      hot[m] += q;
    }
    at[n] = c / 2; put(lx[n + 1], ly[n + 1]);
  },
  // Wells pull lines into view from outside it. This is the part of the flat sheet that covers the view once it is bent: each side
  // moves out until even the strongest pull (level with a well) no longer brings it inside.
  reach(vr, wells) {
    const sp = this.sp, o = { x0: vr.x0, y0: vr.y0, x1: vr.x1, y1: vr.y1 };
    for (let s = 0; s < 4; s++) {
      const key = ['x0', 'x1', 'y0', 'y1'][s], dir = s % 2 ? 1 : -1, edge = vr[key];
      for (const w of wells) for (let i = 0; i < 40; i++) {
        if (s < 2) this.bend(o[key], w[1], wells); else this.bend(w[0], o[key], wells);
        if (((s < 2 ? this.bx : this.by) - edge) * dir >= 0) break;
        o[key] += dir * sp;
      }
      if (o[key] !== edge) o[key] += dir * sp; // two wells together pull a little more in between
    }
    return o;
  },
  draw(ctx, view, tint) {
    const { sp, pts, at, hot } = this, lw = 1.15 * R.rs / cam.zoom, wells = Mass.wells([]);
    if (World.wrap) for (const w of wells) w[4] = Math.min(w[4], H / 2); // or it would reach its own copy
    const vr = this.reach(view, wells), i0 = Math.floor(vr.x0 / sp), j0 = Math.floor(vr.y0 / sp);
    const i1 = Math.min(i0 + this.LONG, Math.ceil(vr.x1 / sp)), j1 = Math.min(j0 + this.LONG, Math.ceil(vr.y1 / sp));
    const minor = new Path2D(), major = new Path2D(), glow = [];
    const trace = (i, j, down, n, path) => {
      this.line(i, j, down, n, wells); const last = at[n];
      // a smooth curve through the points (midpoint quadratics)
      path.moveTo(pts[0], pts[1]);
      for (let m = 1; m < last; m++) { const x = pts[2 * m], y = pts[2 * m + 1]; path.quadraticCurveTo(x, y, (x + pts[2 * m + 2]) / 2, (y + pts[2 * m + 3]) / 2); }
      path.lineTo(pts[2 * last], pts[2 * last + 1]);
      // excited parts glow. Ten steps of brightness, and the heat runs on evenly from segment to segment, so no step shows
      for (let m = 0, was = -1; m < n; m++) {
        const e = hot[m], a = m ? (hot[m - 1] + e) / 2 : e, z = m < n - 1 ? (hot[m + 1] + e) / 2 : e, q0 = at[m], len = at[m + 1] - q0;
        for (let q = q0; q < at[m + 1]; q++) {
          const h = a + (z - a) * (q - q0 + 0.5) / len, X = pts[2 * q], Y = pts[2 * q + 1], b = h < 2 || X < view.x0 || X > view.x1 || Y < view.y0 || Y > view.y1 ? -1 : Math.min(9, Math.floor((Math.log2(h) - 1) * 1.25));
          if (b >= 0) { const g = glow[b] || (glow[b] = new Path2D()); if (b !== was) g.moveTo(X, Y); g.lineTo(pts[2 * q + 2], pts[2 * q + 3]); }
          was = b;
        }
      }
    };
    const fifth = (k, n) => (World.wrap ? ((k % n) + n) % n : k) % 5 === 0;
    for (let j = j0; j <= j1; j++) trace(i0, j, false, i1 - i0, fifth(j, this.ny) ? major : minor);
    for (let i = i0; i <= i1; i++) trace(i, j0, true, j1 - j0, fifth(i, this.nx) ? major : minor);
    const base = tint || Theme.c.grid, calm = 1 - 0.6 * (typeof Calm !== 'undefined' ? Calm.k : 0);
    ctx.lineWidth = lw; ctx.strokeStyle = rgba(base, 0.45 * calm); ctx.stroke(minor);
    ctx.lineWidth = lw * 1.6; ctx.strokeStyle = rgba(base, 0.765 * calm); ctx.stroke(major);
    const prev = ctx.globalCompositeOperation; ctx.globalCompositeOperation = 'lighter';
    const cap = ctx.lineCap; ctx.lineCap = 'butt'; // round ends would lie over each other as dots
    glow.forEach((g, b) => { ctx.strokeStyle = rgba(Theme.c.hot, [0.03, 0.07, 0.11, 0.16, 0.22, 0.29, 0.38, 0.49, 0.64, 0.85][b]); ctx.lineWidth = lw * (1.1 + b * 0.13); ctx.stroke(g); }); ctx.lineCap = cap;
    ctx.globalCompositeOperation = prev;
  },
  // Gravitational waves as a landscape: crests are light, valleys dark. One light falls in from the top left (light), a weaker one from
  // the other side (shade), so that the slopes can be told apart. One pixel for every CELL units, drawn large and smooth
  CELL: 28, tops: null, dips: null,
  swell(ctx, vr, light, shade, calm) {
    if (Settings.gridWarp === false || !Gravity.waves.length) return;
    const C = this.CELL, i0 = Math.floor(vr.x0 / C), j0 = Math.floor(vr.y0 / C), w = Math.ceil(vr.x1 / C) - i0 + 1, h = Math.ceil(vr.y1 / C) - j0 + 1, row = w + 2, z = new Float32Array(row * (h + 2)); let top = 0; // the same places every time, or it would flicker as the camera moves
    for (let j = 0, k = 0; j < h + 2; j++) for (let i = 0; i < row; i++, k++) { z[k] = Gravity.height((i0 + i - 1) * C, (j0 + j - 1) * C); top = Math.max(top, Math.abs(z[k])); }
    if (top < 0.02) return;
    this.tops ||= makeCanvas(1, 1); this.dips ||= makeCanvas(1, 1); const A = new ImageData(w, h), B = new ImageData(w, h);
    for (let j = 0, q = 0; j < h; j++) for (let i = 0; i < w; i++, q += 4) {
      const k = (j + 1) * row + i + 1, slope = clamp((z[k + 1] - z[k - 1] + z[k + row] - z[k - row]) * 1.6, -1, 1), b = z[k] + 0.25 * slope, m = 0.5 + 0.5 * slope;
      for (let n = 0; n < 3; n++) A.data[q + n] = lerp(shade[n], light[n], m);
      if (b > 0) A.data[q + 3] = 255 * 0.34 * Math.min(b, 1) ** 1.7 * calm; else B.data[q + 3] = 255 * 0.7 * Math.min(1, -b) * calm;
    }
    const prev = ctx.globalCompositeOperation, put = (cv, im, op) => { if (cv.width !== w || cv.height !== h) { cv.width = w; cv.height = h; } cv.getContext('2d').putImageData(im, 0, 0); ctx.globalCompositeOperation = op; ctx.drawImage(cv, (i0 - 0.5) * C, (j0 - 0.5) * C, w * C, h * C); };
    put(this.dips, B, 'source-over'); put(this.tops, A, 'lighter'); ctx.globalCompositeOperation = prev;
  },
};
