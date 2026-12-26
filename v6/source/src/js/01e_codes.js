// ---------- save codes ----------
// QCAT5- and then hexadecimal digits: the save, packed small, scrambled and sealed, so it can't be read or edited by hand. Both
// editions read and write the same codes, so every step uses only bytes and whole 32-bit numbers.
//   text      UTF-8 bytes of the save's JSON
//   packed    1 byte version (1), 4 bytes length of the text (low byte first), then the text as pieces:
//             a byte n < 128: n + 1 bytes follow as they are; n >= 128: repeat (n - 128) + 4 bytes from d back, d is the next 2 bytes (low first)
//   seal      8 bytes worked out from every packed byte. One changed digit and it no longer fits
//   scramble  packed, each byte xor the next one of a row of numbers that starts from the seal
//   code      seal, then the scrambled bytes, two digits each
const Codes = {
  KEY: [0x51C47B0B, 0xA11E0DEA, 0x1935D1CE, 0x0B0C5CA7], MAX: 1 << 23,
  mix(h) { h ^= h >>> 16; h = Math.imul(h, 0x85EBCA6B); h ^= h >>> 13; h = Math.imul(h, 0xC2B2AE35); return (h ^ h >>> 16) >>> 0; },
  seal(b) {
    const K = this.KEY; let p = K[0] | 0, q = K[1] | 0;
    for (let i = 0; i < b.length; i++) { p = Math.imul(p ^ b[i], 0x01000193); q = Math.imul((q << 5 | q >>> 27) + b[i] | 0, 0x9E3779B1); }
    p = this.mix(p ^ b.length ^ q); q = this.mix(q ^ K[2] ^ p); return [p, q];
  },
  // changes b in place; doing it twice gives back what was there
  scramble(b, [p, q]) {
    let x = (p ^ this.KEY[2]) >>> 0, y = (q ^ this.KEY[3]) >>> 0 || 1;
    for (let i = 0; i < b.length; i++) {
      if (!(i & 3)) { y ^= y << 13; y ^= y >>> 17; y ^= y << 5; x = Math.imul(x, 0x0019660D) + 0x3C6EF35F | 0; }
      b[i] ^= (x ^ y) >>> 8 * (i & 3) & 255;
    }
  },
  squeeze(a) {
    const n = a.length, out = [1, n & 255, n >>> 8 & 255, n >>> 16 & 255, n >>> 24], last = new Int32Array(65536).fill(-1), prev = new Int32Array(n);
    let i = 0, from = 0;
    const at = k => (Math.imul(a[k] | a[k + 1] << 8 | a[k + 2] << 16 | a[k + 3] << 24, 0x9E3779B1) >>> 16);
    const note = k => { if (k + 4 <= n) { const h = at(k); prev[k] = last[h]; last[h] = k; } };
    const plain = to => { while (from < to) { const m = Math.min(128, to - from); out.push(m - 1); for (let k = 0; k < m; k++) out.push(a[from + k]); from += m; } };
    while (i < n) {
      let len = 0, dist = 0;
      if (i + 4 <= n) for (let j = last[at(i)], tries = 64; j >= 0 && i - j < 65536 && tries--; j = prev[j]) { // the longest repeat among the last 64 places that look alike
        let m = 0; while (m < 131 && i + m < n && a[j + m] === a[i + m]) m++;
        if (m > len) { len = m; dist = i - j; }
      }
      if (len < 4) { note(i++); continue; }
      plain(i); out.push(124 + len, dist & 255, dist >>> 8); for (let k = 0; k < len; k++) note(i + k); i += len; from = i;
    }
    plain(n); return Uint8Array.from(out);
  },
  stretch(b) {
    const bad = () => { throw new Error('bad code'); }; if (b.length < 5 || b[0] !== 1) bad();
    const n = (b[1] | b[2] << 8 | b[3] << 16 | b[4] << 24) >>> 0; if (n > this.MAX) bad();
    const out = new Uint8Array(n); let i = 5, o = 0;
    while (i < b.length) {
      const c = b[i++];
      if (c < 128) { if (i + c + 1 > b.length || o + c + 1 > n) bad(); for (let k = 0; k <= c; k++) out[o++] = b[i++]; continue; }
      const m = c - 124, d = b[i] | b[i + 1] << 8; i += 2; if (i > b.length || !d || d > o || o + m > n) bad();
      for (let k = 0; k < m; k++, o++) out[o] = out[o - d];
    }
    if (o !== n) bad(); return out;
  },
  pack(text) {
    const b = this.squeeze(new TextEncoder().encode(text)), s = this.seal(b); this.scramble(b, s);
    let hex = 'QCAT5-'; for (const w of s) hex += w.toString(16).padStart(8, '0'); for (const c of b) hex += (c < 16 ? '0' : '') + c.toString(16);
    return hex.toUpperCase();
  },
  // the text in a code, or an error if anything about it is wrong
  unpack(code) {
    const h = String(code).replace(/\s+/g, '').toUpperCase().slice(6); if (!/^[0-9A-F]+$/.test(h) || h.length & 1 || h.length < 26) throw new Error('bad code');
    const s = [parseInt(h.slice(0, 8), 16), parseInt(h.slice(8, 16), 16)], b = new Uint8Array(h.length / 2 - 8);
    for (let i = 0; i < b.length; i++) b[i] = parseInt(h.substr(16 + 2 * i, 2), 16);
    this.scramble(b, s); const t = this.seal(b); if (t[0] !== s[0] || t[1] !== s[1]) throw new Error('bad code');
    return new TextDecoder('utf-8', { fatal: true, ignoreBOM: true }).decode(this.stretch(b));
  },
};
