'use strict';

const fs = require('fs');
const os = require('os');
const path = require('path');
const {
  app,
  BrowserWindow,
  ipcMain,
  shell,
  Tray,
  Menu,
  Notification,
  dialog,
  nativeImage
} = require('electron');
const {
  DTEK_REGIONS,
  getRegionById,
  DEFAULT_CONFIG,
  findUpcomingOutageAlerts,
  findUpcomingRestoreAlerts
} = require('./schedule-utils');
const { TRANSLATIONS, normalizeLang, getDict, formatTemplate } = require('./i18n');
const { DtekParser } = require('./parser');

// Windows 7 / 8 / 8.1 (NT 6.1, 6.2, 6.3) compatibility:
// Disable GPU hardware acceleration on legacy Windows drivers to prevent blank windows.
const isLegacyWindows = process.platform === 'win32' && /^6\./.test(os.release());
if (isLegacyWindows || process.argv.includes('--disable-gpu')) {
  app.disableHardwareAcceleration();
}

// Required for Windows 10/11 native Toast notifications to show "DTEK Monitor"
if (process.platform === 'win32') {
  app.setAppUserModelId('ua.dtek.monitor');
}

const CONFIG_FILENAME = 'dtek_monitor_settings.json';
const APP_DISPLAY_VERSION = '1.2';
const APP_PUBLISHER = 'weapon_smg1';
const isAutostartLaunch = process.argv.includes('--autostart');

let mainWindow = null;
let tray = null;
let parser = null;
let isQuitting = false;
let hasShownTrayHint = false;
let latestScheduleData = null;
let notifiedEventKeys = new Set();
let notifyCheckTimer = null;
let backgroundRefreshTimer = null;

function getPrimaryConfigDir() {
  if (process.env.PORTABLE_EXECUTABLE_DIR) {
    return process.env.PORTABLE_EXECUTABLE_DIR;
  }
  if (app.isPackaged) {
    return path.dirname(process.execPath);
  }
  return path.resolve(__dirname, '..');
}

function getStoragePaths() {
  const userDataDir = app.getPath('userData');
  return {
    primaryConfigPath: path.join(getPrimaryConfigDir(), CONFIG_FILENAME),
    fallbackConfigPath: path.join(userDataDir, CONFIG_FILENAME),
    cachePath: path.join(userDataDir, 'last-schedule.json'),
    dirCacheRoot: path.join(userDataDir, 'dir-cache')
  };
}

function readJsonSafe(filePath) {
  try {
    if (fs.existsSync(filePath)) {
      return JSON.parse(fs.readFileSync(filePath, 'utf8'));
    }
  } catch (_err) {
    // Ignore corrupted file
  }
  return null;
}

function writeJsonSafe(filePath, data) {
  try {
    fs.mkdirSync(path.dirname(filePath), { recursive: true });
    fs.writeFileSync(filePath, JSON.stringify(data, null, 2), 'utf8');
    return true;
  } catch (_err) {
    return false;
  }
}

// --- Windows Autostart (works for portable .exe, unpacked .exe, and dev mode on Win 7/8/10/11) ---
function getAutostartTarget() {
  if (process.env.PORTABLE_EXECUTABLE_FILE) {
    return {
      path: process.env.PORTABLE_EXECUTABLE_FILE,
      args: ['--autostart']
    };
  }
  if (app.isPackaged) {
    return {
      path: process.execPath,
      args: ['--autostart']
    };
  }
  return {
    path: process.execPath,
    args: [path.resolve(__dirname, '..'), '--autostart']
  };
}

function getSystemAutoStartEnabled() {
  if (process.platform !== 'win32' && process.platform !== 'darwin') {
    return false;
  }
  try {
    const target = getAutostartTarget();
    const settings = app.getLoginItemSettings({
      path: target.path,
      args: target.args
    });
    return Boolean(settings && settings.openAtLogin);
  } catch (_err) {
    return false;
  }
}

