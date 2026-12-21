const LETTERS = "abcdefghijklmnopqrstuvwxyz";
const DIGITS = "0123456789";
const UNKNOWN_REGION = "ZZ";

const regionNames = new Intl.DisplayNames("en", {type: "region", fallback: "none"});
const scriptNames = new Intl.DisplayNames("en", {type: "script", fallback: "none"});

function codes(length: number, alphabet: string): string[] {
  if (length === 0) return [""];

  return codes(length - 1, alphabet).flatMap((prefix) => [...alphabet].map((char) => prefix + char));
}

export function maximized(tag: string): Intl.Locale {
  return new Intl.Locale(tag).maximize();
}

function canonicalRegion(region: string): string | undefined {
  return new Intl.Locale(`und-${region}`).region;
}

function isKnownLanguage(code: string): boolean {
  const max = maximized(code);

  return max.language === code && max.baseName !== code;
}

function hasLocaleData(code: string): boolean {
  return Intl.DateTimeFormat.supportedLocalesOf([code]).length > 0;
}

export function knownLanguages(): string[] {
  const twoLetter = codes(2, LETTERS).filter(isKnownLanguage);
  const threeLetter = codes(3, LETTERS).filter((code) => isKnownLanguage(code) && hasLocaleData(code));

  return [...twoLetter, ...threeLetter];
}

function regionCodes(): string[] {
  return [...codes(2, LETTERS.toUpperCase()), ...codes(3, DIGITS)].filter((region) => region !== UNKNOWN_REGION && regionNames.of(region) !== undefined);
}

export function knownRegions(): string[] {
  return regionCodes().filter((region) => canonicalRegion(region) === region);
}

export function regionAliases(): string[] {
  return codes(2, LETTERS.toUpperCase())
    .filter((region) => canonicalRegion(region) !== region)
    .map((region) => `${region}-${canonicalRegion(region)}`);
}

function titleCase(code: string): string {
  return code.charAt(0).toUpperCase() + code.slice(1);
}

export function namedScripts(): string[] {
  return codes(4, LETTERS)
    .map(titleCase)
    .filter((script) => scriptNames.of(script) !== undefined);
}

export function knownScripts(named: readonly string[], languages: readonly string[]): string[] {
  const known = new Set(languages);

  return named.filter((script) => known.has(maximized(`und-${script}`).language));
}

export function rtlScripts(scripts: readonly string[]): string[] {
  return scripts.filter((script) => new Intl.Locale(`und-${script}`).getTextInfo().direction === "rtl");
}
