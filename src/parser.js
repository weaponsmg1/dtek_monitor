'use strict';

const fs = require('fs');
const path = require('path');
const { BrowserWindow, session } = require('electron');
const {
  DEFAULT_CONFIG,
  getRegionById,
  normalizeDtekPayload,
  normalizeGroupKey,
  normalizeGroupList,
  getKyivDateParts
} = require('./schedule-utils');

function getTodayKyivIso() {
  const p = getKyivDateParts(new Date());
  const mm = String(p.month).padStart(2, '0');
  const dd = String(p.day).padStart(2, '0');
  return p.year + '-' + mm + '-' + dd;
}

const PARTITION = 'persist:dtek-monitor-session';
const DIR_CACHE_TTL_MS = 7 * 24 * 60 * 60 * 1000; // 7 days

const EXTRACT_JSON_HELPER_SRC = `
function extractJsonAssignment(text, marker) {
  var idx = text.indexOf(marker);
  if (idx === -1) return null;
  var eq = text.indexOf('=', idx + marker.length);
  if (eq === -1) return null;
  var start = eq + 1;
  while (start < text.length && /\\s/.test(text[start])) start++;
  var openCh = text[start];
  if (openCh !== '{' && openCh !== '[') return null;
  var closeCh = openCh === '[' ? ']' : '}';
  var depth = 0;
  var inStr = false;
  var quote = '';
  var escaped = false;
  for (var i = start; i < text.length; i++) {
    var ch = text[i];
    if (inStr) {
      if (escaped) {
        escaped = false;
      } else if (ch === '\\\\') {
        escaped = true;
      } else if (ch === quote) {
        inStr = false;
      }
    } else {
      if (ch === '"' || ch === "'") {
        inStr = true;
        quote = ch;
      } else if (ch === openCh) {
        depth++;
      } else if (ch === closeCh) {
        depth--;
        if (depth === 0) {
          try {
            return JSON.parse(text.slice(start, i + 1));
          } catch (_e) {
            return null;
          }
        }
      }
    }
  }
  return null;
}
`;

class DtekParser {
  constructor(options) {
    this.onStatus = (options && options.onStatus) || function () {};
    this.cacheDir = (options && options.cacheDir) || null;
    this.parserWindow = null;
    this.activePromise = null;
    this.pageLoadPromise = null;
    this.loadedRegionId = null;
    this.loadedAt = 0;
    this.loadedKyivDate = '';
    this.blockHeavyAssets = true;
    this.sessionHooked = false;
    this.directoryMemCache = {}; // regionId -> { hasCity, cities, streetsByCity }
    this.presetMemCache = {};
    this.factMemCache = {};
    this.isDisposed = false;
  }

  _emitStatus(stage, message) {
    try {
      this.onStatus({ stage: stage, message: message });
    } catch (_err) {
      // Ignore UI status callback errors
    }
  }

  _setupFastRequestFilter() {
    if (this.sessionHooked) return;
    this.sessionHooked = true;
    const ses = session.fromPartition(PARTITION);
    ses.webRequest.onBeforeRequest((details, callback) => {
      if (!this.blockHeavyAssets) {
        return callback({});
      }
      const rt = details.resourceType;
      if (rt === 'image' || rt === 'stylesheet' || rt === 'font' || rt === 'media') {
        return callback({ cancel: true });
      }
      const url = details.url.toLowerCase();
      if (
        url.includes('google-analytics') ||
        url.includes('googletagmanager') ||
        url.includes('facebook.net') ||
        url.includes('doubleclick') ||
        url.includes('hotjar') ||
        url.includes('clarity.ms') ||
        url.includes('youtube.com') ||
        url.includes('googlesyndication')
      ) {
        return callback({ cancel: true });
      }
      callback({});
    });
  }

