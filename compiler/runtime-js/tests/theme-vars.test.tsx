import {afterEach, beforeEach, describe, expect, test} from "bun:test";
import {act} from "react";

import {setCreactVars, useCreactVars} from "../src/theme/vars.js";
import {installNullEngine, mount, render, rerender} from "./support/render.js";
import {clearHostGlobals} from "./support/globals.js";

let uninstall: () => void;

beforeEach(() => {
  uninstall = installNullEngine();
  globalThis.__cr_vars = {accent: "red"};
  globalThis.__cr_onVarsChanged?.();
});

afterEach(() => {
  uninstall();
  clearHostGlobals("__cr_vars");
});

function installInPlaceSetVars(): void {
  const engine = globalThis.__cr_engine;
  const vars = globalThis.__cr_vars;
  if (!engine || !vars) throw new Error("expected an engine and a vars object");

  engine.setVars = (json: string) => {
    Object.assign(vars, JSON.parse(json));
    globalThis.__cr_onVarsChanged?.();
  };
}

describe("useCreactVars", () => {
  test("re-renders when the engine updates the vars object in place", async () => {
    installInPlaceSetVars();
    const seen: string[] = [];

    function Probe() {
      seen.push(useCreactVars().accent ?? "");

      return null;
    }

    const unmount = await render(<Probe />);

    await act(async () => {
      setCreactVars({accent: "blue"});
    });

    expect(seen[seen.length - 1]).toBe("blue");
    unmount();
  });

  test("hands out a new object for each change", async () => {
    installInPlaceSetVars();
    const snapshots: Record<string, string>[] = [];

    function Probe() {
      snapshots.push(useCreactVars());

      return null;
    }

    const unmount = await render(<Probe />);
    const before = snapshots[snapshots.length - 1];

    await act(async () => {
      setCreactVars({accent: "blue"});
    });

    const after = snapshots[snapshots.length - 1];
    expect(after).not.toBe(before);
    expect(after).toEqual({accent: "blue"});
    unmount();
  });

  test("hands out the same object between changes", async () => {
    const snapshots: Record<string, string>[] = [];

    function Probe(_props: {label: string}) {
      snapshots.push(useCreactVars());

      return null;
    }

    const root = await mount(<Probe label="first" />);
    await rerender(root, <Probe label="second" />);

    expect(snapshots).toHaveLength(2);
    expect(snapshots[1]).toBe(snapshots[0]);
    act(() => root.unmount());
  });
});
