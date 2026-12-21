import {describe, expect, test} from "bun:test";

import {jsxShimPlugin} from "../src/jsx/shim";

interface CrRewrite {
  code: string;
  map: {sources: string[]};
}

type CrTransform = (this: {warn: (message: string) => void}, code: string, id: string) => CrRewrite | null;

function transformWith(shimInDev: boolean, warnings: string[] = []): (code: string, id: string) => CrRewrite | null {
  const transform = jsxShimPlugin({shimInDev}).transform as CrTransform;
  const context = {warn: (message: string) => warnings.push(message)};

  return (code, id) => transform.call(context, code, id);
}

describe("jsxShimPlugin", () => {
  test("rewrites a module whose id carries a hash", () => {
    const result = transformWith(true)("export default () => <div />;", "/app/src/App.tsx#section");

    expect(result?.code).toBe(`export default () => <box __crTag="div" />;`);
  });

  test("reports the clean path of a hashed module in its source map", () => {
    const result = transformWith(true)("export default () => <div />;", "/app/src/App.tsx#section");

    expect(result?.map.sources[0]).toEndWith("App.tsx");
  });

  test("skips modules that are not JSX", () => {
    expect(transformWith(true)("<div />;", "/app/src/data.ts")).toBeNull();
  });

  test("skips modules in dev when shimInDev is off", () => {
    expect(transformWith(false)("export default () => <div />;", "/app/src/App.tsx")).toBeNull();
  });

  test("warns with the file name when a module cannot be parsed", () => {
    const warnings: string[] = [];
    const result = transformWith(true, warnings)("<div>{</div>;", "/app/src/Broken.tsx");

    expect(result).toBeNull();
    expect(warnings).toHaveLength(1);
    expect(warnings[0]).toStartWith("[creact] jsx-shim could not parse /app/src/Broken.tsx, so its HTML tags were not rewritten: ");
  });
});
