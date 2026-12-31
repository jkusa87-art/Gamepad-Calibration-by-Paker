/* Wydanie dla starszych Windows: prawdziwy program na Electronie 22 (32 bity w Windows) rysuje okno i pokazuje ruch (udawanego) pada.
   Uruchamianie: cd desktop && <electron 22> ../tests/win7.cjs */
const { app, BrowserWindow } = require('electron'), assert = require('assert'), fs = require('fs'), os = require('os'), path = require('path');
app.setPath('userData', fs.mkdtempSync(path.join(os.tmpdir(), 'paker7-')));
process.on('unhandledRejection', (e) => { console.error(e); process.exit(1); });
setTimeout(() => { console.error('Za długo'); process.exit(1); }, 150000);
const wait = (ms) => new Promise((r) => setTimeout(r, ms)), errs = [];
app.on('web-contents-created', (_e, wc) => { wc.on('console-message', (e, l, m) => { if (l > 2 && !/net::|Failed to load resource/.test(m)) errs.push(m); }); wc.on('preload-error', (e, p, x) => errs.push('preload: ' + x)); });
require('../desktop/main.js');
(async () => {
  assert.equal(parseInt(process.versions.electron, 10), 22); if (process.platform === 'win32') assert.equal(process.arch, 'ia32');
  await app.whenReady(); let w; for (let i = 0; i < 60 && !((w = BrowserWindow.getAllWindows()[0]) && !w.webContents.isLoading()); i++) await wait(300); await wait(1500);
  const js = (c) => w.webContents.executeJavaScript(c, true), until = async (c, what, n = 80) => { for (let i = 0; i < n; i++) { if (await js(c)) return; await wait(500); } throw new Error(what); };
  assert.equal(await js("document.querySelectorAll('#tabs [role=tab]').length > 3 && document.querySelector('#lang').options.length >= 14"), true);
  assert.equal(await js("typeof navigator.hid"), 'object', 'WebHID');
  await js(`(() => { const pad = { index: 0, id: 'Pad testowy (Vendor: 045e Product: 028e)', mapping: 'standard', connected: true, timestamp: 1, axes: [0.5, 0, 0, 0], buttons: Array.from({ length: 17 }, (_, i) => ({ pressed: i === 6, touched: i === 6, value: i === 6 ? 0.75 : 0 })) };
    Object.defineProperty(navigator, 'getGamepads', { value: () => { pad.timestamp = performance.now(); return [pad, null, null, null]; } }); const e = new Event('gamepadconnected'); e.gamepad = pad; window.dispatchEvent(e); })()`);
  await until("document.querySelector('#vLT').textContent.replace(',', '.').startsWith('0.75')", 'okno nie pokazuje wciśniętego triggera', 20);
  assert.equal(await js("typeof pakerPad.call"), 'function');
  if (process.platform === 'win32' && fs.existsSync(path.join(__dirname, '../desktop/PakerPad.exe'))) {  // ustawienia → program w tle → stan
    await until("!document.querySelector('#dkApp').hidden", 'zakładka pada', 20);
    const save = (on) => js(`pakerPad.call('save', { ...DK.cfg, enabled: ${on}, autostart: false, mouse: true, txt: dkTexts() }).then((r) => r.ok)`), agent = () => js("pakerPad.call('status').then((s) => s.agent)");
    assert.equal(await save(true), true); await wait(3000); assert.equal(await agent(), true, 'pad w tle'); assert.equal(await save(false), true); await wait(1500); assert.equal(await agent(), false, 'pad wyłączony');
  } else assert.equal(await js("pakerPad.call('load')"), null);
  if (process.env.OBRAZ) fs.writeFileSync(process.env.OBRAZ, (await w.webContents.capturePage()).toPNG());
  assert.deepEqual(errs, []); console.log('Wydanie dla starszych Windows: OK'); app.exit(0);
})().catch((e) => { console.error(e, errs); process.exit(1); });
