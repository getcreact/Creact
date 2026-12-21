import {KNOWN_PROPS, kebabToCamel} from "./prop-tables.js";
import {asObject} from "../values/lcss.js";
import {isLcssColorValue} from "../values/color.js";
import {emitColorProperty} from "./color.js";
import type {CrPropertyEmitter} from "./types.js";
import type {CrCoercedLength, CrDropCategory, CrEmitContext, CrStyleValue} from "../types.js";
import {coerceLength, isLcssLengthValue} from "../values/length-coercion.js";
import type {CrSerialized} from "../values/types.js";

export function setNumericOrString(context: CrEmitContext, key: string, coerced: CrCoercedLength): void {
  if (!coerced.ok || coerced.value === undefined) {
    const reason = coerced.reason ?? "unrecognized value";
    const category: CrDropCategory = /unsupported unit/.test(reason) ? "unsupported-unit" : "unsupported-value";
    context.drop(category, `${key}: ${reason}`);

    return;
  }

  context.out[key] = coerced.value;
}

function scalarOf(value: unknown): CrStyleValue | null {
  if (typeof value === "string" || typeof value === "number") return value;

  const node = asObject(value);
  if (node == null) return null;

  if (typeof node.value === "string" || typeof node.value === "number") return node.value;

  if (typeof node.type === "string" && node.type !== "value") return node.type;

  return null;
}

export function emitKeywordOrTypeProperty(context: CrEmitContext, property: string, value: unknown): void {
  if (isLcssColorValue(value)) {
    emitColorProperty(context, property, value);

    return;
  }

  const camel = kebabToCamel(property);
  if (isLcssLengthValue(value)) {
    setNumericOrString(context, camel, coerceLength(value, context.conv));

    return;
  }

  const scalar = scalarOf(value);
  if (scalar == null) {
    context.drop("unsupported-value", `${property}: cannot interpret value`);

    return;
  }

  context.out[camel] = scalar;
}

export function emitFallbackProperty(context: CrEmitContext, property: string, value: unknown): void {
  if (!KNOWN_PROPS.has(kebabToCamel(property))) {
    context.drop("unsupported-prop", property);

    return;
  }

  emitKeywordOrTypeProperty(context, property, value);
}

export function dropUnrecognized(context: CrEmitContext, property: string): void {
  context.drop("unsupported-value", `${property}: unrecognized value`);
}

export function keywordIn(value: unknown, allowed: ReadonlySet<string>): string | null {
  const keyword = typeof value === "string" ? value : asObject(value)?.type;

  return typeof keyword === "string" && allowed.has(keyword) ? keyword : null;
}

export function keywordEmitter(key: string, allowed: ReadonlySet<string>): CrPropertyEmitter {
  return (context, property, value) => {
    const keyword = keywordIn(value, allowed);
    if (keyword === null) dropUnrecognized(context, property);
    else context.out[key] = keyword;
  };
}

export function keywordOf(value: unknown): string | null {
  if (typeof value === "string") return value;

  const node = asObject(value);
  if (node == null) return null;

  if (typeof node.value === "string") return node.value;

  return typeof node.type === "string" ? node.type : null;
}

export function valueEmitter<T>(key: string, toValue: (input: T, context: CrEmitContext) => CrStyleValue | null): (context: CrEmitContext, property: string, input: T) => void {
  return (context, property, input) => {
    const value = toValue(input, context);
    if (value == null) {
      dropUnrecognized(context, property);

      return;
    }

    context.out[key] = value;
  };
}

export function serializedEmitter<T>(key: string, toText: (input: T, context: CrEmitContext) => CrSerialized): (context: CrEmitContext, property: string, input: T) => void {
  return (context, property, input) => {
    const result = toText(input, context);
    if (!result.ok) {
      context.drop("unsupported-value", `${property}: ${result.reason}`);

      return;
    }

    context.out[key] = result.text;
  };
}

export function lengthEmitter(key: string, toLength: (value: unknown, context: CrEmitContext) => CrCoercedLength): CrPropertyEmitter {
  return (context, _property, value) => setNumericOrString(context, key, toLength(value, context));
}

export function allOrNull<T>(items: readonly (T | null)[] | undefined): readonly T[] | null {
  if (items === undefined) return null;

  return items.every((item): item is T => item != null) ? items : null;
}
