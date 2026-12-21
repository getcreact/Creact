export type CollationElements = readonly number[];

export type CaseFirst = "upper" | "lower" | "false";

export enum CollationGroup {
  Ignorable,
  Punctuation,
  Symbol,
  Currency,
  Digit,
  Latin,
  Greek,
  Coptic,
  Cyrillic,
  Glagolitic,
  Georgian,
  Armenian,
  Hebrew,
  Arabic,
  Syriac,
  Thaana,
  Nko,
  Ethiopic,
  Indic,
  Thai,
  Lao,
  Tibetan,
  Myanmar,
  Khmer,
  Mongolian,
  Cherokee,
  Other,
  Hangul,
  Kana,
  Bopomofo,
  Han,
}

export enum Tertiary {
  Lower = 1,
  Compat = 2,
  Mixed = 6,
  Upper = 8,
  UpperCompat = 9,
  Superscript = 16,
}

export enum CaseLevel {
  Lower,
  Mixed,
  Upper,
}

export enum TemplateCase {
  FromText,
  LowerAlways,
}

export interface Tailoring {
  readonly contractions: Map<string, CollationElements>;
  readonly exactContractions: Map<string, CollationElements>;
  readonly contractionStarts: Set<string>;
  readonly discontiguousMarks: Map<string, string>;
  longestContraction: number;
  readonly mixedCaseContractions: boolean;
  readonly groupBases: readonly number[];
  readonly backwardSecondary: boolean;
  readonly japanese: boolean;
}

export interface KeyOptions {
  readonly tailoring: Tailoring;
  readonly strength: 1 | 2 | 3;
  readonly caseLevel: boolean;
  readonly caseFirst: CaseFirst;
  readonly numeric: boolean;
  readonly shifted: boolean;
}

export interface SortKey {
  readonly primary: string;
  readonly caseLevel: string;
  readonly secondary: string;
  readonly tertiary: string;
}
