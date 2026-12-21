import {codePoints} from "./code-points.js";

const FORBIDDEN_HOST: ReadonlySet<number> = new Set(codePoints("\0\t\n\r #/:<>?@[\\]^|"));

export function isForbiddenHostCodePoint(codePoint: number): boolean {
  return FORBIDDEN_HOST.has(codePoint);
}
