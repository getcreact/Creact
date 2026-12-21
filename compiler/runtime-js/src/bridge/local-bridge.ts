import type {CrNativeShim} from "../types/shims.js";
import {HandlerSet} from "./handler-set.js";
import toError from "./to-error.js";
import type {CrAnyMessage, CrBridge, CrEventHandler, CrMessage, CrQueryMap, CrQueryName, CrQueryProtocol, CrUnsubscribe} from "./types.js";

export class LocalBridge<Cmd extends CrMessage = CrAnyMessage, Evt extends CrMessage = CrAnyMessage, Q extends CrQueryProtocol<Q> = CrQueryMap> implements CrBridge<Cmd, Evt, Q> {
  readonly kind = "local" as const;

  private readonly native: CrNativeShim;

  private subscription: number | null;

  private readonly handlers = new HandlerSet<Evt>("LocalBridge");

  constructor() {
    const native = globalThis.__cr_native;
    if (!native) {
      throw new Error("LocalBridge: globalThis.__cr_native is not present");
    }

    this.native = native;
    this.subscription = native.subscribe((json) => this.receive(json));
  }

  dispatch(command: Cmd): void {
    this.native.dispatch(JSON.stringify(command));
  }

  subscribe(handler: CrEventHandler<Evt>): CrUnsubscribe {
    return this.handlers.add(handler);
  }

  query<K extends CrQueryName<Q>>(name: K, request: Q[K]["req"]): Promise<Q[K]["res"]> {
    return new Promise((resolve, reject) => {
      this.native.query(
        name,
        JSON.stringify(request ?? null),
        (json) => {
          try {
            resolve(JSON.parse(json) as Q[K]["res"]);
          } catch (error) {
            reject(toError(error));
          }
        },
        (message) => reject(new Error(message)),
      );
    });
  }

  dispose(): void {
    if (this.subscription !== null) {
      this.native.unsubscribe(this.subscription);
      this.subscription = null;
    }

    this.handlers.clear();
  }

  private receive(json: string): void {
    let event: Evt;
    try {
      event = JSON.parse(json) as Evt;
    } catch (error) {
      console.error("LocalBridge: malformed event from host:", error, json);

      return;
    }

    this.handlers.emit(event);
  }
}
