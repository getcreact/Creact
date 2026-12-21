import {CaseLevel, type CollationElements, CollationGroup, Tertiary} from "./types.js";
import {COMMON, plainElement, STEP} from "./weights.js";

const KANA_ITERATION = 0x309d;
const KATAKANA_ITERATION = 0x30fd;
const PROLONGED_SOUND = 0x30fc;
const REPEAT_PRIMARY = (0x3041 - 3) * STEP;
const KATAKANA_OFFSET = 0x60;

const SMALL_KANA: Readonly<Record<string, string>> = {
  ぁ: "あ",
  ぃ: "い",
  ぅ: "う",
  ぇ: "え",
  ぉ: "お",
  っ: "つ",
  ゃ: "や",
  ゅ: "ゆ",
  ょ: "よ",
  ゎ: "わ",
  ゕ: "か",
  ゖ: "け",
};

const VOWEL_ROWS = ["あかさたなはまやらわ", "いきしちにひみりゐ", "うくすつぬふむゆる", "えけせてねへめれゑ", "おこそとのほもよろを"];

export function isKana(codePoint: number): boolean {
  if (codePoint >= 0x3041 && codePoint <= 0x3096) return true;

  return codePoint >= 0x309d && codePoint <= 0x30ff && codePoint !== 0x30a0 && codePoint !== 0x30fb;
}

export function isHalfWidthKana(codePoint: number): boolean {
  return codePoint >= 0xff66 && codePoint <= 0xff9d;
}

function kanaTertiary(halfWidth: boolean, katakana: boolean, small: boolean): number {
  if (halfWidth) return 5;

  return (katakana ? 3 : 1) + (small ? 0 : 1);
}

export function kanaElements(codePoint: number, halfWidth: boolean): CollationElements {
  if (codePoint === KANA_ITERATION) return plainElement(CollationGroup.Kana, REPEAT_PRIMARY);
  if (codePoint === PROLONGED_SOUND) return plainElement(CollationGroup.Kana, REPEAT_PRIMARY + STEP);
  if (codePoint === KATAKANA_ITERATION) return plainElement(CollationGroup.Kana, REPEAT_PRIMARY + 2 * STEP);

  const katakana = codePoint >= 0x30a1 && codePoint <= 0x30f6;
  const hiragana = String.fromCharCode(katakana ? codePoint - KATAKANA_OFFSET : codePoint);
  const large = SMALL_KANA[hiragana];
  const base = (large ?? hiragana).charCodeAt(0);
  const small = large !== undefined;

  return [CollationGroup.Kana, base * STEP, COMMON, kanaTertiary(halfWidth, katakana, small), small ? CaseLevel.Lower : CaseLevel.Upper];
}

function kanaVowel(base: number): number {
  const kana = String.fromCharCode(base);
  for (const row of VOWEL_ROWS) if (row.includes(kana)) return row.charCodeAt(0);

  return 0;
}

function repeatedKana(repeats: boolean, lastKana: number): number {
  if (lastKana === 0) return 0;

  return repeats ? lastKana : kanaVowel(lastKana);
}

export function appendJapaneseKana(unit: number, elements: CollationElements, lastKana: number, out: number[]): number {
  const repeats = unit === KANA_ITERATION || unit === KATAKANA_ITERATION;
  if (repeats || unit === PROLONGED_SOUND) {
    const base = repeatedKana(repeats, lastKana);
    out.push(CollationGroup.Kana, base ? base * STEP : REPEAT_PRIMARY, COMMON, Tertiary.Lower, CaseLevel.Lower);

    return base ? lastKana : 0;
  }

  const [, primary = 0, , , caseLevel = CaseLevel.Lower] = elements;
  out.push(CollationGroup.Kana, primary, COMMON, caseLevel === CaseLevel.Lower ? 2 : 3, caseLevel);

  return primary / STEP;
}
