import {describe, expect, test} from "bun:test";

import {CrFormData, type CrFormDataValue, installFormData} from "../src/globals/form-data.js";

function formDataOf(...pairs: [string, string][]): CrFormData {
  const data = new CrFormData();

  for (const [name, value] of pairs) {
    data.append(name, value);
  }

  return data;
}

function sampleFormData(): CrFormData {
  return formDataOf(["a", "1"], ["b", "2"], ["a", "3"]);
}

describe("CrFormData lookups", () => {
  test("append keeps every value for a name", () => {
    expect(sampleFormData().getAll("a")).toEqual(["1", "3"]);
  });

  test("append converts a non-string value to a string", () => {
    const data = new CrFormData();
    data.append("a", 2 as unknown as string);
    expect(data.get("a")).toBe("2");
  });

  test("get returns the first value", () => {
    expect(sampleFormData().get("a")).toBe("1");
  });

  test("has reports a present name", () => {
    expect(sampleFormData().has("b")).toBe(true);
  });

  test("get returns null for a missing name", () => {
    expect(sampleFormData().get("missing")).toBeNull();
  });

  test("getAll returns nothing for a missing name", () => {
    expect(sampleFormData().getAll("missing")).toEqual([]);
  });

  test("delete removes every value for a name", () => {
    const data = sampleFormData();
    data.delete("a");
    expect(data.has("a")).toBe(false);
    expect([...data]).toEqual([["b", "2"]]);
  });

  test("lone surrogates in names and values become U+FFFD", () => {
    const data = new CrFormData();
    data.append("\ud800", "a\udc00b");
    expect([...data]).toEqual([["\ufffd", "a\ufffdb"]]);
  });
});

describe("CrFormData.set", () => {
  test("replaces the first entry in place and drops the rest", () => {
    const data = sampleFormData();
    data.set("a", "4");
    expect([...data]).toEqual([
      ["a", "4"],
      ["b", "2"],
    ]);
  });

  test("appends a missing name", () => {
    const data = formDataOf(["a", "1"]);
    data.set("c", "5");
    expect([...data]).toEqual([
      ["a", "1"],
      ["c", "5"],
    ]);
  });
});

describe("CrFormData iteration", () => {
  const pairs: [string, CrFormDataValue][] = [
    ["a", "1"],
    ["b", "2"],
    ["a", "3"],
  ];

  test("entries keep insertion order", () => {
    expect([...sampleFormData().entries()]).toEqual(pairs);
  });

  test("the default iterator yields the entries", () => {
    expect([...sampleFormData()]).toEqual(pairs);
  });

  test("keys keep insertion order", () => {
    expect([...sampleFormData().keys()]).toEqual(["a", "b", "a"]);
  });

  test("values keep insertion order", () => {
    expect([...sampleFormData().values()]).toEqual(["1", "2", "3"]);
  });

  test("forEach visits every entry in order with the form data as owner", () => {
    const data = sampleFormData();
    const seen: unknown[] = [];
    data.forEach((value, name, owner) => {
      seen.push([name, value, owner]);
    });
    expect(seen).toEqual(pairs.map(([name, value]) => [name, value, data]));
  });

  test("an entry appended during iteration is visited", () => {
    const data = sampleFormData();
    const seen: CrFormDataValue[] = [];

    for (const [name, value] of data) {
      if (name === "b") data.append("late", "4");
      seen.push(value);
    }

    expect(seen).toEqual(["1", "2", "3", "4"]);
  });

  test("iterated pairs are copies", () => {
    const data = sampleFormData();

    for (const pair of data) {
      pair[1] = "changed";
    }

    expect([...data.values()]).toEqual(["1", "2", "3"]);
  });
});

describe("CrFormData construction", () => {
  test("constructing from a form throws a TypeError that explains why", () => {
    expect(() => new CrFormData({})).toThrow(/no DOM form elements/);
  });

  test("constructing with undefined gives an empty form data", () => {
    expect([...new CrFormData(undefined)]).toEqual([]);
  });

  test("reports its DOM class name", () => {
    expect(Object.prototype.toString.call(new CrFormData())).toBe("[object FormData]");
  });
});

describe("installFormData", () => {
  test("fills a missing global", () => {
    const globals: Record<string, unknown> = {};
    installFormData(globals);
    expect(globals.FormData).toBe(CrFormData);
  });

  test("keeps an existing global", () => {
    const existing = class {};
    const globals: Record<string, unknown> = {FormData: existing};
    installFormData(globals);
    expect(globals.FormData).toBe(existing);
  });
});
