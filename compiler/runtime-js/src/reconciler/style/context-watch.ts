import {CrBoundedCache} from "../bounded-cache.js";
import {classSetOf} from "./class-list.js";
import {addStepNames, compoundSome, conditionSome, hasRelative, isDynamic, isStructural, nonEmpty, ruleIsStateSensitive} from "./context-conditions.js";
import {classOrTagMayBeTargeted, contextFacts, forgetContextFacts} from "./context-facts.js";
import {rulesTargeting} from "./context-index.js";
import {attrValueOfProps} from "./element-attrs.js";
import type {CrContextRule, CrProps} from "./types.js";

export interface CrAncestorWatch {
  readonly classes: ReadonlySet<string>;
  readonly attrs: ReadonlySet<string>;
  readonly anyState: boolean;
  readonly structure: boolean;
  readonly has: boolean;
  readonly hasInContext: boolean;
}

interface CrWatchDraft {
  classes: Set<string>;
  attrs: Set<string>;
  anyState: boolean;
  structure: boolean;
  has: boolean;
  hasInContext: boolean;
  watched: boolean;
}

const NO_CHANGES: readonly string[] = Object.freeze([]);

const WATCH_CACHE_LIMIT = 1024;

const watches = new CrBoundedCache<CrAncestorWatch | null>(WATCH_CACHE_LIMIT);

const tagSensitivity = new Map<string, boolean>();

export function clearContextCaches(): void {
  forgetContextFacts();
  watches.clear();
  tagSensitivity.clear();
}

function addRuleWatch(rule: CrContextRule, watch: CrWatchDraft): void {
  for (const step of rule.when.up ?? []) {
    watch.watched = true;
    addStepNames(step, watch.classes, watch.attrs);
    if (step.classes.length === 0 && compoundSome(step, isDynamic)) watch.anyState = true;

    if (compoundSome(step, hasRelative)) watch.hasInContext = true;
  }

  if (conditionSome(rule.when, isStructural)) watch.structure = true;

  if (nonEmpty(rule.when.is?.has)) watch.has = true;
}

function isWatching(watch: CrWatchDraft): boolean {
  return watch.watched || watch.structure || watch.has || watch.hasInContext;
}

function collectWatch(key: string, tag: string | undefined): CrAncestorWatch | null {
  const watch: CrWatchDraft = {
    classes: new Set(),
    attrs: new Set(),
    anyState: false,
    structure: false,
    has: false,
    hasInContext: false,
    watched: false,
  };
  for (const rule of rulesTargeting(key, tag)) addRuleWatch(rule, watch);

  return isWatching(watch) ? watch : null;
}

function mayNeedWatch(key: string, tag: string | undefined): boolean {
  const facts = contextFacts();
  if (!facts) return false;

  return facts.attrs.size > 0 || classOrTagMayBeTargeted(facts, key, tag);
}

export function ancestorWatchOf(key: string, tag?: string): CrAncestorWatch | null {
  if (!mayNeedWatch(key, tag)) return null;

  const cacheKey = `${key}|${tag ?? ""}`;
  const hit = watches.get(cacheKey);

  return hit !== undefined ? hit : watches.remember(cacheKey, collectWatch(key, tag));
}

export function isStateWatched(key: string): boolean {
  const facts = contextFacts();
  if (!facts) return false;

  if (facts.anyStateAncestor) return true;

  if (facts.stateClasses.size === 0) return false;

  for (const cls of classSetOf(key)) if (facts.stateClasses.has(cls)) return true;

  return false;
}

export function tagRulesAreStateSensitive(tag: string | undefined): boolean {
  if (!contextFacts()) return false;

  const cacheKey = tag ?? "";
  let sensitive = tagSensitivity.get(cacheKey);
  if (sensitive === undefined) {
    sensitive = rulesTargeting("", tag).some(ruleIsStateSensitive);
    tagSensitivity.set(cacheKey, sensitive);
  }

  return sensitive;
}

function appended(list: string[] | null, name: string): string[] {
  const out = list ?? [];
  out.push(name);

  return out;
}

function changedWatched(before: ReadonlySet<string>, after: ReadonlySet<string>, watched: ReadonlySet<string>): readonly string[] {
  let changed: string[] | null = null;
  for (const x of before) if (!after.has(x) && watched.has(x)) changed = appended(changed, x);
  for (const x of after) if (!before.has(x) && watched.has(x)) changed = appended(changed, x);

  return changed ?? NO_CHANGES;
}

export function watchedClassesChanged(before: string, after: string): readonly string[] {
  const facts = contextFacts();
  if (!facts || before === after || facts.ancestorClasses.size === 0) return NO_CHANGES;

  return changedWatched(classSetOf(before), classSetOf(after), facts.ancestorClasses);
}

export function watchedAttrsChanged(before: CrProps, after: CrProps): readonly string[] {
  const facts = contextFacts();
  if (!facts || before === after || facts.ancestorAttrs.size === 0) return NO_CHANGES;

  let changed: string[] | null = null;
  for (const name of facts.ancestorAttrs) {
    if (attrValueOfProps(before, name) !== attrValueOfProps(after, name)) {
      changed = appended(changed, name);
    }
  }

  return changed ?? NO_CHANGES;
}
