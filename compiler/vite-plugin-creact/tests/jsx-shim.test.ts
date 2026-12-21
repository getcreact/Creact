import {describe, expect, test} from "bun:test";
import path from "node:path";

import {rewriteJsxIntrinsics} from "../src/jsx/rewrite";
import {TAG_PROP} from "../src/jsx/tag-map";

const RUNTIME_ELEMENT_TAG_MODULE = path.resolve(import.meta.dir, "../../runtime-js/src/reconciler/style/element-tag.ts");

function rewrite(source: string): string | undefined {
  return rewriteJsxIntrinsics(source, "test.tsx")?.code;
}

const BOX_TAGS = [
  "div",
  "header",
  "footer",
  "main",
  "article",
  "section",
  "nav",
  "aside",
  "figure",
  "figcaption",
  "ul",
  "ol",
  "li",
  "dl",
  "dt",
  "dd",
  "table",
  "thead",
  "tbody",
  "tfoot",
  "tr",
  "th",
  "td",
  "form",
  "fieldset",
  "select",
  "video",
  "audio",
  "iframe",
  "canvas",
];

const TEXT_TAGS = ["span", "p", "h1", "h2", "h3", "h4", "h5", "h6", "option"];

describe("rewriteJsxIntrinsics", () => {
  test.each(BOX_TAGS)("rewrites <%s> to <box>", (tag) => {
    expect(rewrite(`<${tag}>x</${tag}>;`)).toBe(`<box __crTag="${tag}">x</box>;`);
  });

  test.each(TEXT_TAGS)("rewrites <%s> to <text>", (tag) => {
    expect(rewrite(`<${tag}>x</${tag}>;`)).toBe(`<text __crTag="${tag}">x</text>;`);
  });

  test.each(["hr", "br"])("rewrites a self-closing <%s> to <box>", (tag) => {
    expect(rewrite(`<${tag} />;`)).toBe(`<box __crTag="${tag}" />;`);
  });

  test("rewrites <input> to <textinput>", () => {
    expect(rewrite(`<input type="text" value="hi" />;`)).toBe(`<textinput __crTag="input" type="text" value="hi" />;`);
  });

  test("rewrites <textarea> to a multiline <textinput>", () => {
    expect(rewrite(`<textarea value={v} />;`)).toBe(`<textinput multiline={true} __crTag="textarea" value={v} />;`);
  });

  test("keeps an explicit multiline on <textarea>", () => {
    expect(rewrite(`<textarea multiline={false} />;`)).toBe(`<textinput __crTag="textarea" multiline={false} />;`);
  });

  test("rewrites <img src> to <image asset>", () => {
    expect(rewrite(`<img src="link.png" />;`)).toBe(`<image __crTag="img" asset="link.png" />;`);
  });

  test("rewrites <button> to a <box> with the button role and keeps its handlers", () => {
    expect(rewrite(`<button onClick={fn}>go</button>;`)).toBe(`<box role="button" __crTag="button" onClick={fn}>go</box>;`);
  });

  test("keeps an explicit role on <button>", () => {
    expect(rewrite(`<button role="tab">go</button>;`)).toBe(`<box __crTag="button" role="tab">go</box>;`);
  });

  test("rewrites <label> to a <box> with the label role", () => {
    expect(rewrite(`<label>name<input /></label>;`)).toBe(`<box role="label" __crTag="label">name<textinput __crTag="input" /></box>;`);
  });

  test("keeps the attributes of a rewritten element", () => {
    expect(rewrite(`<div className="root" id="r">x</div>;`)).toBe(`<box __crTag="div" className="root" id="r">x</box>;`);
  });

  test("keeps spread attributes after the added props", () => {
    expect(rewrite(`<textarea {...p} />;`)).toBe(`<textinput multiline={true} __crTag="textarea" {...p} />;`);
  });

  test("rewrites elements inside a fragment", () => {
    expect(rewrite(`<><p>a</p><hr /></>;`)).toBe(`<><text __crTag="p">a</text><box __crTag="hr" /></>;`);
  });

  test("rewrites elements returned from a callback", () => {
    expect(rewrite(`<ul>{items.map((item) => <li key={item}>{item}</li>)}</ul>;`)).toBe(`<box __crTag="ul">{items.map((item) => <box __crTag="li" key={item}>{item}</box>)}</box>;`);
  });

  test("leaves capitalised components alone and rewrites their children", () => {
    expect(rewrite(`<MyButton><div>nested</div></MyButton>;`)).toBe(`<MyButton><box __crTag="div">nested</box></MyButton>;`);
  });

  test("returns null for a module without JSX", () => {
    expect(rewriteJsxIntrinsics(`export const x = 1;`, "noop.ts")).toBeNull();
  });

  test("returns null when every element already has a creact name", () => {
    expect(rewriteJsxIntrinsics(`<box><text>hi</text></box>;`, "a.tsx")).toBeNull();
  });

  test("does not treat names inherited from Object.prototype as tags", () => {
    expect(rewriteJsxIntrinsics(`<constructor><toString /></constructor>;`, "a.tsx")).toBeNull();
  });

  test("throws when the source cannot be parsed", () => {
    expect(() => rewriteJsxIntrinsics("<div>{</div>;", "broken.tsx")).toThrow();
  });

  test("adds the tag prop the runtime reads", async () => {
    const runtime = (await import(RUNTIME_ELEMENT_TAG_MODULE)) as {TAG_PROP: string};
    expect(TAG_PROP).toBe(runtime.TAG_PROP);
  });
});
