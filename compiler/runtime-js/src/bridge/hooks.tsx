import {createContext, useCallback, useContext, useEffect, useMemo, useRef, useState, useSyncExternalStore} from "react";
import toError from "./to-error.js";
import type {CrAnyBridge, CrAnyMessage, CrBridge, CrBridgeProviderProps, CrEventHandler, CrMessage, CrQueryArgs, CrQueryMap, CrQueryName, CrQueryProtocol, CrQueryState} from "./types.js";

type CrQueryResult<T> = Omit<CrQueryState<T>, "refetch">;

const BridgeContext = createContext<CrAnyBridge | null>(null);

const PENDING: CrQueryResult<never> = {status: "pending", data: null, error: null};

export function BridgeProvider<Cmd extends CrMessage = CrAnyMessage, Evt extends CrMessage = CrAnyMessage, Q extends CrQueryProtocol<Q> = CrQueryMap>({
  bridge,
  children,
}: CrBridgeProviderProps<Cmd, Evt, Q>) {
  return <BridgeContext.Provider value={bridge}>{children}</BridgeContext.Provider>;
}

export function useBridge<Cmd extends CrMessage = CrAnyMessage, Evt extends CrMessage = CrAnyMessage, Q extends CrQueryProtocol<Q> = CrQueryMap>(): CrBridge<Cmd, Evt, Q> {
  const bridge = useContext(BridgeContext);
  if (!bridge) {
    throw new Error("useBridge: no CrBridge in context. Wrap the tree in <BridgeProvider>, or render it with createRoot from creact.");
  }

  return bridge as CrBridge<Cmd, Evt, Q>;
}

export function useBridgeEvent<Evt extends CrMessage = CrAnyMessage>(onEvent: CrEventHandler<Evt>): void {
  const bridge = useBridge<CrAnyMessage, Evt>();
  const handlerRef = useRef(onEvent);
  handlerRef.current = onEvent;

  useEffect(() => bridge.subscribe((event: Evt) => handlerRef.current(event)), [bridge]);
}

export function useBridgeEventValue<T, Evt extends CrMessage = CrAnyMessage>(selector: (event: Evt) => T | undefined, initial: T): T {
  const bridge = useBridge<CrAnyMessage, Evt>();
  const valueRef = useRef<T>(initial);
  const listenersRef = useRef(new Set<() => void>());
  const selectorRef = useRef(selector);
  selectorRef.current = selector;

  useEffect(
    () =>
      bridge.subscribe((event) => {
        const next = selectorRef.current(event);
        if (next === undefined || Object.is(valueRef.current, next)) return;

        valueRef.current = next;
        for (const listener of listenersRef.current) listener();
      }),
    [bridge],
  );

  const subscribe = useCallback((listener: () => void) => {
    listenersRef.current.add(listener);

    return () => {
      listenersRef.current.delete(listener);
    };
  }, []);
  const readValue = (): T => valueRef.current;

  return useSyncExternalStore(subscribe, readValue, readValue);
}

export function useBridgeQuery<Q extends CrQueryProtocol<Q>, K extends CrQueryName<Q>>(
  bridge: CrBridge<CrMessage, CrMessage, Q>,
  name: K,
  ...args: CrQueryArgs<Q, K>
): CrQueryState<Q[K]["res"]> {
  const request = args[0] as Q[K]["req"];
  const [result, setResult] = useState<CrQueryResult<Q[K]["res"]>>(PENDING);
  const latestRequest = useRef(0);
  const requestRef = useRef(request);
  requestRef.current = request;
  const requestKey = JSON.stringify(request ?? null);

  const refetch = useCallback(() => {
    const id = ++latestRequest.current;
    const isLatest = (): boolean => id === latestRequest.current;

    setResult((previous) => ({...previous, status: "pending"}));
    bridge.query(name, requestRef.current).then(
      (data) => {
        if (isLatest()) setResult({status: "ok", data, error: null});
      },
      (error: unknown) => {
        if (isLatest()) setResult({status: "error", data: null, error: toError(error)});
      },
    );
  }, [bridge, name, requestKey]);

  useEffect(() => {
    refetch();

    return () => {
      latestRequest.current++;
    };
  }, [refetch]);

  return useMemo(() => ({...result, refetch}), [result, refetch]);
}
