const { app, BrowserWindow, session, systemPreferences, shell } = require('electron');
const path = require('path');

// The console page needs the audio interface (getUserMedia) and Pro Tools' Mackie Control port (Web MIDI + SysEx).
const ALLOWED = new Set(['media', 'midi', 'midiSysex']);

app.whenReady().then(async () => {
  session.defaultSession.setPermissionRequestHandler((_wc, perm, cb) => cb(ALLOWED.has(perm)));
  session.defaultSession.setPermissionCheckHandler((_wc, perm) => ALLOWED.has(perm));
  if (process.platform === 'darwin') await systemPreferences.askForMediaAccess('microphone');

  const win = new BrowserWindow({
    width: 1440,
    height: 960,
    backgroundColor: '#16171a',
    title: 'ASP8024-HE Console',
    webPreferences: { contextIsolation: true, sandbox: true }
  });
  win.webContents.setWindowOpenHandler(({ url }) => {
    if (url.startsWith('https://')) shell.openExternal(url);
    return { action: 'deny' };
  });
  win.loadFile(path.join(__dirname, 'app', 'index.html'));
});

app.on('window-all-closed', () => app.quit());
