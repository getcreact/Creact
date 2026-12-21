import {combine} from "./calc-arithmetic.js";
import {extractCallArgs, isAlphaCode, isDigitCode, isSpaceCode, skipSpaces} from "./text-scan.js";
import type {CrCalcCursor, CrCalcOperator, CrCalcOptions, CrCalcVal} from "./types.js";

const PRODUCT_OPERATORS: readonly CrCalcOperator[] = ["*", "/"];

const SUM_OPERATORS: readonly CrCalcOperator[] = ["+", "-"];

function skipWhile(cursor: CrCalcCursor, accept: (code: number) => boolean): boolean {
  const start = cursor.at;
  while (cursor.at < cursor.text.length && accept(cursor.text.charCodeAt(cursor.at))) cursor.at++;

  return cursor.at > start;
}

function skipCursorSpaces(cursor: CrCalcCursor): void {
  cursor.at = skipSpaces(cursor.text, cursor.at);
}

function scanNumber(cursor: CrCalcCursor): number | null {
  const start = cursor.at;
  if (cursor.text[cursor.at] === "+" || cursor.text[cursor.at] === "-") cursor.at++;

  let sawDigit = skipWhile(cursor, isDigitCode);
  if (cursor.text[cursor.at] === ".") {
    cursor.at++;
    sawDigit = skipWhile(cursor, isDigitCode) || sawDigit;
  }

  const value = Number(cursor.text.slice(start, cursor.at));
  if (!sawDigit || !Number.isFinite(value)) {
    cursor.at = start;

    return null;
  }

  return value;
}

function scanUnit(cursor: CrCalcCursor): string {
  if (cursor.text[cursor.at] === "%") {
    cursor.at++;

    return "%";
  }

  const start = cursor.at;
  skipWhile(cursor, isAlphaCode);

  return cursor.text.slice(start, cursor.at).toLowerCase();
}

function quantity(v: number, unit: string, emAsPercent: boolean): CrCalcVal {
  if (unit === "") return {kind: "num", v};

  if (unit === "px") return {kind: "px", v};

  if (unit === "%") return {kind: "pct", v};

  if (unit === "em" && emAsPercent) return {kind: "pct", v: v * 100};

  return {kind: "expr", s: `${v}${unit}`};
}

function opensGroup(cursor: CrCalcCursor): boolean {
  if (cursor.text[cursor.at] === "(") {
    cursor.at++;

    return true;
  }

  if (cursor.text.slice(cursor.at, cursor.at + 5).toLowerCase() === "calc(") {
    cursor.at += 5;

    return true;
  }

  return false;
}

function parseGroupRest(cursor: CrCalcCursor): CrCalcVal | null {
  const value = parseSum(cursor);
  if (!value) return null;

  skipCursorSpaces(cursor);
  if (cursor.text[cursor.at] !== ")") return null;

  cursor.at++;

  return value;
}

function parsePrimary(cursor: CrCalcCursor): CrCalcVal | null {
  skipCursorSpaces(cursor);
  if (cursor.at >= cursor.text.length) return null;

  if (opensGroup(cursor)) return parseGroupRest(cursor);

  const value = scanNumber(cursor);

  return value == null ? null : quantity(value, scanUnit(cursor), cursor.emAsPercent);
}

function readOperator(cursor: CrCalcCursor, accepted: readonly CrCalcOperator[]): CrCalcOperator | null {
  const op = cursor.text[cursor.at] as CrCalcOperator;

  return accepted.includes(op) ? op : null;
}

function isSpacedOperator(cursor: CrCalcCursor): boolean {
  if (cursor.at === 0 || cursor.at + 1 >= cursor.text.length) return false;

  return isSpaceCode(cursor.text.charCodeAt(cursor.at - 1)) && isSpaceCode(cursor.text.charCodeAt(cursor.at + 1));
}

function parseProduct(cursor: CrCalcCursor): CrCalcVal | null {
  let left = parsePrimary(cursor);
  if (!left) return null;

  for (;;) {
    skipCursorSpaces(cursor);
    const op = readOperator(cursor, PRODUCT_OPERATORS);
    if (op == null) return left;

    cursor.at++;
    const right = parsePrimary(cursor);
    if (!right) return null;

    left = combine(op, left, right);
  }
}

function parseSum(cursor: CrCalcCursor): CrCalcVal | null {
  let left = parseProduct(cursor);
  if (!left) return null;

  for (;;) {
    skipCursorSpaces(cursor);
    const op = readOperator(cursor, SUM_OPERATORS);
    if (op == null || !isSpacedOperator(cursor)) return left;

    cursor.at++;
    const right = parseProduct(cursor);
    if (!right) return null;

    left = combine(op, left, right);
  }
}

export default function resolveCalc(value: string, options: CrCalcOptions = {}): CrCalcVal | null {
  const inner = extractCallArgs(value, "calc");
  if (inner == null) return null;

  const cursor: CrCalcCursor = {text: inner, at: 0, emAsPercent: options.emAsPercent === true};
  const result = parseSum(cursor);
  if (!result) return null;

  skipCursorSpaces(cursor);

  return cursor.at === cursor.text.length ? result : null;
}
