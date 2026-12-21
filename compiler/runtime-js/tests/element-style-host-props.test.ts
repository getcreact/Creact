import {afterEach, beforeEach, describe, expect, type Mock, spyOn, test} from "bun:test";

import {isEventProp} from "../src/reconciler/event-handlers.js";
import * as contextMatcher from "../src/reconciler/style/context-matcher.js";
import {resetDevWarnings} from "../src/reconciler/style/diagnostics.js";
import {buildPropsForHost} from "../src/reconciler/style/element-style.js";
import installContextMatcher from "../src/reconciler/style/install-context-matcher.js";
import {installStyleGlobalsPerTest, loadStyleTable} from "./support/style-globals.js";

const TITLE = {title: {color: "#f8fafc", fontSize: 28}};

installStyleGlobalsPerTest({styles: TITLE});

describe("buildPropsForHost", () => {
  test("expands className into the host props", () => {
    expect(buildPropsForHost({className: "title"})).toEqual({color: "#f8fafc", fontSize: 28});
  });

  test("inline style overrides className and is not sent as style", () => {
    expect(buildPropsForHost({className: "title", style: {color: "red"}})).toEqual({color: "red", fontSize: 28});
  });

  test("strips children, ref, key and event handlers", () => {
    const props = buildPropsForHost({
      className: "title",
      children: ["hi"],
      ref: () => {},
      key: "k",
      onClick: () => {},
      onPointerDown: () => {},
    });

    expect(props).toEqual({color: "#f8fafc", fontSize: 28});
  });

  test("keeps checked and selected on the JS side, since no host reads them", () => {
    expect(buildPropsForHost({checked: true, selected: true, id: "pick", name: "choice"})).toEqual({id: "pick", name: "choice"});
  });

  test("passes through unknown non-event props", () => {
    expect(buildPropsForHost({asset: "link.png", width: 64})).toEqual({asset: "link.png", width: 64});
  });
});

describe("inline transforms", () => {
  let warned: Mock<typeof console.warn>;

  beforeEach(() => {
    resetDevWarnings();
    warned = spyOn(console, "warn").mockImplementation(() => {});
  });

  afterEach(() => {
    warned.mockRestore();
    resetDevWarnings();
  });

  test.each(["translateX(8px)", "translateX(40px) rotate(15deg) scale(1.2)", "matrix(1, 0, 0, 1, 5, 7)", "skew(15deg)", "skewX(10deg) skewY(5deg)", "rotate(5deg) skew(1deg, 2deg)"])(
    "the 2D transform %s passes through to the host",
    (transform) => {
      expect(buildPropsForHost({style: {transform}}).transform).toBe(transform);
    },
  );

  test.each(["translate3d(1px, 2px, 3px)", "perspective(500px)"])("the 3D transform %s is stripped", (transform) => {
    expect(buildPropsForHost({style: {transform}}).transform).toBeUndefined();
  });

  test("a stripped transform warns that it is ignored", () => {
    buildPropsForHost({style: {transform: "perspective(500px)"}});

    expect(String(warned.mock.calls[0]?.[0])).toContain('style.transform: "perspective(500px)"');
    expect(String(warned.mock.calls[0]?.[0])).toContain("is not supported and is ignored");
  });
});

describe("isEventProp", () => {
  test.each(["onClick", "onPointerDown"])("%s is an event prop", (name) => {
    expect(isEventProp(name)).toBe(true);
  });

  test.each(["only", "on", "Onclick", "color"])("%s is not an event prop", (name) => {
    expect(isEventProp(name)).toBe(false);
  });
});

describe("context matching during resolution", () => {
  let matches: Mock<typeof contextMatcher.matchContext>;

  beforeEach(() => {
    installContextMatcher();
    loadStyleTable({...TITLE, ".dark .card": {width: 1, _target: "card", _when: {up: [{classes: ["dark"]}]}}});
    matches = spyOn(contextMatcher, "matchContext");
  });

  afterEach(() => {
    matches.mockRestore();
  });

  test("is skipped for an element no context rule can target", () => {
    buildPropsForHost({className: "title"});

    expect(matches).not.toHaveBeenCalled();
  });

  test("runs once for an element a context rule targets", () => {
    buildPropsForHost({className: "card"});

    expect(matches).toHaveBeenCalledTimes(1);
  });
});
