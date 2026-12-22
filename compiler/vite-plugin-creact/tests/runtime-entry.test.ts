import {afterAll, describe, expect, test} from "bun:test";
import path from "node:path";

import {filesBesideEntry, jsxRuntimeBesideEntry, reactDomBesideEntry} from "../src/runtime/entry";
import {REACT_DOM_BUILD, removeRuntimeBuilds, writeRuntimeBuild} from "./support/runtime-build";

afterAll(removeRuntimeBuilds);

describe("reactDomBesideEntry", () => {
  test.each([
    ["react-dom", "index.js"],
    ["react-dom/client", "client.js"],
    ["react-dom/server", "server.js"],
  ])("maps %s to creact's %s", (specifier, file) => {
    const entry = writeRuntimeBuild(REACT_DOM_BUILD);

    expect(reactDomBesideEntry(entry, specifier)).toBe(path.join(path.dirname(entry), "react-dom", file));
  });

  test("does not map a react-dom entry creact does not provide", () => {
    expect(reactDomBesideEntry(writeRuntimeBuild(REACT_DOM_BUILD), "react-dom/test-utils")).toBeNull();
  });

  test("leaves the real package to a runtime build without react-dom", () => {
    expect(reactDomBesideEntry(writeRuntimeBuild([]), "react-dom")).toBeNull();
  });

  test("does not treat names inherited from Object.prototype as specifiers", () => {
    expect(reactDomBesideEntry(writeRuntimeBuild(REACT_DOM_BUILD), "toString")).toBeNull();
  });
});

describe("jsxRuntimeBesideEntry", () => {
  test("maps the jsx runtime to the file beside the entry", () => {
    const entry = writeRuntimeBuild(["jsx-runtime.js"]);

    expect(jsxRuntimeBesideEntry(entry, "@getcreact/creact/jsx-runtime")).toBe(path.join(path.dirname(entry), "jsx-runtime.js"));
  });

  test("does not treat names inherited from Object.prototype as specifiers", () => {
    expect(jsxRuntimeBesideEntry(writeRuntimeBuild(["jsx-runtime.js"]), "constructor")).toBeNull();
  });
});

describe("filesBesideEntry", () => {
  test("lists every specifier whose file exists", () => {
    const entry = writeRuntimeBuild(["jsx-runtime.js", "react-dom/client.js"]);
    const dir = path.dirname(entry);

    expect([...filesBesideEntry(entry)]).toEqual([
      ["@getcreact/creact/jsx-runtime", path.join(dir, "jsx-runtime.js")],
      ["react-dom/client", path.join(dir, "react-dom", "client.js")],
    ]);
  });

  test("lists nothing for a bare runtime build", () => {
    expect(filesBesideEntry(writeRuntimeBuild([])).size).toBe(0);
  });
});
