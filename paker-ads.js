/* Paker – wspólny baner na dole aplikacji. GPL-3.0, (C) 2026 jkusa87-art
   Użycie: <script src="paker-ads.js" data-app="ID-z-apps.json" defer></script>
   Treść: lista programów z apps.json; pole "banner" w tym pliku (jeśli jest) ją zastępuje.
   Bez śledzenia i ciasteczek: tylko pobranie listy i ikony. */
(function () {
  'use strict';
  var SRC = 'https://jkusa87-art.github.io/apps.json';
  var SITE = 'https://jkusa87-art.github.io/';
  var KEY = 'paker-ads';
  var me = (document.currentScript && document.currentScript.dataset.app) || '';
  var ua = navigator.userAgent;
  var os = /Electron/.test(ua) ? (/Windows/.test(ua) ? 'windows' : 'linux') : /; wv\)/.test(ua) ? 'android' : 'web';
  var pl = function () { return (document.documentElement.lang || 'pl').indexOf('pl') === 0; };
  var tx = function (v) { return !v ? '' : typeof v === 'string' ? v : v[pl() ? 'pl' : 'en'] || v.en || v.pl || ''; };
  var https = function (u) { return /^https:\/\//.test(u || '') ? u : ''; };

  /* kopia na start bez internetu */
  var FALLBACK = [{ title: 'Paker', text: { pl: 'Inne darmowe programy z naszej serii', en: 'More free apps from our family' }, url: SITE }];

  function items(data) {
    if (!data) return FALLBACK;
    if (Array.isArray(data.banner) && data.banner.length) return data.banner;
    var list = (data.apps || []).filter(function (a) {
      if (a.id === me) return false;
      if (os === 'windows') return !!a.asset;
      if (os === 'linux') return !!(a.downloads && a.downloads.linux);
      if (os === 'android') return !!a.android;
      return true;
    }).map(function (a) {
      return { title: a.name, text: a.tagline, icon: a.icon, url: (os === 'web' && a.web) || a.page || a.web || SITE };
    });
    return list.length ? list : FALLBACK;
  }

  var store = {
    get: function (k) { try { return JSON.parse(localStorage.getItem(k)); } catch (e) { return null; } },
    set: function (k, v) { try { localStorage.setItem(k, JSON.stringify(v)); } catch (e) {} }
  };

  var turn = (store.get(KEY + '-turn') || 0) + 1; /* jedna pozycja na uruchomienie, bez animacji */
  store.set(KEY + '-turn', turn);

  var css = document.createElement('style');
  css.textContent =
    '#paker-ad{position:fixed;left:0;right:0;bottom:0;z-index:4;height:48px;display:flex;align-items:center;justify-content:center;gap:10px;padding:0 12px;' +
    'background:var(--panel,#fff);color:var(--ink,#1d1d1f);border-top:1px solid var(--line,#e6e2dc);font-size:14px;text-decoration:none;white-space:nowrap}' +
    '#paker-ad img{width:28px;height:28px;border-radius:6px;flex:none}#paker-ad b{flex:none}' +
    '#paker-ad span{overflow:hidden;text-overflow:ellipsis;color:var(--mute,#5d5d63)}' +
    '#paker-ad em{flex:none;font-style:normal;font-weight:700;border:1.5px solid var(--brand,#f08a24);border-radius:99px;padding:2px 12px}' +
    'body{padding-bottom:48px}@media print{#paker-ad{display:none}body{padding-bottom:0}}';
  document.head.appendChild(css);

  var bar = document.createElement('a');
  bar.id = 'paker-ad';
  bar.target = '_blank';
  bar.rel = 'noopener';
  document.body.appendChild(bar);

  var current = store.get(KEY);
  function render() {
    var list = items(current), it = list[turn % list.length];
    bar.textContent = '';
    bar.href = https(it.url) || SITE;
    if (https(it.icon)) {
      var img = document.createElement('img');
      img.alt = '';
      img.onerror = function () { img.remove(); };
      img.src = it.icon;
      bar.appendChild(img);
    }
    [['b', tx(it.title)], ['span', tx(it.text)], ['em', pl() ? 'Zobacz' : 'Open']].forEach(function (p) {
      var el = document.createElement(p[0]);
      el.textContent = p[1];
      bar.appendChild(el);
    });
  }
  render();
  new MutationObserver(render).observe(document.documentElement, { attributes: true, attributeFilter: ['lang'] });
  fetch(SRC, { cache: 'no-cache' }).then(function (r) { return r.ok ? r.json() : null; }).then(function (d) {
    if (d) { current = d; store.set(KEY, d); render(); }
  }).catch(function () {});
})();
