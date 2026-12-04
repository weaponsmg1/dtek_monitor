'use strict';

const { contextBridge, ipcRenderer } = require('electron');

contextBridge.exposeInMainWorld('dtekApi', {
  getInitialState: function () {
    return ipcRenderer.invoke('dtek:get-initial-state');
  },
  saveConfig: function (config) {
    return ipcRenderer.invoke('dtek:save-config', config);
  },
  loadAddressDirectory: function (region, forceNetwork) {
    return ipcRenderer.invoke('dtek:load-directory', {
      region: region,
      forceNetwork: Boolean(forceNetwork)
    });
  },
  getHousesForStreet: function (region, city, street) {
    return ipcRenderer.invoke('dtek:get-houses', {
      region: region,
      city: city,
      street: street
    });
  },
  refreshSchedule: function (config, forceReload) {
    return ipcRenderer.invoke('dtek:refresh', {
      config: config || null,
      forceReload: Boolean(forceReload)
    });
  },
  openLiveSite: function (region) {
    return ipcRenderer.invoke('dtek:open-site', { region: region || null });
  },
  pickSoundFile: function (language) {
    return ipcRenderer.invoke('dtek:pick-sound-file', { language: language || 'uk' });
  },
  testNotification: function (options) {
    return ipcRenderer.invoke('dtek:test-notification', options || {});
  },
  onStatusUpdate: function (callback) {
    const listener = function (_event, payload) { callback(payload); };
    ipcRenderer.on('dtek:status', listener);
    return function () { ipcRenderer.removeListener('dtek:status', listener); };
  },
  onPlaySound: function (callback) {
    const listener = function (_event, payload) { callback(payload); };
    ipcRenderer.on('dtek:play-sound', listener);
    return function () { ipcRenderer.removeListener('dtek:play-sound', listener); };
  },
  onScheduleUpdated: function (callback) {
    const listener = function (_event, payload) { callback(payload); };
    ipcRenderer.on('dtek:schedule-updated', listener);
    return function () { ipcRenderer.removeListener('dtek:schedule-updated', listener); };
  },
  onOpenSettings: function (callback) {
    const listener = function () { callback(); };
    ipcRenderer.on('dtek:open-settings', listener);
    return function () { ipcRenderer.removeListener('dtek:open-settings', listener); };
  },
  onTriggerRefresh: function (callback) {
    const listener = function () { callback(); };
    ipcRenderer.on('dtek:trigger-refresh', listener);
    return function () { ipcRenderer.removeListener('dtek:trigger-refresh', listener); };
  }
});
