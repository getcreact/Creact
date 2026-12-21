/** @jsxImportSource ../src */
import {afterEach, beforeEach, describe, expect, spyOn, test} from "bun:test";
import {act, type ReactNode, type RefObject, useRef} from "react";

import {forgetFeatureReports, featureInstalled, needFeature} from "../src/reconciler/features.js";
import {clearHostGlobals, hostGlobals} from "./support/globals.js";
import {JsonEngineMock} from "./support/json-engine.js";
import {createTestRoot} from "./support/render.js";

const dev = globalThis as {__creactScannedFeatures?: Set<string>};

let reports: string[] = [];

let restoreConsole = (): void => {};

beforeEach(() => {
  reports = [];
  const spy = spyOn(console, "error").mockImplementation((...parts: unknown[]) => {
    reports.push(parts.map(String).join(" "));
  });
  restoreConsole = () => spy.mockRestore();
  forgetFeatureReports();
  hostGlobals.__cr_engine = new JsonEngineMock();
  hostGlobals.__cr_styles = {};
});

afterEach(() => {
  restoreConsole();
  delete dev.__creactScannedFeatures;
  clearHostGlobals("__cr_engine", "__cr_styles");
});

async function mount(element: ReactNode): Promise<void> {
  const root = await createTestRoot();
  await act(async () => root.render(element));
  await act(async () => root.unmount());
}

function reportedFeatures(): (string | undefined)[] {
  return reports.map((line) => /"([a-z]+)" feature/.exec(line)?.[1]).sort();
}

function Referenced() {
  const box: RefObject<unknown> = useRef(null);

  return <div ref={box as never} />;
}

describe("needFeature", () => {
  test("reports a feature that is not installed, once", () => {
    needFeature("holograms", "<hologram>");
    needFeature("holograms", "<hologram>");

    expect(reports).toHaveLength(1);
  });

  test("the report names the user, the missing feature and the plugin option that adds it", () => {
    needFeature("holograms", "<hologram>");

    expect(reports[0]).toContain('<hologram> needs the "holograms" feature');
    expect(reports[0]).toContain("missing from this bundle");
    expect(reports[0]).toContain("Add it to the creact plugin option features.include");
  });

  test("an installed feature is silent", () => {
    featureInstalled("lasers");
    needFeature("lasers", "<laser>");

    expect(reports).toEqual([]);
  });

  test("in dev an installed feature the source never names is reported as dropped later", () => {
    featureInstalled("lasers");
    dev.__creactScannedFeatures = new Set(["dialog"]);
    needFeature("lasers", "<laser>");

    expect(reports).toEqual([expect.stringContaining("left out of a production build")]);
  });
});

describe("features needed by what is rendered", () => {
  test("nothing is reported while the dev scan names everything that is used", async () => {
    dev.__creactScannedFeatures = new Set(["dialog", "handlers", "dom", "tooltips"]);
    await mount(
      <dialog title="Settings" onClick={() => {}}>
        <Referenced />
      </dialog>,
    );

    expect(reports).toEqual([]);
  });

  test("a tag, a handler and a ref the source never names are each reported", async () => {
    dev.__creactScannedFeatures = new Set();
    await mount(
      <dialog title="Settings" onClick={() => {}}>
        <Referenced />
        <a href="/next">next</a>
        <label htmlFor="name">name</label>
        <progress value={1} />
        <details>
          <summary>more</summary>
        </details>
        <select>
          <option>one</option>
        </select>
        <input type="checkbox" />
        <button type="button">go</button>
      </dialog>,
    );

    expect(reportedFeatures()).toEqual(["controls", "details", "dialog", "dom", "forms", "handlers", "labels", "meters", "select", "selectors"]);
  });

  test("plain boxes and text need no feature", async () => {
    dev.__creactScannedFeatures = new Set();
    await mount(
      <div className="plain">
        <p>text</p>
      </div>,
    );

    expect(reports).toEqual([]);
  });
});
