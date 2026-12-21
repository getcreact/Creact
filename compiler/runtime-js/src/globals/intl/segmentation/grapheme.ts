import {cachedLookup, isRegionalIndicator, RE_PICT, utf16Length} from "./unicode.js";

const RE_EXTEND = /[\p{Grapheme_Extend}\p{Emoji_Modifier}]/u;
const RE_CONTROL = /[\p{Cc}\p{Cf}\p{Zl}\p{Zp}]/u;
const RE_UNASSIGNED = /\p{Cn}/u;
const RE_IGNORABLE = /\p{Default_Ignorable_Code_Point}/u;
const RE_MC = /\p{Mc}/u;
const RE_PREPEND = /[؀-؅۝܏࢐࢑࣢ൎ\u{110BD}\u{110CD}\u{111C2}\u{111C3}\u{113D1}\u{1193F}\u{11941}\u{11A3A}\u{11A84}-\u{11A89}\u{11D46}\u{11F02}]/u;
const RE_NOT_SPACING = /[ါားၢ-ၤၧ-ၭႃႇ-ႌႏႚ-ႜᩡᩣᩤꩻꩽ\u{11720}\u{11721}]/u;
const RE_INCB_CONSONANT = /[क-हक़-य़ॸ-ॿক-নপ-রলশ-হড়ঢ়য়ৰৱક-નપ-રલળવ-હૹକ-ନପ-ରଲଳଵ-ହଡ଼ଢ଼ୟୱక-నప-హౘ-ౚക-ഺ]/u;
const RE_INCB_LINKER = /[्্્୍్്]/u;

enum GraphemeBreak {
  Other,
  CarriageReturn,
  LineFeed,
  Control,
  Extend,
  ZeroWidthJoiner,
  RegionalIndicator,
  Prepend,
  SpacingMark,
  LeadingJamo,
  VowelJamo,
  TrailingJamo,
  JamoSyllable,
  JamoSyllableWithTrail,
  ExtendedPictographic,
}

enum IndicConjunctBreak {
  None = 0,
  Consonant = 0x10,
  Linker = 0x20,
  Extend = 0x30,
}

enum PictographicSequence {
  None,
  Open,
  AfterJoiner,
}

enum ConjunctSequence {
  None,
  Open,
  Linked,
}

const BREAK_MASK = 0x0f;
const CONJUNCT_MASK = 0x30;
const ZERO_WIDTH_JOINER = 0x200d;
const ZERO_WIDTH_NON_JOINER = 0x200c;

function hangulBreak(codePoint: number): GraphemeBreak {
  if ((codePoint >= 0x1100 && codePoint <= 0x115f) || (codePoint >= 0xa960 && codePoint <= 0xa97c)) return GraphemeBreak.LeadingJamo;
  if ((codePoint >= 0x1160 && codePoint <= 0x11a7) || (codePoint >= 0xd7b0 && codePoint <= 0xd7c6)) return GraphemeBreak.VowelJamo;
  if (codePoint === 0x16d63 || (codePoint >= 0x16d67 && codePoint <= 0x16d6a)) return GraphemeBreak.VowelJamo;
  if ((codePoint >= 0x11a8 && codePoint <= 0x11ff) || (codePoint >= 0xd7cb && codePoint <= 0xd7fb)) return GraphemeBreak.TrailingJamo;
  if (codePoint >= 0xac00 && codePoint <= 0xd7a3) return (codePoint - 0xac00) % 28 === 0 ? GraphemeBreak.JamoSyllable : GraphemeBreak.JamoSyllableWithTrail;

  return GraphemeBreak.Other;
}

function asciiBreak(codePoint: number): GraphemeBreak {
  if (codePoint === 0x0d) return GraphemeBreak.CarriageReturn;
  if (codePoint === 0x0a) return GraphemeBreak.LineFeed;

  return codePoint < 0x20 ? GraphemeBreak.Control : GraphemeBreak.Other;
}

function extendBreak(codePoint: number, character: string): number {
  if (RE_INCB_LINKER.test(character)) return GraphemeBreak.Extend | IndicConjunctBreak.Linker;

  return codePoint === ZERO_WIDTH_NON_JOINER ? GraphemeBreak.Extend : GraphemeBreak.Extend | IndicConjunctBreak.Extend;
}

function isControl(character: string): boolean {
  return RE_CONTROL.test(character) || (RE_UNASSIGNED.test(character) && RE_IGNORABLE.test(character));
}

function isSpacingMark(codePoint: number, character: string): boolean {
  return (RE_MC.test(character) && !RE_NOT_SPACING.test(character)) || codePoint === 0x0e33 || codePoint === 0x0eb3;
}

function letterBreak(codePoint: number, character: string): number {
  const hangul = hangulBreak(codePoint);
  if (hangul !== GraphemeBreak.Other) return hangul;
  if (isSpacingMark(codePoint, character)) return GraphemeBreak.SpacingMark;
  if (RE_PICT.test(character)) return GraphemeBreak.ExtendedPictographic;

  return RE_INCB_CONSONANT.test(character) ? GraphemeBreak.Other | IndicConjunctBreak.Consonant : GraphemeBreak.Other;
}