function applySystemAutoStart(enabled) {
  if (process.platform !== 'win32' && process.platform !== 'darwin') {
    return false;
  }
  try {
    const target = getAutostartTarget();
    app.setLoginItemSettings({
      openAtLogin: Boolean(enabled),
      openAsHidden: true,
      path: target.path,
      args: target.args
    });
    return true;
  } catch (_err) {
    return false;
  }
}

function normalizeConfigObject(raw) {
  if (!raw || typeof raw !== 'object') return null;
  const region = getRegionById(raw.region || 'oem');
  const city = region.hasCity ? String(raw.city || '').trim() : region.fixedCity;
  const street = String(raw.street || '').trim();
  const house = String(raw.house || '').trim();

  return {
    region: region.id,
    city: city,
    street: street,
    house: house,
    fallbackGroup: String(raw.fallbackGroup || '').trim(),
    displayGroupMode: String(raw.displayGroupMode || 'all').trim() || 'all',
    notifyGroupMode: String(raw.notifyGroupMode || 'all').trim() || 'all',
    refreshMinutes: Math.max(2, Math.min(120, Number(raw.refreshMinutes) || DEFAULT_CONFIG.refreshMinutes)),
    minimizeToTray: raw.minimizeToTray !== false,
    autoStart: Boolean(raw.autoStart),
    language: normalizeLang(raw.language),
    theme: String(raw.theme || '').trim().toLowerCase() === 'light' ? 'light' : 'dark',
    notificationsEnabled: raw.notificationsEnabled !== false,
    notifyMinutesBefore: Math.max(1, Math.min(180, Number(raw.notifyMinutesBefore) || 10)),
    notifySoundEnabled: raw.notifySoundEnabled !== false,
    notifySoundFile: String(raw.notifySoundFile || '').trim(),
    restoreNotificationsEnabled: Boolean(raw.restoreNotificationsEnabled),
    restoreNotifyMinutesBefore: (raw.restoreNotifyMinutesBefore === 0 || raw.restoreNotifyMinutesBefore === '0')
      ? 0
      : Math.max(0, Math.min(180, Number(raw.restoreNotifyMinutesBefore) || 10)),
    restoreNotifySoundEnabled: raw.restoreNotifySoundEnabled !== false,
    restoreNotifySoundFile: String(raw.restoreNotifySoundFile || '').trim(),
    restoreNotifyGroupMode: String(raw.restoreNotifyGroupMode || 'all').trim() || 'all'
  };
}

function isConfigComplete(cfg) {
  if (!cfg || typeof cfg !== 'object') return false;
  const region = getRegionById(cfg.region || 'oem');
  const cityOk = !region.hasCity || (typeof cfg.city === 'string' && cfg.city.trim().length > 0);
  const streetOk = typeof cfg.street === 'string' && cfg.street.trim().length > 0;
  const houseOk = typeof cfg.house === 'string' && cfg.house.trim().length > 0;
  return Boolean(cityOk && streetOk && houseOk);
}

function resolveExistingConfig() {
  const paths = getStoragePaths();
  const primary = readJsonSafe(paths.primaryConfigPath);
  if (isConfigComplete(primary)) {
    const cfg = normalizeConfigObject(primary);
    cfg.autoStart = getSystemAutoStartEnabled() || cfg.autoStart;
    return {
      exists: true,
      configPath: paths.primaryConfigPath,
      config: cfg
    };
  }

  const fallback = readJsonSafe(paths.fallbackConfigPath);
  if (isConfigComplete(fallback)) {
    const cfg = normalizeConfigObject(fallback);
    cfg.autoStart = getSystemAutoStartEnabled() || cfg.autoStart;
    return {
      exists: true,
      configPath: paths.fallbackConfigPath,
      config: cfg
    };
  }

  return {
    exists: false,
    configPath: paths.primaryConfigPath,
    config: null
  };
}

function getCurrentLang() {
  const resolved = resolveExistingConfig();
  return resolved.exists && resolved.config ? normalizeLang(resolved.config.language) : 'uk';
}

