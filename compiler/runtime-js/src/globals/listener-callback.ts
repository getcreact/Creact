import type {CrEventCallback, CrListenerOptions} from "./types.js";

type CrCallback<TEvent> = ((event: TEvent) => unknown) | {handleEvent(event: TEvent): unknown};

export function isCallback(value: unknown): value is CrEventCallback {
  return typeof value === "function" || (typeof value === "object" && value !== null);
}

export function optionsObject(options: boolean | CrListenerOptions | undefined): CrListenerOptions {
  return typeof options === "object" && options !== null ? options : {};
}

export function callListener<TEvent>(target: unknown, callback: CrCallback<TEvent>, event: TEvent): void {
  if (typeof callback === "function") {
    callback.call(target, event);

    return;
  }

  const handleEvent = (callback as {handleEvent?: unknown}).handleEvent;
  if (typeof handleEvent !== "function") throw new TypeError("handleEvent is not a function");

  handleEvent.call(callback, event);
}
