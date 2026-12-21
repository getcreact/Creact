import {tableOffset} from "./table-offset.js";
import type {CrSeasonPair, CrZoneInfo} from "./types.js";

export function engineOffset(utcMs: number): number {
  const offset = -new Date(utcMs).getTimezoneOffset();

  return Number.isNaN(offset) ? 0 : offset;
}

export function seasonInstants(): CrSeasonPair {
  const year = new Date().getUTCFullYear();

  return [Date.UTC(year, 0, 1), Date.UTC(year, 6, 1)];
}

export function engineSeasonOffsets(seasons: CrSeasonPair): CrSeasonPair {
  return [engineOffset(seasons[0]), engineOffset(seasons[1])];
}

export function matchesSeasons(zone: CrZoneInfo, seasons: CrSeasonPair, offsets: CrSeasonPair): boolean {
  return tableOffset(zone, seasons[0]) === offsets[0] && tableOffset(zone, seasons[1]) === offsets[1];
}
