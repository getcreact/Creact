import {classSetOf} from "./class-list.js";
import {addConditionNames, addStepNames, compoundSome, conditionSome, isDynamic, isFocusWithin, isSiblingBound, NO_TEST, nestedConditions} from "./context-conditions.js";
import {ANY_ANCHOR, allRuleTables, anchorAttrOf, contextRulesIn} from "./context-index.js";
import {attrValueOfProps} from "./element-attrs.js";
import {tagOfProps} from "./element-tag.js";
import type {CrContextRule, CrProps} from "./types.js";

export interface CrContextFacts {
  readonly targets: ReadonlySet<string>;
  readonly tags: ReadonlySet<string>;
  readonly attrs: ReadonlySet<string>;
  readonly anyRules: boolean;
  readonly ancestorClasses: ReadonlySet<string>;
  readonly ancestorAttrs: ReadonlySet<string>;
  readonly stateClasses: ReadonlySet<string>;
  readonly anyStateAncestor: boolean;
  readonly siblings: boolean;
  readonly focusWithin: boolean;
}

interface CrFactsDraft {
  targets: Set<string>;
  tags: Set<string>;
  attrs: Set<string>;
  anyRules: boolean;
  ancestorClasses: Set<string>;
  ancestorAttrs: Set<string>;
  stateClasses: Set<string>;
  anyStateAncestor: boolean;
  siblings: boolean;
  focusWithin: boolean;
}

let cachedFacts: CrContextFacts | null | undefined;

function addRuleFacts(rule: CrContextRule, facts: CrFactsDraft): void {
  const attr = anchorAttrOf(rule);
  if (rule.className !== ANY_ANCHOR) facts.targets.add(rule.className);
  else if (rule.when.is?.tag !== undefined) facts.tags.add(rule.when.is.tag);
  else if (attr !== undefined) facts.attrs.add(attr);
  else facts.anyRules = true;

  for (const cond of nestedConditions(rule.when.is ?? NO_TEST)) {
    addConditionNames(cond, facts.ancestorClasses, facts.ancestorAttrs);
  }

  for (const step of rule.when.up ?? []) {
    addStepNames(step, facts.ancestorClasses, facts.ancestorAttrs);
    if (!compoundSome(step, isDynamic)) continue;

    for (const cls of step.classes) facts.stateClasses.add(cls);
    if (step.classes.length === 0) facts.anyStateAncestor = true;
  }

  if (conditionSome(rule.when, isSiblingBound)) facts.siblings = true;

  if (conditionSome(rule.when, isFocusWithin)) facts.focusWithin = true;
}

function collectFacts(): CrContextFacts | null {
  const facts: CrFactsDraft = {
    targets: new Set(),
    tags: new Set(),
    attrs: new Set(),
    anyRules: false,
    ancestorClasses: new Set(),
    ancestorAttrs: new Set(),
    stateClasses: new Set(),
    anyStateAncestor: false,
    siblings: false,
    focusWithin: false,
  };
  for (const table of allRuleTables()) {
    const {byClass, byTag, byAttr, any} = contextRulesIn(table);
    for (const rules of [...byClass.values(), ...byTag.values(), ...byAttr.values(), any]) {
      for (const rule of rules) addRuleFacts(rule, facts);
    }
  }

  const matchesAnything = facts.targets.size > 0 || facts.tags.size > 0 || facts.attrs.size > 0 || facts.anyRules;

  return matchesAnything ? facts : null;
}

export function contextFacts(): CrContextFacts | null {
  if (cachedFacts === undefined) cachedFacts = collectFacts();

  return cachedFacts;
}

export function forgetContextFacts(): void {
  cachedFacts = undefined;
}

function anyTargetClass(facts: CrContextFacts, key: string): boolean {
  if (facts.targets.size === 0) return false;

  for (const cls of classSetOf(key)) if (facts.targets.has(cls)) return true;

  return false;
}

function anyTargetAttr(facts: CrContextFacts, props: CrProps): boolean {
  for (const name of facts.attrs) if (attrValueOfProps(props, name) !== null) return true;

  return false;
}

export function classOrTagMayBeTargeted(facts: CrContextFacts, key: string, tag: string | undefined): boolean {
  if (facts.anyRules || (tag !== undefined && facts.tags.has(tag))) return true;

  return anyTargetClass(facts, key);
}

export function contextRulesMayTarget(key: string, props: CrProps): boolean {
  const facts = contextFacts();
  if (!facts) return false;

  return classOrTagMayBeTargeted(facts, key, tagOfProps(props)) || anyTargetAttr(facts, props);
}
