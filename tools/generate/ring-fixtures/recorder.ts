import {CommandRing} from "../../../compiler/runtime-js/src/reconciler/wire/command-ring.js";
import {RingEngineMock} from "../../../compiler/runtime-js/tests/support/ring.js";

const FLUSH_INTERVAL = 37;

interface RecordedNode {
  readonly type: string;
  parent: number;
  readonly children: number[];
}

export class FixtureRecorder {
  readonly log: string[] = [];

  readonly nodes = new Map<number, RecordedNode>();

  private readonly ring: CommandRing;

  private nextWire = 1;

  private operations = 0;

  constructor(readonly engine: RingEngineMock = new RingEngineMock()) {
    this.ring = new CommandRing(engine);
  }

  create(type: string): number {
    const wire = this.nextWire++;
    this.nodes.set(wire, {type, parent: 0, children: []});
    this.record(`C\t${wire}\t${type}`, () => this.ring.announceCreated(wire, type));

    return wire;
  }

  setProps(wire: number, props: Record<string, unknown>): void {
    const keys = Object.keys(props);
    this.record(`P\t${wire}\t${JSON.stringify(props)}`, () => this.ring.setProps(wire, props, keys));
  }

  appendChild(parent: number, child: number): void {
    this.node(parent).children.push(child);
    this.node(child).parent = parent;
    this.record(`A\t${parent}\t${child}`, () => this.ring.appendChild(parent, child));
  }

  insertBefore(parent: number, child: number, before: number): void {
    const siblings = this.node(parent).children;
    siblings.splice(siblings.indexOf(before), 0, child);
    this.node(child).parent = parent;
    this.record(`I\t${parent}\t${child}\t${before}`, () => this.ring.insertBefore(parent, child, before));
  }

  removeChild(parent: number, child: number): void {
    const siblings = this.node(parent).children;
    siblings.splice(siblings.indexOf(child), 1);
    this.node(child).parent = 0;
    this.record(`R\t${parent}\t${child}`, () => this.ring.removeChild(parent, child));
  }

  destroy(wire: number): void {
    const parent = this.node(wire).parent;
    if (parent) this.removeChild(parent, wire);

    this.nodes.delete(wire);
    this.record(`D\t${wire}`, () => this.ring.destroy(wire));
  }

  setRoot(wire: number): void {
    this.record(`T\t${wire}`, () => this.ring.setRoot(wire));
  }

  flush(): void {
    this.ring.flush();
  }

  typeOf(wire: number): string {
    return this.node(wire).type;
  }

  get frames(): Uint8Array[] {
    return this.engine.flushed;
  }

  private node(wire: number): RecordedNode {
    const node = this.nodes.get(wire);
    if (!node) throw new Error(`ring-fixtures: no node with wire ${wire}`);

    return node;
  }

  private record(line: string, encode: () => void): void {
    this.log.push(line);
    encode();
    if (++this.operations % FLUSH_INTERVAL === 0) this.ring.flush();
  }
}
