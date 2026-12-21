export type CrAttrOp = "=" | "~=" | "|=" | "^=" | "$=" | "*=";

export type CrAttrTest = readonly [name: string] | readonly [string, CrAttrOp, string, "i"?];

export type CrNthKind = "child" | "last-child" | "of-type" | "last-of-type";

export interface CrNthTest {
  readonly nth: CrNthKind;
  readonly a: number;
  readonly b: number;
  readonly of?: readonly CrSelectorContext[];
}

export type CrPseudoTest = string | CrNthTest;

type CrRelation = "next" | "sibling";

export interface CrRelativeTest {
  readonly rel: "child" | "desc" | CrRelation;
  readonly sel: CrSelectorContext;
}

export interface CrCompoundTest {
  tag?: string;
  state?: string;
  states?: readonly string[];
  attrs?: readonly CrAttrTest[];
  pseudo?: readonly CrPseudoTest[];
  not?: readonly CrSelectorContext[];
  any?: readonly (readonly CrSelectorContext[])[];
  has?: readonly CrRelativeTest[];
  root?: true;
}

export interface CrAncestorStep extends CrCompoundTest {
  classes: readonly string[];
  child?: true;
  rel?: CrRelation;
}

export interface CrSelectorContext {
  self?: readonly string[];
  is?: CrCompoundTest;
  up?: readonly CrAncestorStep[];
}
