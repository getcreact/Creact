import {afterEach, describe, expect, test} from "bun:test";

import {CrTestEngine} from "../src/testing/test-engine.js";
import {installTestHost} from "../src/testing/test-host.js";
import {CrTestInput} from "../src/testing/test-input.js";

function engineWithTree() {
  const engine = new CrTestEngine();
  const root = engine.createPrimitive("box", JSON.stringify({testID: "root"}));
  const first = engine.createPrimitive("text", JSON.stringify({text: "a"}));
  const second = engine.createPrimitive("text", JSON.stringify({text: "b"}));
  engine.setRoot(root);
  engine.appendChild(root, second);
  engine.insertBefore(root, first, second);

  return {engine, root, first, second};
}

describe("CrTestEngine", () => {
  test("reads the text of the tree in child order", () => {
    expect(engineWithTree().engine.text()).toBe("ab");
  });

  test("lists a node's ancestry from the node up to the root", () => {
    const {engine, root, first} = engineWithTree();

    expect(engine.ancestry(first)).toEqual([first, root]);
  });

  test("finds a node by a prop value", () => {
    const {engine, root} = engineWithTree();

    expect(engine.findByProp("testID", "root")).toBe(root);
  });

  test("merges prop diffs and drops props sent as null", () => {
    const engine = new CrTestEngine();
    const box = engine.createPrimitive("box", JSON.stringify({width: 10, height: 20}));
    engine.setProps(box, JSON.stringify({width: 30, height: null}));

    expect(engine.nodes.get(box)?.props).toEqual({width: 30});
  });

  test("a destroyed node leaves its parent", () => {
    const {engine, root, first, second} = engineWithTree();
    engine.destroyPrimitive(first);

    expect(engine.nodes.has(first)).toBe(false);
    expect(engine.nodes.get(root)?.children).toEqual([second]);
  });

  test("setVars merges into the current vars", () => {
    const engine = new CrTestEngine();
    engine.setVars(JSON.stringify({accent: "red"}));
    engine.setVars(JSON.stringify({gap: "4px"}));

    expect(engine.vars).toEqual({accent: "red", gap: "4px"});
  });

  test("setVars replaces all vars when asked", () => {
    const engine = new CrTestEngine();
    engine.setVars(JSON.stringify({accent: "red"}));
    engine.setVars(JSON.stringify({gap: "8px"}), true);

    expect(engine.vars).toEqual({gap: "8px"});
  });

  test("findByProp names the prop it could not find", () => {
    expect(() => new CrTestEngine().findByProp("testID", "missing")).toThrow("no node has testID=missing");
  });
});

describe("CrTestInput", () => {
  test("passes events to the root's listener as JSON", () => {
    const input = new CrTestInput();
    const seen: [number, string][] = [];
    input.subscribe((handle, json) => void seen.push([handle, json]));
    input.send(7, {type: "click"});

    expect(seen).toEqual([[7, '{"type":"click"}']]);
  });

  test("tells the test when no root listens yet", () => {
    expect(() => new CrTestInput().send(1, {type: "click"})).toThrow(/no root is listening/);
  });
});

describe("installTestHost", () => {
  let uninstall = (): void => {};

  afterEach(() => uninstall());

  test("installs the engine and input as the host globals", () => {
    const host = installTestHost();
    uninstall = host.uninstall;

    expect(globalThis.__cr_engine).toBe(host.engine);
    expect(globalThis.__cr_input).toBe(host.input);
  });

  test("uninstall removes the host globals again", () => {
    installTestHost().uninstall();

    expect(globalThis.__cr_engine).toBeUndefined();
    expect(globalThis.__cr_input).toBeUndefined();
  });

  test("dispatchEvent sends the target's ancestry as the propagation path", () => {
    const host = installTestHost();
    uninstall = host.uninstall;
    const sent: unknown[] = [];
    host.input.subscribe((_handle, json) => void sent.push(JSON.parse(json)));
    const parent = host.engine.createPrimitive("box", "{}");
    const child = host.engine.createPrimitive("box", "{}");
    host.engine.appendChild(parent, child);

    host.dispatchEvent(child, {type: "pointerDown"});

    expect(sent).toEqual([{path: [child, parent], type: "pointerDown"}]);
  });
});
