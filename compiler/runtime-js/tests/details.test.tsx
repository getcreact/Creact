/** @jsxImportSource ../src */
import {describe, expect, test} from "bun:test";
import {act, createElement, useState} from "react";

import {clickHandle, settle} from "./support/dialog.js";
import {handleOf, hostProps} from "./support/elements.js";
import {installJsonHostPerTest} from "./support/json-host.js";
import {mount} from "./support/render.js";

installJsonHostPerTest();

type Toggle = {newState: string};

function Details(props: {open?: boolean; onToggle?: (e: Toggle) => void}) {
  return createElement(
    "details",
    {testID: "details", ...props},
    createElement("summary", {testID: "summary"}, "More"),
    createElement("box", {testID: "body"}, createElement("text", null, "hidden stuff")),
    createElement("summary", {testID: "second"}, "not a summary of it"),
  );
}

function displayOf(testID: string): unknown {
  return hostProps(handleOf("testID", testID)).display;
}

describe("<details> closed", () => {
  test("shows its first summary", async () => {
    const root = await mount(<Details />);

    expect(displayOf("summary")).not.toBe("none");
    act(() => root.unmount());
  });

  test.each(["body", "second"])("hides the %s child", async (testID) => {
    const root = await mount(<Details />);

    expect(displayOf(testID)).toBe("none");
    act(() => root.unmount());
  });

  test("the summary is a focusable button", async () => {
    const root = await mount(<Details />);

    expect(hostProps(handleOf("testID", "summary"))).toMatchObject({tabIndex: 0, role: "button"});
    act(() => root.unmount());
  });

  test("children added while closed are hidden", async () => {
    let addChild: () => void = () => {};
    function App() {
      const [more, setMore] = useState(false);
      addChild = () => setMore(true);

      return createElement("details", null, createElement("summary", null, "s"), more ? createElement("box", {testID: "late"}) : null);
    }
    const root = await mount(<App />);

    await act(async () => addChild());

    expect(displayOf("late")).toBe("none");
    act(() => root.unmount());
  });
});

describe("<summary> clicks", () => {
  test("a click opens the details at once", async () => {
    const root = await mount(<Details />);

    clickHandle(handleOf("testID", "summary"));

    expect(displayOf("body")).not.toBe("none");
    expect(hostProps(handleOf("testID", "details")).open).toBe(true);
    act(() => root.unmount());
  });

  test("toggle fires after each change, with the new state", async () => {
    const toggles: string[] = [];
    const root = await mount(<Details onToggle={(e) => toggles.push(e.newState)} />);

    clickHandle(handleOf("testID", "summary"));
    await settle();
    expect(toggles).toEqual(["open"]);

    clickHandle(handleOf("testID", "summary"));
    await settle();
    expect(toggles).toEqual(["open", "closed"]);
    expect(displayOf("body")).toBe("none");
    act(() => root.unmount());
  });

  test("a prevented summary click does not toggle", async () => {
    const root = await mount(
      createElement("details", null, createElement("summary", {testID: "summary", onClick: (e: {preventDefault(): void}) => e.preventDefault()}), createElement("box", {testID: "body"})),
    );

    clickHandle(handleOf("testID", "summary"));

    expect(displayOf("body")).toBe("none");
    act(() => root.unmount());
  });
});

describe("<details open>", () => {
  let setOpen: (open: boolean) => void = () => {};

  function App({onToggle}: {onToggle: (e: Toggle) => void}) {
    const [open, set] = useState(true);
    setOpen = set;

    return <Details open={open} onToggle={onToggle} />;
  }

  test("the open prop shows the body", async () => {
    const root = await mount(<App onToggle={() => {}} />);

    expect(displayOf("body")).not.toBe("none");
    act(() => root.unmount());
  });

  test("clearing the open prop hides the body and fires toggle", async () => {
    const toggles: string[] = [];
    const root = await mount(<App onToggle={(e) => toggles.push(e.newState)} />);

    await act(async () => setOpen(false));

    expect(displayOf("body")).toBe("none");
    expect(toggles).toEqual(["closed"]);
    act(() => root.unmount());
  });
});
