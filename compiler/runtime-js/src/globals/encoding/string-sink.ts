export const CHUNK = 0x2000;
const PAIR_UNITS = 2;

export class StringSink {
  private readonly parts: string[] = [];
  private readonly units: Uint16Array;
  private length = 0;

  constructor(expectedUnits: number) {
    this.units = new Uint16Array(Math.min(CHUNK, expectedUnits + PAIR_UNITS));
  }

  push(codePoint: number): void {
    if (this.length + PAIR_UNITS > this.units.length) this.flush();
    if (codePoint > 0xffff) {
      const offset = codePoint - 0x10000;
      this.units[this.length++] = 0xd800 + (offset >> 10);
      this.units[this.length++] = 0xdc00 + (offset & 0x3ff);
    } else {
      this.units[this.length++] = codePoint;
    }
  }

  pushAsciiRun(bytes: Uint8Array, from: number): number {
    let i = from;
    while (i < bytes.length && bytes[i] < 0x80) {
      if (this.length === this.units.length) this.flush();
      i = this.fillWithAscii(bytes, i);
    }

    return i;
  }

  finish(): string {
    this.flush();

    return this.parts.length === 1 ? this.parts[0] : this.parts.join("");
  }

  private fillWithAscii(bytes: Uint8Array, from: number): number {
    const units = this.units;
    const stop = Math.min(bytes.length, from + units.length - this.length);
    let length = this.length;
    let i = from;
    while (i < stop && bytes[i] < 0x80) units[length++] = bytes[i++];
    this.length = length;

    return i;
  }

  private flush(): void {
    if (this.length === 0) return;

    this.parts.push(String.fromCharCode.apply(null, this.filledUnits() as unknown as number[]));
    this.length = 0;
  }

  private filledUnits(): Uint16Array {
    return this.length === this.units.length ? this.units : this.units.subarray(0, this.length);
  }
}
