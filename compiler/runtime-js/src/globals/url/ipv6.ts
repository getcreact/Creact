import {isDigitCode} from "../../reconciler/style/text-scan.js";
import {COLON, codePoints, EOF, FULL_STOP, hexValue, isHexDigit} from "./code-points.js";

type CodePointAt = (index: number) => number;

const PIECE_COUNT = 8;

function readEmbeddedIPv4(codePointAt: CodePointAt, start: number, address: number[], firstPiece: number): number | null {
  let pointer = start;
  let pieceIndex = firstPiece;
  let numbersSeen = 0;
  while (codePointAt(pointer) !== EOF) {
    if (numbersSeen > 0) {
      if (codePointAt(pointer) !== FULL_STOP || numbersSeen >= 4) return null;

      pointer++;
    }
    if (!isDigitCode(codePointAt(pointer))) return null;

    let piece: number | null = null;
    while (isDigitCode(codePointAt(pointer))) {
      if (piece === 0) return null;

      piece = (piece ?? 0) * 10 + codePointAt(pointer) - 0x30;
      if (piece > 255) return null;

      pointer++;
    }
    address[pieceIndex] = address[pieceIndex] * 0x100 + (piece ?? 0);
    numbersSeen++;
    if (numbersSeen === 2 || numbersSeen === 4) pieceIndex++;
  }

  return numbersSeen === 4 ? pieceIndex : null;
}

function moveCompressedPieces(address: number[], compress: number, pieceCount: number): void {
  let swaps = pieceCount - compress;
  let pieceIndex = PIECE_COUNT - 1;
  while (pieceIndex !== 0 && swaps > 0) {
    const other = compress + swaps - 1;
    [address[pieceIndex], address[other]] = [address[other], address[pieceIndex]];
    pieceIndex--;
    swaps--;
  }
}

function parseIPv6(input: readonly number[]): number[] | null {
  const address = new Array<number>(PIECE_COUNT).fill(0);
  let pieceIndex = 0;
  let compress: number | null = null;
  let pointer = 0;
  const codePointAt: CodePointAt = (index) => (index < input.length ? input[index] : EOF);

  if (codePointAt(pointer) === COLON) {
    if (codePointAt(pointer + 1) !== COLON) return null;

    pointer += 2;
    compress = ++pieceIndex;
  }

  while (codePointAt(pointer) !== EOF) {
    if (pieceIndex === PIECE_COUNT) return null;

    if (codePointAt(pointer) === COLON) {
      if (compress !== null) return null;

      pointer++;
      compress = ++pieceIndex;
      continue;
    }

    let value = 0;
    let length = 0;
    while (length < 4 && isHexDigit(codePointAt(pointer))) {
      value = value * 16 + hexValue(codePointAt(pointer));
      pointer++;
      length++;
    }

    if (codePointAt(pointer) === FULL_STOP) {
      if (length === 0 || pieceIndex > PIECE_COUNT - 2) return null;

      const end = readEmbeddedIPv4(codePointAt, pointer - length, address, pieceIndex);
      if (end === null) return null;

      pieceIndex = end;
      break;
    }

    if (codePointAt(pointer) === COLON) {
      pointer++;
      if (codePointAt(pointer) === EOF) return null;
    } else if (codePointAt(pointer) !== EOF) {
      return null;
    }
    address[pieceIndex++] = value;
  }

  if (compress !== null) moveCompressedPieces(address, compress, pieceIndex);
  else if (pieceIndex !== PIECE_COUNT) return null;

  return address;
}

function longestZeroRun(address: readonly number[]): number {
  let best = -1;
  let bestLength = 1;
  for (let start = 0; start < PIECE_COUNT; ) {
    let end = start;
    while (end < PIECE_COUNT && address[end] === 0) end++;
    if (end - start > bestLength) {
      best = start;
      bestLength = end - start;
    }
    start = end === start ? start + 1 : end;
  }

  return best;
}

function serializeIPv6(address: readonly number[]): string {
  const compress = longestZeroRun(address);
  let serialized = "";
  let ignoreZero = false;
  for (let index = 0; index < PIECE_COUNT; index++) {
    if (ignoreZero && address[index] === 0) continue;

    ignoreZero = false;
    if (compress === index) {
      serialized += index === 0 ? "::" : ":";
      ignoreZero = true;
      continue;
    }
    serialized += address[index].toString(16);
    if (index !== PIECE_COUNT - 1) serialized += ":";
  }

  return serialized;
}

export function ipv6Host(input: string): string | null {
  const address = parseIPv6(codePoints(input));

  return address === null ? null : `[${serializeIPv6(address)}]`;
}
