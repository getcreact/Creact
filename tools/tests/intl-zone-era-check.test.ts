import {describe, expect, test} from "bun:test";

import {verifyEras} from "../generate/intl/zones/era-check.ts";
import {HISTORY_START, HISTORY_UNTIL, historyWithOneOffYear} from "./support/zone-history.ts";
import {APRIL_TO_OCTOBER} from "./support/zone-transitions.ts";

describe("verifyEras", () => {
  test("names the first instant the eras get wrong", () => {
    const eras = [{from: HISTORY_START, offset: -300, rule: APRIL_TO_OCTOBER}];

    expect(() => verifyEras("Test/Zone", eras, historyWithOneOffYear(), -300, HISTORY_UNTIL)).toThrow("gen-zones: Test/Zone history is wrong at 1994-01-06T07:00:00.000Z");
  });
});
