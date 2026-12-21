import {intlSource, readRepoFile} from "../codegen.ts";
import type {IntlFile} from "../types.ts";
import {letters} from "./letters.ts";
import {marks} from "./marks.ts";
import {punctuation} from "./punctuation.ts";
import type {CodePointRange, ScriptLetters} from "./types.ts";

const TABLES_FILE = intlSource("collation/root-order.ts");
const BACKSLASH = String.fromCharCode(92);

const NAMED_ESCAPES: Readonly<Record<number, string>> = {9: "t", 10: "n", 13: "r", 34: '"', 92: BACKSLASH};

const LATIN_RANGES: readonly CodePointRange[] = [
  [0x61, 0x7a],
  [0xaa, 0xaa],
  [0xba, 0xba],
  [0xdf, 0x24f],
  [0x250, 0x2af],
  [0x1e00, 0x1eff],
];

function isInvisible(char: string, codePoint: number): boolean {
  return codePoint < 0x20 || (codePoint >= 0x7f && codePoint <= 0xa0) || codePoint === 0x2028 || codePoint === 0x2029 || /\p{M}/u.test(char);
}

function escapedCharacter(char: string): string {
  const codePoint = char.codePointAt(0) ?? 0;
  const named = NAMED_ESCAPES[codePoint];
  if (named) return BACKSLASH + named;
  if (isInvisible(char, codePoint)) return `${BACKSLASH}u${codePoint.toString(16).padStart(4, "0")}`;

  return char;
}

function literal(text: string): string {
  return `"${[...text].map(escapedCharacter).join("")}"`;
}

function reportNotes(scripts: Readonly<Record<string, ScriptLetters>>): void {
  for (const [script, info] of Object.entries(scripts)) {
    for (const note of info.notes) console.error(`${script}: ${note}`);
  }
}

function collationTables(): Record<string, string | readonly string[]> {
  const punct = punctuation();
  const latin = letters(LATIN_RANGES);
  const greek = letters([[0x370, 0x3ff]]);
  const cyrillic = letters([[0x400, 0x52f]]);
  reportNotes({Latin: latin, Greek: greek, Cyrillic: cyrillic});

  return {
    PUNCTUATION: punct.PUNCT.join(""),
    SYMBOLS: punct.SYMBOLS.join(""),
    CURRENCY: punct.CURRENCY.join(""),
    QUOTE_VARIANTS: punct.variants,
    LATIN: latin.order,
    GREEK: greek.order,
    CYRILLIC: cyrillic.order,
    MARKS: marks(),
  };
}

function tableSource(value: string | readonly string[]): string {
  return typeof value === "string" ? literal(value) : `[${value.map(literal).join(", ")}]`;
}

function withTable(source: string, name: string, value: string | readonly string[]): string {
  const declaration = new RegExp(`\\nconst ${name} =[\\s\\S]*?;\\n`);
  if (!declaration.test(source)) throw new Error(`collation: const ${name} not found in ${TABLES_FILE}`);

  return source.replace(declaration, () => `\nconst ${name} = ${tableSource(value)};\n`);
}

export default function collationFiles(): IntlFile[] {
  const tables = Object.entries(collationTables());
  const content = tables.reduce((source, [name, value]) => withTable(source, name, value), readRepoFile(TABLES_FILE));

  return [{path: TABLES_FILE, content, format: true}];
}