function saveConfigToFile(newConfig) {
  const paths = getStoragePaths();
  const normalized = normalizeConfigObject(newConfig || {});
  applySystemAutoStart(normalized.autoStart);

  let savedPath = paths.primaryConfigPath;
  if (!writeJsonSafe(paths.primaryConfigPath, normalized)) {
    writeJsonSafe(paths.fallbackConfigPath, normalized);
    savedPath = paths.fallbackConfigPath;
  }

  rebuildTrayMenu(normalized.language);
  updateTrayTooltip(latestScheduleData, normalized);

  return {
    config: normalized,
    configPath: savedPath
  };
}

function getAppIconPath(preferIco) {
  const icoPath = path.join(__dirname, '..', 'assets', 'icon.ico');
  const pngPath = path.join(__dirname, '..', 'assets', 'icon.png');
  if (preferIco && fs.existsSync(icoPath)) return icoPath;
  if (fs.existsSync(pngPath)) return pngPath;
  if (fs.existsSync(icoPath)) return icoPath;
  return null;
}

function sendToRenderer(channel, payload) {
  if (mainWindow && !mainWindow.isDestroyed()) {
    mainWindow.webContents.send(channel, payload);
  }
}

function readSoundFileAsDataUrl(filePath) {
  if (!filePath || !fs.existsSync(filePath)) return null;
  try {
    const stat = fs.statSync(filePath);
    if (stat.size > 10 * 1024 * 1024) return null;
    const ext = path.extname(filePath).toLowerCase();
    const mimeMap = {
      '.mp3': 'audio/mpeg',
      '.wav': 'audio/wav',
      '.ogg': 'audio/ogg',
      '.m4a': 'audio/mp4',
      '.flac': 'audio/flac'
    };
    const mime = mimeMap[ext] || 'audio/wav';
    const b64 = fs.readFileSync(filePath).toString('base64');
    return 'data:' + mime + ';base64,' + b64;
  } catch (_err) {
    return null;
  }
}

function showWindowsNotification(options) {
  const title = options.title || 'DTEK Monitor';
  const body = options.body || '';
  const playSound = Boolean(options.soundEnabled);
  const soundFile = options.soundFile || '';
  const soundKind = options.soundKind === 'restore' ? 'restore' : 'outage';

  const iconPath = getAppIconPath(false);

  if (playSound) {
    const customDataUrl = soundFile ? readSoundFileAsDataUrl(soundFile) : null;
    sendToRenderer('dtek:play-sound', {
      dataUrl: customDataUrl,
      kind: soundKind
    });
  }

  // Windows 7 / 8 uses native Tray Balloon; Windows 10 / 11 uses native Toast Notification
  if (isLegacyWindows || !Notification.isSupported()) {
    if (tray && !tray.isDestroyed()) {
      tray.displayBalloon({
        icon: iconPath || undefined,
        title: title,
        content: body
      });
    }
    return;
  }

  try {
    const notif = new Notification({
      title: title,
      body: body,
      icon: iconPath || undefined,
      silent: true
    });
    notif.on('click', () => {
      showAndFocusMainWindow();
    });
    notif.show();
  } catch (_err) {
    if (tray && !tray.isDestroyed()) {
      tray.displayBalloon({
        icon: iconPath || undefined,
        title: title,
        content: body
      });
    }
  }
}

function formatGroupLabelForLang(groupKey, groupLabel, lang) {
  const d = getDict(lang);
  if (!groupKey && !groupLabel) return '';
  if (normalizeLang(lang) === 'en') {
    const num = String(groupKey || groupLabel).replace(/^(GPV|Черга\s+)/i, '').trim();
    return num ? d.queuePrefix + ' ' + num : groupLabel;
  }
  return groupLabel || (groupKey ? d.queuePrefix + ' ' + groupKey.replace(/^GPV/i, '') : '');
}

