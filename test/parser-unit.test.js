'use strict';

const assert = require('assert');
const {
  DEFAULT_CONFIG,
  normalizeDtekPayload,
  computeOutageIntervals,
  findUpcomingOutageAlert,
  findUpcomingOutageAlerts,
  findUpcomingRestoreAlerts
} = require('../src/schedule-utils');

// Sample test fixture (generic address)
const TEST_CONFIG = Object.assign({}, DEFAULT_CONFIG, {
  region: 'kem',
  city: 'м. Київ',
  street: 'вул. Хрещатик',
  house: '1',
  fallbackGroup: 'GPV1.1'
});
const todayMidnightKyiv = 1796248800; // 2026-12-03 00:00:00+02:00
const tomorrowMidnightKyiv = todayMidnightKyiv + 86400; // 2026-12-04 00:00:00+02:00

const mockDayToday = {
  '1': 'yes', '2': 'yes', '3': 'yes', '4': 'yes', '5': 'yes', '6': 'yes',
  '7': 'no', '8': 'no', '9': 'no', '10': 'no', '11': 'first',
  '12': 'yes', '13': 'yes', '14': 'yes',
  '15': 'second', '16': 'no', '17': 'no', '18': 'no', '19': 'first',
  '20': 'yes', '21': 'yes', '22': 'yes', '23': 'yes', '24': 'yes'
};

const mockDayTomorrow = {
  '1': 'yes', '2': 'yes', '3': 'yes', '4': 'yes', '5': 'yes', '6': 'yes',
  '7': 'yes', '8': 'yes', '9': 'no', '10': 'no', '11': 'yes', '12': 'yes',
  '13': 'yes', '14': 'yes', '15': 'yes', '16': 'yes', '17': 'yes', '18': 'yes',
  '19': 'yes', '20': 'yes', '21': 'yes', '22': 'yes', '23': 'yes', '24': 'yes'
};

const mockRawPayload = {
  fact: {
    today: todayMidnightKyiv,
    update: '03.12.2026 11:18',
    data: {
      [String(todayMidnightKyiv)]: {
        'GPV1.1': mockDayToday
      },
      [String(tomorrowMidnightKyiv)]: {
        'GPV1.1': mockDayTomorrow
      }
    }
  },
  preset: {
    sch_names: {
      'GPV1.1': 'Черга 1.1'
    }
  },
  ajax: {
    result: true,
    updateTimestamp: '15:34 03.12.2026',
    data: {
      '1': {
        sub_type: 'Стабілізаційне відключення (Згідно графіку погодинних відключень)',
        start_date: '14:32 03.12.2026',
        end_date: '18:30 03.12.2026',
        type: '2',
        sub_type_reason: ['GPV1.1']
      }
    }
  }
};

// Simulate current time: 2026-12-03 16:00+02:00
const fakeNow = new Date('2026-12-03T16:00:00+02:00');
const normalized = normalizeDtekPayload(mockRawPayload, TEST_CONFIG, fakeNow);

assert.strictEqual(normalized.ok, true);
assert.strictEqual(normalized.groupKey, 'GPV1.1');
assert.strictEqual(normalized.groupLabel, 'Черга 1.1');
assert.strictEqual(normalized.factUpdatedAt, '03.12.2026 11:18');

assert.strictEqual(normalized.currentOutage.isOutage, true);
assert.strictEqual(normalized.currentOutage.startDate, '14:32 03.12.2026');
assert.strictEqual(normalized.currentOutage.endDate, '18:30 03.12.2026');
assert.strictEqual(normalized.currentOutage.updateTimestamp, '15:34 03.12.2026');
assert.strictEqual(normalized.currentOutage.source, 'ajax');

