import {describe, expect, test} from "bun:test";

import {CrAbortController} from "../src/globals/abort-controller.js";
import {CrAbortSignal, removeAbortAlgorithm} from "../src/globals/abort-signal.js";
import {retainedDependentCount} from "../src/globals/abort-signal.js";
import {ADD_ABORT_ALGORITHM} from "../src/globals/abort-algorithm.js";
import {abortOf} from "./support/abort-events.js";

function countOf(kinds: readonly string[], kind: string): number {
  return kinds.filter((entry) => entry === kind).length;
}

describe("AbortSignal.any", () => {
  test("is not aborted while no source is", () => {
    const any = CrAbortSignal.any([new CrAbortController().signal]);

    expect(any.aborted).toBe(false);
  });

  test("takes the reason of the first source to abort", () => {
    const first = new CrAbortController();
    const second = new CrAbortController();
    const any = CrAbortSignal.any([first.signal, second.signal]);

    second.abort("b-reason");
    first.abort("late");

    expect([any.aborted, any.reason]).toEqual([true, "b-reason"]);
  });

  test("fires after the source's own listeners", () => {
    const source = new CrAbortController();
    const any = CrAbortSignal.any([source.signal]);
    const order: string[] = [];
    source.signal.addEventListener("abort", () => order.push("source"));
    any.addEventListener("abort", () => order.push("any"));

    source.abort();

    expect(order).toEqual(["source", "any"]);
  });

  test("is already aborted when a source is", () => {
    const any = CrAbortSignal.any([new CrAbortController().signal, CrAbortSignal.abort("pre")]);

    expect([any.aborted, any.reason]).toEqual([true, "pre"]);
  });

  test("an empty list never aborts", () => {
    expect(CrAbortSignal.any([]).aborted).toBe(false);
  });

  test("dependent signals are flattened to their sources", () => {
    const source = new CrAbortController();
    const inner = CrAbortSignal.any([source.signal]);
    const outer = CrAbortSignal.any([inner]);

    source.abort("deep");

    expect([inner.reason, outer.reason]).toEqual(["deep", "deep"]);
  });

  test("every dependent is aborted before any dependent's listener runs", () => {
    const source = new CrAbortController();
    const first = CrAbortSignal.any([source.signal]);
    const second = CrAbortSignal.any([source.signal]);
    const seen: unknown[] = [];
    first.addEventListener("abort", () => seen.push(second.aborted, second.reason));

    source.abort("r");

    expect(seen).toEqual([true, "r"]);
  });

  test("takes a timeout signal's TimeoutError", async () => {
    const any = CrAbortSignal.any([new CrAbortController().signal, CrAbortSignal.timeout(5)]);

    await abortOf(any);

    expect(any.reason).toMatchObject({name: "TimeoutError"});
  });

  test("accepts foreign signals", () => {
    const foreign = new AbortController();
    const any = CrAbortSignal.any([foreign.signal as unknown as CrAbortSignal]);

    foreign.abort("native");

    expect(any.reason).toBe("native");
  });

  test("a signal following a foreign-backed result aborts with the foreign signal", () => {
    const foreign = new AbortController();
    const inner = CrAbortSignal.any([foreign.signal as unknown as CrAbortSignal]);
    const outer = CrAbortSignal.any([inner]);

    foreign.abort("native");

    expect([outer.aborted, outer.reason]).toEqual([true, "native"]);
  });
});

describe("AbortSignal.any retention", () => {
  test("results stay alive through a GC while something listens to them", async () => {
    const source = new CrAbortController();
    const fired: string[] = [];
    for (let i = 0; i < 200; i++) {
      CrAbortSignal.any([source.signal]).addEventListener("abort", () => fired.push("listener"));
      CrAbortSignal.any([source.signal]).onabort = () => fired.push("handler");
      CrAbortSignal.any([source.signal])[ADD_ABORT_ALGORITHM](() => fired.push("algorithm"));
    }
    await new Promise((resolve) => setTimeout(resolve, 0));
    Bun.gc(true);

    source.abort();

    expect([countOf(fired, "listener"), countOf(fired, "handler"), countOf(fired, "algorithm")]).toEqual([200, 200, 200]);
  });

  test("a result is retained by its source only while it has a listener or algorithm", () => {
    const source = new CrAbortController();
    const any = CrAbortSignal.any([source.signal]);
    const listener = (): void => {};
    const algorithm = (): void => {};
    expect(retainedDependentCount(source.signal)).toBe(0);

    any.addEventListener("abort", listener);
    any[ADD_ABORT_ALGORITHM](algorithm);
    expect(retainedDependentCount(source.signal)).toBe(1);

    any.removeEventListener("abort", listener);
    expect(retainedDependentCount(source.signal)).toBe(1);

    removeAbortAlgorithm(any, algorithm);
    expect(retainedDependentCount(source.signal)).toBe(0);
  });
});
