import twoDigits from "../../two-digits.js";
import {zoneTable} from "./table.js";

const ETC_GMT = /^etc\/gmt([+-])(\d{1,2})$/i;
const OFFSET_ZONE = /^([+-])(\d{2})(?::?(\d{2}))?$/;

function offsetZoneMinutes(name: string): number | null {
  const match = OFFSET_ZONE.exec(name);
  if (!match) return null;
  const hours = Number(match[2]);
  const minutes = Number(match[3] ?? "0");
  if (hours > 23 || minutes > 59) return null;
  const total = hours * 60 + minutes;

  return match[1] === "-" ? -total : total;
}

export function formatOffsetZone(minutes: number): string {
  const absolute = Math.abs(minutes);
  const sign = minutes < 0 ? "-" : "+";

  return `${sign}${twoDigits(Math.floor(absolute / 60))}:${twoDigits(absolute % 60)}`;
}

function canonicalEtcZone(sign: string, digits: string): string | null {
  const hours = Number(digits);
  if (digits.length === 2 && digits.startsWith("0")) return null;
  if (hours === 0) return "UTC";
  if (hours > (sign === "+" ? 12 : 14)) return null;

  return `Etc/GMT${sign}${hours}`;
}

export function canonicalTimeZone(name: string): string | null {
  const table = zoneTable();
  const lower = String(name).toLowerCase();
  if (lower === "utc" || table.utcAliases.has(lower)) return "UTC";

  const etc = ETC_GMT.exec(lower);
  if (etc) return canonicalEtcZone(etc[1] ?? "+", etc[2] ?? "");

  const offset = offsetZoneMinutes(lower);
  if (offset !== null) return formatOffsetZone(offset);

  return table.byName.get(lower)?.name ?? null;
}

export function fixedZoneOffset(canonical: string): number | null {
  if (canonical === "UTC") return 0;
  const etc = ETC_GMT.exec(canonical);
  if (etc) return (etc[1] === "+" ? -60 : 60) * Number(etc[2]);

  return offsetZoneMinutes(canonical);
}
