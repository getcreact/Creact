/** @jsxImportSource @getcreact/creact */
import {afterEach, beforeEach, describe, expect, test} from "bun:test";
import {act, useState} from "react";

import {createRoot, MockBridge, useBridge, useBridgeEvent} from "@getcreact/creact";
import {type CrTestHost, installTestHost} from "@getcreact/creact/testing";

type Command = {type: "cart/add"; item: string};

type Event = {type: "cart/changed"; count: number};

function Cart() {
  const [count, setCount] = useState(0);
  const bridge = useBridge<Command, Event>();
  useBridgeEvent<Event>((event) => setCount(event.count));

  return (
    <box>
      <text testID="count">{`${count} in cart`}</text>
      <button testID="add" onClick={() => bridge.dispatch({type: "cart/add", item: "milk"})}>
        Add
      </button>
    </box>
  );
}

let host: CrTestHost;

beforeEach(() => {
  host = installTestHost();
});

afterEach(() => {
  host.uninstall();
});

describe("an app tests a component through the public creact/testing entry", () => {
  test("a click dispatches a command and the host's answer re-renders", async () => {
    const commands: Command[] = [];
    let items = 0;
    const bridge = new MockBridge<Command, Event>({
      onCommand: (command, emit) => {
        commands.push(command);
        emit({type: "cart/changed", count: ++items});
      },
    });
    const root = createRoot({bridge});
    await act(async () => root.render(<Cart />));

    expect(host.engine.text(host.engine.findByProp("testID", "count"))).toBe("0 in cart");

    await act(async () => host.click(host.engine.findByProp("testID", "add")));

    expect(commands).toEqual([{type: "cart/add", item: "milk"}]);
    expect(host.engine.text(host.engine.findByProp("testID", "count"))).toBe("1 in cart");
    act(() => root.unmount());
  });
});
