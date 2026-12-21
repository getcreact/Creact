import type {CrLocaleParts} from "./types.js";

interface Cursor {
  readonly subtags: readonly string[];
  index: number;
}

const ALPHA = /^[a-z]+$/i;
const ALNUM = /^[a-z0-9]+$/i;
const DIGIT = /^[0-9]+$/;

function isSubtag(subtag: string): boolean {
  return subtag !== "" && subtag.length <= 8 && ALNUM.test(subtag);
}

function isLanguage(subtag: string): boolean {
  return ALPHA.test(subtag) && (subtag.length === 2 || subtag.length === 3 || (subtag.length >= 5 && subtag.length <= 8));
}

function isScript(subtag: string): boolean {
  return subtag.length === 4 && ALPHA.test(subtag);
}

function isRegion(subtag: string): boolean {
  return (subtag.length === 2 && ALPHA.test(subtag)) || (subtag.length === 3 && DIGIT.test(subtag));
}

function isVariant(subtag: string): boolean {
  return ALNUM.test(subtag) && ((subtag.length >= 5 && subtag.length <= 8) || (subtag.length === 4 && DIGIT.test(subtag.charAt(0))));
}

export function titleCase(word: string): string {
  return word.charAt(0).toUpperCase() + word.slice(1).toLowerCase();
}

function peek(cursor: Cursor): string {
  return cursor.subtags[cursor.index] ?? "";
}

function take(cursor: Cursor): string {
  const subtag = peek(cursor);
  cursor.index++;

  return subtag.toLowerCase();
}

function atEnd(cursor: Cursor): boolean {
  return cursor.index >= cursor.subtags.length;
}

function readBase(cursor: Cursor): CrLocaleParts | null {
  const language = take(cursor);
  if (!isLanguage(language)) return null;

  const parts: CrLocaleParts = {language, variants: [], attributes: [], unicode: {}, other: []};
  if (isScript(peek(cursor))) parts.script = titleCase(take(cursor));
  if (isRegion(peek(cursor))) parts.region = take(cursor).toUpperCase();

  return parts;
}

function readVariants(cursor: Cursor, parts: CrLocaleParts): boolean {
  while (isVariant(peek(cursor))) {
    const variant = take(cursor);
    if (parts.variants.includes(variant)) return false;
    parts.variants.push(variant);
  }
  parts.variants.sort();

  return true;
}

function readPrivateUse(cursor: Cursor, parts: CrLocaleParts): boolean {
  const body: string[] = [];
  while (!atEnd(cursor)) body.push(take(cursor));
  if (body.length === 0) return false;
  parts.other.push(["x", ...body].join("-"));

  return true;
}

function readExtensionBody(cursor: Cursor): string[] {
  const body: string[] = [];
  while (peek(cursor).length > 1) body.push(take(cursor));

  return body;
}

function leadingAttributes(body: readonly string[]): string[] {
  const end = body.findIndex((subtag) => subtag.length === 2);

  return body.slice(0, end < 0 ? body.length : end);
}

function addUnicodeAttributes(attributes: readonly string[], parts: CrLocaleParts): void {
  parts.attributes = [...new Set([...parts.attributes, ...attributes])].sort();
}

function addUnicodeKeyword(unicode: Record<string, string>, key: string | null, values: readonly string[]): void {
  if (key !== null && !(key in unicode)) unicode[key] = values.length ? values.join("-") : "true";
}

function addUnicodeKeywords(body: readonly string[], unicode: Record<string, string>): void {
  let key: string | null = null;
  let values: string[] = [];
  for (const subtag of body) {
    if (subtag.length === 2) {
      addUnicodeKeyword(unicode, key, values);
      key = subtag;
      values = [];
    } else if (key !== null) {
      values.push(subtag);
    }
  }
  addUnicodeKeyword(unicode, key, values);
}

function readExtensions(cursor: Cursor, parts: CrLocaleParts): boolean {
  const seen = new Set<string>();
  while (!atEnd(cursor)) {
    const singleton = take(cursor);
    if (singleton.length !== 1) return false;
    if (singleton === "x") return readPrivateUse(cursor, parts);
    if (seen.has(singleton)) return false;
    seen.add(singleton);

    const body = readExtensionBody(cursor);
    if (body.length === 0) return false;
    if (singleton === "u") {
      addUnicodeAttributes(leadingAttributes(body), parts);
      addUnicodeKeywords(body, parts.unicode);
    } else parts.other.push([singleton, ...body].join("-"));
  }

  return true;
}

export function parseLocale(tag: string): CrLocaleParts | null {
  if (typeof tag !== "string" || tag === "") return null;

  const subtags = tag.split("-");
  if (!subtags.every(isSubtag)) return null;

  const cursor: Cursor = {subtags, index: 0};
  const parts = readBase(cursor);
  if (!parts || !readVariants(cursor, parts) || !readExtensions(cursor, parts)) return null;

  return parts;
}
