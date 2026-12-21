import type {CrAttrTest} from "./selector-match.js";
import type {CrCombinator, CrComplex, CrCompound, CrParsed, CrSelectorDrop} from "./types.js";

export const ID_SPECIFICITY = 10000;

export const CLASS_SPECIFICITY = 100;

export const TYPE_SPECIFICITY = 1;

export const SUPPORTED_COMBINATORS: Readonly<Record<string, CrCombinator>> = {
  descendant: "descendant",
  child: "child",
  "next-sibling": "next",
  "later-sibling": "sibling",
};

const ROOT_TAGS: ReadonlySet<string> = new Set(["html", "body"]);

const AFTER_ELEMENT = "selector continues after a pseudo-element";

export const TWO_TAGS = "compound names two element types";

export function isSelectorDrop(value: unknown): value is CrSelectorDrop {
  return typeof value === "object" && value !== null && "drop" in value;
}

export function emptyCompound(): CrCompound {
  return {
    classes: [],
    tag: null,
    states: [],
    attrs: [],
    pseudo: [],
    not: [],
    any: [],
    has: [],
    root: false,
    element: null,
  };
}

export function subjectOf(complex: CrComplex): CrCompound {
  return complex.compounds.at(-1) ?? emptyCompound();
}

function withLast(complex: CrComplex, last: CrCompound, extra: number): CrComplex {
  return {
    compounds: [...complex.compounds.slice(0, -1), last],
    combinators: complex.combinators,
    specificity: complex.specificity + extra,
  };
}

export function edit(complex: CrComplex, extra: number, change: (compound: CrCompound) => CrCompound): CrParsed {
  const last = subjectOf(complex);
  if (last.element) return {drop: AFTER_ELEMENT};

  return [withLast(complex, change(last), extra)];
}

export function union(first: readonly string[], second: readonly string[]): string[] {
  return [...new Set([...first, ...second])];
}

export function unionJson<T>(first: readonly T[], second: readonly T[]): T[] {
  const seen = new Set(first.map((item) => JSON.stringify(item)));

  return [...first, ...second.filter((item) => !seen.has(JSON.stringify(item)))];
}

function mergeCompounds(a: CrCompound, b: CrCompound): CrCompound | CrSelectorDrop {
  if (a.tag !== null && b.tag !== null && a.tag !== b.tag) return {drop: TWO_TAGS};

  if (a.element || b.element) return {drop: ":is()/:where() around a pseudo-element"};

  return {
    classes: union(a.classes, b.classes),
    tag: a.tag ?? b.tag,
    states: union(a.states, b.states),
    attrs: unionJson(a.attrs, b.attrs),
    pseudo: unionJson(a.pseudo, b.pseudo),
    not: unionJson(a.not, b.not),
    any: unionJson(a.any, b.any),
    has: unionJson(a.has, b.has),
    root: a.root || b.root,
    element: null,
  };
}

export function joinAlternative(complex: CrComplex, alternative: CrComplex, extra: number): CrParsed {
  const merged = mergeCompounds(subjectOf(complex), subjectOf(alternative));
  if (isSelectorDrop(merged)) return merged;

  const joined = withLast(complex, merged, extra);
  if (alternative.compounds.length === 1) return [joined];

  return [{...withLast(alternative, merged, 0), specificity: joined.specificity}];
}

export function addAttribute(complex: CrComplex, test: CrAttrTest, weight: number): CrParsed {
  return edit(complex, weight, (compound) => ({...compound, attrs: unionJson(compound.attrs, [test])}));
}

export function addType(complex: CrComplex, name: string): CrParsed {
  const tag = name.toLowerCase();
  if (ROOT_TAGS.has(tag)) return edit(complex, TYPE_SPECIFICITY, (compound) => ({...compound, root: true}));

  const last = subjectOf(complex);
  if (last.tag !== null && last.tag !== tag) return {drop: TWO_TAGS};

  return edit(complex, TYPE_SPECIFICITY, (compound) => ({...compound, tag}));
}

export function addClass(complex: CrComplex, name: string): CrParsed {
  return edit(complex, CLASS_SPECIFICITY, (compound) => ({...compound, classes: [...compound.classes, name]}));
}

export function addCombinator(complex: CrComplex, combinator: CrCombinator): CrParsed {
  if (subjectOf(complex).element) return {drop: AFTER_ELEMENT};

  return [
    {
      compounds: [...complex.compounds, emptyCompound()],
      combinators: [...complex.combinators, combinator],
      specificity: complex.specificity,
    },
  ];
}
