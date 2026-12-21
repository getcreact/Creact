/** @jsxImportSource ../src */
import {describe, expect, test} from "bun:test";
import {act} from "react";

import type {CrAnimationEvent, CrTransitionEvent} from "../src/jsx/types.js";
import {InputVerdict} from "../src/reconciler/event-types.js";
import {send} from "./support/elements.js";
import {engine, installJsonHostPerTest} from "./support/json-host.js";
import {createTestRoot} from "./support/render.js";

installJsonHostPerTest();

describe("transition and animation events reach their handlers", () => {
  test("onTransitionEnd receives a routed transitionend with its fields", async () => {
    const seen: CrTransitionEvent[] = [];
    const root = await createTestRoot();
    await act(async () => {
      root.render(<box onTransitionEnd={(e) => seen.push({...e})} />);
    });

    send(engine.handleFor("box"), {
      type: "transitionend",
      propertyName: "transform",
      elapsedTime: 0.22,
      pseudoElement: "",
    });

    expect(seen).toEqual([
      expect.objectContaining({
        type: "transitionend",
        propertyName: "transform",
        elapsedTime: 0.22,
        pseudoElement: "",
      }),
    ]);
  });

  test("onAnimationEnd receives a routed animationend", async () => {
    const seen: CrAnimationEvent[] = [];
    const root = await createTestRoot();
    await act(async () => {
      root.render(<box onAnimationEnd={(e) => seen.push({...e})} />);
    });

    send(engine.handleFor("box"), {
      type: "animationend",
      animationName: "spin",
      elapsedTime: 1,
      pseudoElement: "",
    });

    expect(seen.map((e) => e.animationName)).toEqual(["spin"]);
  });

  test("each per-node dispatch reaches only that node's handler and reports no stop", async () => {
    const order: string[] = [];
    const root = await createTestRoot();
    await act(async () => {
      root.render(
        <box onTransitionStart={() => order.push("outer")}>
          <textinput
            onTransitionStart={(e) => {
              order.push(`inner:${e.propertyName}`);
            }}
          />
        </box>,
      );
    });
    const inner = engine.handleFor("textinput");
    const outer = engine.handleFor("box");
    const event = {
      type: "transitionstart",
      propertyName: "opacity",
      elapsedTime: 0,
      pseudoElement: "",
    };

    expect(send(inner, event)).toBe(0);
    expect(send(outer, event)).toBe(0);
    expect(order).toEqual(["inner:opacity", "outer"]);
  });

  test("stopPropagation in a motion handler returns the stopped verdict", async () => {
    const root = await createTestRoot();
    await act(async () => {
      root.render(<box onAnimationIteration={(e) => e.stopPropagation()} />);
    });

    expect(
      send(engine.handleFor("box"), {
        type: "animationiteration",
        animationName: "pulse",
        elapsedTime: 2,
        pseudoElement: "",
      }),
    ).toBe(InputVerdict.Stopped);
  });
});
