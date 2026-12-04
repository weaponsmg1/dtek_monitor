'use strict';

const DTEK_REGIONS = [
  {
    id: 'krem',
    name: 'Київська область',
    operator: 'ДТЕК Київські регіональні електромережі',
    siteUrl: 'https://www.dtek-krem.com.ua/ua/shutdowns',
    hasCity: true
  },
  {
    id: 'kem',
    name: 'м. Київ',
    operator: 'ДТЕК Київські електромережі',
    siteUrl: 'https://www.dtek-kem.com.ua/ua/shutdowns',
    hasCity: false,
    fixedCity: 'м. Київ'
  },
  {
    id: 'oem',
    name: 'Одеська область',
    operator: 'ДТЕК Одеські електромережі',
    siteUrl: 'https://www.dtek-oem.com.ua/ua/shutdowns',
    hasCity: true
  },
  {
    id: 'dnem',
    name: 'Дніпропетровська область',
    operator: 'ДТЕК Дніпровські електромережі',
    siteUrl: 'https://www.dtek-dnem.com.ua/ua/shutdowns',
    hasCity: true
  },
  {
    id: 'dem',
    name: 'Донецька область',
    operator: 'ДТЕК Донецькі електромережі',
    siteUrl: 'https://www.dtek-dem.com.ua/ua/shutdowns',
    hasCity: true
  }
];

function getRegionById(regionId) {
  const id = String(regionId || '').trim().toLowerCase();
  for (let i = 0; i < DTEK_REGIONS.length; i++) {
    if (DTEK_REGIONS[i].id === id) {
      return DTEK_REGIONS[i];
    }
  }
  return DTEK_REGIONS[2]; // default oem
}

const DEFAULT_CONFIG = {
  region: 'krem',
  siteUrl: 'https://www.dtek-krem.com.ua/ua/shutdowns',
  city: '',
  street: '',
  house: '',
  fallbackGroup: '',
  displayGroupMode: 'all',
  notifyGroupMode: 'all',
  refreshMinutes: 10,
  minimizeToTray: true,
  autoStart: false,
  language: 'uk',
  theme: 'dark',
  notificationsEnabled: true,
  notifyMinutesBefore: 10,
  notifySoundEnabled: true,
  notifySoundFile: '',
  restoreNotificationsEnabled: false,
  restoreNotifyMinutesBefore: 10,
  restoreNotifySoundEnabled: true,
  restoreNotifySoundFile: '',
  restoreNotifyGroupMode: 'all'
};

const STATE_META = {
  yes: {
    code: 'yes',
    label: 'Світло є',
    shortLabel: 'Є',
    firstHalfOff: false,
    secondHalfOff: false,
    maybe: false
  },
  no: {
    code: 'no',
    label: 'Світла немає',
    shortLabel: 'Немає',
    firstHalfOff: true,
    secondHalfOff: true,
    maybe: false
  },
  first: {
    code: 'first',
    label: 'Світла не буде перші 30 хв.',
    shortLabel: '1-ші 30 хв',
    firstHalfOff: true,
    secondHalfOff: false,
    maybe: false
  },
  second: {
    code: 'second',
    label: 'Світла не буде другі 30 хв.',
    shortLabel: '2-гі 30 хв',
    firstHalfOff: false,
    secondHalfOff: true,
    maybe: false
  },
  maybe: {
    code: 'maybe',
    label: 'Можливе відключення',
    shortLabel: 'Можливо',
    firstHalfOff: false,
    secondHalfOff: false,
    maybe: true
  },
  mfirst: {
    code: 'mfirst',
    label: 'Можливе відключення перші 30 хв.',
    shortLabel: 'Можл. 1-ші 30',
    firstHalfOff: false,
    secondHalfOff: false,
    maybe: true
  },
  msecond: {
    code: 'msecond',
    label: 'Можливе відключення другі 30 хв.',
    shortLabel: 'Можл. 2-гі 30',
    firstHalfOff: false,
    secondHalfOff: false,
    maybe: true
  }
};

