export class TokenSubscribers<F extends (...args: never[]) => unknown> {
  private readonly callbacks = new Map<number, F>();

  private nextToken = 1;

  constructor(private readonly label: string) {}

  subscribe(callback: F): number {
    const token = this.nextToken++;
    this.callbacks.set(token, callback);

    return token;
  }

  unsubscribe(token: number): void {
    this.callbacks.delete(token);
  }

  notify(invoke: (callback: F) => void): void {
    for (const callback of Array.from(this.callbacks.values())) {
      try {
        invoke(callback);
      } catch (error) {
        console.error(`creact/web: ${this.label} threw`, error);
      }
    }
  }
}
