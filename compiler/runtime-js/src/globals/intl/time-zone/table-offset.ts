import {explicitOffset, ruleIsDaylight, ruleOffset} from "./rules.js";
import type {CrZoneEra, CrZoneEraLookup, CrZoneInfo} from "./types.js";

let historicEraOf: CrZoneEraLookup | null = null;

export function installZoneHistory(lookup: CrZoneEraLookup): void {
  historicEraOf = lookup;
}

function historicEra(zone: CrZoneInfo, utcMs: number): CrZoneEra | null {
  return historicEraOf?.(zone.index, utcMs) ?? null;
}

function eraOffset(era: CrZoneEra, utcMs: number): number {
  return era.rule ? ruleOffset(era.offset, era.rule, utcMs) : era.offset;
}

function eraIsDaylight(era: CrZoneEra, utcMs: number): boolean {
  return era.rule ? ruleIsDaylight(era.offset, era.rule, utcMs) : era.daylight;
}

export function tableOffset(zone: CrZoneInfo, utcMs: number): number {
  const era = historicEra(zone, utcMs);
  if (era) return eraOffset(era, utcMs);
  if (zone.rule) return ruleOffset(zone.standardOffset, zone.rule, utcMs);
  if (zone.explicit) return explicitOffset(zone.explicit, utcMs);

  return zone.standardOffset;
}

export function tableIsDaylight(zone: CrZoneInfo, utcMs: number): boolean {
  const era = historicEra(zone, utcMs);
  if (era) return eraIsDaylight(era, utcMs);

  return zone.rule !== null && ruleIsDaylight(zone.standardOffset, zone.rule, utcMs);
}
