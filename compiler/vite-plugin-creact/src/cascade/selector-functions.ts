import {asArray} from "../values/lcss.js";
import {CLASS_SPECIFICITY, edit, isSelectorDrop, joinAlternative, SUPPORTED_COMBINATORS, TWO_TAGS} from "./selector-compound.js";
import {nestedContext} from "./selector-context.js";
import type {CrNthKind, CrNthTest, CrRelativeTest} from "./selector-match.js";
import {flatParse, parseComplex, selectorNodes} from "./selector-parse.js";
import type {CrComplex, CrParsed, CrPseudos, CrSelectorDrop} from "./types.js";
import type {CrNode} from "../values/types.js";

function parseSelectorList(value: unknown, pseudos: CrPseudos): CrParsed {
  return flatParse(asArray(value) ?? [], (selector) => parseComplex(selectorNodes(selector), pseudos));
}

function highest(alternatives: readonly CrComplex[]): number {
  return Math.max(0, ...alternatives.map((alternative) => alternative.specificity));
}

function distributes(complex: CrComplex, alternatives: readonly CrComplex[]): boolean {
  return complex.compounds.length === 1 || alternatives.every((alternative) => alternative.compounds.length === 1);
}

export function addMatchesAny(complex: CrComplex, selectors: unknown, weighted: boolean, pseudos: CrPseudos): CrParsed {
  const alternatives = parseSelectorList(selectors, pseudos);
  if (isSelectorDrop(alternatives)) return alternatives;

  const weight = weighted ? highest(alternatives) : 0;
  if (!distributes(complex, alternatives)) {
    const any = alternatives.map(nestedContext);

    return edit(complex, weight, (compound) => ({...compound, any: [...compound.any, any]}));
  }

  return joinPossibleAlternatives(complex, alternatives, weight);
}

function isImpossible(parsed: CrParsed): boolean {
  return isSelectorDrop(parsed) && parsed.drop === TWO_TAGS;
}

function joinPossibleAlternatives(complex: CrComplex, alternatives: readonly CrComplex[], weight: number): CrParsed {
  const joined = alternatives.map((alternative) => joinAlternative(complex, alternative, weight));
  const possible = joined.filter((parsed) => !isImpossible(parsed));
  const [first] = joined;
  if (possible.length === 0 && first !== undefined) return first;

  return flatParse(possible, (parsed) => parsed);
}

export function addNot(complex: CrComplex, part: CrNode, pseudos: CrPseudos): CrParsed {
  const alternatives = parseSelectorList(part.selectors, pseudos);
  if (isSelectorDrop(alternatives)) return {drop: `:not() argument: ${alternatives.drop}`};

  const not = alternatives.map(nestedContext);

  return edit(complex, highest(alternatives), (compound) => ({...compound, not: [...compound.not, ...not]}));
}

interface CrLeadingRelation {
  readonly rel: CrRelativeTest["rel"];
  readonly rest: readonly CrNode[];
}

function withoutScope(parts: readonly CrNode[]): readonly CrNode[] {
  const first = parts[0];

  return first?.type === "pseudo-class" && first.kind === "scope" ? parts.slice(1) : parts;
}

function leadingRelation(parts: readonly CrNode[]): CrLeadingRelation | CrSelectorDrop {
  const rest = withoutScope(parts);
  const first = rest[0];
  if (first?.type !== "combinator") return {rel: "desc", rest};

  const combinator = SUPPORTED_COMBINATORS[String(first.value)];
  if (!combinator) return {drop: `:has() combinator "${String(first.value)}" not supported`};

  return {rel: combinator === "descendant" ? "desc" : combinator, rest: rest.slice(1)};
}

interface CrRelative {
  readonly test: CrRelativeTest;
  readonly specificity: number;
}

function relativeOf(parts: readonly CrNode[], pseudos: CrPseudos): CrRelative | CrSelectorDrop {
  const relation = leadingRelation(parts);
  if (isSelectorDrop(relation)) return relation;

  if (relation.rest.some((part) => part.type === "combinator")) {
    return {drop: ":has() with more than one compound is not supported"};
  }

  const parsed = parseComplex(relation.rest, pseudos);
  if (isSelectorDrop(parsed)) return {drop: `:has() argument: ${parsed.drop}`};

  const [only, ...rest] = parsed;
  if (only === undefined || rest.length > 0) return {drop: ":has() argument expands to several selectors"};

  return {test: {rel: relation.rel, sel: nestedContext(only)}, specificity: only.specificity};
}

export function addHas(complex: CrComplex, part: CrNode, pseudos: CrPseudos): CrParsed {
  const tests: CrRelativeTest[] = [];
  let weight = 0;
  for (const selector of asArray(part.selectors) ?? []) {
    const relative = relativeOf(selectorNodes(selector), pseudos);
    if (isSelectorDrop(relative)) return relative;

    tests.push(relative.test);
    weight = Math.max(weight, relative.specificity);
  }

  if (tests.length > 1) {
    const any = tests.map((test) => ({is: {has: [test]}}));

    return edit(complex, weight, (compound) => ({...compound, any: [...compound.any, any]}));
  }

  return edit(complex, weight, (compound) => ({...compound, has: [...compound.has, ...tests]}));
}

export function addNth(complex: CrComplex, part: CrNode, nth: CrNthKind, pseudos: CrPseudos): CrParsed {
  const a = typeof part.a === "number" ? part.a : 0;
  const b = typeof part.b === "number" ? part.b : 0;
  const of = part.of == null ? [] : parseSelectorList(part.of, pseudos);
  if (isSelectorDrop(of)) return {drop: `:nth-*(of S) argument: ${of.drop}`};

  const test: CrNthTest = part.of == null ? {nth, a, b} : {nth, a, b, of: of.map(nestedContext)};
  const weight = CLASS_SPECIFICITY + highest(of);

  return edit(complex, weight, (compound) => ({...compound, pseudo: [...compound.pseudo, test]}));
}
