import {afterEach, describe, expect, spyOn, test} from "bun:test";

import {CrDOMException} from "../src/globals/dom-exception.js";
import {crOpen, installWindowOpen} from "../src/globals/window-open.js";
import {installFakePlatform, uninstallFakePlatform} from "./support/fake-platform.js";
import {thrown} from "./support/thrown.js";

const g = globalThis as {location?: unknown};

afterEach(() => {
  uninstallFakePlatform();
});

describe("window.open", () => {
  test("hands the resolved URL to the host and returns null", () => {
    const fake = installFakePlatform();

    expect(crOpen("https://example.test/a b")).toBeNull();
    expect(fake.opened).toEqual(["https://example.test/a%20b"]);
  });

  test("opens nothing without a URL", () => {
    const fake = installFakePlatform();

    expect(crOpen()).toBeNull();
    expect(fake.opened).toEqual([]);
  });

  test("resolves relative URLs against location.href", () => {
    const fake = installFakePlatform();
    const saved = g.location;
    g.location = {href: "https://app.test/x/"};
    try {
      crOpen("help");
    } finally {
      if (saved === undefined) delete g.location;
      else g.location = saved;
    }

    expect(fake.opened).toEqual(["https://app.test/x/help"]);
  });

  test("an invalid URL throws a SyntaxError DOMException", () => {
    installFakePlatform();

    const error = thrown(() => crOpen("relative-without-base"));

    expect(error).toBeInstanceOf(CrDOMException);
    expect(error.name).toBe("SyntaxError");
  });

  test("warns once when nothing can open the URL", () => {
    const warn = spyOn(console, "warn").mockImplementation(() => {});
    try {
      installFakePlatform({openUrl: false});
      expect(crOpen("https://a.test/")).toBeNull();
      uninstallFakePlatform();
      expect(crOpen("https://b.test/")).toBeNull();
      expect(warn).toHaveBeenCalledTimes(1);
    } finally {
      warn.mockRestore();
    }
  });
});

describe("installWindowOpen", () => {
  test("installs open on a bare global", () => {
    const target: Record<string, unknown> = {};

    installWindowOpen(target);

    expect(target.open).toBe(crOpen);
  });

  test("keeps an open the global already has", () => {
    const existing = (): null => null;
    const target: Record<string, unknown> = {open: existing};

    installWindowOpen(target);

    expect(target.open).toBe(existing);
  });
});
