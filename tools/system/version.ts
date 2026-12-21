import {capture} from "./process.js";

interface Version {
  readonly major: number;
  readonly minor: number;
  readonly patch: number;
  readonly raw: string;
}

export function parseVersion(text: string): Version | null {
  const match = /(\d+)\.(\d+)(?:\.(\d+))?/.exec(text);
  if (!match) return null;

  return {
    major: Number(match[1]),
    minor: Number(match[2]),
    patch: Number(match[3] ?? 0),
    raw: match[0],
  };
}

export function toolVersion(exe: string): Version | null {
  return parseVersion(capture(exe, ["--version"]).stdout);
}

export function atLeast(version: Version, major: number, minor = 0): boolean {
  if (version.major !== major) return version.major > major;

  return version.minor >= minor;
}

function compareVersion(version: Version, major: number, minor: number, patch: number): number {
  if (version.major !== major) return version.major - major;

  if (version.minor !== minor) return version.minor - minor;

  return version.patch - patch;
}

const RANGE_BOUND = /^\s*(\^|>=)\s*(\d+)(?:\.(\d+))?(?:\.(\d+))?/;

function boundAllows(part: string, version: Version): boolean {
  const hit = RANGE_BOUND.exec(part);
  if (!hit) return false;

  const major = Number(hit[2]);
  if (compareVersion(version, major, Number(hit[3] ?? 0), Number(hit[4] ?? 0)) < 0) return false;

  return hit[1] === ">=" || version.major === major;
}

export function rangeAllows(range: string, version: Version): boolean {
  return range.split("||").some((part) => boundAllows(part, version));
}
