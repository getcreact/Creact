import {DATE_PATTERNS, DATE_SHAPE_ALPHABET, DATE_SHAPES} from "../data/dates.js";
import {dateScalar, expandTokens, LIST_SEPARATOR} from "./calendar-data.js";

interface CrLocalePatterns {
  readonly shape: string;
  readonly patterns: readonly string[];
}

const ALPHABET_SIZE = DATE_SHAPE_ALPHABET.length;
const EXCEPTION_SIZE = 5;

const localePatternCache = new Map<string, CrLocalePatterns>();
let patternKeys: ReadonlyMap<string, number> | null = null;
let dictionary: readonly string[] | null = null;
let shapes: readonly string[] | null = null;

function datePatternKeys(): string[] {
  const keys: string[] = [];
  for (let weekday = 0; weekday < 3; weekday++)
    for (let era = 0; era < (weekday === 0 ? 2 : 1); era++)
      for (let year = 0; year < 2; year++)
        for (let month = 0; month < 4; month++)
          for (let day = 0; day < 2; day++) {
            if (weekday + era + year + month + day > 0) keys.push(`d${weekday}${era}${year}${month}${day}`);
          }

  return keys;
}

function timePatternKeys(): string[] {
  const keys: string[] = [];
  for (const cycle of ["h12", "h23"]) for (let timeKey = 1; timeKey < 32; timeKey++) keys.push(`${cycle}-${timeKey}`);
  for (let timeKey = 1; timeKey < 32; timeKey += 2) keys.push(`h12B-${timeKey}`);
  for (let weekday = 1; weekday < 3; weekday++) for (const cycle of ["h12", "h23"]) for (const timeKey of [3, 7]) keys.push(`E${weekday}-${cycle}-${timeKey}`);

  return keys;
}

export function patternKeyIndex(key: string): number | undefined {
  patternKeys ??= new Map([...datePatternKeys(), ...timePatternKeys()].map((patternKey, index) => [patternKey, index]));

  return patternKeys.get(key);
}

function patternDictionary(): readonly string[] {
  dictionary ??= expandTokens(DATE_PATTERNS).split(LIST_SEPARATOR);

  return dictionary;
}

function shapeList(): readonly string[] {
  shapes ??= expandTokens(DATE_SHAPES).split(LIST_SEPARATOR);

  return shapes;
}

function alphabetDigit(text: string, at: number): number {
  return DATE_SHAPE_ALPHABET.indexOf(text.charAt(at));
}

function alphabetPair(text: string, at: number): number {
  return alphabetDigit(text, at) * ALPHABET_SIZE + alphabetDigit(text, at + 1);
}

function decodeLocalePatterns(dataKey: string): CrLocalePatterns {
  const words = patternDictionary();
  const encoded = dateScalar(dataKey, "p");
  const comma = encoded.indexOf(",");
  const patterns: string[] = [];
  for (let at = comma + 1; at < encoded.length; at += 2) patterns.push(words[alphabetPair(encoded, at)] ?? "");

  return {shape: shapeList()[Number.parseInt(encoded.slice(0, comma), 36)] ?? "", patterns};
}

function localePatterns(dataKey: string): CrLocalePatterns {
  let entry = localePatternCache.get(dataKey);
  if (!entry) {
    entry = decodeLocalePatterns(dataKey);
    localePatternCache.set(dataKey, entry);
  }

  return entry;
}

export function localePattern(dataKey: string, keyIndex: number): string | null {
  const {shape, patterns} = localePatterns(dataKey);

  return patterns[alphabetDigit(shape, keyIndex)] ?? null;
}

export function twoDigitException(dataKey: string, keyIndex: number, mask: number): string | null {
  const exceptions = dateScalar(dataKey, "x");
  for (let at = 0; at + EXCEPTION_SIZE <= exceptions.length; at += EXCEPTION_SIZE) {
    if (alphabetPair(exceptions, at) === keyIndex && alphabetDigit(exceptions, at + 2) === mask) {
      return patternDictionary()[alphabetPair(exceptions, at + 3)] ?? null;
    }
  }

  return null;
}
