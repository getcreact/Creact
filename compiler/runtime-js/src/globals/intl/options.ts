import type {Options} from "./types.js";
import {formatLocale} from "./locale/canonical.js";
import {resolveLocale, supportedLocalesOf} from "./locale/resolve.js";

export const NOT_AN_OBJECT = "Options must be an object";

export const NULL_TO_OBJECT = "Cannot convert undefined or null to object";

const LOCALE_MATCHERS = ["lookup", "best fit"] as const;

const TYPE_SEQUENCE = /^[a-z0-9]{3,8}(-[a-z0-9]{3,8})*$/i;

export function coerceOptions(options: unknown, nullMessage: string): Options {
  if (options === undefined) return Object.create(null) as Options;
  if (options === null) throw new TypeError(nullMessage);

  return Object(options) as Options;
}

export function optionsObject(options: unknown, owner: string): Options {
  if (options === undefined) return Object.create(null) as Options;
  if (options === null || (typeof options !== "object" && typeof options !== "function")) {
    throw new TypeError(`${owner}: options must be an object`);
  }

  return options as Options;
}

export function stringOption<T extends string>(options: Options, name: string, values: readonly T[] | null, fallback: T, owner?: string): T;

export function stringOption<T extends string>(options: Options, name: string, values: readonly T[] | null, fallback: T | undefined, owner?: string): T | undefined;

export function stringOption<T extends string>(options: Options, name: string, values: readonly T[] | null, fallback: T | undefined, owner?: string): T | undefined {
  const raw = options[name];
  if (raw === undefined) return fallback;
  if (typeof raw === "symbol") throw new TypeError(`Cannot convert a Symbol value to a string (${name})`);

  const value = String(raw);
  if (values && !(values as readonly string[]).includes(value)) {
    const target = owner === undefined ? "option" : `${owner} options property`;
    throw new RangeError(`Value ${value} out of range for ${target} ${name}`);
  }

  return value as T;
}

export function booleanOption(options: Options, name: string): boolean | undefined {
  const raw = options[name];

  return raw === undefined ? undefined : Boolean(raw);
}

export function numberOption(value: unknown, min: number, max: number, fallback: number | undefined, name: string): number | undefined {
  if (value === undefined) return fallback;
  if (typeof value === "symbol" || typeof value === "bigint") {
    throw new TypeError(`Cannot convert ${typeof value} to a number (${name})`);
  }
  const number = Number(value);
  if (Number.isNaN(number) || number < min || number > max) throw new RangeError(`${name} value is out of range.`);

  return Math.floor(number);
}

export function isTypeSequence(value: string): boolean {
  return TYPE_SEQUENCE.test(value);
}

export function typeSequenceOption(options: Options, name: string, owner?: string): string | undefined {
  const value = stringOption(options, name, null, undefined, owner);
  if (value !== undefined && !isTypeSequence(value)) {
    throw new RangeError(`Invalid ${name} : ${value}`);
  }

  return value;
}

export function checkLocaleMatcher(options: Options, owner?: string): void {
  stringOption(options, "localeMatcher", LOCALE_MATCHERS, "best fit", owner);
}

export function supportedLocales(locales: unknown, options: unknown, nullMessage: string, owner?: string): string[] {
  const supported = supportedLocalesOf(locales);
  checkLocaleMatcher(coerceOptions(options, nullMessage), owner);

  return supported;
}

export function dropUnusedKeyword(unicode: Record<string, string>, key: string, supported: string, option: string | undefined): void {
  const value = unicode[key];
  if (value !== undefined && (value !== supported || (option ?? value) !== value)) {
    delete unicode[key];
  }
}

export function resolveLatnLocale(locales: unknown, numberingSystem: string | undefined): {locale: string; dataKey: string} {
  const resolved = resolveLocale(locales, ["nu"]);
  const unicode = {...resolved.parts.unicode};
  dropUnusedKeyword(unicode, "nu", "latn", numberingSystem);

  return {locale: formatLocale({...resolved.parts, unicode}), dataKey: resolved.dataKey};
}
