import {cachedLookup, isRegionalIndicator, RE_ALPHABETIC, RE_FORMAT, RE_NUMERIC, RE_PICT} from "./unicode.js";
import {WordBreak} from "./types.js";

const RE_MIDNUMLET = /[.‘’․﹒＇．]/u;
const RE_MIDLETTER = /[:··՟״‧︓﹕：]/u;
const RE_MIDNUM = /[,;;։،؍٬߸⁄﹐﹔，；]/u;
const RE_WORD_EXTEND = /[\p{Grapheme_Extend}\p{Mc}\p{Emoji_Modifier}]/u;
const RE_WSEG = /[   -  -  　]/u;
const RE_KATAKANA = /\p{Script=Katakana}/u;
const RE_KANA_MARK = /[〱-〵゛゜゠]/u;
const RE_HAN_SIGN = /[⺀-⻿⼀-⿟\u{16FE2}\u{16FE3}\u{16FF0}\u{16FF1}]/u;
const RE_WORD_NUMERIC = /[؀-؅٫۝࢐࢑࣢\u{110BD}\u{110CD}]/u;
const RE_HIRAGANA = /\p{Script=Hiragana}/u;
const RE_IDEO = /[\p{Ideographic}\p{Script=Han}]/u;
const RE_HEBREW = /\p{Script=Hebrew}/u;
const RE_LO = /\p{Lo}/u;
const RE_ENL = /[\p{Pc} ]/u;
const RE_COMPLEX = /[\p{Script=Thai}\p{Script=Lao}\p{Script=Myanmar}\p{Script=Khmer}\p{Script=Tai_Le}\p{Script=New_Tai_Lue}\p{Script=Tai_Tham}\p{Script=Tai_Viet}\p{Script=Ahom}]/u;
const RE_COMPLEX_EXTRA = /[႞႟᧚᧞᧟᪠-᪭꩷-꩹꫞꫟\u{1173A}\u{1173B}\u{1173F}]/u;
const RE_LETTER = /\p{L}/u;
const RE_ALETTER_EXTRA = /[˂-˅˒-˗˞˟˥-˫˭˯-˿՚-՜՞֊׳꜈-꜖꜠꜡꞉꞊꭛]/u;

export const WORD_BREAK_MASK = 0x1f;
export const PICTOGRAPHIC_FLAG = 0x20;

function controlBreak(codePoint: number): WordBreak | undefined {
  if (codePoint === 0x0d) return WordBreak.CarriageReturn;
  if (codePoint === 0x0a) return WordBreak.LineFeed;
  if (codePoint === 0x0b || codePoint === 0x0c || codePoint === 0x85 || codePoint === 0x2028 || codePoint === 0x2029) return WordBreak.Newline;
  if (codePoint === 0x200d) return WordBreak.ZeroWidthJoiner;
  if (codePoint === 0x27) return WordBreak.SingleQuote;
  if (codePoint === 0x22) return WordBreak.DoubleQuote;
  if (isRegionalIndicator(codePoint)) return WordBreak.RegionalIndicator;

  return undefined;
}

function punctuationBreak(codePoint: number, character: string): WordBreak | undefined {
  if (RE_MIDNUMLET.test(character)) return WordBreak.MidNumLet;
  if (RE_MIDLETTER.test(character)) return WordBreak.MidLetter;
  if (RE_MIDNUM.test(character)) return WordBreak.MidNum;
  if (RE_HAN_SIGN.test(character)) return WordBreak.Other;
  if (codePoint === 0x070f) return WordBreak.ALetter;
  if (RE_WORD_EXTEND.test(character)) return WordBreak.Extend;
  if (RE_WORD_NUMERIC.test(character)) return WordBreak.Numeric;
  if (RE_FORMAT.test(character)) return codePoint === 0x200b ? WordBreak.Other : WordBreak.Format;
  if (RE_WSEG.test(character)) return WordBreak.WSegSpace;

  return undefined;
}

function eastAsianBreak(codePoint: number, character: string): WordBreak | undefined {
  if (codePoint >= 0xac00 && codePoint <= 0xd7a3) return WordBreak.Hangul;
  if (codePoint === 0x30fc || codePoint === 0xff70) return WordBreak.ProlongedSound;
  if (RE_KANA_MARK.test(character)) return WordBreak.KanaMark;
  if (RE_KATAKANA.test(character)) return WordBreak.Katakana;
  if (RE_HIRAGANA.test(character)) return WordBreak.Hiragana;
  if (RE_IDEO.test(character)) return WordBreak.Ideographic;

  return undefined;
}

function letterBreak(character: string): WordBreak {
  if (RE_HEBREW.test(character) && RE_LO.test(character)) return WordBreak.HebrewLetter;
  if (RE_NUMERIC.test(character)) return WordBreak.Numeric;
  if (RE_ENL.test(character)) return WordBreak.ExtendNumLet;
  if (RE_COMPLEX.test(character) && (RE_LETTER.test(character) || RE_COMPLEX_EXTRA.test(character))) return WordBreak.ALetter;
  if (RE_ALPHABETIC.test(character) || RE_ALETTER_EXTRA.test(character)) return WordBreak.ALetter;

  return WordBreak.Other;
}

function wordBreakOf(codePoint: number, character: string): WordBreak {
  return controlBreak(codePoint) ?? punctuationBreak(codePoint, character) ?? eastAsianBreak(codePoint, character) ?? letterBreak(character);
}

export const wordBreak = cachedLookup((codePoint) => {
  const character = String.fromCodePoint(codePoint);

  return wordBreakOf(codePoint, character) | (RE_PICT.test(character) ? PICTOGRAPHIC_FLAG : 0);
});

export function isNewline(kind: number): boolean {
  return kind === WordBreak.CarriageReturn || kind === WordBreak.LineFeed || kind === WordBreak.Newline;
}

export function isAHLetter(kind: number): boolean {
  return kind === WordBreak.ALetter || kind === WordBreak.HebrewLetter;
}

export function isMidLetterQ(kind: number): boolean {
  return kind === WordBreak.MidLetter || kind === WordBreak.MidNumLet || kind === WordBreak.SingleQuote;
}

export function isMidNumQ(kind: number): boolean {
  return kind === WordBreak.MidNum || kind === WordBreak.MidNumLet || kind === WordBreak.SingleQuote;
}

export function isKatakana(kind: number): boolean {
  return kind === WordBreak.Katakana || kind === WordBreak.KanaMark || kind === WordBreak.ProlongedSound;
}

export function isWordLike(kind: number): boolean {
  return isAHLetter(kind) || kind === WordBreak.Numeric || isKatakana(kind) || kind === WordBreak.Hiragana || kind === WordBreak.Ideographic || kind === WordBreak.Hangul;
}
