import type {CrAttrTest, CrNthTest, CrPseudoTest} from "./selector-match.js";
import type {CrCombinator, CrComplex, CrCompound} from "./types.js";

const CONTEXT_KEY_PREFIX = "&";

const KEY_SPECIAL_CHARS = /[\\.:>*\s]/g;

const COMBINATOR_TEXT: Readonly<Record<CrCombinator, string>> = {
  descendant: " ",
  child: " > ",
  next: " + ",
  sibling: " ~ ",
};

function escapeClass(name: string): string {
  return name.replace(KEY_SPECIAL_CHARS, (special) => `\\${special}`);
}

function attrText(test: CrAttrTest): string {
  if (test.length === 1) return `[${test[0]}]`;

  const [name, operator, value, insensitive] = test;

  return `[${name}${operator}${JSON.stringify(value)}${insensitive ? " i" : ""}]`;
}

function anPlusBText(a: number, b: number): string {
  if (a === 0) return `${b}`;

  const step = a === 1 ? "n" : a === -1 ? "-n" : `${a}n`;
  if (b === 0) return step;

  return b > 0 ? `${step}+${b}` : `${step}${b}`;
}

function nthText({nth, a, b, of}: CrNthTest): string {
  const ofText = of ? ` of ${JSON.stringify(of)}` : "";

  return `:nth-${nth}(${anPlusBText(a, b)}${ofText})`;
}

function pseudoText(test: CrPseudoTest): string {
  return typeof test === "string" ? `:${test}` : nthText(test);
}

function compoundText(compound: CrCompound): string {
  const text = [
    compound.root ? ":root" : "",
    compound.tag ?? "",
    ...compound.classes.map((name) => `.${escapeClass(name)}`),
    ...compound.attrs.map(attrText),
    ...compound.states.map((state) => `:${state}`),
    ...compound.pseudo.map(pseudoText),
    ...compound.not.map((context) => `:not(${JSON.stringify(context)})`),
    ...compound.any.map((contexts) => `:is(${JSON.stringify(contexts)})`),
    ...compound.has.map((test) => `:has(${JSON.stringify(test)})`),
    compound.element ? `::${compound.element}` : "",
  ].join("");

  return text.length === 0 ? "*" : text;
}

function complexText({compounds, combinators}: CrComplex): string {
  return compounds
    .map((compound, index) => {
      const combinator = combinators[index - 1];

      return `${combinator ? COMBINATOR_TEXT[combinator] : ""}${compoundText(compound)}`;
    })
    .join("");
}

export function contextKey(complex: CrComplex): string {
  const text = complexText(complex);

  return text.startsWith(".") ? text : `${CONTEXT_KEY_PREFIX}${text}`;
}
