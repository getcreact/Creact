import {digitValue} from "./digits.js";
import {isHalfWidthKana, isKana, kanaElements} from "./kana.js";
import {EXPANSION_SECONDARY, MARK_WEIGHTS, ROOT_ORDER} from "./root-order.js";
import scriptGroup from "./script-group.js";
import {CaseLevel, type CollationElements, CollationGroup, Tertiary} from "./types.js";
import {COMMON, DECIMAL_DIGIT, ELEMENT_SIZE, MARK, STEP, UNLISTED, unlistedElement} from "./weights.js";

const UNKNOWN_MARK = 0x10000;
const ROOT_CACHE_LIMIT = 4096;
const COMBINING_GRAPHEME_JOINER = 0x34f;
const NEXT_LINE = 0x85;

const STROKED: Readonly<Record<string, string>> = {
  đ: "d̵",
  ħ: "h̵",
  ł: "l̵",
  ø: "o̸",
};

const EXPANSIONS: Readonly<Record<string, string>> = {ß: "ss", æ: "ae", œ: "oe"};

const ROOT_VARIANTS: Readonly<Record<string, readonly [string, number, number]>> = {
  ð: ["d", 1, 0],
  ſ: ["s", 1, 0],
  ґ: ["г", 1, 0],
  ς: ["σ", 0, 1],
};

const SCRIPT_MARK = /[ऀ-෿฀-࿿က-႟ក-៿]/;
const IGNORABLE = /^[\p{Cc}\p{Cf}\p{Variation_Selector}]$/u;
const SPACE = /^[\p{Zs}\p{Zl}\p{Zp}]$/u;
const PUNCTUATION = /^\p{P}$/u;
const CURRENCY = /^\p{Sc}$/u;
const SYMBOL = /^[\p{S}\p{N}]$/u;
const MODIFIER_SYMBOL = /^\p{Sk}$/u;
const LATIN_LETTER = /^\p{Script=Latin}$/u;
const SUPERSCRIPT = /^[ª²³¹ºʰ-ʸˠ-ˤᴬ-ᵪᵸᶛ-ᶿ⁰-ₜⱼⱽ]$/;

const rootCache = new Map<string, CollationElements>();

function secondaryElement(weight: number): CollationElements {
  return [CollationGroup.Ignorable, 0, weight, Tertiary.Lower, CaseLevel.Lower];
}

function letterPrimary(group: CollationGroup, codePoint: number): number {
  if (group === CollationGroup.Hangul) return codePoint;
  if (group === CollationGroup.Han) return codePoint >= 0x4e00 && codePoint <= 0x9fff ? codePoint : 0x2000000 + codePoint;

  return UNLISTED + codePoint * STEP;
}

function withCase(text: string, upper: boolean): string {
  return upper ? text.toUpperCase() : text;
}

function strokedElements(stroked: string, upper: boolean): CollationElements {
  const [letter = "", stroke = ""] = stroked;

  return [...rootElements(withCase(letter, upper)), ...rootElements(stroke)];
}

function expansionElements(expansion: string, upper: boolean): CollationElements {
  const [first = "", second = ""] = withCase(expansion, upper);

  return [...rootElements(first), ...secondaryElement(EXPANSION_SECONDARY), ...rootElements(second)];
}

function variantElements(variant: readonly [string, number, number], upper: boolean): CollationElements {
  const [base, secondaryDelta, tertiaryDelta] = variant;
  const [group = 0, primary = 0, secondary = 0, tertiary = 0, caseLevel = 0] = rootElements(withCase(base, upper));

  return [group, primary, secondary + secondaryDelta, tertiary + tertiaryDelta, caseLevel];
}

function decomposedElements(key: string, upper: boolean): CollationElements | undefined {
  const stroked = STROKED[key];
  if (stroked) return strokedElements(stroked, upper);

  const expansion = EXPANSIONS[key];
  if (expansion) return expansionElements(expansion, upper);

  const variant = ROOT_VARIANTS[key];

  return variant ? variantElements(variant, upper) : undefined;
}

function isIgnorable(codePoint: number, character: string): boolean {
  if (codePoint !== COMBINING_GRAPHEME_JOINER && !IGNORABLE.test(character)) return false;

  return !(codePoint >= 0x09 && codePoint <= 0x0d) && codePoint !== NEXT_LINE;
}

