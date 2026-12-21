import {describe, expect, test} from "bun:test";

import {buildProject} from "./support/vite-project";

const TAILWIND_ENTRY = require.resolve("tailwindcss");

function tailwindProject(darkMode: string): Record<string, string> {
  return {
    "main.ts": `import "./globals.css";\nimport "./App";`,
    "App.ts": `export const classes = "group dark dark:bg-black group-hover:text-white";`,
    "globals.css": "@tailwind utilities;",
    "tailwind.config.cjs": `module.exports = {
      content: [__dirname + "/*.ts"],
      darkMode: ${JSON.stringify(darkMode)},
      corePlugins: {preflight: false},
    };`,
    "postcss.config.cjs": `module.exports = {
      plugins: [require(${JSON.stringify(TAILWIND_ENTRY)})({config: __dirname + "/tailwind.config.cjs"})],
    };`,
  };
}

describe("ancestor selectors from a tailwind build", () => {
  test("darkMode class and group-hover produce ancestor entries", async () => {
    const {styles} = await buildProject(tailwindProject("class"));

    expect(styles[".dark .dark\\:bg-black"]).toEqual({
      backgroundColor: "#000000",
      _target: "dark:bg-black",
      _when: {up: [{classes: ["dark"]}]},
    });
    expect(styles[".group:hover .group-hover\\:text-white"]).toEqual({
      color: "#ffffff",
      _target: "group-hover:text-white",
      _when: {up: [{classes: ["group"], state: "hover"}]},
    });
  }, 60_000);

  test("darkMode selector covers the element itself and its descendants", async () => {
    const {styles} = await buildProject(tailwindProject("selector"));

    expect(styles[".dark\\:bg-black.dark"]?._when).toEqual({self: ["dark"]});
    expect(styles[".dark .dark\\:bg-black"]?._when).toEqual({up: [{classes: ["dark"]}]});
  }, 60_000);
});
