import {afterEach, describe, expect, test} from "bun:test";
import {act, createElement} from "react";

import {activeRingStats, flushCommands, opSetProps} from "../src/reconciler/host-ops.js";
import type {CrRoot} from "../src/reconciler/root.js";
import {STATIC_KEY_IDS} from "../src/reconciler/wire/interned-table.js";
import {DEFINE_PROP_KEY, OP_APPEND_CHILD, OP_CREATE, OP_DEFINE_KEY, OP_SET_PROPS} from "../src/reconciler/wire/opcodes.js";
import {clearHostGlobals, hostGlobals} from "./support/globals.js";
import {JsonEngineMock} from "./support/json-engine.js";
import {mount} from "./support/render.js";
import {installRingEngine} from "./support/ring-engine-install.js";
import {allCommands, commandsWithOp, RingEngineMock} from "./support/ring.js";
import {type Cmd, definitionOf, entriesOf} from "./support/ring-decoder.js";
import resetHostState from "../src/testing/host-state.js";

describe("host config integration", () => {
  let uninstall: () => void = () => {};

  afterEach(() => {
    uninstall();
    clearHostGlobals("__cr_styles", "__cr_force_json");
  });

  async function renderBoxWithText(): Promise<CrRoot> {
    const root = await mount(createElement("box", {style: {width: 100, flexDirection: "row"}}, createElement("text", null, "hi")));
    flushCommands();

    return root;
  }

  test.each([
    ["creates", OP_CREATE],
    ["prop sets", OP_SET_PROPS],
    ["appends", OP_APPEND_CHILD],
  ])("with a ring host, a commit's %s go through the ring", async (_, op) => {
    const engine = new RingEngineMock();
    hostGlobals.__cr_styles = {};
    uninstall = installRingEngine(engine);
    const root = await renderBoxWithText();

    expect(commandsWithOp(engine, op).length).toBeGreaterThan(0);
    act(() => root.unmount());
    flushCommands();
  });

  test("__cr_force_json disables the ring", () => {
    hostGlobals.__cr_engine = new JsonEngineMock();
    hostGlobals.__cr_force_json = true;
    resetHostState();
    uninstall = () => {
      clearHostGlobals("__cr_engine");
      resetHostState();
    };

    expect(activeRingStats()).toBeNull();
  });

  test("__cr_force_json sends props as JSON", async () => {
    const engine = new JsonEngineMock();
    hostGlobals.__cr_engine = engine;
    hostGlobals.__cr_styles = {};
    hostGlobals.__cr_force_json = true;
    resetHostState();
    uninstall = () => {
      clearHostGlobals("__cr_engine");
      resetHostState();
    };
    const root = await mount(createElement("box", {style: {width: 100}}));

    expect(engine.lastCreatedProps("box").width).toBe(100);
    act(() => root.unmount());
  });
});

describe("ring negotiation", () => {
  function warningsForUnusableRing(breakRing: (e: RingEngineMock) => void): {jsonCalls: string[]; warnings: string[]} {
    const e = new RingEngineMock();
    breakRing(e);
    const jsonCalls: string[] = [];
    e.setProps = (_h: number, json: string) => {
      jsonCalls.push(json);
    };
    const uninstallRing = installRingEngine(e);
    const warn = console.warn;
    const warnings: string[] = [];
    console.warn = (...args: unknown[]) => {
      warnings.push(args.join(" "));
    };
    try {
      opSetProps(1, {width: 1});
      opSetProps(1, {width: 2});
    } finally {
      console.warn = warn;
      uninstallRing();
    }

    return {jsonCalls, warnings};
  }

  test("an engine exposing a ring it cannot use gets a diagnostic, not a silent JSON fallback", () => {
    const {jsonCalls, warnings} = warningsForUnusableRing((e) => {
      e.ringWireVersion = 99;
    });

    expect(jsonCalls).toHaveLength(2);
    expect(warnings).toEqual([expect.stringContaining("wire version")]);
  });

  test("a ring that is not a buffer gets a diagnostic, not a silent JSON fallback", () => {
    const {jsonCalls, warnings} = warningsForUnusableRing((e) => {
      (e as unknown as {ring: unknown}).ring = {};
    });

    expect(jsonCalls).toHaveLength(2);
    expect(warnings).toEqual([expect.stringContaining("not an ArrayBuffer")]);
  });
});

function keyNames(cmds: readonly Cmd[]): Map<number, string> {
  const names = new Map<number, string>();
  for (const [key, id] of STATIC_KEY_IDS) names.set(id, key);
  for (const cmd of cmds) {
    if (cmd.op !== OP_DEFINE_KEY) continue;

    const definition = definitionOf(cmd);
    if (definition.kind === DEFINE_PROP_KEY) names.set(definition.id, definition.text);
  }

  return names;
}

function setPropsEntries(e: RingEngineMock, handle: number): [string, unknown][] {
  const cmds = allCommands(e);
  const names = keyNames(cmds);

  return cmds
    .filter((c) => c.op === OP_SET_PROPS && c.words[0] === handle)
    .flatMap((c) => entriesOf(c).map((entry): [string, unknown] => [names.get(entry.keyId) ?? String(entry.keyId), entry.value]));
}

function ringEntriesFor(propSets: Record<string, unknown>[]): [string, unknown][][] {
  const e = new RingEngineMock();
  const uninstallRing = installRingEngine(e);
  for (const [i, props] of propSets.entries()) opSetProps(i + 1, props);
  flushCommands();
  uninstallRing();

  return propSets.map((_, i) => setPropsEntries(e, i + 1));
}

describe("cascade key-order cache", () => {
  test("prop sets whose key names concatenate alike keep their own order", () => {
    const [first, second] = ringEntriesFor([
      {ab: 1, c: 2},
      {a: 3, bc: 4},
    ]);

    expect(first).toEqual([
      ["ab", 1],
      ["c", 2],
    ]);
    expect(second).toEqual([
      ["a", 3],
      ["bc", 4],
    ]);
  });

  test("two keys in reverse cascade order are written shorthand first", () => {
    const [entries] = ringEntriesFor([{borderColor: "#ff0000", border: "1px solid #00ff00"}]);

    expect(entries).toEqual([
      ["border", "1px solid #00ff00"],
      ["borderColor", "#ff0000"],
    ]);
  });

  test("keys already in cascade order are written as given", () => {
    const [entries] = ringEntriesFor([{border: "1px solid", borderColor: "#ff0000", borderTopColor: "#00ff00", width: 10}]);

    expect(entries).toEqual([
      ["border", "1px solid"],
      ["borderColor", "#ff0000"],
      ["borderTopColor", "#00ff00"],
      ["width", 10],
    ]);
  });

  test("unsorted keys are written in cascade order", () => {
    const [entries] = ringEntriesFor([{borderTopColor: "#00ff00", width: 10, borderColor: "#ff0000", border: "1px solid"}]);

    expect(entries.map(([key]) => key)).toEqual(["border", "borderColor", "borderTopColor", "width"]);
  });
});
