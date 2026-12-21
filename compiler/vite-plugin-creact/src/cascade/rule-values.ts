import type {Declaration, Rule} from "lightningcss";

import {asObject} from "../values/lcss.js";
import type {CrDeclarationEntry, CrKeyframesRule, CrRuleLoc} from "./types.js";

export function locOf(rule: Rule): CrRuleLoc | undefined {
  const loc = (rule as {value?: {loc?: CrRuleLoc}}).value?.loc;

  return loc && typeof loc.line === "number" ? loc : undefined;
}

export function keyframesName(value: CrKeyframesRule): string {
  const rawName: unknown = value.name;
  const nested = asObject(rawName)?.value;
  if (typeof rawName === "string") return rawName;

  return typeof nested === "string" ? nested : "";
}

export function declarationEntries(normal: readonly Declaration[], important: readonly Declaration[]): CrDeclarationEntry[] {
  return [...normal.map((decl) => ({decl, important: false})), ...important.map((decl) => ({decl, important: true}))];
}