function getKyivTimeZone() {
  const candidates = ['Europe/Kyiv', 'Europe/Kiev'];
  for (let i = 0; i < candidates.length; i++) {
    try {
      new Intl.DateTimeFormat('uk-UA', { timeZone: candidates[i] }).format(new Date());
      return candidates[i];
    } catch (_err) {
      // Fallback for older ICU / Node 16 builds on Windows 7
    }
  }
  return 'UTC';
}

const KYIV_TZ = getKyivTimeZone();

function pad2(n) {
  return String(n).padStart(2, '0');
}

function getKyivDateParts(dateObj) {
  const formatter = new Intl.DateTimeFormat('en-GB', {
    timeZone: KYIV_TZ,
    year: 'numeric',
    month: '2-digit',
    day: '2-digit',
    hour: '2-digit',
    minute: '2-digit',
    second: '2-digit',
    hour12: false
  });
  const parts = formatter.formatToParts(dateObj);
  const map = {};
  for (let i = 0; i < parts.length; i++) {
    map[parts[i].type] = parts[i].value;
  }
  return {
    year: Number(map.year),
    month: Number(map.month),
    day: Number(map.day),
    hour: Number(map.hour === '24' ? '0' : map.hour),
    minute: Number(map.minute),
    second: Number(map.second)
  };
}

function formatDateFromTimestamp(tsSeconds) {
  const dateObj = new Date(Number(tsSeconds) * 1000);
  const p = getKyivDateParts(dateObj);
  const shortYear = String(p.year).slice(-2);
  return {
    short: `${pad2(p.day)}.${pad2(p.month)}.${shortYear}`,
    full: `${pad2(p.day)}.${pad2(p.month)}.${p.year}`,
    iso: `${p.year}-${pad2(p.month)}-${pad2(p.day)}`
  };
}

function normalizeGroupKey(rawGroup, preset) {
  let raw = rawGroup;
  if (Array.isArray(raw)) {
    raw = raw.find(function (item) {
      return typeof item === 'string' && item.trim().length > 0;
    }) || '';
  }
  raw = String(raw || '').trim();

  if (!raw) {
    return { groupKey: '', groupLabel: '' };
  }

  let groupKey = raw;
  if (/^\d+(\.\d+)?$/.test(raw)) {
    groupKey = 'GPV' + raw;
  } else if (/^черга\s+/i.test(raw)) {
    groupKey = 'GPV' + raw.replace(/^черга\s+/i, '').trim();
  }

  let groupLabel = '';
  if (preset && preset.sch_names && preset.sch_names[groupKey]) {
    groupLabel = String(preset.sch_names[groupKey]).trim();
  } else if (/^GPV(.+)$/i.test(groupKey)) {
    groupLabel = 'Черга ' + groupKey.replace(/^GPV/i, '');
  } else {
    groupLabel = groupKey;
  }

  return { groupKey: groupKey, groupLabel: groupLabel };
}

function normalizeHouseKey(val) {
  return String(val || '')
    .trim()
    .toLowerCase()
    .replace(/\s+/g, '');
}

function extractHouseRecord(ajaxResponse, houseNumber) {
  if (!ajaxResponse || !ajaxResponse.data || typeof ajaxResponse.data !== 'object') {
    return null;
  }
  const houses = ajaxResponse.data;
  const exactKey = String(houseNumber || '').trim();
  if (Object.prototype.hasOwnProperty.call(houses, exactKey)) {
    return { key: exactKey, record: houses[exactKey] };
  }

  const target = normalizeHouseKey(houseNumber);
  const keys = Object.keys(houses);
  for (let i = 0; i < keys.length; i++) {
    if (normalizeHouseKey(keys[i]) === target) {
      return { key: keys[i], record: houses[keys[i]] };
    }
  }
  return null;
}

