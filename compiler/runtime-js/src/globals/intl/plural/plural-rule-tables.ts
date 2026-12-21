import type {CrPluralCategory, CrPluralType, Operands, Rule} from "./types.js";

const isIntegerOne = (operands: Operands): boolean => operands.i === 1 && operands.v === 0;
const nIsOne = (operands: Operands): boolean => operands.n === 1;
const iIsZeroOrOne = (operands: Operands): boolean => operands.i === 0 || operands.i === 1;

const isWholeMillions = (operands: Operands): boolean => (operands.e === 0 && operands.i !== 0 && operands.iMillion === 0 && operands.v === 0) || operands.e < 0 || operands.e > 5;

const slavicFew = (operands: Operands): boolean => {
  const lastDigit = operands.iMillion % 10;
  const lastTwoDigits = operands.iMillion % 100;

  return lastDigit >= 2 && lastDigit <= 4 && (lastTwoDigits < 12 || lastTwoDigits > 14);
};

const oneOr =
  (isOne: (operands: Operands) => boolean): Rule =>
  (operands) =>
    isOne(operands) ? "one" : "other";

const romance =
  (isOne: (operands: Operands) => boolean): Rule =>
  (operands) =>
    isOne(operands) ? "one" : isWholeMillions(operands) ? "many" : "other";

const oneOther = oneOr(isIntegerOne);
const nOneOther = oneOr(nIsOne);
const romanceI = romance(iIsZeroOrOne);
const romanceOne = romance(isIntegerOne);
const otherOnly: Rule = () => "other";

const eastSlavic: Rule = (operands) => {
  if (operands.v !== 0) return "other";
  if (operands.iMillion % 10 === 1 && operands.iMillion % 100 !== 11) return "one";

  return slavicFew(operands) ? "few" : "many";
};

const CARDINAL: Readonly<Record<string, Rule>> = {
  en: oneOther,
  nl: oneOther,
  de: oneOther,
  sv: oneOther,
  fi: oneOther,
  it: romanceOne,
  es: romance(nIsOne),
  fr: romanceI,
  pt: romanceI,
  "pt-PT": romanceOne,
  da: oneOr((operands) => operands.n === 1 || (operands.t !== 0 && iIsZeroOrOne(operands))),
  nb: nOneOther,
  tr: nOneOther,
  pl: (operands) => {
    if (isIntegerOne(operands)) return "one";
    if (operands.v !== 0) return "other";

    return slavicFew(operands) ? "few" : "many";
  },
  cs: (operands) => {
    if (isIntegerOne(operands)) return "one";
    if (operands.v !== 0) return "many";

    return operands.i >= 2 && operands.i <= 4 ? "few" : "other";
  },
  ru: eastSlavic,
  uk: eastSlavic,
  ja: otherOnly,
  zh: otherOnly,
  ko: otherOnly,
};

const ORDINAL: Readonly<Record<string, Rule>> = {
  en: (operands) => {
    const lastDigit = operands.n % 10;
    const lastTwoDigits = operands.n % 100;
    if (lastDigit === 1 && lastTwoDigits !== 11) return "one";
    if (lastDigit === 2 && lastTwoDigits !== 12) return "two";
    if (lastDigit === 3 && lastTwoDigits !== 13) return "few";

    return "other";
  },
  fr: nOneOther,
  it: (operands) => (operands.n === 11 || operands.n === 8 || operands.n === 80 || operands.n === 800 ? "many" : "other"),
  sv: (operands) => {
    const lastDigit = operands.n % 10;
    const lastTwoDigits = operands.n % 100;

    return (lastDigit === 1 || lastDigit === 2) && lastTwoDigits !== 11 && lastTwoDigits !== 12 ? "one" : "other";
  },
  uk: (operands) => (operands.n % 10 === 3 && operands.n % 100 !== 13 ? "few" : "other"),
};

function ruleKey(language: string): string {
  if (language === "pt-PT" || language.startsWith("pt-PT-")) return "pt-PT";
  const dash = language.indexOf("-");

  return dash === -1 ? language : language.slice(0, dash);
}

export function rulesFor(language: string, type: CrPluralType): Rule {
  const key = ruleKey(language);
  if (type === "ordinal") return ORDINAL[key] ?? otherOnly;

  return CARDINAL[key] ?? oneOther;
}

const WEST_SLAVIC_RANGES = "few+few few+many many+few many+many many+one one+few one+many other+few other+many other+one";
const EAST_SLAVIC_RANGES = "few+few few+many few+one many+few many+many many+one one+few one+many one+one other+few other+many other+one";

const RANGES: Readonly<Record<string, string>> = {
  nl: "other+one",
  de: "other+one",
  fr: "one+one",
  it: "other+one",
  pt: "one+one",
  "pt-PT": "one+one",
  da: "one+one other+one",
  pl: WEST_SLAVIC_RANGES,
  cs: WEST_SLAVIC_RANGES,
  tr: "other+one",
  ru: EAST_SLAVIC_RANGES,
  uk: EAST_SLAVIC_RANGES,
};

export function pluralRange(dataKey: string, start: CrPluralCategory, end: CrPluralCategory): CrPluralCategory {
  const pairs = RANGES[ruleKey(dataKey)];

  return pairs !== undefined && ` ${pairs} `.includes(` ${start}+${end} `) ? end : "other";
}
