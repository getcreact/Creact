import type {GeneratedFile} from "../types.js";
import {internedTableInc, primitiveTypesInc, styleLimitsInc, wireLayoutHeader} from "./cpp.js";
import {assertWireLayout} from "./layout.js";
import {internedTableTs, opcodesTs, staticKeywordValuesTs, staticPropKeysTs, styleLimitsTs} from "./typescript.js";

export default function wireFiles(): GeneratedFile[] {
  assertWireLayout();

  return [
    {path: "compiler/runtime-js/src/reconciler/wire/interned-table.ts", content: internedTableTs()},
    {path: "compiler/runtime-js/src/reconciler/wire/static-prop-keys.ts", content: staticPropKeysTs()},
    {path: "compiler/runtime-js/src/reconciler/wire/static-keyword-values.ts", content: staticKeywordValuesTs()},
    {path: "compiler/runtime-js/src/reconciler/wire/opcodes.ts", content: opcodesTs()},
    {path: "runtime/src/protocol/interned_table.inc", content: internedTableInc()},
    {path: "runtime/src/protocol/primitive_types.inc", content: primitiveTypesInc()},
    {path: "compiler/vite-plugin-creact/src/emit/style-limits.ts", content: styleLimitsTs()},
    {path: "runtime/src/render/style/style_limits.inc", content: styleLimitsInc()},
    {path: "runtime/src/protocol/wire_layout.h", content: wireLayoutHeader()},
  ];
}
