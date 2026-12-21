import {ZONE_ERA_INDEX, ZONE_ERA_RULES, ZONE_ERAS} from "../data/zone-history.js";
import {base36, base36List, decodeRule, MINUTE} from "./decode.js";
import type {CrZoneEra, CrZoneRule} from "./types.js";

const QUARTER_HOUR = 15 * MINUTE;

interface CrZoneHistory {
  readonly eras: readonly CrZoneEra[];
  readonly until: number;
}

let rules: readonly CrZoneRule[] | null = null;
let eraIndex: readonly number[] | null = null;
const histories = new Map<number, CrZoneHistory>();

function decodeStep(text: string): number {
  return text.startsWith("~") ? base36(text.slice(1)) * MINUTE : base36(text) * QUARTER_HOUR;
}

function eraRules(): readonly CrZoneRule[] {
  rules ??= ZONE_ERA_RULES.map(decodeRule);

  return rules;
}

function decodeEra(spec: string, from: number): CrZoneEra {
  const daylight = spec.endsWith("+");
  const [offset = "", rule] = (daylight ? spec.slice(0, -1) : spec).split("/");

  return {
    from,
    offset: base36(offset),
    rule: rule === undefined ? null : (eraRules()[base36(rule)] ?? null),
    daylight,
  };
}

function decodeHistory(text: string): CrZoneHistory {
  const [first = "", ...changes] = text.split(" ");
  const until = changes.pop() ?? "";
  const eras = [decodeEra(first, Number.NEGATIVE_INFINITY)];
  let from = 0;
  for (const change of changes) {
    const [step = "", spec = ""] = change.split(":");
    from += decodeStep(step);
    eras.push(decodeEra(spec, from));
  }

  return {eras, until: from + decodeStep(until)};
}

function zoneHistory(zone: number): CrZoneHistory | null {
  eraIndex ??= base36List(ZONE_ERA_INDEX);
  const entry = eraIndex[zone] ?? 0;
  const text = ZONE_ERAS[entry - 1];
  if (text === undefined) return null;

  let history = histories.get(entry);
  if (!history) {
    history = decodeHistory(text);
    histories.set(entry, history);
  }

  return history;
}

function eraAt(eras: readonly CrZoneEra[], utcMs: number): CrZoneEra | null {
  let low = 1;
  let high = eras.length;
  while (low < high) {
    const middle = (low + high) >> 1;
    if ((eras[middle]?.from ?? Number.POSITIVE_INFINITY) <= utcMs) low = middle + 1;
    else high = middle;
  }

  return eras[low - 1] ?? null;
}

export default function historicZoneEra(zone: number, utcMs: number): CrZoneEra | null {
  const history = zoneHistory(zone);
  if (!history || !(utcMs < history.until)) return null;

  return eraAt(history.eras, utcMs);
}
