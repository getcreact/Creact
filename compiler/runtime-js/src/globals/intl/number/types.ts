import type {Part} from "../types.js";
import type {CrPluralCategory} from "../plural/types.js";

export interface CrDecimal {
  readonly negative: boolean;
  readonly digits: string;
  readonly exponent: number;
}

export type CrNumeric = CrDecimal | number;

export type CrRoundingMode = "ceil" | "floor" | "expand" | "trunc" | "halfCeil" | "halfFloor" | "halfExpand" | "halfTrunc" | "halfEven";

export type RoundingPriority = "auto" | "morePrecision" | "lessPrecision";

export type TrailingZeroDisplay = "auto" | "stripIfInteger";

export type RoundingType = "fractionDigits" | "significantDigits" | "morePrecision" | "lessPrecision";

export interface CrDigitOptions {
  readonly minimumIntegerDigits: number;
  readonly minimumFractionDigits: number;
  readonly maximumFractionDigits: number;
  readonly minimumSignificantDigits: number;
  readonly maximumSignificantDigits: number;
  readonly roundingIncrement: number;
  readonly roundingMode: CrRoundingMode;
  readonly roundingType: RoundingType;
  readonly computedRoundingPriority: RoundingPriority;
  readonly trailingZeroDisplay: TrailingZeroDisplay;
}

export interface CrRounded {
  readonly value: CrDecimal;
  readonly fractionDigits: number;
}

export type Notation = "standard" | "scientific" | "engineering" | "compact";
export type SignDisplay = "auto" | "never" | "always" | "exceptZero" | "negative";
export type UnitDisplay = "short" | "narrow" | "long";
export type CurrencyDisplay = "code" | "symbol" | "narrowSymbol" | "name";
export type CurrencySign = "standard" | "accounting";
export type CompactDisplay = "short" | "long";
export type Grouping = "always" | "auto" | "min2" | false;

export type StyleSpec =
  | {readonly style: "decimal" | "percent"}
  | {
      readonly style: "currency";
      readonly currency: string;
      readonly currencyDisplay: CurrencyDisplay;
      readonly currencySign: CurrencySign;
    }
  | {readonly style: "unit"; readonly unit: string; readonly unitDisplay: UnitDisplay};

export type Style = StyleSpec["style"];

export type NumberFormatSpec = StyleSpec & {
  readonly dataKey: string;
  readonly notation: Notation;
  readonly compactDisplay: CompactDisplay;
  readonly signDisplay: SignDisplay;
  readonly useGrouping: Grouping;
  readonly digits: CrDigitOptions;
};

export interface CrNumberFormatOptions {
  localeMatcher?: string;
  numberingSystem?: string;
  style?: Style;
  currency?: string;
  currencyDisplay?: CurrencyDisplay;
  currencySign?: CurrencySign;
  unit?: string;
  unitDisplay?: UnitDisplay;
  notation?: Notation;
  compactDisplay?: CompactDisplay;
  signDisplay?: SignDisplay;
  useGrouping?: boolean | "always" | "auto" | "min2" | "true" | "false";
  minimumIntegerDigits?: number;
  minimumFractionDigits?: number;
  maximumFractionDigits?: number;
  minimumSignificantDigits?: number;
  maximumSignificantDigits?: number;
  roundingPriority?: RoundingPriority;
  roundingIncrement?: number;
  roundingMode?: string;
  trailingZeroDisplay?: TrailingZeroDisplay;
}

export interface NumberSymbols {
  readonly decimal: string;
  readonly group: string;
  readonly minus: string;
  readonly plus: string;
  readonly exponent: string;
  readonly exponentMinus: string;
  readonly infinity: string;
  readonly nan: string;
  readonly approximately: string;
  readonly currencyDecimal: string;
  readonly currencyGroup: string;
}

export type UnitSpecs = readonly [long: string, short: string];

export type CurrencyNames = readonly [symbol: string, narrow: string, name: string];

export interface NumberLocale {
  readonly symbols: NumberSymbols;
  readonly groupings: readonly number[];
  readonly patterns: readonly string[];
  readonly rangeSeparator: string;
  readonly compactShort: readonly string[];
  readonly compactLong: readonly string[];
  readonly compactCurrency: readonly string[];
  readonly currencyUnit: string;
  readonly perPatterns: readonly string[];
  currency(code: string): CurrencyNames;
  unit(name: string): UnitSpecs | null;
  perUnit(name: string, width: number): string;
  compound(name: string): UnitSpecs | null;
}

export type Affixes = readonly [prefix: Part[], suffix: Part[]];

export type OuterAffixes = (category: CrPluralCategory) => Affixes;

export interface GroupSizes {
  readonly primary: number;
  readonly secondary: number;
  readonly min: number;
}

export interface NumberLayout {
  readonly dataKey: string;
  readonly data: NumberLocale;
  readonly notation: Notation;
  readonly signDisplay: SignDisplay;
  readonly digits: CrDigitOptions;
  readonly percentScaled: boolean;
  readonly grouping: GroupSizes | null;
  readonly decimal: string;
  readonly group: string;
  readonly compactTable: readonly string[];
  readonly currencyCompact: boolean;
  readonly pattern: string;
  readonly currency: string;
  readonly percentType: "unit" | "percentSign";
  readonly outer?: OuterAffixes;
}

export type NumberScaling = Pick<NumberLayout, "notation" | "compactTable" | "digits">;

export interface Scaled extends CrRounded {
  readonly exponent: number;
}

export interface FormattedCore {
  readonly core: Part[];
  readonly rounded: CrNumeric;
  readonly category: CrPluralCategory;
  readonly hasExponent: boolean;
  readonly compact?: string;
}

export interface Formatted extends FormattedCore {
  readonly middle: Affixes;
  readonly outer?: OuterAffixes;
}

export type SignKind = "" | "-" | "+";
