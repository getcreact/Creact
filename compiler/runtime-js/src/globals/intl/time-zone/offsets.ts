import {engineOffset} from "./engine-offsets.js";
import {usesEngineOffsets} from "./local-zone.js";
import {fixedZoneOffset} from "./names.js";
import {findZone} from "./table.js";
import {tableIsDaylight, tableOffset} from "./table-offset.js";

export function zoneOffsetMinutes(zone: string, utcMs: number): number {
  const info = findZone(zone);
  if (!info) return fixedZoneOffset(zone) ?? 0;

  return usesEngineOffsets(info) ? engineOffset(utcMs) : tableOffset(info, utcMs);
}

export function zoneIsDaylight(zone: string, utcMs: number): boolean {
  const info = findZone(zone);
  if (!info) return false;
  if (usesEngineOffsets(info)) return engineOffset(utcMs) > info.standardOffset;

  return tableIsDaylight(info, utcMs);
}

export function zoneMetazone(zone: string): string {
  return findZone(zone)?.metazone ?? "";
}
