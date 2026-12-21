/** @jsxImportSource ../src */
import {describe, expect, test} from "bun:test";
import {act, useState} from "react";

import {createPortal} from "../src/react-dom/index.js";
import {handleOf} from "./support/elements.js";
import {bubbleFrom} from "./support/host-tree-walk.js";
import {installJsonHostPerTest} from "./support/json-host.js";
import {mount} from "./support/render.js";

installJsonHostPerTest();

describe("events in portal content", () => {
  test("events bubble from portal content to React ancestors, not to the host container", async () => {
    const seen: string[] = [];
    function App() {
      const [target, setTarget] = useState<unknown>(null);

      return (
        <box testID="outer" onClick={() => seen.push("outer")}>
          <box testID="target" ref={setTarget} onClick={() => seen.push("target")} />
          <box testID="owner" onClick={() => seen.push("owner")}>
            {target
              ? createPortal(
                  <box testID="item" onClick={() => seen.push("item")}>
                    <text testID="label">hi</text>
                  </box>,
                  target,
                )
              : null}
          </box>
        </box>
      );
    }

    const root = await mount(<App />);
    bubbleFrom(handleOf("testID", "item"), "click");
    expect(seen).toEqual(["item", "owner", "outer"]);
    act(() => root.unmount());
  });

  test("events from top-layer portal content reach the portal's React ancestors", async () => {
    const seen: string[] = [];
    function App() {
      return (
        <box testID="owner" onPointerDown={() => seen.push("owner")}>
          {createPortal(<box testID="popup" onPointerDown={() => seen.push("popup")} />)}
        </box>
      );
    }

    const root = await mount(<App />);

    bubbleFrom(handleOf("testID", "popup"), "pointerDown");
    expect(seen).toEqual(["popup", "owner"]);
    act(() => root.unmount());
  });

  test("stopPropagation inside the portal stops the React bubble", async () => {
    const seen: string[] = [];
    function App() {
      return (
        <box onClick={() => seen.push("owner")}>
          {createPortal(
            <box
              testID="popup"
              onClick={(e) => {
                seen.push("popup");
                e.stopPropagation();
              }}
            />,
          )}
        </box>
      );
    }

    const root = await mount(<App />);

    bubbleFrom(handleOf("testID", "popup"), "click");
    expect(seen).toEqual(["popup"]);
    act(() => root.unmount());
  });
});
