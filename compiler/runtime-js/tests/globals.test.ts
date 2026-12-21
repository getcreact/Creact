import {afterEach, beforeEach, describe, expect, test} from "bun:test";

import installGlobals from "../src/globals/setup.js";
import type {CrMutableGlobal} from "../src/globals/types.js";

describe("queueMicrotask fallback", () => {
  const boom = new Error("boom");
  let errors: unknown[][];
  let rejections: unknown[];

  const recordRejection = (reason: unknown): void => {
    rejections.push(reason);
  };

  beforeEach(async () => {
    errors = [];
    rejections = [];
    process.on("unhandledRejection", recordRejection);
    const g: CrMutableGlobal = {
      console: {log: () => {}, warn: () => {}, error: (...args: unknown[]) => errors.push(args)},
      setTimeout: () => 0,
      clearTimeout: () => {},
    };
    installGlobals(g);
    g.queueMicrotask?.(() => {
      throw boom;
    });
    await new Promise((resolve) => setTimeout(resolve, 0));
  });

  afterEach(() => {
    process.off("unhandledRejection", recordRejection);
  });

  test("a throwing callback is reported on console.error", () => {
    expect(errors).toContainEqual(expect.arrayContaining([boom]));
  });

  test("a throwing callback does not become a rejected promise", () => {
    expect(rejections).toEqual([]);
  });
});
