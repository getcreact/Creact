import {describe, expect, test} from "bun:test";

import {CrDOMException, installDOMException} from "../src/globals/dom-exception.js";
import {defineConstants, defineHidden, defineReadonly, defineTag, installMissing} from "../src/globals/webidl/define.js";

describe("installMissing", () => {
  test("fills a missing member", () => {
    const fresh = (): number => 1;
    const globals: Record<string, unknown> = {};
    installMissing(globals, {missing: fresh});
    expect(globals.missing).toBe(fresh);
  });

  test("replaces a member that is not a function", () => {
    const fresh = (): number => 1;
    const globals: Record<string, unknown> = {present: "not a function"};
    installMissing(globals, {present: fresh});
    expect(globals.present).toBe(fresh);
  });

  test("keeps a function the host already has", () => {
    const host = (): number => 1;
    const globals: Record<string, unknown> = {thing: host};
    installMissing(globals, {thing: (): number => 2});
    expect(globals.thing).toBe(host);
  });

  test("gives a class its public name, like a browser", () => {
    class CrWidget {}
    installMissing({}, {Widget: CrWidget});
    expect(CrWidget.name).toBe("Widget");
    expect(new CrWidget().constructor.name).toBe("Widget");
  });

  test("gives a function its public name", () => {
    function crFormatLabel(): void {}
    installMissing({}, {formatLabel: crFormatLabel});
    expect(crFormatLabel.name).toBe("formatLabel");
  });

  test("names the class also when the host keeps its own", () => {
    class CrOther {}
    installMissing({Other: class Other {}}, {Other: CrOther});
    expect(CrOther.name).toBe("Other");
  });

  test("installDOMException names the class DOMException", () => {
    installDOMException({});
    expect(CrDOMException.name).toBe(DOMException.name);
    expect(new CrDOMException("m").constructor.name).toBe("DOMException");
  });
});

describe("property definers", () => {
  test("defineHidden makes a writable, configurable, non-enumerable property", () => {
    const target = {};
    defineHidden(target, "secret", 1);
    expect(Object.getOwnPropertyDescriptor(target, "secret")).toEqual({value: 1, writable: true, configurable: true, enumerable: false});
  });

  test("defineReadonly makes enumerable, configurable, read-only properties in order", () => {
    const target = {};
    defineReadonly(target, {a: 1, b: "two"});
    expect(Object.keys(target)).toEqual(["a", "b"]);
    expect(Object.getOwnPropertyDescriptor(target, "b")).toEqual({value: "two", writable: false, configurable: true, enumerable: true});
  });

  test("defineConstants makes enumerable, fixed properties", () => {
    const target = {};
    defineConstants(target, {OPEN: 1});
    expect(Object.getOwnPropertyDescriptor(target, "OPEN")).toEqual({value: 1, writable: false, configurable: false, enumerable: true});
  });

  test("defineTag sets a read-only Symbol.toStringTag", () => {
    const target = {};
    defineTag(target, "Thing");
    expect(Object.prototype.toString.call(target)).toBe("[object Thing]");
    expect(Object.getOwnPropertyDescriptor(target, Symbol.toStringTag)).toEqual({value: "Thing", writable: false, configurable: true, enumerable: false});
  });
});
