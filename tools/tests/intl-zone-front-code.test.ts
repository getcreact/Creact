import {describe, expect, test} from "bun:test";

import frontCode from "../generate/intl/zones/front-code.ts";

describe("frontCode", () => {
  test("each name carries the length it shares with the previous one", () => {
    expect(frontCode(["Africa/Abidjan", "Africa/Accra", "America/Adak"])).toBe("0Africa/Abidjan|8ccra|1merica/Adak");
    expect(frontCode([])).toBe("");
    expect(frontCode(["UTC"])).toBe("0UTC");
  });

  test("a name that repeats the previous one whole", () => {
    expect(frontCode(["Etc/GMT", "Etc/GMT0"])).toBe("0Etc/GMT|70");
  });

  test("the shared length stops at one base-36 digit", () => {
    const stem = "x".repeat(40);

    expect(frontCode([`${stem}a`, `${stem}b`])).toBe(`0${stem}a|zxxxxxb`);
  });
});
