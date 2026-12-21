import {CaseLevel, CollationGroup, type Tailoring, TemplateCase, Tertiary} from "./types.js";
import {ELEMENT_SIZE, MARK} from "./weights.js";

function isMarkAt(text: string, index: number): boolean {
  return MARK.test(text.charAt(index));
}

function blockedMarkEnd(text: string, from: number, marks: string): number {
  let index = from;
  while (index < text.length && isMarkAt(text, index) && !marks.includes(text.charAt(index))) index++;

  return index;
}

function formsContraction(tailoring: Tailoring, base: string, mark: string): boolean {
  return tailoring.contractions.has(base.toLowerCase() + mark) || tailoring.exactContractions.has(base + mark);
}

export function reorderDiscontiguousMark(text: string, index: number, tailoring: Tailoring): string {
  const base = text.charAt(index);
  const marks = tailoring.discontiguousMarks.get(base.toLowerCase());
  const next = text.charAt(index + 1);
  if (!marks || !MARK.test(next) || marks.includes(next)) return text;

  const markIndex = blockedMarkEnd(text, index + 2, marks);
  const mark = text.charAt(markIndex);
  if (!marks.includes(mark) || !formsContraction(tailoring, base, mark)) return text;

  return text.slice(0, index + 1) + mark + text.slice(index + 1, markIndex) + text.slice(markIndex + 1);
}

function caseOf(text: string): CaseLevel {
  let uppers = 0;
  let letters = 0;
  for (const character of text) {
    if (character.toLowerCase() === character.toUpperCase()) continue;

    letters++;
    if (character !== character.toLowerCase()) uppers++;
  }
  if (uppers === 0) return CaseLevel.Lower;

  return uppers === letters ? CaseLevel.Upper : CaseLevel.Mixed;
}

function isTitleCase(text: string): boolean {
  const head = text.charAt(0);
  const tail = text.slice(1);

  return head !== head.toLowerCase() && tail === tail.toLowerCase();
}

function caseTertiary(caseLevel: CaseLevel): Tertiary {
  if (caseLevel === CaseLevel.Upper) return Tertiary.Upper;

  return caseLevel === CaseLevel.Mixed ? Tertiary.Mixed : Tertiary.Lower;
}

function appendTemplates(templates: readonly number[], caseLevel: CaseLevel, out: number[]): void {
  const tertiary = caseTertiary(caseLevel);
  for (let index = 0; index < templates.length; index += ELEMENT_SIZE) {
    const group = templates[index];
    const lowerCase = group === CollationGroup.Ignorable || templates[index + 4] === TemplateCase.LowerAlways;
    out.push(group, templates[index + 1], templates[index + 2], (lowerCase ? Tertiary.Lower : tertiary) + templates[index + 3], lowerCase ? CaseLevel.Lower : caseLevel);
  }
}

export function matchContraction(text: string, index: number, tailoring: Tailoring, out: number[]): number {
  for (let length = Math.min(tailoring.longestContraction, text.length - index); length > 0; length--) {
    const candidate = text.slice(index, index + length);
    const templates = tailoring.exactContractions.get(candidate) ?? tailoring.contractions.get(candidate.toLowerCase());
    if (!templates) continue;

    const caseLevel = caseOf(candidate);
    if (caseLevel === CaseLevel.Mixed && !isTitleCase(candidate) && !tailoring.mixedCaseContractions) continue;

    appendTemplates(templates, caseLevel, out);

    return length;
  }

  return 0;
}
