import {describe, expect, test} from "bun:test";

import {readRingSurface, ringMismatch} from "../src/reconciler/wire/ring-support.js";
import type {CrRingSurface} from "../src/reconciler/wire/types.js";
import {RingEngineMock} from "./support/ring.js";

function surfaceOf(engine: unknown): CrRingSurface {
  const surface = readRingSurface(engine);
  if (surface === null) throw new Error("the engine exposes no ring");

  return surface;
}

describe("ring surface", () => {
  test("accepts a ring whose wire and vocabulary versions match the runtime", () => {
    expect(ringMismatch(surfaceOf(new RingEngineMock()))).toBeNull();
  });

  test("rejects a ring with another wire version", () => {
    const surface = {...surfaceOf(new RingEngineMock()), wireVersion: 99};

    expect(ringMismatch(surface)).toContain("wire version 99");
  });

  test("rejects a ring with another vocabulary version", () => {
    const surface = {...surfaceOf(new RingEngineMock()), vocabVersion: 99};

    expect(ringMismatch(surface)).toContain("vocabulary version 99");
  });

  test("rejects a ring without a flush method", () => {
    const surface = {...surfaceOf(new RingEngineMock()), flush: null};

    expect(ringMismatch(surface)).toContain("no flush()");
  });

  test("finds no surface on an engine without a ring", () => {
    expect(readRingSurface({})).toBeNull();
    expect(readRingSurface(null)).toBeNull();
  });
});
