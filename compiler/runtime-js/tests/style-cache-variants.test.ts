import {afterEach, beforeEach, describe, expect, test} from "bun:test";
import {act, createElement, type ReactNode} from "react";

import {clearHostGlobals, hostGlobals} from "./support/globals.js";
import {JsonEngineMock} from "./support/json-engine.js";
import {mount} from "./support/render.js";
import {installStyleGlobalsPerTest, loadStyleTable} from "./support/style-globals.js";
import resetHostState from "../src/testing/host-state.js";
import {registeredNodes} from "../src/reconciler/node-registry.js";

installStyleGlobalsPerTest({
  styles: {
    card: {backgroundColor: "#101418"},
    "card:hover": {backgroundColor: "#1b2027"},
    plain: {color: "#f8fafc"},
  },
});

beforeEach(() => {
  hostGlobals.__cr_engine = new JsonEngineMock(700);
  hostGlobals.__cr_force_json = true;
});

afterEach(() => {
  clearHostGlobals("__cr_engine", "__cr_force_json");
  resetHostState();
});

function variantFlagsOf(className: string): boolean[] {
  return [...registeredNodes()].filter((node) => node.rawProps.className === className).map((node) => node.hasVariants);
}

async function mountAndUnmount(element: ReactNode, read: () => boolean[]): Promise<boolean[]> {
  const root = await mount(element);
  const flags = read();
  act(() => root.unmount());

  return flags;
}

const box = (className: string, ...children: ReactNode[]) => createElement("box", {className}, ...children);

describe("variant detection cache", () => {
  test("repeated classNames with a hover rule keep their variant flag", async () => {
    const flags = await mountAndUnmount(box("plain", box("card"), box("card")), () => variantFlagsOf("card"));

    expect(flags).toEqual([true, true]);
  });

  test("a className without variant rules has no variant flag", async () => {
    const flags = await mountAndUnmount(box("plain", box("card")), () => variantFlagsOf("plain"));

    expect(flags).toEqual([false]);
  });

  test("a table swap clears the cached variant flag", async () => {
    expect(await mountAndUnmount(box("card"), () => variantFlagsOf("card"))).toEqual([true]);

    loadStyleTable({card: {backgroundColor: "#101418"}});

    expect(await mountAndUnmount(box("card"), () => variantFlagsOf("card"))).toEqual([false]);
  });
});
