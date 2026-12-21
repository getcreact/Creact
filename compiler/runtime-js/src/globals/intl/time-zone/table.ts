import {UTC_ALIASES, ZONE_ALIAS_TARGET, ZONE_ALIASES, ZONE_EXPLICIT, ZONE_METAZONES, ZONE_NAMES, ZONE_RULES, ZONE_SPEC, ZONE_SPECS} from "../data/zones.js";
import {base36, base36List, decodeRule, expandFrontCoded, MINUTE} from "./decode.js";
import type {CrExplicitOffsets, CrZoneInfo, CrZoneRule, CrZoneSpec, CrZoneTable} from "./types.js";

const FIXED_SPEC: CrZoneSpec = {standardOffset: 0, rule: null, explicit: null, metazone: ""};

let table: CrZoneTable | null = null;

function decodeExplicit(text: string): CrExplicitOffsets {
  const [first = "", ...changes] = text.split(" ");
  const instants: number[] = [];
  const offsets: number[] = [];
  for (const change of changes) {
    const [minute = "", offset = ""] = change.split(":");
    instants.push(base36(minute) * MINUTE);
    offsets.push(base36(offset));
  }

  return {first: base36(first), instants, offsets};
}

function specMetazone(spec: string): string {
  return ZONE_METAZONES.find((key) => spec.endsWith(`,${key}`)) ?? "";
}

function decodeZoneSpec(spec: string, rules: readonly CrZoneRule[], explicits: readonly CrExplicitOffsets[]): CrZoneSpec {
  const metazone = specMetazone(spec);
  const offsets = metazone === "" ? spec : spec.slice(0, -metazone.length - 1);
  const [standard = "", reference = ""] = offsets.split(",");
  const explicit = reference.startsWith("x");

  return {
    standardOffset: base36(standard),
    rule: !explicit && reference !== "" ? (rules[base36(reference)] ?? null) : null,
    explicit: explicit ? (explicits[base36(reference.slice(1))] ?? null) : null,
    metazone,
  };
}

function decodeZones(): CrZoneInfo[] {
  const rules = ZONE_RULES.map(decodeRule);
  const explicits = ZONE_EXPLICIT.map(decodeExplicit);
  const specs = ZONE_SPECS.map((spec) => decodeZoneSpec(spec, rules, explicits));
  const specIndex = base36List(ZONE_SPEC);

  return expandFrontCoded(ZONE_NAMES).map((name, index) => ({
    name,
    index,
    ...(specs[specIndex[index] ?? 0] ?? FIXED_SPEC),
  }));
}

function indexZoneNames(zones: readonly CrZoneInfo[]): Map<string, CrZoneInfo> {
  const byName = new Map<string, CrZoneInfo>();
  for (const zone of zones) {
    byName.set(zone.name, zone);
    byName.set(zone.name.toLowerCase(), zone);
  }
  const targets = base36List(ZONE_ALIAS_TARGET);
  expandFrontCoded(ZONE_ALIASES).forEach((alias, index) => {
    const target = zones[targets[index] ?? -1];
    if (target) byName.set(alias.toLowerCase(), target);
  });

  return byName;
}

export function zoneTable(): CrZoneTable {
  if (table) return table;

  const zones = decodeZones();
  table = {
    zones,
    byName: indexZoneNames(zones),
    utcAliases: new Set(UTC_ALIASES.map((alias) => alias.toLowerCase())),
  };

  return table;
}

export function findZone(name: string): CrZoneInfo | undefined {
  const byName = zoneTable().byName;

  return byName.get(name) ?? byName.get(name.toLowerCase());
}

export function supportedTimeZones(): string[] {
  return zoneTable().zones.map((zone) => zone.name);
}
