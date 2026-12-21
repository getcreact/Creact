import {SHORTHAND_LONGHANDS} from "../prop-order.js";
import {splitTopLevelSpaces} from "./text-scan.js";
import {PX_RE} from "./css-lengths.js";
import coerceCssValue from "./value-coercion.js";

type CrSplitter = (tokens: readonly string[]) => string[] | null;

const BORDER_STYLES: ReadonlySet<string> = new Set(["none", "hidden", "solid", "dashed", "dotted", "double", "groove", "ridge", "inset", "outset"]);

const BORDER_WIDTH_KEYWORDS: ReadonlySet<string> = new Set(["thin", "medium", "thick"]);

const FLEX_DIRECTIONS: ReadonlySet<string> = new Set(["row", "row-reverse", "column", "column-reverse"]);

const FLEX_KEYWORDS: Readonly<Record<string, readonly string[]>> = {
  none: ["0", "0", "auto"],
  auto: ["1", "1", "auto"],
  initial: ["0", "1", "auto"],
};

const NUMBER_RE = /^-?\d*\.?\d+$/;

const BOX_POSITIONS: readonly (readonly number[])[] = [
  [0, 0, 0, 0],
  [0, 1, 0, 1],
  [0, 1, 2, 1],
  [0, 1, 2, 3],
];

function box(tokens: readonly string[]): string[] | null {
  const positions = BOX_POSITIONS[tokens.length - 1];

  return positions ? positions.map((i) => tokens[i]) : null;
}

function pair(tokens: readonly string[]): string[] | null {
  if (tokens.length === 1) return [tokens[0], tokens[0]];

  return tokens.length === 2 ? [...tokens] : null;
}

function isBorderWidth(token: string): boolean {
  return PX_RE.test(token) || NUMBER_RE.test(token) || BORDER_WIDTH_KEYWORDS.has(token);
}

function widthStyleColor(tokens: readonly string[]): string[] | null {
  const out: string[] = ["", "", ""];
  const colors: string[] = [];
  for (const token of tokens) {
    const lower = token.toLowerCase();
    if (!out[0] && isBorderWidth(lower)) out[0] = token;
    else if (!out[1] && BORDER_STYLES.has(lower)) out[1] = lower;
    else colors.push(token);
  }

  out[2] = colors.join(" ");

  return out.some(Boolean) ? out : null;
}

function flowOrder(tokens: readonly string[]): string[] | null {
  const out = ["", ""];
  for (const token of tokens) out[FLEX_DIRECTIONS.has(token) ? 0 : 1] = token;

  return out;
}

function flexParts(tokens: readonly string[]): string[] | null {
  const keyword = tokens.length === 1 ? FLEX_KEYWORDS[tokens[0]] : undefined;
  if (keyword) return [...keyword];

  const [grow, second, third] = tokens;
  if (grow === undefined) return null;

  if (!NUMBER_RE.test(grow)) return second === undefined ? ["1", "1", grow] : null;

  if (second === undefined) return [grow, "1", "0%"];

  if (!NUMBER_RE.test(second)) return [grow, "1", second];

  return [grow, second, third ?? "0%"];
}

function backgroundLayer(tokens: readonly string[]): string[] | null {
  const text = tokens.join(" ");
  const isImage = tokens.length === 1 && text.includes("gradient(");

  return isImage ? ["", text] : [text, ""];
}

const SPLITTERS: Readonly<Record<string, CrSplitter>> = {
  padding: box,
  margin: box,
  inset: box,
  borderWidth: box,
  borderColor: box,
  gap: pair,
  overflow: pair,
  placeContent: pair,
  placeItems: pair,
  placeSelf: pair,
  border: widthStyleColor,
  borderTop: widthStyleColor,
  borderRight: widthStyleColor,
  borderBottom: widthStyleColor,
  borderLeft: widthStyleColor,
  outline: widthStyleColor,
  flexFlow: flowOrder,
  flex: flexParts,
  background: backgroundLayer,
};

export const SPLIT_SHORTHANDS: readonly string[] = Object.keys(SPLITTERS);

export function isSplitShorthand(key: string): boolean {
  return Object.prototype.hasOwnProperty.call(SPLITTERS, key);
}

function coerceLonghand(key: string, part: string): unknown {
  return NUMBER_RE.test(part) ? Number(part) : coerceCssValue(key, part);
}

export function splitShorthand(key: string, value: string): Record<string, unknown> | null {
  const splitter = SPLITTERS[key];
  const longhands = SHORTHAND_LONGHANDS[key];
  if (!splitter || !longhands) return null;

  const parts = splitter(splitTopLevelSpaces(value.trim()));
  if (!parts) return null;

  const out: Record<string, unknown> = {};
  parts.forEach((part, i) => {
    if (part.length === 0) return;

    const coerced = coerceLonghand(longhands[i], part);
    if (coerced !== undefined) out[longhands[i]] = coerced;
  });

  return out;
}
