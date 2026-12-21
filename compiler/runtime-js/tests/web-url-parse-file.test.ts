import {describe, expect, test} from "bun:test";

import {CrURL} from "../src/globals/url.js";
import {crUrlSnapshot, labelledInputs, specUrlSnapshot} from "./support/url-snapshot.js";

const FILE_URLS = [
  "file:///C:/Windows/System32",
  "file:///C|/Windows",
  "file:///c:/a/../../b",
  "file:///C:/..",
  "file://C:/a",
  "file://c|/a",
  "file:C:/a",
  "file:C|a",
  "file:/C:/a",
  "file:\\\\C:\\a",
  "file:///C:",
  "file:///C:/",
  "file:///C",
  "file:///C:a",
  "file:///CC:/a",
  "file:///1:/a",
  "file://localhost/etc/hosts",
  "file://LOCALHOST/etc/hosts",
  "file://localhost./x",
  "file://example.com/share/x",
  "file://EXAMPLE.com/x",
  "file://ü.com/x",
  "file://1.2.3/x",
  "file://1.2.3.4.5/x",
  "file://host:80/x",
  "file://user@host/x",
  "file:///etc/hosts",
  "file:/etc/hosts",
  "file:etc/hosts",
  "file:",
  "file:///",
  "file://",
  "file:///a/%2e%2e/b",
  "file:///a?b#c",
  "file:?q",
  "file:#f",
  "file:\\\\server\\share\\x",
  "file://%41/x",
  "file://a%zz/x",
  "FILE:///X",
];

describe("CrURL parses file URLs like native URL", () => {
  test.each(labelledInputs(FILE_URLS))("%s", (_, input) => {
    expect(crUrlSnapshot(input)).toEqual(specUrlSnapshot(input));
  });
});

describe("CrURL file URLs", () => {
  test("a pipe after a drive letter becomes a colon", () => {
    expect(new CrURL("file:///C|/a").href).toBe("file:///C:/a");
  });

  test("dot segments never climb above the drive letter", () => {
    expect(new CrURL("..", "file:///C:/").href).toBe("file:///C:/");
  });

  test("a localhost host is dropped", () => {
    expect(new CrURL("file://localhost/x").href).toBe("file:///x");
  });

  test("the origin is null", () => {
    expect(new CrURL("file:///C:/a").origin).toBe("null");
  });
});
