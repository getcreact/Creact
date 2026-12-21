export type CrPluralCategory = "zero" | "one" | "two" | "few" | "many" | "other";

export type CrPluralType = "cardinal" | "ordinal";

export interface Operands {
  readonly n: number;
  readonly i: number;
  readonly iMillion: number;
  readonly v: number;
  readonly t: number;
  readonly e: number;
}

export type Rule = (operands: Operands) => CrPluralCategory;
