export type Width = "long" | "short" | "narrow";
export type HourCycle = "h11" | "h12" | "h23" | "h24";
export type Style = "full" | "long" | "medium" | "short";
export type TimeZoneNameStyle = "short" | "long" | "shortOffset" | "longOffset" | "shortGeneric" | "longGeneric";
export type NumericWidth = "numeric" | "2-digit";
export type CrDateRequired = "date" | "time" | "any";
export type CrDateDefaults = "date" | "time" | "all";

export interface CrDateTimeFields {
  weekday?: Width;
  era?: Width;
  year?: NumericWidth;
  month?: NumericWidth | Width;
  day?: NumericWidth;
  dayPeriod?: Width;
  hour?: NumericWidth;
  minute?: NumericWidth;
  second?: NumericWidth;
  fractionalSecondDigits?: 1 | 2 | 3;
  timeZoneName?: TimeZoneNameStyle;
}

export type FieldName = keyof CrDateTimeFields;

export interface CrDateTimeFormatOptions extends CrDateTimeFields {
  localeMatcher?: string;
  calendar?: string;
  numberingSystem?: string;
  hour12?: boolean;
  hourCycle?: HourCycle;
  timeZone?: string;
  formatMatcher?: string;
  dateStyle?: Style;
  timeStyle?: Style;
}

export interface CrResolvedDateTimeFormatOptions extends CrDateTimeFields {
  locale: string;
  calendar: string;
  numberingSystem: string;
  timeZone: string;
  hourCycle?: HourCycle;
  hour12?: boolean;
  dateStyle?: Style;
  timeStyle?: Style;
}

export type CrToken = {readonly literal: string} | {readonly letter: string; readonly count: number};

export type CrGlue = readonly (string | 0 | 1)[];

export interface CrPatternPlan {
  readonly date: readonly CrToken[] | null;
  readonly time: readonly CrToken[] | null;
  readonly glue: CrGlue | null;
  readonly styled: boolean;
  readonly timeKey: number;
  readonly flexible: boolean;
  readonly split?: CrPatternPlan;
}

export interface CrDateFormatter {
  readonly locale: string;
  readonly dataKey: string;
  readonly timeZone: string;
  readonly hourCycle: HourCycle | undefined;
  readonly fields: Readonly<CrDateTimeFields>;
  readonly dateStyle: Style | undefined;
  readonly timeStyle: Style | undefined;
  readonly plan: CrPatternPlan;
}

export interface CrWallClock {
  readonly year: number;
  readonly month: number;
  readonly day: number;
  readonly weekday: number;
  readonly hour: number;
  readonly minute: number;
  readonly second: number;
  readonly millisecond: number;
}

export interface CrInstant {
  readonly utcMs: number;
  readonly offset: number;
  readonly wallClock: CrWallClock;
}
