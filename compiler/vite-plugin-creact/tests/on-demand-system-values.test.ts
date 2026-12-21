import {describe, expect, test} from "bun:test";

import {cardBundle, createdProp, MEDIA_CSS, NESTED_CARD_MAIN, PLAIN_CSS, runStyledProject} from "./support/styled-app";

const PLATFORM_VALUES = "no-preference";

const SYSTEM_VALUES = "creact-env-safe-area-inset-top";

const ACCENT_CSS = `.card { width: 10px; color: AccentColor; }\n`;

describe("platform and system values in the vite build", () => {
  test("are left out when the styles read neither", async () => {
    const code = await cardBundle(PLAIN_CSS);

    expect(code).not.toContain(PLATFORM_VALUES);
    expect(code).not.toContain(SYSTEM_VALUES);
  }, 30_000);

  test("platform values come with an @media rule", async () => {
    const code = await cardBundle(MEDIA_CSS);

    expect(code).toContain(PLATFORM_VALUES);
    expect(code).not.toContain(SYSTEM_VALUES);
  }, 30_000);

  test("system values come with a system colour and resolve it", async () => {
    const run = await runStyledProject(NESTED_CARD_MAIN, ACCENT_CSS);

    expect(run.code).toContain(SYSTEM_VALUES);
    expect(createdProp(run, "color")).toContain("#0078d4");
    expect(run.errors).toEqual([]);
  }, 60_000);
});