  _ensureWindow() {
    this._setupFastRequestFilter();

    if (this.parserWindow && !this.parserWindow.isDestroyed()) {
      return this.parserWindow;
    }

    const win = new BrowserWindow({
      width: 1024,
      height: 760,
      show: false,
      title: 'DTEK Monitor — Сайт ДТЕК',
      autoHideMenuBar: true,
      webPreferences: {
        partition: PARTITION,
        contextIsolation: true,
        nodeIntegration: false,
        sandbox: true,
        backgroundThrottling: false
      }
    });

    const defaultUA = win.webContents.getUserAgent();
    const cleanUA = defaultUA
      .replace(/\sElectron\/[\d.]+/i, '')
      .replace(/\sdtek-monitor\/[\d.]+/i, '');
    win.webContents.setUserAgent(cleanUA);

    win.on('close', (event) => {
      if (!this.isDisposed) {
        event.preventDefault();
        this.blockHeavyAssets = true;
        win.hide();
      }
    });

    this.parserWindow = win;
    return win;
  }

  async openLiveSite(regionId) {
    const region = getRegionById(regionId);
    const win = this._ensureWindow();
    this.blockHeavyAssets = false; // Show full styled page when user opens it
    win.center();
    win.show();
    win.focus();
    win.loadURL(region.siteUrl).catch(() => {});
  }

  dispose() {
    this.isDisposed = true;
    if (this.parserWindow && !this.parserWindow.isDestroyed()) {
      this.parserWindow.destroy();
      this.parserWindow = null;
    }
  }

  _getDirCacheFile(regionId) {
    if (!this.cacheDir) return null;
    return path.join(this.cacheDir, 'dir-cache-' + regionId + '.json');
  }

  _readDirDiskCache(regionId) {
    const file = this._getDirCacheFile(regionId);
    if (!file) return null;
    try {
      if (!fs.existsSync(file)) return null;
      const parsed = JSON.parse(fs.readFileSync(file, 'utf8'));
      if (!parsed || !parsed.savedAt || (Date.now() - parsed.savedAt) > DIR_CACHE_TTL_MS) {
        return null;
      }
      if (parsed.data && Array.isArray(parsed.data.cities)) {
        return parsed.data;
      }
    } catch (_err) {
      // Ignore corrupt disk cache
    }
    return null;
  }

  _writeDirDiskCache(regionId, data) {
    const file = this._getDirCacheFile(regionId);
    if (!file) return;
    try {
      fs.mkdirSync(path.dirname(file), { recursive: true });
      fs.writeFileSync(file, JSON.stringify({ savedAt: Date.now(), data: data }), 'utf8');
    } catch (_err) {
      // Ignore write failures
    }
  }

  _normalizeStreetsData(region, rawStreets) {
    if (!rawStreets) return null;
    if (!region.hasCity || Array.isArray(rawStreets)) {
      const list = Array.isArray(rawStreets)
        ? rawStreets
        : Object.keys(rawStreets).reduce((acc, k) => acc.concat(rawStreets[k] || []), []);
      const fixedCity = region.fixedCity || region.name;
      return {
        hasCity: false,
        cities: [fixedCity],
        streetsByCity: { [fixedCity]: list }
      };
    }
    if (typeof rawStreets === 'object') {
      return {
        hasCity: true,
        cities: Object.keys(rawStreets),
        streetsByCity: rawStreets
      };
    }
    return null;
  }

  async _checkPageReady(win, expectedHost) {
    if (!win || win.isDestroyed()) return { ready: false };
    try {
      const curUrl = win.webContents.getURL() || '';
      if (expectedHost && curUrl.indexOf(expectedHost) === -1) {
        return { ready: false };
      }
      return await win.webContents.executeJavaScript(`
        (function () {
          try {
            var scripts = document.querySelectorAll('script');
            for (var i = 0; i < scripts.length; i++) {
              var txt = scripts[i].textContent || '';
              if (txt.indexOf('DisconSchedule.fact') !== -1 || txt.indexOf('DisconSchedule.streets') !== -1) {
                return { ready: true, via: 'script' };
              }
            }
            var hasForm = Boolean(document.querySelector('#discon_form, #city, #street, input[name="street"]'));
            return { ready: hasForm, via: hasForm ? 'form' : 'none' };
          } catch (e) {
            return { ready: false };
          }
        })();
      `);
    } catch (_err) {
      return { ready: false };
    }
  }

