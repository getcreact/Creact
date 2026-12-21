import {WordBreak} from "./types.js";
import {utf16Length} from "./unicode.js";
import {isAHLetter, isKatakana, isMidLetterQ, isMidNumQ, isNewline, isWordLike, PICTOGRAPHIC_FLAG, WORD_BREAK_MASK, wordBreak} from "./word-break.js";

export interface WordBoundary {
  readonly end: number;
  readonly wordLike: boolean;
}

interface WordUnit {
  kind: number;
  end: number;
  pictographic: boolean;
  endsWithJoiner: boolean;
  bare: boolean;
}

const NONE = -1;

function emptyUnit(): WordUnit {
  return {kind: WordBreak.Other, end: 0, pictographic: false, endsWithJoiner: false, bare: true};
}

function isIgnoredInsideWord(kind: number): boolean {
  return kind === WordBreak.Extend || kind === WordBreak.Format || kind === WordBreak.ZeroWidthJoiner;
}

function readUnit(text: string, start: number, unit: WordUnit): void {
  const codePoint = text.codePointAt(start) ?? 0;
  const value = wordBreak(codePoint);
  let end = start + utf16Length(codePoint);
  unit.kind = value & WORD_BREAK_MASK;
  unit.pictographic = (value & PICTOGRAPHIC_FLAG) !== 0;
  unit.endsWithJoiner = unit.kind === WordBreak.ZeroWidthJoiner;
  unit.bare = true;
  if (isNewline(unit.kind)) {
    unit.end = end;
    return;
  }

  while (end < text.length) {
    const next = text.codePointAt(end) ?? 0;
    const kind = wordBreak(next) & WORD_BREAK_MASK;
    if (!isIgnoredInsideWord(kind)) break;
    unit.endsWithJoiner = kind === WordBreak.ZeroWidthJoiner;
    unit.bare = false;
    end += utf16Length(next);
  }
  unit.end = end;
  if (unit.kind === WordBreak.Hangul && !unit.bare) unit.kind = WordBreak.Other;
}

function kindAt(text: string, index: number): number {
  if (index >= text.length) return NONE;

  const unit = emptyUnit();
  readUnit(text, index, unit);

  return unit.kind;
}

function endsWordLike(unit: WordUnit): boolean {
  return unit.bare || (unit.kind !== WordBreak.ExtendNumLet && unit.kind !== WordBreak.SingleQuote);
}

function joinsAfterLetter(text: string, previous: number, current: number, next: number): boolean {
  if (isAHLetter(current) || current === WordBreak.Numeric || current === WordBreak.ExtendNumLet) return true;
  if (previous === WordBreak.HebrewLetter && current === WordBreak.SingleQuote) return true;
  if (isMidLetterQ(current) && isAHLetter(kindAt(text, next))) return true;

  return previous === WordBreak.HebrewLetter && current === WordBreak.DoubleQuote && kindAt(text, next) === WordBreak.HebrewLetter;
}

function joinsAfterNumber(text: string, current: number, next: number): boolean {
  if (current === WordBreak.Numeric || isAHLetter(current) || current === WordBreak.ExtendNumLet) return true;

  return isMidNumQ(current) && kindAt(text, next) === WordBreak.Numeric;
}

function joinsAcrossMiddle(beforePrevious: number, previous: number, current: number): boolean {
  if (isMidLetterQ(previous) && isAHLetter(beforePrevious) && isAHLetter(current)) return true;
  if (previous === WordBreak.DoubleQuote && beforePrevious === WordBreak.HebrewLetter && current === WordBreak.HebrewLetter) return true;

  return isMidNumQ(previous) && beforePrevious === WordBreak.Numeric && current === WordBreak.Numeric;
}

function joinsKana(previous: number, current: number): boolean | undefined {
  if (isKatakana(current) && (isKatakana(previous) || previous === WordBreak.Hiragana || previous === WordBreak.Ideographic)) {
    return isKatakana(previous) || current === WordBreak.KanaMark || (current === WordBreak.ProlongedSound && previous === WordBreak.Hiragana);
  }
  if (isKatakana(previous)) return current === WordBreak.ExtendNumLet || (previous === WordBreak.KanaMark && (current === WordBreak.Hiragana || current === WordBreak.Ideographic));

  return undefined;
}

function joins(text: string, beforePrevious: number, previous: number, current: number, next: number): boolean {
  if (isAHLetter(previous)) return joinsAfterLetter(text, previous, current, next);
  if (previous === WordBreak.Numeric) return joinsAfterNumber(text, current, next);
  if (joinsAcrossMiddle(beforePrevious, previous, current)) return true;
  if (previous === WordBreak.ExtendNumLet) return current === WordBreak.ExtendNumLet || isAHLetter(current) || current === WordBreak.Numeric || isKatakana(current);

  const kana = joinsKana(previous, current);
  if (kana !== undefined) return kana;

  return (previous === WordBreak.Hiragana || previous === WordBreak.Ideographic || previous === WordBreak.Hangul) && current === previous;
}

export default function wordBoundary(text: string, start: number): WordBoundary {
  const unit = emptyUnit();
  readUnit(text, start, unit);
  let previous = unit.kind;
  let previousEndsWithJoiner = unit.endsWithJoiner;
  let previousBare = unit.bare;
  let beforePrevious = NONE;
  let regionalIndicators = previous === WordBreak.RegionalIndicator ? 1 : 0;
  let wordLike = isWordLike(previous);
  let index = unit.end;
  while (index < text.length) {
    readUnit(text, index, unit);
    const current = unit.kind;
    let keep: boolean;
    let joinedWordLike = false;
    if (previous === WordBreak.CarriageReturn) keep = current === WordBreak.LineFeed;
    else if (isNewline(previous) || isNewline(current)) keep = false;
    else if (previousEndsWithJoiner && unit.pictographic) {
      keep = true;
      joinedWordLike = isWordLike(current);
    } else if (previous === WordBreak.WSegSpace && previousBare && current === WordBreak.WSegSpace) keep = true;
    else if (previous === WordBreak.RegionalIndicator && current === WordBreak.RegionalIndicator) keep = regionalIndicators % 2 === 1;
    else {
      keep = joins(text, beforePrevious, previous, current, unit.end);
      joinedWordLike = keep && endsWordLike(unit);
    }
    if (!keep) break;

    regionalIndicators = current === WordBreak.RegionalIndicator ? regionalIndicators + 1 : 0;
    beforePrevious = previous;
    previous = current;
    previousEndsWithJoiner = unit.endsWithJoiner;
    previousBare = unit.bare;
    wordLike = joinedWordLike;
    index = unit.end;
  }

  return {end: index, wordLike};
}
