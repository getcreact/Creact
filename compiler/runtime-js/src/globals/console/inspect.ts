import formatEntries from "./collections.js";
import reduceToSingleString from "./layout.js";
import {formatPrimitive, MAX_STRING_LENGTH} from "./primitives.js";
import formatProperty from "./property.js";
import {constructorName, typePrefix, stringTag} from "./reflect.js";
import {iterableShape, plainShape} from "./shapes.js";
import type {CrInspectContext, CrInspectOptions} from "./types.js";

const CUSTOM_INSPECT = Symbol.for("nodejs.util.inspect.custom");

function inspectContext(options: CrInspectOptions): CrInspectContext {
  return {
    depth: options.depth === null ? Infinity : (options.depth ?? 2),
    breakLength: options.breakLength ?? 80,
    compact: options.compact ?? 3,
    showHidden: options.showHidden === true,
    sorted: options.sorted === true,
    customInspect: options.customInspect !== false,
    maxArrayLength: options.maxArrayLength ?? 100,
    indentation: 0,
    currentDepth: 0,
    seen: [],
    circular: undefined,
  };
}

export function inspect(value: unknown, options?: CrInspectOptions): string {
  return formatValue(inspectContext(options ?? {}), value, 0, false);
}

export function formatValue(context: CrInspectContext, value: unknown, recurseTimes: number, typedArray: boolean): string {
  if (typeof value !== "object" && typeof value !== "function") return formatPrimitive(context, value);
  if (value === null) return "null";
  if (context.customInspect) {
    const custom = callCustomInspect(context, value, recurseTimes);
    if (custom !== undefined) return custom;
  }
  if (context.seen.indexOf(value) !== -1) return circularReference(context, value);

  return formatObject(context, value, recurseTimes, typedArray);
}

function userOptions(context: CrInspectContext): Record<string, unknown> {
  return {
    depth: context.depth,
    breakLength: context.breakLength,
    compact: context.compact,
    showHidden: context.showHidden,
    sorted: context.sorted,
    colors: false,
    customInspect: context.customInspect,
    maxArrayLength: context.maxArrayLength,
    maxStringLength: MAX_STRING_LENGTH,
    stylize: (text: unknown): string => String(text),
  };
}

function callCustomInspect(context: CrInspectContext, value: object, recurseTimes: number): string | undefined {
  const custom = (value as Record<symbol, unknown>)[CUSTOM_INSPECT];
  if (typeof custom !== "function" || custom === inspect) return undefined;

  const valueConstructor = (value as {constructor?: {prototype?: unknown}}).constructor;
  if (valueConstructor && valueConstructor.prototype === value) return undefined;

  const result: unknown = custom.call(value, context.depth - recurseTimes, userOptions(context), inspect);
  if (result === value) return undefined;
  if (typeof result !== "string") return formatValue(context, result, recurseTimes, false);

  return result.split("\n").join(`\n${" ".repeat(context.indentation)}`);
}

function circularReference(context: CrInspectContext, value: object): string {
  context.circular ??= new Map();
  let index = context.circular.get(value);
  if (index === undefined) {
    index = context.circular.size + 1;
    context.circular.set(value, index);
  }

  return `[Circular *${index}]`;
}

function referencedBase(context: CrInspectContext, value: object, base: string): string {
  const index = context.circular?.get(value);
  const reference = index === undefined ? "" : `<ref *${index}>`;

  return reference === "" || base === "" ? reference + base : `${reference} ${base}`;
}

function formatObject(context: CrInspectContext, value: object, recurseTimes: number, typedArray: boolean): string {
  const ctorName = constructorName(value);
  const tag = stringTag(value, context.showHidden);
  const iterable = Symbol.iterator in value || ctorName === null ? iterableShape(context, value, ctorName, tag) : null;
  const shape = iterable ?? plainShape(context, value, ctorName, tag, recurseTimes, typedArray);
  if (typeof shape === "string") return shape;
  if (recurseTimes > context.depth) {
    const name = typePrefix(ctorName, tag, "Object").slice(0, -1);

    return ctorName !== null ? `[${name}]` : name;
  }

  const {keys, entries} = shape;
  const arrayLike = entries.kind === "array" || entries.kind === "typedArray";
  const depth = recurseTimes + 1;
  context.seen.push(value);
  context.currentDepth = depth;
  const output = formatEntries(context, entries, depth);
  for (const key of keys) output.push(formatProperty(context, value, depth, key, arrayLike));
  const base = referencedBase(context, value, shape.base);
  context.seen.pop();
  if (context.sorted) sortOutput(output, keys.length, arrayLike);

  return reduceToSingleString(context, output, base, shape.braces, arrayLike, depth, value);
}

function sortOutput(output: string[], keyCount: number, arrayLike: boolean): void {
  if (!arrayLike) {
    output.sort();
  } else if (keyCount > 1) {
    const tail = output.splice(output.length - keyCount).sort();
    output.push(...tail);
  }
}
