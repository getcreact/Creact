import cachedSortKey from "./collation/key-cache.js";
import {CASE_FIRSTS, compareKeys} from "./collation/sort-key.js";
import {tailoringFor} from "./collation/tailoring.js";
import type {CaseFirst, KeyOptions, SortKey} from "./collation/types.js";
import {callableWithoutNew, defineIntlTag, receiverSlots} from "./define.js";
import {booleanOption, checkLocaleMatcher, coerceOptions, stringOption, supportedLocales, typeSequenceOption} from "./options.js";
import {canonicalizeLocaleList, formatLocale} from "./locale/canonical.js";
import {COLLATIONS} from "./locale/data-locales.js";
import {resolveLocale} from "./locale/resolve.js";
import type {CrResolvedLocale} from "./locale/types.js";
import type {Options} from "./types.js";

type CrCollatorUsage = "sort" | "search";
type CrCollatorSensitivity = "base" | "accent" | "case" | "variant";

export interface CrResolvedCollatorOptions {
  locale: string;
  usage: CrCollatorUsage;
  sensitivity: CrCollatorSensitivity;
  ignorePunctuation: boolean;
  collation: string;
  numeric: boolean;
  caseFirst: CaseFirst;
}

interface Slots {
  readonly resolved: CrResolvedCollatorOptions;
  readonly key: KeyOptions;
  readonly cache: Map<string, SortKey>;
  bound?: (x: unknown, y: unknown) => number;
}

const OWNER = "Intl.Collator";
const NULL_OPTIONS = `${OWNER}: options must not be null`;
const USAGES = ["sort", "search"] as const;
const SENSITIVITIES = ["base", "accent", "case", "variant"] as const;
const BOOLEANS = ["true", "false"] as const;
const HAN_ORDER_COLLATIONS: Readonly<Record<string, string>> = {zh: "unihan"};

const slots = new WeakMap<object, Slots>();

function slotsOf(self: unknown, method: string): Slots {
  return receiverSlots(slots, self, `Intl.Collator.prototype.${method}`);
}

function isAccepted<T extends string>(accepted: readonly T[], value: string | undefined): value is T {
  return value !== undefined && (accepted as readonly string[]).includes(value);
}

function relevantKey<T extends string>(kept: Record<string, string>, key: string, extension: string | undefined, accepted: readonly T[], option: string | undefined, fallback: T): T {
  let value = fallback;
  if (isAccepted(accepted, extension)) {
    value = extension;
    kept[key] = value;
  }
  if (isAccepted(accepted, option) && option !== value) {
    value = option;
    delete kept[key];
  }

  return value;
}

function strengthOf(sensitivity: CrCollatorSensitivity): 1 | 2 | 3 {
  if (sensitivity === "base" || sensitivity === "case") return 1;

  return sensitivity === "accent" ? 2 : 3;
}

interface CrCollatorKeywordOptions {
  readonly collation: string | undefined;
  readonly numeric: boolean | undefined;
  readonly caseFirst: CaseFirst | undefined;
}

interface CrCollatorKeywords {
  readonly kept: Record<string, string>;
  readonly collation: string;
  readonly numeric: boolean;
  readonly caseFirst: CaseFirst;
}

function readKeywordOptions(options: Options): CrCollatorKeywordOptions {
  return {
    collation: typeSequenceOption(options, "collation", OWNER),
    numeric: booleanOption(options, "numeric"),
    caseFirst: stringOption(options, "caseFirst", CASE_FIRSTS, undefined, OWNER),
  };
}

function resolvedCollation(kept: Record<string, string>, resolved: CrResolvedLocale, option: string | undefined): string {
  const supported = COLLATIONS[resolved.language] ?? [];
  const extension = isAccepted(supported, resolved.unicode.co) ? resolved.unicode.co : undefined;
  const fallback = HAN_ORDER_COLLATIONS[resolved.language] ?? "default";

  return relevantKey(kept, "co", extension, ["default", ...supported], option, fallback);
}

