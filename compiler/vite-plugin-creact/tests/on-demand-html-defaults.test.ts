import {describe, expect, test} from "bun:test";

import {missingFeatureError, runFixture, runSource} from "./support/feature-run";

describe("HTML defaults of form, label and link tags", () => {
  test("an app without those tags ships none of their defaults", async () => {
    const {code} = await runFixture("plain");

    expect(code).not.toContain("function buttonDefaults(");
    expect(code).not.toContain("function textareaProps(");
    expect(code).not.toContain("labelBehavior");
    expect(code).not.toContain("function linkDefaults(");
  }, 60_000);

  test("a button gets its role and a textarea is multiline", async () => {
    const {created} = await runSource(`root.render(<div><button>Go</button><textarea /></div>);`);

    expect(created.map((node) => node.props.role)).toContain("button");
    expect(created.map((node) => node.props.multiline)).toContain(true);
  }, 60_000);

  test("a label gets its role", async () => {
    const {created} = await runSource(`root.render(<label>Name</label>);`);

    expect(created.map((node) => node.props.role)).toContain("label");
  }, 60_000);

  test("a link with an href can take focus", async () => {
    const {created} = await runSource(`root.render(<a href="/next">Next</a>);`);

    expect(created.map((node) => node.props.tabIndex)).toContain(0);
  }, 60_000);

  test("a button named only at run time is reported once", async () => {
    const {created, errors} = await runSource(`const Tag = ["but", "ton"].join("");
root.render(<div><Tag /><Tag /></div>);`);

    expect(created.map((node) => node.props.role)).not.toContain("button");
    expect(errors).toEqual([missingFeatureError("<button>", "forms")]);
  }, 60_000);
});
