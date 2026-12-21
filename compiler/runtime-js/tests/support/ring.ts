import {VOCAB_VERSION} from "../../src/reconciler/wire/interned-table.js";
import {RING_DEFAULT_CAPACITY, RING_HEADER_BYTES, WIRE_VERSION} from "../../src/reconciler/wire/opcodes.js";
import {type Cmd, decode} from "./ring-decoder.js";

const DATA_BASE = RING_HEADER_BYTES;

type CrRejection = (cmd: Cmd) => boolean;

export const SMALL_CAPACITY = 1 << 16;

export class RingEngineMock {
  buf: SharedArrayBuffer;

  ring: SharedArrayBuffer;

  ringDataBase = DATA_BASE;

  ringCapacity: number;

  ringWireVersion = WIRE_VERSION;

  ringVocabVersion = VOCAB_VERSION;

  flushed: Uint8Array[] = [];

  handles = 0;

  private rejection: CrRejection | null = null;

  constructor(cap: number = RING_DEFAULT_CAPACITY) {
    this.buf = new SharedArrayBuffer(DATA_BASE + cap);
    this.ring = this.buf;
    this.ringCapacity = cap;
  }

  flush = (n: number): number => {
    this.captureFlush(n);

    return 0;
  };

  rejectOnce(when: CrRejection): void {
    this.rejection = when;
  }

  createPrimitive = (_t: string, _p: string): number => ++this.handles;

  destroyPrimitive = (_handle: number): void => {};

  setProps = (_handle: number, _json: string): void => {
    throw new Error("ring test fell back to the JSON path");
  };

  appendChild = (_parent: number, _child: number): void => {};

  removeChild = (_parent: number, _child: number): void => {};

  insertBefore = (_parent: number, _child: number, _before: number): void => {};

  setRoot = (_handle: number): void => {};

  protected captureFlush(n: number): Uint8Array {
    const bytes = new Uint8Array(this.buf.slice(this.ringDataBase, this.ringDataBase + n));
    this.flushed.push(bytes);

    return bytes;
  }

  protected takeRejection(cmd: Cmd): boolean {
    if (!this.rejection?.(cmd)) return false;

    this.rejection = null;

    return true;
  }
}

export function allCommands(e: RingEngineMock): Cmd[] {
  return e.flushed.flatMap((f) => decode(f));
}

export function commandsWithOp(e: RingEngineMock, op: number): Cmd[] {
  return allCommands(e).filter((cmd) => cmd.op === op);
}

export function firstCommandWithOp(e: RingEngineMock, op: number): Cmd {
  const cmd = commandsWithOp(e, op)[0];
  if (!cmd) throw new Error(`no command with opcode ${op} was flushed`);

  return cmd;
}
