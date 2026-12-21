import type {HourCycle, Width} from "./types.ts";

export const HOUR = 3600000;
export const DAY = 86400000;

export const PROBES: readonly number[] = [Date.UTC(2026, 0, 5, 3, 4, 6, 789), Date.UTC(2026, 8, 23, 15, 24, 36, 456), Date.UTC(2026, 4, 14, 21, 45, 9, 120)];
export const PROBE_MONTHS: readonly number[] = PROBES.map((time) => new Date(time).getUTCMonth());
export const PROBE_DAYS: readonly number[] = PROBES.map((time) => new Date(time).getUTCDay());
export const PROBE_HOURS: readonly number[] = PROBES.map((time) => new Date(time).getUTCHours());

export const WIDTHS: readonly Width[] = ["long", "short", "narrow"];
export const HOUR_CYCLES: readonly HourCycle[] = ["h12", "h23"];
export const STYLES = ["full", "long", "medium", "short"] as const;
export const UNITS: readonly Intl.RelativeTimeFormatUnit[] = ["year", "quarter", "month", "week", "day", "hour", "minute", "second"];

export const SEP = "|";
export const TOKEN_BASE = 0x530;
export const TOKEN_LIMIT = 0x800;

export const SHAPE_ALPHABET = [
  ...Array.from({length: 92}, (_, i) => String.fromCharCode(35 + i)).filter((c) => c !== "\\" && c !== SEP),
  ...Array.from({length: 64}, (_, i) => String.fromCharCode(0xc0 + i)),
].join("");
