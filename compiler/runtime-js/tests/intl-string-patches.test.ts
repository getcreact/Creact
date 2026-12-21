import {describe, expect, test} from "bun:test";

import {localeLowerCase, localeUpperCase, patchStringLocaleMethods} from "../src/globals/intl/string-patches.js";

type CrStringMethod = (this: unknown, ...args: unknown[]) => unknown;

function patchedPrototype(): object {
  const proto = {};
  patchStringLocaleMethods(proto);

  return proto;
}

function patchedMethod(name: "localeCompare" | "toLocaleUpperCase" | "toLocaleLowerCase"): CrStringMethod {
  const method: unknown = Reflect.get(patchedPrototype(), name);
  if (typeof method !== "function") throw new Error(`${name} was not patched`);

  return method as CrStringMethod;
}

describe("patched localeCompare", () => {
  const localeCompare = patchedMethod("localeCompare");

  test.each([
    ["a", "b", [], -1],
    ["ä", "z", ["sv"], 1],
    ["ä", "z", ["de"], -1],
    ["a", "A", ["en", {sensitivity: "base"}], 0],
    ["2", "10", [undefined, {numeric: true}], -1],
  ] as const)("compares %p with %p under %o like the collator", (receiver, other, rest, expected) => {
    expect(localeCompare.call(receiver, other, ...rest)).toBe(expected);
  });

  test("has length 1", () => {
    expect(localeCompare.length).toBe(1);
  });

  test("rejects a null receiver", () => {
    expect(() => localeCompare.call(null, "a")).toThrow(TypeError);
  });
});

describe("patchStringLocaleMethods", () => {
  test("adds the methods as non-enumerable properties", () => {
    const proto = patchedPrototype();

    expect(Object.keys(proto)).toEqual([]);
    expect(Object.getOwnPropertyNames(proto).sort()).toEqual(["localeCompare", "toLocaleLowerCase", "toLocaleUpperCase"]);
  });

  test("leaves String.prototype alone when given another prototype", () => {
    expect(String.prototype.localeCompare).not.toBe(patchedMethod("localeCompare") as never);
  });
});

describe("patched toLocaleUpperCase and toLocaleLowerCase", () => {
  const toLocaleUpperCase = patchedMethod("toLocaleUpperCase");
  const toLocaleLowerCase = patchedMethod("toLocaleLowerCase");

  test.each([
    ["istanbul", "tr", "İSTANBUL"],
    ["istanbul", ["az-AZ"], "İSTANBUL"],
    ["istanbul", "en", "ISTANBUL"],
  ] as const)("upper cases %p for locales %p", (input, locales, expected) => {
    expect(toLocaleUpperCase.call(input, locales)).toBe(expected);
  });

  test.each([
    ["DIŞ İZMİR", "tr-TR", "dış izmir"],
    ["İ", "tr", "i"],
    ["DIŞ", "nl", "diş"],
  ])("lower cases %p for locale %p", (input, locale, expected) => {
    expect(toLocaleLowerCase.call(input, locale)).toBe(expected);
  });

  test("toLocaleUpperCase has length 0", () => {
    expect(toLocaleUpperCase.length).toBe(0);
  });

  test("toLocaleUpperCase rejects an undefined receiver", () => {
    expect(() => toLocaleUpperCase.call(undefined)).toThrow(TypeError);
  });
});

