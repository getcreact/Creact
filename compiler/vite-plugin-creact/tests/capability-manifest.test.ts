import {describe, expect, test} from "bun:test";
import {join} from "node:path";

import {NATIVE_KEYS} from "../src/emit/native-capabilities";
import {KNOWN_PROPS} from "../src/emit/prop-tables";
import {MATRIX_PROPS, MATRIX_VALUES} from "./fixtures/property-matrix-corpus";
import {extractFiles} from "./support/extract";
import {matrixCss} from "./support/property-matrix";

const REPO_ROOT = join(import.meta.dir, "../../..");

function addEntryKeys(keys: Set<string>, entries: readonly Record<string, unknown>[]): void {
  for (const entry of entries) {
    for (const key of Object.keys(entry)) keys.add(key.replace(/^starting:/, ""));
  }
}

function compiledKeys(): Set<string> {
  const keys = new Set<string>();
  for (const property of MATRIX_PROPS) {
    for (const value of MATRIX_VALUES) {
      const {styles, mq, keyframes} = extractFiles({"m.css": matrixCss(property, value)});
      addEntryKeys(keys, Object.values(styles));
      for (const table of Object.values(mq)) addEntryKeys(keys, Object.values(table));
      for (const keyframe of Object.values(keyframes))
        addEntryKeys(
          keys,
          keyframe.stops.map((stop) => stop.props),
        );
    }
  }

  return keys;
}

describe("capability manifest", () => {
  test("the generated manifest matches the native key tables", () => {
    const check = Bun.spawnSync(["bun", "scripts/generate.ts", "capabilities", "--check"], {
      cwd: REPO_ROOT,
    });
    expect(check.exitCode, `${check.stderr} (run: bun run generate capabilities)`).toBe(0);
  });

  test("every key the compiler emits has a native consumer", () => {
    const keys = compiledKeys();
    for (const key of KNOWN_PROPS) keys.add(key);
    const orphans = [...keys].filter((key) => !key.startsWith("--") && !key.startsWith("_") && !NATIVE_KEYS.has(key));
    expect(orphans, "emitted keys no native subsystem consumes").toEqual([]);
  }, 120_000);
});
