import {afterEach, describe, expect, test} from "bun:test";

import {handleOf} from "../src/dom/handle.js";
import {elementFor, nodeOf} from "../src/dom/element.js";
import {emptyRootContainer} from "../src/reconciler/node.js";
import {nodeOfPublicInstance, publicInstanceFor, setPublicInstances} from "../src/reconciler/public-instance.js";

const DOM_INSTANCES = {forNode: elementFor, nodeOf};

afterEach(() => {
  setPublicInstances(DOM_INSTANCES);
});

describe("public instances without the DOM layer", () => {
  test("a node's public instance is its handle", () => {
    setPublicInstances(null);

    expect(publicInstanceFor(emptyRootContainer(7))).toBe(7);
  });

  test("an element does not map back to a node", () => {
    setPublicInstances(null);

    expect(nodeOfPublicInstance(elementFor(emptyRootContainer(7)))).toBeNull();
  });
});

describe("public instances with the DOM layer", () => {
  test("a node's public instance is its element", () => {
    const root = emptyRootContainer(7);

    expect(publicInstanceFor(root)).toBe(elementFor(root));
  });

  test("the element maps back to its node", () => {
    const root = emptyRootContainer(7);

    expect(nodeOfPublicInstance(publicInstanceFor(root))).toBe(root);
  });
});

describe("handleOf", () => {
  test.each([
    ["a number", 12, 12],
    ["an element", elementFor(emptyRootContainer(9)), 9],
    ["a plain object", {}, 0],
    ["null", null, 0],
  ])("reads the handle of %s", (_, value, handle) => {
    expect(handleOf(value)).toBe(handle);
  });
});
