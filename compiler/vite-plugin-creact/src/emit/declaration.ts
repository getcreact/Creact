import type {Declaration} from "lightningcss";

import {EFFECT_PROPS} from "./prop-tables.js";
import {cssWideKeywordDeclaration, emitCssWideKeyword, handlesCssWideKeyword} from "./css-wide-keywords.js";
import {emitEffect} from "./effects.js";
import {emitCustomProperty} from "./custom-property.js";
import {resolveUnparsedDeclaration} from "./unparsed.js";
import {emitParsedProperty} from "./parsed-property.js";
import {roundFloat} from "../values/number-format.js";
import type {CrEmitContext} from "../types.js";

function emitDeclarationValue(declaration: Declaration, context: CrEmitContext): void {
  const wide = cssWideKeywordDeclaration(declaration);
  if (wide !== null && handlesCssWideKeyword(wide.property)) {
    emitCssWideKeyword(context, wide.property, wide.keyword);

    return;
  }

  if (declaration.property === "custom") {
    emitCustomProperty(declaration, context);

    return;
  }

  if (declaration.property === "unparsed") {
    const resolved = resolveUnparsedDeclaration(declaration, context);
    if (resolved != null) emitDeclarationValue(resolved, context);

    return;
  }

  if (EFFECT_PROPS.has(declaration.property)) {
    emitEffect(context, declaration.property, declaration.value);

    return;
  }

  emitParsedProperty(context, declaration.property, declaration.value);
}

function roundFloatNoise(context: CrEmitContext): void {
  for (const [key, value] of Object.entries(context.out)) {
    if (typeof value === "number") context.out[key] = roundFloat(value);
  }
}

export function emitDeclaration(declaration: Declaration, context: CrEmitContext): void {
  emitDeclarationValue(declaration, context);
  roundFloatNoise(context);
}