function normalizeState(rawState) {
  const s = String(rawState || '').trim().toLowerCase();
  if (STATE_META[s]) {
    return s;
  }
  return 'unknown';
}

function buildHourSlots(dayMap, preset) {
  const timeZones = (preset && preset.time_zone) || {};
  const slots = [];

  for (let h = 0; h < 24; h++) {
    const key = String(h + 1);
    const startHour = pad2(h);
    const endHour = pad2(h + 1);
    const tz = Array.isArray(timeZones[key]) ? timeZones[key] : null;
    const label = tz && tz[0] ? String(tz[0]) : `${startHour}-${endHour}`;
    const startTime = tz && tz[1] ? String(tz[1]) : `${startHour}:00`;
    const endTime = tz && tz[2] ? String(tz[2]) : `${endHour}:00`;
    const rawState = dayMap && Object.prototype.hasOwnProperty.call(dayMap, key)
      ? dayMap[key]
      : (dayMap && Object.prototype.hasOwnProperty.call(dayMap, String(h)) ? dayMap[String(h)] : 'yes');
    const state = normalizeState(rawState);

    slots.push({
      hourIndex: h,
      key: key,
      label: label,
      startTime: startTime,
      endTime: endTime,
      state: state,
      stateLabel: (STATE_META[state] && STATE_META[state].label) || 'Невідомо'
    });
  }

  return slots;
}

function formatHalfHourIndex(idx) {
  const totalMinutes = idx * 30;
  const hh = Math.floor(totalMinutes / 60);
  const mm = totalMinutes % 60;
  return `${pad2(hh)}:${pad2(mm)}`;
}

function computeOutageIntervals(slots) {
  const offSegments = new Array(48).fill(false);
  const maybeSegments = new Array(48).fill(false);

  for (let i = 0; i < slots.length && i < 24; i++) {
    const st = slots[i].state;
    const firstIdx = i * 2;
    const secondIdx = i * 2 + 1;

    if (st === 'no') {
      offSegments[firstIdx] = true;
      offSegments[secondIdx] = true;
    } else if (st === 'first') {
      offSegments[firstIdx] = true;
    } else if (st === 'second') {
      offSegments[secondIdx] = true;
    } else if (st === 'maybe') {
      maybeSegments[firstIdx] = true;
      maybeSegments[secondIdx] = true;
    } else if (st === 'mfirst') {
      maybeSegments[firstIdx] = true;
    } else if (st === 'msecond') {
      maybeSegments[secondIdx] = true;
    }
  }

  const intervals = [];
  let start = -1;
  for (let i = 0; i <= 48; i++) {
    const isOff = i < 48 ? offSegments[i] : false;
    if (isOff && start === -1) {
      start = i;
    } else if (!isOff && start !== -1) {
      intervals.push({
        start: formatHalfHourIndex(start),
        end: formatHalfHourIndex(i),
        startMinutes: start * 30,
        endMinutes: i * 30,
        durationMinutes: (i - start) * 30,
        kind: 'definite'
      });
      start = -1;
    }
  }

  let offMinutes = 0;
  let maybeMinutes = 0;
  for (let i = 0; i < 48; i++) {
    if (offSegments[i]) offMinutes += 30;
    else if (maybeSegments[i]) maybeMinutes += 30;
  }

  return {
    intervals: intervals,
    stats: {
      offMinutes: offMinutes,
      maybeMinutes: maybeMinutes,
      onMinutes: 24 * 60 - offMinutes - maybeMinutes
    },
    offSegments: offSegments
  };
}

function normalizeGroupList(rawGroups, preset) {
  const list = Array.isArray(rawGroups) ? rawGroups : [rawGroups];
  const seen = new Set();
  const out = [];
  for (let i = 0; i < list.length; i++) {
    const item = normalizeGroupKey(list[i], preset);
    if (item.groupKey && !seen.has(item.groupKey.toLowerCase())) {
      seen.add(item.groupKey.toLowerCase());
      out.push(item);
    }
  }
  return out;
}

