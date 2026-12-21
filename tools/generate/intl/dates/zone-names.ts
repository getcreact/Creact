import {METAZONES} from "../metazones.ts";
import {PROBES} from "./constants.ts";
import {partValue} from "./parts.ts";
import type {ZoneNames} from "./types.ts";

type ZoneStyle = Intl.DateTimeFormatOptions["timeZoneName"];

const SIBLING_ZONES: Readonly<Record<string, string>> = {
  ce: "Europe/Amsterdam",
  we: "Atlantic/Canary",
  ee: "Europe/Helsinki",
  gmt: "Africa/Abidjan",
  ue: "America/Toronto",
  uc: "America/Winnipeg",
  um: "America/Edmonton",
  up: "America/Vancouver",
  ak: "America/Juneau",
};

const JANUARY = Date.UTC(2026, 0, 15);
const JULY = Date.UTC(2026, 6, 15);
const NO_ZONE_NAMES: readonly string[] = ["", "", "", "", "", ""];

function zonePart(locale: string, zone: string, style: ZoneStyle, time: number): string {
  return partValue(new Intl.DateTimeFormat(locale, {timeZone: zone, timeZoneName: style}).formatToParts(time), "timeZoneName");
}

function gmtSeparator(long: string, locale: string): string {
  const separator = /05(.)00/.exec(long)?.[1];
  if (separator === undefined) throw new Error(`gmt separator ${locale} ${long}`);

  return separator;
}

export function gmtData(locale: string): string[] {
  const zoneName = (zone: string, style: ZoneStyle) => zonePart(locale, zone, style, PROBES[0] ?? 0);
  const short = zoneName("-05:00", "short");
  const match = /^(.*?)([-−])5(.*)$/.exec(short);
  if (!match) throw new Error(`gmt ${locale} ${short}`);
  const [, prefix = "", minus = "", suffix = ""] = match;
  const long = zoneName("-05:00", "long");
  const separator = gmtSeparator(long, locale);
  const zero = zoneName("+00:00", "short");
  const actual = [zoneName("+05:30", "short"), long, zoneName("+05:30", "long")];
  const expected = [`${prefix}+5${separator}30${suffix}`, `${prefix}${minus}05${separator}00${suffix}`, `${prefix}+05${separator}30${suffix}`];
  if (actual.join() !== expected.join()) throw new Error(`gmt check ${locale}: ${actual} vs ${expected}`);

  return [`${prefix}{0}${suffix}`, zero, minus, separator];
}

function isGmtName(name: string): boolean {
  return /^(GMT|UTC)([-+−]|$)/.test(name);
}

function genericName(locale: string, id: string, zone: string, style: ZoneStyle): string {
  const name = zonePart(locale, zone, style, JANUARY);
  const sibling = SIBLING_ZONES[id];
  const sameForSibling = sibling !== undefined && zonePart(locale, sibling, style, JANUARY) === name;

  return sameForSibling && !isGmtName(name) ? name : "";
}

function metazoneNames(locale: string, id: string, zone: string): readonly string[] {
  const shortStandard = zonePart(locale, zone, "short", JANUARY);
  const shortDaylight = zonePart(locale, zone, "short", JULY);
  const longStandard = zonePart(locale, zone, "long", JANUARY);
  const longDaylight = zonePart(locale, zone, "long", JULY);
  const hasDaylight = shortStandard !== shortDaylight || longStandard !== longDaylight;
  if (/^(America|Pacific)\//.test(zone) && !locale.startsWith("en")) return NO_ZONE_NAMES;

  return [
    isGmtName(shortStandard) ? "" : shortStandard,
    hasDaylight && !isGmtName(shortDaylight) ? shortDaylight : "",
    isGmtName(longStandard) ? "" : longStandard,
    hasDaylight && !isGmtName(longDaylight) ? longDaylight : "",
    genericName(locale, id, zone, "shortGeneric"),
    genericName(locale, id, zone, "longGeneric"),
  ];
}

export function zoneNames(locale: string): ZoneNames {
  return {
    utc: zonePart(locale, "UTC", "long", JANUARY),
    mz: METAZONES.map(([id, zone]) => metazoneNames(locale, id, zone)),
  };
}