function resolvedNumeric(kept: Record<string, string>, resolved: CrResolvedLocale, option: boolean | undefined): boolean {
  const asText = option === undefined ? undefined : `${option}`;

  return relevantKey(kept, "kn", resolved.unicode.kn, BOOLEANS, asText, "false") === "true";
}

function resolvedCaseFirst(kept: Record<string, string>, resolved: CrResolvedLocale, option: CaseFirst | undefined): CaseFirst {
  const fallback = resolved.language === "da" ? "upper" : "false";

  return relevantKey(kept, "kf", resolved.unicode.kf, CASE_FIRSTS, option, fallback);
}

function resolveKeywords(resolved: CrResolvedLocale, options: CrCollatorKeywordOptions): CrCollatorKeywords {
  const kept: Record<string, string> = {};
  const collation = resolvedCollation(kept, resolved, options.collation);
  const numeric = resolvedNumeric(kept, resolved, options.numeric);
  const caseFirst = resolvedCaseFirst(kept, resolved, options.caseFirst);

  return {kept, collation, numeric, caseFirst};
}

function collatorSlots(resolved: CrResolvedLocale, keywords: CrCollatorKeywords, usage: CrCollatorUsage, sensitivity: CrCollatorSensitivity, ignorePunctuation: boolean): Slots {
  const {kept, collation, numeric, caseFirst} = keywords;
  const locale = formatLocale({...resolved.parts, unicode: kept, other: []});
  const region = resolved.parts.region ?? resolved.dataKey.split("-")[1] ?? "";

  return {
    resolved: {locale, usage, sensitivity, ignorePunctuation, collation, numeric, caseFirst},
    key: {
      tailoring: tailoringFor(resolved.language, region, collation),
      strength: strengthOf(sensitivity),
      caseLevel: sensitivity === "case",
      caseFirst,
      numeric,
      shifted: ignorePunctuation,
    },
    cache: new Map(),
  };
}

class Collator {
  constructor(locales: unknown = undefined, options: unknown = undefined) {
    const requested = canonicalizeLocaleList(locales);
    const coerced = coerceOptions(options, NULL_OPTIONS);
    const usage = stringOption(coerced, "usage", USAGES, "sort", OWNER);
    checkLocaleMatcher(coerced, OWNER);
    const keywordOptions = readKeywordOptions(coerced);
    const resolved = resolveLocale(requested, ["co", "kf", "kn"]);
    const keywords = resolveKeywords(resolved, keywordOptions);
    const sensitivity = stringOption(coerced, "sensitivity", SENSITIVITIES, "variant", OWNER);
    const ignorePunctuation = booleanOption(coerced, "ignorePunctuation") ?? false;
    slots.set(this, collatorSlots(resolved, keywords, usage, sensitivity, ignorePunctuation));
  }

  get compare(): (x: unknown, y: unknown) => number {
    const collator = slotsOf(this, "compare");
    if (!collator.bound) {
      const bound = (x: unknown, y: unknown): number => compareStrings(collator, `${x}`, `${y}`);
      Object.defineProperty(bound, "name", {value: ""});
      collator.bound = bound;
    }

    return collator.bound;
  }

  resolvedOptions(): CrResolvedCollatorOptions {
    return {...slotsOf(this, "resolvedOptions").resolved};
  }

  static supportedLocalesOf(locales: unknown, options: unknown = undefined): string[] {
    return supportedLocales(locales, options, NULL_OPTIONS, OWNER);
  }
}

defineIntlTag(Collator.prototype, "Intl.Collator");

function compareStrings(collator: Slots, x: string, y: string): number {
  if (x === y) return 0;

  return compareKeys(cachedSortKey(collator.cache, x, collator.key), cachedSortKey(collator.cache, y, collator.key));
}

export const CrCollator = callableWithoutNew(Collator);
