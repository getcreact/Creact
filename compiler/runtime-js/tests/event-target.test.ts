import {describe, expect, test} from "bun:test";

type CrEventTargetModule = typeof import("../src/reconciler/event-target.js");

async function freshModule(): Promise<CrEventTargetModule> {
  return (await import(`../src/reconciler/event-target.js?fresh=${Math.random()}`)) as CrEventTargetModule;
}

describe("eventTargetFor", () => {
  test("is the handle itself by default", async () => {
    const {eventTargetFor} = await freshModule();
    expect(eventTargetFor(7)).toBe(7);
  });

  test("asks the installed resolver", async () => {
    const {eventTargetFor, setEventTargetResolver} = await freshModule();
    setEventTargetResolver((handle) => ({handle}));
    expect(eventTargetFor(7)).toEqual({handle: 7});
  });
});
