import {describe, expect, test} from "bun:test";

import {buildProject} from "./support/vite-project";

describe("vite css pipeline in a build", () => {
  test("a ?raw css import keeps its string export", async () => {
    const built = await buildProject({
      "main.ts": `import raw from "./a.css?raw";\nexport const text = raw;\nconsole.log(raw);`,
      "a.css": `.raw-marker { color: red; }`,
    });

    expect(built.code).toContain(".raw-marker");
  }, 30_000);

  test("a ?inline css import keeps its string export", async () => {
    const built = await buildProject({
      "main.ts": `import css from "./a.css?inline";\nconsole.log(css);`,
      "a.css": `.inline-marker { color: red; }`,
    });

    expect(built.code).toContain("inline-marker");
  }, 30_000);

  test("a ?inline css import is not applied", async () => {
    const built = await buildProject({
      "main.ts": `import css from "./a.css?inline";\nconsole.log(css);`,
      "a.css": `.inline-marker { color: red; }`,
    });

    expect(built.styles).toEqual({});
  }, 30_000);

  test("a ?url css import is not applied", async () => {
    const built = await buildProject({
      "main.ts": `import url from "./a.css?url";\nconsole.log(url);`,
      "a.css": `.url-marker { color: red; }`,
    });

    expect(built.styles).toEqual({});
  }, 30_000);

  test("css imported both plainly and with ?url is applied", async () => {
    const built = await buildProject({
      "main.ts": `import "./a.css";\nimport url from "./a.css?url";\nconsole.log(url);`,
      "a.css": `.both { width: 3px; }`,
    });

    expect(built.styles).toEqual({both: {width: 3}});
  }, 30_000);

  test("css modules key the table by the mapped class name the code uses", async () => {
    const built = await buildProject({
      "main.ts": `import s from "./a.module.css";\nconsole.log("CLS=" + s.btn);`,
      "a.module.css": `.btn { width: 10px; }`,
    });
    const [mapped = ""] = Object.keys(built.styles);

    expect(mapped).toMatch(/^_btn_\w+$/);
    expect(built.code).toContain(mapped);
    expect(built.styles[mapped]).toEqual({width: 10});
  }, 30_000);

  test("@import inside css is followed", async () => {
    const built = await buildProject({
      "main.ts": `import "./a.css";`,
      "a.css": `@import "./b.css";\n.a { width: 1px; }`,
      "b.css": `.b { width: 2px; }`,
    });

    expect(built.styles).toEqual({a: {width: 1, _rank: 2}, b: {width: 2, _rank: 1}});
  }, 30_000);

  test("later-imported css wins the cascade regardless of transform timing", async () => {
    const built = await buildProject({
      "main.ts": `import "./first.css";\nimport "./second.css";`,
      "first.css": `@layer unused;\n.x { width: 1px; }`,
      "second.css": `.x { width: 2px; }`,
    });

    expect(built.styles).toEqual({x: {width: 2}});
  }, 30_000);

  test("css imported by a dependency comes before its importer's own later css", async () => {
    const built = await buildProject({
      "main.ts": `import "./child";\nimport "./main.css";`,
      "child.ts": `import "./child.css";\nexport {};`,
      "child.css": `.x { width: 1px; }`,
      "main.css": `.x { width: 2px; }`,
    });

    expect(built.styles).toEqual({x: {width: 2}});
  }, 30_000);

  test("emitted media tables keep cascade order", async () => {
    const built = await buildProject({
      "main.ts": `import "./a.css";`,
      "a.css": `@media (min-width: 600px) { .a { width: 1px; } }\n@media (min-width: 1000px) { .a { width: 2px; } }`,
    });

    expect(Object.keys(built.mq)).toEqual(["(min-width: 600px)", "(min-width: 1000px)"]);
  }, 30_000);
});
