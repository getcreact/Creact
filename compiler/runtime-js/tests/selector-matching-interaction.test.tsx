import {describe, expect, test} from "bun:test";

import {el, installSelectorPage, mountPage, rerenderPage, send, setViewport, styleOf, loadCss} from "./support/selector-page.js";

installSelectorPage();

describe("pointer and focus states", () => {
  test("several pseudo-classes in one compound all have to hold", async () => {
    loadCss(`.a:hover:focus { width: 1px; }`);
    await mountPage(el("div", {id: "a", className: "a"}));

    send("a", {type: "pointerEnter"});
    expect(styleOf("a").width).toBeUndefined();

    send("a", {type: "focus"});
    expect(styleOf("a").width).toBe(1);
  });

  test("a tag rule with a state restyles on hover", async () => {
    loadCss(`button:hover { opacity: 0.5; }`);
    await mountPage(el("button", {id: "b"}));

    send("b", {type: "pointerEnter"});
    expect(styleOf("b").opacity).toBe(0.5);
  });

  test("a pointer focus matches :focus but not :focus-visible", async () => {
    loadCss(`.b:focus-visible { outline-width: 2px; } .b:focus { opacity: 0.9; }`);
    await mountPage(el("button", {id: "b", className: "b"}));

    send("b", {type: "focus", cause: "pointer"});

    expect(styleOf("b").opacity).toBe(0.9);
    expect(styleOf("b").outlineWidth).toBeUndefined();
  });

  test("a keyboard focus matches :focus-visible and blurs the previous button", async () => {
    loadCss(`.b:focus-visible { outline-width: 2px; } .b:focus { opacity: 0.9; }`);
    await mountPage(el("div", {}, el("button", {id: "b", className: "b"}), el("button", {id: "c", className: "b"})));
    send("b", {type: "focus", cause: "pointer"});

    send("c", {type: "focus", cause: "keyboard"});

    expect(styleOf("c").outlineWidth).toBe(2);
    expect(styleOf("b").opacity).toBeUndefined();
  });

  test("without a cause, a pointer modality withholds :focus-visible", async () => {
    loadCss(`button:focus-visible { outline-width: 2px; }`);
    await mountPage(el("button", {id: "b"}));

    send("b", {type: "pointerDown"});
    send("b", {type: "focus"});

    expect(styleOf("b").outlineWidth).toBeUndefined();
  });

  test("without a cause, a keyboard modality grants :focus-visible", async () => {
    loadCss(`button:focus-visible { outline-width: 2px; }`);
    await mountPage(el("div", {}, el("button", {id: "b"}), el("button", {id: "c"})));
    send("b", {type: "pointerDown"});

    send("b", {type: "keyDown", key: "Tab"});
    send("c", {type: "focus"});

    expect(styleOf("c").outlineWidth).toBe(2);
  });

  test("text inputs always show :focus-visible", async () => {
    loadCss(`input:focus-visible { outline-width: 1px; }`);
    await mountPage(el("input", {id: "in"}));

    send("in", {type: "focus", cause: "pointer"});
    expect(styleOf("in").outlineWidth).toBe(1);
  });

  test(":focus-within lights up the ancestors of the focused element until blur", async () => {
    loadCss(`.field:focus-within { border-color: #ff0000; }`);
    await mountPage(el("div", {id: "field", className: "field"}, el("div", {}, el("input", {id: "in"}))));
    expect(JSON.stringify(styleOf("field"))).not.toContain("#ff0000");

    send("in", {type: "focus"});
    expect(JSON.stringify(styleOf("field"))).toContain("#ff0000");

    send("in", {type: "blur"});
    expect(JSON.stringify(styleOf("field"))).not.toContain("#ff0000");
  });

  test(":focus-within clears when the focused element unmounts", async () => {
    loadCss(`.field:focus-within { border-color: #ff0000; }`);
    const field = (withInput: boolean) => el("div", {id: "field", className: "field"}, el("div", {}, withInput ? el("input", {id: "in"}) : null));
    await mountPage(field(true));
    send("in", {type: "focus"});
    expect(JSON.stringify(styleOf("field"))).toContain("#ff0000");

    await rerenderPage(field(false));
    expect(JSON.stringify(styleOf("field"))).not.toContain("#ff0000");
  });
});

describe("system values", () => {
  test("env(safe-area-inset-*) reads the viewport and follows changes", async () => {
    loadCss(`.bar { padding-top: env(safe-area-inset-top, 0px); padding-bottom: calc(8px + env(safe-area-inset-bottom)); }`);
    setViewport({width: 400, height: 800, safeArea: {top: 44, right: 0, bottom: 34, left: 0}});
    await mountPage(el("div", {id: "bar", className: "bar"}));
    expect(styleOf("bar")).toMatchObject({paddingTop: 44, paddingBottom: 42});

    setViewport({width: 800, height: 400, safeArea: {top: 0, right: 0, bottom: 21, left: 0}});
    expect(styleOf("bar")).toMatchObject({paddingTop: 0, paddingBottom: 29});
  });

  test("AccentColor and AccentColorText default to the light scheme pair", async () => {
    loadCss(`.a { color: AccentColor; background-color: AccentColorText; }`);
    await mountPage(el("div", {id: "a", className: "a"}));

    expect(styleOf("a").color).toBe("#0078d4");
    expect(styleOf("a").backgroundColor).toBe("#ffffff");
  });

  test("AccentColor follows the host accent with a contrasting AccentColorText", async () => {
    loadCss(`.a { color: AccentColor; background-color: AccentColorText; }`);
    await mountPage(el("div", {id: "a", className: "a"}));

    setViewport({width: 1280, height: 720, accent: "#ffcc00ff"});

    expect(styleOf("a").color).toBe("#ffcc00ff");
    expect(styleOf("a").backgroundColor).toBe("#000000");
  });
});
