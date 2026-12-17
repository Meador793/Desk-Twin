const { app, BrowserWindow, session, systemPreferences, shell, ipcMain } = require('electron');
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
  let mixerJson = '{"m":[]}';
  const lastFull = new Map();
  ipcMain.on('desktwin:mixer', (_e, json) => { if (typeof json === 'string' && json.length < 15000) mixerJson = json; });
  const sock = dgram.createSocket('udp4');
  sock.on('message', (buf, from) => {
    if (buf.length > 2048) return;
    let d; try { d = JSON.parse(buf.toString('utf8')); } catch { return; }
    if (!d || typeof d.id !== 'string') return;
    // Reply with the whole mixer at most 10x a second per plugin; otherwise a short ack.
    const now = Date.now(), last = lastFull.get(d.id) || 0;
    if (now - last >= 100) { lastFull.set(d.id, now); sock.send(mixerJson, from.port, from.address); }
    else sock.send('ok', from.port, from.address);
    if (d.bye) lastFull.delete(d.id);
    win?.webContents.send('desktwin:plugin', d);
  });
  sock.on('error', e => console.error('DeskTwin Link listener:', e.message));
  sock.bind(PLUGIN_PORT, '127.0.0.1');
});

app.on('window-all-closed', () => app.quit());
