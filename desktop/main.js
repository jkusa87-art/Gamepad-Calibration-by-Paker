'use strict';
const { app, BrowserWindow, shell, session } = require('electron');
const path = require('path');
let win = null;
function setupHid() {
  const ses = session.defaultSession;
  ses.setPermissionCheckHandler((wc, permission) => permission === 'hid');
  ses.setDevicePermissionHandler((d) => d.deviceType === 'hid' && d.device.vendorId === 0x054c);
  ses.on('select-hid-device', (event, details, callback) => {
    event.preventDefault();
    const ok = details.deviceList.find((d) => d.vendorId === 0x054c && [0x05c4, 0x09cc, 0x0ce6].includes(d.productId));
    callback(ok ? ok.deviceId : '');
  });
}
function createWindow() {
  setupHid();
  win = new BrowserWindow({
    width: 1100, height: 860, minWidth: 700, minHeight: 600, backgroundColor: '#f7f5f2',
    title: 'Gamepad Calibration by Paker', icon: path.join(__dirname, 'icon.png'), autoHideMenuBar: true,
    webPreferences: { contextIsolation: true, nodeIntegration: false, sandbox: true }
  });
  win.removeMenu();
  win.loadFile(path.join(__dirname, 'index.html'));
  win.webContents.setWindowOpenHandler(({ url }) => { if (/^https:\/\//.test(url)) shell.openExternal(url); return { action: 'deny' }; });
  win.webContents.on('will-navigate', (e, url) => { if (!url.startsWith('file:')) { e.preventDefault(); if (/^https:\/\//.test(url)) shell.openExternal(url); } });
  win.on('closed', () => { win = null; });
}
const lock = app.requestSingleInstanceLock();
if (!lock) app.quit();
else {
  app.on('second-instance', () => { if (win) { if (win.isMinimized()) win.restore(); win.focus(); } });
  app.whenReady().then(createWindow);
  app.on('window-all-closed', () => app.quit());
}
