'use strict';

(function () {
  var state = {
    hasConfig: false,
    configPath: 'dtek_monitor_settings.json',
    config: null,
    defaultConfig: null,
    regions: [],
    translations: {},
    lang: 'uk',
    theme: 'dark',
    activeModalTab: 'settings',
    platformInfo: null,
    data: null,
    selectedDayIndex: 0,
    isLoading: false,
    // Setup & autocomplete state
    isSetupRequired: false,
    activeRegionId: 'krem',
    directoryByRegion: {},
    directoryLoadingRegion: null,
    houses: [],
    groupsByHouse: {},
    housesLoadedKey: '',
    housesReqSeq: 0,
    selectedGroupKey: '',
    detectedGroups: [],
    selectedSoundFile: '',
    selectedRestoreSoundFile: ''
  };

  var els = {
    brandSubtitle: document.getElementById('brand-subtitle'),
    btnRefresh: document.getElementById('btn-refresh'),
    btnRefreshText: document.getElementById('btn-refresh-text'),
    btnOpenSite: document.getElementById('btn-open-site'),
    btnSettings: document.getElementById('btn-settings'),
    lblAddrCity: document.getElementById('lbl-addr-city'),
    lblAddrStreet: document.getElementById('lbl-addr-street'),
    lblAddrHouse: document.getElementById('lbl-addr-house'),
    lblAddrQueue: document.getElementById('lbl-addr-queue'),
    addrCity: document.getElementById('addr-city'),
    addrStreet: document.getElementById('addr-street'),
    addrHouse: document.getElementById('addr-house'),
    addrQueue: document.getElementById('addr-queue'),
    syncBanner: document.getElementById('sync-banner'),
    syncSpinner: document.getElementById('sync-spinner'),
    syncMessage: document.getElementById('sync-message'),
    statusCard: document.getElementById('status-card'),
    statusTitle: document.getElementById('status-title'),
    statusDetails: document.getElementById('status-details'),
    statusMeta: document.getElementById('status-meta'),
    warningsBox: document.getElementById('warnings-box'),
    scheduleHeading: document.getElementById('schedule-heading'),
    groupSwitcher: document.getElementById('group-switcher'),
    nextTransitionPill: document.getElementById('next-transition-pill'),
    dayTabs: document.getElementById('day-tabs'),
    scheduleUpdatedText: document.getElementById('schedule-updated-text'),
    tableHeadRow: document.getElementById('table-head-row'),
    tableBody: document.getElementById('table-body'),
    legendYes: document.getElementById('legend-yes'),
    legendNo: document.getElementById('legend-no'),
    legendFirst: document.getElementById('legend-first'),
    legendSecond: document.getElementById('legend-second'),
    summaryIntervalsTitle: document.getElementById('summary-intervals-title'),
    summaryDailyTitle: document.getElementById('summary-daily-title'),
    lblStatOn: document.getElementById('lbl-stat-on'),
    lblStatOff: document.getElementById('lbl-stat-off'),
    intervalsList: document.getElementById('intervals-list'),
    statOnTime: document.getElementById('stat-on-time'),
    statOffTime: document.getElementById('stat-off-time'),
    footerSyncInfo: document.getElementById('footer-sync-info'),
    footerPlatformInfo: document.getElementById('footer-platform-info'),
    // Modal & autocomplete
    modal: document.getElementById('settings-modal'),
    settingsTitle: document.getElementById('settings-title'),
    settingsSubtitle: document.getElementById('settings-subtitle'),
    btnCloseModal: document.getElementById('btn-close-modal'),
    btnCancelModal: document.getElementById('btn-cancel-modal'),
    btnSaveSettings: document.getElementById('btn-save-settings'),
    modalTabs: document.getElementById('modal-tabs'),
    tabBtnSettings: document.getElementById('tab-btn-settings'),
    tabBtnAbout: document.getElementById('tab-btn-about'),
    settingsForm: document.getElementById('settings-form'),
    aboutPanel: document.getElementById('about-panel'),
    aboutVersionPill: document.getElementById('about-version-pill'),
    aboutCredits: document.getElementById('about-credits'),
    lblAboutVersion: document.getElementById('lbl-about-version'),
    valAboutVersion: document.getElementById('val-about-version'),
    lblAboutCompat: document.getElementById('lbl-about-compat'),
    valAboutCompat: document.getElementById('val-about-compat'),
    btnAboutClose: document.getElementById('btn-about-close'),
    lblInputRegion: document.getElementById('lbl-input-region'),
    lblInputLanguage: document.getElementById('lbl-input-language'),
    lblInputTheme: document.getElementById('lbl-input-theme'),
    optThemeDark: document.getElementById('opt-theme-dark'),
    optThemeLight: document.getElementById('opt-theme-light'),
    inputRegion: document.getElementById('input-region'),
    inputLanguage: document.getElementById('input-language'),
    inputTheme: document.getElementById('input-theme'),
    cityFieldGroup: document.getElementById('city-field-group'),
    lblInputCity: document.getElementById('lbl-input-city'),
    lblInputStreet: document.getElementById('lbl-input-street'),
    lblInputHouse: document.getElementById('lbl-input-house'),
    lblInputRefresh: document.getElementById('lbl-input-refresh'),
    dirStatus: document.getElementById('dir-status'),
    dirSpinner: document.getElementById('dir-spinner'),
    dirStatusText: document.getElementById('dir-status-text'),
    btnRetryDir: document.getElementById('btn-retry-dir'),
    inputCity: document.getElementById('input-city'),
    inputStreet: document.getElementById('input-street'),
    inputHouse: document.getElementById('input-house'),
    inputRefresh: document.getElementById('input-refresh'),
    acCityList: document.getElementById('ac-city-list'),
    acStreetList: document.getElementById('ac-street-list'),
    acHouseList: document.getElementById('ac-house-list'),
    housesHint: document.getElementById('houses-hint'),
    detectedQueueBox: document.getElementById('detected-queue-box'),
    lblDetectedQueue: document.getElementById('lbl-detected-queue'),
    detectedQueueLabel: document.getElementById('detected-queue-label'),
    multiGroupDisplayBox: document.getElementById('multi-group-display-box'),
    lblDisplayGroupMode: document.getElementById('lbl-display-group-mode'),
    inputDisplayGroupMode: document.getElementById('input-display-group-mode'),
    multiGroupNotifyBox: document.getElementById('multi-group-notify-box'),
    lblNotifyGroupMode: document.getElementById('lbl-notify-group-mode'),
    inputNotifyGroupMode: document.getElementById('input-notify-group-mode'),
    // Notifications, tray & autostart
    lblSectionSystem: document.getElementById('lbl-section-system'),
    lblToggleNotify: document.getElementById('lbl-toggle-notify'),
    lblNotifyLead: document.getElementById('lbl-notify-lead'),
    lblToggleSound: document.getElementById('lbl-toggle-sound'),
    lblToggleTray: document.getElementById('lbl-toggle-tray'),
    lblToggleAutostart: document.getElementById('lbl-toggle-autostart'),
    inputNotifyEnabled: document.getElementById('input-notify-enabled'),
    notifyOptionsBox: document.getElementById('notify-options-box'),
    inputNotifyMins: document.getElementById('input-notify-mins'),
    inputSoundEnabled: document.getElementById('input-sound-enabled'),
    soundPickerRow: document.getElementById('sound-picker-row'),
    soundFileLabel: document.getElementById('sound-file-label'),
    btnPickSound: document.getElementById('btn-pick-sound'),
    btnClearSound: document.getElementById('btn-clear-sound'),
    btnTestNotify: document.getElementById('btn-test-notify'),
    testNotifyFeedback: document.getElementById('test-notify-feedback'),
    // Restore (power-ON) notification controls
    lblToggleRestoreNotify: document.getElementById('lbl-toggle-restore-notify'),
    lblRestoreLead: document.getElementById('lbl-restore-lead'),
    restoreChip0: document.getElementById('restore-chip-0'),
    lblToggleRestoreSound: document.getElementById('lbl-toggle-restore-sound'),
    multiGroupRestoreNotifyBox: document.getElementById('multi-group-restore-notify-box'),
    lblRestoreNotifyGroupMode: document.getElementById('lbl-restore-notify-group-mode'),
    inputRestoreNotifyGroupMode: document.getElementById('input-restore-notify-group-mode'),
    inputRestoreNotifyEnabled: document.getElementById('input-restore-notify-enabled'),
    restoreNotifyOptionsBox: document.getElementById('restore-notify-options-box'),
    inputRestoreNotifyMins: document.getElementById('input-restore-notify-mins'),
    inputRestoreSoundEnabled: document.getElementById('input-restore-sound-enabled'),
    restoreSoundPickerRow: document.getElementById('restore-sound-picker-row'),
    restoreSoundFileLabel: document.getElementById('restore-sound-file-label'),
    btnPickRestoreSound: document.getElementById('btn-pick-restore-sound'),
    btnClearRestoreSound: document.getElementById('btn-clear-restore-sound'),
    btnTestRestoreNotify: document.getElementById('btn-test-restore-notify'),
    testRestoreFeedback: document.getElementById('test-restore-feedback'),
    inputMinimizeTray: document.getElementById('input-minimize-tray'),
    inputAutoStart: document.getElementById('input-autostart'),
    configFileHint: document.getElementById('config-file-hint')
  };

  function tr() {
    return state.translations[state.lang] || state.translations.uk || {};
  }

  function escapeHtml(str) {
    return String(str || '')
      .replace(/&/g, '&amp;')
      .replace(/</g, '&lt;')
      .replace(/>/g, '&gt;')
      .replace(/"/g, '&quot;');
  }

  function getRegionMeta(regionId) {
    var base = state.regions[0] || { id: 'krem', name: 'Київська область', operator: 'ДТЕК Київські регіональні електромережі', hasCity: true };
    for (var i = 0; i < state.regions.length; i++) {
      if (state.regions[i].id === regionId) {
        base = state.regions[i];
        break;
      }
    }
    var t = tr();
    var loc = (t.regions && t.regions[base.id]) ? t.regions[base.id] : null;
    return {
      id: base.id,
      hasCity: base.hasCity,
      fixedCity: base.fixedCity,
      name: loc ? loc.name : base.name,
      operator: loc ? loc.operator : base.operator
    };
  }

  function formatGroupLabel(groupKey, fallbackLabel) {
    var t = tr();
    if (!groupKey && !fallbackLabel) return '—';
    var num = String(groupKey || fallbackLabel).replace(/^(GPV|Черга\s+|Queue\s+)/i, '').trim();
    if (num) {
      return (t.queuePrefix || 'Черга') + ' ' + num;
    }
    return fallbackLabel || groupKey;
  }

  function getSlotStateLabel(slotState) {
    var t = tr();
    var map = {
      yes: t.stateYes,
      no: t.stateNo,
      first: t.stateFirst,
      second: t.stateSecond,
      maybe: t.stateMaybe,
      mfirst: t.stateMfirst,
      msecond: t.stateMsecond
    };
    return map[slotState] || t.stateUnknown || '—';
  }

  function getFileBasename(filePath) {
    if (!filePath) return '';
    var parts = String(filePath).split(/[\\/]/);
    return parts[parts.length - 1] || filePath;
  }

  // --- Built-in chime (Web Audio API) & custom sound playback ---
  function playBuiltInChime(kind) {
    try {
      var AudioCtx = window.AudioContext || window.webkitAudioContext;
      if (!AudioCtx) return;
      var ctx = new AudioCtx();
      var now = ctx.currentTime;

      var notes = (kind === 'restore')
        ? [
            { freq: 587.33, start: 0, dur: 0.13 },
            { freq: 880, start: 0.13, dur: 0.14 },
            { freq: 1174.66, start: 0.27, dur: 0.28 }
          ]
        : [
            { freq: 880, start: 0, dur: 0.16 },
            { freq: 1174.66, start: 0.17, dur: 0.28 }
          ];

      for (var i = 0; i < notes.length; i++) {
        var n = notes[i];
        var osc = ctx.createOscillator();
        var gain = ctx.createGain();
        osc.type = 'sine';
        osc.frequency.setValueAtTime(n.freq, now + n.start);
        gain.gain.setValueAtTime(0.001, now + n.start);
        gain.gain.exponentialRampToValueAtTime(0.28, now + n.start + 0.02);
        gain.gain.exponentialRampToValueAtTime(0.001, now + n.start + n.dur);
        osc.connect(gain);
        gain.connect(ctx.destination);
        osc.start(now + n.start);
        osc.stop(now + n.start + n.dur + 0.02);
      }

      setTimeout(function () {
        ctx.close().catch(function () {});
      }, 800);
    } catch (_err) {
      // Ignore Web Audio errors
    }
  }

  function playAlertSound(dataUrl, kind) {
    if (dataUrl) {
      try {
        var audio = new Audio(dataUrl);
        audio.volume = 0.85;
        audio.play().catch(function () {
          playBuiltInChime(kind);
        });
        return;
      } catch (_err) {
        // Fallback
      }
    }
    playBuiltInChime(kind);
  }

  function formatDuration(minutes) {
    var t = tr();
    var total = Math.max(0, Number(minutes) || 0);
    var h = Math.floor(total / 60);
    var m = total % 60;
    var uH = t.unitHour || 'год';
    var uM = t.unitMin || 'хв';
    if (h > 0 && m > 0) return h + ' ' + uH + ' ' + m + ' ' + uM;
    if (h > 0) return h + ' ' + uH;
    return m + ' ' + uM;
  }

  function formatLocalTime(isoString) {
    if (!isoString) return '—';
    try {
      var d = new Date(isoString);
      return d.toLocaleString(state.lang === 'en' ? 'en-GB' : 'uk-UA', {
        day: '2-digit',
        month: '2-digit',
        year: 'numeric',
        hour: '2-digit',
        minute: '2-digit',
        second: '2-digit'
      });
    } catch (_e) {
      return String(isoString);
    }
  }

  function getCurrentKyivHour() {
    var candidates = ['Europe/Kyiv', 'Europe/Kiev'];
    for (var i = 0; i < candidates.length; i++) {
      try {
        var str = new Intl.DateTimeFormat('en-GB', {
          timeZone: candidates[i],
          hour: '2-digit',
          hour12: false
        }).format(new Date());
        var n = Number(str);
        return n === 24 ? 0 : n;
      } catch (_e) {
        // Fallback
      }
    }
    return new Date().getHours();
  }

  function getSlotIconSvg(slotState) {
    if (slotState === 'no') {
      return '<svg viewBox="0 0 24 24" width="18" height="18" aria-hidden="true">' +
        '<path d="M13 2L6 13h5l-1 9 8-11h-5l0-9z" fill="currentColor"/>' +
        '<line x1="4" y1="4" x2="20" y2="20" stroke="currentColor" stroke-width="2.4" stroke-linecap="round"/>' +
        '</svg>';
    }
    if (slotState === 'first') {
      return '<svg viewBox="0 0 24 24" width="18" height="18" aria-hidden="true">' +
        '<path d="M13 2L6 13h5l-1 9 8-11h-5l0-9z" fill="currentColor"/>' +
        '<path d="M13 2L13 11h5l-8 11 1-9" fill="#ffd500"/>' +
        '</svg>';
    }
    if (slotState === 'second') {
      return '<svg viewBox="0 0 24 24" width="18" height="18" aria-hidden="true">' +
        '<path d="M13 2L6 13h5l-1 9 8-11h-5l0-9z" fill="currentColor"/>' +
        '<path d="M13 2L6 13h5l-1 9" fill="#ffd500"/>' +
        '</svg>';
    }
    if (slotState === 'maybe' || slotState === 'mfirst' || slotState === 'msecond') {
      return '<svg viewBox="0 0 24 24" width="16" height="16" aria-hidden="true">' +
        '<path d="M13 2L6 13h5l-1 9 8-11h-5l0-9z" fill="#94a3b8"/>' +
        '</svg>';
    }
    return '';
  }

  function applyTheme(themeName) {
    var mode = themeName === 'light' ? 'light' : 'dark';
    state.theme = mode;
    document.documentElement.setAttribute('data-theme', mode);
  }

  function setModalTab(tabName) {
    state.activeModalTab = tabName === 'about' ? 'about' : 'settings';
    if (state.activeModalTab === 'about') {
      els.tabBtnSettings.classList.remove('active');
      els.tabBtnSettings.setAttribute('aria-selected', 'false');
      els.tabBtnAbout.classList.add('active');
      els.tabBtnAbout.setAttribute('aria-selected', 'true');
      els.settingsForm.classList.add('hidden');
      els.aboutPanel.classList.remove('hidden');
    } else {
      els.tabBtnAbout.classList.remove('active');
      els.tabBtnAbout.setAttribute('aria-selected', 'false');
      els.tabBtnSettings.classList.add('active');
      els.tabBtnSettings.setAttribute('aria-selected', 'true');
      els.aboutPanel.classList.add('hidden');
      els.settingsForm.classList.remove('hidden');
    }
  }

  function setSyncBanner(stage, message) {
    if (!stage || stage === 'ready') {
      els.syncBanner.classList.add('hidden');
      els.syncBanner.classList.remove('is-verification', 'is-error');
      return;
    }

    els.syncBanner.classList.remove('hidden', 'is-verification', 'is-error');
    els.syncMessage.textContent = message || '';

    if (stage === 'verification') {
      els.syncBanner.classList.add('is-verification');
      els.syncSpinner.classList.remove('hidden');
    } else if (stage === 'error') {
      els.syncBanner.classList.add('is-error');
      els.syncSpinner.classList.add('hidden');
    } else {
      els.syncSpinner.classList.remove('hidden');
    }
  }

  function setLoading(loading) {
    var t = tr();
    state.isLoading = loading;
    els.btnRefresh.disabled = loading || !state.hasConfig;
    var icon = els.btnRefresh.querySelector('.icon-refresh');
    if (icon) {
      if (loading) icon.classList.add('spinning');
      else icon.classList.remove('spinning');
    }
    els.btnRefreshText.textContent = loading ? (t.btnRefreshing || 'Оновлення...') : (t.btnRefresh || 'Оновити');
  }

  // --- Apply UI Language (cities & streets ALWAYS stay Ukrainian!) ---
  function applyStaticTranslations() {
    var t = tr();
    document.documentElement.lang = state.lang;

    els.btnRefreshText.textContent = state.isLoading ? t.btnRefreshing : t.btnRefresh;
    els.btnOpenSite.textContent = t.btnOpenSite;
    els.btnOpenSite.title = t.btnOpenSiteTitle;
    els.btnSettings.textContent = t.btnSettings;
    els.btnSettings.title = t.btnSettingsTitle;

    els.lblAddrCity.textContent = t.labelCity;
    els.lblAddrStreet.textContent = t.labelStreet;
    els.lblAddrHouse.textContent = t.labelHouse;
    els.lblAddrQueue.textContent = t.labelQueue;

    els.scheduleHeading.textContent = t.scheduleTitle;
    els.legendYes.textContent = t.legendYes;
    els.legendNo.textContent = t.legendNo;
    els.legendFirst.textContent = t.legendFirst;
    els.legendSecond.textContent = t.legendSecond;
    els.summaryIntervalsTitle.textContent = t.summaryIntervalsTitle;
    els.summaryDailyTitle.textContent = t.summaryDailyTitle;
    els.lblStatOn.textContent = t.statOn;
    els.lblStatOff.textContent = t.statOff;

    // Modal labels & tabs
    els.tabBtnSettings.textContent = t.tabSettings;
    els.tabBtnAbout.textContent = t.tabAbout;
    els.lblInputRegion.textContent = t.labelRegion;
    els.lblInputLanguage.textContent = t.labelLanguage;
    els.lblInputTheme.textContent = t.labelTheme;
    els.optThemeDark.textContent = t.themeDark;
    els.optThemeLight.textContent = t.themeLight;
    els.lblInputCity.textContent = t.labelInputCity;
    els.inputCity.placeholder = t.placeholderCity;
    els.lblInputStreet.textContent = t.labelInputStreet;
    els.lblInputHouse.textContent = t.labelInputHouse;
    els.inputHouse.placeholder = t.placeholderHouse;
    els.lblInputRefresh.textContent = t.labelRefreshMins;
    els.btnRetryDir.textContent = t.btnRetryDir;
    els.lblDetectedQueue.textContent = (state.detectedGroups && state.detectedGroups.length > 1)
      ? t.detectedGroupsMultiPrefix
      : t.detectedQueuePrefix;
    els.lblDisplayGroupMode.textContent = t.labelDisplayGroupMode;
    els.lblNotifyGroupMode.textContent = t.labelNotifyGroupMode;

    // About tab translations & dynamic version
    var appVer = (state.platformInfo && state.platformInfo.appVersion) || '1.0';
    els.aboutVersionPill.textContent = 'v' + appVer;
    els.aboutCredits.textContent = t.aboutCreatedBy;
    els.lblAboutVersion.textContent = t.aboutVersionLabel;
    els.valAboutVersion.textContent = appVer;
    els.lblAboutCompat.textContent = t.aboutCompatLabel;
    els.valAboutCompat.textContent = t.aboutCompatValue;
    els.btnAboutClose.textContent = t.aboutBtnClose;

    els.lblSectionSystem.textContent = t.sectionSystemTitle;
    els.lblToggleNotify.textContent = t.toggleNotify;
    els.lblNotifyLead.textContent = t.labelNotifyLead;
    els.lblToggleSound.textContent = t.toggleSound;
    els.btnPickSound.textContent = t.btnPickSound;
    els.btnClearSound.textContent = t.btnClearSound;
    els.btnTestNotify.textContent = t.btnTestNotify;
    els.lblToggleRestoreNotify.textContent = t.toggleRestoreNotify;
    els.lblRestoreLead.textContent = t.labelRestoreLead;
    els.lblToggleRestoreSound.textContent = t.toggleRestoreSound;
    els.lblRestoreNotifyGroupMode.textContent = t.labelRestoreGroupMode;
    els.btnPickRestoreSound.textContent = t.btnPickSound;
    els.btnClearRestoreSound.textContent = t.btnClearSound;
    els.btnTestRestoreNotify.textContent = t.btnTestRestoreNotify;
    els.lblToggleTray.textContent = t.toggleMinimizeTray;
    els.lblToggleAutostart.textContent = t.toggleAutoStart;
    els.btnCancelModal.textContent = t.btnCancel;

    var chips = els.notifyOptionsBox.querySelectorAll('.chip-btn');
    for (var i = 0; i < chips.length; i++) {
      chips[i].textContent = chips[i].getAttribute('data-mins') + ' ' + t.unitMin;
    }

    var rChips = els.restoreNotifyOptionsBox.querySelectorAll('.restore-chip-btn');
    for (var j = 0; j < rChips.length; j++) {
      var mVal = rChips[j].getAttribute('data-mins');
      rChips[j].textContent = mVal === '0' ? t.restoreChipNow : (mVal + ' ' + t.unitMin);
    }

    if (state.isSetupRequired) {
      els.settingsTitle.textContent = t.modalFirstRunTitle;
      els.settingsSubtitle.textContent = t.modalFirstRunSubtitle;
      els.btnSaveSettings.textContent = t.btnSaveFirstRun;
    } else {
      els.settingsTitle.textContent = t.modalSettingsTitle;
      els.settingsSubtitle.textContent = t.modalSettingsSubtitle;
      els.btnSaveSettings.textContent = t.btnSaveSettings;
    }

    els.configFileHint.innerHTML = escapeHtml(t.configFileLabel) + ' <code>' + escapeHtml(state.configPath || 'dtek_monitor_settings.json') + '</code>';

    var currentRegVal = els.inputRegion.value || state.activeRegionId;
    populateRegionsDropdown();
    if (currentRegVal) {
      els.inputRegion.value = currentRegVal;
    }
    applyRegionFieldVisibility(state.activeRegionId);
    updateDirStatusBanner();
    syncNotificationControlsUI();
    updateDetectedQueuePreview();
  }

  // --- Autocomplete Engine (always matches Ukrainian names from DTEK!) ---
  function stripGeoPrefix(str) {
    return String(str || '')
      .toLowerCase()
      .replace(/^(м\.|с\.|смт\.?|сел\.|вул\.|пров\.|просп\.|пр-т\.?|пл\.|бульв\.|бул\.|узвіз|дорога|шосе|туп\.|наб\.)\s*/i, '')
      .trim();
  }

  function filterSuggestions(list, query, limit) {
    var maxItems = limit || 60;
    if (!Array.isArray(list) || list.length === 0) return [];
    var q = String(query || '').trim().toLowerCase();
    if (!q) return list.slice(0, maxItems);

    var exact = [];
    var prefixName = [];
    var prefixFull = [];
    var contains = [];

    for (var i = 0; i < list.length; i++) {
      var item = String(list[i] || '');
      var lower = item.toLowerCase();
      var stripped = stripGeoPrefix(lower);

      if (lower === q || stripped === q) {
        exact.push(item);
      } else if (stripped.indexOf(q) === 0) {
        prefixName.push(item);
      } else if (lower.indexOf(q) === 0) {
        prefixFull.push(item);
      } else if (lower.indexOf(q) !== -1) {
        contains.push(item);
      }
    }

    return exact.concat(prefixName, prefixFull, contains).slice(0, maxItems);
  }

  function highlightQuery(text, query) {
    var str = String(text || '');
    var q = String(query || '').trim();
    if (!q) return escapeHtml(str);
    var idx = str.toLowerCase().indexOf(q.toLowerCase());
    if (idx === -1) return escapeHtml(str);
    return (
      escapeHtml(str.slice(0, idx)) +
      '<span class="ac-match">' + escapeHtml(str.slice(idx, idx + q.length)) + '</span>' +
      escapeHtml(str.slice(idx + q.length))
    );
  }

  function createAutocompleteController(options) {
    var inputEl = options.input;
    var listEl = options.list;
    var getItems = options.getItems;
    var getTag = options.getTag || function () { return ''; };
    var getEmptyText = options.getEmptyText || function () { return '—'; };
    var onSelect = options.onSelect;
    var activeIndex = -1;
    var currentItems = [];

    function hide() {
      listEl.classList.add('hidden');
      activeIndex = -1;
    }

    function selectItem(val) {
      inputEl.value = val;
      hide();
      if (onSelect) onSelect(val);
    }

    function render() {
      var rawList = getItems() || [];
      var q = inputEl.value;
      currentItems = filterSuggestions(rawList, q, 60);
      activeIndex = currentItems.length > 0 ? 0 : -1;

      if (currentItems.length === 0) {
        listEl.innerHTML = '<div class="ac-empty">' + escapeHtml(getEmptyText(rawList)) + '</div>';
        listEl.classList.remove('hidden');
        return;
      }

      listEl.innerHTML = currentItems.map(function (item, idx) {
        var tag = getTag(item);
        var tagHtml = tag ? '<span class="ac-tag">' + escapeHtml(tag) + '</span>' : '';
        return '<div class="ac-item' + (idx === activeIndex ? ' is-active' : '') + '" data-idx="' + idx + '" role="option">' +
          '<span>' + highlightQuery(item, q) + '</span>' +
          tagHtml +
          '</div>';
      }).join('');
      listEl.classList.remove('hidden');
    }

    function updateHighlight() {
      var nodes = listEl.querySelectorAll('.ac-item');
      for (var i = 0; i < nodes.length; i++) {
        if (i === activeIndex) {
          nodes[i].classList.add('is-active');
          nodes[i].scrollIntoView({ block: 'nearest' });
        } else {
          nodes[i].classList.remove('is-active');
        }
      }
    }

    listEl.addEventListener('mousedown', function (e) {
      var itemNode = e.target.closest('.ac-item');
      if (!itemNode) return;
      e.preventDefault();
      var idx = Number(itemNode.getAttribute('data-idx'));
      if (!Number.isNaN(idx) && currentItems[idx] !== undefined) {
        selectItem(currentItems[idx]);
      }
    });

    inputEl.addEventListener('focus', function () { render(); });
    inputEl.addEventListener('input', function () {
      render();
      if (options.onInput) options.onInput(inputEl.value);
    });

    inputEl.addEventListener('keydown', function (e) {
      if (listEl.classList.contains('hidden')) {
        if (e.key === 'ArrowDown') {
          e.preventDefault();
          render();
        }
        return;
      }
      if (e.key === 'ArrowDown') {
        e.preventDefault();
        if (currentItems.length > 0) {
          activeIndex = (activeIndex + 1) % currentItems.length;
          updateHighlight();
        }
      } else if (e.key === 'ArrowUp') {
        e.preventDefault();
        if (currentItems.length > 0) {
          activeIndex = (activeIndex - 1 + currentItems.length) % currentItems.length;
          updateHighlight();
        }
      } else if (e.key === 'Enter') {
        if (activeIndex >= 0 && currentItems[activeIndex] !== undefined) {
          e.preventDefault();
          selectItem(currentItems[activeIndex]);
        }
      } else if (e.key === 'Escape') {
        e.preventDefault();
        hide();
      }
    });

    inputEl.addEventListener('blur', function () {
      setTimeout(hide, 140);
    });

    return { render: render, hide: hide };
  }

  function getActiveDir() {
    return state.directoryByRegion[state.activeRegionId] || null;
  }

  function getStreetsForCurrentCity() {
    var dir = getActiveDir();
    if (!dir) return [];
    var region = getRegionMeta(state.activeRegionId);
    if (!region.hasCity) {
      var fixed = region.fixedCity || dir.cities[0];
      return (dir.streetsByCity && dir.streetsByCity[fixed]) || [];
    }
    var cityVal = els.inputCity.value.trim();
    if (!cityVal) return [];
    if (dir.streetsByCity && dir.streetsByCity[cityVal]) {
      return dir.streetsByCity[cityVal];
    }
    var lower = cityVal.toLowerCase();
    for (var i = 0; i < dir.cities.length; i++) {
      if (dir.cities[i].toLowerCase() === lower) {
        return dir.streetsByCity[dir.cities[i]] || [];
      }
    }
    return [];
  }

  function populateMultiGroupSelects(groups, currentDisplayMode, currentNotifyMode, currentRestoreNotifyMode) {
    var t = tr();
    if (!Array.isArray(groups) || groups.length <= 1) {
      els.multiGroupDisplayBox.classList.add('hidden');
      els.multiGroupNotifyBox.classList.add('hidden');
      els.multiGroupRestoreNotifyBox.classList.add('hidden');
      return;
    }

    var allLabels = groups.map(function (g) {
      return formatGroupLabel(g.groupKey, g.groupLabel);
    }).join(' + ');

    var prevDisplay = currentDisplayMode || els.inputDisplayGroupMode.value || 'all';
    var prevNotify = currentNotifyMode || els.inputNotifyGroupMode.value || 'all';
    var prevRestore = currentRestoreNotifyMode || els.inputRestoreNotifyGroupMode.value || 'all';

    els.inputDisplayGroupMode.innerHTML = '';
    var optAllDisp = document.createElement('option');
    optAllDisp.value = 'all';
    optAllDisp.textContent = t.groupModeAllLabel + ' (' + allLabels + ')';
    els.inputDisplayGroupMode.appendChild(optAllDisp);

    els.inputNotifyGroupMode.innerHTML = '';
    var optAllNotif = document.createElement('option');
    optAllNotif.value = 'all';
    optAllNotif.textContent = t.notifyGroupAllOption + ' (' + allLabels + ')';
    els.inputNotifyGroupMode.appendChild(optAllNotif);

    els.inputRestoreNotifyGroupMode.innerHTML = '';
    var optAllRestore = document.createElement('option');
    optAllRestore.value = 'all';
    optAllRestore.textContent = t.notifyGroupAllOption + ' (' + allLabels + ')';
    els.inputRestoreNotifyGroupMode.appendChild(optAllRestore);

    for (var i = 0; i < groups.length; i++) {
      var g = groups[i];
      var lbl = formatGroupLabel(g.groupKey, g.groupLabel);

      var optD = document.createElement('option');
      optD.value = g.groupKey;
      optD.textContent = t.groupModeSinglePrefix + ' ' + lbl;
      els.inputDisplayGroupMode.appendChild(optD);

      var optN = document.createElement('option');
      optN.value = g.groupKey;
      optN.textContent = t.groupModeSinglePrefix + ' ' + lbl;
      els.inputNotifyGroupMode.appendChild(optN);

      var optR = document.createElement('option');
      optR.value = g.groupKey;
      optR.textContent = t.groupModeSinglePrefix + ' ' + lbl;
      els.inputRestoreNotifyGroupMode.appendChild(optR);
    }

    var validKeys = ['all'].concat(groups.map(function (g) { return g.groupKey; }));
    els.inputDisplayGroupMode.value = validKeys.indexOf(prevDisplay) !== -1 ? prevDisplay : 'all';
    els.inputNotifyGroupMode.value = validKeys.indexOf(prevNotify) !== -1 ? prevNotify : 'all';
    els.inputRestoreNotifyGroupMode.value = validKeys.indexOf(prevRestore) !== -1 ? prevRestore : 'all';

    els.multiGroupDisplayBox.classList.remove('hidden');
    els.multiGroupNotifyBox.classList.remove('hidden');
    els.multiGroupRestoreNotifyBox.classList.remove('hidden');
  }

  function updateDetectedQueuePreview() {
    var t = tr();
    var houseVal = els.inputHouse.value.trim();
    var info = state.groupsByHouse[houseVal];
    if (!info && houseVal) {
      var lower = houseVal.toLowerCase();
      var keys = Object.keys(state.groupsByHouse);
      for (var i = 0; i < keys.length; i++) {
        if (keys[i].toLowerCase() === lower) {
          info = state.groupsByHouse[keys[i]];
          break;
        }
      }
    }

    var groupsList = [];
    if (info && Array.isArray(info.groups) && info.groups.length > 0) {
      groupsList = info.groups;
    } else if (info && info.groupKey) {
      groupsList = [{ groupKey: info.groupKey, groupLabel: info.groupLabel }];
    } else if (
      state.data &&
      Array.isArray(state.data.groups) &&
      state.data.groups.length > 1 &&
      state.data.address &&
      state.data.address.house === houseVal &&
      state.data.address.street === els.inputStreet.value.trim()
    ) {
      groupsList = state.data.groups;
    }

    state.detectedGroups = groupsList;

    if (groupsList.length > 0) {
      state.selectedGroupKey = groupsList[0].groupKey;
      els.lblDetectedQueue.textContent = groupsList.length > 1
        ? t.detectedGroupsMultiPrefix
        : t.detectedQueuePrefix;
      els.detectedQueueLabel.textContent = groupsList.map(function (g) {
        return formatGroupLabel(g.groupKey, g.groupLabel);
      }).join(' / ');
      els.detectedQueueBox.classList.remove('hidden');
      populateMultiGroupSelects(groupsList, null, null);
    } else if (state.selectedGroupKey && houseVal) {
      els.lblDetectedQueue.textContent = t.detectedQueuePrefix;
      els.detectedQueueLabel.textContent = formatGroupLabel(state.selectedGroupKey, '');
      els.detectedQueueBox.classList.remove('hidden');
      populateMultiGroupSelects([], null, null);
    } else {
      els.detectedQueueBox.classList.add('hidden');
      populateMultiGroupSelects([], null, null);
    }
  }

  async function loadHousesForSelectedStreet(regionId, city, street, openDropdownAfter) {
    var t = tr();
    var region = getRegionMeta(regionId);
    var cleanCity = region.hasCity ? String(city || '').trim() : region.fixedCity;
    var cleanStreet = String(street || '').trim();
    if (!cleanStreet || (region.hasCity && !cleanCity)) {
      state.houses = [];
      state.groupsByHouse = {};
      state.housesLoadedKey = '';
      els.housesHint.textContent = '';
      updateDetectedQueuePreview();
      return;
    }

    var key = regionId + '||' + cleanCity + '||' + cleanStreet;
    if (state.housesLoadedKey === key && state.houses.length > 0) {
      updateDetectedQueuePreview();
      if (openDropdownAfter) houseAc.render();
      return;
    }

    var seq = ++state.housesReqSeq;
    els.housesHint.textContent = t.housesLoadingHint;
    state.houses = [];
    state.groupsByHouse = {};

    try {
      var resp = await window.dtekApi.getHousesForStreet(regionId, cleanCity, cleanStreet);
      if (seq !== state.housesReqSeq) return;
      if (resp && resp.ok && Array.isArray(resp.houses) && resp.houses.length > 0) {
        state.houses = resp.houses;
        state.groupsByHouse = resp.groupsByHouse || {};
        state.housesLoadedKey = key;
        els.housesHint.textContent = tr().housesFoundHint + ' ' + resp.houses.length;
        updateDetectedQueuePreview();
        if (openDropdownAfter && document.activeElement === els.inputHouse) {
          houseAc.render();
        }
      } else {
        state.housesLoadedKey = '';
        els.housesHint.textContent = tr().housesNotFoundHint;
      }
    } catch (_err) {
      if (seq !== state.housesReqSeq) return;
      els.housesHint.textContent = tr().housesErrorHint;
    }
  }

  function applyRegionFieldVisibility(regionId) {
    var t = tr();
    var region = getRegionMeta(regionId);
    if (region.hasCity) {
      els.cityFieldGroup.classList.remove('hidden');
      els.inputCity.required = true;
      els.inputStreet.placeholder = els.inputCity.value.trim()
        ? t.placeholderStreetType
        : t.placeholderStreetSelectCity;
    } else {
      els.cityFieldGroup.classList.add('hidden');
      els.inputCity.required = false;
      els.inputCity.value = region.fixedCity || 'м. Київ';
      els.inputStreet.placeholder = t.placeholderStreetKyiv;
    }
  }

  function updateDirStatusBanner() {
    var t = tr();
    var regionId = state.activeRegionId;
    var region = getRegionMeta(regionId);
    var cached = state.directoryByRegion[regionId];

    if (cached) {
      els.dirStatus.classList.remove('is-error');
      els.dirStatus.classList.add('is-ready');
      els.dirSpinner.classList.add('hidden');
      els.btnRetryDir.classList.add('hidden');
      var countText = region.hasCity
        ? cached.cities.length + ' ' + t.dirCitiesUnit
        : getStreetsForCurrentCity().length + ' ' + t.dirStreetsUnit;
      els.dirStatusText.textContent = region.name + ': ' + t.dirLoaded + ' (' + countText + ')';
    } else if (state.directoryLoadingRegion === regionId) {
      els.dirStatus.classList.remove('is-ready', 'is-error');
      els.dirSpinner.classList.remove('hidden');
      els.btnRetryDir.classList.add('hidden');
      els.dirStatusText.textContent = t.dirLoading + ' ' + region.name + '...';
    }
  }

  async function loadRegionDirectory(regionId, forceNetwork) {
    state.activeRegionId = regionId;
    applyRegionFieldVisibility(regionId);
    var region = getRegionMeta(regionId);
    var t = tr();

    var cached = !forceNetwork ? state.directoryByRegion[regionId] : null;
    if (cached) {
      updateDirStatusBanner();
      return;
    }

    state.directoryLoadingRegion = regionId;
    updateDirStatusBanner();

    try {
      var resp = await window.dtekApi.loadAddressDirectory(regionId, forceNetwork);
      if (state.activeRegionId !== regionId) return;
      if (resp && resp.ok && Array.isArray(resp.cities) && resp.cities.length > 0) {
        state.directoryByRegion[regionId] = {
          hasCity: resp.hasCity,
          cities: resp.cities,
          streetsByCity: resp.streetsByCity || {}
        };
        updateDirStatusBanner();

        if (document.activeElement === els.inputCity && region.hasCity) {
          cityAc.render();
        } else if (document.activeElement === els.inputStreet) {
          streetAc.render();
        }

        if (els.inputStreet.value.trim() && (!region.hasCity || els.inputCity.value.trim())) {
          loadHousesForSelectedStreet(regionId, els.inputCity.value.trim(), els.inputStreet.value.trim(), false);
        }
      } else {
        throw new Error((resp && resp.error) || 'Empty directory');
      }
    } catch (_err) {
      if (state.activeRegionId !== regionId) return;
      els.dirStatus.classList.add('is-error');
      els.dirSpinner.classList.add('hidden');
      els.btnRetryDir.classList.remove('hidden');
      els.dirStatusText.textContent = tr().dirError;
    } finally {
      if (state.directoryLoadingRegion === regionId) {
        state.directoryLoadingRegion = null;
      }
    }
  }

  var cityAc = createAutocompleteController({
    input: els.inputCity,
    list: els.acCityList,
    getItems: function () {
      var dir = getActiveDir();
      return dir ? dir.cities : [];
    },
    getEmptyText: function () {
      var t = tr();
      return state.directoryLoadingRegion === state.activeRegionId ? t.acCityLoading : t.acCityEmpty;
    },
    onInput: function () {
      state.houses = [];
      state.groupsByHouse = {};
      state.housesLoadedKey = '';
      els.housesHint.textContent = '';
      var streets = getStreetsForCurrentCity();
      var t = tr();
      els.inputStreet.placeholder = streets.length > 0
        ? t.placeholderStreetType + ' (' + streets.length + ')'
        : t.placeholderStreetSelectCity;
    },
    onSelect: function (cityVal) {
      els.inputStreet.value = '';
      els.inputHouse.value = '';
      state.houses = [];
      state.groupsByHouse = {};
      state.housesLoadedKey = '';
      state.selectedGroupKey = '';
      els.housesHint.textContent = '';
      els.detectedQueueBox.classList.add('hidden');
      var dir = getActiveDir();
      var streets = (dir && dir.streetsByCity && dir.streetsByCity[cityVal]) || [];
      var t = tr();
      els.inputStreet.placeholder = streets.length > 0
        ? t.placeholderStreetType + ' (' + streets.length + ')'
        : t.placeholderStreetType;
      els.inputStreet.focus();
    }
  });

  var streetAc = createAutocompleteController({
    input: els.inputStreet,
    list: els.acStreetList,
    getItems: function () { return getStreetsForCurrentCity(); },
    getEmptyText: function (rawList) {
      var t = tr();
      var region = getRegionMeta(state.activeRegionId);
      if (region.hasCity && !els.inputCity.value.trim()) return t.acStreetNeedCity;
      if (state.directoryLoadingRegion === state.activeRegionId) return t.acStreetLoading;
      if (rawList.length === 0) return t.acStreetPickCity;
      return t.acStreetEmpty;
    },
    onInput: function () {
      state.houses = [];
      state.groupsByHouse = {};
      state.housesLoadedKey = '';
      els.housesHint.textContent = '';
    },
    onSelect: function (streetVal) {
      els.inputHouse.value = '';
      state.selectedGroupKey = '';
      els.detectedQueueBox.classList.add('hidden');
      els.inputHouse.focus();
      loadHousesForSelectedStreet(state.activeRegionId, els.inputCity.value.trim(), streetVal, true);
    }
  });

  var houseAc = createAutocompleteController({
    input: els.inputHouse,
    list: els.acHouseList,
    getItems: function () { return state.houses; },
    getTag: function (houseVal) {
      var g = state.groupsByHouse[houseVal];
      return g ? formatGroupLabel(g.groupKey, g.groupLabel) : '';
    },
    getEmptyText: function () {
      var t = tr();
      if (!els.inputStreet.value.trim()) return t.acHouseNeedStreet;
      if (els.housesHint.textContent === t.housesLoadingHint) return t.acHouseLoading;
      return t.acHouseEmpty;
    },
    onInput: function () { updateDetectedQueuePreview(); },
    onSelect: function () { updateDetectedQueuePreview(); }
  });

  els.inputHouse.addEventListener('focus', function () {
    var region = getRegionMeta(state.activeRegionId);
    var c = region.hasCity ? els.inputCity.value.trim() : region.fixedCity;
    var s = els.inputStreet.value.trim();
    if (s && (!region.hasCity || c) && state.housesLoadedKey !== (state.activeRegionId + '||' + c + '||' + s)) {
      loadHousesForSelectedStreet(state.activeRegionId, c, s, true);
    }
  });

  // --- Notification Settings UI Helpers ---
  function syncNotificationControlsUI() {
    var t = tr();
    var enabled = els.inputNotifyEnabled.checked;
    if (enabled) els.notifyOptionsBox.classList.remove('hidden');
    else els.notifyOptionsBox.classList.add('hidden');

    var soundOn = els.inputSoundEnabled.checked;
    if (soundOn) els.soundPickerRow.classList.remove('hidden');
    else els.soundPickerRow.classList.add('hidden');

    var curMins = String(els.inputNotifyMins.value || '').trim();
    var chips = els.notifyOptionsBox.querySelectorAll('.chip-btn');
    for (var i = 0; i < chips.length; i++) {
      if (chips[i].getAttribute('data-mins') === curMins) {
        chips[i].classList.add('is-selected');
      } else {
        chips[i].classList.remove('is-selected');
      }
    }

    if (state.selectedSoundFile) {
      els.soundFileLabel.textContent = getFileBasename(state.selectedSoundFile);
      els.soundFileLabel.title = state.selectedSoundFile;
      els.btnClearSound.classList.remove('hidden');
    } else {
      els.soundFileLabel.textContent = t.soundDefaultLabel;
      els.soundFileLabel.title = t.soundDefaultTitle;
      els.btnClearSound.classList.add('hidden');
    }

    // Separate Power-ON (restoration) notification controls
    var restoreEnabled = els.inputRestoreNotifyEnabled.checked;
    if (restoreEnabled) els.restoreNotifyOptionsBox.classList.remove('hidden');
    else els.restoreNotifyOptionsBox.classList.add('hidden');

    var restoreSoundOn = els.inputRestoreSoundEnabled.checked;
    if (restoreSoundOn) els.restoreSoundPickerRow.classList.remove('hidden');
    else els.restoreSoundPickerRow.classList.add('hidden');

    var curRestoreMins = String(els.inputRestoreNotifyMins.value || '').trim();
    var rChips = els.restoreNotifyOptionsBox.querySelectorAll('.restore-chip-btn');
    for (var r = 0; r < rChips.length; r++) {
      if (rChips[r].getAttribute('data-mins') === curRestoreMins) {
        rChips[r].classList.add('is-selected');
      } else {
        rChips[r].classList.remove('is-selected');
      }
    }

    if (state.selectedRestoreSoundFile) {
      els.restoreSoundFileLabel.textContent = getFileBasename(state.selectedRestoreSoundFile);
      els.restoreSoundFileLabel.title = state.selectedRestoreSoundFile;
      els.btnClearRestoreSound.classList.remove('hidden');
    } else {
      els.restoreSoundFileLabel.textContent = t.soundRestoreDefaultLabel;
      els.restoreSoundFileLabel.title = t.soundRestoreDefaultTitle;
      els.btnClearRestoreSound.classList.add('hidden');
    }
  }

  function getActiveDisplayMode() {
    var data = state.data;
    if (!data || !data.hasMultipleGroups || !Array.isArray(data.groups) || data.groups.length <= 1) {
      return 'all';
    }
    var mode = (state.config && state.config.displayGroupMode) || 'all';
    if (mode === 'all') return 'all';
    var exists = data.groups.some(function (g) { return g.groupKey === mode; });
    return exists ? mode : 'all';
  }

  function getVisibleGroupSchedules(dayObj) {
    if (!dayObj) return [];
    var all = (Array.isArray(dayObj.groupSchedules) && dayObj.groupSchedules.length > 0)
      ? dayObj.groupSchedules
      : [{
          groupKey: (state.data && state.data.groupKey) || '',
          groupLabel: (state.data && state.data.groupLabel) || '',
          slots: dayObj.slots || [],
          outageIntervals: dayObj.outageIntervals || [],
          stats: dayObj.stats || { onMinutes: 0, offMinutes: 0 }
        }];
    var mode = getActiveDisplayMode();
    if (mode === 'all') return all;
    var filtered = all.filter(function (gs) { return gs.groupKey === mode; });
    return filtered.length > 0 ? filtered : [all[0]];
  }

  function getEffectiveTransition() {
    var data = state.data;
    if (!data) return null;
    var mode = getActiveDisplayMode();
    if (mode !== 'all' && data.transitionsByGroup && data.transitionsByGroup[mode]) {
      return data.transitionsByGroup[mode];
    }
    return data.nextTransition || null;
  }

  // --- Main Screen Rendering ---
  function renderAddressBar() {
    var t = tr();
    var cfg = state.config || {};
    var regionId = (state.data && state.data.region && state.data.region.id) || cfg.region || null;
    var region = regionId ? getRegionMeta(regionId) : null;

    els.brandSubtitle.textContent = region ? region.operator : t.brandSubtitleDefault;

    var addr = (state.data && state.data.address) ? state.data.address : cfg;
    els.addrCity.textContent = addr.city || '—';
    els.addrStreet.textContent = addr.street || '—';
    els.addrHouse.textContent = addr.house || '—';

    if (state.data && state.data.hasMultipleGroups && Array.isArray(state.data.groups)) {
      var mode = getActiveDisplayMode();
      if (mode === 'all') {
        els.addrQueue.textContent = state.data.groups.map(function (g) {
          return formatGroupLabel(g.groupKey, g.groupLabel);
        }).join(' / ');
      } else {
        var foundG = state.data.groups.find(function (g) { return g.groupKey === mode; });
        els.addrQueue.textContent = formatGroupLabel(foundG ? foundG.groupKey : mode, foundG ? foundG.groupLabel : '');
      }
    } else {
      var gKey = (state.data && state.data.groupKey) || cfg.fallbackGroup || '';
      var gLbl = (state.data && state.data.groupLabel) || '';
      els.addrQueue.textContent = formatGroupLabel(gKey, gLbl);
    }
  }

  function renderStatusCard() {
    var t = tr();
    var data = state.data;
    els.statusCard.classList.remove('status-outage', 'status-ok', 'status-neutral');

    if (!state.hasConfig) {
      els.statusCard.classList.add('status-neutral');
      els.statusTitle.textContent = t.statusNeedAddressTitle;
      els.statusDetails.innerHTML = '<p>' + escapeHtml(t.statusNeedAddressBody) + ' <strong>dtek_monitor_settings.json</strong>.</p>';
      els.statusMeta.textContent = '';
      els.nextTransitionPill.classList.add('hidden');
      return;
    }

    if (!data) {
      els.statusCard.classList.add('status-neutral');
      els.statusTitle.textContent = t.statusLoadingTitle;
      els.statusDetails.innerHTML = '<p>' + escapeHtml(t.statusLoadingBody) + '</p>';
      els.statusMeta.textContent = '';
      els.nextTransitionPill.classList.add('hidden');
      return;
    }

    var outage = data.currentOutage || {};
    var transition = getEffectiveTransition();

    if (outage.isOutage) {
      els.statusCard.classList.add('status-outage');
      els.statusTitle.textContent = t.statusOutageTitle;
      var lines = [];
      if (outage.reason) {
        lines.push('<p>' + escapeHtml(t.statusReason) + ' <strong>' + escapeHtml(outage.reason) + '</strong></p>');
      }
      if (outage.startDate) {
        lines.push('<p>' + escapeHtml(t.statusStartTime) + ' <strong>' + escapeHtml(outage.startDate) + '</strong></p>');
      }
      if (outage.endDate) {
        lines.push('<p>' + escapeHtml(t.statusRestoreTime) + ' <strong>' + escapeHtml(outage.endDate) + '</strong></p>');
      } else if (transition && transition.nextChangeTime && transition.nextAction === 'restore') {
        lines.push('<p>' + escapeHtml(t.statusRestoreBySchedule) + ' <strong>' + escapeHtml(transition.nextChangeTime) + '</strong></p>');
      }
      els.statusDetails.innerHTML = lines.join('');
      els.statusMeta.textContent = outage.updateTimestamp
        ? t.statusUpdatedAt + ' ' + outage.updateTimestamp
        : '';
    } else {
      els.statusCard.classList.add(transition && transition.schedulePowerOffNow ? 'status-outage' : 'status-ok');
      els.statusTitle.textContent = t.statusOkTitle;
      var okLines = [];
      if (transition && transition.schedulePowerOffNow) {
        var schedMsg = transition.nextChangeTime
          ? String(t.statusScheduleOffNow || '').replace('{time}', transition.nextChangeTime)
          : String(t.statusScheduleOffNowNoEnd || '');
        okLines.push('<p>' + escapeHtml(schedMsg) + '</p>');
        if (transition.nextOutageTime) {
          var nextDayHint = transition.nextOutageIsTomorrow ? t.statusTomorrowWord : '';
          okLines.push(
            '<p>' + escapeHtml(t.statusFollowingOutage) + ' <strong>' +
            escapeHtml(t.statusAt) + ' ' + escapeHtml(transition.nextOutageTime) + escapeHtml(nextDayHint) +
            '</strong> (' + escapeHtml(t.statusIn) + ' ' + escapeHtml(formatDuration(transition.minutesUntilNextOutage)) + ')</p>'
          );
        }
      } else if (transition && transition.nextChangeTime && transition.nextAction === 'outage') {
        var dayHint = transition.nextChangeIsTomorrow ? t.statusTomorrowWord : '';
        okLines.push(
          '<p>' + escapeHtml(t.statusNextOutage) + ' <strong>' +
          escapeHtml(t.statusAt) + ' ' + escapeHtml(transition.nextChangeTime) + escapeHtml(dayHint) +
          '</strong> (' + escapeHtml(t.statusIn) + ' ' + escapeHtml(formatDuration(transition.minutesUntilChange)) + ')</p>'
        );
      } else {
        okLines.push('<p>' + escapeHtml(t.statusNoOutagesSoon) + '</p>');
      }
      els.statusDetails.innerHTML = okLines.join('');
      els.statusMeta.textContent = outage.updateTimestamp
        ? t.statusUpdatedAt + ' ' + outage.updateTimestamp
        : '';
    }

    if (transition && transition.nextChangeTime) {
      els.nextTransitionPill.classList.remove('hidden', 'is-off');
      if (transition.schedulePowerOffNow) {
        els.nextTransitionPill.classList.add('is-off');
        els.nextTransitionPill.textContent = t.pillRestoreAt + ' ' + transition.nextChangeTime + ' (' + t.statusIn + ' ' + formatDuration(transition.minutesUntilChange) + ')';
      } else {
        var tomorrowTag = transition.nextChangeIsTomorrow ? t.statusTomorrowWord : '';
        els.nextTransitionPill.textContent = t.pillNextOutageAt + ' ' + transition.nextChangeTime + tomorrowTag + ' (' + t.statusIn + ' ' + formatDuration(transition.minutesUntilChange) + ')';
      }
    } else {
      els.nextTransitionPill.classList.add('hidden');
    }
  }

  function renderWarnings() {
    var warnings = (state.data && Array.isArray(state.data.warnings)) ? state.data.warnings : [];
    if (warnings.length === 0) {
      els.warningsBox.classList.add('hidden');
      els.warningsBox.innerHTML = '';
      return;
    }
    els.warningsBox.classList.remove('hidden');
    els.warningsBox.innerHTML = warnings.map(function (w) {
      return '<div>' + escapeHtml(w) + '</div>';
    }).join('');
  }

  function renderGroupSwitcher() {
    var t = tr();
    var data = state.data;
    if (!data || !data.hasMultipleGroups || !Array.isArray(data.groups) || data.groups.length <= 1) {
      els.groupSwitcher.classList.add('hidden');
      els.groupSwitcher.innerHTML = '';
      return;
    }

    var activeMode = getActiveDisplayMode();
    els.groupSwitcher.innerHTML = '';

    var options = [{ key: 'all', label: t.groupModeAllShort }];
    for (var i = 0; i < data.groups.length; i++) {
      options.push({
        key: data.groups[i].groupKey,
        label: formatGroupLabel(data.groups[i].groupKey, data.groups[i].groupLabel)
      });
    }

    for (var j = 0; j < options.length; j++) {
      (function (opt) {
        var btn = document.createElement('button');
        btn.type = 'button';
        btn.className = 'group-switch-btn' + (opt.key === activeMode ? ' active' : '');
        btn.textContent = opt.label;
        btn.addEventListener('click', async function () {
          if (!state.config) return;
          state.config.displayGroupMode = opt.key;
          var saved = await window.dtekApi.saveConfig(state.config);
          if (saved && saved.config) state.config = saved.config;
          renderAddressBar();
          renderStatusCard();
          renderScheduleTable();
        });
        els.groupSwitcher.appendChild(btn);
      })(options[j]);
    }

    els.groupSwitcher.classList.remove('hidden');
  }

  function renderScheduleTable() {
    var t = tr();
    var data = state.data;
    renderGroupSwitcher();

    if (!data || !Array.isArray(data.days) || data.days.length === 0) {
      els.dayTabs.innerHTML = '';
      els.scheduleUpdatedText.textContent = t.scheduleUpdatedPrefix + ' —';
      els.tableHeadRow.innerHTML = '<th class="col-label">' + t.colTimeSlotsHtml + '</th>';
      els.tableBody.innerHTML = '<tr><td class="col-label-cell">—</td></tr>';
      els.intervalsList.innerHTML = '<span class="muted">' + escapeHtml(t.summaryNoData) + '</span>';
      els.statOnTime.textContent = '—';
      els.statOffTime.textContent = '—';
      return;
    }

    if (state.selectedDayIndex >= data.days.length) {
      state.selectedDayIndex = 0;
    }

    els.dayTabs.innerHTML = '';
    for (var i = 0; i < data.days.length; i++) {
      (function (idx) {
        var day = data.days[idx];
        var label = day.dateStr;
        if (day.isToday) label = t.tabToday + ' ' + day.dateStr;
        else if (day.isTomorrow) label = t.tabTomorrow + ' ' + day.dateStr;

        var btn = document.createElement('button');
        btn.type = 'button';
        btn.className = 'day-tab' + (idx === state.selectedDayIndex ? ' active' : '');
        btn.setAttribute('role', 'tab');
        btn.setAttribute('aria-selected', idx === state.selectedDayIndex ? 'true' : 'false');
        btn.innerHTML =
          '<svg viewBox="0 0 24 24" width="15" height="15" aria-hidden="true">' +
          '<path d="M13 2L6 13h5l-1 9 8-11h-5l0-9z" fill="currentColor"/>' +
          '<line x1="4" y1="4" x2="20" y2="20" stroke="currentColor" stroke-width="2.2" stroke-linecap="round"/>' +
          '</svg>' +
          '<span>' + escapeHtml(label) + '</span>';
        btn.addEventListener('click', function () {
          state.selectedDayIndex = idx;
          renderScheduleTable();
        });
        els.dayTabs.appendChild(btn);
      })(i);
    }

    els.scheduleUpdatedText.textContent = t.scheduleUpdatedPrefix + ' ' + (data.factUpdatedAt || '—');

    var activeDay = data.days[state.selectedDayIndex];
    var currentHour = activeDay.isToday ? getCurrentKyivHour() : -1;
    var visibleGroups = getVisibleGroupSchedules(activeDay);
    var headerSlots = (visibleGroups[0] && visibleGroups[0].slots) || activeDay.slots || [];

    var headHtml = '<th class="col-label">' + t.colTimeSlotsHtml + '</th>';
    for (var h = 0; h < headerSlots.length; h++) {
      var hSlot = headerSlots[h];
      var hNowCls = (h === currentHour) ? ' is-now' : '';
      headHtml += '<th class="hour-head' + hNowCls + '">' +
        '<span class="hour-head-label">' + escapeHtml(hSlot.label) + '</span>' +
        '</th>';
    }
    els.tableHeadRow.innerHTML = headHtml;

    var rowsHtml = '';
    for (var g = 0; g < visibleGroups.length; g++) {
      var gs = visibleGroups[g];
      var groupCellText = formatGroupLabel(gs.groupKey, gs.groupLabel);
      var rowCells = '<td class="col-label-cell">' + escapeHtml(groupCellText) + '</td>';
      var slots = gs.slots || [];
      for (var s = 0; s < slots.length; s++) {
        var slot = slots[s];
        var isNow = (s === currentHour);
        var nowCls = isNow ? ' is-now' : '';
        var tooltip = groupCellText + ' • ' + slot.startTime + ' – ' + slot.endTime + ': ' + getSlotStateLabel(slot.state);
        rowCells += '<td class="slot-cell' + nowCls + '" title="' + escapeHtml(tooltip) + '">' +
          '<div class="slot-inner slot-' + escapeHtml(slot.state) + '">' +
          getSlotIconSvg(slot.state) +
          '</div>' +
          '</td>';
      }
      rowsHtml += '<tr>' + rowCells + '</tr>';
    }
    els.tableBody.innerHTML = rowsHtml;

    // Outage intervals & stats (single vs multi-group view)
    if (visibleGroups.length === 1) {
      var single = visibleGroups[0];
      if (!single.outageIntervals || single.outageIntervals.length === 0) {
        els.intervalsList.innerHTML = '<span class="interval-none">' + escapeHtml(t.summaryNoOutagesDay) + '</span>';
      } else {
        els.intervalsList.innerHTML = single.outageIntervals.map(function (iv) {
          return '<div class="interval-chip">' +
            '<span>' + escapeHtml(iv.start) + ' – ' + escapeHtml(iv.end) + '</span>' +
            '<span class="interval-duration">(' + escapeHtml(formatDuration(iv.durationMinutes)) + ')</span>' +
            '</div>';
        }).join('');
      }
      els.statOnTime.textContent = formatDuration(single.stats && single.stats.onMinutes);
      els.statOffTime.textContent = formatDuration(single.stats && single.stats.offMinutes);
    } else {
      els.intervalsList.innerHTML = visibleGroups.map(function (grp) {
        var gName = formatGroupLabel(grp.groupKey, grp.groupLabel);
        var chipsHtml = (!grp.outageIntervals || grp.outageIntervals.length === 0)
          ? '<span class="interval-none">' + escapeHtml(t.summaryNoOutagesDay) + '</span>'
          : grp.outageIntervals.map(function (iv) {
              return '<div class="interval-chip">' +
                '<span>' + escapeHtml(iv.start) + ' – ' + escapeHtml(iv.end) + '</span>' +
                '<span class="interval-duration">(' + escapeHtml(formatDuration(iv.durationMinutes)) + ')</span>' +
                '</div>';
            }).join('');
        return '<div class="intervals-group-block">' +
          '<div class="intervals-group-title">' + escapeHtml(gName) + '</div>' +
          '<div class="intervals-group-chips">' + chipsHtml + '</div>' +
          '</div>';
      }).join('');

      els.statOnTime.textContent = visibleGroups.map(function (grp) {
        return formatGroupLabel(grp.groupKey, grp.groupLabel).replace(/^(Черга|Queue)\s+/i, '') + ': ' + formatDuration(grp.stats && grp.stats.onMinutes);
      }).join(' | ');
      els.statOffTime.textContent = visibleGroups.map(function (grp) {
        return formatGroupLabel(grp.groupKey, grp.groupLabel).replace(/^(Черга|Queue)\s+/i, '') + ': ' + formatDuration(grp.stats && grp.stats.offMinutes);
      }).join(' | ');
    }
  }

  function renderFooter() {
    var t = tr();
    var syncedText = (state.data && state.data.fetchedAt)
      ? formatLocalTime(state.data.fetchedAt)
      : '—';
    els.footerSyncInfo.textContent = t.footerLastSync + ' ' + syncedText;

    var cfg = state.config || {};
    var refreshMins = cfg.refreshMinutes || 10;
    var parts = [t.footerAutoRefresh + ' ' + refreshMins + ' ' + t.unitMin];
    if (cfg.notificationsEnabled) {
      parts.push(t.footerNotifyOn + ' ' + (cfg.notifyMinutesBefore || 10) + ' ' + t.unitMin);
    } else {
      parts.push(t.footerNotifyOff);
    }
    if (cfg.minimizeToTray !== false) {
      parts.push(t.footerTrayOn);
    }
    if (cfg.autoStart) {
      parts.push(t.footerAutoStartOn);
    }
    els.footerPlatformInfo.textContent = parts.join(' • ');
  }

  function renderAll() {
    applyStaticTranslations();
    renderAddressBar();
    renderStatusCard();
    renderWarnings();
    renderScheduleTable();
    renderFooter();
  }

  async function triggerRefresh(customConfig, forceReload) {
    if (state.isLoading) return;
    if (!customConfig && !state.hasConfig) {
      openSettingsModal(true);
      return;
    }
    setLoading(true);
    setSyncBanner('loading', tr().syncUpdating);
    try {
      var resp = await window.dtekApi.refreshSchedule(customConfig, Boolean(forceReload));
      if (resp && resp.ok && resp.data) {
        state.data = resp.data;
        if (resp.config) state.config = resp.config;
        if (resp.configPath) state.configPath = resp.configPath;
        state.hasConfig = true;
        var todayIdx = state.data.days.findIndex(function (d) { return d.isToday; });
        if (todayIdx >= 0) {
          state.selectedDayIndex = todayIdx;
        }
        setSyncBanner('ready', '');
        renderAll();
      } else if (resp && resp.needsSetup) {
        setSyncBanner('ready', '');
        openSettingsModal(true);
      } else {
        setSyncBanner('error', (resp && resp.error) || tr().syncErrorFallback);
      }
    } catch (err) {
      setSyncBanner('error', err && err.message ? err.message : String(err));
    } finally {
      setLoading(false);
    }
  }

  function populateRegionsDropdown() {
    els.inputRegion.innerHTML = '';
    for (var i = 0; i < state.regions.length; i++) {
      var r = getRegionMeta(state.regions[i].id);
      var opt = document.createElement('option');
      opt.value = r.id;
      opt.textContent = r.name + ' (' + r.operator + ')';
      els.inputRegion.appendChild(opt);
    }
  }

  function openSettingsModal(isRequiredFirstRun) {
    state.isSetupRequired = Boolean(isRequiredFirstRun);
    var cfg = state.config || {};

    if (state.isSetupRequired) {
      els.settingsSubtitle.classList.remove('hidden');
      els.btnCloseModal.classList.add('hidden');
      els.btnCancelModal.classList.add('hidden');
    } else {
      els.settingsSubtitle.classList.remove('hidden');
      els.btnCloseModal.classList.remove('hidden');
      els.btnCancelModal.classList.remove('hidden');
    }

    var regionId = cfg.region || 'krem';
    state.activeRegionId = regionId;
    els.inputLanguage.value = state.lang;
    els.inputTheme.value = state.theme;
    els.inputRegion.value = regionId;
    setModalTab('settings');
    if (state.isSetupRequired) {
      els.btnAboutClose.classList.add('hidden');
    } else {
      els.btnAboutClose.classList.remove('hidden');
    }

    els.inputCity.value = cfg.city || '';
    els.inputStreet.value = cfg.street || '';
    els.inputHouse.value = cfg.house || '';
    els.inputRefresh.value = cfg.refreshMinutes || 10;
    state.selectedGroupKey = cfg.fallbackGroup || '';
    els.housesHint.textContent = '';

    // Notifications (outage + separate power-ON), Tray & Autostart
    els.inputNotifyEnabled.checked = cfg.notificationsEnabled !== false;
    els.inputNotifyMins.value = cfg.notifyMinutesBefore || 10;
    els.inputSoundEnabled.checked = cfg.notifySoundEnabled !== false;
    state.selectedSoundFile = cfg.notifySoundFile || '';

    els.inputRestoreNotifyEnabled.checked = Boolean(cfg.restoreNotificationsEnabled);
    els.inputRestoreNotifyMins.value = (cfg.restoreNotifyMinutesBefore === 0 || cfg.restoreNotifyMinutesBefore === '0')
      ? 0
      : (cfg.restoreNotifyMinutesBefore || 10);
    els.inputRestoreSoundEnabled.checked = cfg.restoreNotifySoundEnabled !== false;
    state.selectedRestoreSoundFile = cfg.restoreNotifySoundFile || '';

    els.inputMinimizeTray.checked = cfg.minimizeToTray !== false;
    els.inputAutoStart.checked = Boolean(cfg.autoStart);
    els.testNotifyFeedback.textContent = '';
    els.testRestoreFeedback.textContent = '';

    var knownMultiGroups = (state.data && state.data.hasMultipleGroups && Array.isArray(state.data.groups))
      ? state.data.groups
      : [];
    state.detectedGroups = knownMultiGroups;
    populateMultiGroupSelects(
      knownMultiGroups,
      cfg.displayGroupMode || 'all',
      cfg.notifyGroupMode || 'all',
      cfg.restoreNotifyGroupMode || 'all'
    );

    applyStaticTranslations();
    els.modal.classList.remove('hidden');

    loadRegionDirectory(regionId, false);
  }

  function closeSettingsModal() {
    if (state.isSetupRequired) return;
    // Revert unsaved language or theme preview if user cancels
    var needRerender = false;
    if (state.config && state.config.language && state.lang !== state.config.language) {
      state.lang = state.config.language;
      needRerender = true;
    }
    var savedTheme = (state.config && state.config.theme === 'light') ? 'light' : 'dark';
    if (state.theme !== savedTheme) {
      applyTheme(savedTheme);
    }
    if (needRerender) {
      renderAll();
    }
    cityAc.hide();
    streetAc.hide();
    houseAc.hide();
    els.modal.classList.add('hidden');
  }

  // --- Event Listeners ---
  // Manual Refresh button forces a fresh page check (~1.5s) so newly published schedules show immediately
  els.btnRefresh.addEventListener('click', function () {
    triggerRefresh(null, true);
  });

  els.btnOpenSite.addEventListener('click', function () {
    var reg = (state.config && state.config.region) || state.activeRegionId || 'oem';
    window.dtekApi.openLiveSite(reg);
  });

  els.btnSettings.addEventListener('click', function () {
    openSettingsModal(!state.hasConfig);
  });

  els.btnCloseModal.addEventListener('click', closeSettingsModal);
  els.btnCancelModal.addEventListener('click', closeSettingsModal);
  els.btnAboutClose.addEventListener('click', closeSettingsModal);
  els.tabBtnSettings.addEventListener('click', function () { setModalTab('settings'); });
  els.tabBtnAbout.addEventListener('click', function () { setModalTab('about'); });

  els.inputLanguage.addEventListener('change', function () {
    state.lang = els.inputLanguage.value === 'en' ? 'en' : 'uk';
    renderAll();
  });

  els.inputTheme.addEventListener('change', function () {
    applyTheme(els.inputTheme.value);
  });

  els.inputRegion.addEventListener('change', function () {
    var newRegionId = els.inputRegion.value;
    els.inputCity.value = '';
    els.inputStreet.value = '';
    els.inputHouse.value = '';
    state.houses = [];
    state.groupsByHouse = {};
    state.housesLoadedKey = '';
    state.selectedGroupKey = '';
    els.housesHint.textContent = '';
    els.detectedQueueBox.classList.add('hidden');
    loadRegionDirectory(newRegionId, false);
  });

  els.btnRetryDir.addEventListener('click', function () {
    loadRegionDirectory(state.activeRegionId, true);
  });

  els.inputNotifyEnabled.addEventListener('change', syncNotificationControlsUI);
  els.inputSoundEnabled.addEventListener('change', syncNotificationControlsUI);
  els.inputNotifyMins.addEventListener('input', syncNotificationControlsUI);
  els.inputRestoreNotifyEnabled.addEventListener('change', syncNotificationControlsUI);
  els.inputRestoreSoundEnabled.addEventListener('change', syncNotificationControlsUI);
  els.inputRestoreNotifyMins.addEventListener('input', syncNotificationControlsUI);

  var chipBtns = els.notifyOptionsBox.querySelectorAll('.chip-btn');
  for (var c = 0; c < chipBtns.length; c++) {
    chipBtns[c].addEventListener('click', function () {
      els.inputNotifyMins.value = this.getAttribute('data-mins');
      syncNotificationControlsUI();
    });
  }

  var restoreChipBtns = els.restoreNotifyOptionsBox.querySelectorAll('.restore-chip-btn');
  for (var rc = 0; rc < restoreChipBtns.length; rc++) {
    restoreChipBtns[rc].addEventListener('click', function () {
      els.inputRestoreNotifyMins.value = this.getAttribute('data-mins');
      syncNotificationControlsUI();
    });
  }

  els.btnPickSound.addEventListener('click', async function () {
    var res = await window.dtekApi.pickSoundFile(state.lang);
    if (res && !res.canceled && res.filePath) {
      state.selectedSoundFile = res.filePath;
      syncNotificationControlsUI();
    }
  });

  els.btnClearSound.addEventListener('click', function () {
    state.selectedSoundFile = '';
    syncNotificationControlsUI();
  });

  els.btnPickRestoreSound.addEventListener('click', async function () {
    var res = await window.dtekApi.pickSoundFile(state.lang);
    if (res && !res.canceled && res.filePath) {
      state.selectedRestoreSoundFile = res.filePath;
      syncNotificationControlsUI();
    }
  });

  els.btnClearRestoreSound.addEventListener('click', function () {
    state.selectedRestoreSoundFile = '';
    syncNotificationControlsUI();
  });

  els.btnTestNotify.addEventListener('click', async function () {
    var region = getRegionMeta(state.activeRegionId);
    await window.dtekApi.testNotification({
      kind: 'outage',
      language: state.lang,
      region: state.activeRegionId,
      city: region.hasCity ? els.inputCity.value.trim() : region.fixedCity,
      street: els.inputStreet.value.trim(),
      house: els.inputHouse.value.trim(),
      notifyMinutesBefore: Number(els.inputNotifyMins.value) || 10,
      notifySoundEnabled: els.inputSoundEnabled.checked,
      notifySoundFile: state.selectedSoundFile
    });
    els.testNotifyFeedback.textContent = tr().testNotifySent;
    setTimeout(function () {
      els.testNotifyFeedback.textContent = '';
    }, 3000);
  });

  els.btnTestRestoreNotify.addEventListener('click', async function () {
    var region = getRegionMeta(state.activeRegionId);
    var rawR = Number(els.inputRestoreNotifyMins.value);
    var rMins = Number.isNaN(rawR) ? 10 : Math.max(0, rawR);
    await window.dtekApi.testNotification({
      kind: 'restore',
      language: state.lang,
      region: state.activeRegionId,
      city: region.hasCity ? els.inputCity.value.trim() : region.fixedCity,
      street: els.inputStreet.value.trim(),
      house: els.inputHouse.value.trim(),
      notifyMinutesBefore: rMins,
      notifySoundEnabled: els.inputRestoreSoundEnabled.checked,
      notifySoundFile: state.selectedRestoreSoundFile
    });
    els.testRestoreFeedback.textContent = tr().testNotifySent;
    setTimeout(function () {
      els.testRestoreFeedback.textContent = '';
    }, 3000);
  });

  els.settingsForm.addEventListener('submit', async function (event) {
    event.preventDefault();
    var region = getRegionMeta(state.activeRegionId);
    var city = region.hasCity ? els.inputCity.value.trim() : (region.fixedCity || 'м. Київ');
    var street = els.inputStreet.value.trim();
    var house = els.inputHouse.value.trim();
    if (!street || !house || (region.hasCity && !city)) {
      return;
    }

    var detectedInfo = state.groupsByHouse[house];
    var groupKey = (detectedInfo && detectedInfo.groupKey) || state.selectedGroupKey || '';
    var hasMulti = Boolean(state.detectedGroups && state.detectedGroups.length > 1);

    var nextCfg = {
      region: region.id,
      city: city,
      street: street,
      house: house,
      fallbackGroup: groupKey,
      displayGroupMode: hasMulti ? (els.inputDisplayGroupMode.value || 'all') : 'all',
      notifyGroupMode: hasMulti ? (els.inputNotifyGroupMode.value || 'all') : 'all',
      refreshMinutes: Number(els.inputRefresh.value) || 10,
      minimizeToTray: els.inputMinimizeTray.checked,
      autoStart: els.inputAutoStart.checked,
      language: state.lang,
      theme: state.theme,
      notificationsEnabled: els.inputNotifyEnabled.checked,
      notifyMinutesBefore: Math.max(1, Math.min(180, Number(els.inputNotifyMins.value) || 10)),
      notifySoundEnabled: els.inputSoundEnabled.checked,
      notifySoundFile: state.selectedSoundFile,
      restoreNotificationsEnabled: els.inputRestoreNotifyEnabled.checked,
      restoreNotifyMinutesBefore: (els.inputRestoreNotifyMins.value === '0')
        ? 0
        : Math.max(0, Math.min(180, Number(els.inputRestoreNotifyMins.value) || 10)),
      restoreNotifySoundEnabled: els.inputRestoreSoundEnabled.checked,
      restoreNotifySoundFile: state.selectedRestoreSoundFile,
      restoreNotifyGroupMode: hasMulti ? (els.inputRestoreNotifyGroupMode.value || 'all') : 'all'
    };

    var saved = await window.dtekApi.saveConfig(nextCfg);
    state.config = saved.config;
    state.configPath = saved.configPath;
    state.hasConfig = true;
    state.isSetupRequired = false;
    state.data = null;

    cityAc.hide();
    streetAc.hide();
    houseAc.hide();
    els.modal.classList.add('hidden');

    renderAll();
    triggerRefresh(state.config, false);
  });

  els.modal.addEventListener('click', function (event) {
    if (event.target === els.modal && !state.isSetupRequired) {
      closeSettingsModal();
    }
  });

  // Main -> Renderer events
  window.dtekApi.onStatusUpdate(function (status) {
    if (!status) return;
    setSyncBanner(status.stage, status.message);
  });

  window.dtekApi.onPlaySound(function (payload) {
    playAlertSound(
      payload && payload.dataUrl ? payload.dataUrl : null,
      payload && payload.kind ? payload.kind : 'outage'
    );
  });

  window.dtekApi.onScheduleUpdated(function (freshData) {
    if (!freshData) return;
    var prevIso = (state.data && state.data.days && state.data.days[state.selectedDayIndex])
      ? state.data.days[state.selectedDayIndex].isoDate
      : null;
    state.data = freshData;
    if (Array.isArray(freshData.days) && freshData.days.length > 0) {
      var keepIdx = prevIso ? freshData.days.findIndex(function (d) { return d.isoDate === prevIso; }) : -1;
      var todayIdx = freshData.days.findIndex(function (d) { return d.isToday; });
      if (keepIdx >= 0) {
        state.selectedDayIndex = keepIdx;
      } else {
        state.selectedDayIndex = todayIdx >= 0 ? todayIdx : 0;
      }
    }
    renderAll();
  });

  window.dtekApi.onOpenSettings(function () {
    openSettingsModal(!state.hasConfig);
  });

  window.dtekApi.onTriggerRefresh(function () {
    triggerRefresh(null, false);
  });

  // Boot
  (async function init() {
    var initData = await window.dtekApi.getInitialState();
    state.hasConfig = Boolean(initData.hasConfig);
    state.configPath = initData.configPath || 'dtek_monitor_settings.json';
    state.config = initData.config || null;
    state.defaultConfig = initData.defaultConfig;
    state.regions = initData.regions || [];
    state.translations = initData.translations || {};
    state.lang = (state.config && state.config.language === 'en') ? 'en' : 'uk';
    applyTheme((state.config && state.config.theme === 'light') ? 'light' : 'dark');
    state.platformInfo = initData.platformInfo;
    state.data = initData.cachedData || null;

    populateRegionsDropdown();

    if (state.data && Array.isArray(state.data.days)) {
      var idx = state.data.days.findIndex(function (d) { return d.isToday; });
      state.selectedDayIndex = idx >= 0 ? idx : 0;
    }

    renderAll();

    if (!state.hasConfig) {
      els.btnRefresh.disabled = true;
      openSettingsModal(true);
    } else {
      triggerRefresh(null, false);
    }

    // Keep current-hour highlight accurate automatically across hour & midnight boundaries
    setInterval(function () {
      if (state.data && !state.isLoading) {
        renderScheduleTable();
      }
    }, 60000);
  })();
})();
