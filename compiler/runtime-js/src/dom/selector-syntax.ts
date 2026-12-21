import {CrDOMException} from "../globals/dom-exception.js";
import {isSurrogate, REPLACEMENT} from "../globals/encoding/utf8.js";
import type {CrNthTest} from "../reconciler/style/types.js";

export const IDENT = /^-?(?:[_a-zA-Z -￿]|\\(?:[0-9a-fA-F]{1,6}\s?|.))(?:[-_a-zA-Z0-9 -￿]|\\(?:[0-9a-fA-F]{1,6}\s?|.))*/;

const ESCAPE = /\\(?:([0-9a-fA-F]{1,6})\s?|(.))/g;

const NTH_FORMULA = /^([+-]?\d*)n([+-]\d+)?$|^([+-]?\d+)$/;

const MAX_CODE_POINT = 0x10ffff;

export function selectorError(selector: string, reason: string): CrDOMException {
  return new CrDOMException(`'${selector}' is not a valid selector: ${reason}`, "SyntaxError");
}

function escapedCodePoint(hex: string): string {
  const code = Number.parseInt(hex, 16);
  const valid = code > 0 && code <= MAX_CODE_POINT && !isSurrogate(code);

  return String.fromCodePoint(valid ? code : REPLACEMENT);
}

export function unescapeCss(text: string): string {
  return text.replace(ESCAPE, (_match, hex: string | undefined, char: string | undefined) => (hex === undefined ? (char ?? "") : escapedCodePoint(hex)));
}

export function splitTopLevel(text: string): string[] {
  const parts: string[] = [];
  let depth = 0;
  let quote = "";
  let start = 0;
  for (let index = 0; index < text.length; index++) {
    const char = text.charAt(index);
    if (quote) {
      if (char === "\\") index++;
      else if (char === quote) quote = "";
    } else if (char === '"' || char === "'") quote = char;
    else if (char === "(" || char === "[") depth++;
    else if (char === ")" || char === "]") depth--;
    else if (char === "," && depth === 0) {
      parts.push(text.slice(start, index));
      start = index + 1;
    }
  }

  parts.push(text.slice(start));

  return parts;
}

function nthStep(step: string): number {
  if (step === "" || step === "+") return 1;

  return step === "-" ? -1 : Number(step);
}

export function nthFormula(text: string, selector: string): Pick<CrNthTest, "a" | "b"> {
  const formula = text.trim().toLowerCase().replace(/\s+/g, "");
  if (formula === "odd") return {a: 2, b: 1};

  if (formula === "even") return {a: 2, b: 0};

  const match = NTH_FORMULA.exec(formula);
  if (!match) throw selectorError(selector, `bad An+B '${text}'`);

  const [, step = "", offset, constant] = match;
  if (constant !== undefined) return {a: 0, b: Number(constant)};

  return {a: nthStep(step), b: offset ? Number(offset) : 0};
}
