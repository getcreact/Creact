import {
  OP_APPEND_CHILD,
  OP_CREATE,
  OP_DEFINE_KEY,
  OP_DESTROY,
  OP_INSERT_BEFORE,
  OP_REMOVE_CHILD,
  OP_RESET_TABLES,
  OP_SET_PROPS,
  OP_SET_ROOT,
  TAG_BOOL,
  TAG_F32,
  TAG_F64,
  TAG_I32,
  TAG_NULL,
  TAG_NUM_ARR,
  TAG_STR_ARR,
  TAG_STR_ID,
  TAG_UTF8,
} from "../../src/reconciler/wire/opcodes.js";

export interface Cmd {
  offset: number;
  op: number;
  arg: number;
  words: number[];
  entries?: Entry[];
  define?: Definition;
}

export interface Definition {
  kind: number;
  id: number;
  text: string;
}

export interface Entry {
  keyId: number;
  tag: number;
  imm: number;
  value: unknown;
}

const HANDLE_WORDS: Readonly<Record<number, number>> = {
  [OP_CREATE]: 1,
  [OP_DESTROY]: 1,
  [OP_SET_ROOT]: 1,
  [OP_APPEND_CHILD]: 2,
  [OP_REMOVE_CHILD]: 2,
  [OP_INSERT_BEFORE]: 3,
  [OP_RESET_TABLES]: 0,
};

export function paddedTo4(bytes: number): number {
  return (bytes + 3) & ~3;
}

class RingDecoder {
  private readonly view: DataView;

  private readonly text = new TextDecoder();

  private off = 0;

  constructor(
    private readonly bytes: Uint8Array,
    private readonly frameBase: number,
  ) {
    this.view = new DataView(bytes.buffer, bytes.byteOffset, bytes.byteLength);
  }

  decodeAll(): Cmd[] {
    const out: Cmd[] = [];
    while (this.off < this.bytes.byteLength) out.push(this.command());

    return out;
  }

  private u32(): number {
    const value = this.view.getUint32(this.off, true);
    this.off += 4;

    return value;
  }

  private utf8(length: number): string {
    const value = this.text.decode(this.bytes.subarray(this.off, this.off + length));
    this.off += paddedTo4(length);

    return value;
  }

  private alignTo8(): void {
    if (((this.off - this.frameBase) & 7) !== 0) this.off += 4;
  }

  private command(): Cmd {
    const offset = this.off;
    const header = this.u32();
    const op = header & 0xff;
    const cmd: Cmd = {offset, op, arg: header >>> 8, words: []};
    const handleWords = HANDLE_WORDS[op];
    if (handleWords !== undefined) {
      for (let i = 0; i < handleWords; i++) cmd.words.push(this.u32());

      return cmd;
    }

    if (op === OP_DEFINE_KEY) {
      const id = this.u32();
      cmd.define = {kind: cmd.arg, id, text: this.utf8(this.u32())};

      return cmd;
    }

    if (op === OP_SET_PROPS) {
      cmd.words.push(this.u32());
      cmd.entries = Array.from({length: cmd.arg}, () => this.entry());

      return cmd;
    }

    throw new Error(`unknown opcode ${op} at ${this.off - 4}`);
  }

  private entry(): Entry {
    const keyId = this.view.getUint16(this.off, true);
    const tag = this.view.getUint8(this.off + 2);
    const imm = this.view.getUint8(this.off + 3);
    this.off += 4;

    return {keyId, tag, imm, value: this.entryValue(tag, imm)};
  }

  private count(imm: number): number {
    return imm === 0 ? this.u32() : imm;
  }

  private entryValue(tag: number, imm: number): unknown {
    switch (tag) {
      case TAG_NULL:
        return null;
      case TAG_BOOL:
        return imm !== 0;
      case TAG_I32:
        return this.i32();
      case TAG_F32:
        return this.f32();
      case TAG_F64:
        this.alignTo8();

        return this.f64();
      case TAG_STR_ID:
        return this.u32();
      case TAG_UTF8:
        return this.utf8(this.count(imm));
      case TAG_STR_ARR:
        return this.repeat(this.count(imm), () => this.u32());
      case TAG_NUM_ARR: {
        const n = this.count(imm);
        this.alignTo8();

        return this.repeat(n, () => this.f64());
      }
      default:
        throw new Error(`unknown tag ${tag} at ${this.off}`);
    }
  }

  private repeat(n: number, read: () => number): number[] {
    return Array.from({length: n}, read);
  }

  private i32(): number {
    const value = this.view.getInt32(this.off, true);
    this.off += 4;

    return value;
  }

  private f32(): number {
    const value = this.view.getFloat32(this.off, true);
    this.off += 4;

    return value;
  }

  private f64(): number {
    const value = this.view.getFloat64(this.off, true);
    this.off += 8;

    return value;
  }
}

export function decode(bytes: Uint8Array, frameBase = 0): Cmd[] {
  return new RingDecoder(bytes, frameBase).decodeAll();
}

export function entriesOf(cmd: Cmd): Entry[] {
  if (!cmd.entries) throw new Error(`opcode ${cmd.op} carries no prop entries`);

  return cmd.entries;
}

export function firstEntryOf(cmd: Cmd): Entry {
  const entry = entriesOf(cmd)[0];
  if (!entry) throw new Error("the command has no prop entries");

  return entry;
}

export function definitionOf(cmd: Cmd): Definition {
  if (!cmd.define) throw new Error(`opcode ${cmd.op} defines nothing`);

  return cmd.define;
}
