import {CASE_FIRSTS} from "../collation/sort-key.js";
import {defineIntlTag, receiverSlots} from "../define.js";
import {booleanOption, coerceOptions, isTypeSequence, NOT_AN_OBJECT, stringOption} from "../options.js";
import {HOUR_CYCLES} from "../date-time/hour-cycle.js";
import {canonicalizeParts, formatLocale} from "./canonical.js";
import {COLLATIONS} from "./data-locales.js";
import {parseLocale, titleCase} from "./parse.js";
import type {CrLocaleParts} from "./types.js";
import {addLikelySubtags, isRightToLeft, regionPreferences} from "./likely-subtags.js";
import type {Options} from "../types.js";

const OWNER = "locale";

const slots = new WeakMap<object, CrLocaleParts>();

function partsOf(locale: unknown, name: string): CrLocaleParts {
  return receiverSlots(slots, locale, `Intl.Locale.prototype.${name}`);
}

function invalidLocale(): never {
  throw new RangeError("Incorrect locale information provided");
}

function cloneParts(parts: CrLocaleParts): CrLocaleParts {
  return {
    ...parts,
    variants: [...parts.variants],
    attributes: [...parts.attributes],
    unicode: {...parts.unicode},
    other: [...parts.other],
  };
}

function baseOf(parts: CrLocaleParts): string {
  return formatLocale({...parts, unicode: {}, other: []}, false);
}

function initialParts(tag: unknown): CrLocaleParts {
  if (typeof tag !== "string" && (typeof tag !== "object" || tag === null)) {
    throw new TypeError("First argument to Intl.Locale constructor can't be empty or missing");
  }
  const source = typeof tag === "object" ? slots.get(tag) : undefined;
  const parsed = source ? cloneParts(source) : parseLocale(String(tag));

  return canonicalizeParts(parsed ?? invalidLocale());
}

function applyIdentityOptions(parts: CrLocaleParts, localeOptions: Options): void {
  const language = stringOption(localeOptions, "language", null, undefined, OWNER);
  if (language !== undefined) {
    const parsed = parseLocale(language);
    if (!parsed || parsed.script || parsed.region || parsed.variants.length || language.includes("-")) invalidLocale();
    parts.language = parsed.language;
  }
  const script = stringOption(localeOptions, "script", null, undefined, OWNER);
  if (script !== undefined) {
    if (!/^[a-z]{4}$/i.test(script)) invalidLocale();
    parts.script = titleCase(script);
  }
  const region = stringOption(localeOptions, "region", null, undefined, OWNER);
  if (region !== undefined) {
    if (!/^([a-z]{2}|[0-9]{3})$/i.test(region)) invalidLocale();
    parts.region = region.toUpperCase();
  }
}

function setKeyword(parts: CrLocaleParts, key: string, value: string | undefined): void {
  if (value !== undefined) parts.unicode[key] = value.toLowerCase();
}

function typeSequenceKeyword(localeOptions: Options, name: string): string | undefined {
  const value = stringOption(localeOptions, name, null, undefined, OWNER);
  if (value !== undefined && !isTypeSequence(value)) invalidLocale();

  return value;
}

function applyKeywordOptions(parts: CrLocaleParts, localeOptions: Options): void {
  setKeyword(parts, "ca", typeSequenceKeyword(localeOptions, "calendar"));
  setKeyword(parts, "co", typeSequenceKeyword(localeOptions, "collation"));
  setKeyword(parts, "hc", stringOption(localeOptions, "hourCycle", HOUR_CYCLES, undefined, OWNER));
  setKeyword(parts, "kf", stringOption(localeOptions, "caseFirst", CASE_FIRSTS, undefined, OWNER));
  const numeric = booleanOption(localeOptions, "numeric");
  if (numeric !== undefined) parts.unicode.kn = String(numeric);
  setKeyword(parts, "nu", typeSequenceKeyword(localeOptions, "numberingSystem"));
}

export class CrLocale {
  constructor(tag: unknown, options?: unknown) {
    const parts = initialParts(tag);
    const localeOptions = coerceOptions(options, NOT_AN_OBJECT);
    applyIdentityOptions(parts, localeOptions);
    applyKeywordOptions(parts, localeOptions);

    slots.set(this, canonicalizeParts(parts));
  }

  toString(): string {
    return formatLocale(partsOf(this, "toString"));
  }

  toJSON(): string {
    return this.toString();
  }

  get baseName(): string {
    return baseOf(partsOf(this, "baseName"));
  }

  get language(): string {
    return partsOf(this, "language").language;
  }

  get script(): string | undefined {
    return partsOf(this, "script").script;
  }

  get region(): string | undefined {
    return partsOf(this, "region").region;
  }

  get calendar(): string | undefined {
    return partsOf(this, "calendar").unicode.ca;
  }

  get collation(): string | undefined {
    return partsOf(this, "collation").unicode.co;
  }

  get hourCycle(): string | undefined {
    return partsOf(this, "hourCycle").unicode.hc;
  }

  get caseFirst(): string | undefined {
    const caseFirst = partsOf(this, "caseFirst").unicode.kf;

    return caseFirst === "true" ? "" : caseFirst;
  }

  get numeric(): boolean {
    return partsOf(this, "numeric").unicode.kn === "true";
  }

  get numberingSystem(): string | undefined {
    return partsOf(this, "numberingSystem").unicode.nu;
  }

  maximize(): CrLocale {
    return new CrLocale(formatLocale(addLikelySubtags(partsOf(this, "maximize"))));
  }

  minimize(): CrLocale {
    const parts = partsOf(this, "minimize");
    const maximized = addLikelySubtags(parts);
    const maximizedBase = baseOf(maximized);
    const language = maximized.language;
    const trials: readonly (readonly [string | undefined, string | undefined])[] = [
      [undefined, undefined],
      [undefined, maximized.region],
      [maximized.script, undefined],
    ];
    for (const [script, region] of trials) {
      const trial = {...parts, language, script, region};
      if (baseOf(addLikelySubtags(trial)) === maximizedBase) return new CrLocale(formatLocale(trial));
    }

    return new CrLocale(formatLocale(maximized));
  }

  getCalendars(): string[] {
    return [partsOf(this, "getCalendars").unicode.ca ?? "gregory"];
  }

  getCollations(): string[] {
    const parts = partsOf(this, "getCollations");

    return parts.unicode.co ? [parts.unicode.co] : [...(COLLATIONS[parts.language] ?? [])];
  }

  getHourCycles(): string[] {
    const parts = partsOf(this, "getHourCycles");

    return [parts.unicode.hc ?? regionPreferences(parts).hourCycle];
  }

  getNumberingSystems(): string[] {
    return [partsOf(this, "getNumberingSystems").unicode.nu ?? "latn"];
  }

  getTextInfo(): {direction: "ltr" | "rtl"} {
    return {direction: isRightToLeft(partsOf(this, "getTextInfo")) ? "rtl" : "ltr"};
  }

  getWeekInfo(): {firstDay: number; weekend: number[]} {
    const {firstDay, weekend} = regionPreferences(partsOf(this, "getWeekInfo"));

    return {firstDay, weekend};
  }
}

defineIntlTag(CrLocale.prototype, "Intl.Locale");
