import {CrBoundedCache} from "../bounded-cache.js";
import {CrCascadeMerge, type CrClassStyle} from "./class-cascade.js";
import {classKeyOf, classList} from "./class-list.js";
import {type CrContextMatch, contextMayTarget, isUaEntry, matchContext, NO_CONTEXT_MATCH} from "./context-matcher.js";
import {isCustomPropertyName} from "./custom-property.js";
import {getMatchingMediaTables} from "./media-tables.js";
import {elementVarNames, getStyleTable, tableHasVars} from "./style-tables.js";
import type {CrContextRule, CrMatchNode, CrMatchSubject, CrProps, CrStyleObject, CrStyleTable, CrVariantFlags, CrVariantState} from "./types.js";
import coerceCssValue from "./value-coercion.js";
import {variantBits, variantsInBits} from "./variant-cascade.js";
import {readsDefinedVar} from "./var-usage.js";
import {containsVarCall} from "./vars.js";

const EMPTY_CLASS_STYLE: CrClassStyle = Object.freeze({
  normal: Object.freeze({}) as CrStyleObject,
  important: null,
  usesElementVars: false,
});

const NO_STATE: CrVariantFlags = Object.freeze({});

const CLASS_CACHE_LIMIT = 1024;

const classStyleCache = new CrBoundedCache<CrClassStyle>(CLASS_CACHE_LIMIT);

let cachedForMediaTables: CrStyleTable[] | null = null;

export function clearClassStyles(): void {
  classStyleCache.clear();
  cachedForMediaTables = null;
}

function classStyleCacheFor(mediaTables: CrStyleTable[]): CrBoundedCache<CrClassStyle> {
  if (cachedForMediaTables !== mediaTables) {
    classStyleCache.clear();
    cachedForMediaTables = mediaTables;
  }

  return classStyleCache;
}

function flagsOf(state: CrVariantState | CrVariantFlags | undefined): CrVariantFlags {
  if (!state) return NO_STATE;

  return typeof state === "string" ? {[state]: true} : state;
}

function matchSubject(key: string, props: CrProps, state: CrVariantState | CrVariantFlags | undefined, node: CrMatchNode | null, type: string | undefined): CrMatchSubject {
  return {
    classKey: key,
    variantState: flagsOf(state),
    parent: node?.parent ?? null,
    rawProps: props,
    children: node?.children,
    kind: "element",
    type: type ?? node?.type,
    node,
  };
}

function contextOf(
  key: string,
  props: CrProps,
  state: CrVariantState | CrVariantFlags | undefined,
  node: CrMatchNode | null,
  type: string | undefined,
  mediaTables: CrStyleTable[],
): CrContextMatch {
  if (!contextMayTarget(key, props)) return NO_CONTEXT_MATCH;

  return matchContext(matchSubject(key, props, state, node, type), mediaTables);
}

export function resolveElementStyle(props: CrProps, state: CrVariantState | CrVariantFlags | undefined, node: CrMatchNode | null, type: string | undefined): CrClassStyle {
  const key = classKeyOf(props.className);
  const mediaTables = getMatchingMediaTables();
  const context = contextOf(key, props, state, node, type, mediaTables);
  if (key.length === 0 && context.rules.length === 0) return EMPTY_CLASS_STYLE;

  const bits = variantBits(flagsOf(state));
  const cache = classStyleCacheFor(mediaTables);
  const cacheKey = `${key}|${bits}|${context.signature}`;

  const hit = cache.get(cacheKey);

  return hit ?? cache.remember(cacheKey, mergeClassStyles(classList(key), bits, mediaTables, context.rules));
}

function addRule(merge: CrCascadeMerge, tables: CrStyleTable[], selector: string): void {
  for (const table of tables) merge.add(table[selector]);
}

function mergeClassStyles(classes: string[], bits: number, mediaTables: CrStyleTable[], contextRules: readonly CrContextRule[]): CrClassStyle {
  const tables = [getStyleTable(), ...mediaTables];
  const variants = variantsInBits(bits);
  const merge = new CrCascadeMerge();
  for (const rule of contextRules) if (isUaEntry(rule.entry)) merge.add(rule.entry);
  for (const cls of classes) {
    addRule(merge, tables, cls);
    for (const variant of variants) addRule(merge, tables, `${cls}:${variant}`);
  }

  for (const rule of contextRules) if (!isUaEntry(rule.entry)) merge.add(rule.entry);

  const {normal, important} = merge.result();
  const normalUsesVars = resolveGlobalVars(normal);
  const importantUsesVars = important !== null && resolveGlobalVars(important);

  return Object.freeze({
    normal: Object.freeze(normal),
    important: important && Object.freeze(important),
    usesElementVars: normalUsesVars || importantUsesVars,
  });
}

function resolveGlobalVars(out: CrStyleObject): boolean {
  const defined = elementVarNames().defined;
  if (!tableHasVars() && defined.size === 0) return false;

  let usesElementVars = false;
  for (const key in out) {
    const v = out[key];
    if (isCustomPropertyName(key)) usesElementVars = true;

    if (isCustomPropertyName(key) || typeof v !== "string" || !containsVarCall(v)) continue;

    if (readsDefinedVar(v, defined)) {
      usesElementVars = true;
      continue;
    }

    const resolved = coerceCssValue(key, v);
    if (resolved === undefined) delete out[key];
    else out[key] = resolved;
  }

  return usesElementVars;
}
