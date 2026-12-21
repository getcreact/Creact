import type {MediaCondition, MediaList, MediaQuery} from "lightningcss";

import {ALWAYS, andConditions, NEVER, notCondition, orConditions} from "./conditions.js";
import {featureCondition} from "./media-feature-condition.js";
import type {CrCondition} from "./types.js";

function operationCondition(operator: string, conditions: readonly MediaCondition[]): CrCondition | null {
  const combine = operator === "and" ? andConditions : operator === "or" ? orConditions : null;
  if (combine == null) return null;

  let combined: CrCondition = operator === "and" ? ALWAYS : NEVER;
  for (const condition of conditions) {
    const part = conditionRanges(condition);
    if (part == null) return null;

    combined = combine(combined, part);
  }

  return combined;
}

function conditionRanges(condition: MediaCondition | null | undefined): CrCondition | null {
  if (!condition) return ALWAYS;

  switch (condition.type) {
    case "feature":
      return featureCondition(condition.value);
    case "not": {
      const inner = conditionRanges(condition.value);

      return inner && notCondition(inner);
    }
    case "operation":
      return operationCondition(condition.operator, condition.conditions);
    default:
      return null;
  }
}

function mediaTypeMatches(query: MediaQuery): boolean {
  const type: unknown = query.mediaType;

  return type == null || type === "all" || type === "screen";
}

function queryCondition(query: MediaQuery): CrCondition | null {
  const condition = mediaTypeMatches(query) ? conditionRanges(query.condition) : NEVER;
  if (query.qualifier !== "not") return condition;

  return condition && notCondition(condition);
}

interface CrMediaCondition {
  readonly condition: CrCondition;
  readonly unsupported: boolean;
}

export function mediaCondition(list: MediaList | null | undefined): CrMediaCondition {
  const queries = list?.mediaQueries ?? [];
  if (queries.length === 0) return {condition: ALWAYS, unsupported: false};

  let ranges: CrCondition = NEVER;
  let unsupported = false;
  for (const query of queries) {
    const condition = queryCondition(query);
    if (condition == null) unsupported = true;
    else ranges = orConditions(ranges, condition);
  }

  return {condition: ranges, unsupported};
}
