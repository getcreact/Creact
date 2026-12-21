import {asObject} from "../values/lcss.js";
import {coerceNumber} from "../values/units.js";
import {kebabToCamel} from "./prop-tables.js";
import {warnGridStack} from "./value-types.js";
import {dropUnrecognized, keywordOf, setNumericOrString} from "./support.js";
import type {CrPropertyEmitterTable} from "./types.js";
import type {CrEmitContext} from "../types.js";
import type {CrNode} from "../values/types.js";
import {coerceLayoutLength} from "../values/length-coercion.js";

function innerDisplayName(inside: unknown): string | null {
  if (typeof inside === "string") return inside;

  const type = asObject(inside)?.type;

  return typeof type === "string" ? type : null;
}

function pairDisplayKeyword(node: CrNode): string | null {
  const outside = typeof node.outside === "string" ? node.outside : null;
  const inside = innerDisplayName(node.inside);
  if (inside === "flow-root" && outside === "inline") return "inline-block";

  if (inside === "flow" || inside === "flow-root") return outside ?? "block";

  if (!inside) return outside;

  if (outside === "inline") return `inline-${inside}`;

  return inside;
}

function displayValueToKeyword(value: unknown): string | null {
  if (typeof value === "string") return value;

  const node = asObject(value);
  if (node == null) return null;

  if (node.type === "pair") return pairDisplayKeyword(node);

  return typeof node.value === "string" ? node.value : null;
}

function emitDisplay(context: CrEmitContext, _property: string, value: unknown): void {
  const keyword = displayValueToKeyword(value) ?? "block";
  if (keyword === "grid" || keyword === "inline-grid") warnGridStack(context, keyword);

  context.out.display = keyword;
}

function flexAlignKeyword(keyword: string): string {
  if (keyword === "flex-start") return "start";

  if (keyword === "flex-end") return "end";

  return keyword;
}

function alignKeywordOf(value: unknown): string | null {
  if (asObject(value)?.type === "baseline-position") return "baseline";

  const keyword = keywordOf(value);

  return keyword === null ? null : flexAlignKeyword(keyword);
}

function emitAlignKeyword(context: CrEmitContext, property: string, value: unknown): void {
  const keyword = alignKeywordOf(value);
  if (keyword == null) {
    dropUnrecognized(context, property);

    return;
  }

  context.out[kebabToCamel(property)] = keyword;
}

const PLACE_LONGHANDS: Readonly<Record<string, readonly [string, string]>> = {
  "place-items": ["alignItems", "justifyItems"],
  "place-content": ["alignContent", "justifyContent"],
  "place-self": ["alignSelf", "justifySelf"],
};

function emitPlace(context: CrEmitContext, property: string, value: unknown): void {
  const node = asObject(value);
  const longhands = PLACE_LONGHANDS[property];
  const align = alignKeywordOf(node?.align);
  const justify = alignKeywordOf(node?.justify) ?? align;
  if (longhands == null || align == null || justify == null) {
    dropUnrecognized(context, property);

    return;
  }

  context.out[longhands[0]] = align;
  context.out[longhands[1]] = justify;
}

function emitFlexFlow(context: CrEmitContext, property: string, value: unknown): void {
  const node = asObject(value);
  const direction = node?.direction;
  const wrap = node?.wrap;
  if (typeof direction !== "string" && typeof wrap !== "string") {
    dropUnrecognized(context, property);

    return;
  }

  context.out.flexDirection = typeof direction === "string" ? direction : "row";
  context.out.flexWrap = typeof wrap === "string" ? wrap : "nowrap";
}

function emitFlexDirection(context: CrEmitContext, property: string, value: unknown): void {
  const direction = typeof value === "string" ? value : asObject(value)?.value;
  if (typeof direction !== "string") {
    dropUnrecognized(context, property);

    return;
  }

  context.out.flexDirection = direction;
}

function emitFlex(context: CrEmitContext, property: string, value: unknown): void {
  const node = asObject(value);
  if (node == null) {
    dropUnrecognized(context, property);

    return;
  }

  if (typeof node.grow === "number") context.out.flexGrow = node.grow;

  if (typeof node.shrink === "number") context.out.flexShrink = node.shrink;

  if (node.basis) setNumericOrString(context, "flexBasis", coerceLayoutLength(node.basis, context.conv));
}

function emitFlexGrowShrink(context: CrEmitContext, property: string, value: unknown): void {
  const factor = coerceNumber(value);
  if (factor == null) {
    dropUnrecognized(context, property);

    return;
  }

  context.out[kebabToCamel(property)] = factor;
}

export const FLEX_LAYOUT_EMITTERS: CrPropertyEmitterTable = {
  display: emitDisplay,
  "flex-direction": emitFlexDirection,
  "flex-flow": emitFlexFlow,
  "align-items": emitAlignKeyword,
  "align-self": emitAlignKeyword,
  "align-content": emitAlignKeyword,
  "justify-content": emitAlignKeyword,
  "justify-items": emitAlignKeyword,
  "justify-self": emitAlignKeyword,
  "place-items": emitPlace,
  "place-content": emitPlace,
  "place-self": emitPlace,
  flex: emitFlex,
  "flex-grow": emitFlexGrowShrink,
  "flex-shrink": emitFlexGrowShrink,
};
