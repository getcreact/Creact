import "./on-demand/listeners.js";
import "./on-demand/console.js";
import "./on-demand/performance.js";
import "./on-demand/domexception.js";
import "./on-demand/eventtarget.js";
import "./on-demand/reporterror.js";
import "./on-demand/abort.js";
import "./on-demand/encoding.js";
import "./on-demand/base64.js";
import "./on-demand/blob.js";
import "./on-demand/structuredclone.js";
import "./on-demand/url.js";
import "./on-demand/crypto.js";
import "./on-demand/storage.js";
import "./on-demand/navigator.js";
import "./on-demand/viewport.js";
import "./on-demand/media.js";
import "./on-demand/open.js";
import "./on-demand/formdata.js";
import "./on-demand/fetch.js";
import "./on-demand/intl.js";
import "./on-demand/timezones.js";
import "./on-demand/websocket.js";
import {onDemandInstallers} from "./on-demand/registry.js";
import type {CrAnyFn, CrMutableGlobal} from "./types.js";
import installWindowAliases from "./window-aliases.js";

const REQUIRED_PROMISE_STATICS: readonly string[] = ["all", "race", "resolve", "reject"];

function missing(name: string): CrAnyFn {
  return () => {
    throw new Error(`creact: the host does not provide the required global \`${name}\`. The C++ engine must register it before evaluating the bundle.`);
  };
}

function requireHostConsole(globals: CrMutableGlobal): void {
  const console = globals.console ?? {};
  globals.console = console;
  console.log ??= missing("console.log");
  console.warn ??= missing("console.warn");
  console.error ??= missing("console.error");
  console.debug ??= console.log;
  console.info ??= console.log;
}

function requireTimers(globals: CrMutableGlobal): void {
  globals.setTimeout ??= missing("setTimeout");
  globals.clearTimeout ??= missing("clearTimeout");
}

function requirePromise(): void {
  if (typeof Promise !== "function") {
    throw new Error("creact: Promise is not available. The host QuickJS build must include native Promise + microtask support (QuickJS-NG does by default).");
  }

  const statics = Promise as unknown as Record<string, unknown>;
  for (const name of REQUIRED_PROMISE_STATICS) {
    if (typeof statics[name] !== "function") throw new Error(`creact: Promise.${name} is missing from this engine.`);
  }
}

function installQueueMicrotask(globals: CrMutableGlobal): void {
  if (globals.queueMicrotask) return;

  globals.queueMicrotask = (callback: unknown) => {
    Promise.resolve().then(() => {
      try {
        (callback as () => void)();
      } catch (error) {
        globals.console?.error?.("creact: queueMicrotask callback threw", error);
      }
    });
  };
}

function installClock(globals: CrMutableGlobal): void {
  if (!globals.performance || typeof globals.performance.now !== "function") {
    const now = globals.__cr_now ?? globals.Date?.now ?? (() => 0);
    globals.performance = {now};
  }

  if (globals.Date && typeof globals.Date.now !== "function") {
    const performance = globals.performance;
    globals.Date.now = () => performance.now?.() ?? 0;
  }
}

function installOnDemandGlobals(globals: CrMutableGlobal): void {
  for (const install of onDemandInstallers) install(globals);
}

export default function installGlobals(globals: CrMutableGlobal): void {
  requireHostConsole(globals);
  requireTimers(globals);
  requirePromise();
  installQueueMicrotask(globals);
  installClock(globals);
  installWindowAliases(globals);
  installOnDemandGlobals(globals);
}

installGlobals(globalThis as unknown as CrMutableGlobal);
