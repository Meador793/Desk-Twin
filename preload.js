const { contextBridge, ipcRenderer } = require('electron');

// Lets the page receive DeskTwin Link plugin messages; nothing else from Node is exposed.
contextBridge.exposeInMainWorld('desktwin', {
  onPlugin: cb => ipcRenderer.on('desktwin:plugin', (_e, d) => cb(d)),
  setMixer: json => ipcRenderer.send('desktwin:mixer', json)
});