function checkOutageNotification() {
  const resolved = resolveExistingConfig();
  if (!resolved.exists || !resolved.config) return;
  const cfg = resolved.config;
  if (!latestScheduleData || !Array.isArray(latestScheduleData.days)) return;

  const d = getDict(cfg.language);
  const addrLabel = [cfg.city, cfg.street, cfg.house].filter(Boolean).join(', ');
  const now = new Date();

  // 1. Pre-outage alerts
  if (cfg.notificationsEnabled) {
    const notifyMode = latestScheduleData.hasMultipleGroups
      ? (cfg.notifyGroupMode || 'all')
      : 'all';

    const alerts = findUpcomingOutageAlerts(
      latestScheduleData.days,
      cfg.notifyMinutesBefore,
      notifyMode,
      now
    );

    for (let i = 0; i < alerts.length; i++) {
      const alert = alerts[i];
      const dedupeKey = `off|${cfg.region}|${cfg.city}|${cfg.street}|${cfg.house}|${alert.eventKey}|${cfg.notifyMinutesBefore}`;
      if (notifiedEventKeys.has(dedupeKey)) {
        continue;
      }
      notifiedEventKeys.add(dedupeKey);

      const gKey = alert.groupKey || latestScheduleData.groupKey;
      const gLabel = alert.groupLabel || latestScheduleData.groupLabel;
      const gText = formatGroupLabelForLang(gKey, gLabel, cfg.language);
      const body = formatTemplate(d.notifOutageBody, {
        mins: alert.minutesUntil,
        start: alert.start,
        end: alert.end,
        addr: addrLabel,
        group: gText ? ' (' + gText + ')' : ''
      });

      showWindowsNotification({
        title: d.notifOutageTitle,
        body: body,
        soundEnabled: cfg.notifySoundEnabled,
        soundFile: cfg.notifySoundFile,
        soundKind: 'outage'
      });
    }
  }

  // 2. Power-ON (restoration) alerts
  if (cfg.restoreNotificationsEnabled) {
    const restoreMode = latestScheduleData.hasMultipleGroups
      ? (cfg.restoreNotifyGroupMode || 'all')
      : 'all';

    const restoreAlerts = findUpcomingRestoreAlerts(
      latestScheduleData.days,
      cfg.restoreNotifyMinutesBefore,
      restoreMode,
      now
    );

    for (let j = 0; j < restoreAlerts.length; j++) {
      const rAlert = restoreAlerts[j];
      const rDedupeKey = `on|${cfg.region}|${cfg.city}|${cfg.street}|${cfg.house}|${rAlert.eventKey}|${cfg.restoreNotifyMinutesBefore}`;
      if (notifiedEventKeys.has(rDedupeKey)) {
        continue;
      }
      notifiedEventKeys.add(rDedupeKey);

      const gKey = rAlert.groupKey || latestScheduleData.groupKey;
      const gLabel = rAlert.groupLabel || latestScheduleData.groupLabel;
      const gText = formatGroupLabelForLang(gKey, gLabel, cfg.language);
      const isNow = rAlert.minutesUntil === 0;
      const title = isNow ? d.notifRestoreNowTitle : d.notifRestoreTitle;
      const body = formatTemplate(isNow ? d.notifRestoreNowBody : d.notifRestoreBody, {
        mins: rAlert.minutesUntil,
        time: rAlert.restoreTime,
        addr: addrLabel,
        group: gText ? ' (' + gText + ')' : ''
      });

      showWindowsNotification({
        title: title,
        body: body,
        soundEnabled: cfg.restoreNotifySoundEnabled,
        soundFile: cfg.restoreNotifySoundFile,
        soundKind: 'restore'
      });
    }
  }

  if (notifiedEventKeys.size > 80) {
    notifiedEventKeys = new Set(Array.from(notifiedEventKeys).slice(-40));
  }
}

