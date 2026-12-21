/** @jsxImportSource ../src */
import {describe, expect, test} from "bun:test";
import {act, Component, type ReactNode, Suspense, use, useEffect, useState} from "react";

import {MockBridge} from "../src/bridge/mock-bridge.js";
import {nodeById} from "./support/elements.js";
import {childCountOf, engine, installJsonHostPerTest, outsideAct} from "./support/json-host.js";
import {createTestRoot} from "./support/render.js";
import {registeredNodeCount} from "../src/reconciler/node-registry.js";

installJsonHostPerTest();

describe("host config lifecycle", () => {
  test("a text element switching from a string to element children takes their text", async () => {
    const root = await createTestRoot();
    let showNested: (v: boolean) => void = () => {};

    function Label(): ReactNode {
      const [nested, setNested] = useState(false);
      showNested = setNested;

      return <text>{nested ? <text>inner</text> : "plain"}</text>;
    }

    await act(async () => {
      root.render(<Label />);
    });
    const outer = engine.handleFor("text");

    await act(async () => {
      showNested(true);
    });

    expect(engine.lastPropsSentTo(outer)).toEqual({
      text: "inner",
      textRuns: expect.stringMatching(/^\d+,-1,0,5$/),
    });
    expect(engine.lastPropsSentTo(outer).textRuns).not.toContain(`${outer},`);

    act(() => root.unmount());
  });

  test("a suspended update hides committed content and reveals it again", async () => {
    const root = await createTestRoot();
    let resolve: () => void = () => {};
    const pending = new Promise<void>((r) => {
      resolve = r;
    });
    let suspend: (v: boolean) => void = () => {};

    function Content(props: {wait: boolean}): ReactNode {
      if (props.wait) use(pending);

      return <box className="content" />;
    }

    function App(): ReactNode {
      const [wait, setWait] = useState(false);
      suspend = setWait;

      return (
        <Suspense fallback={<text>loading</text>}>
          <Content wait={wait} />
        </Suspense>
      );
    }

    await act(async () => {
      root.render(<App />);
    });
    const content = engine.handleFor("box");

    await act(async () => {
      suspend(true);
    });
    expect(engine.propsSentTo(content)).toContainEqual({display: "none"});

    await act(async () => {
      resolve();
      await pending;
    });
    expect(engine.lastPropsSentTo(content)).toEqual({display: null});

    act(() => root.unmount());
  });

  test("keyed reorders keep one child entry per child", async () => {
    const root = await createTestRoot();
    let setOrder: (keys: string[]) => void = () => {};

    function List(): ReactNode {
      const [keys, set] = useState(["a", "b", "c"]);
      setOrder = set;

      return (
        <box id="list">
          {keys.map((k) => (
            <box key={k} id={k} />
          ))}
        </box>
      );
    }

    await act(async () => {
      root.render(<List />);
    });
    const list = nodeById("list").hostHandle;

    await act(async () => {
      setOrder(["c", "a", "b"]);
    });
    await act(async () => {
      setOrder(["b", "c", "a"]);
    });

    expect(childCountOf(list)).toBe(3);

    act(() => root.unmount());
  });

  test("instances from an abandoned render never reach the engine", async () => {
    const root = await createTestRoot();
    const quietError = console.error;
    console.error = () => {};

    class Boundary extends Component<{children: ReactNode}, {failed: boolean}> {
      state = {failed: false};

      static getDerivedStateFromError() {
        return {failed: true};
      }

      render(): ReactNode {
        return this.state.failed ? <box className="fallback" /> : this.props.children;
      }
    }

    function Thrower(): ReactNode {
      throw new Error("render failed");
    }

    try {
      await act(async () => {
        root.render(
          <Boundary>
            <box className="outer">
              <box className="inner" />
            </box>
            <Thrower />
          </Boundary>,
        );
      });
    } finally {
      console.error = quietError;
    }

    expect([...engine.liveHandles()].sort()).toEqual([...engine.attachedHandles()].sort());
    expect(registeredNodeCount()).toBe(1);

    act(() => root.unmount());
  });

  test("unmount runs effect cleanups before the bridge and root are torn down", async () => {
    const bridge = new MockBridge();
    let disposed = false;
    const dispose = bridge.dispose.bind(bridge);
    bridge.dispose = () => {
      disposed = true;
      dispose();
    };
    const root = await createTestRoot(bridge);
    const cleanupSawDisposed: boolean[] = [];

    function Probe(): ReactNode {
      useEffect(
        () => () => {
          cleanupSawDisposed.push(disposed);
        },
        [],
      );

      return <box />;
    }

    await act(async () => {
      root.render(<Probe />);
    });
    const [setRoot] = engine.callsOf("setRoot");
    const rootHandle = setRoot?.args[0];
    const child = engine.handleFor("box");

    await outsideAct(async () => {
      root.unmount();
    });

    expect(cleanupSawDisposed).toEqual([false]);
    const ops = engine.calls.map((c) => `${c.op}:${c.args[0]}:${c.args[1] ?? ""}`);
    const removedAt = ops.indexOf(`removeChild:${rootHandle}:${child}`);
    expect(removedAt).toBeGreaterThanOrEqual(0);
    expect(removedAt).toBeLessThan(ops.indexOf(`destroyPrimitive:${rootHandle}:`));
  });
});
