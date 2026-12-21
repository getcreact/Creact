import {setRootRules} from "../root-style.js";
import {CrCascadeMerge, type CrClassStyle} from "./class-cascade.js";
import {getMatchingMediaTables} from "./media-tables.js";
import {getStyleTable} from "./style-tables.js";
import type {CrStyleObject} from "./types.js";
import coerceCssValue from "./value-coercion.js";
import {containsVarCall} from "./vars.js";

enum RootSelector {
  Root = "&:root",
  Body = "&body",
}

function cascadeOf(key: string): CrClassStyle {
  const merge = new CrCascadeMerge();
  for (const table of [getStyleTable(), ...getMatchingMediaTables()]) merge.add(table[key]);

  return merge.result();
}

function resolveVars(style: CrStyleObject): CrStyleObject {
  const out: CrStyleObject = {};
  for (const key in style) {
    const value = style[key];
    const needsResolving = typeof value === "string" && containsVarCall(value);
    if (!needsResolving) {
      out[key] = value;
      continue;
    }

    const resolved = coerceCssValue(key, value);
    if (resolved !== undefined) out[key] = resolved;
  }

  return out;
}

export function rootContainerStyle(): CrStyleObject {
  const root = cascadeOf(RootSelector.Root);
  const body = cascadeOf(RootSelector.Body);

  return resolveVars({
    ...root.normal,
    ...body.normal,
    ...root.important,
    ...body.important,
  });
}

export function installRootStyles(): void {
  setRootRules(rootContainerStyle);
}
