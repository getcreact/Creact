import {type ParserPlugin, parse} from "@babel/parser";
import type {NodePath} from "@babel/traverse";
import * as t from "@babel/types";

import traverse from "../babel-traverse.js";
import {ON_DEMAND_USES} from "./on-demand-globals.js";

type CrScanAst = ReturnType<typeof parse>;

const SCOPED_GLOBAL_NAMES = {
  intl: ["Intl"],
  fetch: ["fetch", "Headers", "Request", "Response"],
  websocket: ["WebSocket", "MessageEvent", "CloseEvent"],
} as const satisfies Readonly<Record<string, readonly string[]>>;

const SCOPED_METHOD_NAMES: Readonly<Record<string, readonly string[]>> = {
  intl: ["toLocaleString", "toLocaleDateString", "toLocaleTimeString", "toLocaleUpperCase", "toLocaleLowerCase", "localeCompare"],
};

type CrScopedGlobal = keyof typeof SCOPED_GLOBAL_NAMES;

const SCOPED_GLOBALS = Object.keys(SCOPED_GLOBAL_NAMES) as readonly CrScopedGlobal[];

const GLOBAL_OBJECTS: ReadonlySet<string> = new Set(["globalThis", "window", "self", "global"]);

const TS_FILE_RE = /\.[cm]?tsx?(?:$|\?)/;

const TSX_FILE_RE = /\.tsx(?:$|\?)/;

function gatesByName(table: Readonly<Record<string, readonly string[]>>): Map<string, string> {
  const gates = new Map<string, string>();
  for (const [gate, names] of Object.entries(table)) {
    for (const name of names) gates.set(name, gate);
  }

  return gates;
}

const GLOBAL_GATES = gatesByName(SCOPED_GLOBAL_NAMES);

const METHOD_GATES = gatesByName(SCOPED_METHOD_NAMES);

export function isScopedGlobal(name: string): boolean {
  return Object.hasOwn(SCOPED_GLOBAL_NAMES, name);
}

function parserPlugins(file: string): ParserPlugin[] {
  if (!TS_FILE_RE.test(file)) return ["jsx", "decorators-legacy"];

  return TSX_FILE_RE.test(file) ? ["typescript", "jsx", "decorators-legacy"] : ["typescript", "decorators-legacy"];
}

function parseForScan(code: string, file: string): CrScanAst | null {
  try {
    return parse(code, {
      sourceType: "unambiguous",
      allowReturnOutsideFunction: true,
      allowImportExportEverywhere: true,
      plugins: parserPlugins(file),
    });
  } catch {
    return null;
  }
}

function keyName(key: t.Node, computed: boolean): string | null {
  if (!computed && t.isIdentifier(key)) return key.name;

  if (t.isStringLiteral(key)) return key.value;

  if (t.isTemplateLiteral(key) && key.expressions.length === 0) return key.quasis[0]?.value.cooked ?? null;

  return null;
}

function isGlobalObject(path: NodePath, node: t.Node | null | undefined): boolean {
  return t.isIdentifier(node) && GLOBAL_OBJECTS.has(node.name) && !path.scope.getBinding(node.name);
}

function collectIdentifier(path: NodePath, used: Set<string>): void {
  const node = path.node;
  if (!t.isIdentifier(node)) return;

  const gate = GLOBAL_GATES.get(node.name);
  if (gate && !path.scope.getBinding(node.name)) used.add(gate);
}

function collectMember(path: NodePath<t.MemberExpression | t.OptionalMemberExpression>, used: Set<string>): void {
  const name = keyName(path.node.property, path.node.computed);
  if (name === null) return;

  const method = METHOD_GATES.get(name);
  if (method) used.add(method);

  const gate = GLOBAL_GATES.get(name);
  if (gate && isGlobalObject(path, path.node.object)) used.add(gate);
}

function collectDestructured(path: NodePath<t.VariableDeclarator>, used: Set<string>): void {
  const {id, init} = path.node;
  if (!t.isObjectPattern(id) || !isGlobalObject(path, init)) return;

  for (const property of id.properties) {
    if (!t.isObjectProperty(property)) continue;

    const name = keyName(property.key, property.computed);
    const gate = name === null ? undefined : GLOBAL_GATES.get(name);
    if (gate) used.add(gate);
  }
}

function collectByScope(ast: CrScanAst, used: Set<string>): void {
  traverse(ast, {
    TSType(path) {
      path.skip();
    },
    ReferencedIdentifier(path) {
      collectIdentifier(path, used);
    },
    MemberExpression(path) {
      collectMember(path, used);
    },
    OptionalMemberExpression(path) {
      collectMember(path, used);
    },
    VariableDeclarator(path) {
      collectDestructured(path, used);
    },
  });
}

function mayUseScopedGlobal(code: string, used: Set<string>): boolean {
  return SCOPED_GLOBALS.some((name) => !used.has(name) && ON_DEMAND_USES[name].test(code));
}

export function collectScopedUses(code: string, used: Set<string>, file: string): boolean {
  if (!mayUseScopedGlobal(code, used)) return true;

  const ast = parseForScan(code, file);
  if (!ast) return false;

  collectByScope(ast, used);

  return true;
}
