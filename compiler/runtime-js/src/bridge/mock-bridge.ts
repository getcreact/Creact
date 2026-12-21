import {HandlerSet} from "./handler-set.js";
import type {CrAnyMessage, CrBridge, CrEventHandler, CrMessage, CrMockBridgeOptions, CrMockQueryAnswer, CrQueryMap, CrQueryName, CrQueryProtocol, CrUnsubscribe} from "./types.js";

export class MockBridge<Cmd extends CrMessage = CrAnyMessage, Evt extends CrMessage = CrAnyMessage, Q extends CrQueryProtocol<Q> = CrQueryMap> implements CrBridge<Cmd, Evt, Q> {
  readonly kind = "mock" as const;

  private readonly handlers = new HandlerSet<Evt>("MockBridge");

  constructor(private readonly options: CrMockBridgeOptions<Cmd, Evt, Q> = {}) {}

  dispatch(command: Cmd): void {
    this.options.onCommand?.(command, (event) => this.emit(event));
  }

  subscribe(handler: CrEventHandler<Evt>): CrUnsubscribe {
    return this.handlers.add(handler);
  }

  async query<K extends CrQueryName<Q>>(name: K, request: Q[K]["req"]): Promise<Q[K]["res"]> {
    const queries = this.options.queries;
    if (!queries || !Object.prototype.hasOwnProperty.call(queries, name)) {
      throw new Error(`MockBridge: no answer configured for query "${name}"`);
    }

    const answer = queries[name] as CrMockQueryAnswer<Q, K>;
    if (typeof answer === "function") {
      return (answer as (request: Q[K]["req"]) => Q[K]["res"] | Promise<Q[K]["res"]>)(request);
    }

    return answer as Q[K]["res"];
  }

  emit(event: Evt): void {
    this.handlers.emit(event);
  }

  dispose(): void {
    this.handlers.clear();
  }
}
