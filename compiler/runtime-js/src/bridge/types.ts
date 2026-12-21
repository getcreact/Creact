import type {ReactNode} from "react";

export interface CrMessage {
  readonly type: string;
}

export interface CrAnyMessage {
  readonly type: string;

  readonly [key: string]: unknown;
}

export interface CrQuery {
  readonly req: unknown;
  readonly res: unknown;
}

export type CrQueryMap = Record<string, CrQuery>;

export type CrQueryProtocol<Q> = {[K in keyof Q]: CrQuery};

export type CrQueryName<Q = CrQueryMap> = keyof Q & string;

export type CrQueryArgs<Q extends CrQueryProtocol<Q>, K extends CrQueryName<Q>> = Q[K]["req"] extends void ? [request?: Q[K]["req"]] : [request: Q[K]["req"]];

export type CrRuntimeCommand = {
  readonly type: "ui/fatal-error";
  readonly message: string;
  readonly stack: string;
  readonly componentStack: string;
};

export type CrEventHandler<Evt extends CrMessage = CrAnyMessage> = (event: Evt) => void;

export type CrUnsubscribe = () => void;

export interface CrBridge<Cmd extends CrMessage = CrAnyMessage, Evt extends CrMessage = CrAnyMessage, Q extends CrQueryProtocol<Q> = CrQueryMap> {
  readonly kind: "local" | "mock";

  dispatch(command: Cmd): void;

  subscribe(handler: CrEventHandler<Evt>): CrUnsubscribe;

  query<K extends CrQueryName<Q>>(name: K, request: Q[K]["req"]): Promise<Q[K]["res"]>;

  dispose?(): void;
}

export type CrAnyBridge = CrBridge<CrMessage, CrMessage, Record<never, CrQuery>>;

export type CrMockQueryAnswer<Q extends CrQueryProtocol<Q>, K extends CrQueryName<Q>> = Q[K]["res"] | ((request: Q[K]["req"]) => Q[K]["res"] | Promise<Q[K]["res"]>);

export type CrMockQueries<Q extends CrQueryProtocol<Q>> = {
  readonly [K in CrQueryName<Q>]?: CrMockQueryAnswer<Q, K>;
};

export interface CrMockBridgeOptions<Cmd extends CrMessage = CrAnyMessage, Evt extends CrMessage = CrAnyMessage, Q extends CrQueryProtocol<Q> = CrQueryMap> {
  readonly queries?: CrMockQueries<Q>;

  readonly onCommand?: (command: Cmd, emit: (event: Evt) => void) => void;
}

export interface CrBridgeProviderProps<Cmd extends CrMessage = CrAnyMessage, Evt extends CrMessage = CrAnyMessage, Q extends CrQueryProtocol<Q> = CrQueryMap> {
  readonly bridge: CrBridge<Cmd, Evt, Q>;
  readonly children?: ReactNode;
}

export interface CrQueryState<T> {
  readonly status: "pending" | "ok" | "error";
  readonly data: T | null;
  readonly error: Error | null;

  refetch(): void;
}
