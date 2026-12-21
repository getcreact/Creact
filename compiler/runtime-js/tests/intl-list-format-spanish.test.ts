import {describe, expect, test} from "bun:test";

import {CrListFormat} from "../src/globals/intl/list-format.js";

const SPANISH_CONNECTIVES: readonly (readonly [string, string])[] = [
  ["Italia", "eo"],
  ["italia", "eo"],
  ["ITALIA", "eo"],
  ["isla", "eo"],
  ["hielo", "yo"],
  ["hiato", "yo"],
  ["Hilda", "eo"],
  ["HIELO", "yo"],
  ["Hia", "yo"],
  ["hi", "eo"],
  ["Hi", "eo"],
  ["h", "yo"],
  ["i", "eo"],
  ["I", "eo"],
  ["Ígor", "yo"],
  ["íbamos", "yo"],
  ["hígado", "yo"],
  ["İzmir", "yo"],
  ["yodo", "yo"],
  ["ochenta", "yu"],
  ["Ocho", "yu"],
  ["ó", "yo"],
  ["Óscar", "yo"],
  ["8", "yu"],
  ["80", "yu"],
  ["8.000", "yu"],
  ["11", "yu"],
  ["110", "yo"],
  ["11000", "yo"],
  ["11 000", "yu"],
  ["11\u00a0000", "yo"],
  ["11.000", "yo"],
  ["11,5", "yo"],
  ["1", "yo"],
  ["honor", "yu"],
  ["Hoja", "yu"],
  ["HO", "yu"],
  ["u", "yo"],
  ["o", "yu"],
  ["", "yo"],
  ["horca", "yu"],
  [" oso", "yo"],
];

const SPANISH_LOCALES = ["es-ES", "es-MX", "es-US", "es-419", "es"];

const SPANISH_ROWS = SPANISH_LOCALES.flatMap((locale) => SPANISH_CONNECTIVES.map(([word, letters]) => [locale, word, letters.charAt(0), letters.charAt(1)] as const));

describe("Spanish list connectives match ICU", () => {
  test.each(SPANISH_ROWS)("%s joins %p with %s in a conjunction", (locale, word, and) => {
    expect(new CrListFormat(locale).format(["a", word])).toBe(`a ${and} ${word}`);
  });

  test.each(SPANISH_ROWS)("%s joins %p with %s in a disjunction", (locale, word, _and, or) => {
    expect(new CrListFormat(locale, {type: "disjunction"}).format(["a", word])).toBe(`a ${or} ${word}`);
  });

  test.each(SPANISH_ROWS)("%s joins %p with %s in a short disjunction of three", (locale, word, _and, or) => {
    expect(new CrListFormat(locale, {type: "disjunction", style: "short"}).format(["a", "b", word])).toBe(`a, b ${or} ${word}`);
  });
});

describe("Spanish connectives only change the separator before the last item", () => {
  test("a conjunction of two picks y before a non-i sound", () => {
    expect(new CrListFormat("es-ES").format(["Italia", "Bélgica"])).toBe("Italia y Bélgica");
  });

  test("a disjunction keeps the plain separator before a middle o word", () => {
    expect(new CrListFormat("es-ES", {type: "disjunction"}).format(["a", "ocho", "b", "c"])).toBe("a, ocho, b o c");
  });

  test("a disjunction picks u before a last o word", () => {
    expect(new CrListFormat("es-ES", {type: "disjunction"}).format(["a", "b", "c", "ocho"])).toBe("a, b, c u ocho");
  });

  test("a short unit list of three has no connective to change", () => {
    expect(new CrListFormat("es-ES", {type: "unit", style: "short"}).format(["a", "b", "isla"])).toBe("a, b, isla");
  });

  test("a short unit list of two picks e before an i sound", () => {
    expect(new CrListFormat("es-ES", {type: "unit", style: "short"}).format(["a", "isla"])).toBe("a e isla");
  });

  test("Italian keeps o before an o word", () => {
    expect(new CrListFormat("it-IT", {type: "disjunction"}).format(["a", "otto"])).toBe("a o otto");
  });
});
