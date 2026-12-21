import rootElements from "./root.js";
import {type CollationElements, CollationGroup, type Tailoring, TemplateCase} from "./types.js";
import {COMMON, ELEMENT_SIZE, MARK} from "./weights.js";

const GROUP_SPAN = 2 ** 26;
const LATIN_END = 0x1000000;
const FIRST_LETTER_GROUP = CollationGroup.Latin;
const GROUP_COUNT = CollationGroup.Han + 1;
const RULE_STEP = /(&|<<<|<<|<|=)([^&<=]+)/g;

const TAILORINGS: Readonly<Record<string, string>> = {
  root: "",
  sv: "&t<<<þ/H &y<<ü<<ű &|<å<ä<<æ<<ę<ö<<ø<<ő<<œ",
  fi: "&y<<ü &|<å<ä<<æ<ö<<ø",
  da: "&t<<<þ/h &y<<ü<<ű &|<æ<<ä<ø<<ö<<ő<å<<<aa",
  nb: "&t<<<þ/H &y<<ü<<ű &|<æ<<ä<<ę<ø<<ö<<ő<<œ<å<<aa",
  es: "&n<ñ",
  "es-trad": "&c<ch &l<ll &n<ñ",
  "de-phonebk": "&ae<<ä &oe<<ö &ue<<ü",
  pl: "&a<ą &c<ć &e<ę &l<ł &n<ń &o<ó &s<ś &z<ź<ż",
  cs: "&c<č &h<ch &r<ř &s<š &z<ž",
  tr: "&c<ç &g<ğ &h<ı &o<ö &s<ş &u<ü",
  uk: "&г<ґ &і<ї",
};

const REORDERS: Readonly<Record<string, readonly CollationGroup[]>> = {
  ru: [CollationGroup.Cyrillic],
  uk: [CollationGroup.Cyrillic],
  ja: [CollationGroup.Latin, CollationGroup.Kana, CollationGroup.Han],
  ko: [CollationGroup.Hangul, CollationGroup.Han],
  zh: [CollationGroup.Han],
  "zh-Hant": [CollationGroup.Han, CollationGroup.Bopomofo],
};

const PINYIN_TONES = ["̄", "́", "̌", "̀"];
const PINYIN_BASES = ["a", "e", "i", "o", "u", "m", "n"];

const tailoringCache = new Map<string, Tailoring>();

function groupBases(reorder: readonly CollationGroup[]): number[] {
  const order: CollationGroup[] = [];
  for (let group = 0; group < FIRST_LETTER_GROUP; group++) order.push(group);
  order.push(...reorder);
  for (let group = FIRST_LETTER_GROUP; group < GROUP_COUNT; group++) if (!reorder.includes(group)) order.push(group);

  const bases: number[] = [];
  order.forEach((group, rank) => {
    bases[group] = rank * GROUP_SPAN;
  });

  return bases;
}

function rootTemplates(text: string): CollationElements {
  const out: number[] = [];
  for (const character of text) {
    const elements = rootElements(character);
    for (let index = 0; index < elements.length; index += ELEMENT_SIZE) {
      out.push(elements[index], elements[index + 1], elements[index + 2], 0, TemplateCase.FromText);
    }
  }

  return out;
}

function templatesOf(text: string, tailoring: Tailoring): CollationElements {
  const known = tailoring.contractions.get(text);
  if (known) return known;
  if (text === "|") return [CollationGroup.Latin, LATIN_END, COMMON, 0, TemplateCase.FromText];

  return rootTemplates(text);
}

function addDiscontiguousMark(tailoring: Tailoring, key: string): void {
  if (key.length !== 2 || !MARK.test(key.charAt(1))) return;

  const base = key.charAt(0).toLowerCase();
  tailoring.discontiguousMarks.set(base, (tailoring.discontiguousMarks.get(base) ?? "") + key.charAt(1));
}

function addContraction(tailoring: Tailoring, key: string, elements: CollationElements, exact = false): void {
  (exact ? tailoring.exactContractions : tailoring.contractions).set(key, elements);
  tailoring.contractionStarts.add(key.charAt(0));
  if (!exact) tailoring.contractionStarts.add(key.charAt(0).toUpperCase());
  tailoring.longestContraction = Math.max(tailoring.longestContraction, key.length);
  addDiscontiguousMark(tailoring, key);
}

