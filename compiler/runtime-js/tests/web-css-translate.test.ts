import {describe, expect, test} from "bun:test";

import {translateProps} from "../src/web/css/translate.js";

function boxCss(props: Record<string, unknown>): Record<string, string> {
  return translateProps("box", props, "/").css;
}

describe("translateProps values", () => {
  test.each([
    ["width", "calc(100% - 17px)", "width"],
    ["paddingX", "calc(5% + 2px)", "padding-left"],
    ["paddingX", "calc(5% + 2px)", "padding-right"],
    ["top", "calc(50% - 1px)", "top"],
    ["gap", "calc(5% + 10px)", "row-gap"],
    ["gap", "calc(5% + 10px)", "column-gap"],
    ["fontSize", "200%", "font-size"],
    ["transform", "translate(-50%, calc(25% + 4px))", "transform"],
  ])("the relative length %s: %p reaches %s unresolved", (prop, value, cssName) => {
    expect(boxCss({[prop]: value})[cssName]).toBe(value);
  });

  test("custom properties keep their exact name", () => {
    const css = boxCss({"--brand-Accent": "#f00", "--cr-gap": "4px"});

    expect(css["--brand-Accent"]).toBe("#f00");
    expect(css["--cr-gap"]).toBe("4px");
  });

  test("creact specific names map to real CSS", () => {
    const css = translateProps("text", {textColor: "#fff", letterSpacing: 2, textTransform: "uppercase"}, "/").css;

    expect(css.color).toBe("#fff");
    expect(css["letter-spacing"]).toBe("2px");
    expect(css["text-transform"]).toBe("uppercase");
  });

  test("the text prop becomes the node text, not CSS", () => {
    const out = translateProps("text", {text: "hi"}, "/");

    expect(out.text).toBe("hi");
    expect(out.css.text).toBeUndefined();
  });

  test("start and end become flex-start and flex-end", () => {
    const css = boxCss({alignItems: "start", justifyContent: "end"});

    expect(css["align-items"]).toBe("flex-start");
    expect(css["justify-content"]).toBe("flex-end");
  });

  test("a gradient background goes to background-image", () => {
    expect(boxCss({background: "linear-gradient(90deg, #000, #fff)"})["background-image"]).toBe("linear-gradient(90deg, #000, #fff)");
  });

  test("a color background goes to background-color", () => {
    expect(boxCss({background: "#123456"})["background-color"]).toBe("#123456");
  });
});

describe("translateProps shorthands", () => {
  test("per-side longhands beat the uniform shorthand regardless of key order", () => {
    const css = boxCss({borderColor: "#38bdf8", borderTopColor: "#ef4444", borderTopWidth: 8, borderWidth: 0});

    expect(css["border-top-width"]).toBe("8px");
    expect(css["border-right-width"]).toBe("0px");
    expect(css["border-top-color"]).toBe("#ef4444");
    expect(css["border-left-color"]).toBe("#38bdf8");
    expect(css["border-width"]).toBeUndefined();
  });

  test("a whole-element shorthand is written before the longhands it seeds", () => {
    const keys = Object.keys(boxCss({borderColor: "#38bdf8", border: "1px solid #000000"}));

    expect(keys).toEqual(Object.keys(boxCss({border: "1px solid #000000", borderColor: "#38bdf8"})));
    expect(keys.indexOf("border")).toBeLessThan(keys.indexOf("border-top-color"));
  });

  test("backgroundColor beats the background shorthand regardless of key order", () => {
    expect(boxCss({backgroundColor: "#0000ff", background: "#ff0000"})["background-color"]).toBe("#0000ff");
    expect(boxCss({background: "#ff0000", backgroundColor: "#0000ff"})["background-color"]).toBe("#0000ff");
  });

  test("the emitted CSS does not depend on the prop insertion order", () => {
    const props: Record<string, unknown> = {
      borderTopColor: "#ef4444",
      inset: 0,
      padding: 4,
      paddingLeft: 9,
      overflow: "hidden",
      border: "1px solid #000000",
      top: 3,
      marginX: 2,
      margin: 1,
    };
    const forward = boxCss(props);
    const reversed = boxCss(Object.fromEntries(Object.entries(props).reverse()));

    expect(Object.keys(reversed)).toEqual(Object.keys(forward));
    expect(reversed).toEqual(forward);
  });

  test("longhands win over their shorthands", () => {
    const css = boxCss({padding: 4, paddingLeft: 9, inset: 0, top: 3, margin: 1, marginX: 2});

    expect(css["padding-left"]).toBe("9px");
    expect(css.top).toBe("3px");
    expect(css["margin-left"]).toBe("2px");
  });

  test("per-corner radius beats the uniform radius", () => {
    const css = boxCss({borderBottomLeftRadius: 0, borderRadius: 6, borderTopLeftRadius: 12});

    expect(css["border-top-left-radius"]).toBe("12px");
    expect(css["border-bottom-left-radius"]).toBe("0px");
    expect(css["border-top-right-radius"]).toBe("6px");
  });

  test("multi token box shorthands stay shorthands", () => {
    const css = boxCss({padding: "6px 10px 8px"});

    expect(css.padding).toBe("6px 10px 8px");
    expect(css["padding-top"]).toBeUndefined();
  });

  test("axis padding expands to longhands", () => {
    const css = boxCss({paddingX: 18, paddingVertical: 10});

    expect([css["padding-left"], css["padding-right"], css["padding-top"], css["padding-bottom"]]).toEqual(["18px", "18px", "10px", "10px"]);
  });
});

describe("translateProps overflow", () => {
  test.each([
    [{overflowY: "hidden", overflow: "scroll", overflowX: "auto"}, "auto", "hidden"],
    [{overflow: "scroll", overflowX: "hidden", overflowY: "auto"}, "hidden", "auto"],
  ])("overflow longhands after the shorthand map like browser CSS: %o", (props, x, y) => {
    const css = boxCss(props);

    expect([css["overflow-x"], css["overflow-y"]]).toEqual([x, y]);
  });

  test("text-overflow: ellipsis leaves an explicit overflow axis alone", () => {
    const css = translateProps("text", {textOverflow: "ellipsis", overflowX: "auto"}, "/").css;

    expect([css["overflow-x"], css["overflow-y"]]).toEqual(["auto", "hidden"]);
  });
});
