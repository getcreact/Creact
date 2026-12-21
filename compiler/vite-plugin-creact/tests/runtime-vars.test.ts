import {describe, expect, test} from "bun:test";
import {extract, stylesOf, varsOf} from "./support/extract";

describe("runtime-overridable variables", () => {
  test("a prefixed var survives into the class table as var()", () => {
    const styles = stylesOf(`
      :root { --cr-runtime-accent: #2563eb; }
      .btn { color: var(--cr-runtime-accent); }
    `);
    expect(styles.btn).toEqual({color: "var(--cr-runtime-accent)"});
  });

  test("its declared value is still exported so it has a default", () => {
    const vars = varsOf(`
      :root { --cr-runtime-accent: #2563eb; }
      .btn { color: var(--cr-runtime-accent); }
    `);
    expect(vars["cr-runtime-accent"]).toBe("#2563eb");
  });

  test("an undeclared prefixed var survives instead of being dropped", () => {
    const styles = stylesOf(`.btn { background-color: var(--cr-runtime-surface); }`);
    expect(styles.btn).toEqual({backgroundColor: "var(--cr-runtime-surface)"});
  });

  test("a fallback is preserved alongside the var", () => {
    const styles = stylesOf(`.btn { color: var(--cr-runtime-accent, #ff0000); }`);
    expect(styles.btn).toEqual({color: "var(--cr-runtime-accent, #ff0000)"});
  });

  test("an unprefixed var nested inside a runtime var is inlined", () => {
    const styles = stylesOf(`
      :root { --pad: 4px; }
      .btn { padding-left: var(--cr-runtime-pad, var(--pad)); }
    `);
    expect(styles.btn).toEqual({paddingLeft: "var(--cr-runtime-pad, 4px)"});
  });

  test("prefixed vars survive inside :hover variants", () => {
    const styles = stylesOf(`.btn:hover { color: var(--cr-runtime-accent); }`);
    expect(styles["btn:hover"]).toEqual({color: "var(--cr-runtime-accent)"});
  });

  test("an empty prefix disables preservation entirely", () => {
    const styles = stylesOf(
      `
      :root { --cr-runtime-accent: #2563eb; }
      .btn { color: var(--cr-runtime-accent); }
    `,
      {runtimeVarPrefix: ""},
    );
    expect(styles.btn).toEqual({color: "#2563eb"});
  });

  test("a custom prefix is honoured", () => {
    const styles = stylesOf(`.btn { color: var(--theme-accent); }`, {
      runtimeVarPrefix: "--theme-",
    });
    expect(styles.btn).toEqual({color: "var(--theme-accent)"});
  });
});

describe("runtime variables in shadows and other effects", () => {
  test("box-shadow keeps a runtime var color as a live var()", () => {
    const styles = stylesOf(`
      :root { --cr-runtime-accent: #2563eb; }
      .btn { box-shadow: 0 0 0 3px var(--cr-runtime-accent); }
    `);
    expect(styles.btn).toEqual({
      boxShadow: "0px 0px 0px 3px var(--cr-runtime-accent)",
    });
  });

  test("an undeclared runtime var in a shadow still survives", () => {
    const styles = stylesOf(`.btn { box-shadow: 0 2px 8px var(--cr-runtime-glow); }`);
    expect(styles.btn).toEqual({boxShadow: "0px 2px 8px 0px var(--cr-runtime-glow)"});
  });

  test("text-shadow keeps a runtime var color", () => {
    const styles = stylesOf(`.t { text-shadow: 0 1px 2px var(--cr-runtime-shadow); }`);
    expect(styles.t).toEqual({textShadow: "0px 1px 2px var(--cr-runtime-shadow)"});
  });

  test("filter: drop-shadow() keeps a runtime var color", () => {
    const styles = stylesOf(`.f { filter: drop-shadow(0 4px 8px var(--cr-runtime-glow)); }`);
    expect(styles.f).toEqual({
      filter: "drop-shadow(0px 4px 8px var(--cr-runtime-glow))",
    });
  });

  test("gradient stops keep a runtime var color", () => {
    const styles = stylesOf(`.g { background-image: linear-gradient(90deg, var(--cr-runtime-accent), #000); }`);
    expect(styles.g).toEqual({
      backgroundImage: "linear-gradient(90deg, var(--cr-runtime-accent), #000000)",
    });
  });

  test("every shadow in a stack keeps its own runtime var", () => {
    const styles = stylesOf(`.s { box-shadow: 0 1px 2px var(--cr-runtime-a), 0 4px 8px var(--cr-runtime-b); }`);
    expect(styles.s).toEqual({
      boxShadow: "0px 1px 2px 0px var(--cr-runtime-a), 0px 4px 8px 0px var(--cr-runtime-b)",
    });
  });

  test("a shadow var fallback is preserved next to the var", () => {
    const styles = stylesOf(`.s { box-shadow: 0 1px 2px var(--cr-runtime-accent, rgba(0,0,0,0.4)); }`);
    expect(styles.s).toEqual({
      boxShadow: "0px 1px 2px 0px var(--cr-runtime-accent, #00000066)",
    });
  });

  test("lengths are still normalized to px around a runtime var color", () => {
    const styles = stylesOf(`.s { box-shadow: 0 0.5rem 1rem var(--cr-runtime-accent); }`);
    expect(styles.s).toEqual({boxShadow: "0px 8px 16px 0px var(--cr-runtime-accent)"});
  });

  test("a build-time var in a shadow resolves to its value", () => {
    const styles = stylesOf(`
      :root { --ring: #ff0000; }
      .s { box-shadow: 0 0 4px var(--ring); }
    `);
    expect(styles.s).toEqual({boxShadow: "0px 0px 4px 0px #ff0000"});
  });

  test("a runtime var outside the color slot drops the shadow with a warning", () => {
    const {styles, warnings} = extract(`.s { box-shadow: 0 0 var(--cr-runtime-blur) #fff; }`);
    expect(styles.s).toEqual({});
    expect(warnings).toEqual([
      "[creact] test.css:1:6  .s { box-shadow: 0 0 var(--cr-runtime-blur) #fff }  dropped: box-shadow: dropped a declaration using a runtime variable (runtime variables are only supported as the color) [unsupported-value]",
    ]);
  });

  test("an inset shadow keeps its runtime var color", () => {
    const styles = stylesOf(`.s { box-shadow: inset 0 0 4px var(--cr-runtime-accent); }`);
    expect(styles.s).toEqual({boxShadow: "inset 0px 0px 4px 0px var(--cr-runtime-accent)"});
  });

  test("an unsupported shadow with a runtime var color is dropped with a warning", () => {
    const {styles, warnings} = extract(`.s { box-shadow: 0 0 calc(1px + 1%) var(--cr-runtime-accent); }`);
    expect(styles.s).toEqual({});
    expect(warnings).toEqual([
      "[creact] test.css:1:6  .s { box-shadow: 0 0 calc(1px + 1%) var(--cr-runtime-accent) }  dropped: box-shadow: dropped a declaration using a runtime variable (runtime variables are only supported as the color) [unsupported-value]",
    ]);
  });

  test("shadows without any var are untouched", () => {
    const styles = stylesOf(`.s { box-shadow: 0 8px 24px rgba(0,0,0,0.55); }`);
    expect(styles.s).toEqual({boxShadow: "0px 8px 24px 0px #0000008c"});
  });
});
