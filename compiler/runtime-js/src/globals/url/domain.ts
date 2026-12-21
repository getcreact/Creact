import {codePoints, FULL_STOP, fromCodePoints, isAscii, PERCENT_SIGN} from "./code-points.js";
import {isForbiddenHostCodePoint} from "./forbidden-host.js";
import {hasValidJoiners} from "./joiners.js";
import {punycodeDecode, punycodeEncode} from "./punycode.js";

const IGNORED_IN_DOMAIN: ReadonlySet<number> = new Set([
  0xad, 0x34f, 0x180b, 0x180c, 0x180d, 0x200b, 0x2060, 0xfeff, 0xfe00, 0xfe01, 0xfe02, 0xfe03, 0xfe04, 0xfe05, 0xfe06, 0xfe07, 0xfe08, 0xfe09, 0xfe0a, 0xfe0b, 0xfe0c, 0xfe0d, 0xfe0e, 0xfe0f,
]);

const DOMAIN_DOTS = /[。．｡]/g;
const MAPPED_FULL_STOPS: ReadonlySet<number> = new Set([0x3002, 0xff0e, 0xff61]);
const PUNYCODE_PREFIX = "xn--";

function mapsToFullStop(codePoint: number): boolean {
  return codePoint !== FULL_STOP && !MAPPED_FULL_STOPS.has(codePoint) && String.fromCodePoint(codePoint).normalize("NFKC").includes(".");
}

function isForbiddenDomainCodePoint(codePoint: number): boolean {
  return isForbiddenHostCodePoint(codePoint) || codePoint <= 0x1f || codePoint === PERCENT_SIGN || codePoint === 0x7f;
}

function isC1Control(codePoint: number): boolean {
  return codePoint >= 0x80 && codePoint <= 0x9f;
}

function mapDomain(domain: string): string {
  return fromCodePoints(codePoints(domain).filter((codePoint) => !IGNORED_IN_DOMAIN.has(codePoint)))
    .normalize("NFKC")
    .toLowerCase()
    .normalize("NFC")
    .replace(DOMAIN_DOTS, ".");
}

function isValidPunycodeLabel(encoded: string): boolean {
  const decoded = punycodeDecode(encoded);

  return decoded !== null && !isAscii(decoded) && !codePoints(decoded).some(isC1Control) && mapDomain(decoded) === decoded && hasValidJoiners(decoded);
}

function unicodeLabels(domain: string): string[] | null {
  if (isAscii(domain)) return domain.toLowerCase().split(".");
  if (codePoints(domain).some(mapsToFullStop)) return null;

  return mapDomain(domain).split(".");
}

function asciiLabel(label: string): string | null {
  if (label.startsWith(PUNYCODE_PREFIX)) return isValidPunycodeLabel(label.slice(PUNYCODE_PREFIX.length)) ? label : null;

  if (isAscii(label)) return label;

  return hasValidJoiners(label) ? `${PUNYCODE_PREFIX}${punycodeEncode(label)}` : null;
}

export function domainToASCII(domain: string): string | null {
  const labels = unicodeLabels(domain);
  if (labels === null) return null;

  const asciiLabels: string[] = [];
  for (const label of labels) {
    const ascii = asciiLabel(label);
    if (ascii === null) return null;

    asciiLabels.push(ascii);
  }
  const result = asciiLabels.join(".");

  return result === "" || codePoints(result).some(isForbiddenDomainCodePoint) ? null : result;
}
