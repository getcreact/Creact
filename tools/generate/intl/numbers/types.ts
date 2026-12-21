export type Width = "long" | "short";

export type PluralForms = Map<string, string>;

export interface PatternOptions {
  readonly compact?: boolean;
  readonly signs?: boolean;
  readonly forbidden?: RegExp;
}

export interface CompactLists {
  s: string[];
  l: string[];
  c: string[];
}

export interface LocaleUnits {
  readonly simple: Record<string, string[]>;
  readonly perPattern: string[];
  readonly perUnit: Record<string, string[]>;
  readonly compounds: Record<string, string[]>;
}

export interface NumberData {
  sym: string[];
  grp: number[];
  pat: string[];
  rng: string;
  cmp: CompactLists;
  cur: Record<string, string[]>;
  cun: string;
  unit: Record<string, string[]>;
  per: string[];
  perUnit: Record<string, string[]>;
  cmpd: Record<string, string[]>;
}

export interface CompressedNumberData {
  sym: string[];
  grp: number[];
  pat: string[];
  rng: string;
  cmp: CompactLists;
  cur: string[];
  cun: string;
  unit: string[];
  per: string[];
  perUnit: Record<string, string[]>;
  cmpd: Record<string, string[]>;
}

export interface NumberDataDiff {
  sym?: string[];
  grp?: number[];
  pat?: string[];
  rng?: string;
  cmp?: Partial<CompactLists>;
  cur?: string[];
  cun?: string;
  unit?: string[];
  per?: string[];
  perUnit?: Record<string, string[]>;
  cmpd?: Record<string, string[]>;
}
