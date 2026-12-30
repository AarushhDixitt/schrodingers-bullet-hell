// Keeps a copy of the game in the browser, so that it starts without a connection and doesn't load 12 MB again each time.
// The page itself is fetched fresh whenever there is a connection: that is how a new version arrives. Its files carry the
// build's name ("game.wasm?1a2b3c4d"), so the saved ones are right for as long as that name stays the same.
const NAME = "tachyon-e3baeb23", FILES = ["game.js", "game.wasm", "sound.js", "sound.wasm", "speaker.js"].map(f => f + "?e3baeb23");
addEventListener("install", e => e.waitUntil(caches.open(NAME).then(c => c.addAll([new Request("./", {cache: "reload"}), "app.webmanifest", ...FILES])).then(() => skipWaiting())));
addEventListener("activate", e => e.waitUntil(caches.keys().then(all => Promise.all(all.filter(n => n.startsWith("tachyon-") && n !== NAME).map(n => caches.delete(n)))).then(() => clients.claim())));
addEventListener("fetch", e => {
  const q = e.request; if (q.method !== "GET" || new URL(q.url).origin !== location.origin) return;
  if (q.mode === "navigate") e.respondWith(fetch(q).catch(() => caches.open(NAME).then(c => c.match("./")))); // the saved page and the saved files are always from the same build
  else e.respondWith(caches.open(NAME).then(c => c.match(q)).then(r => r || fetch(q)));
});
