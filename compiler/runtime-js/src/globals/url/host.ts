import {codePoints, LEFT_BRACKET, RIGHT_BRACKET} from "./code-points.js";
import {domainToASCII} from "./domain.js";
import {isForbiddenHostCodePoint} from "./forbidden-host.js";
import {endsInANumber, ipv4Host} from "./ipv4.js";
import {ipv6Host} from "./ipv6.js";
import {C0_CONTROL_SET, encodeString, percentDecode} from "./percent.js";

function parseOpaqueHost(input: string): string | null {
  if (codePoints(input).some(isForbiddenHostCodePoint)) return null;

  return encodeString(input, C0_CONTROL_SET);
}

function parseBracketedHost(input: string): string | null {
  if (input.length < 2 || input.charCodeAt(input.length - 1) !== RIGHT_BRACKET) return null;

  return ipv6Host(input.slice(1, -1));
}

export function parseHost(input: string, isOpaque: boolean): string | null {
  if (input.charCodeAt(0) === LEFT_BRACKET) return parseBracketedHost(input);

  if (isOpaque) return parseOpaqueHost(input);

  const ascii = domainToASCII(percentDecode(input));
  if (ascii === null) return null;

  return endsInANumber(ascii) ? ipv4Host(ascii) : ascii;
}
