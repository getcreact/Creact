import {OP_APPEND_CHILD, OP_DESTROY, OP_INSERT_BEFORE, OP_REMOVE_CHILD, OP_SET_PROPS, OP_SET_ROOT} from "./opcodes.js";
import type {CrJsonTreeOps, CrPropsStringifier} from "./types.js";

type CrProps = Record<string, unknown>;

interface CrJournalEntry {
  offset: number;
  op: number;
  a: number;
  b: number;
  c: number;
  props: CrProps | null;
}

export class ReplayJournal {
  private readonly entries: CrJournalEntry[] = [];

  private count = 0;

  private open = false;

  constructor(
    private readonly host: CrJsonTreeOps,
    private readonly stringifyProps: CrPropsStringifier,
  ) {}

  begin(offset: number, op: number, a: number, b: number, c: number, props: CrProps | null): void {
    let entry = this.entries[this.count];
    if (entry === undefined) {
      entry = {offset, op, a, b, c, props};
      this.entries.push(entry);
    } else {
      entry.offset = offset;
      entry.op = op;
      entry.a = a;
      entry.b = b;
      entry.c = c;
      entry.props = props;
    }

    this.count++;
    this.open = true;
  }

  end(): void {
    this.open = false;
  }

  frameDelivered(): void {
    const carriedAt = this.count - 1;
    const carried = this.open ? this.entries[carriedAt] : undefined;
    if (carried === undefined) {
      this.clear();

      return;
    }

    const props = carried.props;
    this.clear();
    this.entries[carriedAt] = this.entries[0] ?? carried;
    this.entries[0] = carried;
    carried.offset = 0;
    carried.props = props;
    this.count = 1;
  }

  replayFrom(failedAt: number): number {
    const first = this.entryContaining(failedAt);
    const replayed = this.count - first;
    const failures: unknown[] = [];
    for (const entry of this.entries.slice(first, this.count)) this.replayCollecting(entry, failures);
    this.clear();
    if (failures.length > 0) throw failures[0];

    return replayed;
  }

  replayOpenOp(): void {
    const entry = this.entries[this.count - 1];
    if (!this.open || entry === undefined) return;

    this.count--;
    this.replay(entry);
    entry.props = null;
  }

  private entryContaining(offset: number): number {
    for (let i = this.count - 1; i > 0; i--) {
      const entry = this.entries[i];
      if (entry !== undefined && entry.offset <= offset) return i;
    }

    return 0;
  }

  private clear(): void {
    for (let i = 0; i < this.count; i++) {
      const entry = this.entries[i];
      if (entry !== undefined) entry.props = null;
    }
    this.count = 0;
  }

  private replayCollecting(entry: CrJournalEntry, failures: unknown[]): void {
    try {
      this.replay(entry);
    } catch (error) {
      failures.push(error);
    }
  }

  private replay({op, a, b, c, props}: CrJournalEntry): void {
    switch (op) {
      case OP_SET_PROPS:
        if (props !== null) this.host.setProps(a, this.stringifyProps(props));
        break;
      case OP_DESTROY:
        this.host.destroyPrimitive(a);
        break;
      case OP_APPEND_CHILD:
        this.host.appendChild(a, b);
        break;
      case OP_REMOVE_CHILD:
        this.host.removeChild(a, b);
        break;
      case OP_INSERT_BEFORE:
        this.host.insertBefore(a, b, c);
        break;
      case OP_SET_ROOT:
        this.host.setRoot(a);
        break;
      default:
        break;
    }
  }
}
