import {describe, expect, test} from "bun:test";

import {cardBundle, NESTED_CARD_MAIN, PLAIN_CSS, runStyledProject} from "./support/styled-app";

const BODY_CSS = `${PLAIN_CSS}body { opacity: 0.5; }\n`;

describe("root rules in the vite build", () => {
  test("style the root when the styles have a body rule", async () => {
    const run = await runStyledProject(NESTED_CARD_MAIN, BODY_CSS);

    expect(run.updated.map((update) => update.props)).toContainEqual({opacity: 0.5});
    expect(run.errors).toEqual([]);
  }, 60_000);

  test("send the root nothing when the styles have none", async () => {
    const run = await runStyledProject(NESTED_CARD_MAIN, PLAIN_CSS);

    expect(run.updated).toEqual([]);
    expect(run.errors).toEqual([]);
  }, 60_000);

  test("make the bundle bigger only when the styles have one", async () => {
    const plain = await cardBundle(PLAIN_CSS);
    const withBody = await cardBundle(BODY_CSS);

    expect(withBody.length).toBeGreaterThan(plain.length + 200);
  }, 60_000);
});