function computeNextTransitionFromSegments(todayOffSegs, tomorrowOffSegs, nowDate) {
  if (!Array.isArray(todayOffSegs) || todayOffSegs.length === 0) {
    return null;
  }
  const now = nowDate || new Date();
  const kyivNow = getKyivDateParts(now);
  const currentMinutes = kyivNow.hour * 60 + kyivNow.minute;
  const currentSeg = Math.floor(currentMinutes / 30);

  const combined = todayOffSegs.slice();
  if (Array.isArray(tomorrowOffSegs)) {
    for (let i = 0; i < tomorrowOffSegs.length; i++) {
      combined.push(tomorrowOffSegs[i]);
    }
  }

  const isOffNow = Boolean(combined[currentSeg]);
  let changeSeg = -1;
  for (let s = currentSeg + 1; s < combined.length; s++) {
    if (combined[s] !== isOffNow) {
      changeSeg = s;
      break;
    }
  }

  // Also locate the next upcoming outage start (0 -> 1 transition), even if we are currently inside an outage
  let nextOutageSeg = -1;
  for (let s = currentSeg + 1; s < combined.length; s++) {
    if (combined[s] && !combined[s - 1]) {
      nextOutageSeg = s;
      break;
    }
  }

  const result = {
    schedulePowerOffNow: isOffNow,
    nextChangeTime: null,
    nextChangeIsTomorrow: false,
    minutesUntilChange: null,
    nextAction: isOffNow ? 'restore' : 'outage',
    nextOutageTime: null,
    nextOutageIsTomorrow: false,
    minutesUntilNextOutage: null
  };

  if (changeSeg !== -1) {
    const targetMinutesAbs = changeSeg * 30;
    const isTomorrow = changeSeg >= 48;
    const displaySeg = isTomorrow ? changeSeg - 48 : changeSeg;
    result.nextChangeTime = formatHalfHourIndex(displaySeg);
    result.nextChangeIsTomorrow = isTomorrow;
    result.minutesUntilChange = Math.max(0, targetMinutesAbs - currentMinutes);
  }

  if (nextOutageSeg !== -1) {
    const targetMinutesAbs = nextOutageSeg * 30;
    const isTomorrow = nextOutageSeg >= 48;
    const displaySeg = isTomorrow ? nextOutageSeg - 48 : nextOutageSeg;
    result.nextOutageTime = formatHalfHourIndex(displaySeg);
    result.nextOutageIsTomorrow = isTomorrow;
    result.minutesUntilNextOutage = Math.max(0, targetMinutesAbs - currentMinutes);
  }

  return result;
}

function computeNextTransition(days, nowDate) {
  const todayDay = days.find(function (d) { return d.isToday; }) || days[0];
  if (!todayDay) {
    return null;
  }
  const tomorrowDay = days.find(function (d) { return d.isTomorrow; }) || days[1] || null;
  return computeNextTransitionFromSegments(
    todayDay._offSegments,
    tomorrowDay ? tomorrowDay._offSegments : null,
    nowDate
  );
}

function findUpcomingOutageAlert(days, notifyMinutesBefore, nowDate, groupFilterKey) {
  const alerts = findUpcomingOutageAlerts(days, notifyMinutesBefore, groupFilterKey || 'all', nowDate);
  return alerts.length > 0 ? alerts[0] : null;
}

