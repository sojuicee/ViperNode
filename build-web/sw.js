// build_web.py replaces the token with a hash of the compiled app files.
const PREFIX = "vipernode:" + self.registration.scope + ":";
const CACHE = PREFIX + "1.4.1-0deb482dc605fe8e";
const FILES = [
  "./",
  "./index.html",
  "./styles.css",
  "./app.mjs",
  "./engine-client.mjs",
  "./engine.mjs",
  "./engine.wasm",
  "./preferences.mjs",
  "./sound.mjs",
  "./install.mjs",
  "./manifest.webmanifest",
  "./favicon.ico",
  "./icon-192.png",
  "./icon-512.png",
  "./CREDITS.md",
  "./downloads.json"
];
self.addEventListener("install", event => event.waitUntil(caches.open(CACHE).then(cache => cache.addAll(FILES))));
self.addEventListener("activate", event => event.waitUntil((async () => {
  for (const key of await caches.keys())
    if (key.startsWith(PREFIX) && key !== CACHE)
      await caches.delete(key);
  await self.clients.claim();
})()));
self.addEventListener("fetch", event => {
  const url = new URL(event.request.url);
  if (event.request.method !== "GET" || url.origin !== self.location.origin)
    return;
  if (url.pathname.includes("/downloads/"))
    return; // Large native packages are not cached.
  const appFiles = FILES.map(file => new URL(file, self.registration.scope).href);
  if (event.request.mode === "navigate" && (url.pathname === new URL(self.registration.scope).pathname || url.pathname === new URL("index.html", self.registration.scope).pathname)) {
    event.respondWith(caches.open(CACHE).then(cache => cache.match(new URL("./index.html", self.registration.scope).href)).then(hit => hit || fetch(event.request)));
    return;
  }
  if (appFiles.includes(url.href))
    event.respondWith(caches.open(CACHE).then(cache => cache.match(event.request)).then(hit => hit || fetch(event.request)));
});
