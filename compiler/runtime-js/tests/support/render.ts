import {act, type ReactNode} from "react";

import type {CrAnyBridge} from "../../src/bridge/types.js";
import {MockBridge} from "../../src/bridge/mock-bridge.js";
import {type CrRoot, createRoot} from "../../src/reconciler/root.js";
import {clearHostGlobals, hostGlobals} from "./globals.js";

const noop = (): void => {};

class NullEngine {
  private nextHandle = 1;

  createPrimitive = (): number => this.nextHandle++;

  destroyPrimitive = noop;

  setProps = noop;

  appendChild = noop;

  removeChild = noop;

  insertBefore = noop;

  setRoot = noop;
}

export function installNullEngine(): () => void {
  hostGlobals.__cr_engine = new NullEngine();
  hostGlobals.__cr_force_json = true;

  return () => clearHostGlobals("__cr_engine", "__cr_force_json");
}

export async function createTestRoot(bridge?: CrAnyBridge): Promise<CrRoot> {
  return createRoot({bridge: bridge ?? new MockBridge()});
}

export async function rerender(root: CrRoot, element: ReactNode): Promise<void> {
  await act(async () => {
    root.render(element);
  });
}

export async function mount(element: ReactNode, bridge?: CrAnyBridge): Promise<CrRoot> {
  const root = await createTestRoot(bridge);
  await rerender(root, element);

  return root;
}

export async function render(element: ReactNode, bridge?: CrAnyBridge): Promise<() => void> {
  const root = await mount(element, bridge);

  return () => act(() => root.unmount());
}
