import {BUILTIN} from "../webidl/brand.js";
import {formatValue} from "./inspect.js";
import {formatNumber, plural} from "./primitives.js";
import formatProperty from "./property.js";
import {hasOwn, isArrayIndex} from "./reflect.js";
import type {CrEntries, CrInspectContext} from "./types.js";

const TYPED_ARRAY_HIDDEN_KEYS = ["BYTES_PER_ELEMENT", "length", "byteLength", "byteOffset", "buffer"] as const;
const MAX_ARRAY_INDEX = 2 ** 32 - 2;

function shownCount(context: CrInspectContext, length: number): number {
  return Math.min(Math.max(0, context.maxArrayLength), length);
}

function moreItems(remaining: number): string {
  return `... ${plural(remaining, "more item")}`;
}

function emptyItems(count: number): string {
  return `<${plural(count, "empty item")}>`;
}

function formatArray(context: CrInspectContext, value: readonly unknown[], recurseTimes: number): string[] {
  const shown = shownCount(context, value.length);
  const output: string[] = [];
  for (let index = 0; index < shown; index++) {
    if (!hasOwn(value, index)) return formatSparseArray(context, value, recurseTimes, shown, output, index);
    output.push(formatProperty(context, value, recurseTimes, String(index), true));
  }
  if (value.length > shown) output.push(moreItems(value.length - shown));

  return output;
}

function formatSparseArray(context: CrInspectContext, value: readonly unknown[], recurseTimes: number, maxLength: number, output: string[], start: number): string[] {
  const keys = Object.keys(value);
  let index = start;
  for (let position = start; position < keys.length && output.length < maxLength; position++) {
    const key = keys[position];
    const keyIndex = Number(key);
    if (keyIndex > MAX_ARRAY_INDEX) break;
    if (`${index}` !== key) {
      if (!isArrayIndex(key)) break;
      output.push(emptyItems(keyIndex - index));
      index = keyIndex;
      if (output.length === maxLength) break;
    }
    output.push(formatProperty(context, value, recurseTimes, key, true));
    index++;
  }
  const remaining = value.length - index;
  if (remaining > 0) output.push(output.length !== maxLength ? emptyItems(remaining) : moreItems(remaining));

  return output;
}

function formatTypedArray(context: CrInspectContext, value: ArrayLike<number | bigint>, length: number, recurseTimes: number): string[] {
  const shown = shownCount(context, length);
  const output: string[] = [];
  for (let index = 0; index < shown; index++) {
    const item = value[index];
    output.push(typeof item === "bigint" ? `${item}n` : formatNumber(item));
  }
  if (length > shown) output.push(moreItems(length - shown));
  if (context.showHidden) {
    context.indentation += 2;
    for (const key of TYPED_ARRAY_HIDDEN_KEYS) {
      const item = (value as unknown as Record<string, unknown>)[key];
      output.push(`[${key}]: ${formatValue(context, item, recurseTimes, true)}`);
    }
    context.indentation -= 2;
  }

  return output;
}

function formatArrayBuffer(context: CrInspectContext, value: ArrayBuffer): string[] {
  let bytes: Uint8Array;
  try {
    bytes = new Uint8Array(value);
  } catch {
    return ["(detached)"];
  }
  const shown = shownCount(context, bytes.length);
  const hex: string[] = [];
  for (let index = 0; index < shown; index++) hex.push(bytes[index].toString(16).padStart(2, "0"));
  const remaining = bytes.length - shown;
  const more = remaining > 0 ? ` ... ${plural(remaining, "more byte")}` : "";

  return [`[Uint8Contents]: <${hex.join(" ")}${more}>`];
}

function formatIterated<T>(context: CrInspectContext, iterator: Iterator<T>, size: number, formatItem: (item: T) => string): string[] {
  const shown = shownCount(context, size);
  const output: string[] = [];
  context.indentation += 2;
  for (let step = iterator.next(); !step.done && output.length < shown; step = iterator.next()) output.push(formatItem(step.value));
  context.indentation -= 2;
  if (size > shown) output.push(moreItems(size - shown));

  return output;
}

function formatSet(context: CrInspectContext, value: object, size: number, recurseTimes: number): string[] {
  const iterator = BUILTIN.setValues.call(value) as Iterator<unknown>;

  return formatIterated(context, iterator, size, (item) => formatValue(context, item, recurseTimes, false));
}

function formatMap(context: CrInspectContext, value: object, size: number, recurseTimes: number): string[] {
  const iterator = BUILTIN.mapEntries.call(value) as Iterator<[unknown, unknown]>;

  return formatIterated(context, iterator, size, ([key, item]) => `${formatValue(context, key, recurseTimes, false)} => ${formatValue(context, item, recurseTimes, false)}`);
}

export default function formatEntries(context: CrInspectContext, entries: CrEntries, recurseTimes: number): string[] {
  switch (entries.kind) {
    case "none":
      return [];
    case "weak":
      return ["<items unknown>"];
    case "array":
      return formatArray(context, entries.value, recurseTimes);
    case "typedArray":
      return formatTypedArray(context, entries.value, entries.length, recurseTimes);
    case "set":
      return formatSet(context, entries.value, entries.size, recurseTimes);
    case "map":
      return formatMap(context, entries.value, entries.size, recurseTimes);
    case "arrayBuffer":
      return formatArrayBuffer(context, entries.value);
  }
}
