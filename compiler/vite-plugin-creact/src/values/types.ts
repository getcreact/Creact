import type {Declaration, Selector} from "lightningcss";

export type CrNode = Readonly<Record<string, unknown>>;

export type CrSerialized = {ok: true; text: string} | {ok: false; reason: string};

export interface CrPositionOptions {
  readonly keywordsAsPercent: boolean;
}

export interface CrProbedRule {
  selectors: Selector[];
  declarations: Declaration[];
}

export type CrSrgbTriple = [number, number, number];

export type CrViewportTerm = "vw" | "vh" | "vmin" | "vmax";

export type CrQuantityKind = "px" | "percent" | "number" | "mixed" | "expr";

export interface CrQuantity extends Partial<Record<CrViewportTerm, number>> {
  kind: CrQuantityKind;
  value: number;
  percent?: number;
  text?: string;
}

export interface CrUnresolvedQuantity {
  reason: string;
}

export type CrQuantityResult = CrQuantity | CrUnresolvedQuantity;

export type CrLeafResolver = (node: unknown) => CrQuantityResult;
