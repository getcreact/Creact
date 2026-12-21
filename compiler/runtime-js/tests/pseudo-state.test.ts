import {beforeEach, describe, expect, test} from "bun:test";
import {createElement} from "react";

import {box, installStyleTablePage, renderTree} from "./support/style-table-page.js";
import {registeredNodes} from "../src/reconciler/node-registry.js";

const page = installStyleTablePage({
  tab: {borderRadius: 999, paddingX: 12, paddingY: 5},
  "tab:hover": {opacity: 0.75},
  "tab:active": {transform: "scale(0.97, 0.97)"},
  field: {borderColor: "#1b2231", height: 34},
  "field:focus": {borderColor: "#5b8cff"},
  row: {flexDirection: "row"},
  "row:hover": {opacity: 0.86},
});

function handleOfClass(className: string): number {
  const node = [...registeredNodes()].reverse().find((candidate) => candidate.rawProps.className === className);
  if (!node) throw new Error(`no node with class ${className}`);

  return node.hostHandle;
}

function propsSentOnEvent(className: string, type: string): Record<string, unknown>[] {
  page.engine.calls.length = 0;
  page.input.send(handleOfClass(className), {type});

  return page.engine.calls.filter((call) => call.op === "setProps").map((call) => JSON.parse(call.args[1] as string) as Record<string, unknown>);
}

function rootHandle(): number {
  const [setRoot] = page.engine.callsOf("setRoot");
  if (!setRoot) throw new Error("no root was set");

  return setRoot.args[0] as number;
}

function bubble(classNames: readonly string[], type: string): void {
  for (const handle of [...classNames.map(handleOfClass), rootHandle()]) page.input.send(handle, {type});
}

function lastSent(className: string, key: string): unknown {
  return page.engine
    .propsSentTo(handleOfClass(className))
    .filter((props) => key in props)
    .at(-1)?.[key];
}

beforeEach(async () => {
  await renderTree(box({className: "row"}, box({className: "tab"}), createElement("textinput", {className: "field"})));
});

describe("pseudo-state variants", () => {
  test("a tree with variants subscribes to input", () => {
    expect(page.input.subscribed).toBe(true);
  });

  test.each([
    ["tab", "pointerEnter", [{opacity: 0.75}]],
    ["row", "pointerEnter", [{opacity: 0.86}]],
    ["field", "focus", [{borderColor: "#5b8cff"}]],
  ])("the .%s variant applies on %s", (className, type, expected) => {
    expect(propsSentOnEvent(className, type)).toEqual(expected);
  });

  test.each([
    ["tab", "pointerEnter", "pointerLeave", [{opacity: null}]],
    ["row", "pointerEnter", "pointerLeave", [{opacity: null}]],
    ["tab", "pointerDown", "pointerUp", [{transform: null}]],
    ["field", "focus", "blur", [{borderColor: "#1b2231"}]],
  ])("the .%s variant entered on %s clears on %s", (className, enter, leave, expected) => {
    propsSentOnEvent(className, enter);

    expect(propsSentOnEvent(className, leave)).toEqual(expected);
  });

  test("pressing applies the :active variant", () => {
    expect(propsSentOnEvent("tab", "pointerDown")).toContainEqual({transform: "scale(0.97, 0.97)"});
  });
});

describe("a pointer event bubbling to the ancestors", () => {
  test("keeps :active on the pressed node", () => {
    bubble(["tab", "row"], "pointerDown");

    expect(lastSent("tab", "transform")).toBe("scale(0.97, 0.97)");
  });

  test("clears :active on the pressed node when released", () => {
    bubble(["tab", "row"], "pointerDown");
    bubble(["tab", "row"], "pointerUp");

    expect(lastSent("tab", "transform")).toBeNull();
  });

  test("keeps :focus on the pressed node", () => {
    page.input.send(handleOfClass("field"), {type: "focus"});
    bubble(["field", "row"], "pointerDown");

    expect(lastSent("field", "borderColor")).toBe("#5b8cff");
  });
});
