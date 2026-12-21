import type {Declaration, KeyframesRule, Rule, Selector, TokenOrValue} from "lightningcss";

import type {CrDropCategory, CrUnitConverter, CrVariantPseudo} from "../types.js";
import type {CrAttrTest, CrPseudoTest, CrRelativeTest, CrSelectorContext} from "./selector-match.js";

export interface CrSourceSite {
  file: string;
  line?: number;
  column?: number;
  selector?: string;
  declaration?: string;
  property?: string;
}

export interface CrRuleLoc {
  line: number;
  column: number;
}

export type CrDeclarationsOwner = "style" | "nested-declarations";

export type CrMediaRule = Extract<Rule, {type: "media"}>["value"];

export type CrKeyframesRule = Extract<Rule, {type: "keyframes"}>["value"];

export interface CrPriority {
  readonly important: boolean;
  readonly layerRank: number;
  readonly specificity: number;
  readonly rule: number;
  readonly order: number;
}

export type CrCombinator = "descendant" | "child" | "next" | "sibling";

export type CrPseudoElement = "placeholder" | "selection";

export type CrPseudos = ReadonlySet<CrVariantPseudo>;

export interface CrCompound {
  readonly classes: readonly string[];
  readonly tag: string | null;
  readonly states: readonly string[];
  readonly attrs: readonly CrAttrTest[];
  readonly pseudo: readonly CrPseudoTest[];
  readonly not: readonly CrSelectorContext[];
  readonly any: readonly (readonly CrSelectorContext[])[];
  readonly has: readonly CrRelativeTest[];
  readonly root: boolean;
  readonly element: CrPseudoElement | null;
}

export interface CrComplex {
  readonly compounds: readonly CrCompound[];
  readonly combinators: readonly CrCombinator[];
  readonly specificity: number;
}

export interface CrSelectorDrop {
  readonly drop: string;
  readonly generated?: true;
}

export type CrParsed = readonly CrComplex[] | CrSelectorDrop;

export type CrInheritedScope = "root" | "body";

export type CrSelectorTarget =
  | {kind: "class"; key: string; baseKey: string | null; specificity: number}
  | {
      kind: "context";
      key: string;
      target: string;
      when: CrSelectorContext;
      specificity: number;
      element?: CrPseudoElement;
    }
  | {kind: "inherited"; scope: CrInheritedScope; specificity: number}
  | {kind: "universal"; specificity: 0}
  | {kind: "drop"; reason: string; namesClass: boolean; generated?: true};

export interface CrRange {
  readonly minWidth?: number;
  readonly maxWidth?: number;
  readonly minHeight?: number;
  readonly maxHeight?: number;
  readonly features?: readonly string[];
}

export type CrCondition = readonly CrRange[];

export type CrBound = Exclude<keyof CrRange, "features">;

export type CrMatchedTarget = Exclude<CrSelectorTarget, {kind: "drop"}>;

export interface CrNestedSelector {
  readonly selector: Selector;
  readonly boost: number;
}

export interface CrSheetEnv {
  readonly conv: CrUnitConverter;
  readonly variantPseudos: ReadonlySet<CrVariantPseudo>;
}

export interface CrDeclarationEntry {
  readonly decl: Declaration;
  readonly important: boolean;
}

export interface CrStyleRecord {
  readonly targets: readonly CrMatchedTarget[];
  readonly condition: CrCondition;
  readonly layer: string;
  readonly declarations: readonly CrDeclarationEntry[];
  readonly conv: CrUnitConverter;
  readonly starting: boolean;
}

export interface CrKeyframesRecord {
  readonly name: string;
  readonly rule: KeyframesRule;
  readonly layer: string;
}

interface CrPropertyRecord {
  readonly name: string;
  readonly initial: TokenOrValue[] | null;
  readonly inherits: boolean;
}

export type CrFindingKind = "dropped" | "approximated" | "not-implemented";

export interface CrFinding {
  readonly site: CrSourceSite;
  readonly kind: CrFindingKind;
  readonly category: CrDropCategory | null;
  readonly detail: string;
  readonly subject?: string;
}

export interface CrSheetNote {
  readonly message: string;
  readonly category: CrDropCategory | null;
  readonly kind?: CrFindingKind;
  readonly site?: CrSourceSite;
  readonly subject?: string;
}

export interface CrParsedSheet {
  readonly id: string;
  readonly styles: CrStyleRecord[];
  readonly keyframes: CrKeyframesRecord[];
  readonly properties: CrPropertyRecord[];
  readonly layers: string[];
  readonly notes: CrSheetNote[];
}

export type CrIsDeferredVar = (name: string) => boolean;

export interface CrVarItem {
  readonly name: string;
  readonly tokens: TokenOrValue[];
  readonly priority: CrPriority;
  readonly condition: CrCondition;
}

export interface CrVarItems {
  readonly initial: Map<string, TokenOrValue[]>;
  readonly inherited: Record<CrInheritedScope, CrVarItem[]>;
  readonly universal: CrVarItem[];
  readonly byKey: Map<string, CrVarItem[]>;
  readonly local: Set<string>;
}