function graphemeBreakOf(codePoint: number): number {
  if (codePoint < 0x7f) return asciiBreak(codePoint);

  const character = String.fromCodePoint(codePoint);
  if (codePoint === ZERO_WIDTH_JOINER) return GraphemeBreak.ZeroWidthJoiner | IndicConjunctBreak.Extend;
  if (RE_EXTEND.test(character)) return extendBreak(codePoint, character);
  if (isRegionalIndicator(codePoint)) return GraphemeBreak.RegionalIndicator;
  if (RE_PREPEND.test(character)) return GraphemeBreak.Prepend;
  if (isControl(character)) return GraphemeBreak.Control;

  return letterBreak(codePoint, character);
}

const graphemeBreak = cachedLookup(graphemeBreakOf);

function joins(current: GraphemeBreak): boolean {
  return current === GraphemeBreak.Extend || current === GraphemeBreak.ZeroWidthJoiner || current === GraphemeBreak.SpacingMark;
}

function followsLeadingJamo(current: GraphemeBreak): boolean {
  return current === GraphemeBreak.LeadingJamo || current === GraphemeBreak.VowelJamo || current === GraphemeBreak.JamoSyllable || current === GraphemeBreak.JamoSyllableWithTrail;
}

function isLineBreak(value: GraphemeBreak): boolean {
  return value === GraphemeBreak.Control || value === GraphemeBreak.CarriageReturn || value === GraphemeBreak.LineFeed;
}

function breaksBetween(previous: GraphemeBreak, current: GraphemeBreak): boolean {
  if (previous === GraphemeBreak.CarriageReturn) return current !== GraphemeBreak.LineFeed;
  if (previous === GraphemeBreak.Control || previous === GraphemeBreak.LineFeed || isLineBreak(current)) return true;
  if (previous === GraphemeBreak.LeadingJamo) return !followsLeadingJamo(current) && !joins(current);
  if (previous === GraphemeBreak.JamoSyllable || previous === GraphemeBreak.VowelJamo) {
    return current !== GraphemeBreak.VowelJamo && current !== GraphemeBreak.TrailingJamo && !joins(current);
  }
  if (previous === GraphemeBreak.JamoSyllableWithTrail || previous === GraphemeBreak.TrailingJamo) return current !== GraphemeBreak.TrailingJamo && !joins(current);
  if (previous === GraphemeBreak.Prepend) return false;

  return !joins(current);
}

function asciiGraphemeEnd(text: string, start: number): number | undefined {
  const unit = text.charCodeAt(start);
  if (unit >= 0x80) return undefined;

  const next = start + 1 < text.length ? text.charCodeAt(start + 1) : 0;
  if (unit === 0x0d) return next === 0x0a ? start + 2 : start + 1;
  if (next < 0x80 || unit < 0x20 || unit === 0x7f) return start + 1;

  return undefined;
}

function nextPictographic(state: PictographicSequence, current: GraphemeBreak): PictographicSequence {
  if (current === GraphemeBreak.ExtendedPictographic) return PictographicSequence.Open;
  if (state !== PictographicSequence.Open) return PictographicSequence.None;
  if (current === GraphemeBreak.Extend) return PictographicSequence.Open;

  return current === GraphemeBreak.ZeroWidthJoiner ? PictographicSequence.AfterJoiner : PictographicSequence.None;
}

function nextConjunct(state: ConjunctSequence, conjunct: IndicConjunctBreak): ConjunctSequence {
  if (conjunct === IndicConjunctBreak.Consonant) return ConjunctSequence.Open;
  if (state !== ConjunctSequence.None && conjunct === IndicConjunctBreak.Linker) return ConjunctSequence.Linked;

  return conjunct === IndicConjunctBreak.Extend ? state : ConjunctSequence.None;
}

export function graphemeEnd(text: string, start: number): number {
  const ascii = asciiGraphemeEnd(text, start);
  if (ascii !== undefined) return ascii;

  let codePoint = text.codePointAt(start) ?? 0;
  let value = graphemeBreak(codePoint);
  let previous: GraphemeBreak = value & BREAK_MASK;
  let index = start + utf16Length(codePoint);
  let regionalIndicators = previous === GraphemeBreak.RegionalIndicator ? 1 : 0;
  let pictographic = previous === GraphemeBreak.ExtendedPictographic ? PictographicSequence.Open : PictographicSequence.None;
  let conjunct = (value & CONJUNCT_MASK) === IndicConjunctBreak.Consonant ? ConjunctSequence.Open : ConjunctSequence.None;
  while (index < text.length) {
    codePoint = text.codePointAt(index) ?? 0;
    value = graphemeBreak(codePoint);
    const current: GraphemeBreak = value & BREAK_MASK;
    const conjunctBreak: IndicConjunctBreak = value & CONJUNCT_MASK;
    if (breaksBetween(previous, current)) {
      const emojiSequence = current === GraphemeBreak.ExtendedPictographic && previous === GraphemeBreak.ZeroWidthJoiner && pictographic === PictographicSequence.AfterJoiner;
      const flagPair = current === GraphemeBreak.RegionalIndicator && previous === GraphemeBreak.RegionalIndicator && regionalIndicators % 2 === 1;
      const conjunctCluster = conjunctBreak === IndicConjunctBreak.Consonant && conjunct === ConjunctSequence.Linked;
      if (!emojiSequence && !flagPair && !conjunctCluster) break;
    }

    regionalIndicators = current === GraphemeBreak.RegionalIndicator ? regionalIndicators + 1 : 0;
    pictographic = nextPictographic(pictographic, current);
    conjunct = nextConjunct(conjunct, conjunctBreak);
    previous = current;
    index += utf16Length(codePoint);
  }

  return index;
}
