import {afterEach, beforeEach} from "bun:test";
import {act, type ReactNode} from "react";

import {getDocument, getWindow} from "../../src/web/dom.js";
import type {CrRoot} from "../../src/reconciler/root.js";
import type {WebEngine} from "../../src/web/engine/engine.js";
import type {WebInput} from "../../src/web/input/input.js";
import {clearHostGlobals, hostGlobals} from "./globals.js";
import {createTestRoot} from "./render.js";
import {installStubWindow, type StubWindow} from "./stub-window.js";
import resetHostState from "../../src/testing/host-state.js";

export interface CrWebTestHost {
  win: StubWindow;
  engine: WebEngine;
  input: WebInput;
  mount(element: ReactNode): Promise<void>;
}

export function installWebHostPerTest(): () => CrWebTestHost {
  let host: CrWebTestHost | null = null;
  let root: CrRoot | null = null;

  beforeEach(async () => {
    const win = installStubWindow();
    const {WebEngine} = await import("../../src/web/engine/engine.js");
    const {WebInput} = await import("../../src/web/input/input.js");
    const stage = win.doc.createElement("div");
    win.doc.body.appendChild(stage);
    const engine = new WebEngine({document: getDocument(), stage, assetsBase: "/"});
    const input = new WebInput({document: getDocument(), window: getWindow(), engine, stage, getScale: () => 1});
    hostGlobals.__cr_engine = engine;
    hostGlobals.__cr_input = input;
    host = {
      win,
      engine,
      input,
      async mount(element) {
        root = await createTestRoot();
        await act(async () => {
          root!.render(element);
        });
      },
    };
  });

  afterEach(() => {
    if (root) act(() => root!.unmount());

    root = null;
    resetHostState();
    clearHostGlobals("__cr_engine", "__cr_input");
    host?.win.restore();
    host = null;
  });

  return () => host!;
}
