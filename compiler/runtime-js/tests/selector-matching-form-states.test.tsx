import {describe, expect, test} from "bun:test";

import {el, installSelectorPage, mountPage, rerenderPage, send, styleOf, loadCss} from "./support/selector-page.js";

installSelectorPage();

describe("prop-driven pseudo-classes", () => {
  test(":disabled matches a disabled button", async () => {
    loadCss(`button:disabled { opacity: 0.4; }`);
    await mountPage(el("button", {id: "off", disabled: true}));

    expect(styleOf("off").opacity).toBe(0.4);
  });

  test(":enabled matches a button without disabled", async () => {
    loadCss(`button:enabled { opacity: 1; }`);
    await mountPage(el("button", {id: "on"}));

    expect(styleOf("on").opacity).toBe(1);
  });

  test(":checked matches a checked checkbox", async () => {
    loadCss(`input:checked { width: 2px; }`);
    await mountPage(el("input", {id: "box", type: "checkbox", checked: true}));

    expect(styleOf("box").width).toBe(2);
  });

  test(":disabled skips elements that are not form controls", async () => {
    loadCss(`.plain:disabled { width: 9px; }`);
    await mountPage(el("div", {id: "div", className: "plain", disabled: true}));

    expect(styleOf("div").width).toBeUndefined();
  });

  test(":placeholder-shown tracks the value", async () => {
    loadCss(`input:placeholder-shown { opacity: 0.5; }`);
    const tree = (value: string) => el("input", {id: "in", placeholder: "Search", value});
    await mountPage(tree(""));
    expect(styleOf("in").opacity).toBe(0.5);

    await rerenderPage(tree("abc"));
    expect(styleOf("in").opacity).toBeUndefined();
  });
});

describe("validity pseudo-classes", () => {
  const css = `
    input:invalid { opacity: 0.5; }
    input:valid { width: 3px; }
    input:user-invalid { height: 4px; }
  `;

  test(":valid matches a valid default value", async () => {
    loadCss(css);
    await mountPage(el("input", {id: "mail", type: "email", defaultValue: "a@b.c"}));

    expect(styleOf("mail").width).toBe(3);
  });

  test("typing an invalid value swaps :valid for :invalid", async () => {
    loadCss(css);
    await mountPage(el("input", {id: "mail", type: "email", defaultValue: "a@b.c"}));

    send("mail", {type: "change", value: "nope"});

    expect(styleOf("mail").opacity).toBe(0.5);
    expect(styleOf("mail").width).toBeUndefined();
  });

  test(":user-invalid waits for the user to leave the field", async () => {
    loadCss(css);
    await mountPage(el("input", {id: "mail", type: "email", defaultValue: "a@b.c"}));
    send("mail", {type: "change", value: "nope"});
    expect(styleOf("mail").height).toBeUndefined();

    send("mail", {type: "blur"});

    expect(styleOf("mail").height).toBe(4);
  });
});

describe("pseudo-elements", () => {
  test("::placeholder lands on the input's placeholder color", async () => {
    loadCss(`input::placeholder { color: #999999; }`);
    await mountPage(el("input", {id: "in"}));

    expect(styleOf("in").placeholderColor).toBe("#999999");
  });

  test("::selection lands on the input's selection color", async () => {
    loadCss(`.f::selection { background-color: #3366ff; }`);
    await mountPage(el("input", {id: "in", className: "f"}));

    expect(styleOf("in").selectionColor).toBe("#3366ff");
  });
});
