import type {StringSink} from "./string-sink.js";

export type EncodingName = "utf-8" | "utf-16le" | "utf-16be" | "windows-1252";

export interface Decoder {
  decode(bytes: Uint8Array, out: StringSink, flush: boolean, fatal: boolean): boolean;
  reset(): void;
}
