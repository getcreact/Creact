import {featureInstalled} from "../features.js";
import {matchContextRules} from "./context-match.js";
import {type CrContextMatch, type CrContextMatcher, setContextMatcher} from "./context-matcher.js";
import {ruleIsStateSensitive} from "./context-conditions.js";
import {contextFacts, contextRulesMayTarget} from "./context-facts.js";
import {contextRulesIn} from "./context-index.js";
import {ancestorWatchOf, clearContextCaches, isStateWatched, tagRulesAreStateSensitive, watchedAttrsChanged, watchedClassesChanged} from "./context-watch.js";
import type {CrMatchSubject} from "./types.js";
import {getStyleTable} from "./style-tables.js";
import type {CrContextRule, CrStyleTable} from "./types.js";
import {isUaEntry, uaStyleTable} from "./ua-styles.js";

const NO_RULES: readonly CrContextRule[] = Object.freeze([]);

function matchAllTables(subject: CrMatchSubject, mediaTables: CrStyleTable[]): CrContextMatch {
  return matchContextRules([uaStyleTable(), getStyleTable(), ...mediaTables], subject);
}

const contextMatcher: CrContextMatcher = {
  facts: contextFacts,
  mayTarget: contextRulesMayTarget,
  match: matchAllTables,
  ancestorWatchOf,
  isStateWatched,
  tagRulesAreStateSensitive,
  watchedClassesChanged,
  watchedAttrsChanged,
  rulesOfClass: (table, cls) => contextRulesIn(table).byClass.get(cls) ?? NO_RULES,
  classHasStateRule: (table, cls) => contextRulesIn(table).byClass.get(cls)?.some(ruleIsStateSensitive) ?? false,
  uaTable: uaStyleTable,
  isUaEntry,
  clear: clearContextCaches,
};

export default function installContextMatcher(): void {
  setContextMatcher(contextMatcher);
  featureInstalled("selectors");
}
