/** @jsxImportSource ../src */
import {describe, expect, test} from "bun:test";
import {act, useState, version as reactVersion} from "react";

import * as ReactDOM from "../src/react-dom/index.js";
import * as ReactDOMServer from "../src/react-dom/server.js";
import {handleOf} from "./support/elements.js";
import {hostNodeAt} from "./support/host-tree-walk.js";
import {engine, installJsonHostPerTest} from "./support/json-host.js";
import {mount} from "./support/render.js";

installJsonHostPerTest();

describe("react-dom APIs", () => {
  test("flushSync commits before it returns", async () => {
    let bump: () => void = () => {};
    function Counter() {
      const [n, setN] = useState(0);
      bump = () => ReactDOM.flushSync(() => setN((v) => v + 1));

      return <text testID="count">{String(n)}</text>;
    }

    const root = await mount(<Counter />);
    const count = handleOf("testID", "count");
    act(() => bump());
    expect(hostNodeAt(count).props.text).toBe("1");
    act(() => root.unmount());
  });

  test("unstable_batchedUpdates returns the callback's value", () => {
    expect(ReactDOM.unstable_batchedUpdates((a: number) => a + 1, 1)).toBe(2);
  });

  test("version matches React's", () => {
    expect(ReactDOM.version).toBe(reactVersion);
  });

  test("the default export carries the same version", () => {
    expect(ReactDOM.default.version).toBe(reactVersion);
  });

  test.each([
    ["preload", () => ReactDOM.preload("/a.css", {as: "style"})],
    ["preloadModule", () => ReactDOM.preloadModule("/a.js")],
    ["preinit", () => ReactDOM.preinit("/a.css", {as: "style"})],
    ["preinitModule", () => ReactDOM.preinitModule("/a.js")],
    ["prefetchDNS", () => ReactDOM.prefetchDNS("https://example.com")],
    ["preconnect", () => ReactDOM.preconnect("https://example.com")],
  ])("the %s resource hint returns nothing and touches no host node", (_, hint) => {
    expect(hint()).toBeUndefined();
    expect(engine.calls).toEqual([]);
  });

  test.each([
    ["findDOMNode", () => ReactDOM.findDOMNode({}), /ref/],
    ["render", () => ReactDOM.render(null), /createRoot/],
    ["hydrate", () => ReactDOM.hydrate(null), /hydrateRoot/],
    ["unmountComponentAtNode", () => ReactDOM.unmountComponentAtNode(), /unmount/],
    ["renderToString", () => ReactDOMServer.renderToString(null), /native/],
  ])("the removed %s API throws an error naming its replacement", (_, call, replacement) => {
    expect(call).toThrow(replacement);
  });

  test("useFormStatus reports no pending form outside an action", async () => {
    let status: unknown = null;
    function Probe() {
      status = ReactDOM.useFormStatus();

      return null;
    }

    const root = await mount(<Probe />);
    expect(status).toMatchObject({pending: false});
    act(() => root.unmount());
  });

  test("useFormState is useActionState", async () => {
    let state: unknown = null;
    function Probe() {
      const [s] = ReactDOM.useFormState(async (prev: number) => prev + 1, 5);
      state = s;

      return null;
    }

    const root = await mount(<Probe />);
    expect(state).toBe(5);
    act(() => root.unmount());
  });

  test("requestFormReset rejects things that are not forms React rendered", () => {
    expect(() => ReactDOM.requestFormReset({})).toThrow(/requestFormReset/);
  });
});
