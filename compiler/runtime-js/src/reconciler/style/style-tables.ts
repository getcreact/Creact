import {checkTableCanMatch, uaStyleTableOrEmpty} from "./context-matcher.js";
import {isCustomPropertyName, stripCustomPropertyPrefix} from "./custom-property.js";
import {allMediaTables} from "./media-tables.js";
import {containsVarCall} from "./vars.js";
import type {CrStyleObject, CrStyleTable} from "./types.js";

let cachedTable: CrStyleTable | null = null;

let cachedTableHasVars: boolean | null = null;

interface CrElementVarNames {
  readonly defined: ReadonlySet<string>;
  readonly local: ReadonlySet<string>;
}

let cachedElementVars: CrElementVarNames | null = null;

function loadStyleTable(): CrStyleTable {
  const table = globalThis.__cr_styles ?? {};
  checkTableCanMatch(table);

  return table;
}

export function getStyleTable(): CrStyleTable {
  cachedTable ??= loadStyleTable();

  return cachedTable;
}

function styleHasVar(style: CrStyleObject): boolean {
  for (const key in style) {
    const v = style[key];
    if (typeof v === "string" && containsVarCall(v)) return true;
  }

  return false;
}

export function allStyleTables(): CrStyleTable[] {
  return [getStyleTable(), ...allMediaTables()];
}

function tableHasVar(table: CrStyleTable): boolean {
  for (const key in table) if (styleHasVar(table[key])) return true;

  return false;
}

export function tableHasVars(): boolean {
  cachedTableHasVars ??= tableHasVar(uaStyleTableOrEmpty()) || allStyleTables().some(tableHasVar);

  return cachedTableHasVars;
}

function addEntryVarNames(entry: CrStyleObject, defined: Set<string>, local: Set<string>): void {
  for (const key in entry) if (isCustomPropertyName(key)) defined.add(stripCustomPropertyPrefix(key));
  const locals = entry._local;
  if (!Array.isArray(locals)) return;

  for (const name of locals) if (typeof name === "string") local.add(stripCustomPropertyPrefix(name));
}

function collectElementVars(): CrElementVarNames {
  const defined = new Set<string>();
  const local = new Set<string>();
  for (const table of allStyleTables()) {
    for (const key in table) addEntryVarNames(table[key], defined, local);
  }

  return {defined, local};
}

export function elementVarNames(): CrElementVarNames {
  cachedElementVars ??= collectElementVars();

  return cachedElementVars;
}

export function clearStyleTables(): void {
  cachedTable = null;
  cachedTableHasVars = null;
  cachedElementVars = null;
}
