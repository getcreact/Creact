import type {CrOnDemandGlobal} from "../../src/bundle/on-demand-globals";

export type CrWebGlobalGate = Exclude<CrOnDemandGlobal, "intl" | "timezones">;

export interface CrGateCase {
  readonly use: string;
  readonly probe: string;
  readonly expected: unknown;
}

export const WEB_GLOBAL_GATES: Readonly<Record<CrWebGlobalGate, CrGateCase>> = {
  listeners: {
    use: `globalThis.pings = 0;
window.addEventListener("ping", () => pings++);
window.dispatchEvent({type: "ping"});`,
    probe: `pings + typeof document.visibilityState`,
    expected: "1string",
  },
  console: {use: `console.log("x");`, probe: `typeof console.table`, expected: "function"},
  performance: {
    use: `performance.mark("start");`,
    probe: `performance.getEntriesByName("start").length`,
    expected: 1,
  },
  domexception: {
    use: `globalThis.made = new DOMException("gone", "NotFoundError");`,
    probe: `made.name + ":" + made.code`,
    expected: "NotFoundError:8",
  },
  eventtarget: {
    use: `globalThis.heard = 0;
const target = new EventTarget();
target.addEventListener("ping", () => heard++);
target.dispatchEvent(new Event("ping"));`,
    probe: `heard`,
    expected: 1,
  },
  reporterror: {
    use: `globalThis.caught = "";
window.addEventListener("error", (event) => {
  caught = event.message;
  event.preventDefault();
});
reportError(new Error("boom"));`,
    probe: `caught`,
    expected: "boom",
  },
  abort: {
    use: `const controller = new AbortController();
controller.abort();
globalThis.aborted = controller.signal.aborted;`,
    probe: `aborted`,
    expected: true,
  },
  encoding: {
    use: `globalThis.bytes = new TextEncoder().encode("h\\u00e9").length;`,
    probe: `bytes + new TextDecoder().decode(new Uint8Array([104, 105]))`,
    expected: "3hi",
  },
  base64: {use: `globalThis.encoded = btoa("hi");`, probe: `atob(encoded)`, expected: "hi"},
  blob: {use: `globalThis.blob = new Blob(["abc"]);`, probe: `blob.size`, expected: 3},
  structuredclone: {
    use: `globalThis.copy = structuredClone({nested: {n: 1}});`,
    probe: `copy.nested.n`,
    expected: 1,
  },
  url: {
    use: `globalThis.url = new URL("https://example.com/a?b=1");`,
    probe: `url.host + url.searchParams.get("b")`,
    expected: "example.com1",
  },
  crypto: {
    use: `globalThis.random = crypto.getRandomValues(new Uint8Array(4));`,
    probe: `random.length`,
    expected: 4,
  },
  storage: {
    use: `localStorage.setItem("k", "v");`,
    probe: `localStorage.getItem("k")`,
    expected: "v",
  },
  navigator: {
    use: `globalThis.agent = navigator.userAgent;`,
    probe: `typeof agent`,
    expected: "string",
  },
  viewport: {
    use: `globalThis.width = innerWidth;`,
    probe: `typeof width + typeof screen.width`,
    expected: "numbernumber",
  },
  media: {
    use: `globalThis.mql = matchMedia("(min-width: 1px)");`,
    probe: `mql.media`,
    expected: "(min-width: 1px)",
  },
  open: {use: `globalThis.opened = window.open("");`, probe: `opened`, expected: null},
  formdata: {
    use: `const data = new FormData();
data.append("a", "1");
globalThis.field = data.get("a");`,
    probe: `field`,
    expected: "1",
  },
  fetch: {
    use: `globalThis.headers = new Headers({a: "1"});`,
    probe: `headers.get("a") + typeof fetch`,
    expected: "1function",
  },
  websocket: {use: `globalThis.Socket = WebSocket;`, probe: `Socket.OPEN`, expected: 1},
};

export const WEB_GLOBAL_NAMES: Readonly<Record<CrWebGlobalGate, readonly string[]>> = {
  listeners: ["addEventListener", "dispatchEvent", "document"],
  console: ["console.table"],
  performance: ["performance.mark", "PerformanceEntry"],
  domexception: ["DOMException"],
  eventtarget: ["EventTarget", "Event", "CustomEvent"],
  reporterror: ["reportError"],
  abort: ["AbortController", "AbortSignal"],
  encoding: ["TextEncoder", "TextDecoder"],
  base64: ["atob", "btoa"],
  blob: ["Blob", "File"],
  structuredclone: ["structuredClone"],
  url: ["URL", "URLSearchParams"],
  crypto: ["crypto"],
  storage: ["localStorage", "sessionStorage", "Storage"],
  navigator: ["navigator"],
  viewport: ["innerWidth", "devicePixelRatio", "screen"],
  media: ["matchMedia", "MediaQueryList"],
  open: ["open"],
  formdata: ["FormData"],
  fetch: ["fetch", "Headers", "Request", "Response"],
  websocket: ["WebSocket"],
};
