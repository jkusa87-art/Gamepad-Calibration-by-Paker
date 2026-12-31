'use strict';
/* Ustawienia pada w Windowsie: sprawdzenie wartości i plik pad.ini, który czyta PakerPad.exe. Bez Electrona, żeby dało się to testować. */
const NUM = { speed: [5, 1, 10], scroll: [5, 1, 10], cMouse: [0, 0, 0x1ffff], cMenu: [0, 0, 0x1ffff], cUp: [0, 0, 0x1ffff], cDown: [0, 0, 0x1ffff] };
const BOOL = { enabled: false, autostart: false, mouse: false, pause: true };
const TXT = ['up', 'down', 'mute', 'mouse', 'tasks', 'desktop', 'keyboard', 'on', 'off', 'exit', 'open'];
const KINDS = ['XI', 'DS4', 'DS5'], CAL = ['cx', 'cy', 'minx', 'maxx', 'miny', 'maxy', 'dz'];
const bits = (n) => { let c = 0; for (; n; n &= n - 1) c++; return c; };
function clean(v) {
  const o = {}; v = v && typeof v === 'object' ? v : {};
  for (const k in BOOL) o[k] = typeof v[k] === 'boolean' ? v[k] : BOOL[k];
  for (const k in NUM) { const [d, lo, hi] = NUM[k], n = v[k]; o[k] = Number.isInteger(n) && n >= lo && n <= hi ? n : d; }
  const seen = new Set();
  for (const k of ['cMouse', 'cMenu', 'cUp', 'cDown']) { if (bits(o[k]) < 2 || seen.has(o[k])) o[k] = 0; else seen.add(o[k]); }
  o.cal = {}; o.txt = {};
  for (const k of KINDS) { const c = v.cal && v.cal[k]; if (c && ['L', 'R'].every((s) => c[s] && CAL.every((f) => Number.isFinite(c[s][f]) && Math.abs(c[s][f]) <= 1.5))) o.cal[k] = { L: pick(c.L), R: pick(c.R) }; }
  for (const k of TXT) { const t = v.txt && v.txt[k]; if (typeof t === 'string' && t.trim()) o.txt[k] = t.replace(/[\r\n\0]+/g, ' ').trim().slice(0, 80); }
  return o;
}
const pick = (c) => Object.fromEntries(CAL.map((f) => [f, c[f]]));
function toIni(v) {
  const o = clean(v), l = ['[pad]'];
  for (const k in BOOL) l.push(k + '=' + (o[k] ? 1 : 0));
  for (const k in NUM) l.push(k + '=' + o[k]);
  for (const k in o.cal) l.push('[cal.' + k + ']', ...['L', 'R'].map((s) => s + '=' + CAL.map((f) => Math.round(o.cal[k][s][f] * 10000)).join(',')));
  l.push('[txt]', ...Object.keys(o.txt).map((k) => k + '=' + o.txt[k]));
  return Buffer.from('\ufeff' + l.join('\r\n') + '\r\n', 'utf16le');
}
function fromIni(buf) {
  const v = { cal: {}, txt: {} }; let sec = '';
  for (const line of buf.toString('utf16le').replace(/^\ufeff/, '').split(/\r?\n/)) {
    const h = /^\[(.+)\]$/.exec(line); if (h) { sec = h[1]; continue; }
    const i = line.indexOf('='); if (i < 1) continue; const k = line.slice(0, i), t = line.slice(i + 1);
    if (sec === 'pad') { if (Object.hasOwn(BOOL, k)) v[k] = t === '1'; else if (Object.hasOwn(NUM, k)) v[k] = Number(t); }
    else if (sec === 'txt') v.txt[k] = t;
    else if (/^cal\./.test(sec) && (k === 'L' || k === 'R')) { const n = t.split(',').map((x) => Number(x) / 10000), c = sec.slice(4); if (KINDS.includes(c)) (v.cal[c] = v.cal[c] || {})[k] = Object.fromEntries(CAL.map((f, j) => [f, n[j]])); }
  }
  return clean(v);
}
module.exports = { clean, toIni, fromIni };
