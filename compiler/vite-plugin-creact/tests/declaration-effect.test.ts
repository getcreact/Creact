import {describe, expect, test} from "bun:test";
import type {Declaration} from "lightningcss";

import {CrDeclarationEmitter} from "../src/cascade/declaration-effect";
import {CrDiagnostics} from "../src/cascade/diagnostics";
import type {CrVarTable} from "../src/types";
import {parseDeclaration} from "../src/values/declaration-parser";
import {captureLogger} from "./support/logger";

const CONVERSION = {rootFontSizePx: 16, emFontSizePx: 16, viewportWidth: 1280, viewportHeight: 720};

function emitterWithLog() {
  const lines: string[] = [];
  const diagnostics = new CrDiagnostics({level: "warn", ignore: [], overlay: true});
  diagnostics.logger = captureLogger((_level, message) => lines.push(message));
  const emitter = new CrDeclarationEmitter(diagnostics, () => false);

  return {emitter, diagnostics, lines};
}

function parsed(property: string, value: string): Declaration {
  const declaration = parseDeclaration(property, value);
  if (declaration == null) throw new Error(`cannot parse ${property}: ${value}`);

  return declaration;
}

function request(property: string, value: string, vars: CrVarTable = new Map()) {
  return {decl: parsed(property, value), starting: false, fileId: "a.css", conv: CONVERSION, vars, isDeferred: () => false};
}

function setVariable(vars: CrVarTable, name: string, value: string): void {
  const declaration = parsed(name, value);
  if (declaration.property !== "custom") throw new Error(`${name} is not a custom property`);
  vars.set(name, declaration.value.value);
}

describe("CrDeclarationEmitter.effect", () => {
  test("a shorthand resets the keys of its family it does not set", () => {
    const {emitter} = emitterWithLog();

    expect(Object.fromEntries(emitter.effect(request("gap", "4px")))).toEqual({
      gap: 4,
      rowGap: null,
      columnGap: null,
    });
  });

  test("under @starting-style every key is prefixed, resets included", () => {
    const {emitter} = emitterWithLog();

    expect(Object.fromEntries(emitter.effect({...request("gap", "4px"), starting: true}))).toEqual({
      "starting:gap": 4,
      "starting:rowGap": null,
      "starting:columnGap": null,
    });
  });

  test("a declaration that emits nothing has no effect and is reported at its property", () => {
    const {emitter, lines} = emitterWithLog();

    expect(emitter.effect(request("float", "left")).size).toBe(0);
    expect(lines).toEqual(["[creact] a.css  dropped: float is not supported [unsupported-prop]"]);
  });

  test("a drop is recorded once when the declaration is emitted for a second var table", () => {
    const {emitter, diagnostics, lines} = emitterWithLog();
    const first = request("float", "left");
    emitter.effect(first);
    emitter.effect({...first, vars: new Map()});

    expect(lines).toHaveLength(1);
    expect(diagnostics.summary()).toBe("dropped 1 unsupported features (1 unsupported properties)");
  });

  test("the output is reused for the same var table", () => {
    const {emitter} = emitterWithLog();
    const vars: CrVarTable = new Map();
    setVariable(vars, "--w", "1px");
    const width = request("width", "var(--w)", vars);
    emitter.effect(width);
    setVariable(vars, "--w", "2px");

    expect(Object.fromEntries(emitter.effect(width))).toEqual({width: 1});
  });

  test("another var table emits the declaration again", () => {
    const {emitter} = emitterWithLog();
    const vars: CrVarTable = new Map();
    setVariable(vars, "--w", "1px");
    const width = request("width", "var(--w)", vars);
    emitter.effect(width);
    setVariable(vars, "--w", "2px");

    expect(Object.fromEntries(emitter.effect({...width, vars: new Map(vars)}))).toEqual({width: 2});
  });
});
