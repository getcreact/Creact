import type {CrStyleObject, CrStyleTable} from "./types.js";
import {type CrUaRule, uaRule} from "./ua-rule.js";

const UA_RANK = -1;

const BOLD = {fontWeight: 700};

const ITALIC = {fontStyle: "italic"};

const MONOSPACE = {fontFamily: "monospace"};

function heading(name: string, size: string, margin: number): CrUaRule {
  return uaRule(name, {fontSize: size, ...BOLD, marginTop: margin, marginBottom: margin});
}

const UNDERLINE = {textDecorationLine: "underline"};

const LINE_THROUGH = {textDecorationLine: "line-through"};

const RULES: readonly CrUaRule[] = [
  heading("h1", "200%", 21.44),
  heading("h2", "150%", 19.92),
  heading("h3", "117%", 18.72),
  heading("h4", "100%", 21.28),
  heading("h5", "83%", 22.18),
  heading("h6", "67%", 24.98),
  uaRule("strong", BOLD),
  uaRule("b", BOLD),
  uaRule("em", ITALIC),
  uaRule("i", ITALIC),
  uaRule("cite", ITALIC),
  uaRule("u", UNDERLINE),
  uaRule("s", LINE_THROUGH),
  uaRule("code", MONOSPACE),
  uaRule("kbd", MONOSPACE),
  uaRule("pre", {...MONOSPACE, whiteSpace: "pre", marginTop: 16, marginBottom: 16}),
  uaRule("small", {fontSize: "83%"}),
  uaRule("mark", {backgroundColor: "#ffff00", color: "#000000"}),
  uaRule("hr", {
    marginTop: 8,
    marginBottom: 8,
    borderTopWidth: 1,
    borderTopColor: "#808080",
    alignSelf: "stretch",
  }),
  uaRule("a", {color: "#0000ee", textDecorationLine: "underline", cursor: "pointer"}, "any-link"),
];

const UA_ENTRIES = new WeakSet<CrStyleObject>();

type CrUaRuleSource = () => readonly CrUaRule[];

const featureRules = new Set<CrUaRuleSource>();

let uaTable: CrStyleTable | null = null;

export function registerUaRules(rules: CrUaRuleSource): void {
  if (featureRules.has(rules)) return;

  featureRules.add(rules);
  uaTable = null;
}

function allUaRules(): CrUaRule[] {
  return [RULES, ...[...featureRules].map((rules) => rules())].flat();
}

function buildTable(): CrStyleTable {
  const table: CrStyleTable = {};
  for (const [selector, when, props] of allUaRules()) {
    const entry = Object.freeze({...props, _target: "*", _when: when, _rank: UA_RANK});
    UA_ENTRIES.add(entry);
    table[`&ua:${selector}`] = entry;
  }

  return Object.freeze(table);
}

export function uaStyleTable(): CrStyleTable {
  uaTable ??= buildTable();

  return uaTable;
}

export function isUaEntry(entry: CrStyleObject): boolean {
  return UA_ENTRIES.has(entry);
}
