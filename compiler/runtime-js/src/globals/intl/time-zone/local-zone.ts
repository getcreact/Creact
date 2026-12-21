import {platformLocale} from "../../platform-shim.js";
import {engineSeasonOffsets, matchesSeasons, seasonInstants} from "./engine-offsets.js";
import {canonicalTimeZone, formatOffsetZone} from "./names.js";
import {zoneTable} from "./table.js";
import type {CrSeasonPair, CrZoneInfo} from "./types.js";

const ENGINE_CHECK_LIFETIME = 1000;

const GUESS_BY_OFFSETS: Readonly<Record<string, string>> = {
  "0/60": "Europe/London",
  "60/120": "Europe/Berlin",
  "120/180": "Europe/Bucharest",
  "60/60": "Africa/Lagos",
  "120/120": "Africa/Johannesburg",
  "180/180": "Europe/Moscow",
  "210/210": "Asia/Tehran",
  "240/240": "Asia/Dubai",
  "270/270": "Asia/Kabul",
  "300/300": "Asia/Karachi",
  "330/330": "Asia/Calcutta",
  "345/345": "Asia/Katmandu",
  "360/360": "Asia/Dhaka",
  "390/390": "Asia/Rangoon",
  "420/420": "Asia/Jakarta",
  "480/480": "Asia/Shanghai",
  "540/540": "Asia/Tokyo",
  "570/570": "Australia/Darwin",
  "600/600": "Australia/Brisbane",
  "630/570": "Australia/Adelaide",
  "660/600": "Australia/Sydney",
  "780/720": "Pacific/Auckland",
  "825/765": "Pacific/Chatham",
  "-60/-60": "Atlantic/Cape_Verde",
  "-120/-60": "America/Godthab",
  "-180/-180": "America/Sao_Paulo",
  "-180/-240": "America/Santiago",
  "-210/-150": "America/St_Johns",
  "-240/-180": "America/Halifax",
  "-240/-240": "America/Caracas",
  "-300/-240": "America/New_York",
  "-300/-300": "America/Bogota",
  "-360/-300": "America/Chicago",
  "-360/-360": "America/Mexico_City",
  "-420/-360": "America/Denver",
  "-420/-420": "America/Phoenix",
  "-480/-420": "America/Los_Angeles",
  "-540/-480": "America/Anchorage",
  "-600/-600": "Pacific/Honolulu",
};

let engineCheck: {zone: string; until: number; uses: boolean} | null = null;
let guessCache: {january: number; july: number; zone: string} | null = null;
let hostZoneCache: {host: string; zone: string | null} | null = null;

function zoneForOffsets(january: number, july: number): string | undefined {
  if (january === 0 && july === 0) return "UTC";

  return GUESS_BY_OFFSETS[`${january}/${july}`];
}

function tableZoneMatching(seasons: CrSeasonPair, offsets: CrSeasonPair): string | undefined {
  return zoneTable().zones.find((zone) => matchesSeasons(zone, seasons, offsets))?.name;
}

function guessLocalZone(): string {
  const seasons = seasonInstants();
  const offsets = engineSeasonOffsets(seasons);
  const [january, july] = offsets;
  if (guessCache?.january === january && guessCache.july === july) return guessCache.zone;

  const zone = zoneForOffsets(january, july) ?? tableZoneMatching(seasons, offsets) ?? formatOffsetZone(Math.min(january, july));
  guessCache = {january, july, zone};

  return zone;
}

export function localTimeZone(): string {
  const host = platformLocale().timeZone;
  if (!host) return guessLocalZone();
  if (hostZoneCache?.host === host) return hostZoneCache.zone ?? guessLocalZone();

  const canonical = canonicalTimeZone(host);
  hostZoneCache = {host, zone: canonical};

  return canonical ?? guessLocalZone();
}

export function usesEngineOffsets(zone: CrZoneInfo): boolean {
  if (zone.name !== localTimeZone()) return false;

  const now = Date.now();
  if (engineCheck?.zone === zone.name && now < engineCheck.until) return engineCheck.uses;

  const seasons = seasonInstants();
  const uses = matchesSeasons(zone, seasons, engineSeasonOffsets(seasons));
  engineCheck = {zone: zone.name, until: now + ENGINE_CHECK_LIFETIME, uses};

  return uses;
}