  async _ensurePageLoaded(regionId, options) {
    const region = getRegionById(regionId);
    const expectedHost = new URL(region.siteUrl).hostname;
    const opts = options || {};
    const forceReload = Boolean(opts.forceReload);
    const allowInteractiveVerify = opts.allowInteractiveVerify !== false;
    const autoWaitMs = typeof opts.autoWaitMs === 'number' ? opts.autoWaitMs : 12000;
    const interactiveWaitMs = typeof opts.interactiveWaitMs === 'number' ? opts.interactiveWaitMs : 180000;

    const win = this._ensureWindow();

    if (!forceReload && this.loadedRegionId === region.id) {
      const already = await this._checkPageReady(win, expectedHost);
      if (already && already.ready) {
        return win;
      }
    }

    if (this.pageLoadPromise) {
      await this.pageLoadPromise.catch(() => {});
      if (!forceReload && this.loadedRegionId === region.id) {
        const afterWait = await this._checkPageReady(win, expectedHost);
        if (afterWait && afterWait.ready) return win;
      }
    }

    this.pageLoadPromise = (async () => {
      this.blockHeavyAssets = true;
      this._emitStatus('loading', 'Підключення до ' + region.operator + '...');

      // Kick off navigation WITHOUT awaiting full subresource finish — start polling DOM right away!
      let loadError = null;
      const loadPromise = win.loadURL(region.siteUrl).catch((err) => {
        if (err && err.code !== 'ERR_ABORTED') {
          loadError = err;
        }
      });

      const startedAt = Date.now();
      let readyState = { ready: false };

      while (!readyState.ready && (Date.now() - startedAt) < autoWaitMs) {
        await new Promise((r) => setTimeout(r, 250));
        if (this.isDisposed || win.isDestroyed()) {
          throw new Error('Вікно парсера було закрито.');
        }
        if (loadError) {
          throw new Error('Не вдалося відкрити сайт ДТЕК: ' + (loadError.message || String(loadError)));
        }
        readyState = await this._checkPageReady(win, expectedHost);
      }

      if (!readyState.ready) {
        if (!allowInteractiveVerify) {
          throw new Error('Сайт ДТЕК вимагає підтвердження браузера. Натисніть «Сайт ДТЕК» та пройдіть перевірку.');
        }

        // Disable asset blocking so user sees CAPTCHA/verification properly
        this.blockHeavyAssets = false;
        this._emitStatus(
          'verification',
          'Сайт ДТЕК запросив перевірку. Пройдіть її у відкритому вікні — дані зчитаються автоматично.'
        );
        win.center();
        win.show();
        win.focus();
        win.webContents.reload();

        const verifyStart = Date.now();
        while (!readyState.ready && (Date.now() - verifyStart) < interactiveWaitMs) {
          await new Promise((r) => setTimeout(r, 600));
          if (this.isDisposed || win.isDestroyed()) {
            throw new Error('Перевірку скасовано.');
          }
          readyState = await this._checkPageReady(win, expectedHost);
        }

        this.blockHeavyAssets = true;
        if (!readyState.ready) {
          throw new Error('Час очікування завантаження сайту ДТЕК вичерпано.');
        }
        win.hide();
      }

      // Let loadPromise settle softly in background without blocking
      loadPromise.catch(() => {});
      this.loadedRegionId = region.id;
      this.loadedAt = Date.now();
      this.loadedKyivDate = getTodayKyivIso();
      return win;
    })();

    try {
      return await this.pageLoadPromise;
    } finally {
      this.pageLoadPromise = null;
    }
  }