function findUpcomingOutageAlerts(days, notifyMinutesBefore, notifyGroupMode, nowDate) {
  if (!Array.isArray(days) || days.length === 0) return [];
  const lead = Math.max(1, Number(notifyMinutesBefore) || 10);
  const now = nowDate || new Date();
  const kyivNow = getKyivDateParts(now);
  const todayIso = `${kyivNow.year}-${pad2(kyivNow.month)}-${pad2(kyivNow.day)}`;
  const nowTotalMins = kyivNow.hour * 60 + kyivNow.minute + (kyivNow.second / 60);

  const todayDay = days.find(function (d) { return d.isoDate === todayIso || d.isToday; });
  const tomorrowDay = days.find(function (d) { return d.isTomorrow && d !== todayDay; });
  const filterMode = String(notifyGroupMode || 'all').trim();

  function collectFromDay(dayObj, dayOffsetMins, isTomorrow) {
    const out = [];
    if (!dayObj) return out;

    const groupList = (Array.isArray(dayObj.groupSchedules) && dayObj.groupSchedules.length > 0)
      ? dayObj.groupSchedules
      : [{
          groupKey: '',
          groupLabel: '',
          outageIntervals: dayObj.outageIntervals || []
        }];

    for (let g = 0; g < groupList.length; g++) {
      const gs = groupList[g];
      if (filterMode && filterMode !== 'all' && gs.groupKey && gs.groupKey.toLowerCase() !== filterMode.toLowerCase()) {
        continue;
      }
      const ivs = gs.outageIntervals || [];
      for (let i = 0; i < ivs.length; i++) {
        const iv = ivs[i];
        const minsUntil = (dayOffsetMins + iv.startMinutes) - nowTotalMins;
        if (minsUntil > 0 && minsUntil <= lead) {
          out.push({
            eventKey: `${gs.groupKey || 'default'}|${dayObj.isoDate}T${iv.start}`,
            groupKey: gs.groupKey || '',
            groupLabel: gs.groupLabel || '',
            start: iv.start,
            end: iv.end,
            minutesUntil: Math.ceil(minsUntil),
            isTomorrow: isTomorrow
          });
        }
      }
    }
    return out;
  }

  return collectFromDay(todayDay, 0, false).concat(collectFromDay(tomorrowDay, 24 * 60, true));
}

function findUpcomingRestoreAlerts(days, notifyMinutesBefore, notifyGroupMode, nowDate) {
  if (!Array.isArray(days) || days.length === 0) return [];
  const rawLead = Number(notifyMinutesBefore);
  const lead = Number.isNaN(rawLead) ? 10 : Math.max(0, Math.min(180, rawLead));
  const now = nowDate || new Date();
  const kyivNow = getKyivDateParts(now);
  const todayIso = `${kyivNow.year}-${pad2(kyivNow.month)}-${pad2(kyivNow.day)}`;
  const nowTotalMins = kyivNow.hour * 60 + kyivNow.minute + (kyivNow.second / 60);

  const todayDay = days.find(function (d) { return d.isoDate === todayIso || d.isToday; });
  const tomorrowDay = days.find(function (d) { return d.isTomorrow && d !== todayDay; });
  const filterMode = String(notifyGroupMode || 'all').trim();

  function hasMidnightContinuation(groupKey) {
    if (!tomorrowDay) return false;
    const tList = (Array.isArray(tomorrowDay.groupSchedules) && tomorrowDay.groupSchedules.length > 0)
      ? tomorrowDay.groupSchedules
      : [{ groupKey: '', outageIntervals: tomorrowDay.outageIntervals || [] }];
    const match = tList.find(function (g) {
      return !groupKey || !g.groupKey || g.groupKey.toLowerCase() === groupKey.toLowerCase();
    });
    if (!match || !Array.isArray(match.outageIntervals) || match.outageIntervals.length === 0) {
      return false;
    }
    return match.outageIntervals[0].startMinutes === 0;
  }

  function collectFromDay(dayObj, dayOffsetMins, isTomorrow) {
    const out = [];
    if (!dayObj) return out;

    const groupList = (Array.isArray(dayObj.groupSchedules) && dayObj.groupSchedules.length > 0)
      ? dayObj.groupSchedules
      : [{
          groupKey: '',
          groupLabel: '',
          outageIntervals: dayObj.outageIntervals || []
        }];

    for (let g = 0; g < groupList.length; g++) {
      const gs = groupList[g];
      if (filterMode && filterMode !== 'all' && gs.groupKey && gs.groupKey.toLowerCase() !== filterMode.toLowerCase()) {
        continue;
      }
      const ivs = gs.outageIntervals || [];
      for (let i = 0; i < ivs.length; i++) {
        const iv = ivs[i];
        // Skip 24:00 restore if the outage continues seamlessly into 00:00 tomorrow
        if (!isTomorrow && iv.endMinutes === 1440 && hasMidnightContinuation(gs.groupKey)) {
          continue;
        }
        const minsUntil = (dayOffsetMins + iv.endMinutes) - nowTotalMins;
        const triggered = lead === 0
          ? (minsUntil <= 0 && minsUntil > -2)
          : (minsUntil > 0 && minsUntil <= lead);

        if (triggered) {
          const displayTime = iv.end === '24:00' ? '00:00' : iv.end;
          out.push({
            eventKey: `restore|${gs.groupKey || 'default'}|${dayObj.isoDate}T${iv.end}`,
            groupKey: gs.groupKey || '',
            groupLabel: gs.groupLabel || '',
            restoreTime: displayTime,
            minutesUntil: lead === 0 ? 0 : Math.ceil(minsUntil),
            isTomorrow: isTomorrow || iv.end === '24:00'
          });
        }
      }
    }
    return out;
  }

  return collectFromDay(todayDay, 0, false).concat(collectFromDay(tomorrowDay, 24 * 60, true));
}

