import {describe, expect, test} from "bun:test";

import {computedStyleFromTables} from "./support/computed-style";
import {extract} from "./support/extract";
import {captureLogger, type CrLogLevel} from "./support/logger";
import {buildProject} from "./support/vite-project";

const TAILWIND_ENTRY = require.resolve("tailwindcss");

function tailwindProject(css: string, extraFiles: Readonly<Record<string, string>> = {}): Record<string, string> {
  return {
    "main.ts": `import "./globals.css";\nimport "./App";`,
    "App.ts": `export const classes = "flex text-white p-2";`,
    "globals.css": css,
    "tailwind.config.cjs": `module.exports = {
      content: [__dirname + "/*.ts"],
      corePlugins: {preflight: false},
    };`,
    "postcss.config.cjs": `module.exports = {
      plugins: [require(${JSON.stringify(TAILWIND_ENTRY)})({config: __dirname + "/tailwind.config.cjs"})],
    };`,
    ...extraFiles,
  };
}

function recordProblem(warnings: string[], level: CrLogLevel, message: string): void {
  if (level !== "info") warnings.push(message);
}

function capturingConsoleWarn<T>(warnings: string[], run: () => T): T {
  const original = console.warn;
  console.warn = (...args: unknown[]) => warnings.push(args.join(" "));
  try {
    return run();
  } finally {
    console.warn = original;
  }
}

describe("tailwind through vite's css pipeline", () => {
  test("v3 shadow-md ring-2 on one element resolve to every shadow layer without warnings", async () => {
    const warnings: string[] = [];
    const tables = await buildProject(
      tailwindProject(`@tailwind base; @tailwind utilities;`, {
        "App.ts": `export const classes = "shadow-md ring-2";`,
      }),
      {},
      {customLogger: captureLogger((level, message) => recordProblem(warnings, level, message))},
    );

    const resolved = capturingConsoleWarn(warnings, () => computedStyleFromTables(tables, "shadow-md ring-2"));

    expect(warnings).toEqual([]);
    expect(resolved.boxShadow).toBe("0 0 0 0px #ffffff, 0 0 0 calc(2px + 0px) #3b82f680, 0 4px 6px -1px #0000001a, 0 2px 4px -2px #0000001a");
  }, 60_000);

  test("@tailwind utilities expands to the classes the app uses", async () => {
    const {styles} = await buildProject(tailwindProject(`@tailwind utilities;`));

    expect(styles).toEqual({flex: {display: "flex"}, "p-2": {paddingX: 8, paddingY: 8}, "text-white": {color: "#ffffff"}});
  }, 60_000);

  test("a postcss config applies to plain css regardless of file order", async () => {
    const marker = `module.exports = {plugins: [{postcssPlugin: "marker", Rule(rule) {
      if (rule.selector === ".plain") rule.append({prop: "width", value: "7px"});
    }}]};`;
    const {styles} = await buildProject({
      "main.ts": `import "./plain.css";\nimport "./layered.css";`,
      "plain.css": `.plain { height: 1px; }`,
      "layered.css": `@layer base { .l { height: 2px; } }`,
      "postcss.config.cjs": marker,
    });

    expect(styles.plain).toEqual({height: 1, width: 7, _rank: 2});
  }, 60_000);
});

describe("tailwind v4 output shape", () => {
  const SHADOW = `var(--tw-inset-shadow), var(--tw-inset-ring-shadow), var(--tw-ring-offset-shadow), var(--tw-ring-shadow), var(--tw-shadow)`;
  const V4 = `
    @property --tw-shadow { syntax: "*"; inherits: false; initial-value: 0 0 #0000; }
    @property --tw-inset-shadow { syntax: "*"; inherits: false; initial-value: 0 0 #0000; }
    @property --tw-inset-ring-shadow { syntax: "*"; inherits: false; initial-value: 0 0 #0000; }
    @property --tw-ring-offset-shadow { syntax: "*"; inherits: false; initial-value: 0 0 #0000; }
    @property --tw-ring-shadow { syntax: "*"; inherits: false; initial-value: 0 0 #0000; }
    @layer theme { :root, :host { --color-red-500: #ef4444; --spacing: 0.25rem; } }
    @layer utilities {
      .ring-2 { --tw-ring-shadow: 0 0 0 2px #ff0000; box-shadow: ${SHADOW}; }
      .shadow-md { --tw-shadow: 0 4px 6px #000000; box-shadow: ${SHADOW}; }
      .hover\\:shadow-none { &:hover { --tw-shadow: 0 0 #0000; box-shadow: ${SHADOW}; } }
      .p-4 { padding: calc(var(--spacing) * 4); }
      .bg-red-500 { background-color: var(--color-red-500); }
      .from-red-500 { --tw-gradient-from: var(--color-red-500); }
    }
  `;

  test("theme variables and @property defaults resolve", () => {
    const {styles} = extract(V4);

    expect(styles["bg-red-500"]).toEqual({backgroundColor: "#ef4444"});
    expect(styles["p-4"]).toEqual({paddingX: 16, paddingY: 16});
  });

  test("a utility's own --tw variables do not leak into other utilities", () => {
    const {styles} = extract(V4);
    const unresolvedShadow = "0 0 #00000000, 0 0 #00000000, 0 0 #00000000, var(--tw-ring-shadow), var(--tw-shadow)";

    expect(styles["shadow-md"]?.boxShadow).toBe(unresolvedShadow);
    expect(styles["hover:shadow-none:hover"]?.boxShadow).toBe(unresolvedShadow);
  });

  test("hover: variants wrapped in (hover: hover) key on the runtime hover feature", () => {
    const {mq} = extract(`
      .hover\\:bg-red-500 { &:hover { @media (hover: hover) { background-color: #ef4444; } } }
      .group-hover\\:p-1 { &:is(:where(.group):hover *) { @media (hover: hover) { padding: 4px; } } }
    `);

    expect(Object.keys(mq)).toEqual(["(hover: hover)"]);
    expect(mq["(hover: hover)"]?.["hover:bg-red-500:hover"]).toEqual({backgroundColor: "#ef4444"});
    expect(mq["(hover: hover)"]?.[".group:hover .group-hover\\:p-1"]).toMatchObject({paddingX: 4, paddingY: 4});
  });

  test("dark: variants key on prefers-color-scheme", () => {
    const {mq} = extract(`.dark\\:bg-red-500 { @media (prefers-color-scheme: dark) { background-color: #ef4444; } }`);

    expect(mq["(prefers-color-scheme: dark)"]?.["dark:bg-red-500"]).toEqual({
      backgroundColor: "#ef4444",
    });
  });

  test("a class whose name contains a colon keeps its variant base", () => {
    const {styles} = extract(`.md\\:w-1 { width: 1px; } .md\\:w-1:hover { height: 2px; }`);

    expect(styles["md:w-1"]).toEqual({width: 1});
    expect(styles["md:w-1:hover"]).toEqual({height: 2});
  });
});
