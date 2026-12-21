import {matchContraction, reorderDiscontiguousMark} from "./contractions.js";
import {appendNumericRun} from "./digits.js";
import {appendJapaneseKana} from "./kana.js";
import rootElements from "./root.js";
import {type CollationElements, CollationGroup, type KeyOptions} from "./types.js";
import {DECIMAL_DIGIT} from "./weights.js";

const THAI_PREVOWEL = /([เ-ไເ-ໄ])([ก-ฮກ-ຮ])/g;
const THAI_PREVOWEL_TEST = /[เ-ไເ-ໄ]/;
const NON_ASCII = /[\u0080-\u{10ffff}]/u;
const asciiElementCache: (CollationElements | undefined)[] = [];

function normalizedForCollation(input: string): string {
  if (!NON_ASCII.test(input)) return input;

  const decomposed = input.normalize("NFD");

  return THAI_PREVOWEL_TEST.test(decomposed) ? decomposed.replace(THAI_PREVOWEL, "$2$1") : decomposed;
}

function characterAt(text: string, index: number, unit: number): string {
  if (unit < 0xd800 || unit > 0xdbff) return text.charAt(index);

  return String.fromCodePoint(text.codePointAt(index) ?? unit);
}

function startsDigitRun(unit: number, character: string): boolean {
  return unit < 0x80 ? unit >= 0x30 && unit <= 0x39 : DECIMAL_DIGIT.test(character);
}

function asciiElements(unit: number, character: string): CollationElements {
  let elements = asciiElementCache[unit];
  if (!elements) {
    elements = rootElements(character);
    asciiElementCache[unit] = elements;
  }

  return elements;
}

function characterElements(unit: number, character: string, japanese: boolean): CollationElements {
  if (unit < 0x80) return asciiElements(unit, character);
  if (japanese && unit >= 0xff01 && unit <= 0xff5e) return rootElements(character.normalize("NFKC"));

  return rootElements(character);
}

function appendElements(elements: CollationElements, out: number[]): void {
  for (let index = 0; index < elements.length; index++) out.push(elements[index]);
}

export default function collationElements(input: string, options: KeyOptions): CollationElements {
  const tailoring = options.tailoring;
  const out: number[] = [];
  let text = normalizedForCollation(input);
  let lastKana = 0;
  let index = 0;
  while (index < text.length) {
    const unit = text.charCodeAt(index);
    const character = characterAt(text, index, unit);
    if (tailoring.contractionStarts.has(character)) {
      text = reorderDiscontiguousMark(text, index, tailoring);
      const matched = matchContraction(text, index, tailoring, out);
      if (matched > 0) {
        index += matched;
        lastKana = 0;
        continue;
      }
    }

    if (options.numeric && startsDigitRun(unit, character)) {
      index = appendNumericRun(text, index, out);
      lastKana = 0;
      continue;
    }

    const elements = characterElements(unit, character, tailoring.japanese);
    if (tailoring.japanese && elements[0] === CollationGroup.Kana) lastKana = appendJapaneseKana(unit, elements, lastKana, out);
    else {
      appendElements(elements, out);
      if (elements.length > 0 && elements[0] !== CollationGroup.Ignorable) lastKana = 0;
    }
    index += character.length;
  }

  return out;
}
