import {CrEvent} from "./event.js";

interface CrErrorEvent extends CrEvent {
  message: string;
  error: unknown;
  filename: string;
  lineno: number;
  colno: number;
}

interface CrReportingGlobal {
  reportError?: unknown;
  window?: {dispatchEvent?: unknown};
  console?: {error?: (...args: unknown[]) => void};
}

function errorMessage(error: unknown): string {
  return typeof error === "object" && error !== null && "message" in error ? String((error as {message: unknown}).message) : String(error);
}

function errorEvent(error: unknown): CrErrorEvent {
  const event = new CrEvent("error", {cancelable: true}) as CrErrorEvent;
  Object.assign(event, {message: errorMessage(error), error, filename: "", lineno: 0, colno: 0});

  return event;
}

interface CrErrorEventTarget {
  dispatchEvent(event: unknown): unknown;
}

function canDispatch(win: CrReportingGlobal["window"]): win is CrErrorEventTarget {
  return typeof win?.dispatchEvent === "function";
}

function errorEventHandled(win: CrErrorEventTarget, error: unknown): boolean {
  try {
    const event = errorEvent(error);
    win.dispatchEvent(event);

    return event.defaultPrevented;
  } catch {
    return false;
  }
}

export default function installReportError(globals: object): void {
  const target = globals as CrReportingGlobal;
  if (typeof target.reportError === "function") return;

  let reporting = false;
  target.reportError = (error: unknown): void => {
    const win = target.window;
    let handled = false;
    if (!reporting && canDispatch(win)) {
      reporting = true;
      handled = errorEventHandled(win, error);
      reporting = false;
    }
    if (!handled) target.console?.error?.(error);
  };
}
