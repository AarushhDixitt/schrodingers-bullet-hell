// What the browser calls when the loudspeakers need sound: it plays the pieces that the worker made (tools/web/worker.js).
// This runs on the browser's own sound thread, so nothing in the game can hold it up.
registerProcessor("speaker", class extends AudioWorkletProcessor {
  constructor(options) {
    super(); this.pieces = []; this.at = 0; this.played = 0; this.told = 0; this.gaps = 0; this.gain = 0; this.waiting = true; this.last = [0, 0];
    this.step = options.processorOptions.rate / sampleRate; // 1, unless the device insists on another rate
    this.port.onmessage = e => { this.worker = e.data.worker; this.worker.onmessage = m => this.pieces.push(m.data); };
  }
  process(_, outputs) {
    const [left, right] = outputs[0]; let have = -this.at; for (const p of this.pieces) have += p.length / 2;
    if (this.waiting && have > 1024) this.waiting = false; // after a gap, first a little in store
    for (let i = 0; i < left.length; i++) {
      let piece = this.pieces[0];
      if (!this.waiting && piece) {
        const k = Math.floor(this.at), u = this.at - k, more = k + 1 < piece.length / 2 ? piece : this.pieces[1] || piece, m = more === piece ? Math.min(k + 1, piece.length / 2 - 1) : 0;
        this.last[0] = piece[k * 2] * (1 - u) + more[m * 2] * u; this.last[1] = piece[k * 2 + 1] * (1 - u) + more[m * 2 + 1] * u;
        this.at += this.step; this.played += this.step; if (this.at >= piece.length / 2) { this.at -= piece.length / 2; this.pieces.shift(); }
        this.gain = Math.min(1, this.gain + 0.004);
      } else { if (!this.waiting) { this.waiting = true; this.gaps++; } this.gain *= 0.98; } // nothing there: fade out softly instead of a crack
      left[i] = this.last[0] * this.gain; right[i] = this.last[1] * this.gain;
    }
    if (this.worker && (this.played - this.told >= 256 || this.waiting)) { this.worker.postMessage({played: this.played, gaps: this.gaps}); this.told = this.played; this.all = (this.all || 0) + this.gaps; this.gaps = 0; }
    return true;
  }
});
