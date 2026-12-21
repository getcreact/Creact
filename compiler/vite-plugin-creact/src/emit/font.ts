import {asObject} from "../values/lcss.js";
import {CSS_WIDE_KEYWORDS} from "./css-wide-keywords.js";
import {dropUnrecognized, keywordEmitter, keywordIn, setNumericOrString} from "./support.js";
import {emitFontFamily} from "./font-family.js";
import {NORMAL_FONT_WEIGHT, emitFontWeight, weightFromNode} from "./font-weight.js";
import {emitLineHeight, lineHeightOf} from "./line-height.js";
import type {CrPropertyEmitterTable} from "./types.js";
import {emitInheritedWideKeyword, identWords, singleWord} from "./white-space.js";
import type {CrEmitContext} from "../types.js";
import type {CrNode} from "../values/types.js";
import {coerceFontSize} from "../values/length-coercion.js";

const FONT_STYLES: ReadonlySet<string> = new Set(["normal", "italic", "oblique"]);

const SYSTEM_FONT_KEYWORDS: ReadonlySet<string> = new Set(["caption", "icon", "menu", "message-box", "small-caption", "status-bar"]);

const SYSTEM_FONT: Readonly<Record<string, string | number>> = {
  fontStyle: "normal",
  fontWeight: NORMAL_FONT_WEIGHT,
  fontSize: 13,
  lineHeight: "normal",
  fontFamily: "system-ui",
};

function stretchText(node: CrNode | null): string {
  if (node?.type === "keyword" && typeof node.value === "string") return node.value;

  if (node?.type === "percentage" && typeof node.value === "number") {
    return `${Math.round(node.value * 100)}%`;
  }

  return "non-normal";
}

function nonNormalStretch(stretch: unknown): string | null {
  if (stretch == null) return null;

  const node = asObject(stretch);
  const normal = (node?.type === "keyword" && node.value === "normal") || (node?.type === "percentage" && node.value === 1);

  return normal ? null : stretchText(node);
}

function emitShorthandWeight(context: CrEmitContext, value: unknown): void {
  const weight = weightFromNode(value);
  if (weight === null) context.drop("unsupported-value", "font: unrecognized font-weight");
  else context.out.fontWeight = weight;
}

function emitShorthandFontSize(context: CrEmitContext, size: unknown): number | null {
  const coerced = coerceFontSize(size, context.conv);
  setNumericOrString(context, "fontSize", coerced);

  return coerced.ok && typeof coerced.value === "number" ? coerced.value : null;
}

function emitShorthandLineHeight(context: CrEmitContext, value: unknown, sizePx: number | null): void {
  if (value == null) {
    context.out.lineHeight = "normal";

    return;
  }

  const converter = sizePx === null ? context.conv : {...context.conv, emFontSizePx: sizePx};
  const lineHeight = lineHeightOf(value, converter, sizePx !== null);
  if (lineHeight === null) context.drop("unsupported-value", "font: unrecognized line-height");
  else context.out.lineHeight = lineHeight;
}

function reportUnsupportedFontParts(context: CrEmitContext, font: CrNode): void {
  if (font.variantCaps != null && font.variantCaps !== "normal") {
    context.drop("unsupported-value", `font: font-variant ${String(font.variantCaps)}`);
  }

  const stretch = nonNormalStretch(font.stretch);
  if (stretch !== null) context.drop("unsupported-value", `font: font-stretch ${stretch}`);
}

function emitFont(context: CrEmitContext, _property: string, value: unknown): void {
  const font = asObject(value);
  if (font == null) {
    dropUnrecognized(context, "font");

    return;
  }

  context.out.fontStyle = keywordIn(font.style, FONT_STYLES) ?? "normal";
  emitShorthandWeight(context, font.weight);
  const sizePx = emitShorthandFontSize(context, font.size);
  emitShorthandLineHeight(context, font.lineHeight, sizePx);
  emitFontFamily(context, "font-family", font.family);
  reportUnsupportedFontParts(context, font);
}

export function emitUnparsedFont(context: CrEmitContext, property: string, tokens: readonly unknown[]): boolean {
  if (property !== "font") return false;

  const ident = singleWord(identWords(tokens));
  if (ident !== null && CSS_WIDE_KEYWORDS.has(ident)) {
    emitInheritedWideKeyword(context, property, ident);

    return true;
  }

  if (ident === null || !SYSTEM_FONT_KEYWORDS.has(ident)) return false;

  Object.assign(context.out, SYSTEM_FONT);

  return true;
}

export const FONT_EMITTERS: CrPropertyEmitterTable = {
  "font-weight": emitFontWeight,
  "font-style": keywordEmitter("fontStyle", FONT_STYLES),
  font: emitFont,
  "line-height": emitLineHeight,
  "font-family": emitFontFamily,
};
