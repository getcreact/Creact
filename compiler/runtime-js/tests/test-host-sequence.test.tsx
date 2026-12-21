/** @jsxImportSource ../src */
import {afterEach, describe, expect, test} from "bun:test";
import {act, useState} from "react";

import {createRoot} from "../src/reconciler/root.js";
import {MockBridge} from "../src/bridge/mock-bridge.js";
import {type CrTestHost, installTestHost} from "../src/testing/test-host.js";

function Counter({label}: {label: string}) {
  const [count, setCount] = useState(0);

  return (
    <button testID={label} onClick={() => setCount(count + 1)}>
      {`${label} ${count}`}
    </button>
  );
}

let host: CrTestHost | null = null;

afterEach(() => {
  host?.uninstall();
  host = null;
});

async function clickCounterOnFreshHost(label: string): Promise<string> {
  host = installTestHost();
  const root = createRoot({bridge: new MockBridge()});
  await act(async () => root.render(<Counter label={label} />));

  const button = host.engine.findByProp("testID", label);
  await act(async () => host?.click(button));

  const text = host.engine.text(button);
  act(() => root.unmount());

  return text;
}

describe("installTestHost across tests", () => {
  test("the first host routes a click", async () => {
    expect(await clickCounterOnFreshHost("first")).toBe("first 1");
  });

  test("a second host in the same run routes a click too", async () => {
    expect(await clickCounterOnFreshHost("second")).toBe("second 1");
  });

  test("a host installed after another routes its clicks even without unmounting the old root", async () => {
    const stale = installTestHost();
    const staleRoot = createRoot({bridge: new MockBridge()});
    await act(async () => staleRoot.render(<Counter label="stale" />));
    stale.uninstall();

    expect(await clickCounterOnFreshHost("fresh")).toBe("fresh 1");
  });

  test("uninstall drops the rendered nodes, so findByProp cannot hit a stale copy", async () => {
    host = installTestHost();
    const root = createRoot({bridge: new MockBridge()});
    await act(async () => root.render(<Counter label="gone" />));
    expect(host.engine.findByProp("testID", "gone")).toBeGreaterThan(0);

    host.uninstall();

    expect(() => host?.engine.findByProp("testID", "gone")).toThrow(/no node has testID=gone/);
  });
});
