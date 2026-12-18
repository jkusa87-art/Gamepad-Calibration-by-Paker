const C='gcp-v12',F=['./','index.html','paker-ads.js','paker-theme.js','i18n.js','manifest.webmanifest','assets/icon.svg','assets/icon.png','assets/icon-anim.webp'];
self.addEventListener('install',e=>e.waitUntil(caches.open(C).then(c=>c.addAll(F))));
self.addEventListener('activate',e=>e.waitUntil(caches.keys().then(k=>Promise.all(k.filter(x=>x!==C).map(x=>caches.delete(x))))));
self.addEventListener('fetch',e=>e.respondWith(fetch(e.request).catch(()=>caches.match(e.request))));
