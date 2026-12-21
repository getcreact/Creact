import {classSetOf} from "./class-list.js";
import {type CrContextMatch, NO_CONTEXT_MATCH} from "./context-matcher.js";
import {contextRulesIn} from "./context-index.js";
import {attrValue} from "./element-attrs.js";
import {contextMatches} from "./element-match.js";
import stateMatches from "./element-states.js";
import {tagOf} from "./element-tag.js";
import type {CrContextRule, CrMatchSubject, CrStyleTable} from "./types.js";

let matchCount = 0;

function collect(rules: readonly CrContextRule[] | undefined, subject: CrMatchSubject, out: CrContextRule[]): void {
  if (!rules) return;

  for (const rule of rules) {
    if (rule.state && !stateMatches(subject, rule.state)) continue;

    if (contextMatches(rule.when, subject)) out.push(rule);
  }
}

export function matchContextRules(tables: readonly CrStyleTable[], subject: CrMatchSubject): CrContextMatch {
  matchCount++;
  const classSet = classSetOf(subject.classKey);
  const tag = tagOf(subject);
  const rules: CrContextRule[] = [];
  for (const table of tables) {
    const index = contextRulesIn(table);
    if (index.size === 0) continue;

    collect(index.any, subject, rules);
    if (tag !== undefined) collect(index.byTag.get(tag), subject, rules);

    for (const [name, attrRules] of index.byAttr) {
      if (attrValue(subject, name) !== null) collect(attrRules, subject, rules);
    }

    for (const cls of classSet) collect(index.byClass.get(cls), subject, rules);
  }

  if (rules.length === 0) return NO_CONTEXT_MATCH;

  return {rules, signature: rules.map((r) => r.id).join(",")};
}

export function contextMatchCount(): number {
  return matchCount;
}
