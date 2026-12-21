/** @jsxImportSource ../src */
import {describe, expect, test} from "bun:test";

import {type CrLooseEvent, keyDown, mountWithIds, pointer, send} from "./support/dom-event-dispatch.js";
import {installJsonHostPerTest} from "./support/json-host.js";

installJsonHostPerTest();

describe("mouse compatibility events", () => {
  async function compatibilityEventLog(prevent: boolean): Promise<string[]> {
    const log: string[] = [];
    const handle = await mountWithIds(
      <box
        id="a"
        onPointerDown={(e: CrLooseEvent) => {
          log.push("pointerdown");
          if (prevent) e.preventDefault();
        }}
        onMouseDown={() => log.push("mousedown")}
        onMouseUp={() => log.push("mouseup")}
      />,
    );
    send(handle("a"), pointer("pointerDown", [handle("a")]));
    send(handle("a"), pointer("pointerUp", [handle("a")]));

    return log;
  }

  test("a pointer event fires its mouse compatibility event after it", async () => {
    expect(await compatibilityEventLog(false)).toEqual(["pointerdown", "mousedown", "mouseup"]);
  });

  test("a prevented pointerdown skips its mousedown and the following mouseup", async () => {
    expect(await compatibilityEventLog(true)).toEqual(["pointerdown"]);
  });

  test("onPointerEnter is followed by onMouseEnter on the same node", async () => {
    const log: string[] = [];
    const handle = await mountWithIds(<box id="a" onPointerEnter={() => log.push("pe")} onMouseEnter={() => log.push("me")} />);
    send(handle("a"), {type: "pointerEnter", x: 1, y: 1, localX: 1, localY: 1, tw: 10, th: 10});

    expect(log).toEqual(["pe", "me"]);
  });

  test("disabled elements skip onClick and onMouseDown, like React DOM", async () => {
    const log: string[] = [];
    const handle = await mountWithIds(
      <box id="outer" onClick={() => log.push("outer")}>
        <box id="b" disabled onClick={() => log.push("b")} onMouseDown={() => log.push("md")} />
      </box>,
    );
    send(handle("b"), pointer("pointerDown", [handle("b"), handle("outer")]));
    send(handle("b"), pointer("click", [handle("b"), handle("outer")]));

    expect(log).toEqual(["outer"]);
  });
});

describe("keypress", () => {
  async function keyPressesFor(key: string, mods = 0): Promise<string[]> {
    const log: string[] = [];
    const handle = await mountWithIds(<box id="a" onKeyPress={(e: CrLooseEvent) => log.push(`${e.key}:${e.charCode}`)} />);
    send(handle("a"), keyDown(key, [handle("a")], {code: "", mods}));

    return log;
  }

  test.each([
    ["a", "a:97"],
    ["Enter", "Enter:13"],
  ])("keydown of %s, which types, fires keypress with its char code", async (key, expected) => {
    expect(await keyPressesFor(key)).toEqual([expected]);
  });

  test("keydown of a lone modifier fires no keypress", async () => {
    expect(await keyPressesFor("Shift")).toEqual([]);
  });

  test("keydown with Ctrl held fires no keypress", async () => {
    expect(await keyPressesFor("c", 2)).toEqual([]);
  });
});

describe("text field input events", () => {
  async function textFieldLog(event: Record<string, unknown>): Promise<string[]> {
    const log: string[] = [];
    const handle = await mountWithIds(
      <textinput
        id="f"
        onInput={(e: CrLooseEvent) => log.push(`input:${e.value}`)}
        onChange={(e: CrLooseEvent) => log.push(`change:${e.value}`)}
        onBeforeInput={(e: CrLooseEvent) => log.push(`before:${e.data}`)}
        onTextInput={(e: CrLooseEvent) => log.push(`text:${e.text}`)}
      />,
    );
    send(handle("f"), {...event, path: [handle("f")]});

    return log;
  }

  test("textInput fires onBeforeInput, then onTextInput", async () => {
    expect(await textFieldLog({type: "textInput", text: "x"})).toEqual(["before:x", "text:x"]);
  });

  test("a change fires onInput, then onChange", async () => {
    expect(await textFieldLog({type: "change", value: "x", selectionStart: 1, selectionEnd: 1})).toEqual(["input:x", "change:x"]);
  });

  test("paste carries clipboardData", async () => {
    let pasted = "";
    const handle = await mountWithIds(
      <textinput
        id="f"
        onPaste={(e: CrLooseEvent) => {
          pasted = (e.clipboardData as {getData(type: string): string}).getData("text/plain");
        }}
      />,
    );
    send(handle("f"), {type: "paste", text: "hello", path: [handle("f")]});

    expect(pasted).toBe("hello");
  });
});

describe("pointer movement", () => {
  test("movementX/Y follow the last position of the same pointer", async () => {
    const moves: number[][] = [];
    const handle = await mountWithIds(<box id="a" onPointerMove={(e: CrLooseEvent) => moves.push([e.movementX as number, e.movementY as number])} />);
    send(handle("a"), pointer("pointerMove", [handle("a")], {x: 10, y: 10}));
    send(handle("a"), pointer("pointerMove", [handle("a")], {x: 13, y: 6}));

    expect(moves.at(-1)).toEqual([3, -4]);
  });
});
