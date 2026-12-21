import {fitsImmediate, paddedTo4} from "./entry-values.js";
import {OP_DEFINE_KEY, OP_SET_PROPS, TAG_F32, TAG_F64, TAG_I32, TAG_NULL, TAG_NUM_ARR, TAG_UTF8} from "./opcodes.js";
import {RingBuffer} from "./ring-buffer.js";
import {RingOverflowError} from "./ring-support.js";
import type {CrRingStats, CrRingSurface} from "./types.js";

const FRAME_HEADER_BYTES = 8;

const NO_FRAME = -1;

class FlushRejectedMidOp extends Error {}

export const FLUSH_REJECTED_MID_OP = new FlushRejectedMidOp("creact: a command-ring flush made room for this operation and was rejected");

export class PropsFrameWriter extends RingBuffer {
  private frameStart = NO_FRAME;

  private frameHandle = 0;

  private frameEntries = 0;

  constructor(
    surface: CrRingSurface,
    protected readonly stats: CrRingStats,
    private readonly flushForSpace: () => boolean,
  ) {
    super(surface.ring, surface.dataBase, surface.capacity, surface.putUtf8);
  }

  finishFrame(): number {
    this.closeFrame();

    return this.take();
  }

  protected reserve(bytes: number): void {
    if (this.fits(bytes)) return;

    this.stats.overflowFlushes++;
    const handle = this.suspendFrame();
    if (!this.flushForSpace()) throw FLUSH_REJECTED_MID_OP;

    const needed = handle === null ? bytes : bytes + FRAME_HEADER_BYTES;
    if (!this.fits(needed)) throw new RingOverflowError(needed, this.capacity);

    this.resumeFrame(handle);
  }

  protected openFrame(handle: number): void {
    this.reserve(FRAME_HEADER_BYTES);
    this.frameStart = this.used;
    this.frameHandle = handle;
    this.frameEntries = 0;
    this.u32(OP_SET_PROPS);
    this.u32(handle);
    this.stats.commands++;
  }

  protected closeFrame(): void {
    if (this.frameStart === NO_FRAME) return;

    this.patchU32(this.frameStart, OP_SET_PROPS | (this.frameEntries << 8));
    this.frameStart = NO_FRAME;
  }

  protected suspendFrame(): number | null {
    if (this.frameStart === NO_FRAME) return null;

    if (this.frameEntries === 0) {
      this.rewind(this.frameStart);
      this.stats.commands--;
      this.frameStart = NO_FRAME;
    } else {
      this.closeFrame();
    }

    return this.frameHandle;
  }

  protected resumeFrame(handle: number | null): void {
    if (handle !== null) this.openFrame(handle);
  }

  protected writeDefine(kind: number, id: number, text: string): void {
    this.reserve(12 + text.length * 4 + 4);
    this.u32(OP_DEFINE_KEY | (kind << 8));
    this.u32(id);
    const lengthAt = this.used;
    this.u32(0);
    this.patchU32(lengthAt, this.utf8(text));
    this.stats.commands++;
    this.stats.defines++;
  }

  protected entryHeader(keyId: number, tag: number, immediate = 0): void {
    this.u32(keyId | (tag << 16) | (immediate << 24));
    this.frameEntries++;
  }

  protected countedEntryHeader(keyId: number, tag: number, count: number): void {
    const inline = fitsImmediate(count);
    this.entryHeader(keyId, tag, inline ? count : 0);
    if (!inline) this.u32(count);
  }

  protected writeNumberEntry(keyId: number, value: number): void {
    if (value === (value | 0)) {
      this.reserve(8);
      this.entryHeader(keyId, TAG_I32);
      this.i32(value);
    } else if (!Number.isFinite(value)) {
      this.reserve(4);
      this.entryHeader(keyId, TAG_NULL);
    } else if (Math.fround(value) === value) {
      this.reserve(8);
      this.entryHeader(keyId, TAG_F32);
      this.f32(value);
    } else {
      this.reserve(16);
      this.entryHeader(keyId, TAG_F64);
      this.alignTo8();
      this.f64(value);
    }
  }

  protected writeUtf8Entry(keyId: number, text: string): void {
    this.reserve(8 + text.length * 4 + 4);
    const headerAt = this.used;
    this.entryHeader(keyId, TAG_UTF8);
    const byteLength = this.utf8(text);
    if (fitsImmediate(byteLength)) {
      this.patchU32(headerAt, keyId | (TAG_UTF8 << 16) | (byteLength << 24));

      return;
    }

    this.shiftForward(headerAt + 4, paddedTo4(byteLength), 4);
    this.patchU32(headerAt + 4, byteLength);
  }

  protected writeNumberArrayEntry(keyId: number, values: number[]): void {
    this.reserve(12 + values.length * 8 + 4);
    this.countedEntryHeader(keyId, TAG_NUM_ARR, values.length);
    this.alignTo8();
    for (const value of values) this.f64(value);
  }
}
