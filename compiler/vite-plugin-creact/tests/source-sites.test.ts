import {describe, expect, test} from "bun:test";
import type {Declaration} from "lightningcss";

import {CrSourceLocator} from "../src/cascade/source-locator";
import {declarationProperty, declarationSite, formatSite} from "../src/cascade/source-sites";
import type {CrSourceSite} from "../src/cascade/types";

const FILE = "app.css";

const RULE_START = {line: 0, column: 1};

function decl(property: string): Declaration {
  return {property, value: {}} as unknown as Declaration;
}

function unparsed(property: string): Declaration {
  return {property: "unparsed", value: {propertyId: {property}, value: []}} as Declaration;
}

function custom(name: string): Declaration {
  return {property: "custom", value: {name, value: []}} as unknown as Declaration;
}

function locate(source: string, groups: Declaration[][], rule = RULE_START): CrSourceSite[] {
  const locator = new CrSourceLocator(FILE, source);
  const site = locator.ruleSite(rule);
  locator.registerDeclarations(site, rule, groups, "style");

  return groups.flat().map((declaration) => declarationSite(declaration, FILE));
}

function siteAt(line: number, column: number, property: string, declaration: string, selector = ".a"): CrSourceSite {
  return {file: FILE, line, column, selector, property, declaration};
}

describe("CrSourceLocator", () => {
  test("reports line, column, selector and declaration text", () => {
    expect(locate(".a {\n  color: red;\n}\n", [[decl("color")]])).toEqual([siteAt(2, 3, "color", "color: red")]);
  });

  test("CRLF line endings give the same positions", () => {
    expect(locate(".a {\r\n\r\n  width: 1px;\r\n}", [[decl("width")]])).toEqual([siteAt(3, 3, "width", "width: 1px")]);
  });

  test("a comment with braces and properties before the rule is skipped", () => {
    expect(locate("/* { color: x } */\n.b { color: blue }", [[decl("color")]], {line: 1, column: 1})).toEqual([siteAt(2, 6, "color", "color: blue", ".b")]);
  });

  test("braces and semicolons inside a string value do not end the declaration", () => {
    expect(locate('.a { content: "}"; float: left }', [[decl("content"), decl("float")]])).toEqual([siteAt(1, 6, "content", 'content: "}"'), siteAt(1, 20, "float", "float: left")]);
  });

  test("a semicolon inside an attribute selector string does not end the selector", () => {
    expect(locate('[data-x="a;b"] { color: red }', [[decl("color")]])).toEqual([siteAt(1, 18, "color", "color: red", '[data-x="a;b"]')]);
  });

  test("unquoted url() contents do not end the declaration", () => {
    expect(locate(".a { background: url(a;b}.png); width: 1px }", [[decl("background"), decl("width")]])).toEqual([
      siteAt(1, 6, "background", "background: url(a;b}.png)"),
      siteAt(1, 33, "width", "width: 1px"),
    ]);
  });

  test("nested rule bodies are not searched for the outer declarations", () => {
    expect(locate(".a {\n  &:hover { margin: 0 }\n  margin: 1px;\n}", [[decl("margin")]])).toEqual([siteAt(3, 3, "margin", "margin: 1px")]);
  });

  test("a repeated property hands out each occurrence once across groups", () => {
    expect(locate(".a { color: red; color: blue !important }", [[decl("color")], [decl("color")]])).toEqual([
      siteAt(1, 6, "color", "color: red"),
      siteAt(1, 18, "color", "color: blue !important"),
    ]);
  });

  test("the same property on two lines gets two lines", () => {
    expect(locate(".a {\n  margin: 0;\n  margin: 1px;\n}", [[decl("margin"), decl("margin")]])).toEqual([siteAt(2, 3, "margin", "margin: 0"), siteAt(3, 3, "margin", "margin: 1px")]);
  });

  test("a vendor-prefixed spelling is found for the plain property", () => {
    expect(locate(".a { -webkit-user-select: none }", [[decl("user-select")]])).toEqual([siteAt(1, 6, "user-select", "-webkit-user-select: none")]);
  });

  test("a property inside a comment in the block is skipped", () => {
    expect(locate(".a { /* color: x; */ color: red }", [[decl("color")]])).toEqual([siteAt(1, 22, "color", "color: red")]);
  });

  test("a declaration missing from the source keeps the rule site", () => {
    expect(locate(".a { color: red }", [[decl("gap")]])).toEqual([{file: FILE, line: 1, column: 1, selector: ".a", property: "gap"}]);
  });

  test("declarations after a nested rule are found in their own run", () => {
    const source = ".a {\n  &:hover { width: 1px }\n  width: 3px;\n  .b & { width: 5px }\n}";
    const location = {line: 2, column: 9};
    const locator = new CrSourceLocator(FILE, source);
    const site = locator.nestedDeclarationsSite(location, ".a");
    const width = decl("width");
    locator.registerDeclarations(site, location, [[width]], "nested-declarations");

    expect(site).toEqual({file: FILE, line: 3, column: 3, selector: ".a"});
    expect(declarationSite(width, FILE)).toEqual(siteAt(3, 3, "width", "width: 3px"));
  });

  test("a nested run without that property in it keeps the run site", () => {
    const source = ".a { &:hover { color: red } width: 3px; .b & { color: blue } }";
    const location = {line: 0, column: 35};
    const locator = new CrSourceLocator(FILE, source);
    const site = locator.nestedDeclarationsSite(location, ".a");
    const color = decl("color");
    locator.registerDeclarations(site, location, [[color]], "nested-declarations");

    expect(site).toEqual({file: FILE, line: 1, column: 29, selector: ".a"});
    expect(declarationSite(color, FILE)).toEqual({...site, property: "color"});
  });

  test("without a location every declaration gets the rule site", () => {
    const locator = new CrSourceLocator(FILE, ".a { color: red }");
    const site = {file: FILE, selector: ".a"};
    const color = decl("color");
    locator.registerDeclarations(site, undefined, [[color]], "style");

    expect(declarationSite(color, FILE)).toBe(site);
  });
});

describe("declaration sites and formatting", () => {
  test("an unregistered declaration gives file and property only", () => {
    expect(declarationSite(decl("color"), FILE)).toEqual({file: FILE, property: "color"});
  });

  test.each([
    ["an unparsed", unparsed("color"), "color"],
    ["a custom", custom("--gap"), "--gap"],
    ["a parsed", decl("width"), "width"],
  ])("declarationProperty reads %s declaration", (_kind, declaration, property) => {
    expect(declarationProperty(declaration)).toBe(property);
  });

  test.each([
    [{file: FILE}, FILE],
    [{file: FILE, line: 4, column: 2}, "app.css:4:2"],
    [{file: FILE, line: 4}, "app.css:4:1"],
  ])("formatSite(%o) is %s", (site, formatted) => {
    expect(formatSite(site)).toBe(formatted);
  });
});
