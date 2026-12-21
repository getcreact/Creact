import type {TokenOrValue} from "lightningcss";

import {parseDeclaration} from "../values/declaration-parser.js";
import {stringifyTokenList} from "../values/tokens.js";
import {cubicBezierText, linearArguments, linearFunctionText} from "./easing.js";
import {ANIMATION, TRANSITION, timingFieldProperty, timingLonghandOut, timingShorthandOut} from "./timing-fields.js";
import type {CrPropertyEmitter, CrPropertyEmitterTable, CrTimingKind} from "./types.js";
import type {CrEmitContext} from "../types.js";

function timingEmitter(kind: CrTimingKind, toOut: (value: unknown) => Record<string, string> | null): CrPropertyEmitter {
  return (context, property, value) => {
    const out = toOut(value);
    if (out == null) context.drop(kind.category, `${property}: unsupported value`);
    else Object.assign(context.out, out);
  };
}

function kindEmitters(kind: CrTimingKind): CrPropertyEmitterTable {
  const table: CrPropertyEmitterTable = {
    [kind.category]: timingEmitter(kind, (value) => timingShorthandOut(kind, value)),
  };
  for (const field of Object.keys(kind.fields)) {
    table[timingFieldProperty(kind, field)] = timingEmitter(kind, (value) => timingLonghandOut(kind, field, value));
  }

  return table;
}

export const TIMING_EMITTERS: CrPropertyEmitterTable = {
  ...kindEmitters(TRANSITION),
  ...kindEmitters(ANIMATION),
};

const MARKER_BASE = 1048576;

function markerText(index: number): string {
  const marker = MARKER_BASE + index;

  return cubicBezierText([0, marker, 1, marker]);
}

interface CrLinearSubstitution {
  readonly text: string;
  readonly easings: readonly string[];
}

function withoutLinearFunctions(tokens: readonly TokenOrValue[]): CrLinearSubstitution | null {
  const easings: string[] = [];
  const substituted: unknown[] = [];
  for (const token of tokens) {
    const argumentTokens = linearArguments(token);
    if (argumentTokens == null) {
      substituted.push(token);
      continue;
    }

    const linear = linearFunctionText(argumentTokens);
    if (linear == null) return null;

    substituted.push(markerText(easings.length));
    easings.push(linear);
  }

  const text = easings.length > 0 ? stringifyTokenList(substituted) : null;

  return text == null ? null : {text, easings};
}

function restoreLinearFunctions(text: string, easings: readonly string[]): string {
  return easings.reduce((restored, easing, index) => restored.replaceAll(markerText(index), easing), text);
}

export function emitUnparsedTiming(context: CrEmitContext, property: string, tokens: readonly TokenOrValue[]): boolean {
  const emitter = TIMING_EMITTERS[property];
  if (emitter == null) return false;

  const substituted = withoutLinearFunctions(tokens);
  const declaration = substituted && parseDeclaration(property, substituted.text);
  if (substituted == null || declaration == null || declaration.property === "unparsed") return false;

  const out: CrEmitContext["out"] = {};
  emitter({...context, out}, property, declaration.value);
  for (const [key, value] of Object.entries(out)) {
    context.out[key] = typeof value === "string" ? restoreLinearFunctions(value, substituted.easings) : value;
  }

  return true;
}
