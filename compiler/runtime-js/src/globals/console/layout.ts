import type {CrInspectContext} from "./types.js";

const SEPARATOR_SPACE = 2;

function isBelowBreakLength(context: CrInspectContext, output: string[], start: number, base: string): boolean {
  let totalLength = output.length + start;
  if (totalLength + output.length > context.breakLength) return false;
  for (const entry of output) {
    totalLength += entry.length;
    if (totalLength > context.breakLength) return false;
  }

  return base === "" || base.indexOf("\n") === -1;
}

export default function reduceToSingleString(
  context: CrInspectContext,
  input: string[],
  base: string,
  braces: readonly [string, string],
  arrayLike: boolean,
  recurseTimes: number,
  value: object,
): string {
  const lead = base ? `${base} ` : "";
  let output = input;
  if (context.compact >= 1) {
    const entries = output.length;
    if (arrayLike && entries > 6) {
      output = groupArrayElements(context, output, value as ArrayLike<unknown>);
    }
    if (context.currentDepth - recurseTimes < context.compact && entries === output.length) {
      const start = output.length + context.indentation + braces[0].length + base.length + 10;
      if (isBelowBreakLength(context, output, start, base)) {
        const joined = output.join(", ");
        if (joined.indexOf("\n") === -1) return `${lead}${braces[0]} ${joined} ${braces[1]}`;
      }
    }
  }
  const indentation = `\n${" ".repeat(context.indentation)}`;

  return `${lead}${braces[0]}${indentation}  ${output.join(`,${indentation}  `)}${indentation}${braces[1]}`;
}

function columnCount(context: CrInspectContext, outputLength: number, totalLength: number, maxLength: number, entries: number): number {
  const actualMax = maxLength + SEPARATOR_SPACE;
  const averageBias = Math.sqrt(actualMax - totalLength / entries);
  const biasedMax = Math.max(actualMax - 3 - averageBias, 1);

  return Math.min(Math.round(Math.sqrt(2.5 * biasedMax * outputLength) / biasedMax), Math.floor((context.breakLength - context.indentation) / actualMax), context.compact * 4, 15);
}

function allNumeric(value: ArrayLike<unknown>, count: number): boolean {
  for (let i = 0; i < count; i++) {
    if (typeof value[i] !== "number" && typeof value[i] !== "bigint") return false;
  }

  return true;
}

interface CrEntryWidths {
  readonly lengths: number[];
  readonly total: number;
  readonly max: number;
}

function measureEntries(output: readonly string[], count: number): CrEntryWidths {
  const lengths: number[] = [];
  let total = 0;
  let max = 0;
  for (let i = 0; i < count; i++) {
    const length = output[i].length;
    lengths[i] = length;
    total += length + SEPARATOR_SPACE;
    if (max < length) max = length;
  }

  return {lengths, total, max};
}

function columnWidths(lengths: readonly number[], columns: number, count: number): number[] {
  const widths: number[] = [];
  for (let i = 0; i < columns; i++) {
    let lineLength = 0;
    for (let j = i; j < count; j += columns) {
      if (lengths[j] > lineLength) lineLength = lengths[j];
    }
    widths.push(lineLength + SEPARATOR_SPACE);
  }

  return widths;
}

function formatRow(output: readonly string[], start: number, end: number, widths: readonly number[], numeric: boolean): string {
  let text = "";
  let j = start;
  for (; j < end - 1; j++) {
    const cell = `${output[j]}, `;
    text += numeric ? cell.padStart(widths[j - start]) : cell.padEnd(widths[j - start]);
  }

  return text + (numeric ? output[j].padStart(widths[j - start] - SEPARATOR_SPACE) : output[j]);
}

function groupArrayElements(context: CrInspectContext, output: string[], value: ArrayLike<unknown>): string[] {
  const truncated = context.maxArrayLength < output.length;
  const outputLength = truncated ? output.length - 1 : output.length;
  const entries = measureEntries(output, outputLength);
  const actualMax = entries.max + SEPARATOR_SPACE;
  if (actualMax * 3 + context.indentation >= context.breakLength || (entries.total / actualMax <= 5 && entries.max > 6)) {
    return output;
  }
  const columns = columnCount(context, outputLength, entries.total, entries.max, output.length);
  if (columns <= 1) return output;
  const widths = columnWidths(entries.lengths, columns, output.length);
  const numeric = allNumeric(value, output.length);
  const grouped: string[] = [];
  for (let i = 0; i < outputLength; i += columns) {
    grouped.push(formatRow(output, i, Math.min(i + columns, outputLength), widths, numeric));
  }
  if (truncated) grouped.push(output[outputLength]);

  return grouped;
}
