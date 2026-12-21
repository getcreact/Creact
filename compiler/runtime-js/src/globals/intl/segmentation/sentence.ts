import {cachedLookup, RE_ALPHABETIC, RE_FORMAT, RE_NUMERIC, utf16Length} from "./unicode.js";

const RE_ATERM = /[.․﹒．]/u;
const RE_STERM = /\p{Sentence_Terminal}/u;
const RE_SCONTINUE = /[,\-:;;՝،؍߸᠂᠈–—、︐︑︓︔︱︲﹐﹑﹔﹕﹘﹣，－：；､]/u;
const RE_SENTENCE_EXTEND = /[\p{Grapheme_Extend}\p{Mc}‍]/u;
const RE_SPACE = /\p{White_Space}/u;
const RE_LOWER = /\p{Lowercase}/u;
const RE_UPPER = /[\p{Uppercase}\p{Lt}]/u;
const RE_CLOSE = /[\p{Ps}\p{Pe}\p{Pi}\p{Pf}\p{Quotation_Mark}❛-❠⸀⸁⸆-⸈⸋\u{1F676}-\u{1F678}]/u;
const RE_SENTENCE_NUMERIC = /[؀-؅٫٬۝࢐࢑࣢᧚\u{110BD}\u{110CD}]/u;
const RE_GEORGIAN_LETTER = /[ა-ჺჽ-ჿᲐ-ᲺᲽ-Ჿ]/u;

enum SentenceBreak {
  Other,
  CarriageReturn,
  LineFeed,
  Separator,
  Extend,
  Format,
  Space,
  Lower,
  Upper,
  OtherLetter,
  Numeric,
  ATerm,
  SContinue,
  STerm,
  Close,
}

enum Terminator {
  None,
  Open,
  Spaced,
}

interface SentenceUnit {
  kind: SentenceBreak;
  end: number;
}

const NONE = -1;

function sentenceBreakOf(codePoint: number): SentenceBreak {
  if (codePoint === 0x0d) return SentenceBreak.CarriageReturn;
  if (codePoint === 0x0a) return SentenceBreak.LineFeed;
  if (codePoint === 0x85 || codePoint === 0x2028 || codePoint === 0x2029) return SentenceBreak.Separator;

  const character = String.fromCodePoint(codePoint);
  if (RE_SENTENCE_EXTEND.test(character)) return SentenceBreak.Extend;
  if (RE_SENTENCE_NUMERIC.test(character)) return SentenceBreak.Numeric;
  if (RE_FORMAT.test(character) || codePoint === 0x200b) return SentenceBreak.Format;
  if (RE_SPACE.test(character)) return SentenceBreak.Space;
  if (RE_GEORGIAN_LETTER.test(character)) return SentenceBreak.OtherLetter;
  if (RE_LOWER.test(character)) return SentenceBreak.Lower;
  if (RE_UPPER.test(character)) return SentenceBreak.Upper;
  if (RE_ALPHABETIC.test(character) || codePoint === 0x05f3) return SentenceBreak.OtherLetter;
  if (RE_NUMERIC.test(character)) return SentenceBreak.Numeric;
  if (RE_ATERM.test(character)) return SentenceBreak.ATerm;
  if (RE_SCONTINUE.test(character)) return SentenceBreak.SContinue;
  if (RE_STERM.test(character)) return SentenceBreak.STerm;
  if (RE_CLOSE.test(character) && codePoint !== 0xff02 && codePoint !== 0xff07) return SentenceBreak.Close;

  return SentenceBreak.Other;
}

const sentenceBreak = cachedLookup(sentenceBreakOf);

function isParagraphSeparator(kind: number): boolean {
  return kind === SentenceBreak.Separator || kind === SentenceBreak.CarriageReturn || kind === SentenceBreak.LineFeed;
}

function isTerminator(kind: SentenceBreak): boolean {
  return kind === SentenceBreak.ATerm || kind === SentenceBreak.STerm;
}

function readUnit(text: string, start: number, unit: SentenceUnit): void {
  const codePoint = text.codePointAt(start) ?? 0;
  let end = start + utf16Length(codePoint);
  unit.kind = sentenceBreak(codePoint);
  if (!isParagraphSeparator(unit.kind)) {
    while (end < text.length) {
      const next = text.codePointAt(end) ?? 0;
      const kind = sentenceBreak(next);
      if (kind !== SentenceBreak.Extend && kind !== SentenceBreak.Format) break;
      end += utf16Length(next);
    }
  }
  unit.end = end;
}

function endsLowerSearch(kind: SentenceBreak): boolean {
  return kind === SentenceBreak.OtherLetter || kind === SentenceBreak.Upper || isTerminator(kind) || isParagraphSeparator(kind);
}

function lowerFollows(text: string, start: number): boolean {
  const unit: SentenceUnit = {kind: SentenceBreak.Other, end: start};
  let index = start;
  while (index < text.length) {
    readUnit(text, index, unit);
    if (unit.kind === SentenceBreak.Lower) return true;
    if (endsLowerSearch(unit.kind)) return false;
    index = unit.end;
  }

  return false;
}

function continuesAfterTerminator(text: string, index: number, current: SentenceBreak, terminator: Terminator, afterATerm: boolean): boolean {
  if (current === SentenceBreak.SContinue || isTerminator(current) || current === SentenceBreak.Space || isParagraphSeparator(current)) return true;
  if (terminator === Terminator.Open && current === SentenceBreak.Close) return true;

  return afterATerm && lowerFollows(text, index);
}

function keepsTogether(beforePrevious: number, previous: number, current: SentenceBreak): boolean | undefined {
  if (previous === SentenceBreak.CarriageReturn && current === SentenceBreak.LineFeed) return true;
  if (isParagraphSeparator(previous)) return false;
  if (previous === SentenceBreak.ATerm && current === SentenceBreak.Numeric) return true;
  if (previous === SentenceBreak.ATerm && current === SentenceBreak.Upper && (beforePrevious === SentenceBreak.Upper || beforePrevious === SentenceBreak.Lower)) return true;

  return undefined;
}

function nextTerminator(terminator: Terminator, current: SentenceBreak): Terminator {
  if (isTerminator(current)) return Terminator.Open;
  if (current === SentenceBreak.Close) return terminator === Terminator.Open ? Terminator.Open : Terminator.None;
  if (current === SentenceBreak.Space) return terminator !== Terminator.None ? Terminator.Spaced : Terminator.None;

  return isParagraphSeparator(current) ? terminator : Terminator.None;
}

export function sentenceEnd(text: string, start: number): number {
  const unit: SentenceUnit = {kind: SentenceBreak.Other, end: start};
  let beforePrevious = NONE;
  let previous = NONE;
  let terminator = Terminator.None;
  let afterATerm = false;
  let index = start;
  while (index < text.length) {
    readUnit(text, index, unit);
    const current = unit.kind;
    const end = unit.end;
    if (previous !== NONE) {
      const keep = keepsTogether(beforePrevious, previous, current) ?? (terminator === Terminator.None || continuesAfterTerminator(text, index, current, terminator, afterATerm));
      if (!keep) return index;
    }

    if (isTerminator(current)) afterATerm = current === SentenceBreak.ATerm;
    terminator = nextTerminator(terminator, current);
    beforePrevious = previous;
    previous = current;
    index = end;
  }

  return text.length;
}
