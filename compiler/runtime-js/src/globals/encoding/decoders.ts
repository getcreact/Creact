import {CHUNK, StringSink} from "./string-sink.js";
import type {Decoder, EncodingName} from "./types.js";
import {Utf8Decoder} from "./utf8-decoder.js";
import {Utf16Decoder} from "./utf16-decoder.js";
import {Windows1252Decoder} from "./windows-1252-decoder.js";

function asciiRunEnd(bytes: Uint8Array, from: number): number {
  let end = from;
  while (end < bytes.length && bytes[end] < 0x80) end++;

  return end;
}

export function latin1Decode(bytes: Uint8Array): string {
  let text = "";
  for (let i = 0; i < bytes.length; i += CHUNK) {
    text += String.fromCharCode.apply(null, bytes.subarray(i, i + CHUNK) as unknown as number[]);
  }

  return text;
}

export function utf8Decode(bytes: Uint8Array): string {
  const asciiEnd = asciiRunEnd(bytes, 0);
  if (asciiEnd === bytes.length) return latin1Decode(bytes);

  const rest = bytes.subarray(asciiEnd);
  const out = new StringSink(rest.length);
  new Utf8Decoder().decode(rest, out, true, false);

  return latin1Decode(bytes.subarray(0, asciiEnd)) + out.finish();
}

export function createDecoder(encoding: EncodingName): Decoder {
  if (encoding === "utf-8") return new Utf8Decoder();

  if (encoding === "windows-1252") return new Windows1252Decoder();

  return new Utf16Decoder(encoding === "utf-16be");
}
