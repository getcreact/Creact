import type {CrAncestorStep, CrCompoundTest, CrContextCondition, CrContextRule} from "./types.js";

type CrCompoundCheck = (test: CrCompoundTest & Pick<Partial<CrAncestorStep>, "rel">) => boolean;

const DYNAMIC_STATES: ReadonlySet<string> = new Set(["hover", "active", "focus", "focus-visible", "focus-within"]);

export const NO_TEST: CrCompoundTest = Object.freeze({});

export function nestedConditions(test: CrCompoundTest): CrContextCondition[] {
  return [...(test.not ?? []), ...(test.any ?? []).flat(), ...(test.has ?? []).map((h) => h.sel), ...(test.pseudo ?? []).flatMap((p) => (typeof p === "string" ? [] : (p.of ?? [])))];
}

export function compoundSome(test: CrCompoundTest, check: CrCompoundCheck): boolean {
  return check(test) || nestedConditions(test).some((c) => conditionSome(c, check));
}

export function conditionSome(cond: CrContextCondition, check: CrCompoundCheck): boolean {
  return compoundSome(cond.is ?? NO_TEST, check) || (cond.up?.some((step) => compoundSome(step, check)) ?? false);
}

export function nonEmpty(list: readonly unknown[] | undefined): boolean {
  return list !== undefined && list.length > 0;
}

function mentionsState(test: CrCompoundTest, matches: (state: string) => boolean): boolean {
  if (test.state !== undefined && matches(test.state)) return true;

  return test.states?.some(matches) ?? false;
}

export const isDynamic: CrCompoundCheck = (t) => mentionsState(t, (s) => DYNAMIC_STATES.has(s));

export const isFocusWithin: CrCompoundCheck = (t) => mentionsState(t, (s) => s === "focus-within");

export const hasRelative: CrCompoundCheck = (t) => nonEmpty(t.has);

export const isStructural: CrCompoundCheck = (t) => t.rel !== undefined || nonEmpty(t.pseudo) || nonEmpty(t.has);

const countsMatchingSiblings: CrCompoundCheck = (t) => t.pseudo?.some((p) => typeof p !== "string" && p.of !== undefined) ?? false;

export const isSiblingBound: CrCompoundCheck = (t) => t.rel !== undefined || (t.has?.some((h) => h.rel === "next" || h.rel === "sibling") ?? false) || countsMatchingSiblings(t);

export function ruleIsStateSensitive(rule: CrContextRule): boolean {
  return rule.state !== null || compoundSome(rule.when.is ?? NO_TEST, isDynamic);
}

function addTestNames(test: CrCompoundTest, classes: Set<string>, attrs: Set<string>): void {
  for (const attr of test.attrs ?? []) attrs.add(attr[0]);
  for (const cond of nestedConditions(test)) addConditionNames(cond, classes, attrs);
}

export function addConditionNames(cond: CrContextCondition, classes: Set<string>, attrs: Set<string>): void {
  for (const cls of cond.self ?? []) classes.add(cls);
  if (cond.is) addTestNames(cond.is, classes, attrs);
  for (const step of cond.up ?? []) addStepNames(step, classes, attrs);
}

export function addStepNames(step: CrAncestorStep, classes: Set<string>, attrs: Set<string>): void {
  for (const cls of step.classes) classes.add(cls);
  addTestNames(step, classes, attrs);
}
