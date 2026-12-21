export const REPLACEMENT = 0xfffd;

export function isHigh(unit: number): boolean {
  return unit >= 0xd800 && unit <= 0xdbff;
}

export function isLow(unit: number): boolean {
  return unit >= 0xdc00 && unit <= 0xdfff;
}

export function isSurrogate(unit: number): boolean {
  return unit >= 0xd800 && unit <= 0xdfff;
}

export function combineSurrogates(high: number, low: number): number {
  return 0x10000 + ((high - 0xd800) << 10) + (low - 0xdc00);
}

export function scalarAt(text: string, index: number): number {
  const unit = text.charCodeAt(index);
  if (!isSurrogate(unit)) return unit;

  if (isHigh(unit) && index + 1 < text.length) {
    const low = text.charCodeAt(index + 1);
    if (isLow(low)) return combineSurrogates(unit, low);
  }

  return REPLACEMENT;
}

export function scalarUnits(codePoint: number): number {
  return codePoint > 0xffff ? 2 : 1;
}

export function scalarSize(codePoint: number): number {
  return codePoint < 0x80 ? 1 : codePoint < 0x800 ? 2 : codePoint < 0x10000 ? 3 : 4;
}

export function writeUtf8(out: Uint8Array, position: number, codePoint: number): number {
  if (codePoint < 0x80) {
    out[position] = codePoint;

    return position + 1;
  }
  if (codePoint < 0x800) {
    out[position] = 0xc0 | (codePoint >> 6);
    out[position + 1] = 0x80 | (codePoint & 0x3f);

    return position + 2;
  }
  if (codePoint < 0x10000) {
    out[position] = 0xe0 | (codePoint >> 12);
    out[position + 1] = 0x80 | ((codePoint >> 6) & 0x3f);
    out[position + 2] = 0x80 | (codePoint & 0x3f);

    return position + 3;
  }
  out[position] = 0xf0 | (codePoint >> 18);
  out[position + 1] = 0x80 | ((codePoint >> 12) & 0x3f);
  out[position + 2] = 0x80 | ((codePoint >> 6) & 0x3f);
  out[position + 3] = 0x80 | (codePoint & 0x3f);

  return position + 4;
}

export function utf8Length(text: string, from = 0): number {
  let length = 0;
  for (let i = from; i < text.length; ) {
    if (text.charCodeAt(i) < 0x80) {
      length++;
      i++;
      continue;
    }
    const codePoint = scalarAt(text, i);
    length += scalarSize(codePoint);
    i += scalarUnits(codePoint);
  }

  return length;
}

function writeAsciiPrefix(text: string, out: Uint8Array): number {
  let i = 0;
  for (; i < text.length; i++) {
    const unit = text.charCodeAt(i);
    if (unit >= 0x80) break;

    out[i] = unit;
  }

  return i;
}

function writeScalars(text: string, from: number, out: Uint8Array, at: number): void {
  let position = at;
  for (let i = from; i < text.length; ) {
    const unit = text.charCodeAt(i);
    if (unit < 0x80) {
      out[position++] = unit;
      i++;
      continue;
    }
    const codePoint = scalarAt(text, i);
    position = writeUtf8(out, position, codePoint);
    i += scalarUnits(codePoint);
  }
}

export function utf8Encode(text: string): Uint8Array {
  const ascii = new Uint8Array(text.length);
  const asciiEnd = writeAsciiPrefix(text, ascii);
  if (asciiEnd === text.length) return ascii;

  const out = new Uint8Array(asciiEnd + utf8Length(text, asciiEnd));
  out.set(ascii.subarray(0, asciiEnd));
  writeScalars(text, asciiEnd, out, asciiEnd);

  return out;
}
