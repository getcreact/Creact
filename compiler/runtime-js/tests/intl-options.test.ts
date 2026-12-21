import {describe, expect, test} from "bun:test";

import {
  booleanOption,
  coerceOptions,
  dropUnusedKeyword,
  isTypeSequence,
  numberOption,
  optionsObject,
  resolveLatnLocale,
  stringOption,
  supportedLocales,
  typeSequenceOption,
} from "../src/globals/intl/options.js";

function thrownError(run: () => unknown): Error {
  try {
    run();
  } catch (error) {
    if (error instanceof Error) return error;
    throw error;
  }
  throw new Error("expected a throw");
}

describe("coerceOptions", () => {
  test("undefined becomes an empty null-prototype object", () => {
    const options = coerceOptions(undefined, "null!");

    expect(Object.getPrototypeOf(options)).toBeNull();
    expect(Object.keys(options)).toEqual([]);
  });

  test("null throws a TypeError with the given message", () => {
    const error = thrownError(() => coerceOptions(null, "null!"));

    expect(error).toBeInstanceOf(TypeError);
    expect(error.message).toBe("null!");
  });

  test("a primitive is wrapped in its object", () => {
    expect(coerceOptions(5, "null!")).toBeInstanceOf(Number);
  });
});

describe("optionsObject", () => {
  test("a string throws a TypeError naming the owner", () => {
    const error = thrownError(() => optionsObject("x", "Intl.Thing"));

    expect(error).toBeInstanceOf(TypeError);
    expect(error.message).toContain("Intl.Thing");
  });

  test("a function passes through", () => {
    const fn = () => 0;

    expect(optionsObject(fn, "Intl.Thing")).toBe(fn as never);
  });
});

describe("stringOption", () => {
  test("a missing value gives the fallback", () => {
    expect(stringOption({}, "style", ["a", "b"], "a")).toBe("a");
  });

  test("a value in the allowed list passes", () => {
    expect(stringOption({style: "b"}, "style", ["a", "b"], "a")).toBe("b");
  });

  test("a value outside the list throws a RangeError naming the option", () => {
    const error = thrownError(() => stringOption({style: "c"}, "style", ["a", "b"], "a"));

    expect(error).toBeInstanceOf(RangeError);
    expect(error.message).toBe("Value c out of range for option style");
  });

  test("a value outside the list names the owner when one is given", () => {
    const error = thrownError(() => stringOption({style: "c"}, "style", ["a", "b"], "a", "Thing"));

    expect(error).toBeInstanceOf(RangeError);
    expect(error.message).toBe("Value c out of range for Thing options property style");
  });

  test("a Symbol throws a TypeError without an owner", () => {
    expect(() => stringOption({style: Symbol()}, "style", null, undefined)).toThrow(TypeError);
  });

  test("a number is stringified", () => {
    expect(stringOption({style: 5}, "style", null, undefined)).toBe("5");
  });
});

describe("booleanOption", () => {
  test("0 is false", () => {
    expect(booleanOption({flag: 0}, "flag")).toBe(false);
  });

  test("a missing value is undefined", () => {
    expect(booleanOption({}, "flag")).toBeUndefined();
  });
});

describe("numberOption", () => {
  test("undefined gives the fallback", () => {
    expect(numberOption(undefined, 0, 5, 3, "digits")).toBe(3);
  });

  test("a fraction is floored", () => {
    expect(numberOption(2.9, 0, 5, 3, "digits")).toBe(2);
  });

  test("a numeric string is converted", () => {
    expect(numberOption("3", 0, 5, 0, "digits")).toBe(3);
  });

  test.each([Number.NaN, -1, 6])("%p throws a RangeError", (value) => {
    expect(() => numberOption(value, 0, 5, 3, "digits")).toThrow(RangeError);
  });

  test.each([Symbol(), 1n])("%p throws a TypeError", (value) => {
    expect(() => numberOption(value, 0, 5, 3, "digits")).toThrow(TypeError);
  });
});

describe("isTypeSequence", () => {
  test.each(["gregory", "islamic-civil"])("accepts %p", (text) => {
    expect(isTypeSequence(text)).toBe(true);
  });

  test.each(["ab", "abcdefghi", "gregory-"])("rejects %p, which is not 3-8 alphanumerics joined by dashes", (text) => {
    expect(isTypeSequence(text)).toBe(false);
  });
});

describe("typeSequenceOption", () => {
  test("returns a valid value", () => {
    expect(typeSequenceOption({calendar: "gregory"}, "calendar")).toBe("gregory");
  });

  test("a missing value is undefined", () => {
    expect(typeSequenceOption({}, "calendar")).toBeUndefined();
  });

  test("an invalid value throws a RangeError", () => {
    expect(() => typeSequenceOption({calendar: "ab"}, "calendar")).toThrow(RangeError);
  });
});

describe("supportedLocales", () => {
  test("returns the supported part of the list", () => {
    expect(supportedLocales(["en", "de"], undefined, "null!")).toEqual(["en", "de"]);
  });

  test("an invalid tag throws before the options are read", () => {
    expect(() => supportedLocales("not a tag", null, "null!")).toThrow(RangeError);
  });

  test("null options throw once the locales are valid", () => {
    expect(() => supportedLocales("en", null, "null!")).toThrow(TypeError);
  });

  test("an unknown localeMatcher throws a RangeError", () => {
    expect(() => supportedLocales("en", {localeMatcher: "x"}, "null!")).toThrow(RangeError);
  });
});

describe("dropUnusedKeyword", () => {
  test("keeps the keyword when it is the supported value and no option overrides it", () => {
    const unicode = {nu: "latn"};
    dropUnusedKeyword(unicode, "nu", "latn", undefined);

    expect(unicode).toEqual({nu: "latn"});
  });

  test("drops an unsupported value", () => {
    const unicode: Record<string, string> = {nu: "arab"};
    dropUnusedKeyword(unicode, "nu", "latn", undefined);

    expect(unicode).toEqual({});
  });

  test("drops the keyword when the option differs", () => {
    const unicode: Record<string, string> = {nu: "latn"};
    dropUnusedKeyword(unicode, "nu", "latn", "arab");

    expect(unicode).toEqual({});
  });
});

describe("resolveLatnLocale", () => {
  test("drops an unsupported numbering system", () => {
    expect(resolveLatnLocale("en-u-nu-arab", undefined).locale).toBe("en");
  });

  test("keeps nu-latn", () => {
    expect(resolveLatnLocale("en-u-nu-latn", undefined).locale).toBe("en-u-nu-latn");
  });
});
