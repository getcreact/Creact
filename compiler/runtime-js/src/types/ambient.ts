import type {CrStyleTable, CrViewportDims} from "../reconciler/style/types.js";
import type {CrEngineDriver, CrInputShim, CrNativeShim} from "./shims.js";

declare global {
  var __cr_engine: CrEngineDriver | undefined;
  var __cr_native: CrNativeShim | undefined;
  var __cr_input: CrInputShim | undefined;
  var __cr_now: (() => number) | undefined;

  var __cr_styles: CrStyleTable | undefined;

  var __cr_vars: Record<string, string> | undefined;

  var __cr_styles_mq: Record<string, CrStyleTable> | undefined;

  var __cr_viewport: CrViewportDims | undefined;

  var __cr_invalidateViewport: (() => void) | undefined;

  var __cr_onVarsChanged: (() => void) | undefined;

  var __cr_onTablesChanged: (() => void) | undefined;

  var __cr_force_json: boolean | undefined;

  interface Console {
    log(...args: unknown[]): void;

    warn(...args: unknown[]): void;

    error(...args: unknown[]): void;

    info(...args: unknown[]): void;

    debug(...args: unknown[]): void;
  }

  var console: Console;

  function setTimeout(handler: (...args: never[]) => void, ms?: number, ...args: unknown[]): number;

  function clearTimeout(handle: number): void;

  function setInterval(handler: (...args: never[]) => void, ms?: number, ...args: unknown[]): number;

  function clearInterval(handle: number): void;

  function requestAnimationFrame(callback: (timestamp: number) => void): number;

  function cancelAnimationFrame(handle: number): void;

  function queueMicrotask(callback: () => void): void;

  function structuredClone<T>(value: T): T;

  interface Performance {
    now(): number;
  }

  var performance: Performance;
}