function updateTrayTooltip(data, cfg) {
  if (!tray || tray.isDestroyed()) return;
  if (!data || !cfg) {
    tray.setToolTip('DTEK Monitor');
    return;
  }
  const d = getDict(cfg.language);
  const statusStr = data.currentOutage && data.currentOutage.isOutage
    ? d.trayPowerOff
    : d.trayPowerOn;
  const gText = formatGroupLabelForLang(data.groupKey, data.groupLabel, cfg.language);
  const groupStr = gText ? ' • ' + gText : '';
  tray.setToolTip(`DTEK Monitor — ${statusStr}${groupStr}`);
}

function showAndFocusMainWindow() {
  if (!mainWindow || mainWindow.isDestroyed()) {
    createMainWindow(false);
    return;
  }
  if (mainWindow.isMinimized()) {
    mainWindow.restore();
  }
  mainWindow.show();
  // Briefly lift always-on-top so Windows brings the restored window in front of Explorer/browsers
  mainWindow.setAlwaysOnTop(true);
  mainWindow.focus();
  setTimeout(() => {
    if (mainWindow && !mainWindow.isDestroyed()) {
      mainWindow.setAlwaysOnTop(false);
    }
  }, 300);
}

function rebuildTrayMenu(lang) {
  if (!tray || tray.isDestroyed()) return;
  const d = getDict(lang);
  const menu = Menu.buildFromTemplate([
    {
      label: d.trayOpen,
      click: () => showAndFocusMainWindow()
    },
    {
      label: d.trayRefresh,
      click: () => {
        sendToRenderer('dtek:trigger-refresh', {});
      }
    },
    {
      label: d.traySettings,
      click: () => {
        showAndFocusMainWindow();
        sendToRenderer('dtek:open-settings', {});
      }
    },
    { type: 'separator' },
    {
      label: d.trayQuit,
      click: () => quitApplicationCleanly()
    }
  ]);
  tray.setContextMenu(menu);
}

function createTray() {
  if (tray && !tray.isDestroyed()) return tray;
  const iconPath = getAppIconPath(true);
  const iconImg = iconPath ? nativeImage.createFromPath(iconPath) : nativeImage.createEmpty();
  tray = new Tray(iconImg);
  tray.setToolTip('DTEK Monitor');
  rebuildTrayMenu(getCurrentLang());

  tray.on('click', () => showAndFocusMainWindow());
  tray.on('double-click', () => showAndFocusMainWindow());
  return tray;
}

function quitApplicationCleanly() {
  isQuitting = true;
  if (notifyCheckTimer) {
    clearInterval(notifyCheckTimer);
    notifyCheckTimer = null;
  }
  if (backgroundRefreshTimer) {
    clearInterval(backgroundRefreshTimer);
    backgroundRefreshTimer = null;
  }
  if (parser) {
    parser.dispose();
  }
  if (tray && !tray.isDestroyed()) {
    tray.destroy();
    tray = null;
  }
  if (mainWindow && !mainWindow.isDestroyed()) {
    mainWindow.destroy();
    mainWindow = null;
  }
  app.quit();
  const forceTimer = setTimeout(() => {
    app.exit(0);
  }, 400);
  if (forceTimer && typeof forceTimer.unref === 'function') {
    forceTimer.unref();
  }
}

function scheduleBackgroundRefresh() {
  if (backgroundRefreshTimer) {
    clearInterval(backgroundRefreshTimer);
    backgroundRefreshTimer = null;
  }
  const resolved = resolveExistingConfig();
  if (!resolved.exists || !resolved.config) return;
  const mins = resolved.config.refreshMinutes || 10;
  backgroundRefreshTimer = setInterval(async () => {
    const current = resolveExistingConfig();
    if (!current.exists || !current.config) return;
    try {
      const result = await parser.fetchSchedule(current.config, {
        allowInteractiveVerify: false,
        forceReload: false
      });
      latestScheduleData = result;
      writeJsonSafe(getStoragePaths().cachePath, result);
      updateTrayTooltip(result, current.config);
      sendToRenderer('dtek:schedule-updated', result);
      checkOutageNotification();
    } catch (_err) {
      // Silent retry next cycle
    }
  }, mins * 60 * 1000);
}

