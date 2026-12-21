const LONE_SURROGATE = /[\uD800-\uDBFF](?![\uDC00-\uDFFF])|(?<![\uD800-\uDBFF])[\uDC00-\uDFFF]/g;

export function toUSVString(value: unknown): string {
  return String(value).replace(LONE_SURROGATE, "�");
}

export function executing(method: string, interfaceName: string): string {
  return `Failed to execute '${method}' on '${interfaceName}'`;
}

export function constructing(interfaceName: string): string {
  return `Failed to construct '${interfaceName}'`;
}

export function requireArgs(context: string, given: number, required = 1): void {
  if (given >= required) return;

  throw new TypeError(`${context}: ${required} argument${required > 1 ? "s" : ""} required, but only ${given} present.`);
}

export const HTTP_TOKEN = /^[!#$%&'*+\-.^_`|~0-9A-Za-z]+$/;

export function isObjectLike(value: unknown): value is object {
  return (typeof value === "object" && value !== null) || typeof value === "function";
}

export function isIterable(value: unknown): value is Iterable<unknown> {
  return isObjectLike(value) && typeof (value as {[Symbol.iterator]?: unknown})[Symbol.iterator] === "function";
}
