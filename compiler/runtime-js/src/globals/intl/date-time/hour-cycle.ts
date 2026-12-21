import {dateScalar} from "./calendar-data.js";
import type {HourCycle} from "./types.js";

export const HOUR_CYCLES: readonly HourCycle[] = ["h11", "h12", "h23", "h24"];

export function isTwelveHour(hourCycle: HourCycle | undefined): boolean {
  return hourCycle === "h11" || hourCycle === "h12";
}

export function localeHourCycles(dataKey: string): {fallback: HourCycle; twelve: HourCycle} {
  const [fallback = "h23", twelve] = dateScalar(dataKey, "hc").split(",") as HourCycle[];

  return {fallback, twelve: twelve ?? (isTwelveHour(fallback) ? fallback : "h12")};
}

export function hourValue(hour: number, hourCycle: HourCycle): number {
  switch (hourCycle) {
    case "h11":
      return hour % 12;
    case "h12":
      return hour % 12 || 12;
    case "h24":
      return hour || 24;
    default:
      return hour;
  }
}
