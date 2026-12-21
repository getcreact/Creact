import {utf8Decode} from "../encoding/decoders.js";
import {utf8Encode, writeUtf8} from "../encoding/utf8.js";
import {codePoints, hexValue, isHexDigit, PERCENT_SIGN, SPACE} from "./code-points.js";

type EncodeSet = (codePoint: number) => boolean;

function extendSet(base: EncodeSet, extra: string): EncodeSet {
  const extraCodePoints = new Set<number>(codePoints(extra));

  return (codePoint) => extraCodePoints.has(codePoint) || base(codePoint);
}

export const C0_CONTROL_SET: EncodeSet = (codePoint) => codePoint < 0x20 || codePoint > 0x7e;
export const FRAGMENT_SET = extendSet(C0_CONTROL_SET, ' "<>`');
export const QUERY_SET = extendSet(C0_CONTROL_SET, ' "#<>');
export const SPECIAL_QUERY_SET = extendSet(QUERY_SET, "'");
export const PATH_SET = extendSet(QUERY_SET, "?^`{}");
export const USERINFO_SET = extendSet(PATH_SET, "/:;=@[\\]|");
const COMPONENT_SET = extendSet(USERINFO_SET, "$%&+,");
export const FORM_SET = extendSet(COMPONENT_SET, "!'()~");

const HEX_DIGITS = "0123456789ABCDEF";
const UTF8_SCRATCH = new Uint8Array(4);

export function percentEncode(codePoint: number, set: EncodeSet, spaceAsPlus = false): string {
  if (spaceAsPlus && codePoint === SPACE) return "+";

  if (!set(codePoint)) return String.fromCodePoint(codePoint);

  const length = writeUtf8(UTF8_SCRATCH, 0, codePoint);
  let encoded = "";
  for (let index = 0; index < length; index++) {
    const byte = UTF8_SCRATCH[index];
    encoded += `%${HEX_DIGITS[byte >> 4]}${HEX_DIGITS[byte & 0xf]}`;
  }

  return encoded;
}

export function encodeString(text: string, set: EncodeSet, spaceAsPlus = false): string {
  let encoded = "";
  for (const codePoint of codePoints(text)) encoded += percentEncode(codePoint, set, spaceAsPlus);

  return encoded;
}

function isPercentEscape(bytes: Uint8Array, index: number): boolean {
  return bytes[index] === PERCENT_SIGN && index + 2 < bytes.length && isHexDigit(bytes[index + 1]) && isHexDigit(bytes[index + 2]);
}

export function percentDecodeBytes(text: string): Uint8Array {
  const bytes = utf8Encode(text);
  const decoded = new Uint8Array(bytes.length);
  let length = 0;
  for (let index = 0; index < bytes.length; index++) {
    if (isPercentEscape(bytes, index)) {
      decoded[length++] = hexValue(bytes[index + 1]) * 16 + hexValue(bytes[index + 2]);
      index += 2;
    } else {
      decoded[length++] = bytes[index];
    }
  }

  return decoded.subarray(0, length);
}

export function percentDecode(text: string): string {
  return utf8Decode(percentDecodeBytes(text));
}
