import {asObject} from "../values/lcss.js";
import {dropUnrecognized} from "./support.js";
import type {CrEmitContext, CrUnitConverter} from "../types.js";
import type {CrNode} from "../values/types.js";
import {coerceLength} from "../values/length-coercion.js";

function emLengthValue(inner: CrNode | null): number | null {
  const dimension = inner?.type === "dimension" ? asObject(inner.value) : null;

  return dimension?.unit === "em" && typeof dimension.value === "number" ? dimension.value : null;
}

function lineHeightOfNode(node: CrNode, converter: CrUnitConverter, fontSizeKnown: boolean): number | string | null {
  if (node.type === "normal") return "normal";

  if (node.type === "number" && typeof node.value === "number") return node.value;

  const inner = asObject(node.type === "length" ? node.value : node);
  if (inner && inner.type === "percentage" && typeof inner.value === "number") return inner.value;

  const em = emLengthValue(inner);
  if (em != null && !fontSizeKnown) return em;

  const coerced = coerceLength(node, converter);

  return coerced.ok && typeof coerced.value === "number" ? `${coerced.value}px` : null;
}

export function lineHeightOf(value: unknown, converter: CrUnitConverter, fontSizeKnown: boolean): number | string | null {
  if (typeof value === "number") return value;

  const node = asObject(value);

  return node == null ? null : lineHeightOfNode(node, converter, fontSizeKnown);
}

function ruleSetsFontSize(converter: CrUnitConverter): boolean {
  return converter.emFontSizePx !== converter.rootFontSizePx;
}

export function emitLineHeight(context: CrEmitContext, _property: string, value: unknown): void {
  const lineHeight = lineHeightOf(value, context.conv, ruleSetsFontSize(context.conv));
  if (lineHeight == null) {
    dropUnrecognized(context, "line-height");

    return;
  }

  context.out.lineHeight = lineHeight;
}
