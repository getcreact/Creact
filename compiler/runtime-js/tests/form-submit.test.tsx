/** @jsxImportSource ../src */
import {describe, expect, test} from "bun:test";
import {act} from "react";

import {useFormStatus} from "../src/react-dom/index.js";
import {click, nodeById} from "./support/elements.js";
import {installJsonHostPerTest} from "./support/json-host.js";
import {mount} from "./support/render.js";

installJsonHostPerTest();

async function methodsSeenWhileSubmitting(method: string): Promise<unknown[]> {
  const seen: unknown[] = [];
  let finish = () => {};
  const action = () =>
    new Promise<void>((resolve) => {
      finish = resolve;
    });

  function StatusProbe() {
    const status = useFormStatus() as {pending: boolean; method: string | null};
    if (status.pending) seen.push(status.method);

    return null;
  }

  const root = await mount(
    <form method={method} action={action}>
      <StatusProbe />
      <button id="go">Go</button>
    </form>,
  );

  await act(async () => {
    click(nodeById("go"));
  });
  await act(async () => finish());
  act(() => root.unmount());

  return seen;
}

describe("form action status", () => {
  test("reports the form's method while its action runs", async () => {
    const seen = await methodsSeenWhileSubmitting("POST");

    expect(seen).toContain("post");
    expect(seen).not.toContain("get");
  });

  test("reports get when the form has no valid method", async () => {
    expect(await methodsSeenWhileSubmitting("put")).toContain("get");
  });
});
