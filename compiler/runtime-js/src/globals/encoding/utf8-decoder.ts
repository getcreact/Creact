import pushReplacement from "./replacement.js";
import type {StringSink} from "./string-sink.js";
import type {Decoder} from "./types.js";
import {pushWellFormed} from "./utf8-scalar.js";

enum Utf8Step {
  Pending = -1,
  Retry = -2,
  Invalid = -3,
}

const LOWER_BOUNDARY = 0x80;
const UPPER_BOUNDARY = 0xbf;

export class Utf8Decoder implements Decoder {
  private needed = 0;
  private seen = 0;
  private codePoint = 0;
  private lower = LOWER_BOUNDARY;
  private upper = UPPER_BOUNDARY;

  decode(bytes: Uint8Array, out: StringSink, flush: boolean, fatal: boolean): boolean {
    for (let i = 0; i < bytes.length; ) {
      if (this.needed === 0) {
        i = pushWellFormed(bytes, i, out);
        if (i === bytes.length) break;
      }
      const result = this.step(bytes[i]);
      if (result === Utf8Step.Retry || result === Utf8Step.Invalid) {
        if (!pushReplacement(this, out, fatal)) return false;

        if (result === Utf8Step.Retry) continue;
      } else if (result !== Utf8Step.Pending) out.push(result);
      i++;
    }
    if (flush && this.needed !== 0) {
      this.reset();

      return pushReplacement(this, out, fatal);
    }

    return true;
  }

  reset(): void {
    this.needed = 0;
    this.seen = 0;
    this.codePoint = 0;
    this.lower = LOWER_BOUNDARY;
    this.upper = UPPER_BOUNDARY;
  }

  private step(byte: number): number {
    return this.needed === 0 ? this.startSequence(byte) : this.continueSequence(byte);
  }

  private startSequence(byte: number): number {
    if (byte <= 0x7f) return byte;

    if (byte >= 0xc2 && byte <= 0xdf) {
      this.needed = 1;
      this.codePoint = byte & 0x1f;
    } else if (byte >= 0xe0 && byte <= 0xef) {
      if (byte === 0xe0) this.lower = 0xa0;
      if (byte === 0xed) this.upper = 0x9f;
      this.needed = 2;
      this.codePoint = byte & 0xf;
    } else if (byte >= 0xf0 && byte <= 0xf4) {
      if (byte === 0xf0) this.lower = 0x90;
      if (byte === 0xf4) this.upper = 0x8f;
      this.needed = 3;
      this.codePoint = byte & 0x7;
    } else {
      return Utf8Step.Invalid;
    }

    return Utf8Step.Pending;
  }

  private continueSequence(byte: number): number {
    if (byte < this.lower || byte > this.upper) {
      this.reset();

      return Utf8Step.Retry;
    }
    this.lower = LOWER_BOUNDARY;
    this.upper = UPPER_BOUNDARY;
    this.codePoint = (this.codePoint << 6) | (byte & 0x3f);
    this.seen++;
    if (this.seen !== this.needed) return Utf8Step.Pending;

    const codePoint = this.codePoint;
    this.reset();

    return codePoint;
  }
}
