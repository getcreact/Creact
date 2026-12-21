import {asObject} from "../values/lcss.js";
import {coerceLength} from "../values/length-coercion.js";
import {FONT_EMITTERS} from "./font.js";
import {dropUnrecognized, emitKeywordOrTypeProperty, keywordEmitter, setNumericOrString} from "./support.js";
import type {CrPropertyEmitterTable} from "./types.js";
import type {CrEmitContext} from "../types.js";

const HYPHENS: ReadonlySet<string> = new Set(["none", "manual", "auto"]);

const TEXT_ALIGN_LAST: ReadonlySet<string> = new Set(["auto", "start", "end", "left", "right", "center", "justify", "match-parent"]);

function lengthPayload(value: unknown): unknown {
  const node = asObject(value);

  return node?.type === "length" ? node.value : value;
}

function emitWordSpacing(context: CrEmitContext, property: string, value: unknown): void {
  const node = asObject(value);
  if (node?.type === "normal") {
    context.out.wordSpacing = 0;

    return;
  }

  const coerced = coerceLength(lengthPayload(value), context.conv);
  if (coerced.ok && typeof coerced.value === "string") {
    context.drop("unsupported-value", `${property}: percentages are not supported`);

    return;
  }

  setNumericOrString(context, "wordSpacing", coerced);
}

function emitTextIndent(context: CrEmitContext, property: string, value: unknown): void {
  const node = asObject(value);
  if (node == null) {
    dropUnrecognized(context, property);

    return;
  }

  setNumericOrString(context, "textIndent", coerceLength(node.value, context.conv));

  if (node.hanging === true) context.drop("unsupported-value", `${property}: hanging`);

  if (node.eachLine === true) context.drop("unsupported-value", `${property}: each-line`);
}

function emitTextTransform(context: CrEmitContext, _property: string, value: unknown): void {
  if (typeof value === "string") {
    context.out.textTransform = value;

    return;
  }

  const node = asObject(value);
  if (node == null) {
    dropUnrecognized(context, "text-transform");

    return;
  }

  if (typeof node.case === "string") context.out.textTransform = node.case;

  if (node.fullWidth === true) {
    context.drop("unsupported-value", "text-transform: full-width");
  }

  if (node.fullSizeKana === true) {
    context.drop("unsupported-value", "text-transform: full-size-kana");
  }
}

function tabCount(value: unknown): number | null {
  if (typeof value === "number") return value;

  const node = asObject(value);

  return node?.type === "number" && typeof node.value === "number" ? node.value : null;
}

function emitTabSize(context: CrEmitContext, property: string, value: unknown): void {
  const count = tabCount(value);
  if (count !== null) {
    context.out.tabSize = count;

    return;
  }

  const coerced = coerceLength(lengthPayload(value), context.conv);
  if (!coerced.ok || typeof coerced.value !== "number") {
    dropUnrecognized(context, property);

    return;
  }

  context.out.tabSize = `${coerced.value}px`;
}

export const TEXT_EMITTERS: CrPropertyEmitterTable = {
  "text-align": emitKeywordOrTypeProperty,
  ...FONT_EMITTERS,
  "text-transform": emitTextTransform,
  "word-spacing": emitWordSpacing,
  hyphens: keywordEmitter("hyphens", HYPHENS),
  "text-align-last": keywordEmitter("textAlignLast", TEXT_ALIGN_LAST),
  "text-indent": emitTextIndent,
  "tab-size": emitTabSize,
};
