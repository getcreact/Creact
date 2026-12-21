/** @jsxImportSource ../src */
import {describe, expect, test} from "bun:test";
import {act, Component, type ReactNode, useId} from "react";

import {MockBridge} from "../src/bridge/mock-bridge.js";
import {createRoot as createDomRoot, hydrateRoot} from "../src/react-dom/client.js";
import {handleOf} from "./support/elements.js";
import {parentOf, rootHandle} from "./support/host-tree-walk.js";
import {installJsonHostPerTest} from "./support/json-host.js";

installJsonHostPerTest();

class Boundary extends Component<{children: ReactNode}, {failed: boolean}> {
  override state = {failed: false};

  static getDerivedStateFromError() {
    return {failed: true};
  }

  override render() {
    return this.state.failed ? <box testID="fallback" /> : this.props.children;
  }
}

function Throws(): ReactNode {
  throw new Error("boom");
}

describe("react-dom/client", () => {
  test("createRoot ignores the container and renders into creact's root", async () => {
    const root = createDomRoot({nodeType: 1}, {bridge: new MockBridge()});
    await act(async () => root.render(<box testID="client" />));
    expect(parentOf(handleOf("testID", "client"))).toBe(rootHandle());
    act(() => root.unmount());
  });

  test("createRoot passes identifierPrefix to useId", async () => {
    const ids: string[] = [];
    function Id(): ReactNode {
      ids.push(useId());

      return null;
    }
    const root = createDomRoot(null, {bridge: new MockBridge(), identifierPrefix: "app-"});
    await act(async () => root.render(<Id />));

    expect(ids[0]).toStartWith("_app-");
    act(() => root.unmount());
  });

  test("createRoot passes onCaughtError to React instead of logging the error", async () => {
    const caught: string[] = [];
    const errors: unknown[][] = [];
    const consoleError = console.error;
    console.error = (...args: unknown[]) => void errors.push(args);
    const root = createDomRoot(null, {bridge: new MockBridge(), onCaughtError: (error) => caught.push((error as Error).message)});
    try {
      await act(async () =>
        root.render(
          <Boundary>
            <Throws />
          </Boundary>,
        ),
      );
    } finally {
      console.error = consoleError;
    }

    expect(caught).toEqual(["boom"]);
    expect(errors.filter((args) => String(args[0]).includes("creact: react error"))).toEqual([]);
    expect(handleOf("testID", "fallback")).toBeGreaterThan(0);
    act(() => root.unmount());
  });

  test("hydrateRoot renders the initial children", async () => {
    const roots: ReturnType<typeof hydrateRoot>[] = [];
    await act(async () => {
      roots.push(hydrateRoot(null, <box testID="hydrated" />, {bridge: new MockBridge()}));
    });

    expect(handleOf("testID", "hydrated")).toBeGreaterThan(0);
    act(() => {
      for (const root of roots) root.unmount();
    });
  });
});
