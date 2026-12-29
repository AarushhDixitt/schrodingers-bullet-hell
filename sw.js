// Offline copy of the game, for the installed app.
// Pages are fetched fresh whenever there is a connection (so an update on GitHub shows up on the next launch);
// the saved copy is only used when there is no connection. Images and icons come from the saved copy first.
const CACHE = 'qcat-v6.0zg';
const CORE = ['./', './v6/', './manifest.webmanifest', './favicon.svg', './icons/icon-192.png', './icons/icon-512.png', './icons/apple-touch-icon.png', './assets/fonts/qtext-bold.woff2', './assets/fonts/qtext-italic.woff2', './assets/fonts/qtext-regular.woff2', './assets/fonts/martian-mono.woff2', './assets/fonts/qmath.woff2', './assets/fonts/hand.woff2', './assets/live/art-2x.js', './assets/live/art.js', './assets/live/mask.js', './assets/live/sprites.js'];
// v5 is finished, so a device that already has a copy keeps it (for apps installed as v5); nobody else downloads it
const keepV5 = c => caches.match('./v5/', { ignoreSearch: true }).then(r => r && c.put('./v5/', r)).catch(() => {});
// with no connection: the page itself, then the same page without index.html, then the latest game
const saved = req => caches.match(req, { ignoreSearch: true }).then(r => r || caches.match(new URL(req.url).pathname.replace(/index\.html$/, ''))).then(r => r || caches.match('./v6/'));
self.addEventListener('install', e => { e.waitUntil(caches.open(CACHE).then(c => c.addAll(CORE).then(() => keepV5(c))).then(() => self.skipWaiting())); });
self.addEventListener('activate', e => { e.waitUntil(caches.keys().then(ks => Promise.all(ks.filter(k => k.startsWith('qcat-') && k !== CACHE).map(k => caches.delete(k)))).then(() => self.clients.claim())); });
self.addEventListener('fetch', e => {
  const req = e.request; if (req.method !== 'GET' || new URL(req.url).origin !== location.origin || req.headers.has('range')) return; // music streams in pieces, straight from the site
  if (req.url.startsWith(new URL('./SBH_TachyonEdition/', location).href)) return; // Tachyon Edition in the browser looks after its own files; a copy kept here would go stale
  const page = req.mode === 'navigate' || (req.headers.get('accept') || '').includes('text/html');
  if (page) {
    e.respondWith(fetch(req).then(res => { if (res.ok) { const copy = res.clone(); caches.open(CACHE).then(c => c.put(req, copy)); } return res; })
      .catch(() => saved(req)));
  } else {
    e.respondWith(caches.match(req).then(r => r || fetch(req).then(res => { if (res.ok) { const copy = res.clone(); caches.open(CACHE).then(c => c.put(req, copy)); } return res; })));
  }
});
