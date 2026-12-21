import type {CrGlue, CrToken} from "./types.js";

const LETTER = /[A-Za-z]/;
const GLUE_SLOT = /(\{[01]\})/;

const templateCache = new Map<string, readonly CrToken[]>();

function readQuoted(pattern: string, start: number): readonly [string, number] {
  let text = "";
  let index = start + 1;
  for (; index < pattern.length; index++) {
    const character = pattern.charAt(index);
    if (character !== "'") text += character;
    else if (pattern.charAt(index + 1) === "'") {
      text += "'";
      index++;
    } else break;
  }

  return [text, index + 1];
}

function letterRunEnd(pattern: string, start: number): number {
  const letter = pattern.charAt(start);
  let end = start;
  while (pattern.charAt(end) === letter) end++;

  return end;
}

function tokenize(pattern: string): CrToken[] {
  const tokens: CrToken[] = [];
  let literal = "";
  let index = 0;
  while (index < pattern.length) {
    const character = pattern.charAt(index);
    if (character === "'" && pattern.charAt(index + 1) === "'") {
      literal += "'";
      index += 2;
    } else if (character === "'") {
      const [text, end] = readQuoted(pattern, index);
      literal += text;
      index = end;
    } else if (LETTER.test(character)) {
      if (literal) tokens.push({literal});
      literal = "";
      const end = letterRunEnd(pattern, index);
      tokens.push({letter: character, count: end - index});
      index = end;
    } else {
      literal += character;
      index++;
    }
  }
  if (literal) tokens.push({literal});

  return tokens;
}

export function parseTemplate(pattern: string): readonly CrToken[] {
  let tokens = templateCache.get(pattern);
  if (!tokens) {
    tokens = tokenize(pattern);
    templateCache.set(pattern, tokens);
  }

  return tokens;
}

export function literalText(pattern: string): string {
  let text = "";
  for (const token of parseTemplate(pattern)) if ("literal" in token) text += token.literal;

  return text;
}

export function parseGlue(glue: string): CrGlue {
  return glue
    .split(GLUE_SLOT)
    .filter((piece) => piece !== "")
    .map((piece) => (piece === "{1}" ? 1 : piece === "{0}" ? 0 : literalText(piece)));
}

export function joinGlue<T>(glue: CrGlue, date: readonly T[], time: readonly T[], literal: (value: string) => T): T[] {
  return glue.flatMap((piece) => (piece === 1 ? date : piece === 0 ? time : [literal(piece)]));
}
