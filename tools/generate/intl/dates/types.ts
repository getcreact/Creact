export type Width = "long" | "short" | "narrow";

export type HourCycle = "h12" | "h23";

export type WidthLists = Readonly<Record<Width, readonly string[]>>;

export interface Preference {
  readonly weekday?: string | undefined;
  readonly month?: string | undefined;
  readonly era?: string | undefined;
}

export interface PatternKey {
  readonly key: string;
  readonly options: Intl.DateTimeFormatOptions;
  readonly prefer: Preference;
}

export interface Names {
  readonly monthFormat: WidthLists;
  readonly monthStand: WidthLists;
  readonly dayFormat: WidthLists;
  readonly dayStand: WidthLists;
  readonly era: WidthLists;
  readonly ampm: readonly string[];
  readonly flexible: readonly string[];
}

export type TwoDigitException = readonly [keyIndex: number, bits: number, pattern: string];

export interface StyleData {
  readonly dateStyles: readonly string[];
  readonly timeStyles: readonly string[];
  readonly styleGlue: readonly string[];
  readonly hc: string;
  readonly hc12: string;
}

export interface RangeData {
  readonly fallback: string;
  readonly times: Readonly<Record<HourCycle, readonly string[]>>;
  readonly rangeGlue: string;
}

export interface RelativeTimeEntry {
  readonly future: readonly string[];
  readonly past: readonly string[];
  readonly words: readonly string[];
}

export interface RelativeTimeData {
  readonly order: readonly string[];
  readonly rt: Readonly<Record<string, RelativeTimeEntry>>;
}

export interface ZoneNames {
  readonly utc: string;
  readonly mz: readonly (readonly string[])[];
}

export interface LocaleDateData extends StyleData {
  readonly nm: Names;
  readonly pats: readonly string[];
  readonly glue: readonly string[];
  readonly dayPeriods: WidthLists;
  readonly gmt: readonly string[];
  readonly utc: string;
  readonly mz: readonly (readonly string[])[];
  readonly range: RangeData;
  readonly twoDigit: readonly TwoDigitException[];
  readonly rel: RelativeTimeData;
}

export interface EncodedLocale {
  readonly scalars: Readonly<Record<string, string>>;
  readonly lists: Readonly<Record<string, readonly string[]>>;
}

export type LocaleFields = Record<string, string>;

export interface CompressedFields {
  readonly tokens: readonly string[];
  readonly patterns: string;
  readonly shapes: string;
}
