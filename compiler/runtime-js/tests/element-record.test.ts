import {describe, expect, test} from "bun:test";

import {elementState, elementTag, reactPropsOf} from "../src/reconciler/elements/element-record.js";
import {registerElementBehavior} from "../src/reconciler/elements/registry.js";
import {createElementInstance, createTextInstance, updateElementInstance} from "../src/reconciler/instances.js";
import {TAG_PROP} from "../src/reconciler/style/element-tag.js";

describe("element records live on the instance", () => {
  test("an HTML element carries its tag", () => {
    const node = createElementInstance("div", {className: "a"});

    expect(node.element?.tag).toBe("div");
    expect(elementTag(node)).toBe("div");
  });

  test("an HTML element carries its React props", () => {
    const props = {className: "a"};

    expect(reactPropsOf(createElementInstance("div", props))).toBe(props);
  });

  test("a text instance starts without a record", () => {
    expect(createTextInstance("x").element).toBeNull();
  });

  test("a text instance gets a record when state is asked for", () => {
    const node = createTextInstance("x");
    elementState(node).seen = true;

    expect(node.element?.state).toEqual({seen: true});
  });

  test("an element starts without a state object", () => {
    expect(createElementInstance("div", {}).element?.state).toBeNull();
  });

  test("an element keeps the state object it was given on request", () => {
    const node = createElementInstance("div", {});
    elementState(node).seen = true;

    expect(elementState(node)).toEqual({seen: true});
  });

  test("a behaviour with init state gets a state object at creation", () => {
    registerElementBehavior("cr-test-init", {
      init: (props, state) => {
        state.label = props.label;
      },
    });

    const node = createElementInstance("box", {[TAG_PROP]: "cr-test-init", label: "a"});
    expect(node.element?.state).toEqual({label: "a"});
  });

  test("a behaviour registered after an element was created reaches it and sees state set later", () => {
    const node = createElementInstance("box", {[TAG_PROP]: "cr-test-late", label: "a"});
    registerElementBehavior("cr-test-late", {
      props: (props, state) => ({...props, seen: state.seen === true}),
    });

    updateElementInstance(node, {[TAG_PROP]: "cr-test-late", label: "b"});
    expect(node.rawProps.seen).toBe(false);

    elementState(node).seen = true;
    updateElementInstance(node, {[TAG_PROP]: "cr-test-late", label: "c"});
    expect(node.rawProps.seen).toBe(true);
  });

  test("an updated hook registered after an element was created runs on its next update", () => {
    const node = createElementInstance("box", {[TAG_PROP]: "cr-test-late-update", label: "a"});
    const seen: unknown[] = [];
    registerElementBehavior("cr-test-late-update", {
      updated: (updated, before) => void seen.push([updated.rawProps.label, before.label]),
    });

    updateElementInstance(node, {[TAG_PROP]: "cr-test-late-update", label: "b"});
    expect(seen).toEqual([["b", "a"]]);
  });

  test("hidden hides any element, whatever its behaviours", () => {
    expect(createElementInstance("div", {hidden: true}).rawProps.display).toBe("none");
  });

  test("clearing hidden shows the element again", () => {
    const node = createElementInstance("div", {hidden: true});
    updateElementInstance(node, {hidden: false});

    expect(node.rawProps.display).toBeUndefined();
  });
});
