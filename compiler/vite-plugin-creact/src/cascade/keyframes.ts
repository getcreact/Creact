import type {Declaration, KeyframesRule} from "lightningcss";

import {emitDeclaration} from "../emit/declaration.js";
import {firstListItem} from "../emit/timing-fields.js";
import {emptyRecord} from "../maps.js";
import {asObject} from "../values/lcss.js";
import type {CrEmitContext, CrKeyframeStopOut, CrKeyframeTable, CrStyleValue, CrUnitConverter} from "../types.js";
import emConverterForRule from "../values/em-converter.js";
import {declarationProperty} from "./source-sites.js";
import type {CrKeyframesRecord, CrParsedSheet, CrSourceSite} from "./types.js";
import {declarationTokens, varNamesIn} from "./var-items.js";

type CrKeyframeContext = Omit<CrEmitContext, "out" | "conv">;

interface CrKeyframesInput {
  readonly name: string;
  readonly rule: KeyframesRule;
  readonly context: CrKeyframeContext;
}

interface CrSheetKeyframes {
  readonly sheetId: string;
  readonly record: CrKeyframesRecord;
}

const TIMING_CATEGORIES = ["animation", "transition"] as const;

type CrTimingCategory = (typeof TIMING_CATEGORIES)[number];

function stopOffset(selector: unknown): number | null {
  if (selector === "from") return 0;

  if (selector === "to") return 1;

  const node = asObject(selector);
  if (node?.type === "from") return 0;

  if (node?.type === "to") return 1;

  return typeof node?.value === "number" ? node.value : null;
}

function emitStopEasing(decl: Declaration, context: CrEmitContext): void {
  const stopStyles: Record<string, CrStyleValue> = {};
  emitDeclaration(decl, {...context, out: stopStyles});
  const easing = stopStyles.animationTimingFunction;
  if (typeof easing === "string") context.out.animationTimingFunction = firstListItem(easing);
}

function ignoredTimingCategory(property: string): CrTimingCategory | undefined {
  return TIMING_CATEGORIES.find((category) => property.startsWith(category));
}

function emitKeyframeDeclaration(decl: Declaration, context: CrEmitContext): void {
  const property = declarationProperty(decl);
  const ignored = ignoredTimingCategory(property);
  if (property === "animation-timing-function") emitStopEasing(decl, context);
  else if (ignored) context.drop(ignored, `${property}: ignored inside @keyframes`);
  else emitDeclaration(decl, context);
}

function keyframeStops(rule: KeyframesRule, context: CrKeyframeContext, conv: CrUnitConverter): CrKeyframeStopOut[] {
  const stops: CrKeyframeStopOut[] = [];
  for (const keyframe of rule.keyframes ?? []) {
    const declarations: Declaration[] = keyframe.declarations?.declarations ?? [];
    const props: Record<string, CrStyleValue> = {};
    const stopContext: CrEmitContext = {...context, out: props, conv: emConverterForRule(declarations, conv)};
    for (const decl of declarations) emitKeyframeDeclaration(decl, stopContext);
    for (const selector of keyframe.selectors ?? []) {
      const offset = stopOffset(selector);
      if (offset !== null) stops.push({offset, props: {...props}});
    }
  }

  return stops.sort((a, b) => a.offset - b.offset);
}

export function keyframeVarNames(rule: KeyframesRule): Set<string> {
  const declarations = (rule.keyframes ?? []).flatMap((keyframe) => keyframe.declarations?.declarations ?? []);

  return varNamesIn(declarations.flatMap(declarationTokens));
}

export function keyframesInCascadeOrder(sheets: readonly CrParsedSheet[], layerRanks: ReadonlyMap<string, number>): CrSheetKeyframes[] {
  return sheets
    .flatMap((sheet) => sheet.keyframes.map((record) => ({sheetId: sheet.id, record})))
    .map((entry, order) => ({entry, order, rank: layerRanks.get(entry.record.layer) ?? 0}))
    .sort((a, b) => a.rank - b.rank || a.order - b.order)
    .map(({entry}) => entry);
}

export function keyframesSite({sheetId, record}: CrSheetKeyframes): CrSourceSite {
  const {line, column} = record.rule.loc;

  return {file: sheetId, line: line + 1, column, selector: `@keyframes ${record.name}`};
}

export function compileKeyframes(inputs: readonly CrKeyframesInput[], conv: CrUnitConverter): CrKeyframeTable {
  const table: CrKeyframeTable = emptyRecord();
  for (const input of inputs) {
    const stops = keyframeStops(input.rule, input.context, conv);
    if (stops.length > 0) table[input.name] = {stops};
    else delete table[input.name];
  }

  return table;
}
