import {readFileSync} from "node:fs";
import {join} from "node:path";
import {tsStringArray} from "../source-format.js";
import type {NativeCapabilities, NativeKeySources} from "./types.js";

interface KeyTable {
  readonly file: string;
  readonly marker: string;
  readonly entry: RegExp;
}

const PAINT_KEY_FILE = "runtime/src/layout/paint/paint_key.cpp";
const STYLE_KEY_FILE = "runtime/src/layout/yoga/style_to_yoga.cpp";
const MOTION_SPEC_FILE = "runtime/src/layout/animation/motion_specs.cpp";

const KEYED_ENTRY = /\{\s*"(\w+)"\s*,/g;
const PLAIN_NAME = /"(\w+)"/g;

const PAINT_TABLE: KeyTable = {file: PAINT_KEY_FILE, marker: "kPaintKeys[]", entry: KEYED_ENTRY};
const LAYOUT_TABLE: KeyTable = {file: STYLE_KEY_FILE, marker: "kStyleKeys[]", entry: KEYED_ENTRY};
const MOTION_TABLE: KeyTable = {file: MOTION_SPEC_FILE, marker: "kTimingKeys", entry: PLAIN_NAME};

function readSource(root: string, path: string): string {
  return readFileSync(join(root, path), "utf8");
}

function indexAfter(source: string, token: string, from: number): number {
  return from < 0 ? -1 : source.indexOf(token, from);
}

function tableBody(source: string, {marker, file}: KeyTable): string {
  const open = indexAfter(source, "{", indexAfter(source, "=", source.indexOf(marker)));
  if (open < 0) throw new Error(`capabilities: ${marker} not found in ${file}`);

  let depth = 0;
  for (let i = open; i < source.length; i++) {
    if (source[i] === "{") depth++;
    else if (source[i] === "}" && --depth === 0) return source.slice(open + 1, i);
  }

  throw new Error(`capabilities: unterminated ${marker} in ${file}`);
}

function tableKeys(source: string, table: KeyTable): string[] {
  const keys = [...tableBody(source, table).matchAll(table.entry)].flatMap((match) => (match[1] ? [match[1]] : []));
  if (keys.length === 0) {
    throw new Error(`capabilities: no keys found for ${table.marker} in ${table.file}`);
  }

  return [...new Set(keys)].sort();
}

export function parseNativeCapabilities(sources: NativeKeySources): NativeCapabilities {
  return {
    paint: tableKeys(sources.paint, PAINT_TABLE),
    layout: tableKeys(sources.layout, LAYOUT_TABLE),
    motion: tableKeys(sources.motion, MOTION_TABLE),
  };
}

export function readNativeCapabilities(root: string): NativeCapabilities {
  return parseNativeCapabilities({
    paint: readSource(root, PAINT_KEY_FILE),
    layout: readSource(root, STYLE_KEY_FILE),
    motion: readSource(root, MOTION_SPEC_FILE),
  });
}

export function capabilitiesTs(capabilities: NativeCapabilities): string {
  return [
    tsStringArray("NATIVE_PAINT_KEYS", capabilities.paint, {exported: false}),
    "",
    tsStringArray("NATIVE_LAYOUT_KEYS", capabilities.layout, {exported: false}),
    "",
    tsStringArray("NATIVE_MOTION_KEYS", capabilities.motion, {exported: false}),
    "",
    "export const NATIVE_KEYS: ReadonlySet<string> = new Set([",
    "  ...NATIVE_PAINT_KEYS,",
    "  ...NATIVE_LAYOUT_KEYS,",
    "  ...NATIVE_MOTION_KEYS,",
    "]);",
    "",
  ].join("\n");
}
