import {afterEach, beforeEach, describe, expect, type Mock, spyOn, test} from "bun:test";
import {act, type ReactNode} from "react";

import {forgetFeatureReports} from "../src/reconciler/features.js";
import type {CrRoot} from "../src/reconciler/root.js";
import {installVectorHost} from "../src/reconciler/svg/install-vector-host.js";
import {drawsVectors, isSvgRootAttribute, isVectorNode, isVectorTag, pendingSvgCount, setVectorHost} from "../src/reconciler/svg/vector-host.js";
import {vectorTree} from "../src/reconciler/svg/vector-tree.js";
import {engine, installJsonHostPerTest} from "./support/json-host.js";
import {mount} from "./support/render.js";
import {svgMarkup} from "./support/svg-host.js";

installJsonHostPerTest();

const dev = globalThis as {__creactScannedFeatures?: Set<string>};

let reported: Mock<typeof console.error>;

beforeEach(() => {
  reported = spyOn(console, "error").mockImplementation(() => {});
  forgetFeatureReports();
});

afterEach(() => {
  reported.mockRestore();
  delete dev.__creactScannedFeatures;
  installVectorHost();
});

let root: CrRoot | null = null;

afterEach(() => {
  const mounted = root;
  if (mounted) act(() => mounted.unmount());
  root = null;
});

async function mountApp(element: ReactNode): Promise<void> {
  root = await mount(element);
}

const drawing = (): ReactNode => (
  <svg viewBox="0 0 10 10">
    <circle cx={5} cy={5} r={4} />
  </svg>
);

describe("without the vector host", () => {
  beforeEach(() => {
    setVectorHost(null);
  });

  test.each([
    ["drawsVectors()", () => drawsVectors()],
    ["a circle node", () => isVectorNode(vectorTree.createNode("circle", {}))],
    ["the circle tag", () => isVectorTag("circle")],
    ["the viewBox root attribute", () => isSvgRootAttribute("viewBox")],
  ])("%s does not count as vector", (_, check) => {
    expect(check()).toBe(false);
  });

  test("no svg is pending", () => {
    expect(pendingSvgCount()).toBe(0);
  });

  test("an app without svg renders and builds no markup", async () => {
    await mountApp(<div className="card">plain</div>);

    expect(engine.created.map((node) => node.type)).not.toContain("svg");
    expect(reported).not.toHaveBeenCalled();
  });

  test("an <svg> still mounts, without markup", async () => {
    await mountApp(drawing());

    expect(svgMarkup()).toBeUndefined();
  });
});

describe("with the vector host", () => {
  test("an <svg> draws its children as markup", async () => {
    await mountApp(drawing());

    expect(drawsVectors()).toBe(true);
    expect(String(svgMarkup())).toContain("<circle");
    expect(reported).not.toHaveBeenCalled();
  });

  test("an <svg> the source never names is reported once", async () => {
    dev.__creactScannedFeatures = new Set();
    await mountApp(
      <div>
        {drawing()}
        {drawing()}
      </div>,
    );

    expect(reported).toHaveBeenCalledTimes(1);
    expect(String(reported.mock.calls[0]?.[0])).toContain('<svg> needs the "svg" feature');
  });
});
