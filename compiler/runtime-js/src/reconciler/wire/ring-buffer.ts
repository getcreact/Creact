import type {CrNativeUtf8Put, CrUtf8Writer} from "./types.js";
import {createUtf8Writer} from "./utf8.js";

export class RingBuffer {
  readonly capacity: number;

  private readonly base: number;

  private readonly bytes: Uint8Array;

  private readonly words: Uint32Array;

  private readonly signedWords: Int32Array;

  private readonly floats: Float32Array;

  private readonly doubles: Float64Array;

  private readonly writeUtf8: CrUtf8Writer;

  private offset = 0;

  constructor(ring: ArrayBufferLike, base: number, capacity: number, nativeUtf8: CrNativeUtf8Put | null) {
    this.base = base;
    this.capacity = capacity;
    this.bytes = new Uint8Array(ring);
    this.words = new Uint32Array(ring);
    this.signedWords = new Int32Array(ring);
    this.floats = new Float32Array(ring);
    this.doubles = new Float64Array(ring);
    this.writeUtf8 = createUtf8Writer(nativeUtf8);
  }

  get used(): number {
    return this.offset;
  }

  get free(): number {
    return this.capacity - this.offset;
  }

  fits(bytes: number): boolean {
    return this.offset + bytes <= this.capacity;
  }

  u32(value: number): void {
    this.words[(this.base + this.offset) >> 2] = value >>> 0;
    this.offset += 4;
  }

  i32(value: number): void {
    this.signedWords[(this.base + this.offset) >> 2] = value;
    this.offset += 4;
  }

  f32(value: number): void {
    this.floats[(this.base + this.offset) >> 2] = value;
    this.offset += 4;
  }

  f64(value: number): void {
    this.doubles[(this.base + this.offset) >> 3] = value;
    this.offset += 8;
  }

  alignTo8(): void {
    if (((this.base + this.offset) & 7) !== 0) this.u32(0);
  }

  patchU32(at: number, value: number): void {
    this.words[(this.base + at) >> 2] = value >>> 0;
  }

  utf8(text: string): number {
    const start = this.base + this.offset;
    const written = this.writeUtf8(text, this.bytes, start);
    let end = start + written;
    while ((end & 3) !== 0) this.bytes[end++] = 0;
    this.offset = end - this.base;

    return written;
  }

  shiftForward(from: number, bytes: number, by: number): void {
    const start = this.base + from;
    this.bytes.copyWithin(start + by, start, start + bytes);
    this.offset += by;
  }

  rewind(to: number): void {
    this.offset = to;
  }

  take(): number {
    const taken = this.offset;
    this.offset = 0;

    return taken;
  }
}
