import {CrDOMException} from "./dom-exception.js";
import {requireArgs} from "./webidl/args.js";
import {installMissing} from "./webidl/define.js";

const CHUNK = 0x2000;
const ALPHABET = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
const MISSING = -1;
const SEXTET_VALUES: Readonly<Record<string, number>> = Object.fromEntries(Array.from(ALPHABET, (letter, value) => [letter, value]));

function invalidCharacter(message: string): CrDOMException {
  return new CrDOMException(message, "InvalidCharacterError");
}

function latin1ByteAt(data: string, index: number): number {
  if (index >= data.length) return MISSING;

  const unit = data.charCodeAt(index);
  if (unit > 0xff) throw invalidCharacter("Failed to execute 'btoa': The string to be encoded contains characters outside of the Latin1 range.");

  return unit;
}

function encodeGroup(first: number, second: number, third: number): string {
  const secondHigh = second === MISSING ? 0 : second >> 4;
  const thirdHigh = third === MISSING ? 0 : third >> 6;

  return (
    ALPHABET[first >> 2] +
    ALPHABET[((first & 3) << 4) | secondHigh] +
    (second === MISSING ? "=" : ALPHABET[((second & 15) << 2) | thirdHigh]) +
    (third === MISSING ? "=" : ALPHABET[third & 63])
  );
}

export function crBtoa(...args: [data: unknown]): string {
  requireArgs("btoa", args.length);

  const data = String(args[0]);
  const parts: string[] = [];
  let out = "";
  for (let i = 0; i < data.length; i += 3) {
    out += encodeGroup(latin1ByteAt(data, i), latin1ByteAt(data, i + 1), latin1ByteAt(data, i + 2));
    if (out.length >= CHUNK) {
      parts.push(out);
      out = "";
    }
  }
  parts.push(out);

  return parts.join("");
}

function forgivingBase64(input: string): string {
  let data = input.replace(/[\t\n\f\r ]+/g, "");
  if (data.length % 4 === 0) data = data.replace(/={1,2}$/, "");
  if (data.length % 4 === 1 || /[^A-Za-z0-9+/]/.test(data)) {
    throw invalidCharacter("Failed to execute 'atob': The string to be decoded is not correctly encoded.");
  }

  return data;
}

export function crAtob(...args: [data: unknown]): string {
  requireArgs("atob", args.length);

  const data = forgivingBase64(String(args[0]));
  const parts: string[] = [];
  let units: number[] = [];
  let buffer = 0;
  let bits = 0;
  for (let i = 0; i < data.length; i++) {
    buffer = ((buffer << 6) | SEXTET_VALUES[data[i]]) & 0xffffff;
    bits += 6;
    if (bits < 8) continue;

    bits -= 8;
    units.push((buffer >> bits) & 0xff);
    if (units.length >= CHUNK) {
      parts.push(String.fromCharCode.apply(null, units));
      units = [];
    }
  }
  parts.push(String.fromCharCode.apply(null, units));

  return parts.join("");
}

export function installBase64(globals: object): void {
  installMissing(globals, {atob: crAtob, btoa: crBtoa});
}