  async loadAddressDirectory(regionId, options) {
    const region = getRegionById(regionId);
    const forceNetwork = Boolean(options && options.forceNetwork);

    if (!forceNetwork && this.directoryMemCache[region.id]) {
      return this.directoryMemCache[region.id];
    }
    if (!forceNetwork) {
      const diskCached = this._readDirDiskCache(region.id);
      if (diskCached) {
        this.directoryMemCache[region.id] = diskCached;
        return diskCached;
      }
    }

    const win = await this._ensurePageLoaded(region.id, Object.assign({
      forceReload: false,
      allowInteractiveVerify: true
    }, options || {}));

    const extracted = await win.webContents.executeJavaScript(`
      (function () {
        ${EXTRACT_JSON_HELPER_SRC}
        var streets = null;
        var preset = null;
        var fact = null;
        var scripts = document.querySelectorAll('script');
        for (var i = 0; i < scripts.length; i++) {
          var txt = scripts[i].textContent || '';
          if (!streets && txt.indexOf('DisconSchedule.streets') !== -1) {
            streets = extractJsonAssignment(txt, 'DisconSchedule.streets');
          }
          if (!preset && txt.indexOf('DisconSchedule.preset') !== -1) {
            preset = extractJsonAssignment(txt, 'DisconSchedule.preset');
          }
          if (!fact && txt.indexOf('DisconSchedule.fact') !== -1) {
            fact = extractJsonAssignment(txt, 'DisconSchedule.fact');
          }
        }
        return { streets: streets, preset: preset, fact: fact };
      })();
    `, true);

    if (extracted && extracted.preset) {
      this.presetMemCache[region.id] = extracted.preset;
    }
    if (extracted && extracted.fact) {
      this.factMemCache[region.id] = extracted.fact;
    }

    const normalized = this._normalizeStreetsData(region, extracted && extracted.streets);
    if (!normalized) {
      throw new Error('Не вдалося зчитати довідник адрес із сайту ' + region.operator + '.');
    }

    this.directoryMemCache[region.id] = normalized;
    this._writeDirDiskCache(region.id, normalized);
    return normalized;
  }

  async fetchHousesForStreet(regionId, city, street) {
    const region = getRegionById(regionId);
    const cleanCity = String(city || '').trim();
    const cleanStreet = String(street || '').trim();
    if (!cleanStreet || (region.hasCity && !cleanCity)) {
      return { houses: [], groupsByHouse: {} };
    }

    const win = await this._ensurePageLoaded(region.id, {
      forceReload: false,
      allowInteractiveVerify: true
    });

    const safeArgs = JSON.stringify({
      hasCity: region.hasCity,
      city: cleanCity,
      street: cleanStreet
    });

    const raw = await win.webContents.executeJavaScript(`
      (async function () {
        var args = ${safeArgs};
        var csrfMeta = document.querySelector('meta[name="csrf-token"]');
        var csrfToken = csrfMeta ? (csrfMeta.getAttribute('content') || '') : '';
        var ajaxMeta = document.querySelector('meta[name="ajaxUrl"]');
        var ajaxUrl = (ajaxMeta && ajaxMeta.getAttribute('content')) ? ajaxMeta.getAttribute('content') : '/ua/ajax';

        var body = new URLSearchParams();
        body.append('method', 'getHomeNum');
        var idx = 0;
        if (args.hasCity) {
          body.append('data[' + idx + '][name]', 'city');
          body.append('data[' + idx + '][value]', args.city);
          idx++;
        }
        body.append('data[' + idx + '][name]', 'street');
        body.append('data[' + idx + '][value]', args.street);
        idx++;
        body.append('data[' + idx + '][name]', 'updateFact');
        body.append('data[' + idx + '][value]', '01.01.2000 00:00');

        var headers = {
          'Content-Type': 'application/x-www-form-urlencoded; charset=UTF-8',
          'X-Requested-With': 'XMLHttpRequest'
        };
        if (csrfToken) {
          headers['X-CSRF-Token'] = csrfToken;
        }

        var res = await fetch(ajaxUrl, {
          method: 'POST',
          credentials: 'same-origin',
          headers: headers,
          body: body.toString()
        });
        var text = await res.text();
        try {
          return JSON.parse(text);
        } catch (_e) {
          return null;
        }
      })();
    `, true);

    if (!raw || !raw.data || typeof raw.data !== 'object') {
      return { houses: [], groupsByHouse: {} };
    }

    const houseKeys = Object.keys(raw.data).sort((a, b) =>
      a.localeCompare(b, 'uk', { numeric: true, sensitivity: 'base' })
    );

    const preset = this.presetMemCache[region.id] || null;
    const groupsByHouse = {};
    for (let i = 0; i < houseKeys.length; i++) {
      const h = houseKeys[i];
      const rec = raw.data[h];
      if (rec && rec.sub_type_reason) {
        const list = normalizeGroupList(rec.sub_type_reason, preset);
        if (list.length > 0) {
          groupsByHouse[h] = {
            groupKey: list[0].groupKey,
            groupLabel: list.map((g) => g.groupLabel).join(' / '),
            groups: list
          };
        }
      }
    }

    return {
      houses: houseKeys,
      groupsByHouse: groupsByHouse
    };
  }

