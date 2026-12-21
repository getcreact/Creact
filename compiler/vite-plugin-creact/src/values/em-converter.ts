import type {Declaration} from "lightningcss";

import type {CrUnitConverter} from "../types.js";
import {coerceLength} from "./length-coercion.js";

function rootEmConverter(conv: CrUnitConverter): CrUnitConverter {
  if (conv.emFontSizePx === conv.rootFontSizePx) return conv;

  return {...conv, emFontSizePx: conv.rootFontSizePx};
}

function declaredFontSize(declaration: Declaration): unknown {
  if (declaration.property === "font-size") return declaration.value;

  if (declaration.property === "font") return declaration.value.size;

  return null;
}

function declaredFontSizePx(declaration: Declaration, rootBased: CrUnitConverter): number | null {
  const size = declaredFontSize(declaration);
  if (size == null) return null;

  const coerced = coerceLength(size, rootBased);

  return coerced.ok && typeof coerced.value === "number" ? coerced.value : null;
}

export default function emConverterForRule(declarations: readonly Declaration[], conv: CrUnitConverter): CrUnitConverter {
  const rootBased = rootEmConverter(conv);
  let px: number | null = null;

  for (const declaration of declarations) px = declaredFontSizePx(declaration, rootBased) ?? px;

  if (px == null || px === conv.emFontSizePx) return conv;

  return {...conv, emFontSizePx: px};
}
