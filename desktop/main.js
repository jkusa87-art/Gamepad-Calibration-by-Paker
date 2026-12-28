'use strict';
const { app, BrowserWindow, shell, session, dialog } = require('electron');
require('./menu-pol.js'); // Wklej pod prawym przyciskiem
const path = require('path');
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
function createWindow() {
  win = new BrowserWindow({
    width: 1100, height: 860, minWidth: 700, minHeight: 600, backgroundColor: '#f7f5f2',
    title: 'Gamepad Calibration by Paker', icon: path.join(__dirname, 'icon.png'), autoHideMenuBar: true,
    webPreferences: { contextIsolation: true, nodeIntegration: false, sandbox: true }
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
  app.whenReady().then(createWindow);
  app.on('window-all-closed', () => app.quit());
}
