import {CrBoundedCache} from "../reconciler/bounded-cache.js";
import {contextMatches, matchWithScope} from "../reconciler/style/element-match.js";
import type {CrContextCondition, CrMatchNode} from "../reconciler/style/types.js";
import {parseList} from "./selector-parser.js";
import {selectorError} from "./selector-syntax.js";

type CrSelector = readonly CrContextCondition[];

const cache = new CrBoundedCache<CrSelector>(256);

function parseSelectorText(selector: string): CrSelector {
  const text = String(selector).trim();
  if (text.length === 0) throw selectorError(selector, "empty selector");

  return parseList(text, selector);
}

export function parseSelector(selector: string): CrSelector {
  return cache.getOrCreate(selector, () => parseSelectorText(selector));
}

export function selectorMatches(selector: CrSelector, node: CrMatchNode, scope: CrMatchNode | null): boolean {
  return matchWithScope(scope, () => selector.some((condition) => contextMatches(condition, node)));
}
