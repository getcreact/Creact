import {type CrFeature, SYSTEM_VALUE} from "./on-demand-features.js";
import type {CrCompiledStylesView, CrCompiledTable} from "./types.js";

const ROOT_RULE_KEYS = ["&:root", "&body"];

function hasContextRule(table: CrCompiledTable): boolean {
  return Object.values(table).some((entry) => entry._when !== undefined);
}

function hasRootRule(table: CrCompiledTable): boolean {
  return ROOT_RULE_KEYS.some((key) => key in table);
}

function readsSystemValue(compiled: CrCompiledStylesView): boolean {
  return SYSTEM_VALUE.test(JSON.stringify(compiled));
}

export function styleFeaturesOf(compiled: CrCompiledStylesView): CrFeature[] {
  const mediaTables = Object.values(compiled.mq);
  const tables = [compiled.styles, ...mediaTables];
  const features: CrFeature[] = [];
  if (mediaTables.length > 0) features.push("mediaqueries");
  if (tables.some(hasContextRule)) features.push("selectors");
  if (readsSystemValue(compiled)) features.push("systemvalues");
  if (tables.some(hasRootRule)) features.push("rootstyles");

  return features;
}
