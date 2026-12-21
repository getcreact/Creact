/** @jsxImportSource ../src */
import {describe, expect, test} from "bun:test";
import {act, useState} from "react";

import {installWebHostPerTest} from "./support/web-reconciler.js";

const web = installWebHostPerTest();

describe("a textinput with focused on the web host", () => {
  test("runs its onFocus when it mounts", async () => {
    const seen: string[] = [];

    await web().mount(
      <box>
        <textinput focused onFocus={() => seen.push("focus")} />
      </box>,
    );

    expect(seen).toEqual(["focus"]);
  });

  test("takes the web host's focus and the DOM focus when it mounts", async () => {
    await web().mount(
      <box>
        <textinput focused />
      </box>,
    );

    const focused = web().input.focusedNode();
    expect(focused?.type).toBe("textinput");
    expect(web().win.doc.activeElement as unknown).toBe(focused?.element);
  });

  test("runs its onFocus when added to a mounted tree", async () => {
    const seen: string[] = [];
    let show: (on: boolean) => void = () => {};
    function Form() {
      const [on, setOn] = useState(false);
      show = setOn;

      return <box>{on ? <textinput focused onFocus={() => seen.push("focus")} /> : null}</box>;
    }
    await web().mount(<Form />);

    await act(async () => show(true));

    expect(seen).toEqual(["focus"]);
  });
});
