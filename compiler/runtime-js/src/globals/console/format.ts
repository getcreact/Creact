import {inspect} from "./inspect.js";
import {formatNumber} from "./primitives.js";
import {hasOwn} from "./reflect.js";
import type {CrInspectKey} from "./types.js";

const PERCENT = 37;
const PLACEHOLDER = {
  s: 115,
  j: 106,
  d: 100,
  O: 79,
  o: 111,
  i: 105,
  f: 102,
  c: 99,
} as const;

const parseIntAnyRadix: (text: string) => number = Number.parseInt;

const UNPRINTABLE = "[unprintable value]";

let builtInNames: ReadonlySet<string> | undefined;
let circularMessage: string | undefined;

function isBuiltInName(name: string): boolean {
  builtInNames ??= new Set(Object.getOwnPropertyNames(globalThis).filter((n) => /^[A-Z][a-zA-Z0-9]+$/.test(n)));

  return builtInNames.has(name);
}

function ownerIsBuiltIn(value: object, key: CrInspectKey): boolean {
  let pointer: object | null = value;
  while (pointer !== null && !hasOwn(pointer, key)) {
    pointer = Object.getPrototypeOf(pointer) as object | null;
  }
  if (pointer === null) return true;
  const ownerConstructor: unknown = Object.getOwnPropertyDescriptor(pointer, "constructor")?.value;

  return typeof ownerConstructor === "function" && isBuiltInName(ownerConstructor.name);
}

function hasBuiltInToString(value: object): boolean {
  const object = value as Record<CrInspectKey, unknown>;
  if (typeof object[Symbol.toPrimitive] === "function" && !ownerIsBuiltIn(value, Symbol.toPrimitive)) {
    return false;
  }

  return typeof object.toString !== "function" || ownerIsBuiltIn(value, "toString");
}

function firstLine(error: unknown): string {
  return String((error as {message?: unknown})?.message ?? error).split("\n")[0];
}

function cycleMessage(): string | undefined {
  if (circularMessage !== undefined) return circularMessage;
  const cyclic: Record<string, unknown> = {};
  cyclic.self = cyclic;
  try {
    JSON.stringify(cyclic);
  } catch (error) {
    circularMessage = firstLine(error);
  }

  return circularMessage;
}

function tryStringify(value: unknown): string {
  try {
    return String(JSON.stringify(value));
  } catch (error) {
    if (error instanceof TypeError && firstLine(error) === cycleMessage()) return "[Circular]";
    throw error;
  }
}

function formatString(arg: unknown): string {
  if (typeof arg === "number") return formatNumber(arg);
  if (typeof arg === "bigint") return `${arg}n`;
  if (typeof arg !== "object" || arg === null || !hasBuiltInToString(arg)) return String(arg);

  return inspect(arg, {depth: 0});
}

function parseInteger(arg: unknown): number {
  return parseIntAnyRadix(String(arg));
}

function formatInteger(arg: unknown, toNumber: (arg: unknown) => number): string {
  if (typeof arg === "bigint") return `${arg}n`;

  return typeof arg === "symbol" ? "NaN" : formatNumber(toNumber(arg));
}

function formatPlaceholder(code: number, arg: unknown): string | undefined {
  switch (code) {
    case PLACEHOLDER.s:
      return formatString(arg);
    case PLACEHOLDER.j:
      return tryStringify(arg);
    case PLACEHOLDER.d:
      return formatInteger(arg, Number);
    case PLACEHOLDER.O:
      return inspect(arg);
    case PLACEHOLDER.o:
      return inspect(arg, {showHidden: true, depth: 4});
    case PLACEHOLDER.i:
      return formatInteger(arg, parseInteger);
    case PLACEHOLDER.f:
      return typeof arg === "symbol" ? "NaN" : formatNumber(Number.parseFloat(String(arg)));
    case PLACEHOLDER.c:
      return "";
    default:
      return undefined;
  }
}

function inspectOrMarker(value: unknown): string {
  try {
    return inspect(value);
  } catch {
    return UNPRINTABLE;
  }
}

function placeholderText(code: number, arg: unknown): string | undefined {
  try {
    return formatPlaceholder(code, arg);
  } catch {
    return UNPRINTABLE;
  }
}

interface CrSubstitution {
  readonly text: string;
  readonly consumed: number;
}

function substitutePlaceholders(format: string, args: readonly unknown[]): CrSubstitution | undefined {
  let used = 0;
  let text = "";
  let lastPosition = 0;
  for (let index = 0; index < format.length - 1; index++) {
    if (format.charCodeAt(index) !== PERCENT) continue;
    const next = format.charCodeAt(++index);
    if (next === PERCENT) {
      text += format.slice(lastPosition, index);
      lastPosition = index + 1;
      continue;
    }
    if (used + 1 === args.length) continue;
    const replacement = placeholderText(next, args[used + 1]);
    if (replacement === undefined) continue;
    used++;
    if (lastPosition !== index - 1) text += format.slice(lastPosition, index - 1);
    text += replacement;
    lastPosition = index + 1;
  }
  if (lastPosition === 0) return undefined;
  if (lastPosition < format.length) text += format.slice(lastPosition);

  return {text, consumed: used + 1};
}

function logText(value: unknown): string {
  return typeof value === "string" ? value : inspectOrMarker(value);
}

export default function formatLogArgs(args: readonly unknown[]): string {
  const first = args[0];
  if (typeof first === "string" && args.length === 1) return first;

  const substitution = typeof first === "string" ? substitutePlaceholders(first, args) : undefined;
  const rest = args.slice(substitution?.consumed ?? 0).map(logText);

  return substitution === undefined ? rest.join(" ") : [substitution.text, ...rest].join(" ");
}