describe("special casing matches Node 24", () => {
  const CASES: [string, string, string, string][] = [
    ["tr", "Istanbul", "ISTANBUL", "ıstanbul"],
    ["tr", "İZMİR", "İZMİR", "izmir"],
    ["tr", "ılık", "ILIK", "ılık"],
    ["tr", "Iİıi", "IİIİ", "ıiıi"],
    ["tr", "I\u0307", "I\u0307", "i"],
    ["tr", "DIŞ", "DIŞ", "dış"],
    ["tr", "iii", "İİİ", "iii"],
    ["tr", "ÌÍĨ", "ÌÍĨ", "ìíĩ"],
    ["tr", "I\u0301", "I\u0301", "ı\u0301"],
    ["tr", "J\u0303", "J\u0303", "j\u0303"],
    ["tr", "Į\u0300", "Į\u0300", "į\u0300"],
    ["tr", "i\u0307\u0301", "İ\u0307\u0301", "i\u0307\u0301"],
    ["tr", "j\u0307", "J\u0307", "j\u0307"],
    ["tr", "į\u0307", "Į\u0307", "į\u0307"],
    ["tr", "ǅ", "Ǆ", "ǆ"],
    ["tr", "ß", "SS", "ß"],
    ["tr", "ΣΑΣ", "ΣΑΣ", "σας"],
    ["tr", "ﬁ", "FI", "ﬁ"],
    ["tr", "Ǆ", "Ǆ", "ǆ"],
    ["az", "Istanbul", "ISTANBUL", "ıstanbul"],
    ["az", "İZMİR", "İZMİR", "izmir"],
    ["az", "ılık", "ILIK", "ılık"],
    ["az", "Iİıi", "IİIİ", "ıiıi"],
    ["az", "I\u0307", "I\u0307", "i"],
    ["az", "DIŞ", "DIŞ", "dış"],
    ["az", "iii", "İİİ", "iii"],
    ["az", "ÌÍĨ", "ÌÍĨ", "ìíĩ"],
    ["az", "I\u0301", "I\u0301", "ı\u0301"],
    ["az", "J\u0303", "J\u0303", "j\u0303"],
    ["az", "Į\u0300", "Į\u0300", "į\u0300"],
    ["az", "i\u0307\u0301", "İ\u0307\u0301", "i\u0307\u0301"],
    ["az", "j\u0307", "J\u0307", "j\u0307"],
    ["az", "į\u0307", "Į\u0307", "į\u0307"],
    ["az", "ǅ", "Ǆ", "ǆ"],
    ["az", "ß", "SS", "ß"],
    ["az", "ΣΑΣ", "ΣΑΣ", "σας"],
    ["az", "ﬁ", "FI", "ﬁ"],
    ["az", "Ǆ", "Ǆ", "ǆ"],
    ["lt", "Istanbul", "ISTANBUL", "istanbul"],
    ["lt", "İZMİR", "İZMİR", "i\u0307zmi\u0307r"],
    ["lt", "ılık", "ILIK", "ılık"],
    ["lt", "Iİıi", "IİII", "ii\u0307ıi"],
    ["lt", "I\u0307", "I\u0307", "i\u0307\u0307"],
    ["lt", "DIŞ", "DIŞ", "diş"],
    ["lt", "iii", "III", "iii"],
    ["lt", "ÌÍĨ", "ÌÍĨ", "i\u0307\u0300i\u0307\u0301i\u0307\u0303"],
    ["lt", "I\u0301", "I\u0301", "i\u0307\u0301"],
    ["lt", "J\u0303", "J\u0303", "j\u0307\u0303"],
    ["lt", "Į\u0300", "Į\u0300", "į\u0307\u0300"],
    ["lt", "i\u0307\u0301", "I\u0301", "i\u0307\u0301"],
    ["lt", "j\u0307", "J", "j\u0307"],
    ["lt", "į\u0307", "Į", "į\u0307"],
    ["lt", "ǅ", "Ǆ", "ǆ"],
    ["lt", "ß", "SS", "ß"],
    ["lt", "ΣΑΣ", "ΣΑΣ", "σας"],
    ["lt", "ﬁ", "FI", "ﬁ"],
    ["lt", "Ǆ", "Ǆ", "ǆ"],
    ["en", "Istanbul", "ISTANBUL", "istanbul"],
    ["en", "İZMİR", "İZMİR", "i\u0307zmi\u0307r"],
    ["en", "ılık", "ILIK", "ılık"],
    ["en", "Iİıi", "IİII", "ii\u0307ıi"],
    ["en", "I\u0307", "I\u0307", "i\u0307"],
    ["en", "DIŞ", "DIŞ", "diş"],
    ["en", "iii", "III", "iii"],
    ["en", "ÌÍĨ", "ÌÍĨ", "ìíĩ"],
    ["en", "I\u0301", "I\u0301", "i\u0301"],
    ["en", "J\u0303", "J\u0303", "j\u0303"],
    ["en", "Į\u0300", "Į\u0300", "į\u0300"],
    ["en", "i\u0307\u0301", "I\u0307\u0301", "i\u0307\u0301"],
    ["en", "j\u0307", "J\u0307", "j\u0307"],
    ["en", "į\u0307", "Į\u0307", "į\u0307"],
    ["en", "ǅ", "Ǆ", "ǆ"],
    ["en", "ß", "SS", "ß"],
    ["en", "ΣΑΣ", "ΣΑΣ", "σας"],
    ["en", "ﬁ", "FI", "ﬁ"],
    ["en", "Ǆ", "Ǆ", "ǆ"],
  ];
  test.each(CASES)("%s %p upper cases to %p and lower cases to %p", (language, input, upper, lower) => {
    expect([localeUpperCase(input, language), localeLowerCase(input, language)]).toEqual([upper, lower]);
  });
});