assert.strictEqual(normalized.days.length, 2);
const today = normalized.days[0];
assert.strictEqual(today.isToday, true);
assert.strictEqual(today.tabLabel, 'на сьогодні 03.12.26');
assert.strictEqual(today.slots.length, 24);
assert.deepStrictEqual(
  today.outageIntervals.map((iv) => ({ start: iv.start, end: iv.end, durationMinutes: iv.durationMinutes })),
  [
    { start: '06:00', end: '10:30', durationMinutes: 270 },
    { start: '14:30', end: '18:30', durationMinutes: 240 }
  ]
);
assert.strictEqual(today.stats.offMinutes, 510);
assert.strictEqual(today.stats.onMinutes, 930);

const tomorrow = normalized.days[1];
assert.strictEqual(tomorrow.isTomorrow, true);
assert.strictEqual(tomorrow.tabLabel, 'на завтра 04.12.26');
assert.deepStrictEqual(
  tomorrow.outageIntervals.map((iv) => ({ start: iv.start, end: iv.end })),
  [{ start: '08:00', end: '10:00' }]
);

// Next transition from 16:00 should be restore at 18:30 (150 mins)
assert.strictEqual(normalized.nextTransition.schedulePowerOffNow, true);
assert.strictEqual(normalized.nextTransition.nextChangeTime, '18:30');
assert.strictEqual(normalized.nextTransition.minutesUntilChange, 150);

// Test fallback when AJAX fails but fact is present
const fallbackRes = normalizeDtekPayload({
  fact: mockRawPayload.fact,
  preset: mockRawPayload.preset,
  ajax: null
}, TEST_CONFIG, fakeNow);
assert.strictEqual(fallbackRes.ok, true);
assert.strictEqual(fallbackRes.groupKey, 'GPV1.1');
assert.strictEqual(fallbackRes.currentOutage.source, 'schedule');
assert.strictEqual(fallbackRes.currentOutage.isOutage, true);
assert.strictEqual(fallbackRes.warnings.length, 1);

// Test empty outage interval edge case
const allYes = Array.from({ length: 24 }, (_, i) => ({ hourIndex: i, state: 'yes' }));
const allYesCalc = computeOutageIntervals(allYes);
assert.strictEqual(allYesCalc.intervals.length, 0);
assert.strictEqual(allYesCalc.stats.onMinutes, 1440);
assert.strictEqual(allYesCalc.stats.offMinutes, 0);

// Test pre-outage notification alert calculation (outage starts at 14:30)
const at1420 = new Date('2026-12-03T14:20:00+02:00');
const alert10 = findUpcomingOutageAlert(normalized.days, 10, at1420);
assert.ok(alert10, 'Should trigger 10-minute alert at 14:20 for 14:30 outage');
assert.strictEqual(alert10.start, '14:30');
assert.strictEqual(alert10.end, '18:30');
assert.strictEqual(alert10.minutesUntil, 10);

const alert5 = findUpcomingOutageAlert(normalized.days, 5, at1420);
assert.strictEqual(alert5, null, 'Should NOT trigger 5-minute alert 10 minutes early');

// Test screenshot bug scenario: 14:27 during 13:00-18:00 outage + 22:00-24:00 later
const bugDay = {
  '1': 'second', '2': 'no', '3': 'no', '4': 'no', '5': 'first',
  '6': 'yes', '7': 'yes', '8': 'yes', '9': 'yes', '10': 'yes', '11': 'yes', '12': 'yes', '13': 'yes',
  '14': 'no', '15': 'no', '16': 'no', '17': 'no', '18': 'no',
  '19': 'yes', '20': 'yes', '21': 'yes', '22': 'yes',
  '23': 'no', '24': 'no'
};
const bugNormalized = normalizeDtekPayload({
  fact: { today: todayMidnightKyiv, update: '04.12.2026 12:48', data: { [String(todayMidnightKyiv)]: { 'GPV3.2': bugDay } } },
  preset: { sch_names: { 'GPV3.2': 'Черга 3.2' } },
  ajax: { result: true, updateTimestamp: '14:20 04.12.2026', data: { '1': { sub_type: '', start_date: '', end_date: '', sub_type_reason: ['GPV3.2'] } } }
}, TEST_CONFIG, new Date('2026-12-03T14:27:00+02:00'));

