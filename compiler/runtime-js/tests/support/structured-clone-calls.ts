import {CrDOMException} from "../../src/globals/dom-exception.js";
import {crStructuredClone} from "../../src/globals/structured-clone.js";

export function clone<T>(value: T, options?: {transfer?: unknown[]}): T {
  return crStructuredClone(value, options as Parameters<typeof crStructuredClone>[1]) as T;
}

export function cloneFailure(value: unknown, options?: {transfer?: unknown[]}): string {
  try {
    clone(value, options);
  } catch (error) {
    const name = error instanceof Error ? error.name : String(error);

    return error instanceof CrDOMException ? `${name}:dom` : name;
  }

  return "none";
}
