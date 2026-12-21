const COMMENTS_AND_STRINGS = /\/\*[\s\S]*?\*\/|"(?:[^"\\\n]|\\[\s\S])*"?|'(?:[^'\\\n]|\\[\s\S])*'?|(?<![\w-])url\((?!\s*["'])[^)]*\)?/gi;

const PROPERTY_PATTERNS = new Map<string, RegExp>();

function blank(text: string): string {
  return text.replace(/[^\n]/g, " ");
}

export function maskCommentsAndStrings(source: string): string {
  return source.replace(COMMENTS_AND_STRINGS, blank);
}

export function blankNestedBlocks(block: string): string {
  let depth = 0;
  let kept = 0;
  let out = "";
  for (let index = 0; index < block.length; index++) {
    const char = block[index];
    if (char === "{" && depth++ === 0) {
      out += block.slice(kept, index);
      kept = index;
    } else if (char === "}" && depth > 0 && --depth === 0) {
      out += blank(block.slice(kept, index + 1));
      kept = index + 1;
    }
  }

  const rest = block.slice(kept);

  return out + (depth > 0 ? blank(rest) : rest);
}

function escapeRegExp(text: string): string {
  return text.replace(/[.*+?^${}()|[\]\\]/g, "\\$&");
}

function propertyPattern(property: string): RegExp {
  let pattern = PROPERTY_PATTERNS.get(property);
  if (!pattern) {
    pattern = new RegExp(`(^|[;{}\\s])((?:-[a-z]+-)?${escapeRegExp(property)})\\s*:`, "gi");
    PROPERTY_PATTERNS.set(property, pattern);
  }

  return pattern;
}

function firstFreeMatch(pattern: RegExp, text: string, from: number, taken: ReadonlySet<number>): number | null {
  pattern.lastIndex = from;
  for (let match = pattern.exec(text); match; match = pattern.exec(text)) {
    const at = match.index + (match[1] ?? "").length;
    if (!taken.has(at)) return at;
  }

  return null;
}

export function findProperty(block: string, property: string, from: number, taken: ReadonlySet<number>): number | null {
  const pattern = propertyPattern(property);

  return firstFreeMatch(pattern, block, from, taken) ?? firstFreeMatch(pattern, block, 0, taken);
}

export function previousDelimiter(text: string, offset: number): number {
  return Math.max(...[";", "{", "}"].map((delimiter) => text.lastIndexOf(delimiter, offset - 1)));
}

export function firstMatchFrom(pattern: RegExp, text: string, from: number, limit: number): number {
  pattern.lastIndex = from;

  return Math.min(pattern.exec(text)?.index ?? limit, limit);
}

export function lineStartsOf(text: string): number[] {
  const starts = [0];
  for (let index = 0; index < text.length; index++) {
    if (text.charCodeAt(index) === 10) starts.push(index + 1);
  }

  return starts;
}

export function lineIndexAt(lineStarts: readonly number[], offset: number): number {
  let low = 0;
  let high = lineStarts.length - 1;
  while (low < high) {
    const middle = (low + high + 1) >> 1;
    if ((lineStarts[middle] ?? Number.POSITIVE_INFINITY) <= offset) low = middle;
    else high = middle - 1;
  }

  return low;
}

export function collapsedText(text: string): string {
  return text.replace(/\s+/g, " ").trim();
}
