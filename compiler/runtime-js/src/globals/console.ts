import counterMethods from "./console/counter-methods.js";
import formatLogArgs from "./console/format.js";
import groupMethods from "./console/group-methods.js";
import reportMethods from "./console/report-methods.js";
import timerMethods from "./console/timer-methods.js";
import type {CrConsoleObject, CrConsoleState, CrEmit, CrLogLevel, CrPrint} from "./console/types.js";
import type {CrAnyFn} from "./types.js";
import {defineHidden} from "./webidl/define.js";

const INSTALLED = Symbol.for("creact.console.installed");
const NATIVE = Symbol.for("creact.console.native");
const LOG_LEVELS: readonly CrLogLevel[] = ["log", "info", "warn", "error", "debug"];

type CrNativeConsole = Partial<Record<CrLogLevel, CrAnyFn>>;

interface CrConsoleHost {
  console?: CrConsoleObject;
  performance?: {now?: () => number};
}

function nativeMethods(target: CrConsoleObject): CrNativeConsole {
  const native: CrNativeConsole = {};
  for (const level of LOG_LEVELS) {
    const method = target[level];
    if (typeof method === "function") native[level] = method as CrAnyFn;
  }

  return native;
}

function indentLines(text: string, indent: string): string {
  return indent === "" ? text : indent + text.split("\n").join(`\n${indent}`);
}

function hostClock(host: CrConsoleHost): () => number {
  return () => {
    const performance = host.performance;

    return performance && typeof performance.now === "function" ? performance.now() : Date.now();
  };
}

export default function installConsole(globals: object): void {
  const host = globals as CrConsoleHost;
  if (typeof host.console !== "object" || host.console === null) host.console = {};
  const target = host.console;
  if (target[INSTALLED] === true) return;

  const native = nativeMethods(target);
  const state: CrConsoleState = {indent: "", counts: new Map(), timers: new Map()};
  const emit: CrEmit = (level, text) => {
    const method = native[level] ?? native.log;
    if (method !== undefined) method.call(target, indentLines(text, state.indent));
  };
  const print: CrPrint = (level, args) => emit(level, formatLogArgs(args));

  for (const level of LOG_LEVELS) {
    if (native[level] !== undefined || native.log !== undefined) target[level] = (...args: unknown[]) => print(level, args);
  }
  Object.assign(target, groupMethods(state, print), counterMethods(state, emit), timerMethods(hostClock(host), state, emit, print), reportMethods(emit, print));
  defineHidden(target, NATIVE, native);
  defineHidden(target, INSTALLED, true);
}
