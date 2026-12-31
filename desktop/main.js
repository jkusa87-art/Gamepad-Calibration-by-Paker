'use strict';
const { app, BrowserWindow, shell, session, dialog, ipcMain } = require('electron');
require('./menu-pol.js'); // Wklej pod prawym przyciskiem
const path = require('path');
const fs = require('fs');
const { spawn, execFile } = require('child_process');
const padCfg = require('./pad-cfg.js');
const { pathToFileURL } = require('url');
const PAGE = pathToFileURL(path.join(__dirname, 'index.html')).href;
let win = null;
const trusted = url => typeof url==='string' && url.split('#')[0]===PAGE;
function external(url) {try {const u=new URL(url);if(u.protocol==='https:'&&!u.username&&!u.password)shell.openExternal(u.href).catch(()=>{})}catch{}}
function setupHid() {
  const ses = session.defaultSession;
  const permitted = (wc, permission) => !!win && !win.isDestroyed() && wc===win.webContents && trusted(wc.getURL()) && permission==='hid';
  ses.setPermissionCheckHandler(permitted);
  ses.setPermissionRequestHandler((wc,permission,cb)=>cb(permitted(wc,permission)));
  // Use Electron's per-WebContents grants from explicit requestDevice selection; no vendor-wide permission.
  ses.on('select-hid-device', (event, details, callback) => {
    event.preventDefault();
    if(!win||win.isDestroyed()||!trusted(win.webContents.getURL())||(details.frame&&details.frame!==win.webContents.mainFrame))return callback('');
    const devices = details.deviceList.filter(d => d.vendorId===0x054c && [0x05c4,0x09cc,0x0ce6].includes(d.productId));
    if(devices.length!==1){
      if(devices.length>1)dialog.showMessageBox(win,{type:'info',message:'Podłącz tylko jeden kontroler Sony / Connect only one Sony controller.'}).catch(()=>{});
      return callback('');
    }
    const current=win;
    dialog.showMessageBox(current,{type:'question',message:'Zezwolić na dostęp do kontrolera? / Allow controller access?',detail:devices[0].name||'DualShock / DualSense',buttons:['Cancel / Anuluj','Allow / Zezwól'],defaultId:0,cancelId:0})
      .then(r=>callback(r.response===1&&win===current&&!current.isDestroyed()&&trusted(current.webContents.getURL())?devices[0].deviceId:'')).catch(()=>callback(''));
  });
}
// ───── pad w Windowsie: PakerPad.exe działa osobno, w tle; tu tylko ustawienia i pytania o stan ─────
const padExe = () => path.join(app.isPackaged ? path.dirname(process.execPath) : __dirname, 'PakerPad.exe');
const padIni = () => path.join(app.getPath('appData'), 'Gamepad Calibration by Paker', 'pad.ini');
const padReady = () => process.platform === 'win32' && fs.existsSync(padExe());
const padLoad = () => { try { return padCfg.fromIni(fs.readFileSync(padIni())); } catch { return padCfg.clean({}); } };
const padRun = (args, timeout = 15000) => new Promise(ok => execFile(padExe(), args, { timeout, windowsHide: true }, (e, out) => ok({ code: e ? (typeof e.code === 'number' ? e.code : -1) : 0, out: String(out || '') })));
const padJson = async (arg, none) => { try { return JSON.parse((await padRun([arg])).out); } catch { return none; } };
function padStart() { try { const p = spawn(padExe(), ['--agent'], { detached: true, stdio: 'ignore' }); p.on('error', () => {}); p.unref(); } catch { /* okno pokaże, że nie działa */ } }
const PAD = {
  load: async () => ({ cfg: padLoad(), status: await padJson('--status', null) }),
  status: () => padJson('--status', null),
  save: async v => {
    const cfg = padCfg.clean(v), f = padIni(); fs.mkdirSync(path.dirname(f), { recursive: true }); fs.writeFileSync(f + '.tmp', padCfg.toIni(cfg)); fs.renameSync(f + '.tmp', f);
    const auto = await padRun(['--autostart', cfg.enabled && cfg.autostart ? '1' : '0']);
    if (cfg.enabled) padStart(); else await padRun(['--quit']);
    return { cfg, ok: auto.code === 0 };
  },
  wakeList: () => padJson('--wake-list', []),
  wakeSet: async v => (await padRun(['--wake-set', v && v.on === true ? '1' : '0', String(v && v.name).slice(0, 300)], 90000)).code
};
ipcMain.handle('pad', (e, op, data) => {
  if (!win || win.isDestroyed() || e.sender !== win.webContents || e.senderFrame !== win.webContents.mainFrame || !trusted(win.webContents.getURL())) throw new Error('denied');
  if (!padReady() || !Object.hasOwn(PAD, op)) return null;
  return PAD[op](data);
});
function createWindow() {
  win = new BrowserWindow({
    width: 1100, height: 860, minWidth: 700, minHeight: 600, backgroundColor: '#f7f5f2',
    title: 'Gamepad Calibration by Paker', icon: path.join(__dirname, 'icon.png'), autoHideMenuBar: true,
    webPreferences: { preload: path.join(__dirname, 'preload.js'), contextIsolation: true, nodeIntegration: false, sandbox: true }
  });
  win.removeMenu();
  setupHid();
  win.loadFile(path.join(__dirname, 'index.html')).catch(()=>{});
  win.webContents.setWindowOpenHandler(({ url }) => { if(trusted(win.webContents.getURL()))external(url);return { action: 'deny' }; });
  win.webContents.on('will-navigate', (e, url) => { if (!trusted(url)) { e.preventDefault(); external(url); } });
  win.webContents.on('will-redirect',(e,url,_inPlace,isMainFrame)=>{if(isMainFrame&&!trusted(url))e.preventDefault()});
  win.on('closed', () => { win = null; });
}
const lock = app.requestSingleInstanceLock();
if (!lock) app.quit();
else {
  app.on('second-instance', () => { if (win) { if (win.isMinimized()) win.restore(); win.focus(); } });
  app.whenReady().then(() => { createWindow(); if (padReady()) { const c = padLoad(); if (c.enabled) { padRun(['--autostart', c.autostart ? '1' : '0']); padStart(); } } });
  app.on('window-all-closed', () => app.quit());
}