function markElements(character: string, codePoint: number): CollationElements {
  const weight = MARK_WEIGHTS.get(character);
  if (weight !== undefined) return secondaryElement(weight);
  if (!SCRIPT_MARK.test(character)) return secondaryElement(UNKNOWN_MARK + codePoint);

  return unlistedElement(scriptGroup(codePoint), codePoint);
}

function compatTertiary(superscript: boolean, upper: boolean): number {
  if (superscript) return upper ? Tertiary.Superscript + 1 : Tertiary.Superscript;

  return upper ? Tertiary.UpperCompat : Tertiary.Compat;
}

function compatElements(character: string, compat: string): CollationElements {
  const superscript = SUPERSCRIPT.test(character);
  const out: number[] = [];
  for (const part of compat) {
    const elements = rootElements(part);
    for (let index = 0; index < elements.length; index += ELEMENT_SIZE) {
      const group = elements[index];
      const caseLevel = elements[index + 4];
      const tertiary = group === CollationGroup.Ignorable ? elements[index + 3] : compatTertiary(superscript, caseLevel === CaseLevel.Upper);
      out.push(group, elements[index + 1], elements[index + 2], tertiary, caseLevel);
    }
  }

  return out;
}

function isPlainDigit(character: string, codePoint: number): boolean {
  return DECIMAL_DIGIT.test(character) && (codePoint < 0x80 || character.normalize("NFKD") === character);
}

function isCompatDecomposition(character: string, compat: string): boolean {
  return compat !== character && !MODIFIER_SYMBOL.test(character) && compat.charAt(0) !== " ";
}

function symbolElements(character: string, codePoint: number): CollationElements | undefined {
  if (PUNCTUATION.test(character)) return unlistedElement(CollationGroup.Punctuation, codePoint);
  if (CURRENCY.test(character)) return unlistedElement(CollationGroup.Currency, codePoint);
  if (SYMBOL.test(character)) return unlistedElement(CollationGroup.Symbol, codePoint);

  return undefined;
}

function unlistedCharacterElements(character: string, codePoint: number, tertiary: Tertiary, caseLevel: CaseLevel): CollationElements {
  if (isIgnorable(codePoint, character)) return [];
  if (MARK.test(character)) return markElements(character, codePoint);
  if (isPlainDigit(character, codePoint)) return unlistedElement(CollationGroup.Digit, digitValue(codePoint));
  if (SPACE.test(character)) return rootElements(" ");
  if (isKana(codePoint)) return kanaElements(codePoint, false);
  if (isHalfWidthKana(codePoint)) return kanaElements(character.normalize("NFKC").charCodeAt(0), true);

  const compat = character.normalize("NFKD");
  if (isCompatDecomposition(character, compat)) return compatElements(character, compat);

  const symbol = symbolElements(character, codePoint);
  if (symbol) return symbol;

  const group = LATIN_LETTER.test(character) ? CollationGroup.Latin : scriptGroup(codePoint);

  return [group, letterPrimary(group, codePoint), COMMON, tertiary, caseLevel];
}

function computeRootElements(character: string): CollationElements {
  const lower = character.toLowerCase();
  const upper = lower !== character && lower.length === character.length;
  const caseLevel = upper ? CaseLevel.Upper : CaseLevel.Lower;
  const tertiary = upper ? Tertiary.Upper : Tertiary.Lower;

  const listed = ROOT_ORDER.get(character) ?? (upper ? ROOT_ORDER.get(lower) : undefined);
  if (listed) return [listed[0], listed[1], COMMON, tertiary + listed[2], caseLevel];

  const decomposed = decomposedElements(upper ? lower : character, upper);
  if (decomposed) return decomposed;

  return unlistedCharacterElements(character, character.codePointAt(0) ?? 0, tertiary, caseLevel);
}

export default function rootElements(character: string): CollationElements {
  let elements = rootCache.get(character);
  if (!elements) {
    elements = computeRootElements(character);
    if (rootCache.size > ROOT_CACHE_LIMIT) rootCache.clear();
    rootCache.set(character, elements);
  }

  return elements;
}
