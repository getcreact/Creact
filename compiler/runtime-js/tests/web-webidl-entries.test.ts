import {describe, expect, test} from "bun:test";

import {type Entry, entryValues, liveIterator, removeEntries, setEntry} from "../src/globals/webidl/entries.js";

function sampleEntries(): Entry<number>[] {
  return [
    ["a", 1],
    ["b", 2],
    ["a", 3],
    ["c", 4],
    ["a", 5],
  ];
}

function numberOf(entry: Entry<number>): number {
  return entry[1];
}

describe("liveIterator", () => {
  test("sees entries appended during iteration", () => {
    const list: Entry<number>[] = [["a", 1]];
    const seen: number[] = [];

    for (const value of liveIterator(list, numberOf)) {
      seen.push(value);
      if (value < 3) list.push(["a", value + 1]);
    }

    expect(seen).toEqual([1, 2, 3]);
  });

  test("stops early when the list shrinks ahead of it", () => {
    const list = sampleEntries();
    const seen: number[] = [];

    for (const value of liveIterator(list, numberOf)) {
      seen.push(value);
      if (value === 2) list.length = 3;
    }

    expect(seen).toEqual([1, 2, 3]);
  });
});

describe("entryValues", () => {
  test("returns the values for a name in list order", () => {
    expect(entryValues(sampleEntries(), "a")).toEqual([1, 3, 5]);
  });

  test("returns nothing for a missing name", () => {
    expect(entryValues(sampleEntries(), "missing")).toEqual([]);
  });
});

describe("removeEntries", () => {
  test("removes every entry with the name", () => {
    const list = sampleEntries();
    removeEntries(list, "a");
    expect(list).toEqual([
      ["b", 2],
      ["c", 4],
    ]);
  });

  test("removes only the matches after an index", () => {
    const list = sampleEntries();
    removeEntries(list, "a", 0);
    expect(list).toEqual([
      ["a", 1],
      ["b", 2],
      ["c", 4],
    ]);
  });
});

describe("setEntry", () => {
  test("replaces the first match in place and drops later ones", () => {
    const list = sampleEntries();
    setEntry(list, ["a", 9]);
    expect(list).toEqual([
      ["a", 9],
      ["b", 2],
      ["c", 4],
    ]);
  });

  test("appends when the name is absent", () => {
    const list = sampleEntries();
    setEntry(list, ["z", 9]);
    expect(list).toEqual([...sampleEntries(), ["z", 9]]);
  });
});