function lowerAlwaysAfterFirst(elements: CollationElements): number[] {
  return elements.map((value, index) => (index % ELEMENT_SIZE === 4 && index > 4 ? TemplateCase.LowerAlways : value));
}

function stepAfter(current: CollationElements, operator: string): CollationElements {
  const last = current.length - ELEMENT_SIZE;
  if (operator === "<") return [current[last], current[last + 1] + 1, COMMON, 0, TemplateCase.FromText];

  const next = lowerAlwaysAfterFirst(current);
  if (operator === "<<") next[last + 2]++;
  if (operator === "<<<") next[last + 3]++;

  return next;
}

function withExtension(elements: CollationElements, extension: string, tailoring: Tailoring): CollationElements {
  const lowerOnly = extension === extension.toLowerCase();
  const tail = templatesOf(extension.toLowerCase(), tailoring).map((value, index) => (index % ELEMENT_SIZE === 4 && lowerOnly ? TemplateCase.LowerAlways : value));

  return elements.concat(tail);
}

function applyRule(tailoring: Tailoring, rule: string): void {
  let current: CollationElements = [];
  for (const [, operator = "", text = ""] of rule.matchAll(RULE_STEP)) {
    const [item = "", extension] = text.normalize("NFD").split("/");
    if (operator === "&") {
      current = templatesOf(item, tailoring);
      continue;
    }

    current = stepAfter(current, operator);
    addContraction(tailoring, item, extension ? withExtension(current, extension, tailoring) : current);
  }
}

function applyRules(tailoring: Tailoring, rules: string): void {
  for (const rule of rules.split(" ")) if (rule !== "") applyRule(tailoring, rule);
}

function addPinyinTones(tailoring: Tailoring): void {
  for (const base of PINYIN_BASES) {
    const [group = 0, primary = 0] = templatesOf(base, tailoring);
    PINYIN_TONES.forEach((tone, index) => {
      addContraction(tailoring, base + tone, [group, primary, COMMON - 4 + index, 0, TemplateCase.FromText]);
      if (base === "u") addContraction(tailoring, `u\u0308${tone}`, [group, primary, COMMON + 1 + index, 0, TemplateCase.FromText]);
    });
    if (base === "u") addContraction(tailoring, "u\u0308", [group, primary, COMMON + 5, 0, TemplateCase.FromText]);
  }
}

function addTurkishDottedI(tailoring: Tailoring): void {
  const dotless = tailoring.contractions.get("ı");
  if (dotless) addContraction(tailoring, "I", dotless, true);
  addContraction(tailoring, "I\u0307", templatesOf("i", tailoring), true);
}

function emptyTailoring(language: string, region: string): Tailoring {
  const script = region === "TW" || region === "HK" ? `${language}-Hant` : language;

  return {
    contractions: new Map(),
    exactContractions: new Map(),
    contractionStarts: new Set(),
    discontiguousMarks: new Map(),
    longestContraction: 0,
    mixedCaseContractions: language === "cs",
    groupBases: groupBases(REORDERS[script] ?? []),
    backwardSecondary: language === "fr" && region === "CA",
    japanese: language === "ja",
  };
}

function buildTailoring(name: string, language: string, region: string): Tailoring {
  const tailoring = emptyTailoring(language, region);
  addContraction(tailoring, "\u0438\u0306", templatesOf("й", tailoring));
  applyRules(tailoring, TAILORINGS[name] ?? "");
  if (language === "zh") addPinyinTones(tailoring);
  if (language === "tr") addTurkishDottedI(tailoring);

  return tailoring;
}

function tailoringName(language: string, collation: string): string {
  if (collation === "phonebk") return "de-phonebk";
  if (collation === "trad") return "es-trad";

  return TAILORINGS[language] !== undefined ? language : "root";
}

export function tailoringFor(language: string, region: string, collation: string): Tailoring {
  const name = tailoringName(language, collation);
  const cacheKey = `${name}/${language}/${region}`;
  let tailoring = tailoringCache.get(cacheKey);
  if (!tailoring) {
    tailoring = buildTailoring(name, language, region);
    tailoringCache.set(cacheKey, tailoring);
  }

  return tailoring;
}
