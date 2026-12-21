import {describe, expect, test} from "bun:test";

import {tmpdir} from "node:os";
import path from "node:path";

import {isOnDemandGlobal, ON_DEMAND_GLOBALS} from "../src/bundle/on-demand-globals";
import {collectOnDemandUses, onDemandModules, onDemandSelection} from "../src/bundle/on-demand-selection";

function usesOf(code: string, file?: string): string[] {
  const used = new Set<string>();
  collectOnDemandUses(code, used, file);

  return [...used].sort();
}

function gatesKept(code: string, file = "app/main.tsx", isProd = true): string[] {
  const selection = onDemandSelection({}, isProd);
  selection.scan(code, file);

  return ON_DEMAND_GLOBALS.filter((name) => selection.keeps(name));
}

function inPackage(name: string): string {
  return path.join("app", "node_modules", name, "cjs", "index.js");
}

describe("collectOnDemandUses", () => {
  test("names the globals a source uses", () => {
    expect(usesOf(`a.localeCompare(b); const r = new Response("x");`)).toEqual(["fetch", "intl"]);
  });

  test.each([`prefetch(); const IntlLike = 1; toLocaleFoo(); myWebSocketish();`, `myURL(); BlobLike; cryptography; subscreen; reopen(); atobs`])(
    "ignores look-alike identifiers in %s",
    (code) => {
      expect(usesOf(code)).toEqual([]);
    },
  );

  test("sees globals reached through the global object", () => {
    expect(usesOf(`globalThis["fetch"]("x"); window.WebSocket; const {Intl: I} = globalThis;`)).toEqual(["fetch", "intl", "websocket"]);
  });

  test("ignores local bindings and type-only uses that share a global's name", () => {
    const source = `import {Response} from "./http";
function send(fetch: (u: string) => void, r: Request): Response { fetch("x"); return new Response(); }
const Headers = new Map();
Headers.get("a");
let ws: WebSocket | null = null;
const local = {fetch: 1}.fetch;
const self = {Intl: 1};
self.Intl;
`;

    expect(usesOf(source, "app.ts").filter(isOnDemandGlobal)).toEqual([]);
  });

  test("falls back to the name match when a source does not parse", () => {
    expect(usesOf(`fetch( %%% not code`, "broken.js").filter(isOnDemandGlobal)).toEqual(["fetch"]);
  });
});

describe("onDemandModules", () => {
  const root = path.join(tmpdir(), "rt", "dist");
  const modules = onDemandModules(path.join(root, "index.js"), process.platform);

  test("finds the gate a runtime module installs", () => {
    expect(modules.gateOf(path.join(root, "globals", "on-demand", "intl.js"))).toBe("intl");
  });

  test("ignores an on-demand module that is not a gate", () => {
    expect(modules.gateOf(path.join(root, "globals", "on-demand", "registry.js"))).toBeNull();
  });

  test("ignores a gate-shaped path outside the runtime", () => {
    expect(modules.gateOf(path.join(tmpdir(), "app", "globals", "on-demand", "intl.js"))).toBeNull();
  });

  test("tells runtime files from app files", () => {
    expect(modules.isRuntime(path.join(root, "reconciler", "root.js"))).toBe(true);
    expect(modules.isRuntime(path.join(tmpdir(), "app", "main.ts"))).toBe(false);
  });
});

describe("onDemandSelection", () => {
  test.each([`new URL(href)`, `globalThis.URL`, `window["URL"]`])("finds URL in %s", (code) => {
    expect(gatesKept(code)).toEqual(["url"]);
  });

  test("finds a global behind a typeof check", () => {
    expect(gatesKept(`typeof TextEncoder !== "undefined"`)).toEqual(["encoding"]);
  });

  test("finds a global destructured from the global object", () => {
    expect(gatesKept(`const {structuredClone: clone} = self;`)).toEqual(["structuredclone"]);
  });

  test.each([`globalThis[name]`, `window?.[key]()`, `eval(source)`, `new Function("return this")()`])("keeps everything for %s", (code) => {
    expect(gatesKept(code)).toEqual([...ON_DEMAND_GLOBALS]);
  });

  test.each([`const t = performance.now();`, `typeof performance === "object" ? performance.now() : 0`])("reading the clock in %s keeps no timeline", (code) => {
    expect(gatesKept(code)).toEqual([]);
  });

  test.each([`performance.mark("a")`, `const {now} = performance;`])("%s keeps the performance timeline", (code) => {
    expect(gatesKept(code)).toEqual(["performance"]);
  });

  test.each([
    [`window.addEventListener("resize", onResize)`, ["listeners"]],
    [`window.addEventListener("error", onError)`, ["listeners", "reporterror"]],
    [`window.addEventListener(type, handler)`, ["listeners", "reporterror"]],
    [`window.onerror = report`, ["reporterror"]],
  ])("only error listeners and dynamic listener types need reportError: %s", (code, gates) => {
    expect(gatesKept(code)).toEqual(gates);
  });

  test.each([`window.removeEventListener("resize", onResize)`, `window.dispatchEvent(event)`, `document.visibilityState === "hidden"`])("%s needs the listener shim", (code) => {
    expect(gatesKept(code)).toEqual(["listeners"]);
  });

  test("JSX props named like document need no listener shim", () => {
    expect(gatesKept(`<box onClick={select} documents={[]} />`)).toEqual([]);
  });

  test.each([`<dialog open={open} />`, `menu.open = true; db.open("x")`])("%s is not window.open", (code) => {
    expect(gatesKept(code)).toEqual([]);
  });

  test.each([`open("https://example.com")`, `window.open(href)`, `const {open} = window;`])("%s is window.open", (code) => {
    expect(gatesKept(code)).toEqual(["open"]);
  });

  test.each([`jsx("form", {action: save})`, `<form action={save} />`])("%s needs FormData", (code) => {
    expect(gatesKept(code)).toEqual(["formdata"]);
  });

  test("a word that starts with form needs no FormData", () => {
    expect(gatesKept(`<formatter />; const form = 1;`)).toEqual([]);
  });

  test("naming a time zone adds the zone history to Intl", () => {
    expect(gatesKept(`date.toLocaleString("en", {timeZone: zone})`)).toEqual(["intl", "timezones"]);
  });

  test("naming a time zone style keeps only Intl", () => {
    expect(gatesKept(`date.toLocaleString("en", {timeZoneName: "short"})`)).toEqual(["intl"]);
  });

  test("development builds always format console output", () => {
    expect(gatesKept(``, "app/main.tsx", false)).toEqual(["console"]);
  });

  test("production builds keep nothing for an empty source", () => {
    expect(gatesKept(``)).toEqual([]);
  });

  test.each(["react", "react-reconciler", "scheduler"])("does not scan the feature probes of %s", (name) => {
    expect(gatesKept(`typeof reportError === "function" ? reportError : console.error`, inPackage(name))).toEqual([]);
  });

  test("scans other packages", () => {
    expect(gatesKept(`typeof reportError === "function" ? reportError : console.error`, inPackage("react-query"))).toEqual(["console", "reporterror"]);
  });
});
