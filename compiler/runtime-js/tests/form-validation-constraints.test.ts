import {describe, expect, test} from "bun:test";
import {act, createElement} from "react";

import type {CrValidityState} from "../src/reconciler/validity-types.js";
import {nodeById, typeInto} from "./support/elements.js";
import {installJsonHostPerTest} from "./support/json-host.js";
import {mountValidatedForm, validityOf} from "./support/validated-form.js";

installJsonHostPerTest();

type CrFieldProps = Readonly<Record<string, unknown>>;

interface CrFieldCheck {
  readonly validity: CrValidityState;
  readonly message: string;
}

async function checkField(field: CrFieldProps, typed?: string): Promise<CrFieldCheck> {
  const {root, control} = await mountValidatedForm(createElement("input", {id: "f", ...field}));
  if (typed !== undefined) typeInto(nodeById("f"), typed);
  const element = control("f");
  const check = {validity: validityOf(element), message: element.validationMessage};
  act(() => root.unmount());

  return check;
}

describe("type and pattern constraints", () => {
  test.each<[string, CrFieldProps, string | undefined, keyof CrValidityState]>([
    ["an email without @", {type: "email", defaultValue: "ada"}, undefined, "typeMismatch"],
    ["a url without a scheme", {type: "url", defaultValue: "example.org"}, undefined, "typeMismatch"],
    ["a url with a space in the host", {type: "url"}, "https://exa mple.org", "typeMismatch"],
    ["one bad address in a multiple email list", {type: "email", multiple: true}, "a@b.c, nope", "typeMismatch"],
    ["a value matching only part of the pattern", {pattern: "[a-z]{3}", defaultValue: "abcd"}, undefined, "patternMismatch"],
  ])("%s is flagged", async (_, field, typed, flag) => {
    const {validity} = await checkField(field, typed);

    expect(validity[flag]).toBe(true);
    expect(validity.valid).toBe(false);
  });

  test.each<[string, CrFieldProps, string | undefined]>([
    ["a well-formed email", {type: "email", defaultValue: "ada"}, "ada@example.org"],
    ["a url with a space in the path", {type: "url"}, "https://example.org/a b"],
    ["a multiple email list of good addresses", {type: "email", multiple: true, defaultValue: "a@b.c, d@e.f"}, undefined],
    ["a value matching the whole pattern", {pattern: "[a-z]{3}"}, "abc"],
    ["any value under a broken pattern", {pattern: "(", defaultValue: "x"}, undefined],
  ])("%s is valid", async (_, field, typed) => {
    expect((await checkField(field, typed)).validity.valid).toBe(true);
  });
});

describe("number constraints", () => {
  const ranged = {type: "number", min: 1, max: 10, step: 0.5, defaultValue: "0"};

  test.each<[string, keyof CrValidityState]>([
    ["0", "rangeUnderflow"],
    ["11", "rangeOverflow"],
    ["2.25", "stepMismatch"],
    ["two", "badInput"],
  ])("%p in a min 1, max 10, step 0.5 field is flagged %s", async (typed, flag) => {
    expect((await checkField(ranged, typed)).validity[flag]).toBe(true);
  });

  test("a value on the step inside the range is valid", async () => {
    expect((await checkField(ranged, "2.5")).validity.valid).toBe(true);
  });

  test("step=any turns the step check off", async () => {
    expect((await checkField({type: "number", step: "any", defaultValue: "0.3"})).validity.valid).toBe(true);
  });

  test("the default step of 1 counts from min", async () => {
    const field = {type: "number", min: 0.5, defaultValue: "1.5"};

    expect((await checkField(field)).validity.valid).toBe(true);
    expect((await checkField(field, "2")).validity.stepMismatch).toBe(true);
  });
});

describe("date and time constraints", () => {
  const year2026 = {type: "date", min: "2026-01-01", max: "2026-12-31", defaultValue: "2025-12-31"};
  const night = {type: "time", min: "22:00", max: "06:00", defaultValue: "12:00"};

  test.each<[string, CrFieldProps, string | undefined, keyof CrValidityState]>([
    ["a date before min", year2026, undefined, "rangeUnderflow"],
    ["a date that does not exist", year2026, "2026-02-30", "badInput"],
    ["a time with seconds under the default step", {type: "time", defaultValue: "10:00"}, "10:00:30", "stepMismatch"],
    ["a midday time outside an overnight range, below min", night, undefined, "rangeUnderflow"],
    ["a midday time outside an overnight range, above max", night, undefined, "rangeOverflow"],
    ["a month after max", {type: "month", max: "2026-06", defaultValue: "2026-07"}, undefined, "rangeOverflow"],
  ])("%s is flagged %s", async (_, field, typed, flag) => {
    expect((await checkField(field, typed)).validity[flag]).toBe(true);
  });

  test.each<[string, CrFieldProps, string]>([
    ["a date inside the range", year2026, "2026-02-28"],
    ["a whole minute time", {type: "time", defaultValue: "10:00"}, "10:01"],
    ["a time inside an overnight range", night, "23:00"],
  ])("%s is valid", async (_, field, typed) => {
    expect((await checkField(field, typed)).validity.valid).toBe(true);
  });
});

describe("length constraints", () => {
  const bounded = {minLength: 3, maxLength: 5, defaultValue: "toolongvalue"};

  test("an unedited default value is not checked against the length limits", async () => {
    expect((await checkField(bounded)).validity.valid).toBe(true);
  });

  test("an edited value shorter than minLength is too short", async () => {
    expect((await checkField(bounded, "ab")).validity.tooShort).toBe(true);
  });

  test("an edited value longer than maxLength is too long", async () => {
    expect((await checkField(bounded, "abcdef")).validity.tooLong).toBe(true);
  });
});

describe("validation messages", () => {
  test.each<[string, CrFieldProps, string | undefined]>([
    ["Please enter an email address.", {type: "email", defaultValue: "ada"}, undefined],
    ["Please match the requested format.", {pattern: "[a-z]{3}", defaultValue: "abcd"}, undefined],
    ["Value must be greater than or equal to 1.", {type: "number", min: 1, defaultValue: "0"}, undefined],
    ["Value must be less than or equal to 10.", {type: "number", max: 10}, "11"],
    ["Please enter a number.", {type: "number"}, "two"],
    ["Please lengthen this text to 3 characters or more (you are currently using 2 characters).", {minLength: 3}, "ab"],
  ])("reads %p", async (message, field, typed) => {
    expect((await checkField(field, typed)).message).toBe(message);
  });
});
