const ASCII_CASE_BIT = 32;

const FIRST_NON_ASCII_CODE = 0x80;

export function isSpaceCode(ch: number): boolean {
  return ch === 32 || ch === 9 || ch === 10 || ch === 13;
}

function isInlineSpace(ch: string): boolean {
  return ch === " " || ch === "\t";
}

export function isAlphaCode(ch: number): boolean {
  return (ch >= 65 && ch <= 90) || (ch >= 97 && ch <= 122);
}

export function isDigitCode(ch: number): boolean {
  return ch >= 48 && ch <= 57;
}

export function isVarNameChar(ch: number): boolean {
  return isAlphaCode(ch) || isDigitCode(ch) || ch === 95 || ch === 45 || ch >= FIRST_NON_ASCII_CODE;
}

export function skipSpaces(value: string, i: number): number {
  while (i < value.length && isSpaceCode(value.charCodeAt(i))) i++;

  return i;
}

function nestingDelta(ch: string): number {
  if (ch === "(") return 1;

  if (ch === ")") return -1;

  return 0;
}

export function splitTopLevelCommas(s: string): string[] {
  const out: string[] = [];
  let depth = 0;
  let start = 0;
  for (let i = 0; i < s.length; i++) {
    const ch = s[i];
    depth += nestingDelta(ch);
    if (ch === "," && depth === 0) {
      out.push(s.slice(start, i));
      start = i + 1;
    }
  }

  out.push(s.slice(start));

  return out;
}

export function splitTopLevelSpaces(s: string): string[] {
  const out: string[] = [];
  let depth = 0;
  let start = -1;
  for (let i = 0; i < s.length; i++) {
    const ch = s[i];
    depth += nestingDelta(ch);
    const separates = depth === 0 && isInlineSpace(ch);
    if (separates && start >= 0) {
      out.push(s.slice(start, i));
      start = -1;
    }

    if (!separates && start < 0) start = i;
  }

  if (start >= 0) out.push(s.slice(start));

  return out;
}

function equalsIgnoringAsciiCase(value: string, at: number, word: string): boolean {
  if (at + word.length > value.length) return false;

  for (let j = 0; j < word.length; j++) {
    const a = value.charCodeAt(at + j) | ASCII_CASE_BIT;
    const b = word.charCodeAt(j) | ASCII_CASE_BIT;
    if (a !== b) return false;
  }

  return true;
}

export function startsWithFnCall(value: string, fnName: string): boolean {
  const nameStart = skipSpaces(value, 0);
  if (!equalsIgnoringAsciiCase(value, nameStart, fnName)) return false;

  return value[skipSpaces(value, nameStart + fnName.length)] === "(";
}

function closingParenIndex(value: string, open: number): number {
  let depth = 0;
  for (let i = open; i < value.length; i++) {
    depth += nestingDelta(value[i]);
    if (depth === 0) return i;
  }

  return -1;
}

export function extractCallArgs(value: string, fnName: string): string | null {
  if (!startsWithFnCall(value, fnName)) return null;

  const open = value.indexOf("(");
  const close = closingParenIndex(value, open);
  if (close < 0 || value.slice(close + 1).trim() !== "") return null;

  return value.slice(open + 1, close);
}
