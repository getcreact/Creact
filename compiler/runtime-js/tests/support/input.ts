type InputCallback = (handle: number, eventJSON: string) => boolean | number | undefined;

export class FakeInput {
  private callback: InputCallback | null = null;

  subscribe = (cb: InputCallback): number => {
    this.callback = cb;

    return 1;
  };

  unsubscribe = (): void => {
    this.callback = null;
  };

  get subscribed(): boolean {
    return this.callback !== null;
  }

  send(handle: number, event: Record<string, unknown>): boolean | number | undefined {
    return this.sendJSON(handle, JSON.stringify(event));
  }

  sendJSON(handle: number, eventJSON: string): boolean | number | undefined {
    if (!this.callback) throw new Error("the input router never subscribed");

    return this.callback(handle, eventJSON);
  }
}
