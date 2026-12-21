import pushReplacement from "./replacement.js";
import type {StringSink} from "./string-sink.js";
import type {Decoder} from "./types.js";
import {combineSurrogates, isHigh, isLow} from "./utf8.js";

const NONE = -1;

export class Utf16Decoder implements Decoder {
  private leadByte = NONE;
  private leadSurrogate = NONE;

  constructor(private readonly bigEndian: boolean) {}

  decode(bytes: Uint8Array, out: StringSink, flush: boolean, fatal: boolean): boolean {
    for (let i = 0; i < bytes.length; i++) {
      const byte = bytes[i];
      if (this.leadByte === NONE) {
        this.leadByte = byte;
        continue;
      }
      const unit = this.bigEndian ? (this.leadByte << 8) | byte : (byte << 8) | this.leadByte;
      this.leadByte = NONE;
      if (!this.pushUnit(unit, out, fatal)) return false;
    }
    if (flush && (this.leadByte !== NONE || this.leadSurrogate !== NONE)) {
      this.reset();

      return pushReplacement(this, out, fatal);
    }

    return true;
  }

  reset(): void {
    this.leadByte = NONE;
    this.leadSurrogate = NONE;
  }

  private pushUnit(unit: number, out: StringSink, fatal: boolean): boolean {
    if (this.leadSurrogate !== NONE) {
      const lead = this.leadSurrogate;
      this.leadSurrogate = NONE;
      if (isLow(unit)) {
        out.push(combineSurrogates(lead, unit));

        return true;
      }
      if (!pushReplacement(this, out, fatal)) return false;
    }
    if (isHigh(unit)) {
      this.leadSurrogate = unit;

      return true;
    }
    if (isLow(unit)) return pushReplacement(this, out, fatal);

    out.push(unit);

    return true;
  }
}
