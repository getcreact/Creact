import {asArray, asObject} from "../values/lcss.js";
import {addAttribute, addClass, addCombinator, addType, CLASS_SPECIFICITY, emptyCompound, ID_SPECIFICITY, isSelectorDrop, SUPPORTED_COMBINATORS} from "./selector-compound.js";
import type {CrAttrOp, CrAttrTest} from "./selector-match.js";
import {addPseudoClass, addPseudoElement, pseudoName} from "./selector-pseudo.js";
import type {CrComplex, CrParsed, CrPseudos, CrSelectorDrop} from "./types.js";
import type {CrNode} from "../values/types.js";

const ATTR_OPERATORS: Readonly<Record<string, CrAttrOp>> = {
  equal: "=",
  includes: "~=",
  "dash-match": "|=",
  prefix: "^=",
  suffix: "$=",
  substring: "*=",
};

export function selectorNodes(value: unknown): CrNode[] {
  return (asArray(value) ?? []).map(asObject).filter((part): part is CrNode => part != null);
}

export function flatParse<T>(items: readonly T[], parse: (item: T) => CrParsed): CrParsed {
  const out: CrComplex[] = [];
  for (const item of items) {
    const parsed = parse(item);
    if (isSelectorDrop(parsed)) return parsed;

    out.push(...parsed);
  }

  return out;
}

function attributeTest(part: CrNode): CrAttrTest | CrSelectorDrop {
  if (part.namespace != null && asObject(part.namespace)?.type !== "any") {
    return {drop: "namespaced attribute selector"};
  }

  const name = String(part.name).toLowerCase();
  const operation = asObject(part.operation);
  if (operation == null) return [name];

  const operator = ATTR_OPERATORS[String(operation.operator)];
  if (!operator) return {drop: `attribute operator "${String(operation.operator)}" not supported`};

  const value = String(operation.value ?? "");
  const insensitive = operation.caseSensitivity === "ascii-case-insensitive";

  return insensitive ? [name, operator, value, "i"] : [name, operator, value];
}

function unsupportedPart(part: CrNode): CrSelectorDrop {
  switch (part.type) {
    case "combinator":
      return {drop: `combinator "${String(part.value)}" not supported`};
    case "nesting":
      return {drop: "& nesting selector"};
    case "namespace":
      return {drop: "namespaced selector"};
    default:
      return {drop: `${String(part.type)} selector not supported`};
  }
}

function addPart(complex: CrComplex, part: CrNode, pseudos: CrPseudos): CrParsed {
  switch (part.type) {
    case "class":
      return typeof part.name === "string" ? addClass(complex, part.name) : unsupportedPart(part);
    case "id":
      return addAttribute(complex, ["id", "=", String(part.name)], ID_SPECIFICITY);
    case "type":
      return addType(complex, String(part.name));
    case "universal":
      return [complex];
    case "attribute": {
      const test = attributeTest(part);

      return isSelectorDrop(test) ? test : addAttribute(complex, test, CLASS_SPECIFICITY);
    }
    case "pseudo-class":
      return addPseudoClass(complex, part, pseudos);
    case "pseudo-element":
      return addPseudoElement(complex, pseudoName(part));
    case "namespace":
      return part.kind === "any" ? [complex] : unsupportedPart(part);
    case "combinator": {
      const combinator = SUPPORTED_COMBINATORS[String(part.value)];

      return combinator ? addCombinator(complex, combinator) : unsupportedPart(part);
    }
    default:
      return unsupportedPart(part);
  }
}

export function parseComplex(parts: readonly CrNode[], pseudos: CrPseudos): CrParsed {
  let alternatives: readonly CrComplex[] = [{compounds: [emptyCompound()], combinators: [], specificity: 0}];
  for (const part of parts) {
    const next = flatParse(alternatives, (complex) => addPart(complex, part, pseudos));
    if (isSelectorDrop(next)) return next;

    alternatives = next;
  }

  return alternatives;
}
