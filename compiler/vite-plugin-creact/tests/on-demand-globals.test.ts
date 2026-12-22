import {beforeAll, describe, expect, test} from "bun:test";

import {readFileSync} from "node:fs";
import path from "node:path";

import {buildAppBundle} from "../src/bundle/build";
import {esbuildBundle} from "./support/app-bundle";
import {APP_PREAMBLE, markersIn, viteBundleCode} from "./support/on-demand-build";
import {RUNTIME_ENTRY, withProject} from "./support/vite-project";

const MARKERS = {
  intl: "Europe/Amsterdam",
  fetch: "Headers are immutable",
  websocket: "the host installed no WebSocket sink",
};

const SETUP_MARKER = "does not provide the required global";

const ZONE_HISTORY_MARKER = "function historicZoneEra(";

const TINY_APP_BUDGET = 1_250_000;

const APPS = {
  tiny: `${APP_PREAMBLE}root.render({type: "box"});\n`,
  intl: `${APP_PREAMBLE}root.render({type: "box", props: {title: new Date(0).toLocaleDateString("de-DE")}});\n`,
  fetch: `${APP_PREAMBLE}export const p = fetch("https://example.com/");\n`,
  websocket: `${APP_PREAMBLE}export const ws = () => new WebSocket("wss://example.com/");\n`,
  timeZone: `${APP_PREAMBLE}export const t = new Date(0).toLocaleString("en", {timeZone: "Asia/Tehran"});\n`,
};

const EARLY_USE = {
  "main.ts": `import {weekday} from "./dates";
import {createRoot} from "@getcreact/creact";
createRoot().render({type: "box", props: {title: weekday}});
`,
  "dates.ts": `export const weekday = new Intl.DateTimeFormat("en-GB", {weekday: "long"}).format(0);
`,
};

const PLAIN_APP = `console.log("plain");\n`;

function globalsIn(code: string): string[] {
  return markersIn(code, MARKERS);
}

function installedBeforeUse(code: string): boolean {
  const gate = code.indexOf(MARKERS.intl);
  const use = code.indexOf('new Intl.DateTimeFormat("en-GB"');

  return gate !== -1 && use !== -1 && gate < use;
}

describe("pay-for-use globals in buildAppBundle", () => {
  let tiny = "";

  beforeAll(async () => {
    tiny = await esbuildBundle(APPS.tiny);
  }, 30_000);

  test("an app that uses none of them gets none of them", () => {
    expect(globalsIn(tiny)).toEqual([]);
    expect(tiny).not.toContain("DATE_LOCALES");
  });

  test("an app with the runtime gets the globals setup", () => {
    expect(tiny).toContain(SETUP_MARKER);
  });

  test("an app that uses none of them stays within the size budget", () => {
    expect(tiny.length).toBeLessThan(TINY_APP_BUDGET);
  });

  test.each(["intl", "fetch", "websocket"] as const)(
    "an app that uses %s gets only %s",
    async (name) => {
      expect(globalsIn(await esbuildBundle(APPS[name]))).toEqual([name]);
    },
    30_000,
  );

  test("an app that names a time zone gets the zone history", async () => {
    expect(await esbuildBundle(APPS.timeZone)).toContain(ZONE_HISTORY_MARKER);
  }, 30_000);

  test("an app that formats dates without a time zone leaves the zone history out", async () => {
    expect(await esbuildBundle(APPS.intl)).not.toContain(ZONE_HISTORY_MARKER);
  }, 30_000);
});

describe("pay-for-use globals in the vite build", () => {
  test("an app that uses none of them gets none of them", async () => {
    expect(globalsIn(await viteBundleCode({"main.ts": APPS.tiny}))).toEqual([]);
  }, 30_000);

  test("an app that uses Intl and fetch gets those", async () => {
    const main = `${APPS.intl}export const p = fetch("https://example.com/");\n`;

    expect(globalsIn(await viteBundleCode({"main.ts": main}))).toEqual(["fetch", "intl"]);
  }, 30_000);

  test("a dependency that uses a global counts", async () => {
    const code = await viteBundleCode({
      "main.ts": `${APPS.tiny}import {fmt} from "./lib";\nconsole.log(fmt(1));\n`,
      "lib.ts": `export const fmt = (n: number) => new Intl.NumberFormat("nl-NL").format(n);\n`,
    });

    expect(globalsIn(code)).toEqual(["intl"]);
  }, 30_000);
});

describe("globals are installed before app modules load", () => {
  test("a vite build installs them before the first app module runs", async () => {
    expect(installedBeforeUse(await viteBundleCode(EARLY_USE))).toBe(true);
  }, 30_000);

  test("buildAppBundle installs them before the first app module runs", async () => {
    const code = await withProject(EARLY_USE, async (dir) => {
      const result = await buildAppBundle({
        entry: path.join(dir, "main.ts"),
        outDir: path.join(dir, "dist"),
        mode: "production",
        runtimeJsEntry: RUNTIME_ENTRY,
      });

      return readFileSync(result.bundlePath, "utf8");
    });

    expect(installedBeforeUse(code)).toBe(true);
  }, 30_000);
});

describe("an app without the runtime gets no globals", () => {
  test("a vite build emits no globals setup", async () => {
    expect(await viteBundleCode({"main.ts": PLAIN_APP})).not.toContain(SETUP_MARKER);
  }, 30_000);

  test("buildAppBundle emits no globals setup", async () => {
    expect(await esbuildBundle(PLAIN_APP)).not.toContain(SETUP_MARKER);
  }, 30_000);
});
