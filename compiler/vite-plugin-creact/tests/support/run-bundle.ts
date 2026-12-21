import {readFileSync} from "node:fs";
import {pathToFileURL} from "node:url";

const host = globalThis as Record<string, unknown>;

const created: {type: string; props: Record<string, unknown>}[] = [];

const updated: {handle: number; props: Record<string, unknown>}[] = [];

type CrInputListener = (handle: number, eventJSON: string) => number;

const inputListeners: CrInputListener[] = [];

const errors: string[] = [];

const quiet: string[] = [];

const ignore = (): void => {};

function clickEveryNode(): void {
  for (let handle = 1; handle <= created.length; handle++) {
    for (const listener of inputListeners) listener(handle, JSON.stringify({type: "click"}));
  }
}

host.__cr_engine = {
  createPrimitive(type: string, propsJSON: string): number {
    created.push({type, props: JSON.parse(propsJSON) as Record<string, unknown>});

    return created.length;
  },
  destroyPrimitive: ignore,
  setProps(handle: number, propsJSON: string): void {
    updated.push({handle, props: JSON.parse(propsJSON) as Record<string, unknown>});
  },
  appendChild: ignore,
  removeChild: ignore,
  insertBefore: ignore,
  setRoot: ignore,
};
host.__cr_input = {
  subscribe(listener: CrInputListener): number {
    return inputListeners.push(listener);
  },
  unsubscribe: ignore,
  setQuietEvents(types: string): void {
    quiet.push(types);
  },
};
host.__cr_force_json = true;
console.error = (...parts: unknown[]): void => {
  errors.push(parts.map(String).join(" "));
};
const [bundlePath = "", stylesPath] = process.argv.slice(2);

host.__cr_styles = stylesPath ? JSON.parse(readFileSync(stylesPath, "utf8")) : {};

function report(): void {
  console.log(JSON.stringify({probe: host.__probe ?? null, created, updated, errors, quiet}));
}

process.once("beforeExit", clickEveryNode);
process.once("exit", report);

await import(pathToFileURL(bundlePath).href);
