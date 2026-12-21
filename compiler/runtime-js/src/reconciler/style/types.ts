export type CrStyleObject = Record<string, unknown>;
export type CrStyleTable = Record<string, CrStyleObject>;

export type CrVariantState = "hover" | "active" | "focus";

export interface CrVariantFlags {
  hover?: boolean;
  active?: boolean;
  focus?: boolean;
  focusVisible?: boolean;
  focusWithin?: boolean;
}

export type CrAttrOp = "=" | "~=" | "|=" | "^=" | "$=" | "*=";

export type CrAttrTest = readonly [name: string, op?: CrAttrOp, value?: string, flags?: "i"];

export interface CrNthTest {
  readonly nth: "child" | "last-child" | "of-type" | "last-of-type";
  readonly a: number;
  readonly b: number;
  readonly of?: readonly CrContextCondition[];
}

export type CrPseudoTest = string | CrNthTest;

export interface CrRelativeTest {
  readonly rel: "child" | "desc" | "next" | "sibling";
  readonly sel: CrContextCondition;
}

export interface CrCompoundTest {
  readonly tag?: string;
  readonly state?: string;
  readonly states?: readonly string[];
  readonly attrs?: readonly CrAttrTest[];
  readonly pseudo?: readonly CrPseudoTest[];
  readonly not?: readonly CrContextCondition[];
  readonly any?: readonly (readonly CrContextCondition[])[];
  readonly has?: readonly CrRelativeTest[];
  readonly root?: true;
  readonly scope?: true;
}

export interface CrAncestorStep extends CrCompoundTest {
  readonly classes: readonly string[];
  readonly child?: true;
  readonly rel?: "next" | "sibling";
}

export interface CrContextCondition {
  readonly self?: readonly string[];
  readonly is?: CrCompoundTest;
  readonly up?: readonly CrAncestorStep[];
}

export interface CrContextRule {
  readonly id: number;
  readonly className: string;
  readonly state: CrVariantState | null;
  readonly when: CrContextCondition;
  readonly entry: CrStyleObject;
}

export interface CrStyleNode {
  readonly classKey: string;
  readonly variantState: CrVariantFlags;
  readonly parent: CrStyleNode | null;
}

export interface CrMatchNode {
  readonly isRoot?: true;
  readonly classKey: string;
  readonly variantState: CrVariantFlags;
  readonly parent: CrMatchNode | null;
  readonly rawProps?: CrProps;
  readonly children?: readonly CrMatchNode[];
  readonly kind?: "element" | "text";
  readonly type?: string;
  readonly validity?: CrValidityMarker;
}

export interface CrMatchSubject extends CrMatchNode {
  readonly node?: CrMatchNode | null;
}

export type CrConditionTest = (sel: CrContextCondition, n: CrMatchSubject) => boolean;

export type CrProps = Readonly<Record<string, unknown>>;

export type CrValidityMarker = "valid" | "invalid" | "user-valid" | "user-invalid";

export type CrColorScheme = "light" | "dark";

export interface CrViewportDims {
  width: number;
  height: number;
  colorScheme?: CrColorScheme;
  pointer?: unknown;
  hover?: unknown;
  anyPointer?: unknown;
  anyHover?: unknown;
  contrast?: unknown;
  forcedColors?: unknown;
  reducedMotion?: unknown;
  reducedTransparency?: unknown;
  deviceScale?: unknown;
  safeArea?: unknown;
  softKeyboardInset?: unknown;
  accent?: unknown;
  accentText?: unknown;
  systemColors?: unknown;
}

export enum StyleChange {
  Tables = "tables",
  Viewport = "viewport",
  Vars = "vars",
}

export type CrStyleChangeListener = (change: StyleChange) => void;

export type CrCalcVal = {kind: "px"; v: number} | {kind: "pct"; v: number} | {kind: "num"; v: number} | {kind: "mix"; pct: number; px: number} | {kind: "expr"; s: string};

export type CrCalcOperator = "+" | "-" | "*" | "/";

export interface CrCalcOptions {
  emAsPercent?: boolean;
}

export interface CrCalcCursor {
  readonly text: string;
  at: number;
  emAsPercent: boolean;
}
