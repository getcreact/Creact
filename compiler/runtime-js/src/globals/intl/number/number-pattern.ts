import {affixParts} from "./number-affixes.js";
import type {Affixes, NumberLayout, SignKind} from "./types.js";
import type {Part} from "../types.js";

export interface PatternContext {
  readonly sign: Part[];
  readonly currency: string;
  readonly percentType: string;
  readonly compact: string;
}

type PatternTextType = "literal" | "compact";

const NBSP = String.fromCharCode(0xa0);
const DIGIT = /\d/;
const SYMBOL_OR_SPACE = /[\p{S}\s]/u;
const NON_SPACE = /\S/;

export function expandPattern(pattern: string, context: PatternContext): Affixes {
  const prefix: Part[] = [];
  const suffix: Part[] = [];
  let target = prefix;
  let text = "";
  const flush = (type: PatternTextType) => {
    if (!text) return;
    if (type === "literal") target.push({type, value: text});
    else target.push(...affixParts(text, type));
    text = "";
  };
  const walk = (source: string, textType: PatternTextType) => {
    for (let index = 0; index < source.length; index++) {
      const char = source.charAt(index);
      if (textType === "literal" && source.startsWith("{0}", index)) {
        flush(textType);
        if (context.compact) walk(context.compact, "compact");
        else target = suffix;
        index += 2;
      } else if (textType === "compact" && char === "0") {
        flush(textType);
        while (source[index + 1] === "0") index++;
        target = suffix;
      } else if (char === "-") {
        flush(textType);
        target.push(...context.sign);
      } else if (char === "%") {
        flush(textType);
        target.push({type: context.percentType, value: "%"});
      } else if (char === "¤") {
        flush(textType);
        target.push({type: "currency", value: context.currency});
      } else {
        text += char;
      }
    }
    flush(textType);
  };
  walk(pattern, "literal");

  return [prefix, suffix];
}

export function signedPattern(spec: string, kind: SignKind, approximate: boolean): {pattern: string; signed: boolean} {
  const [positive = "", negativeSpec] = spec.split(";");
  if (kind === "" && !approximate) return {pattern: positive, signed: false};
  const negative = negativeSpec ?? `-${positive}`;
  if (negative.includes("-")) return {pattern: negative, signed: true};
  if (kind === "-") return {pattern: negative, signed: false};

  return {pattern: `-${positive}`, signed: true};
}

export function signParts(layout: NumberLayout, kind: SignKind, approximate: boolean): Part[] {
  const {symbols} = layout.data;
  const out: Part[] = [];
  if (approximate) out.push({type: "approximatelySign", value: symbols.approximately});
  if (kind === "-") out.push({type: "minusSign", value: symbols.minus});
  else if (kind === "+") out.push({type: "plusSign", value: symbols.plus});

  return out;
}

export function addCurrencySpacing([prefix, suffix]: Affixes, core: readonly Part[]): void {
  const before = prefix[prefix.length - 1];
  if (before?.type === "currency" && DIGIT.test(core[0]?.value[0] ?? "") && !SYMBOL_OR_SPACE.test(before.value.slice(-1))) {
    prefix.push({type: "literal", value: NBSP});
  }
  const after = suffix[0];
  if (after?.type === "currency" && DIGIT.test(core[core.length - 1]?.value.slice(-1) ?? "") && !SYMBOL_OR_SPACE.test(after.value[0] ?? "")) {
    suffix.unshift({type: "literal", value: NBSP});
  }
}

function retypeCompactLiterals(parts: readonly Part[]): Part[] {
  return parts.flatMap((part) => (part.type === "literal" && NON_SPACE.test(part.value) ? affixParts(part.value, "compact") : [part]));
}

export function retypeCompactText([prefix, suffix]: Affixes): Affixes {
  return [retypeCompactLiterals(prefix), retypeCompactLiterals(suffix)];
}
