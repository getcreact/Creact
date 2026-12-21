import type {CrZoneRule, CrZoneTransition} from "./types.js";

export const MINUTE = 60000;

export function base36(text: string): number {
  return Number.parseInt(text, 36);
}

export function expandFrontCoded(coded: string): string[] {
  const names: string[] = [];
  let previous = "";
  for (const entry of coded.split("|")) {
    previous = previous.slice(0, base36(entry.charAt(0))) + entry.slice(1);
    names.push(previous);
  }

  return names;
}

export function base36List(dotted: string): number[] {
  return dotted.split(".").map(base36);
}

function decodeTransition(text: string): CrZoneTransition {
  const [month = 0, weekday = 0, day = 0, time = 0] = base36List(text);

  return {month, weekday, day, time};
}

export function decodeRule(text: string): CrZoneRule {
  const [toDst = "", toStd = "", delta = ""] = text.split("/");

  return {toDst: decodeTransition(toDst), toStd: decodeTransition(toStd), delta: base36(delta)};
}
