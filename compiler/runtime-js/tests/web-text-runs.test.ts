import {describe, expect, test} from "bun:test";

import {TEXT_LINE_BREAK} from "../src/reconciler/nested-text.js";
import type {CrWebNode} from "../src/web/engine/types.js";
import {applyTextRuns} from "../src/web/engine/text-runs.js";

interface FakeNode {
  tag: string;
  text?: string;
  textContent?: string;
  className: string;
  children: FakeNode[];
  parentNode: FakeNode | null;
  readonly firstChild: FakeNode | null;
  appendChild(child: FakeNode): FakeNode;
  removeChild(child: FakeNode): FakeNode;
}

function fakeNode(tag: string, text?: string): FakeNode {
  const node: FakeNode = {
    tag,
    text,
    className: "",
    children: [],
    parentNode: null,
    get firstChild() {
      return node.children[0] ?? null;
    },
    appendChild(child) {
      child.parentNode?.removeChild(child);
      node.children.push(child);
      child.parentNode = node;

      return child;
    },
    removeChild(child) {
      node.children.splice(node.children.indexOf(child), 1);
      child.parentNode = null;

      return child;
    },
  };

  return node;
}

const fakeDocument = {
  createElement: (tag: string) => fakeNode(tag),
  createTextNode: (text: string) => fakeNode("#text", text),
};

function webNode(handle: number, props: Record<string, unknown>): CrWebNode {
  return {
    handle,
    type: "text",
    element: fakeNode("div") as never,
    props,
    css: {},
    attrs: {},
    text: null,
    parent: null,
    children: [],
  };
}

function shape(node: FakeNode): unknown {
  return node.tag === "#text" ? node.text : [node.tag, ...node.children.map(shape)];
}

function domOf(node: CrWebNode): FakeNode {
  return node.element as never as FakeNode;
}

function nestedRuns() {
  const span = webNode(2, {});
  const inner = webNode(3, {});
  const owner = webNode(1, {text: `a bc${TEXT_LINE_BREAK}d`, textRuns: "2,-1,2,4,3,0,3,4"});
  const nodes = new Map([
    [2, span],
    [3, inner],
  ]);
  const apply = () => applyTextRuns(owner, fakeDocument as never, (handle) => nodes.get(handle) ?? null);

  return {owner, span, inner, apply};
}

describe("web host text runs", () => {
  test("report that runs were applied", () => {
    expect(nestedRuns().apply()).toBe(true);
  });

  test("build real nested DOM with spans inline and line breaks as <br>", () => {
    const {owner, apply} = nestedRuns();

    apply();

    expect(shape(domOf(owner))).toEqual(["div", "a ", ["div", "b", ["div", "c"]], ["br"], "d"]);
  });

  test("parent each span node to its enclosing run", () => {
    const {owner, span, inner, apply} = nestedRuns();

    apply();

    expect(span.parent).toBe(owner);
    expect(inner.parent).toBe(span);
  });

  test("mark span elements with the cr-span class", () => {
    const {span, apply} = nestedRuns();

    apply();

    expect(domOf(span).className).toContain("cr-span");
  });

  test("plain text afterwards detaches the spans and sets textContent", () => {
    const {owner, span, apply} = nestedRuns();
    apply();

    owner.props = {text: "plain"};

    expect(apply()).toBe(false);
    expect(span.parent).toBe(null);
    expect(domOf(owner).textContent).toBe("plain");
  });
});
