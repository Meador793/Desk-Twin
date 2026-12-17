const { app, BrowserWindow, session, systemPreferences, shell } = require('electron');
const path = require('path');
const dgram = require('dgram');

const PLUGIN_PORT = 47800; // DeskTwin Link plugins report here
let win = null;

// The console page needs the audio interface (getUserMedia) and Pro Tools' Mackie Control port (Web MIDI + SysEx).
const ALLOWED = new Set(['media', 'midi', 'midiSysex']);

app.whenReady().then(async () => {
  session.defaultSession.setPermissionRequestHandler((_wc, perm, cb) => cb(ALLOWED.has(perm)));
  session.defaultSession.setPermissionCheckHandler((_wc, perm) => ALLOWED.has(perm));
  if (process.platform === 'darwin') await systemPreferences.askForMediaAccess('microphone');

  win = new BrowserWindow({
    width: 1440,
    height: 960,
    backgroundColor: '#16171a',
    title: 'DeskTwin',
    webPreferences: { contextIsolation: true, sandbox: true, preload: path.join(__dirname, 'preload.js') }
  });
  win.webContents.setWindowOpenHandler(({ url }) => {
    if (url.startsWith('https://')) shell.openExternal(url);
    return { action: 'deny' };
  });
  win.loadFile(path.join(__dirname, 'app', 'index.html'));

  // Receive level + track name from DeskTwin Link plugin instances on this computer only.
  const sock = dgram.createSocket('udp4');
  sock.on('message', (buf, from) => {
    if (buf.length > 2048) return;
    let d; try { d = JSON.parse(buf.toString('utf8')); } catch { return; }
    if (!d || typeof d.id !== 'string') return;
    sock.send('ok', from.port, from.address);
    win?.webContents.send('desktwin:plugin', d);
  });
  sock.on('error', e => console.error('DeskTwin Link listener:', e.message));
  sock.bind(PLUGIN_PORT, '127.0.0.1');
});

app.on('window-all-closed', () => app.quit());
