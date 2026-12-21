import {literalText, parseTemplate} from "./template.js";
import type {CrToken} from "./types.js";

export interface CrRangeTemplate {
  readonly prefix: readonly CrToken[];
  readonly start: readonly CrToken[];
  readonly separator: string;
  readonly end: readonly CrToken[];
  readonly suffix: readonly CrToken[];
}

interface CrRangeRun {
  readonly source: string;
  text: string;
}

function rangeRuns(pattern: string): CrRangeRun[] {
  let current: CrRangeRun = {source: "=", text: ""};
  const runs = [current];
  let quoted = false;
  for (const character of pattern) {
    if (character === "'") quoted = !quoted;
    if (!quoted && (character === "<" || character === ">" || character === "=")) {
      current = {source: character, text: ""};
      runs.push(current);
    } else {
      current.text += character;
    }
  }

  return runs;
}

function runText(runs: readonly CrRangeRun[], from: number, to: number, source?: string): string {
  return runs
    .slice(from, to)
    .filter((run) => source === undefined || run.source === source)
    .map((run) => run.text)
    .join("");
}

export default function parseRangeTemplate(pattern: string): CrRangeTemplate {
  const runs = rangeRuns(pattern);
  const sources = runs.map((run) => run.source);
  const first = sources.indexOf("<");
  const firstEnd = sources.indexOf(">");
  const lastEnd = Math.max(0, sources.lastIndexOf(">"));

  return {
    prefix: parseTemplate(runText(runs, 0, first)),
    start: parseTemplate(runText(runs, first, firstEnd, "<")),
    separator: literalText(runText(runs, first + 1, firstEnd, "=")),
    end: parseTemplate(runText(runs, firstEnd, lastEnd + 1, ">")),
    suffix: parseTemplate(runText(runs, lastEnd + 1, runs.length)),
  };
}
