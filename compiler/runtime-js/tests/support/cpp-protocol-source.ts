import {readFileSync} from "node:fs";
import {join} from "node:path";

const PROTOCOL_DIR = join(import.meta.dir, "../../../../runtime/src/protocol");

const STRINGS_AND_COMMENTS = /"(?:[^"\\]|\\.)*"|\/\/[^\n]*|\/\*[\s\S]*?\*\//g;

const INTEGER = /^\(?\s*(0[xX][0-9a-fA-F]+|0[bB][01]+|\d+)\s*[uUlL]*\s*\)?$/;

const ESCAPES: Readonly<Record<string, string>> = {
  n: "\n",
  r: "\r",
  t: "\t",
  v: "\v",
  f: "\f",
  b: "\b",
  "0": "\0",
};

function withoutComments(source: string): string {
  return source.replace(STRINGS_AND_COMMENTS, (token) => (token.startsWith('"') ? token : " "));
}

function integerLiteral(text: string): number | null {
  const digits = INTEGER.exec(text.trim())?.[1];
  if (digits === undefined) return null;

  const value = Number(digits);

  return Number.isInteger(value) ? value : null;
}

function unescapeLiteral(literal: string): string {
  return literal.replace(/\\(.)/g, (_, escaped: string) => ESCAPES[escaped] ?? escaped);
}

export class CppProtocolSource {
  private readonly text: string;

  constructor(private readonly file: string) {
    this.text = withoutComments(readFileSync(join(PROTOCOL_DIR, file), "utf8"));
  }

  enumValues(name: string): Map<string, number> {
    const body = this.bodyAfter(new RegExp(`\\benum\\s+(?:class\\s+|struct\\s+)?${name}\\s*:\\s*uint8_t\\s*\\{`), `enum ${name}`);
    const values = new Map<string, number>();
    let next = 0;
    for (const part of body.split(",")) {
      const member = part.trim();
      if (member.length === 0) continue;

      const parsed = /^([A-Za-z_]\w*)\s*(?:=\s*([\s\S]+))?$/.exec(member);
      if (!parsed?.[1]) this.fail(`enum ${name} has an unparsable member: ${JSON.stringify(member)}`);

      const value = parsed[2] === undefined ? next : this.integer(parsed[2], `enum ${name} member ${parsed[1]}`);
      values.set(parsed[1], value);
      next = value + 1;
    }
    if (values.size === 0) this.fail(`enum ${name} has no members`);

    return values;
  }

  constant(name: string): number {
    const match = new RegExp(`(?:\\b(?:inline|static|constexpr|const)\\s+)+uint32_t\\s+${name}\\s*=\\s*([^;]+);`).exec(this.text);
    if (!match?.[1]) this.fail(`uint32_t ${name} not found`);

    return this.integer(match[1], name);
  }

  define(name: string): number {
    const match = new RegExp(`^[^\\S\\n]*#[^\\S\\n]*define[^\\S\\n]+${name}\\b(.*)$`, "m").exec(this.text);
    if (match?.[1] === undefined) this.fail(`#define ${name} not found`);

    return this.integer(match[1], `#define ${name}`);
  }

  stringArray(name: string): string[] {
    const body = this.bodyAfter(new RegExp(`static\\s+const\\s+char\\s*\\*\\s*const\\s+${name}\\s*\\[\\s*\\]\\s*=\\s*\\{`), `${name}[]`);
    const items: string[] = [];
    let pending: string | null = null;
    for (const [token] of body.matchAll(/"(?:[^"\\]|\\.)*"|,|\S/g)) {
      if (token === ",") {
        if (pending !== null) items.push(pending);
        pending = null;
      } else if (token.startsWith('"')) {
        pending = (pending ?? "") + unescapeLiteral(token.slice(1, -1));
      } else {
        this.fail(`unexpected ${JSON.stringify(token)} inside ${name}[]; only string literals were expected`);
      }
    }
    if (pending !== null) items.push(pending);
    if (items.length === 0) this.fail(`${name}[] parsed as empty, so the initializer did not match`);

    return items;
  }

  private bodyAfter(open: RegExp, what: string): string {
    const match = open.exec(this.text);
    if (!match) this.fail(`${what} not found`);

    const start = match.index + match[0].length;
    const end = this.text.indexOf("}", start);
    if (end < 0) this.fail(`${what} is unterminated`);

    return this.text.slice(start, end);
  }

  private integer(text: string, what: string): number {
    const value = integerLiteral(text);
    if (value === null) this.fail(`${what} is not a plain integer: ${JSON.stringify(text.trim())}`);

    return value;
  }

  private fail(message: string): never {
    throw new Error(`${this.file}: ${message}`);
  }
}