assert.strictEqual(bugNormalized.currentOutage.isOutage, false);
assert.strictEqual(bugNormalized.nextTransition.schedulePowerOffNow, true);
assert.strictEqual(bugNormalized.nextTransition.nextChangeTime, '18:00');
assert.strictEqual(bugNormalized.nextTransition.nextOutageTime, '22:00');

// Test multi-group address (2 groups for one house)
const multiNormalized = normalizeDtekPayload({
  fact: {
    today: todayMidnightKyiv,
    update: '03.12.2026 12:00',
    data: {
      [String(todayMidnightKyiv)]: {
        'GPV1.1': mockDayToday,
        'GPV2.2': mockDayTomorrow
      }
    }
  },
  preset: { sch_names: { 'GPV1.1': 'Черга 1.1', 'GPV2.2': 'Черга 2.2' } },
  ajax: {
    result: true,
    updateTimestamp: '12:05 03.12.2026',
    data: {
      '1': { sub_type: '', start_date: '', end_date: '', sub_type_reason: ['GPV1.1', 'GPV2.2'] }
    }
  }
}, TEST_CONFIG, fakeNow);

assert.strictEqual(multiNormalized.hasMultipleGroups, true);
assert.strictEqual(multiNormalized.groups.length, 2);
assert.strictEqual(multiNormalized.days[0].groupSchedules.length, 2);
assert.ok(multiNormalized.transitionsByGroup['GPV1.1']);
assert.ok(multiNormalized.transitionsByGroup['GPV2.2']);

// Multi-group notifications filtering: at 07:50, GPV2.2 has outage at 08:00, GPV1.1 does not
const at0750 = new Date('2026-12-03T07:50:00+02:00');
const alertsAll = findUpcomingOutageAlerts(multiNormalized.days, 10, 'all', at0750);
assert.strictEqual(alertsAll.length, 1);
assert.strictEqual(alertsAll[0].groupKey, 'GPV2.2');
const alertsOnly11 = findUpcomingOutageAlerts(multiNormalized.days, 10, 'GPV1.1', at0750);
assert.strictEqual(alertsOnly11.length, 0);
const alertsOnly22 = findUpcomingOutageAlerts(multiNormalized.days, 10, 'GPV2.2', at0750);
assert.strictEqual(alertsOnly22.length, 1);

// Test power-ON (restoration) alerts: GPV1.1 outage ends at 10:30 & 18:30
const at1820 = new Date('2026-12-03T18:20:00+02:00');
const restore10 = findUpcomingRestoreAlerts(normalized.days, 10, 'all', at1820);
assert.strictEqual(restore10.length, 1);
assert.strictEqual(restore10[0].restoreTime, '18:30');
assert.strictEqual(restore10[0].minutesUntil, 10);

// Test lead=0 (notify right at restoration time 18:30)
const at1830 = new Date('2026-12-03T18:30:30+02:00');
const restoreNow = findUpcomingRestoreAlerts(normalized.days, 0, 'all', at1830);
assert.strictEqual(restoreNow.length, 1);
assert.strictEqual(restoreNow[0].restoreTime, '18:30');
assert.strictEqual(restoreNow[0].minutesUntil, 0);

// Test multi-group filtering on power-ON alerts: at 09:50 GPV2.2 restores at 10:00, GPV1.1 restores at 10:30
const at0950 = new Date('2026-12-03T09:50:00+02:00');
const restoreMultiAll = findUpcomingRestoreAlerts(multiNormalized.days, 10, 'all', at0950);
assert.strictEqual(restoreMultiAll.length, 1);
assert.strictEqual(restoreMultiAll[0].groupKey, 'GPV2.2');
const restoreMulti11 = findUpcomingRestoreAlerts(multiNormalized.days, 10, 'GPV1.1', at0950);
assert.strictEqual(restoreMulti11.length, 0);

console.log('ALL PARSER UNIT TESTS PASSED!');