  async _extractRawDataFromPage(win, region, config) {
    const safeCfg = JSON.stringify({
      hasCity: region.hasCity,
      city: config.city,
      street: config.street,
      house: config.house
    });

    const script = `
      (async function () {
        var cfg = ${safeCfg};
        ${EXTRACT_JSON_HELPER_SRC}

        var fact = null;
        var preset = null;
        var streets = null;
        var scripts = document.querySelectorAll('script');
        for (var i = 0; i < scripts.length; i++) {
          var txt = scripts[i].textContent || '';
          if (!fact && txt.indexOf('DisconSchedule.fact') !== -1) {
            fact = extractJsonAssignment(txt, 'DisconSchedule.fact');
          }
          if (!preset && txt.indexOf('DisconSchedule.preset') !== -1) {
            preset = extractJsonAssignment(txt, 'DisconSchedule.preset');
          }
          if (!streets && txt.indexOf('DisconSchedule.streets') !== -1) {
            streets = extractJsonAssignment(txt, 'DisconSchedule.streets');
          }
        }

        var csrfMeta = document.querySelector('meta[name="csrf-token"]');
        var csrfToken = csrfMeta ? (csrfMeta.getAttribute('content') || '') : '';
        var ajaxMeta = document.querySelector('meta[name="ajaxUrl"]');
        var ajaxUrl = (ajaxMeta && ajaxMeta.getAttribute('content')) ? ajaxMeta.getAttribute('content') : '/ua/ajax';

        async function postHomeNum(cityVal, streetVal) {
          var body = new URLSearchParams();
          body.append('method', 'getHomeNum');
          var idx = 0;
          if (cfg.hasCity) {
            body.append('data[' + idx + '][name]', 'city');
            body.append('data[' + idx + '][value]', cityVal);
            idx++;
          }
          body.append('data[' + idx + '][name]', 'street');
          body.append('data[' + idx + '][value]', streetVal);
          idx++;
          body.append('data[' + idx + '][name]', 'updateFact');
          body.append('data[' + idx + '][value]', '01.01.2000 00:00');

          var headers = {
            'Content-Type': 'application/x-www-form-urlencoded; charset=UTF-8',
            'X-Requested-With': 'XMLHttpRequest'
          };
          if (csrfToken) {
            headers['X-CSRF-Token'] = csrfToken;
          }

          var res = await fetch(ajaxUrl, {
            method: 'POST',
            credentials: 'same-origin',
            headers: headers,
            body: body.toString()
          });
          var text = await res.text();
          try {
            return { status: res.status, json: JSON.parse(text) };
          } catch (_e) {
            return { status: res.status, rawText: text.slice(0, 200) };
          }
        }

        var ajaxResult = null;
        var ajaxError = null;
        try {
          var resp = await postHomeNum(cfg.city, cfg.street);
          if (resp && resp.json && resp.json.data && Object.keys(resp.json.data).length > 0) {
            ajaxResult = resp.json;
          } else {
            var streetList = null;
            if (Array.isArray(streets)) {
              streetList = streets;
            } else if (streets && cfg.city && streets[cfg.city]) {
              streetList = streets[cfg.city];
            }
            if (streetList && streetList.length > 0) {
              var needle = cfg.street.toLowerCase().replace(/[^а-яіїєґa-z0-9]/gi, '');
              var candidate = null;
              for (var s = 0; s < streetList.length; s++) {
                var item = String(streetList[s] || '');
                var norm = item.toLowerCase().replace(/[^а-яіїєґa-z0-9]/gi, '');
                if (norm === needle || norm.indexOf(needle) !== -1 || needle.indexOf(norm) !== -1) {
                  candidate = item;
                  break;
                }
              }
              if (candidate && candidate !== cfg.street) {
                var retry = await postHomeNum(cfg.city, candidate);
                if (retry && retry.json) ajaxResult = retry.json;
              }
            }
            if (!ajaxResult && resp && resp.json) {
              ajaxResult = resp.json;
            } else if (!ajaxResult && resp && resp.rawText) {
              ajaxError = 'HTTP ' + resp.status;
            }
          }
        } catch (err) {
          ajaxError = String(err);
        }

        return {
          fact: fact,
          preset: preset,
          streets: streets,
          ajax: ajaxResult,
          ajaxError: ajaxError
        };
      })();
    `;

    return await win.webContents.executeJavaScript(script, true);
  }