function createMainWindow(startHiddenInTray) {
  const iconPath = getAppIconPath(false);
  const resolved = resolveExistingConfig();
  const isLight = Boolean(resolved.exists && resolved.config && resolved.config.theme === 'light');
  mainWindow = new BrowserWindow({
    width: 1120,
    height: 790,
    minWidth: 820,
    minHeight: 620,
    show: !startHiddenInTray,
    center: true,
    title: 'DTEK Monitor',
    icon: iconPath || undefined,
    backgroundColor: isLight ? '#f3f5f8' : '#11151d',
    autoHideMenuBar: true,
    webPreferences: {
      preload: path.join(__dirname, 'preload.js'),
      contextIsolation: true,
      nodeIntegration: false,
      sandbox: true
    }
  });

  mainWindow.loadFile(path.join(__dirname, 'renderer', 'index.html'));

  if (!startHiddenInTray) {
    mainWindow.once('ready-to-show', () => {
      if (mainWindow && !mainWindow.isDestroyed()) {
        mainWindow.show();
        mainWindow.focus();
      }
    });
  }

  mainWindow.webContents.setWindowOpenHandler(({ url }) => {
    if (/^https?:\/\//i.test(url)) {
      shell.openExternal(url);
    }
    return { action: 'deny' };
  });

  mainWindow.on('close', (event) => {
    if (isQuitting) {
      return;
    }
    const resolved = resolveExistingConfig();
    const shouldMinimizeToTray = resolved.exists
      ? (resolved.config.minimizeToTray !== false)
      : false;

    if (shouldMinimizeToTray) {
      event.preventDefault();
      mainWindow.hide();
      if (!hasShownTrayHint && tray && !tray.isDestroyed()) {
        hasShownTrayHint = true;
        const d = getDict(resolved.config.language);
        tray.displayBalloon({
          icon: getAppIconPath(false) || undefined,
          title: d.trayBalloonTitle,
          content: d.trayBalloonBody
        });
      }
    } else {
      quitApplicationCleanly();
    }
  });

  mainWindow.on('closed', () => {
    mainWindow = null;
    if (isQuitting) {
      quitApplicationCleanly();
    }
  });
}

// Optional headless smoke-test mode for verification: `node scripts/launch.js --smoke-fetch`
const isSmokeFetch = process.argv.includes('--smoke-fetch');