function normalizeDtekPayload(rawPayload, userConfig, nowDate) {
  const config = Object.assign({}, DEFAULT_CONFIG, userConfig || {});
  const regionMeta = getRegionById(config.region);
  const warnings = [];
  const preset = rawPayload && rawPayload.preset ? rawPayload.preset : null;
  const ajax = rawPayload && rawPayload.ajax ? rawPayload.ajax : null;

  const pageFact = rawPayload && rawPayload.fact ? rawPayload.fact : null;
  const ajaxFact = ajax && ajax.fact ? ajax.fact : null;
  let fact = pageFact;
  if (ajaxFact && ajaxFact.data && Object.keys(ajaxFact.data).length > 0) {
    fact = Object.assign({}, pageFact || {}, ajaxFact, {
      data: Object.assign({}, (pageFact && pageFact.data) || {}, ajaxFact.data)
    });
  }

  const houseMatch = extractHouseRecord(ajax, config.house);
  const houseRecord = houseMatch ? houseMatch.record : null;

  if (!houseRecord && ajax && ajax.data && Object.keys(ajax.data).length > 0) {
    warnings.push(`Будинок "${config.house}" не знайдено у відповіді ДТЕК для вказаної вулиці. Використано резервну чергу ${config.fallbackGroup}.`);
  } else if (!houseRecord && config.fallbackGroup) {
    warnings.push(`Не вдалося отримати живий статус по будинку через AJAX. Показано графік для ${config.fallbackGroup}.`);
  }

  const rawGroups = (houseRecord && houseRecord.sub_type_reason && houseRecord.sub_type_reason.length > 0)
    ? houseRecord.sub_type_reason
    : [config.fallbackGroup];

  let groups = normalizeGroupList(rawGroups, preset);
  if (groups.length === 0 && config.fallbackGroup) {
    groups = normalizeGroupList([config.fallbackGroup], preset);
  }
  const groupInfo = groups[0] || { groupKey: '', groupLabel: '' };

  const days = [];
  const factData = (fact && fact.data) ? fact.data : {};
  const timestamps = Object.keys(factData)
    .map(function (k) { return Number(k); })
    .filter(function (n) { return !Number.isNaN(n) && n > 0; })
    .sort(function (a, b) { return a - b; });

  const todayTs = fact && fact.today ? Number(fact.today) : (timestamps[0] || 0);
  const nowObj = nowDate || new Date();
  const todayIso = getKyivDateParts(nowObj);
  const todayIsoStr = `${todayIso.year}-${pad2(todayIso.month)}-${pad2(todayIso.day)}`;
  const hasRealToday = timestamps.some(function (ts) {
    return formatDateFromTimestamp(ts).iso === todayIsoStr;
  });

  function resolveDayGroupMap(dayGroups, targetKey) {
    if (!dayGroups || !targetKey) return null;
    if (Object.prototype.hasOwnProperty.call(dayGroups, targetKey)) {
      return dayGroups[targetKey];
    }
    const avail = Object.keys(dayGroups);
    const found = avail.find(function (k) {
      return k.toLowerCase() === targetKey.toLowerCase();
    });
    return found ? dayGroups[found] : null;
  }

  for (let i = 0; i < timestamps.length; i++) {
    const ts = timestamps[i];
    const dateInfo = formatDateFromTimestamp(ts);

    // After midnight, drop yesterday's expired schedule if today's schedule is already present
    if (hasRealToday && dateInfo.iso < todayIsoStr) {
      continue;
    }

    const dayGroups = factData[String(ts)] || {};
    const isToday = hasRealToday
      ? (dateInfo.iso === todayIsoStr)
      : Boolean(todayTs && ts === todayTs);
    const isTomorrow = !isToday && (
      dateInfo.iso > todayIsoStr ||
      (todayTs && ts > todayTs && (ts - todayTs) <= 93600)
    );

    let tabLabel = dateInfo.short;
    if (isToday) {
      tabLabel = `на сьогодні ${dateInfo.short}`;
    } else if (isTomorrow) {
      tabLabel = `на завтра ${dateInfo.short}`;
    }

    const activeGroupsList = groups.length > 0 ? groups : [groupInfo];
    const groupSchedules = activeGroupsList.map(function (g) {
      const dm = resolveDayGroupMap(dayGroups, g.groupKey);
      const sl = buildHourSlots(dm, preset);
      const cc = computeOutageIntervals(sl);
      return {
        groupKey: g.groupKey,
        groupLabel: g.groupLabel,
        hasGroupData: Boolean(dm),
        slots: sl,
        outageIntervals: cc.intervals,
        stats: cc.stats,
        _offSegments: cc.offSegments
      };
    });

    const primarySchedule = groupSchedules[0];

    days.push({
      timestamp: ts,
      dateStr: dateInfo.short,
      fullDateStr: dateInfo.full,
      isoDate: dateInfo.iso,
      isToday: isToday,
      isTomorrow: isTomorrow,
      tabLabel: tabLabel,
      hasGroupData: primarySchedule.hasGroupData,
      slots: primarySchedule.slots,
      outageIntervals: primarySchedule.outageIntervals,
      stats: primarySchedule.stats,
      _offSegments: primarySchedule._offSegments,
      groupSchedules: groupSchedules
    });
  }

  const transition = computeNextTransition(days, nowObj);

  // Per-group transitions for multi-group addresses
  const todayDayObj = days.find(function (d) { return d.isToday; }) || days[0] || null;
  const tomorrowDayObj = days.find(function (d) { return d.isTomorrow && d !== todayDayObj; }) || days[1] || null;
  const transitionsByGroup = {};
  if (todayDayObj && Array.isArray(todayDayObj.groupSchedules)) {
    for (let g = 0; g < todayDayObj.groupSchedules.length; g++) {
      const tgs = todayDayObj.groupSchedules[g];
      const tmgs = tomorrowDayObj && Array.isArray(tomorrowDayObj.groupSchedules)
        ? tomorrowDayObj.groupSchedules.find(function (x) { return x.groupKey === tgs.groupKey; })
        : null;
      transitionsByGroup[tgs.groupKey] = computeNextTransitionFromSegments(
        tgs._offSegments,
        tmgs ? tmgs._offSegments : null,
        nowObj
      );
    }
  }

  let currentOutage;
  if (houseRecord) {
    const reason = String(houseRecord.sub_type || '').trim();
    const startDate = String(houseRecord.start_date || '').trim();
    const endDate = String(houseRecord.end_date || '').trim();
    const updateTimestamp = String((ajax && ajax.updateTimestamp) || '').trim();
    const hasOutage = Boolean(reason || startDate || endDate);

    currentOutage = {
      isOutage: hasOutage,
      reason: reason,
      startDate: startDate,
      endDate: endDate,
      updateTimestamp: updateTimestamp,
      type: String(houseRecord.type || ''),
      source: 'ajax'
    };
  } else {
    currentOutage = {
      isOutage: Boolean(transition && transition.schedulePowerOffNow),
      reason: transition && transition.schedulePowerOffNow
        ? 'За графіком погодинних відключень'
        : '',
      startDate: '',
      endDate: '',
      updateTimestamp: String((fact && fact.update) || ''),
      type: '',
      source: 'schedule'
    };
  }

  const cleanDays = days.map(function (d) {
    return {
      timestamp: d.timestamp,
      dateStr: d.dateStr,
      fullDateStr: d.fullDateStr,
      isoDate: d.isoDate,
      isToday: d.isToday,
      isTomorrow: d.isTomorrow,
      tabLabel: d.tabLabel,
      hasGroupData: d.hasGroupData,
      slots: d.slots,
      outageIntervals: d.outageIntervals,
      stats: d.stats,
      groupSchedules: (d.groupSchedules || []).map(function (gs) {
        return {
          groupKey: gs.groupKey,
          groupLabel: gs.groupLabel,
          hasGroupData: gs.hasGroupData,
          slots: gs.slots,
          outageIntervals: gs.outageIntervals,
          stats: gs.stats
        };
      })
    };
  });

  let availableGroups = [];
  if (timestamps.length > 0 && factData[String(timestamps[0])]) {
    availableGroups = Object.keys(factData[String(timestamps[0])]).sort();
  }

  return {
    ok: cleanDays.length > 0 || Boolean(houseRecord),
    fetchedAt: nowObj.toISOString(),
    region: regionMeta,
    address: {
      city: regionMeta.hasCity ? config.city : regionMeta.fixedCity,
      street: config.street,
      house: config.house
    },
    groupKey: groupInfo.groupKey,
    groupLabel: groupInfo.groupLabel,
    groups: groups,
    hasMultipleGroups: groups.length > 1,
    availableGroups: availableGroups,
    currentOutage: currentOutage,
    nextTransition: transition,
    transitionsByGroup: transitionsByGroup,
    factUpdatedAt: String((fact && fact.update) || ''),
    days: cleanDays,
    warnings: warnings
  };
}

module.exports = {
  DTEK_REGIONS: DTEK_REGIONS,
  getRegionById: getRegionById,
  DEFAULT_CONFIG: DEFAULT_CONFIG,
  STATE_META: STATE_META,
  KYIV_TZ: KYIV_TZ,
  getKyivDateParts: getKyivDateParts,
  normalizeGroupKey: normalizeGroupKey,
  normalizeGroupList: normalizeGroupList,
  extractHouseRecord: extractHouseRecord,
  buildHourSlots: buildHourSlots,
  computeOutageIntervals: computeOutageIntervals,
  computeNextTransition: computeNextTransition,
  findUpcomingOutageAlert: findUpcomingOutageAlert,
  findUpcomingOutageAlerts: findUpcomingOutageAlerts,
  findUpcomingRestoreAlerts: findUpcomingRestoreAlerts,
  normalizeDtekPayload: normalizeDtekPayload
};
