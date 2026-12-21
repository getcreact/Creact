/** @jsxImportSource ../src */
import {describe, expect, test} from "bun:test";
import type {ReactNode} from "react";

import {InputVerdict} from "../src/reconciler/event-types.js";
import type {CrFocusEvent, CrPointerEvent} from "../src/reconciler/event-types.js";
import {type CrLooseEvent, mountWithIds, pointer, send} from "./support/dom-event-dispatch.js";
import {installJsonHostPerTest} from "./support/json-host.js";

installJsonHostPerTest();

function PhaseTree({log}: {log: string[]}): ReactNode {
  const record = (name: string) => (e: CrLooseEvent) => log.push(`${name}:${e.type}:${e.eventPhase}`);

  return (
    <box id="outer" onClick={record("outer")} onClickCapture={record("outer-capture")}>
      <box id="inner" onClick={record("inner")} onClickCapture={record("inner-capture")} />
    </box>
  );
}

function BeforeInputField({log, stop}: {log: string[]; stop: (e: CrLooseEvent & {stopImmediatePropagation(): void}) => void}): ReactNode {
  return (
    <box id="outer" onBeforeInput={() => log.push("outer")}>
      <textinput
        id="f"
        onBeforeInput={(e: CrLooseEvent & {stopImmediatePropagation(): void}) => {
          log.push("before");
          stop(e);
        }}
        onTextInput={() => log.push("text")}
      />
    </box>
  );
}

describe("React DOM-style propagation", () => {
  test("capture runs root to target, then bubble target to root, with the matching phases", async () => {
    const log: string[] = [];
    const handle = await mountWithIds(<PhaseTree log={log} />);
    send(handle("inner"), pointer("click", [handle("inner"), handle("outer")]));

    expect(log).toEqual(["outer-capture:click:1", "inner-capture:click:2", "inner:click:2", "outer:click:3"]);
  });

  test("handler events carry their target and currentTarget as elements", async () => {
    const seen: string[] = [];
    const read = (e: CrPointerEvent): void => {
      seen.push(e.target.id, e.currentTarget.id);
    };
    const handle = await mountWithIds(
      <box id="outer" onClick={read}>
        <box id="inner" />
      </box>,
    );
    send(handle("inner"), pointer("click", [handle("inner"), handle("outer")]));

    expect(seen).toEqual(["inner", "outer"]);
  });

  test("event targets are typed as elements and related targets as nullable", () => {
    const unknownMember = (e: CrPointerEvent): unknown => {
      // @ts-expect-error
      return e.target.frobnicate;
    };
    const relatedId = (e: CrFocusEvent): string => {
      // @ts-expect-error
      return e.relatedTarget.id;
    };

    expect([typeof unknownMember, typeof relatedId]).toEqual(["function", "function"]);
  });

  test("stopPropagation in the target's handler reports the event as stopped", async () => {
    const handle = await mountWithIds(
      <box id="outer">
        <box id="inner" onClick={(e: CrLooseEvent) => e.stopPropagation()} />
      </box>,
    );

    expect(send(handle("inner"), pointer("click", [handle("inner"), handle("outer")])) & InputVerdict.Stopped).toBe(InputVerdict.Stopped);
  });

  test("stopPropagation in the target's handler keeps ancestors from hearing it", async () => {
    const log: string[] = [];
    const handle = await mountWithIds(
      <box id="outer" onClick={() => log.push("outer")}>
        <box id="inner" onClick={(e: CrLooseEvent) => e.stopPropagation()} />
      </box>,
    );
    send(handle("inner"), pointer("click", [handle("inner"), handle("outer")]));

    expect(log).toEqual([]);
  });

  test("stopImmediatePropagation skips the node's other handlers as well as its ancestors", async () => {
    const log: string[] = [];
    const handle = await mountWithIds(<BeforeInputField log={log} stop={(e) => e.stopImmediatePropagation()} />);

    expect(send(handle("f"), {type: "textInput", text: "x", path: [handle("f"), handle("outer")]}) & InputVerdict.Stopped).toBe(InputVerdict.Stopped);
    expect(log).toEqual(["before"]);
  });

  test("stopPropagation still lets the node's other handlers run", async () => {
    const log: string[] = [];
    const handle = await mountWithIds(<BeforeInputField log={log} stop={(e) => e.stopPropagation()} />);
    send(handle("f"), {type: "textInput", text: "x", path: [handle("f"), handle("outer")]});

    expect(log).toEqual(["before", "text"]);
  });

  describe("each handler on the path", () => {
    async function pointerDownSeenByEachHandler(): Promise<{seen: Record<string, unknown>[]; inner: number; outer: number}> {
      const seen: Record<string, unknown>[] = [];
      const handle = await mountWithIds(
        <box id="outer" onPointerDown={(e: CrLooseEvent) => seen.push({...e})}>
          <box id="inner" onPointerDown={(e: CrLooseEvent) => seen.push({...e})} />
        </box>,
      );
      send(handle("inner"), pointer("pointerDown", [handle("inner"), handle("outer")]));

      return {seen, inner: handle("inner"), outer: handle("outer")};
    }

    test("sees its own node as currentTarget", async () => {
      const {seen, inner, outer} = await pointerDownSeenByEachHandler();

      expect(seen.map((e) => Number(e.currentTarget))).toEqual([inner, outer]);
    });

    test("sees the original node as target", async () => {
      const {seen, inner} = await pointerDownSeenByEachHandler();

      expect(seen.map((e) => Number(e.target))).toEqual([inner, inner]);
    });

    test("sees its own local box", async () => {
      const {seen} = await pointerDownSeenByEachHandler();

      expect(seen.map((e) => [e.localX, e.tw])).toEqual([
        [0, 100],
        [1, 101],
      ]);
    });
  });

  test("a non-bubbling event runs ancestors' capture handlers only", async () => {
    const log: string[] = [];
    const handle = await mountWithIds(
      <box id="outer" onScroll={() => log.push("outer")} onScrollCapture={() => log.push("outer-capture")}>
        <box id="inner" onScroll={() => log.push("inner")} />
      </box>,
    );
    send(handle("inner"), {type: "scroll", scrollLeft: 0, scrollTop: 40, path: [handle("inner"), handle("outer")]});

    expect(log).toEqual(["outer-capture", "inner"]);
  });

  test("an event without a path reaches its node alone, for engines that walk the tree themselves", async () => {
    const log: string[] = [];
    const handle = await mountWithIds(
      <box id="outer" onClick={() => log.push("outer")}>
        <box id="inner" onClick={() => log.push("inner")} />
      </box>,
    );
    send(handle("inner"), {type: "click", x: 1, y: 1, button: 0});

    expect(log).toEqual(["inner"]);
  });
});
