import {CrBoundedCache} from "./bounded-cache.js";

const EMAIL = /^[a-zA-Z0-9.!#$%&'*+/=?^_`{|}~-]+@[a-zA-Z0-9](?:[a-zA-Z0-9-]{0,61}[a-zA-Z0-9])?(?:\.[a-zA-Z0-9](?:[a-zA-Z0-9-]{0,61}[a-zA-Z0-9])?)*$/;

const SCHEME = /^[a-zA-Z][a-zA-Z\d+.-]*:/;

const SPECIAL_SCHEMES: ReadonlySet<string> = new Set(["http:", "https:", "ws:", "wss:", "ftp:"]);

const AUTHORITY = /^[/\\]*([^/\\?#]*)/;

const HOST_AND_PORT = /^(?:[^\s#%/:<>?@[\\\]^|]+|\[[\da-fA-F:.]+\])(?::\d*)?$/;

const UNICODE_SETS = "v";

const PATTERN_FLAGS = supportsUnicodeSets() ? UNICODE_SETS : "u";

const patterns = new CrBoundedCache<RegExp | null>(64);

function supportsUnicodeSets(): boolean {
  try {
    return new RegExp("", UNICODE_SETS).flags === UNICODE_SETS;
  } catch {
    return false;
  }
}

export function splitEmailList(value: string): string[] {
  return value.split(",").map((entry) => entry.trim());
}

export function isEmail(value: string): boolean {
  return EMAIL.test(value);
}

function hasHost(afterScheme: string): boolean {
  const authority = AUTHORITY.exec(afterScheme)?.[1] ?? "";

  return HOST_AND_PORT.test(authority.slice(authority.lastIndexOf("@") + 1));
}

export function isAbsoluteUrl(value: string): boolean {
  const scheme = SCHEME.exec(value)?.[0].toLowerCase();
  if (scheme === undefined) return false;

  return !SPECIAL_SCHEMES.has(scheme) || hasHost(value.slice(scheme.length));
}

function compilePattern(pattern: string): RegExp | null {
  try {
    return new RegExp(`^(?:${pattern})$`, PATTERN_FLAGS);
  } catch {
    return null;
  }
}

export function matchesPattern(pattern: string, value: string): boolean {
  return patterns.getOrCreate(pattern, compilePattern)?.test(value) ?? true;
}