// Strict single-instance lock: prevents opening multiple copies; re-opening .exe focuses existing window
const gotLock = isSmokeFetch ? true : app.requestSingleInstanceLock();
if (!gotLock) {
  app.exit(0);
} else {
  app.on('second-instance', () => {
    showAndFocusMainWindow();
  });

  app.whenReady().then(async () => {
    const paths = getStoragePaths();
    parser = new DtekParser({
      cacheDir: paths.dirCacheRoot,
      onStatus: (status) => {
        if (isSmokeFetch) {
          console.log('[STATUS]', status.stage, status.message);
        }
        sendToRenderer('dtek:status', status);
      }
    });

    if (isSmokeFetch) {
      try {
        const regionArg = process.argv.find((a) => a.startsWith('--region='));
        const regionId = regionArg ? regionArg.slice('--region='.length) : 'oem';
        const resolved = resolveExistingConfig();
        const cfg = resolved.exists
          ? resolved.config
          : Object.assign({}, DEFAULT_CONFIG, { region: regionId });

        const t0 = Date.now();
        const result = await parser.fetchSchedule(cfg, {
          allowInteractiveVerify: false,
          autoWaitMs: 12000
        });
        const firstMs = Date.now() - t0;

        const t1 = Date.now();
        await parser.fetchSchedule(cfg, {
          allowInteractiveVerify: false,
          forceReload: false
        });
        const fastRefreshMs = Date.now() - t1;

        console.log('[SMOKE_RESULT]', JSON.stringify({
          ok: result.ok,
          firstLoadMs: firstMs,
          fastRefreshMs: fastRefreshMs,
          configPath: resolved.configPath,
          region: result.region.id,
          address: result.address,
          groupLabel: result.groupLabel,
          autostartSupported: process.platform === 'win32',
          languages: Object.keys(TRANSLATIONS),
          warnings: result.warnings
        }, null, 2));
      } catch (err) {
        console.error('[SMOKE_ERROR]', err && err.message ? err.message : String(err));
        process.exitCode = 1;
      } finally {
        parser.dispose();
        app.quit();
      }
      return;
    }

    ipcMain.handle('dtek:get-initial-state', () => {
      const resolved = resolveExistingConfig();
      let cached = readJsonSafe(paths.cachePath);

      if (cached && resolved.exists && cached.address) {
        const sameAddr =
          (cached.region && cached.region.id === resolved.config.region) &&
          cached.address.city === resolved.config.city &&
          cached.address.street === resolved.config.street &&
          cached.address.house === resolved.config.house;
        if (!sameAddr) {
          cached = null;
        } else {
          latestScheduleData = cached;
        }
      } else {
        cached = null;
      }

      return {
        hasConfig: resolved.exists,
        configPath: resolved.configPath,
        config: resolved.config,
        cachedData: cached,
        regions: DTEK_REGIONS,
        translations: TRANSLATIONS,
        defaultConfig: DEFAULT_CONFIG,
        platformInfo: {
          appVersion: APP_DISPLAY_VERSION,
          publisher: APP_PUBLISHER,
          platform: process.platform,
          osRelease: os.release(),
          electronVersion: process.versions.electron,
          nodeVersion: process.versions.node,
          legacyWindowsMode: isLegacyWindows
        }
      };
    });

    ipcMain.handle('dtek:save-config', (_event, newConfig) => {
      const saved = saveConfigToFile(newConfig);
      notifiedEventKeys.clear();
      scheduleBackgroundRefresh();
      return saved;
    });

    ipcMain.handle('dtek:load-directory', async (_event, payload) => {
      try {
        const regionId = (payload && payload.region) || 'oem';
        const forceNetwork = Boolean(payload && payload.forceNetwork);
        const dir = await parser.loadAddressDirectory(regionId, {
          allowInteractiveVerify: true,
          forceNetwork: forceNetwork
        });
        return {
          ok: true,
          region: regionId,
          hasCity: dir.hasCity,
          cities: dir.cities,
          streetsByCity: dir.streetsByCity
        };
      } catch (err) {
        return {
          ok: false,
          error: err && err.message ? err.message : String(err)
        };
      }
    });

    ipcMain.handle('dtek:get-houses', async (_event, payload) => {
      try {
        const regionId = (payload && payload.region) || 'oem';
        const city = (payload && payload.city) || '';
        const street = (payload && payload.street) || '';
        const res = await parser.fetchHousesForStreet(regionId, city, street);
        return {
          ok: true,
          houses: res.houses,
          groupsByHouse: res.groupsByHouse
        };
      } catch (err) {
        return {
          ok: false,
          houses: [],
          groupsByHouse: {},
          error: err && err.message ? err.message : String(err)
        };
      }
    });

    ipcMain.handle('dtek:refresh', async (_event, payload) => {
      const customConfig = payload && payload.config ? payload.config : null;
      const forceReload = Boolean(payload && payload.forceReload);

      let cfg;
      let savedMeta = null;
      if (customConfig && isConfigComplete(customConfig)) {
        savedMeta = saveConfigToFile(customConfig);
        cfg = savedMeta.config;
      } else {
        const resolved = resolveExistingConfig();
        if (!resolved.exists) {
          return { ok: false, needsSetup: true, error: 'Address setup required.' };
        }
        cfg = resolved.config;
      }

      try {
        const result = await parser.fetchSchedule(cfg, {
          allowInteractiveVerify: true,
          forceReload: forceReload
        });
        latestScheduleData = result;
        writeJsonSafe(paths.cachePath, result);

        if (result.groupKey && result.groupKey !== cfg.fallbackGroup) {
          cfg.fallbackGroup = result.groupKey;
          savedMeta = saveConfigToFile(cfg);
        }

        updateTrayTooltip(result, cfg);
        scheduleBackgroundRefresh();
        checkOutageNotification();

        return {
          ok: true,
          data: result,
          config: cfg,
          configPath: savedMeta ? savedMeta.configPath : resolveExistingConfig().configPath
        };
      } catch (err) {
        const msg = err && err.message ? err.message : String(err);
        sendToRenderer('dtek:status', { stage: 'error', message: msg });
        return { ok: false, error: msg };
      }
    });

    ipcMain.handle('dtek:open-site', async (_event, payload) => {
      const resolved = resolveExistingConfig();
      const regionId = (payload && payload.region) || (resolved.config && resolved.config.region) || 'oem';
      await parser.openLiveSite(regionId);
      return { ok: true };
    });

    ipcMain.handle('dtek:pick-sound-file', async (_event, payload) => {
      if (!mainWindow || mainWindow.isDestroyed()) return { canceled: true };
      const lang = (payload && payload.language) || getCurrentLang();
      const d = getDict(lang);
      const res = await dialog.showOpenDialog(mainWindow, {
        title: d.dialogPickSoundTitle,
        properties: ['openFile'],
        filters: [
          { name: d.dialogAudioFiles, extensions: ['wav', 'mp3', 'ogg', 'm4a'] },
          { name: d.dialogAllFiles, extensions: ['*'] }
        ]
      });
      if (res.canceled || !res.filePaths || res.filePaths.length === 0) {
        return { canceled: true };
      }
      return { canceled: false, filePath: res.filePaths[0] };
    });

    ipcMain.handle('dtek:test-notification', (_event, payload) => {
      const p = payload || {};
      const lang = normalizeLang(p.language || getCurrentLang());
      const d = getDict(lang);
      const kind = p.kind === 'restore' ? 'restore' : 'outage';
      const soundEnabled = p.notifySoundEnabled !== false;
      const soundFile = String(p.notifySoundFile || '').trim();
      const addr = [p.city, p.street, p.house].filter(Boolean).join(', ') || d.notifYourAddress;

      if (kind === 'restore') {
        const rawMins = Number(p.notifyMinutesBefore);
        const mins = Number.isNaN(rawMins) ? 10 : Math.max(0, rawMins);
        const body = mins === 0
          ? formatTemplate(d.notifRestoreTestNowBody, { addr: addr })
          : formatTemplate(d.notifRestoreTestBody, { mins: mins, addr: addr });
        showWindowsNotification({
          title: d.notifRestoreTestTitle,
          body: body,
          soundEnabled: soundEnabled,
          soundFile: soundFile,
          soundKind: 'restore'
        });
      } else {
        const mins = Math.max(1, Number(p.notifyMinutesBefore) || 10);
        showWindowsNotification({
          title: d.notifTestTitle,
          body: formatTemplate(d.notifTestBody, { mins: mins, addr: addr }),
          soundEnabled: soundEnabled,
          soundFile: soundFile,
          soundKind: 'outage'
        });
      }
      return { ok: true };
    });

    createTray();

    const initialResolved = resolveExistingConfig();
    const startHidden = Boolean(
      isAutostartLaunch &&
      initialResolved.exists &&
      initialResolved.config &&
      initialResolved.config.minimizeToTray !== false
    );

    createMainWindow(startHidden);
    scheduleBackgroundRefresh();

    // Check upcoming outages every 20 seconds (works even when minimized to tray)
    notifyCheckTimer = setInterval(checkOutageNotification, 20000);

    app.on('activate', () => {
      showAndFocusMainWindow();
    });
  });

  app.on('before-quit', () => {
    isQuitting = true;
    if (parser) {
      parser.dispose();
    }
  });
}
