import {asArray, asObject, typeTag} from "../values/lcss.js";
import {coerceLength} from "../values/length-coercion.js";
import {borderWidth} from "./border.js";
import {emitColorProperty, setHexColor} from "./color.js";
import {kebabToCamel} from "./prop-tables.js";
import {dropUnrecognized, keywordOf, lengthEmitter, setNumericOrString, valueEmitter} from "./support.js";
import type {CrPropertyEmitterTable} from "./types.js";
import type {CrCoercedLength, CrEmitContext} from "../types.js";

function emitColorOrAuto(context: CrEmitContext, property: string, value: unknown): void {
  const node = asObject(value);
  if (node?.type === "auto") {
    context.out[kebabToCamel(property)] = "auto";

    return;
  }

  emitColorProperty(context, property, node?.type === "color" ? node.value : value);
}

function decorationLineText(value: unknown): string | null {
  if (typeof value === "string") return value;

  const lines = asArray(value);
  if (lines == null || lines.some((line) => typeof line !== "string")) return null;

  return lines.length === 0 ? "none" : lines.join(" ");
}

function decorationThickness(value: unknown, context: CrEmitContext): CrCoercedLength {
  const type = typeTag(value);
  if (type === "auto" || type === "from-font") return {ok: true, value: type};

  return coerceLength(value, context.conv);
}

function emitTextDecoration(context: CrEmitContext, property: string, value: unknown): void {
  const node = asObject(value);
  const line = decorationLineText(node?.line);
  if (node == null || line == null) {
    dropUnrecognized(context, property);

    return;
  }

  context.out.textDecorationLine = line;
  context.out.textDecorationStyle = keywordOf(node.style) ?? "solid";
  setHexColor(context, "textDecorationColor", node.color, property);
  setNumericOrString(context, "textDecorationThickness", decorationThickness(node.thickness, context));
}

function emitOutline(context: CrEmitContext, property: string, value: unknown): void {
  const node = asObject(value);
  const style = keywordOf(node?.style);
  if (node == null || style == null) {
    dropUnrecognized(context, property);

    return;
  }

  context.out.outlineStyle = style;
  setNumericOrString(context, "outlineWidth", borderWidth(node.width, context));
  setHexColor(context, "outlineColor", node.color, property);
}

export const DECORATION_EMITTERS: CrPropertyEmitterTable = {
  "text-decoration": emitTextDecoration,
  "text-decoration-line": valueEmitter("textDecorationLine", decorationLineText),
  "text-decoration-style": valueEmitter("textDecorationStyle", keywordOf),
  "text-decoration-thickness": lengthEmitter("textDecorationThickness", decorationThickness),
  outline: emitOutline,
  "outline-width": lengthEmitter("outlineWidth", borderWidth),
  "outline-style": valueEmitter("outlineStyle", keywordOf),
  "caret-color": emitColorOrAuto,
  "accent-color": emitColorOrAuto,
};
