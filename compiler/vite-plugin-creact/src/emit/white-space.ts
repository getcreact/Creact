import {asObject} from "../values/lcss.js";
import {stripWhitespaceTokens} from "../values/tokens.js";
import {CSS_WIDE_KEYWORDS} from "./css-wide-keywords.js";
import {dropUnrecognized} from "./support.js";
import type {CrTokenEmitter} from "./types.js";
import type {CrEmitContext} from "../types.js";

export const WHITE_SPACE_COLLAPSE_PART = "_whiteSpaceCollapse";

export const TEXT_WRAP_MODE_PART = "_textWrapMode";

const COLLAPSE_VALUES: ReadonlySet<string> = new Set(["collapse", "preserve", "preserve-breaks", "break-spaces"]);

const WRAP_MODES: ReadonlySet<string> = new Set(["wrap", "nowrap"]);

const TEXT_WRAP_STYLES: ReadonlySet<string> = new Set(["auto", "balance", "pretty", "stable"]);

type CrWordsEmitter = (context: CrEmitContext, property: string, words: readonly string[] | null) => void;

interface CrTextWrapParts {
  readonly mode: string;
  readonly style: string | null;
}

export function identWords(tokens: readonly unknown[]): string[] | null {
  const words: string[] = [];
  for (const token of stripWhitespaceTokens(tokens)) {
    const node = asObject(token);
    const inner = node?.type === "token" ? asObject(node.value) : null;
    if (inner?.type !== "ident" || typeof inner.value !== "string") return null;

    words.push(inner.value.toLowerCase());
  }

  return words.length > 0 ? words : null;
}

export function singleWord(words: readonly string[] | null): string | null {
  return words?.length === 1 ? (words[0] ?? null) : null;
}

export function emitInheritedWideKeyword(context: CrEmitContext, property: string, keyword: string): void {
  if (keyword === "inherit" || keyword === "unset") return;

  context.drop("unsupported-value", `${property}: ${keyword} (an inherited property cannot be reset to its initial value)`);
}

function inheritedWordsEmitter(emit: CrWordsEmitter): CrTokenEmitter {
  return (context, property, tokens) => {
    const words = identWords(tokens);
    const word = singleWord(words);
    if (word !== null && CSS_WIDE_KEYWORDS.has(word)) emitInheritedWideKeyword(context, property, word);
    else emit(context, property, words);
  };
}

function whiteSpacePartEmitter(part: string, values: ReadonlySet<string>): CrTokenEmitter {
  return inheritedWordsEmitter((context, property, words) => {
    const word = singleWord(words);
    if (word === null || !values.has(word)) dropUnrecognized(context, property);
    else context.out[part] = word;
  });
}

function textWrapParts(words: readonly string[] | null): CrTextWrapParts | null {
  if (words == null) return null;

  const modes = words.filter((word) => WRAP_MODES.has(word));
  const styles = words.filter((word) => TEXT_WRAP_STYLES.has(word));
  const valid = modes.length <= 1 && styles.length <= 1 && modes.length + styles.length === words.length;

  return valid ? {mode: modes[0] ?? "wrap", style: styles[0] ?? null} : null;
}

function emitTextWrapWords(context: CrEmitContext, property: string, words: readonly string[] | null): void {
  const parts = textWrapParts(words);
  if (parts === null) {
    dropUnrecognized(context, property);

    return;
  }

  context.out[TEXT_WRAP_MODE_PART] = parts.mode;

  if (parts.style !== null && parts.style !== "auto") {
    context.warn(`${property}: ${parts.style} wraps like plain text (no ${parts.style} line breaking natively)`);
  }
}

export const TEXT_CUSTOM_TOKEN_EMITTERS: Readonly<Record<string, CrTokenEmitter>> = {
  "white-space-collapse": whiteSpacePartEmitter(WHITE_SPACE_COLLAPSE_PART, COLLAPSE_VALUES),
  "text-wrap-mode": whiteSpacePartEmitter(TEXT_WRAP_MODE_PART, WRAP_MODES),
  "text-wrap": inheritedWordsEmitter(emitTextWrapWords),
};
