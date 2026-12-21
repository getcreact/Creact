import {describe, expect, test} from "bun:test";
import {join} from "node:path";

import {KNOWN_PROPS} from "../src/emit/prop-tables";
import {CORPUS} from "./fixtures/characterization-corpus";
import {MATRIX_PROPS, MATRIX_VALUES} from "./fixtures/property-matrix-corpus";
import {matrixBundle} from "./support/property-matrix";
import {extract} from "./support/extract";

const WIRE_VOCABULARY_DIR = join(import.meta.dir, "../../../tools/generate/wire");

interface WireVocabulary {
  readonly STATIC_PROP_KEYS: readonly string[];
  readonly STATIC_KEYWORD_VALUES: readonly string[];
}

async function wireVocabulary(): Promise<WireVocabulary> {
  const propKeys = (await import(join(WIRE_VOCABULARY_DIR, "static-prop-keys.ts"))) as Pick<WireVocabulary, "STATIC_PROP_KEYS">;
  const keywordValues = (await import(join(WIRE_VOCABULARY_DIR, "static-keyword-values.ts"))) as Pick<WireVocabulary, "STATIC_KEYWORD_VALUES">;

  return {STATIC_PROP_KEYS: propKeys.STATIC_PROP_KEYS, STATIC_KEYWORD_VALUES: keywordValues.STATIC_KEYWORD_VALUES};
}

async function staticPropKeys(): Promise<ReadonlySet<string>> {
  return new Set((await wireVocabulary()).STATIC_PROP_KEYS);
}

function duplicates(list: readonly string[]): string[] {
  return [...new Set(list.filter((entry, index) => list.indexOf(entry) !== index))];
}

function styleKeys(tables: readonly Record<string, Record<string, unknown>>[]): Set<string> {
  const keys = new Set<string>();
  for (const table of tables) {
    for (const style of Object.values(table)) {
      for (const key of Object.keys(style)) {
        if (!key.startsWith("_")) keys.add(key);
      }
    }
  }

  return keys;
}

function emittedCorpusKeys(): Set<string> {
  const tables: Record<string, Record<string, unknown>>[] = [];
  for (const css of Object.values(CORPUS)) {
    const {styles, keyframes} = extract(css);
    tables.push(styles);
    for (const frames of Object.values(keyframes)) {
      tables.push(Object.fromEntries(frames.stops.map((stop, index) => [String(index), stop.props])));
    }
  }

  for (const property of MATRIX_PROPS) {
    for (const value of MATRIX_VALUES) {
      const bundle = JSON.parse(matrixBundle(property, value)) as {
        styles: Record<string, Record<string, unknown>>;
      };
      tables.push(bundle.styles);
    }
  }

  return styleKeys(tables);
}

describe("emitted keys match the wire vocabulary", () => {
  test("every known property is a static wire key", async () => {
    const vocabulary = await staticPropKeys();
    const unknown = [...KNOWN_PROPS].filter((property) => !vocabulary.has(property));
    expect(unknown).toEqual([]);
  });

  test("every key the emitters produce is a static wire key", async () => {
    const vocabulary = await staticPropKeys();
    const unknown = [...emittedCorpusKeys()].filter((key) => !vocabulary.has(key));
    expect(unknown).toEqual([]);
  }, 60_000);
});

describe("static wire ids are unique", () => {
  test("no prop key is listed twice", async () => {
    expect(duplicates((await wireVocabulary()).STATIC_PROP_KEYS)).toEqual([]);
  });

  test("no keyword value is listed twice", async () => {
    expect(duplicates((await wireVocabulary()).STATIC_KEYWORD_VALUES)).toEqual([]);
  });
});
