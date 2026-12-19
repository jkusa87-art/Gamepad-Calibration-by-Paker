const PREFIX='gcp-',C=PREFIX+'v13',F=['./','index.html','calibration.js','paker-ads.js','paker-theme.js','i18n.js','manifest.webmanifest','assets/icon.svg','assets/icon.png','assets/icon-anim.webp'];
self.addEventListener('install',e=>e.waitUntil(caches.open(C).then(c=>c.addAll(F))));
self.addEventListener('activate',e=>e.waitUntil(caches.keys().then(keys=>Promise.all(keys.filter(k=>k.startsWith(PREFIX)&&k!==C).map(k=>caches.delete(k))))));
self.addEventListener('fetch',e=>{
 const r=e.request,u=new URL(r.url),scope=new URL(self.registration.scope);
 if(r.method!=='GET'||u.origin!==scope.origin||!u.pathname.startsWith(scope.pathname))return;
 const known=F.some(f=>new URL(f,scope).pathname===u.pathname);
 if(!known&&r.mode!=='navigate')return;
 e.respondWith(fetch(r).catch(async()=>{const cache=await caches.open(C);return (await cache.match(r,{ignoreSearch:true}))||(r.mode==='navigate'?await cache.match(new URL('index.html',scope)):null)||Response.error()}));
});
