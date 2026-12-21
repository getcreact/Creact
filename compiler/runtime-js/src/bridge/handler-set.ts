import type {CrEventHandler, CrMessage, CrUnsubscribe} from "./types.js";

export class HandlerSet<Evt extends CrMessage> {
  private readonly handlers = new Set<CrEventHandler<Evt>>();

  constructor(private readonly owner: string) {}

  add(handler: CrEventHandler<Evt>): CrUnsubscribe {
    this.handlers.add(handler);

    return () => {
      this.handlers.delete(handler);
    };
  }

  emit(event: Evt): void {
    for (const handler of this.handlers) {
      try {
        handler(event);
      } catch (error) {
        console.error(`${this.owner} handler threw:`, error);
      }
    }
  }

  clear(): void {
    this.handlers.clear();
  }
}
