'use strict';
const { contextBridge, ipcRenderer } = require('electron');
contextBridge.exposeInMainWorld('pakerPad', { call: (op, data) => ipcRenderer.invoke('pad', op, data) });
