import {afterEach, describe, expect, test} from "bun:test";

import {CrDOMException} from "../src/globals/dom-exception.js";
import {CrNavigator, installNavigator} from "../src/globals/navigator.js";
import {flush, installFakePlatform, uninstallFakePlatform} from "./support/fake-platform.js";
import {rejection, rejectionName} from "./support/rejection.js";

afterEach(() => {
  uninstallFakePlatform();
});

describe("navigator languages", () => {
  test("language and languages come from the host conventions", () => {
    installFakePlatform({conventions: {languages: ["nl-NL", "en-US"], locale: "nl-NL"}});
    const nav = new CrNavigator();

    expect([nav.language, nav.languages]).toEqual(["nl-NL", ["nl-NL", "en-US"]]);
  });

  test("languages is the same frozen array on every read", () => {
    installFakePlatform({conventions: {languages: ["nl-NL", "en-US"]}});
    const nav = new CrNavigator();

    expect(nav.languages).toBe(nav.languages);
    expect(Object.isFrozen(nav.languages)).toBe(true);
  });

  test("languages follow a convention change on the same navigator", () => {
    installFakePlatform({conventions: {languages: ["nl-NL"], locale: "nl-NL"}});
    const nav = new CrNavigator();

    installFakePlatform({conventions: {locale: "de-DE"}});

    expect([nav.language, nav.languages]).toEqual(["de-DE", ["de-DE"]]);
  });

  test("languages default to en-US when the host names none", () => {
    installFakePlatform({conventions: {}});

    expect(new CrNavigator().languages).toEqual(["en-US"]);
  });
});

describe("navigator identity", () => {
  test.each([
    ["windows", "Windows NT 10.0; Win64; x64", "Win32"],
    ["macos", "Macintosh; Intel Mac OS X 10_15_7", "MacIntel"],
    ["linux", "X11; Linux x86_64", "Linux x86_64"],
    ["android", "Linux; Android 14", "Linux armv8l"],
    ["ios", "iPhone; CPU iPhone OS 17_0 like Mac OS X", "iPhone"],
    ["unknown", "Unknown", ""],
  ])("userAgent, appVersion and platform follow the %s host", (platform, token, navPlatform) => {
    installFakePlatform({conventions: {platform}});
    const nav = new CrNavigator();

    expect({userAgent: nav.userAgent, appVersion: nav.appVersion, platform: nav.platform}).toEqual({
      userAgent: `Mozilla/5.0 (${token}) creact/0.1.0`,
      appVersion: `5.0 (${token}) creact/0.1.0`,
      platform: navPlatform,
    });
  });

  test("constant properties report the browser defaults", () => {
    installFakePlatform();
    const nav = new CrNavigator();

    expect({
      onLine: nav.onLine,
      vendor: nav.vendor,
      product: nav.product,
      cookieEnabled: nav.cookieEnabled,
      pdfViewerEnabled: nav.pdfViewerEnabled,
      webdriver: nav.webdriver,
      hardwareConcurrency: nav.hardwareConcurrency,
    }).toEqual({
      onLine: true,
      vendor: "",
      product: "Gecko",
      cookieEnabled: false,
      pdfViewerEnabled: false,
      webdriver: false,
      hardwareConcurrency: 8,
    });
  });

  test("sendBeacon is not offered", () => {
    expect("sendBeacon" in new CrNavigator()).toBe(false);
  });

  test("toString tags it as a Navigator", () => {
    expect(Object.prototype.toString.call(new CrNavigator())).toBe("[object Navigator]");
  });

  test("hardwareConcurrency is 1 without a host", () => {
    expect(new CrNavigator().hardwareConcurrency).toBe(1);
  });
});

describe("navigator maxTouchPoints", () => {
  test("is 0 with a fine pointer only", () => {
    installFakePlatform();

    expect(new CrNavigator().maxTouchPoints).toBe(0);
  });

  test("is 5 with a coarse primary pointer", () => {
    installFakePlatform({viewport: {pointer: "coarse"}});

    expect(new CrNavigator().maxTouchPoints).toBe(5);
  });

  test("is 5 when any available pointer is coarse", () => {
    installFakePlatform({viewport: {pointer: "fine", anyPointer: ["fine", "coarse"]}});

    expect(new CrNavigator().maxTouchPoints).toBe(5);
  });
});

describe("navigator.clipboard", () => {
  test("writeText hands the text to the host", async () => {
    const fake = installFakePlatform();

    await new CrNavigator().clipboard.writeText("hello");

    expect(fake.clipboardText).toBe("hello");
  });

  test("readText reads back what writeText wrote", async () => {
    installFakePlatform();
    const nav = new CrNavigator();
    await nav.clipboard.writeText("hello");

    expect(await nav.clipboard.readText()).toBe("hello");
  });

  test("readText resolves an empty string when the clipboard has no text", async () => {
    installFakePlatform();
    const read = new CrNavigator().clipboard.readText();
    await flush();

    expect(await read).toBe("");
  });

  test.each([
    ["writeText", (nav: CrNavigator) => nav.clipboard.writeText("x")],
    ["readText", (nav: CrNavigator) => nav.clipboard.readText()],
  ])("%s rejects NotAllowedError when the host has no clipboard", async (_name, call) => {
    installFakePlatform({clipboard: false});

    const error = await rejection(call(new CrNavigator()));

    expect(error).toBeInstanceOf(CrDOMException);
    expect(error).toMatchObject({name: "NotAllowedError", message: expect.stringContaining("no clipboard sink")});
  });

  test("writeText rejects NotAllowedError without a host", async () => {
    expect(await rejectionName(new CrNavigator().clipboard.writeText("x"))).toBe("NotAllowedError");
  });

  test("write and read reject NotSupportedError", async () => {
    const nav = new CrNavigator();

    expect([await rejectionName(nav.clipboard.write([])), await rejectionName(nav.clipboard.read())]).toEqual(["NotSupportedError", "NotSupportedError"]);
  });
});

describe("installNavigator", () => {
  test("installs a navigator when none exists", () => {
    const scope: Record<string, unknown> = {};

    installNavigator(scope);

    expect(scope.navigator).toBeInstanceOf(CrNavigator);
  });

  test("keeps an existing navigator", () => {
    const existing = {userAgent: "x"};
    const scope: Record<string, unknown> = {navigator: existing};

    installNavigator(scope);

    expect(scope.navigator).toBe(existing);
  });
});
