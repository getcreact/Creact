import twoDigits from "../../two-digits.js";
import {ZONE_METAZONES} from "../data/zones.js";
import {zoneIsDaylight, zoneMetazone} from "../time-zone/offsets.js";
import {dateList, dateListEntry} from "./calendar-data.js";
import type {CrDateFormatter, CrInstant, TimeZoneNameStyle} from "./types.js";

const NAMES_PER_METAZONE = 6;
const GENERIC_NAME_OFFSET = 4;

function gmtOffsetName(dataKey: string, offset: number, long: boolean): string {
  const [template = "", zero = "", minus = "", separator = ""] = dateList(dataKey, "gm");
  if (offset === 0) return zero;
  const absolute = Math.abs(offset);
  const hours = Math.floor(absolute / 60);
  const minutes = absolute % 60;
  const sign = offset < 0 ? minus : "+";
  const shortBody = minutes ? `${hours}${separator}${twoDigits(minutes)}` : String(hours);
  const body = long ? `${twoDigits(hours)}${separator}${twoDigits(minutes)}` : shortBody;

  return template.replace("{0}", sign + body);
}

function isGenericStyle(style: TimeZoneNameStyle): boolean {
  return style === "shortGeneric" || style === "longGeneric";
}

function observesDaylight(zone: string, year: number): boolean {
  return zoneIsDaylight(zone, Date.UTC(year, 0, 15)) || zoneIsDaylight(zone, Date.UTC(year, 6, 15));
}

function metazoneNameOffset(formatter: CrDateFormatter, instant: CrInstant, style: TimeZoneNameStyle, long: boolean): number {
  if (isGenericStyle(style) && observesDaylight(formatter.timeZone, instant.wallClock.year)) {
    return GENERIC_NAME_OFFSET + (long ? 1 : 0);
  }
  const daylight = !isGenericStyle(style) && zoneIsDaylight(formatter.timeZone, instant.utcMs);

  return (long ? 2 : 0) + (daylight ? 1 : 0);
}

function utcName(dataKey: string, style: TimeZoneNameStyle): string {
  if (isGenericStyle(style)) return gmtOffsetName(dataKey, 0, false);

  return style === "long" ? dateListEntry(dataKey, "tz", 0) : "UTC";
}

function metazoneName(formatter: CrDateFormatter, instant: CrInstant, style: TimeZoneNameStyle, long: boolean): string {
  const metazone = ZONE_METAZONES.indexOf(zoneMetazone(formatter.timeZone));
  if (metazone < 0) return "";

  return dateListEntry(formatter.dataKey, "tz", 1 + metazone * NAMES_PER_METAZONE + metazoneNameOffset(formatter, instant, style, long));
}

export function timeZoneName(formatter: CrDateFormatter, instant: CrInstant, style: TimeZoneNameStyle): string {
  if (style === "shortOffset") return gmtOffsetName(formatter.dataKey, instant.offset, false);
  if (style === "longOffset") return gmtOffsetName(formatter.dataKey, instant.offset, true);
  if (formatter.timeZone === "UTC") return utcName(formatter.dataKey, style);
  const long = style === "long" || style === "longGeneric";

  return metazoneName(formatter, instant, style, long) || gmtOffsetName(formatter.dataKey, instant.offset, long);
}
