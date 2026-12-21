import {afterEach, describe, expect, test} from "bun:test";

import {CrIntl} from "../src/globals/intl/install-intl.js";
import {patchDateLocaleMethods} from "../src/globals/intl/date-time/date-patches.js";
import installGlobals from "../src/globals/setup.js";
import type {CrMutableGlobal} from "../src/globals/types.js";

const g = globalThis as {__cr_viewport?: unknown};
const savedViewport = g.__cr_viewport;

afterEach(() => {
  g.__cr_viewport = savedViewport;
});

function freshGlobal(): Record<string, unknown> {
  return {
    console: {log: () => {}, warn: () => {}, error: () => {}},
    setTimeout,
    clearTimeout,
  };
}

describe("installGlobals on an engine without web globals", () => {
  const WEB = [
    "URL",
    "URLSearchParams",
    "AbortController",
    "AbortSignal",
    "EventTarget",
    "Event",
    "CustomEvent",
    "DOMException",
    "TextEncoder",
    "TextDecoder",
    "structuredClone",
    "atob",
    "btoa",
    "Blob",
    "File",
    "localStorage",
    "sessionStorage",
    "navigator",
    "matchMedia",
    "FormData",
    "Headers",
    "Request",
    "Response",
    "fetch",
    "WebSocket",
    "Intl",
    "self",
    "reportError",
  ];

  test("installs every web global that is missing", () => {
    const target = freshGlobal();
    installGlobals(target as CrMutableGlobal);
    const missing = WEB.filter((name) => target[name] === undefined);
    expect(missing).toEqual([]);
  });

  test("keeps what the engine already has", () => {
    const target = freshGlobal();
    const url = function URL() {};
    target.URL = url;
    target.Intl = {};
    installGlobals(target as CrMutableGlobal);
    expect(target.URL).toBe(url);
    expect(target.Intl).toEqual({});
  });

  test("leaves a non-engine console unwrapped", () => {
    const target = freshGlobal();
    const log = (target.console as {log: unknown}).log;
    installGlobals(target as CrMutableGlobal);
    expect((target.console as {log: unknown}).log).toBe(log);
  });
});

function withPatchedDateLocaleMethods(run: () => void): void {
  const proto = Date.prototype as unknown as Record<string, unknown>;
  const names = ["toLocaleString", "toLocaleDateString", "toLocaleTimeString"];
  const saved = names.map((name) => [name, Object.getOwnPropertyDescriptor(proto, name)] as const);
  try {
    patchDateLocaleMethods();
    run();
  } finally {
    for (const [name, descriptor] of saved) {
      if (descriptor) Object.defineProperty(proto, name, descriptor);
    }
  }
}

const LATE_MARCH_UTC = new Date(Date.UTC(2026, 2, 29, 23, 30));

describe("Intl wiring", () => {
  test("DateTimeFormat works without new and uses the user's time zone", () => {
    g.__cr_viewport = {conventions: {locale: "nl-NL", timeZone: "Europe/Amsterdam"}};
    const dtf = (CrIntl.DateTimeFormat as unknown as () => {resolvedOptions(): {timeZone: string}})();

    expect(dtf.resolvedOptions().timeZone).toBe("Europe/Amsterdam");
  });

  test("NumberFormat works without new and uses the user's locale", () => {
    g.__cr_viewport = {conventions: {locale: "nl-NL", timeZone: "Europe/Amsterdam"}};
    const nf = (CrIntl.NumberFormat as unknown as () => {format(n: number): string})();

    expect(nf.format(1234.5)).toBe("1.234,5");
  });

  test("DateTimeFormat constructed with new is an instance of it", () => {
    expect(new CrIntl.DateTimeFormat("en-US")).toBeInstanceOf(CrIntl.DateTimeFormat);
  });

  test("cached toLocaleDateString formatters follow their options", () => {
    withPatchedDateLocaleMethods(() => {
      expect(LATE_MARCH_UTC.toLocaleDateString("en-US", {timeZone: "UTC", month: "long", day: "numeric"})).toBe("March 29");
      expect(LATE_MARCH_UTC.toLocaleDateString("en-US", {timeZone: "UTC", month: "short", day: "numeric"})).toBe("Mar 29");
      expect(LATE_MARCH_UTC.toLocaleDateString("en-US", {timeZone: "Asia/Tokyo", month: "short", day: "numeric"})).toBe("Mar 30");
    });
  });

  test("toLocaleDateString without a zone uses the user's zone", () => {
    withPatchedDateLocaleMethods(() => {
      g.__cr_viewport = {conventions: {locale: "en-US", timeZone: "UTC"}};

      expect(LATE_MARCH_UTC.toLocaleDateString(undefined, {timeZone: undefined, day: "numeric"})).toBe("29");
    });
  });
});
