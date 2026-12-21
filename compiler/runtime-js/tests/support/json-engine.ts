export interface EngineCall {
  op: string;
  args: unknown[];
}

function parseProps(call: EngineCall): Record<string, unknown> {
  return JSON.parse(call.args[1] as string) as Record<string, unknown>;
}

export class JsonEngineMock {
  calls: EngineCall[] = [];

  created: {type: string; handle: number}[] = [];

  private nextHandle: number;

  constructor(firstHandle = 100) {
    this.nextHandle = firstHandle;
  }

  createPrimitive = (type: string, propsJSON: string): number => {
    const handle = this.nextHandle++;
    this.created.push({type, handle});
    this.calls.push({op: "createPrimitive", args: [type, propsJSON, handle]});

    return handle;
  };

  destroyPrimitive = (h: number): void => {
    this.calls.push({op: "destroyPrimitive", args: [h]});
  };

  setProps = (h: number, propsJSON: string): void => {
    this.calls.push({op: "setProps", args: [h, propsJSON]});
  };

  appendChild = (p: number, c: number): void => {
    this.calls.push({op: "appendChild", args: [p, c]});
  };

  removeChild = (p: number, c: number): void => {
    this.calls.push({op: "removeChild", args: [p, c]});
  };

  insertBefore = (p: number, c: number, b: number): void => {
    this.calls.push({op: "insertBefore", args: [p, c, b]});
  };

  setRoot = (h: number): void => {
    this.calls.push({op: "setRoot", args: [h]});
  };

  callsOf(op: string): EngineCall[] {
    return this.calls.filter((c) => c.op === op);
  }

  createdProps(handle: number): Record<string, unknown> {
    const call = this.callsOf("createPrimitive").find((c) => c.args[2] === handle);
    if (!call) throw new Error(`handle ${handle} was never created`);

    return parseProps(call);
  }

  lastCreatedProps(type: string): Record<string, unknown> {
    return this.createdProps(this.handleFor(type));
  }

  lastPropsSentTo(handle: number): Record<string, unknown> {
    const sent = this.propsSentTo(handle).at(-1);
    if (!sent) throw new Error(`no props were sent to handle ${handle}`);

    return sent;
  }

  propsSentTo(handle: number): Record<string, unknown>[] {
    return this.callsOf("setProps")
      .filter((c) => c.args[0] === handle)
      .map(parseProps);
  }

  handleFor(type: string): number {
    const match = [...this.created].reverse().find((c) => c.type === type);
    if (!match) throw new Error(`no ${type} was created`);

    return match.handle;
  }

  liveHandles(): Set<number> {
    const live = new Set(this.created.map((c) => c.handle));
    for (const c of this.callsOf("destroyPrimitive")) live.delete(c.args[0] as number);

    return live;
  }

  attachedHandles(): Set<number> {
    const attached = new Set<number>();
    for (const c of this.calls) {
      if (c.op === "setRoot") attached.add(c.args[0] as number);

      if (c.op === "appendChild" || c.op === "insertBefore") attached.add(c.args[1] as number);

      if (c.op === "removeChild") attached.delete(c.args[1] as number);
    }

    return attached;
  }
}
