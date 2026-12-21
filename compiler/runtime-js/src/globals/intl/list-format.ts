import {defineIntlTag, receiverSlots} from "./define.js";
import {checkLocaleMatcher, optionsObject, stringOption, supportedLocales} from "./options.js";
import {partsToString} from "./parts.js";
import {LIST_SEPARATORS, LIST_SETS, LISTS} from "./data/lists.js";
import {dataChain} from "./locale/data-locales.js";
import {resolveLocale} from "./locale/resolve.js";

export type CrListFormatType = "conjunction" | "disjunction" | "unit";
export type CrListFormatStyle = "long" | "short" | "narrow";

interface CrListFormatPart {
  type: "element" | "literal";
  value: string;
}

interface CrResolvedListFormatOptions {
  locale: string;
  type: CrListFormatType;
  style: CrListFormatStyle;
}

type Pattern = readonly [pair: string, start: string, middle: string, end: string];

interface Slots {
  readonly locale: string;
  readonly type: CrListFormatType;
  readonly style: CrListFormatStyle;
  readonly spanish: boolean;
  readonly pattern: Pattern;
}

const OWNER = "Intl.ListFormat";
const TYPES: readonly CrListFormatType[] = ["conjunction", "disjunction", "unit"];
const STYLES: readonly CrListFormatStyle[] = ["long", "short", "narrow"];
const DIGITS = "0123456789abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ";
const TAKES_E = /^(?:[iI]|[hH][iI](?![aAeE]))/;
const TAKES_U = /^(?:[oO8]|[hH][oO]|11(?: |$))/;

const slots = new WeakMap<object, Slots>();

function slotsOf(self: unknown, method: string): Slots {
  return receiverSlots(slots, self, `Intl.ListFormat.prototype.${method}`);
}

function separatorAt(index: number): string {
  return LIST_SEPARATORS[index] ?? "";
}

function patternOf(setIndex: number): Pattern | null {
  const set = LIST_SETS[setIndex];
  if (set === undefined) return null;
  const [pair = 0, start = 0, middle = 0, end = 0] = set;

  return [separatorAt(pair), separatorAt(start), separatorAt(middle), separatorAt(end)];
}

function patternFor(dataKey: string, type: CrListFormatType, style: CrListFormatStyle): Pattern {
  const slot = TYPES.indexOf(type) * STYLES.length + STYLES.indexOf(style);
  for (const key of [...dataChain(dataKey), "en-US"]) {
    const code = LISTS[key]?.charAt(slot);
    const pattern = code && code !== "." ? patternOf(DIGITS.indexOf(code)) : null;
    if (pattern) return pattern;
  }

  throw new Error(`Intl.ListFormat: no list data for ${dataKey}`);
}

function contextual(separator: string, next: string, spanish: boolean): string {
  if (!spanish) return separator;
  if (separator === " y " && TAKES_E.test(next)) return " e ";
  if (separator === " o " && TAKES_U.test(next)) return " u ";

  return separator;
}

function stringList(list: unknown): string[] {
  if (list === undefined) return [];

  const items: string[] = [];
  for (const item of list as Iterable<unknown>) {
    if (typeof item !== "string") {
      throw new TypeError("Intl.ListFormat: list items must be strings");
    }
    items.push(item);
  }

  return items;
}

function separatorBefore(format: Slots, item: string, index: number, count: number): string {
  const [pair, start, middle, end] = format.pattern;
  if (count === 2) return contextual(pair, item, format.spanish);
  if (index === 1) return start;

  return index === count - 1 ? contextual(end, item, format.spanish) : middle;
}

function listParts(format: Slots, items: readonly string[]): CrListFormatPart[] {
  const parts: CrListFormatPart[] = [];
  items.forEach((value, index) => {
    const separator = index > 0 ? separatorBefore(format, value, index, items.length) : "";
    if (separator !== "") parts.push({type: "literal", value: separator});
    parts.push({type: "element", value});
  });

  return parts;
}

export class CrListFormat {
  constructor(locales: unknown = undefined, options: unknown = undefined) {
    const resolved = resolveLocale(locales, []);
    const formatOptions = optionsObject(options, OWNER);
    checkLocaleMatcher(formatOptions, OWNER);
    const type = stringOption(formatOptions, "type", TYPES, "conjunction", OWNER);
    const style = stringOption(formatOptions, "style", STYLES, "long", OWNER);

    slots.set(this, {
      locale: resolved.locale,
      type,
      style,
      spanish: resolved.language === "es",
      pattern: patternFor(resolved.dataKey, type, style),
    });
  }

  format(list?: Iterable<string>): string {
    return partsToString(listParts(slotsOf(this, "format"), stringList(list)));
  }

  formatToParts(list?: Iterable<string>): CrListFormatPart[] {
    return listParts(slotsOf(this, "formatToParts"), stringList(list));
  }

  resolvedOptions(): CrResolvedListFormatOptions {
    const {locale, type, style} = slotsOf(this, "resolvedOptions");

    return {locale, type, style};
  }

  static supportedLocalesOf(locales: unknown, options: unknown = undefined): string[] {
    return supportedLocales(locales, options, `${OWNER}.supportedLocalesOf: options must not be null`, OWNER);
  }
}

defineIntlTag(CrListFormat.prototype, "Intl.ListFormat");
