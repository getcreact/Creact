import type {StringSink} from "./string-sink.js";
import type {Decoder} from "./types.js";
import {REPLACEMENT} from "./utf8.js";

export default function pushReplacement(decoder: Decoder, out: StringSink, fatal: boolean): boolean {
  if (fatal) {
    decoder.reset();

    return false;
  }
  out.push(REPLACEMENT);

  return true;
}
