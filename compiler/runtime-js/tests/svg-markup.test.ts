import {describe, expect, test} from "bun:test";

import {svgAttributeName} from "../src/reconciler/svg/attributes.js";
import {escapeSvgAttribute, serializeSvg} from "../src/reconciler/svg/serialize.js";
import type {CrVectorNode} from "../src/reconciler/svg/types.js";
import {vectorTree} from "../src/reconciler/svg/vector-tree.js";

function vectorElement(tag: string, props: Record<string, unknown> = {}, ...children: CrVectorNode[]): CrVectorNode {
  const node = vectorTree.createNode(tag, props);
  for (const child of children) {
    child.parent = node;
    node.children.push(child);
  }

  return node;
}

const NS = 'xmlns="http://www.w3.org/2000/svg"';

describe("svg attribute names", () => {
  test.each([
    ["strokeWidth", "stroke-width"],
    ["strokeDashoffset", "stroke-dashoffset"],
    ["fillRule", "fill-rule"],
    ["clipPath", "clip-path"],
    ["stopColor", "stop-color"],
  ])("camelCase presentation prop %s becomes %s", (prop, attribute) => {
    expect(svgAttributeName(prop)).toBe(attribute);
  });

  test.each(["viewBox", "clipPathUnits", "maskUnits", "gradientTransform", "preserveAspectRatio"])("%s, which SVG spells in camelCase, keeps its case", (prop) => {
    expect(svgAttributeName(prop)).toBe(prop);
  });

  test.each([
    ["className", "class"],
    ["xlinkHref", "xlink:href"],
    ["xmlnsXlink", "xmlns:xlink"],
    ["d", "d"],
  ])("React name %s maps to XML name %s", (prop, attribute) => {
    expect(svgAttributeName(prop)).toBe(attribute);
  });
});

describe("svg serialization", () => {
  test("an empty svg carries its namespace and root attributes", () => {
    expect(serializeSvg({viewBox: "0 0 24 24"}, [])).toBe(`<svg ${NS} viewBox="0 0 24 24"></svg>`);
  });

  test("root layout props stay native, presentation attributes go into the markup", () => {
    const markup = serializeSvg(
      {
        viewBox: "0 0 10 10",
        className: "icon",
        style: {width: 20},
        fill: "none",
        stroke: "currentColor",
        strokeWidth: 2,
        width: 24,
        height: "100%",
        opacity: 0.5,
        onClick: () => {},
        children: null,
      },
      [],
    );

    expect(markup).toBe(`<svg ${NS} viewBox="0 0 10 10" fill="none" stroke="currentColor" stroke-width="2" width="24"></svg>`);
  });

  test("an explicit xmlns is not written twice", () => {
    expect(serializeSvg({xmlns: "http://www.w3.org/2000/svg"}, [])).toBe(`<svg ${NS}></svg>`);
  });

  test("shapes are self-closing and their props are written in order", () => {
    const markup = serializeSvg({}, [vectorElement("path", {d: "M0 0L10 10", stroke: "#fff", strokeLinecap: "round"}), vectorElement("circle", {cx: 5, cy: 5, r: 2.5})]);

    expect(markup).toBe(`<svg ${NS}><path d="M0 0L10 10" stroke="#fff" stroke-linecap="round"/><circle cx="5" cy="5" r="2.5"/></svg>`);
  });

  test("inline style becomes presentation attributes and wins over the same prop", () => {
    const markup = serializeSvg({}, [
      vectorElement("path", {
        d: "M0 0",
        strokeDashoffset: 100,
        style: {strokeDashoffset: 42.5, strokeDasharray: "10 20", "--x": 1},
      }),
    ]);

    expect(markup).toBe(`<svg ${NS}><path d="M0 0" stroke-dashoffset="42.5" stroke-dasharray="10 20"/></svg>`);
  });

  test("escapeSvgAttribute escapes quotes, ampersands and angle brackets", () => {
    expect(escapeSvgAttribute(`a"b&c<d>`)).toBe("a&quot;b&amp;c&lt;d&gt;");
  });

  test("attribute values are escaped in the markup", () => {
    const markup = serializeSvg({}, [vectorElement("g", {id: `x" onload="y`})]);

    expect(markup).toBe(`<svg ${NS}><g id="x&quot; onload=&quot;y"/></svg>`);
  });

  test("arrays join with spaces, and null, undefined, NaN and functions are dropped", () => {
    const markup = serializeSvg({}, [
      vectorElement("polyline", {
        points: [0, 0, 10, 5],
        strokeDasharray: [4, 2],
        fill: undefined,
        stroke: null,
        strokeWidth: Number.NaN,
        onPointerDown: () => {},
        ref: () => {},
        key: "k",
      }),
    ]);

    expect(markup).toBe(`<svg ${NS}><polyline points="0 0 10 5" stroke-dasharray="4 2"/></svg>`);
  });

  test("hidden nodes are skipped", () => {
    const hidden = vectorElement("rect", {width: 1});
    hidden.hidden = true;

    expect(serializeSvg({}, [hidden, vectorElement("g")])).toBe(`<svg ${NS}><g/></svg>`);
  });

  test("text only survives inside title, desc and style, and is escaped", () => {
    const title = vectorElement("title", {}, vectorTree.createText("A & <B>"));
    const stray = vectorElement("g", {}, vectorTree.createText("ignored"));
    const collapsed = vectorElement("desc", {children: "about"});

    expect(serializeSvg({}, [title, stray, collapsed])).toBe(`<svg ${NS}><title>A &amp; &lt;B></title><g/><desc>about</desc></svg>`);
  });

  test("nested defs, clip paths and masks serialize as a tree", () => {
    const markup = serializeSvg({viewBox: "0 0 10 10"}, [
      vectorElement(
        "defs",
        {},
        vectorElement("clipPath", {id: "c0", clipPathUnits: "userSpaceOnUse"}, vectorElement("path", {d: "M0 0H5V5Z"})),
        vectorElement("mask", {id: "m", maskUnits: "userSpaceOnUse"}, vectorElement("g", {clipPath: "url(#c0)"}, vectorElement("path", {d: "M0 0H9", stroke: "#fff"}))),
      ),
      vectorElement("g", {mask: "url(#m)"}, vectorElement("path", {d: "M0 0H10V10Z", fill: "currentColor"})),
    ]);

    expect(markup).toBe(
      `<svg ${NS} viewBox="0 0 10 10"><defs>` +
        `<clipPath id="c0" clipPathUnits="userSpaceOnUse"><path d="M0 0H5V5Z"/></clipPath>` +
        `<mask id="m" maskUnits="userSpaceOnUse"><g clip-path="url(#c0)"><path d="M0 0H9" stroke="#fff"/></g></mask>` +
        `</defs><g mask="url(#m)"><path d="M0 0H10V10Z" fill="currentColor"/></g></svg>`,
    );
  });
});
