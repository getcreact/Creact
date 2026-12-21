import {HOUR_CYCLES} from "./constants.ts";
import type {HourCycle, PatternKey} from "./types.ts";

type WeekdayOption = Intl.DateTimeFormatOptions["weekday"];
type MonthOption = Intl.DateTimeFormatOptions["month"];

const WEEKDAYS: readonly WeekdayOption[] = [undefined, "short", "long", "narrow"];
const MONTHS: readonly MonthOption[] = [undefined, "numeric", "short", "long", "narrow"];

export function isZoneOnlyKey(key: string): boolean {
  return /^h\d\d-16$/.test(key);
}

function timeOptions(fields: number, hourCycle: HourCycle): Intl.DateTimeFormatOptions {
  const options: Intl.DateTimeFormatOptions = {hourCycle};
  if (fields & 1) options.hour = "numeric";
  if (fields & 2) options.minute = "numeric";
  if (fields & 4) options.second = "numeric";
  if (fields & 8) options.fractionalSecondDigits = 3;
  if (fields & 16) options.timeZoneName = "short";

  return options;
}

function dateKeyOptions(weekday: number, era: number, year: number, month: number, day: number): Intl.DateTimeFormatOptions {
  const options: Intl.DateTimeFormatOptions = {};
  const weekdayWidth = WEEKDAYS[weekday];
  const monthWidth = MONTHS[month];
  if (weekdayWidth) options.weekday = weekdayWidth;
  if (era) options.era = "short";
  if (year) options.year = "numeric";
  if (monthWidth) options.month = monthWidth;
  if (day) options.day = "numeric";

  return options;
}

function dateKeys(): PatternKey[] {
  const keys: PatternKey[] = [];
  for (let weekday = 0; weekday < 3; weekday++)
    for (let era = 0; era < (weekday === 0 ? 2 : 1); era++)
      for (let year = 0; year < 2; year++)
        for (let month = 0; month < 4; month++)
          for (let day = 0; day < 2; day++) {
            if (weekday + era + year + month + day === 0) continue;
            keys.push({
              key: `d${weekday}${era}${year}${month}${day}`,
              options: dateKeyOptions(weekday, era, year, month, day),
              prefer: {weekday: WEEKDAYS[weekday], month: MONTHS[month], era: "short"},
            });
          }

  return keys;
}

function timeKeys(): PatternKey[] {
  const keys: PatternKey[] = [];
  for (const hourCycle of HOUR_CYCLES) for (let fields = 1; fields < 32; fields++) keys.push({key: `${hourCycle}-${fields}`, options: timeOptions(fields, hourCycle), prefer: {}});

  return keys;
}

function dayPeriodKeys(): PatternKey[] {
  const keys: PatternKey[] = [];
  for (let fields = 1; fields < 32; fields += 2) {
    keys.push({key: `h12B-${fields}`, options: {...timeOptions(fields, "h12"), dayPeriod: "short"}, prefer: {}});
  }

  return keys;
}

function weekdayTimeKeys(): PatternKey[] {
  const keys: PatternKey[] = [];
  for (let weekday = 1; weekday < 3; weekday++)
    for (const hourCycle of HOUR_CYCLES)
      for (const fields of [3, 7]) {
        keys.push({
          key: `E${weekday}-${hourCycle}-${fields}`,
          options: {weekday: WEEKDAYS[weekday], ...timeOptions(fields, hourCycle)},
          prefer: {weekday: WEEKDAYS[weekday]},
        });
      }

  return keys;
}

export function patternKeys(): PatternKey[] {
  return [...dateKeys(), ...timeKeys(), ...dayPeriodKeys(), ...weekdayTimeKeys()];
}
