/** @jsxImportSource ../src */
import {describe, expect, test} from "bun:test";
import {act} from "react";

import type {CrElement} from "../src/dom/element.js";
import {dispatch, nodeById, typeInto} from "./support/elements.js";
import {installJsonHostPerTest} from "./support/json-host.js";
import {mountValidatedForm} from "./support/validated-form.js";

installJsonHostPerTest();

function idsMatching(form: CrElement, selector: string): string[] {
  return form.querySelectorAll(selector).map((element) => element.id);
}

describe(":valid and :invalid", () => {
  const fields = (
    <>
      <input id="a" required />
      <input id="b" defaultValue="ok" />
      <input id="c" disabled required />
    </>
  );

  test("match the failing and passing controls, skipping barred ones", async () => {
    const {root, form} = await mountValidatedForm(fields);

    expect(idsMatching(form, ":invalid")).toEqual(["a"]);
    expect(idsMatching(form, ":valid")).toEqual(["b"]);
    act(() => root.unmount());
  });

  test("follow the value as the user types", async () => {
    const {root, form} = await mountValidatedForm(fields);

    typeInto(nodeById("a"), "x");

    expect(idsMatching(form, ":invalid")).toEqual([]);
    expect(idsMatching(form, ":valid")).toEqual(["a", "b"]);
    act(() => root.unmount());
  });

  test("a controlled value re-render updates the match", async () => {
    const field = (value: string) => <input id="a" value={value} pattern="\d+" onChange={() => {}} />;
    const {root, form} = await mountValidatedForm(field("12"));
    expect(idsMatching(form, ":invalid")).toEqual([]);

    await act(async () => root.render(<form>{field("1a")}</form>));

    expect(idsMatching(form, ":invalid")).toEqual(["a"]);
    act(() => root.unmount());
  });
});

describe(":user-invalid", () => {
  const fields = (
    <>
      <input id="a" type="email" />
      <input id="b" required />
    </>
  );

  test("does not match an edited field before it loses focus", async () => {
    const {root, form} = await mountValidatedForm(fields);

    typeInto(nodeById("a"), "nope");

    expect(idsMatching(form, ":user-invalid")).toEqual([]);
    act(() => root.unmount());
  });

  test("matches an edited invalid field once it is blurred", async () => {
    const {root, form} = await mountValidatedForm(fields);
    const a = nodeById("a");

    typeInto(a, "nope");
    dispatch(a, {type: "blur"});

    expect(idsMatching(form, ":user-invalid")).toEqual(["a"]);
    act(() => root.unmount());
  });

  test("matches every invalid field after a submit attempt", async () => {
    const {root, form} = await mountValidatedForm(fields);

    typeInto(nodeById("a"), "nope");
    act(() => form.requestSubmit());

    expect(idsMatching(form, ":user-invalid")).toEqual(["a", "b"]);
    act(() => root.unmount());
  });

  test("stops matching after a reset", async () => {
    const {root, form} = await mountValidatedForm(fields);

    typeInto(nodeById("a"), "nope");
    act(() => form.requestSubmit());
    act(() => form.reset());

    expect(idsMatching(form, ":user-invalid")).toEqual([]);
    act(() => root.unmount());
  });
});
