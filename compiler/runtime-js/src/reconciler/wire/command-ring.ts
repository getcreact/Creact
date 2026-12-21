import {CommandEncoder} from "./command-encoder.js";
import {FLUSH_REJECTED_MID_OP} from "./props-frame-writer.js";
import {OP_APPEND_CHILD, OP_CREATE, OP_DESTROY, OP_INSERT_BEFORE, OP_REMOVE_CHILD, OP_SET_PROPS, OP_SET_ROOT, TYPE_IDS} from "./opcodes.js";
import {ReplayJournal} from "./replay-journal.js";
import {readRingSurface, RingOverflowError, RingTablesFullError} from "./ring-support.js";
import type {CrJsonTreeOps, CrPropsStringifier, CrRingStats} from "./types.js";

const MAX_FREE_BYTES_BEFORE_SET_PROPS = 64 * 1024;

const OPCODE_MASK = 0xff;

function deliverableAsJson(error: unknown): boolean {
  return error instanceof RingOverflowError || error instanceof RingTablesFullError;
}

export class CommandRing {
  readonly stats: CrRingStats = {
    bytesWritten: 0,
    flushes: 0,
    commands: 0,
    defines: 0,
    overflowFlushes: 0,
    failedFlushes: 0,
    tableResets: 0,
  };

  private readonly flushToHost: (byteLength: number) => number;

  private readonly encoder: CommandEncoder;

  private readonly journal: ReplayJournal;

  private readonly minFreeBytesBeforeSetProps: number;

  private failing = false;

  constructor(engine: unknown, stringifyProps: CrPropsStringifier = JSON.stringify) {
    const surface = readRingSurface(engine);
    if (!surface?.flush) throw new Error("creact: the engine exposes no usable command ring");

    this.flushToHost = surface.flush;
    this.encoder = new CommandEncoder(surface, this.stats, () => this.flush());
    this.journal = new ReplayJournal(engine as CrJsonTreeOps, stringifyProps);
    this.minFreeBytesBeforeSetProps = Math.min(MAX_FREE_BYTES_BEFORE_SET_PROPS, surface.capacity >> 2);
  }

  get pendingBytes(): number {
    return this.encoder.used;
  }

  announceCreated(handle: number, type: string): void {
    this.treeOp(OP_CREATE | ((TYPE_IDS[type] ?? 0) << 8), 1, handle, 0, 0);
  }

  destroy(handle: number): void {
    this.treeOp(OP_DESTROY, 1, handle, 0, 0);
  }

  appendChild(parent: number, child: number): void {
    this.treeOp(OP_APPEND_CHILD, 2, parent, child, 0);
  }

  removeChild(parent: number, child: number): void {
    this.treeOp(OP_REMOVE_CHILD, 2, parent, child, 0);
  }

  insertBefore(parent: number, child: number, before: number): void {
    this.treeOp(OP_INSERT_BEFORE, 3, parent, child, before);
  }

  setRoot(handle: number): void {
    this.treeOp(OP_SET_ROOT, 1, handle, 0, 0);
  }

  setProps(handle: number, props: Record<string, unknown>, keys: string[]): void {
    if (this.encoder.free < this.minFreeBytesBeforeSetProps) this.flush();

    this.journal.begin(this.encoder.used, OP_SET_PROPS, handle, 0, 0, props);
    try {
      this.encoder.setProps(handle, props, keys);
    } catch (error) {
      this.abandonOp(error);
    } finally {
      this.journal.end();
    }
  }

  flush(): boolean {
    const bytes = this.encoder.finishFrame();
    if (bytes === 0) {
      this.journal.frameDelivered();

      return true;
    }

    this.stats.bytesWritten += bytes;
    this.stats.flushes++;
    const result = this.flushToHost(bytes);
    if (typeof result === "number" && result < 0) {
      this.resync(bytes, -1 - result);

      return false;
    }

    this.journal.frameDelivered();
    this.failing = false;

    return true;
  }

  private treeOp(header: number, argWords: number, a: number, b: number, c: number): void {
    this.journal.begin(this.encoder.used, header & OPCODE_MASK, a, b, c, null);
    try {
      this.encoder.treeCommand(header, argWords, a, b, c);
    } catch (error) {
      this.abandonOp(error);
    } finally {
      this.journal.end();
    }
  }

  private abandonOp(error: unknown): void {
    if (error === FLUSH_REJECTED_MID_OP) return;

    if (!deliverableAsJson(error)) throw error;

    if (this.flush()) this.journal.replayOpenOp();
  }

  private resync(bytes: number, failedAt: number): void {
    this.stats.failedFlushes++;
    this.encoder.forgetTables();
    if (!this.failing) {
      console.error(`creact: the host rejected a command-ring flush of ${bytes} bytes at byte ${failedAt}. Resetting the interned tables and re-sending the rejected commands as JSON`);
    }

    this.failing = true;
    this.journal.replayFrom(failedAt);
  }
}
