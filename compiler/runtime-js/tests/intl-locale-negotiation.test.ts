import {afterEach, describe, expect, test} from "bun:test";

import {dataChain} from "../src/globals/intl/locale/data-locales.js";
import {defaultLocale} from "../src/globals/intl/locale/host-default.js";
import {parseLocale} from "../src/globals/intl/locale/parse.js";
import {resolveLocale, supportedLocalesOf} from "../src/globals/intl/locale/resolve.js";

const host = globalThis as {__cr_viewport?: unknown};
const savedViewport = host.__cr_viewport;

afterEach(() => {
  host.__cr_viewport = savedViewport;
});

function useHostLocale(conventions: Record<string, unknown>): void {
  host.__cr_viewport = {conventions};
}

describe("resolveLocale data keys", () => {
  test.each([
    ["nl-BE", "nl-BE"],
    ["nl", "nl-NL"],
    ["zh-Hant", "zh-TW"],
    ["zh-Hans-HK", "zh-CN"],
    ["zh-Hant-CN", "zh-TW"],
    ["zh-Hant-HK", "zh-HK"],
    ["zh-Hant-MO", "zh-HK"],
    ["zh-MO", "zh-HK"],
    ["zh-SG", "zh-CN"],
    ["en-SG", "en-GB"],
    ["en-DE", "en-GB"],
    ["en-001", "en-GB"],
    ["en-PH", "en-US"],
    ["en", "en-US"],
    ["pt-AO", "pt-PT"],
    ["pt-MZ", "pt-PT"],
    ["pt-PT", "pt-PT"],
    ["pt", "pt-BR"],
    ["es-AR", "es-419"],
    ["es-GQ", "es-ES"],
  ])("%p uses the data of %p", (tag, dataKey) => {
    expect(resolveLocale(tag).dataKey).toBe(dataKey);
  });

  test("a locale with its own data reports its language", () => {
    expect(resolveLocale("nl-BE").language).toBe("nl");
  });
});

describe("resolveLocale reported locale", () => {
  test.each(["nl-BE", "nl", "es-AR", "zh-Hant"])("the requested tag %p is reported as is", (tag) => {
    expect(resolveLocale(tag).locale).toBe(tag);
  });

  test.each(["nb-NO", "nb", "no", "nn", "no-NO", "nn-NO"])("the Norwegian tag %p is reported as requested while using Bokmal data", (tag) => {
    expect(resolveLocale(tag)).toMatchObject({locale: tag, dataKey: "nb-NO"});
  });

  test("the first locale with data in a list wins", () => {
    expect(resolveLocale(["tlh", "fr-CA"])).toMatchObject({locale: "fr-CA", dataKey: "fr-CA"});
  });

  test("only the relevant extension keys survive", () => {
    const resolved = resolveLocale("en-US-u-hc-h23-ca-gregory-nu-latn", ["nu"]);

    expect(resolved.locale).toBe("en-US-u-nu-latn");
    expect(resolved.unicode).toEqual({nu: "latn"});
  });

  test("extension attributes are dropped", () => {
    expect(resolveLocale("en-u-attr-ca-gregory", ["ca"]).locale).toBe("en-u-ca-gregory");
  });

  test.each(["nl-BE", "no", "zh-Hant-MO", "de-1996-u-co-phonebk-ca-gregory", "tlh"])("the parts of %p match the reported locale", (tag) => {
    const resolved = resolveLocale(tag, ["co"]);

    expect(parseLocale(resolved.locale)).toEqual(resolved.parts);
  });

  test("parts are fresh per call", () => {
    const resolved = resolveLocale("de-u-co-phonebk", ["co"]);
    delete resolved.parts.unicode.co;

    expect(resolved.unicode).toEqual({co: "phonebk"});
    expect(resolveLocale("de-u-co-phonebk", ["co"]).parts.unicode).toEqual({co: "phonebk"});
  });
});

describe("resolveLocale host fallback", () => {
  test("an unsupported list falls back to the host locale", () => {
    useHostLocale({locale: "de-AT", languages: ["de-AT"], timeZone: "Europe/Vienna"});

    expect(resolveLocale(["tlh"])).toMatchObject({locale: "de-AT", dataKey: "de-AT"});
  });

  test("no locales use the host locale", () => {
    useHostLocale({locale: "de-AT", languages: ["de-AT"], timeZone: "Europe/Vienna"});

    expect(resolveLocale(undefined).dataKey).toBe("de-AT");
  });
});

describe("dataChain", () => {
  test("falls back to the parent data", () => {
    expect(dataChain("nl-BE")).toEqual(["nl-BE", "nl-NL"]);
  });

  test("a root data key has no parent", () => {
    expect(dataChain("nl-NL")).toEqual(["nl-NL"]);
  });
});

describe("supportedLocalesOf", () => {
  test("drops locales without data", () => {
    expect(supportedLocalesOf(["nl-BE", "xx", "en-US", "tlh", "es-CO"])).toEqual(["nl-BE", "en-US", "es-CO"]);
  });

  test("keeps canonical tags once", () => {
    expect(supportedLocalesOf(["EN-sg", "tlh", "zh-hant-mo", "en-sg"])).toEqual(["en-SG", "zh-Hant-MO"]);
  });
});

describe("defaultLocale", () => {
  test("is the host locale", () => {
    useHostLocale({locale: "de-AT"});

    expect(defaultLocale()).toBe("de-AT");
  });

  test("an empty host locale falls back to en-US", () => {
    useHostLocale({locale: ""});

    expect(defaultLocale()).toBe("en-US");
  });

  test("accepts '_' in the host value", () => {
    useHostLocale({locale: "en_GB"});

    expect(defaultLocale()).toBe("en-GB");
  });

  test("a host value with '_' resolves with its data", () => {
    useHostLocale({locale: "en_GB"});

    expect(resolveLocale(undefined)).toMatchObject({locale: "en-GB", dataKey: "en-GB"});
  });

  test("an unreadable host value falls back to en-US", () => {
    useHostLocale({locale: "en_US.UTF-8"});

    expect(defaultLocale()).toBe("en-US");
  });
});
