import {intern} from "../codegen.ts";
import zoneAliases from "./aliases.ts";
import {b36, encodeEras, ruleText} from "./encode.ts";
import {verifyEras} from "./era-check.ts";
import {currentEraStart, fitEras} from "./eras.ts";
import {goldenNames, metazoneOf} from "./metazone.ts";
import {zoneOffset, zoneTransitions} from "./offsets.ts";
import {fitRule, ruleTransitions, sameTransitions} from "./rules.ts";
import {MINUTE} from "./time.ts";
import type {Transition, ZoneHistory, ZonesData, ZonesReport} from "./types.ts";

interface ZoneSpec {
  readonly text: string;
  readonly current: readonly Transition[];
}

interface SpecTables {
  readonly rules: string[];
  readonly explicit: string[];
  readonly report: ZonesReport;
}

const FIT_FROM = 2024;
const FIT_TO = 2035;
const EXPLICIT_FROM = 2020;
const EXPLICIT_TO = 2040;
const HISTORY_FROM = 1970;
const FIT_START = Date.UTC(FIT_FROM, 0, 1);
const FIT_END = Date.UTC(FIT_TO + 1, 0, 1);
const EXPLICIT_START = Date.UTC(EXPLICIT_FROM, 0, 1);
const HISTORY_START = Date.UTC(HISTORY_FROM, 0, 1);

function fixedSpec(zone: string, report: ZonesReport): ZoneSpec {
  report.fixedOffset++;

  return {text: b36(zoneOffset(zone, Date.UTC(2026, 0, 1))), current: []};
}

function explicitSpec(zone: string, all: readonly Transition[], tables: SpecTables): ZoneSpec {
  const listed = all.filter((t) => t.at >= EXPLICIT_START);
  const first = zoneOffset(zone, EXPLICIT_START);
  const text = [b36(first), ...listed.map((t) => `${b36(t.at / MINUTE)}:${b36(t.after)}`)].join(" ");
  tables.report.explicit.push(zone);

  return {text: `${b36(first)},x${b36(intern(tables.explicit, text))}`, current: listed};
}

function zoneSpecOf(zone: string, all: readonly Transition[], tables: SpecTables): ZoneSpec {
  const fitted = all.filter((t) => t.at >= FIT_START && t.at < FIT_END);
  if (fitted.length === 0) return fixedSpec(zone, tables.report);

  const rule = fitRule(fitted);
  if (!rule || !sameTransitions(ruleTransitions(rule, FIT_FROM, FIT_TO), fitted)) return explicitSpec(zone, all, tables);

  tables.report.rule++;

  return {
    text: `${b36(rule.std)},${b36(intern(tables.rules, ruleText(rule)))}`,
    current: ruleTransitions(rule, HISTORY_FROM - 1, FIT_TO),
  };
}

function zoneHistoryOf(zone: string, all: readonly Transition[], current: readonly Transition[], history: ZoneHistory): number {
  const actual = all.filter((t) => t.at < FIT_END);
  const until = currentEraStart(
    actual,
    current.filter((t) => t.at < FIT_END),
  );
  if (until <= HISTORY_START) return 0;

  const transitions = actual.filter((t) => t.at < until);
  const first = zoneOffset(zone, HISTORY_START);
  const eras = fitEras(transitions, first, HISTORY_START, until, zoneOffset(zone, until));
  verifyEras(zone, eras, transitions, first, until);

  return intern(history.eras, encodeEras(eras, until, history.rules)) + 1;
}

export default function collectZones(): ZonesData {
  const canonical = Intl.supportedValuesOf("timeZone").slice().sort();
  const golden = goldenNames();
  const tables: SpecTables = {rules: [], explicit: [], report: {fixedOffset: 0, rule: 0, explicit: []}};
  const specs: string[] = [];
  const history: ZoneHistory = {rules: [], eras: [], index: []};
  const zoneSpec = canonical.map((zone) => {
    const metazone = metazoneOf(zone, golden);
    const all = zoneTransitions(zone, HISTORY_FROM, EXPLICIT_TO);
    const {text, current} = zoneSpecOf(zone, all, tables);
    history.index.push(zoneHistoryOf(zone, all, current, history));

    return intern(specs, metazone ? `${text},${metazone}` : text);
  });

  const aliases = zoneAliases(new Set(canonical));
  const utcAliases = aliases.filter(([, target]) => target === "UTC").map(([name]) => name);
  const otherAliases = aliases.filter(([, target]) => target !== "UTC");
  const {rules, explicit, report} = tables;

  return {canonical, zoneSpec, specs, rules, explicit, zoneAliases: otherAliases, utcAliases, history, report};
}