  async fetchSchedule(userConfig, options) {
    if (this.activePromise) {
      return this.activePromise;
    }

    const config = Object.assign({}, DEFAULT_CONFIG, userConfig || {});
    const region = getRegionById(config.region);
    const opts = options || {};

    this.activePromise = (async () => {
      // Automatically reload DTEK HTML when:
      // - explicitly requested (manual Refresh button), OR
      // - a new calendar day started in Kyiv (midnight rollover!), OR
      // - loaded HTML is older than 5 minutes (so newly published tomorrow/updated schedules appear automatically)
      const currentKyivDate = getTodayKyivIso();
      const pageTooOld = !this.loadedAt || (Date.now() - this.loadedAt) > (5 * 60 * 1000);
      const dayChanged = this.loadedKyivDate !== currentKyivDate;
      const shouldReload = Boolean(opts.forceReload) || dayChanged || pageTooOld;

      let win = await this._ensurePageLoaded(region.id, {
        forceReload: shouldReload,
        allowInteractiveVerify: opts.allowInteractiveVerify !== false,
        autoWaitMs: opts.autoWaitMs,
        interactiveWaitMs: opts.interactiveWaitMs
      });

      this._emitStatus('parsing', 'Отримання графіка та статусу...');
      let raw = await this._extractRawDataFromPage(win, region, config);

      // If fast AJAX failed (e.g. stale CSRF token), reload page once and retry
      if ((!raw || raw.ajaxError || (!raw.fact && !raw.ajax)) && !shouldReload) {
        win = await this._ensurePageLoaded(region.id, {
          forceReload: true,
          allowInteractiveVerify: opts.allowInteractiveVerify !== false,
          autoWaitMs: opts.autoWaitMs,
          interactiveWaitMs: opts.interactiveWaitMs
        });
        this._emitStatus('parsing', 'Повторне отримання даних...');
        raw = await this._extractRawDataFromPage(win, region, config);
      }

      if (raw && raw.streets) {
        const dirData = this._normalizeStreetsData(region, raw.streets);
        if (dirData) {
          this.directoryMemCache[region.id] = dirData;
          this._writeDirDiskCache(region.id, dirData);
        }
      }
      if (raw && raw.preset) {
        this.presetMemCache[region.id] = raw.preset;
      }

      if (!raw || (!raw.fact && !raw.ajax)) {
        throw new Error('Не вдалося знайти дані графіка (DisconSchedule) на сайті ' + region.operator + '.');
      }

      const normalized = normalizeDtekPayload(raw, config, new Date());
      if (raw.ajaxError) {
        normalized.warnings.push('Помилка AJAX-запиту адреси: ' + raw.ajaxError);
      }

      this._emitStatus('ready', 'Дані успішно оновлено.');
      return normalized;
    })();

    try {
      return await this.activePromise;
    } finally {
      this.activePromise = null;
    }
  }
}

module.exports = {
  DtekParser: DtekParser
};
