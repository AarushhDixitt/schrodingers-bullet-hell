// The end of sound.js, the worker that makes the sound (src/web/orders.h tells how the parts belong together).
// The speaker says how much it has played. This keeps `ahead` more than that on the way: enough to bridge a short hold-up,
// and little enough that a shot is heard when it is seen.
{
  const PIECE = 512; let ahead = 2048, sent = 0, played = 0, speaker = null, awake = false, resting = false; const early = [];
  const heard = o => {
    const [what, a, n, text, bytes] = o, t = stringToNewUTF8(text), b = bytes ? _malloc(bytes.length) : 0; if (b) HEAPU8.set(bytes, b);
    _order(what, a, n, t, b, bytes ? bytes.length : 0); _free(t); if (b) _free(b);
  };
  const fill = () => {
    if (!awake || !speaker) return;
    while (sent - played < ahead) { const at = _block(PIECE) >> 2, piece = HEAPF32.slice(at, at + PIECE * 2); speaker.postMessage(piece, [piece.buffer]); sent += PIECE; }
    if (!resting) { resting = true; setTimeout(() => { resting = false; if (_spareTime()) fill(); }, 0); } // a job (an mp3 to read) only when the speaker has enough
  };
  onmessage = e => {
    if (e.data.speaker) { speaker = e.data.speaker; speaker.onmessage = m => { played = m.data.played; if (m.data.gaps) ahead = Math.min(6144, ahead + 512); fill(); }; fill(); return; }
    if (awake) e.data.forEach(heard); else early.push(...e.data);
  };
  Module["onRuntimeInitialized"] = () => { _ready(); awake = true; early.forEach(heard); early.length = 0; fill(); };
}
