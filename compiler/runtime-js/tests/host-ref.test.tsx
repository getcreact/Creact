/** @jsxImportSource ../src */
import {afterEach, beforeEach, describe, expect, test} from "bun:test";
import {act, useRef, type ReactNode} from "react";

import {CrElement} from "../src/dom/element.js";
import {handleOf} from "../src/dom/handle.js";
import type {CrNodeHandle} from "../src/reconciler/types.js";
import setFocus from "../src/native-api/focus.js";
import type {CrRoot} from "../src/reconciler/root.js";
import {invalidateStyleCache} from "../src/reconciler/style/invalidation.js";
import {JsonEngineMock} from "./support/json-engine.js";
import {createTestRoot} from "./support/render.js";
import {clearHostGlobals, hostGlobals} from "./support/globals.js";
import {nodeForHandle} from "../src/reconciler/node-registry.js";

class NativeMock {
  focused: number[] = [];

  setFocus = (handle: number): void => {
    this.focused.push(handle);
  };
}

let engine: JsonEngineMock;
let native: NativeMock;

beforeEach(() => {
  engine = new JsonEngineMock();
  native = new NativeMock();
  hostGlobals.__cr_engine = engine;
  hostGlobals.__cr_native = native;
  hostGlobals.__cr_styles = {};
});

afterEach(() => {
  clearHostGlobals("__cr_engine", "__cr_native", "__cr_styles");
});

function freshRoot(): Promise<CrRoot> {
  invalidateStyleCache();

  return createTestRoot();
}

describe("ref on an intrinsic element", () => {
  test("an element object ref feeds setFocus", async () => {
    const root = await freshRoot();
    const seen: unknown[] = [];

    function Form(): ReactNode {
      const field = useRef<CrElement>(null);

      return (
        <box
          onClick={() => {
            seen.push(field.current);
            setFocus(field.current);
          }}
        >
          <textinput ref={field} placeholder="name" />
        </box>
      );
    }

    await act(async () => {
      root.render(<Form />);
    });

    const inputHandle = engine.handleFor("textinput");
    const onClick = nodeForHandle(engine.handleFor("box"))?.handlers?.onClick;
    if (!onClick) throw new Error("the box has no click handler");

    onClick({});

    expect(seen[0]).toBeInstanceOf(CrElement);
    expect(handleOf(seen[0])).toBe(inputHandle);
    expect(native.focused).toEqual([inputHandle]);

    act(() => root.unmount());
  });

  test("a ref typed as an engine handle is rejected at compile time", () => {
    function Field(): ReactNode {
      const handle = useRef<CrNodeHandle>(null);

      // @ts-expect-error
      return <textinput ref={handle} />;
    }

    expect(typeof Field).toBe("function");
  });

  test("a callback ref gets the element on mount and null on unmount", async () => {
    const root = await freshRoot();
    const calls: (CrElement | null)[] = [];

    await act(async () => {
      root.render(<textinput ref={(h) => void calls.push(h)} />);
    });

    const inputHandle = engine.handleFor("textinput");
    expect(calls).toHaveLength(1);
    expect(Number(calls[0])).toBe(inputHandle);

    await act(async () => {
      root.render(null);
    });

    expect(calls[1]).toBeNull();

    act(() => root.unmount());
  });

  test("the ref value is an element object over the engine handle, not the reconciler's instance", async () => {
    const root = await freshRoot();
    let captured: unknown = "unset";

    await act(async () => {
      root.render(
        <box
          ref={(value) => {
            captured = value;
          }}
        />,
      );
    });

    expect(captured).toBeInstanceOf(CrElement);
    expect((captured as CrElement).valueOf()).toBe(engine.handleFor("box"));
    expect((captured as CrElement).tagName).toBe("DIV");

    act(() => root.unmount());
  });
});
