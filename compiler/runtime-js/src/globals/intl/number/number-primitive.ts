import {isObjectLike} from "../../webidl/args.js";

function exoticPrimitive(object: object, exotic: unknown): unknown {
  if (typeof exotic !== "function") throw new TypeError("Symbol.toPrimitive is not a function");
  const primitive: unknown = exotic.call(object, "number");
  if (isObjectLike(primitive)) throw new TypeError("Cannot convert object to primitive value");

  return primitive;
}

function ordinaryPrimitive(object: object): unknown {
  for (const name of ["valueOf", "toString"] as const) {
    const method: unknown = (object as Record<string, unknown>)[name];
    if (typeof method !== "function") continue;
    const primitive: unknown = method.call(object);
    if (!isObjectLike(primitive)) return primitive;
  }
  throw new TypeError("Cannot convert object to primitive value");
}

export default function toNumberPrimitive(value: unknown): unknown {
  if (!isObjectLike(value)) return value;
  const exotic: unknown = (value as {[Symbol.toPrimitive]?: unknown})[Symbol.toPrimitive];

  return exotic == null ? ordinaryPrimitive(value) : exoticPrimitive(value, exotic);
}
