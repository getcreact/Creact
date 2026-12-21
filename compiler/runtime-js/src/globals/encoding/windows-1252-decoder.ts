import type {StringSink} from "./string-sink.js";
import type {Decoder} from "./types.js";

const WINDOWS_1252_HIGH: readonly number[] = [
  0x20ac, 0x81, 0x201a, 0x192, 0x201e, 0x2026, 0x2020, 0x2021, 0x2c6, 0x2030, 0x160, 0x2039, 0x152, 0x8d, 0x17d, 0x8f, 0x90, 0x2018, 0x2019, 0x201c, 0x201d, 0x2022, 0x2013, 0x2014, 0x2dc,
  0x2122, 0x161, 0x203a, 0x153, 0x9d, 0x17e, 0x178,
];

function windows1252CodePoint(byte: number): number {
  return byte >= 0x80 && byte <= 0x9f ? WINDOWS_1252_HIGH[byte - 0x80] : byte;
}

export class Windows1252Decoder implements Decoder {
  decode(bytes: Uint8Array, out: StringSink): boolean {
    for (let i = 0; i < bytes.length; i++) out.push(windows1252CodePoint(bytes[i]));

    return true;
  }

  reset(): void {}
}
