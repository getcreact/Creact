import type {CrInspectLayout} from "./types.js";

export const MAX_STRING_LENGTH = 10000;
const MIN_LINE_WIDTH = 16;

const ESCAPES: Readonly<Record<number, string>> = {
  8: "\\b",
  9: "\\t",
  10: "\\n",
  12: "\\f",
  13: "\\r",
  39: "\\'",
  92: "\\\\",
};

export function plural(count: number, noun: string): string {
  return `${count} ${noun}${count > 1 ? "s" : ""}`;
}

function escapeCode(code: number): string {
  return ESCAPES[code] ?? `\\x${code.toString(16).toUpperCase().padStart(2, "0")}`;
}

function quoteFor(text: string): string {
  if (text.indexOf("'") === -1) return "'";
  if (text.indexOf('"') === -1) return '"';

  return text.indexOf("`") === -1 && text.indexOf("${") === -1 ? "`" : "'";
}

export function quoteString(text: string): string {
  const quote = quoteFor(text);
  let escaped = "";
  for (let i = 0; i < text.length; i++) {
    const code = text.charCodeAt(i);
    if ((code === 39 && quote === "'") || code === 92 || code < 32 || (code > 126 && code < 160)) {
      escaped += escapeCode(code);
    } else if (code >= 0xd800 && code <= 0xdfff) {
      const next = text.charCodeAt(i + 1);
      if (code <= 0xdbff && next >= 0xdc00 && next <= 0xdfff) {
        escaped += text.slice(i, i + 2);
        i++;
      } else {
        escaped += `\\u${code.toString(16)}`;
      }
    } else {
      escaped += text[i];
    }
  }

  return quote + escaped + quote;
}

function splitAfterNewlines(text: string): string[] {
  const lines: string[] = [];
  let start = 0;
  for (let i = text.indexOf("\n"); i !== -1; i = text.indexOf("\n", start)) {
    lines.push(text.slice(start, i + 1));
    start = i + 1;
  }
  if (start < text.length) lines.push(text.slice(start));

  return lines;
}

function inspectString(layout: CrInspectLayout, value: string): string {
  const overflow = value.length - MAX_STRING_LENGTH;
  const text = overflow > 0 ? value.slice(0, MAX_STRING_LENGTH) : value;
  const trailer = overflow > 0 ? `... ${plural(overflow, "more character")}` : "";
  if (text.length > MIN_LINE_WIDTH && text.length > layout.breakLength - layout.indentation - 4) {
    const glue = ` +\n${" ".repeat(layout.indentation + 2)}`;

    return splitAfterNewlines(text).map(quoteString).join(glue) + trailer;
  }

  return quoteString(text) + trailer;
}

export function formatNumber(value: number): string {
  return Object.is(value, -0) ? "-0" : `${value}`;
}

export function formatPrimitive(layout: CrInspectLayout, value: unknown): string {
  switch (typeof value) {
    case "string":
      return inspectString(layout, value);
    case "number":
      return formatNumber(value);
    case "bigint":
      return `${value}n`;
    case "symbol":
      return value.toString();
    default:
      return String(value);
  }
}
