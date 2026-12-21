const DAY_MS = 86_400_000;

const WEEK_MS = 7 * DAY_MS;

const FLOAT = /^-?(?:\d+|\d*\.\d+)(?:[eE][-+]?\d+)?$/;

const DATE = /^(\d{4,})-(\d\d)-(\d\d)$/;

const MONTH = /^(\d{4,})-(\d\d)$/;

const WEEK = /^(\d{4,})-W(\d\d)$/;

const TIME = /^(\d\d):(\d\d)(?::(\d\d)(?:\.(\d{1,3}))?)?$/;

const DATE_TIME = /^([^T ]+)[T ]([^T ]+)$/;

export interface CrRangeType {
  readonly parse: (text: string) => number | null;
  readonly scale: number;
  readonly defaultStep: number;
  readonly defaultBase: number;
}

function utcDay(year: number, monthIndex: number, day: number): number {
  const date = new Date(0);
  date.setUTCFullYear(year, monthIndex, day);

  return date.getTime();
}

function daysInMonth(year: number, month: number): number {
  return new Date(utcDay(year, month, 0)).getUTCDate();
}

function validYear(year: number): boolean {
  return year > 0;
}

function parseNumber(text: string): number | null {
  if (!FLOAT.test(text)) return null;

  const value = Number(text);

  return Number.isFinite(value) ? value : null;
}

function parseDate(text: string): number | null {
  const match = DATE.exec(text);
  if (!match) return null;

  const [year, month, day] = [Number(match[1]), Number(match[2]), Number(match[3])];
  if (!validYear(year) || month < 1 || month > 12) return null;

  return day >= 1 && day <= daysInMonth(year, month) ? utcDay(year, month - 1, day) : null;
}

function parseMonth(text: string): number | null {
  const match = MONTH.exec(text);
  if (!match) return null;

  const [year, month] = [Number(match[1]), Number(match[2])];
  if (!validYear(year) || month < 1 || month > 12) return null;

  return (year - 1970) * 12 + month - 1;
}

function weekdayFromMonday(ms: number): number {
  return (new Date(ms).getUTCDay() + 6) % 7;
}

function weeksInYear(year: number): number {
  const jan1 = weekdayFromMonday(utcDay(year, 0, 1));
  const leap = daysInMonth(year, 2) === 29;

  return jan1 === 3 || (leap && jan1 === 2) ? 53 : 52;
}

function parseWeek(text: string): number | null {
  const match = WEEK.exec(text);
  if (!match) return null;

  const [year, week] = [Number(match[1]), Number(match[2])];
  if (!validYear(year) || week < 1 || week > weeksInYear(year)) return null;

  const jan4 = utcDay(year, 0, 4);

  return jan4 - weekdayFromMonday(jan4) * DAY_MS + (week - 1) * WEEK_MS;
}

function parseTime(text: string): number | null {
  const match = TIME.exec(text);
  if (!match) return null;

  const [hours, minutes, seconds] = [Number(match[1]), Number(match[2]), Number(match[3] ?? 0)];
  if (hours > 23 || minutes > 59 || seconds > 59) return null;

  const millis = Number((match[4] ?? "").padEnd(3, "0"));

  return ((hours * 60 + minutes) * 60 + seconds) * 1000 + millis;
}

function parseDateTime(text: string): number | null {
  const match = DATE_TIME.exec(text);
  if (!match) return null;

  const day = parseDate(match[1] ?? "");
  const time = parseTime(match[2] ?? "");

  return day === null || time === null ? null : day + time;
}

const RANGE_TYPES: Readonly<Record<string, CrRangeType>> = {
  number: {parse: parseNumber, scale: 1, defaultStep: 1, defaultBase: 0},
  date: {parse: parseDate, scale: DAY_MS, defaultStep: 1, defaultBase: 0},
  month: {parse: parseMonth, scale: 1, defaultStep: 1, defaultBase: 0},
  week: {parse: parseWeek, scale: WEEK_MS, defaultStep: 1, defaultBase: -259_200_000},
  time: {parse: parseTime, scale: 1000, defaultStep: 60, defaultBase: 0},
  "datetime-local": {parse: parseDateTime, scale: 1000, defaultStep: 60, defaultBase: 0},
};

export function rangeTypeOf(type: string): CrRangeType | null {
  return RANGE_TYPES[type] ?? null;
}

export function parseBound(range: CrRangeType, bound: unknown): number | null {
  return bound == null ? null : range.parse(String(bound));
}

export function allowedStep(range: CrRangeType, step: unknown): number | null {
  if (typeof step === "string" && step.toLowerCase() === "any") return null;

  const parsed = step == null ? null : parseNumber(String(step));
  const steps = parsed !== null && parsed > 0 ? parsed : range.defaultStep;

  return steps * range.scale;
}

export function allowedNumberStep(step: unknown): number | null {
  return allowedStep(RANGE_TYPES.number, step);
}

export function isOffStep(value: number, base: number, step: number): boolean {
  const steps = (value - base) / step;

  return Math.abs(steps - Math.round(steps)) > 1e-7;
}
