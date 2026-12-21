import {CrDOMException} from "../dom-exception.js";

export function cloneError(what: string): CrDOMException {
  return new CrDOMException(`${what} could not be cloned.`, "DataCloneError");
}

export function describe(value: unknown): string {
  if (typeof value === "function") return String(value).split("\n")[0].slice(0, 60);

  if (typeof value === "symbol") return String(value);

  return Object.prototype.toString.call(value);
}
