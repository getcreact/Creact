import {formatValue} from "./inspect.js";
import {quoteString} from "./primitives.js";
import {isArrayIndex} from "./reflect.js";
import type {CrInspectContext, CrInspectKey} from "./types.js";

const IDENTIFIER = /^[a-zA-Z_][a-zA-Z_0-9]*$/;

function propertyName(key: CrInspectKey, descriptor: PropertyDescriptor): string {
  if (typeof key === "symbol") return `[${key.toString()}]`;
  if (key === "__proto__") return "['__proto__']";
  if (descriptor.enumerable === false) return `[${key}]`;

  return IDENTIFIER.test(key) ? key : quoteString(key);
}

function propertyValue(context: CrInspectContext, descriptor: PropertyDescriptor, recurseTimes: number): string {
  if (descriptor.value !== undefined) {
    context.indentation += 2;
    const text = formatValue(context, descriptor.value, recurseTimes, false);
    context.indentation -= 2;

    return text;
  }
  if (descriptor.get !== undefined) return descriptor.set !== undefined ? "[Getter/Setter]" : "[Getter]";

  return descriptor.set !== undefined ? "[Setter]" : "undefined";
}

export default function formatProperty(context: CrInspectContext, value: object, recurseTimes: number, key: CrInspectKey, arrayLike: boolean): string {
  const descriptor: PropertyDescriptor = Object.getOwnPropertyDescriptor(value, key) ?? {
    value: (value as Record<CrInspectKey, unknown>)[key],
    enumerable: true,
  };
  const text = propertyValue(context, descriptor, recurseTimes);
  if (arrayLike && typeof key === "string" && isArrayIndex(key)) return text;

  return `${propertyName(key, descriptor)}: ${text}`;
}
