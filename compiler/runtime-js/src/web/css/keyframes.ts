import {AXIS_EXPANSIONS} from "./property-tables.js";
import {cssPropertyName, formatValue} from "./values.js";

interface CrKeyframeStop {
  readonly offset?: number;
  readonly props?: Readonly<Record<string, unknown>>;
}

export type CrKeyframesTable = Record<string, {readonly stops?: readonly CrKeyframeStop[]}>;

function percent(offset: number): string {
  return `${(offset * 100).toFixed(4).replace(/\.?0+$/, "")}%`;
}

function stopDeclarations(props: Readonly<Record<string, unknown>>): string[] {
  const declarations: string[] = [];
  for (const key in props) {
    const value = formatValue(key, props[key]);
    if (value === null) continue;

    const targets = AXIS_EXPANSIONS[key] ?? [cssPropertyName(key)];
    for (const target of targets) declarations.push(`${target}: ${value};`);
  }

  return declarations;
}

function stopRule(stop: CrKeyframeStop): string | null {
  const declarations = stopDeclarations(stop.props ?? {});
  if (declarations.length === 0) return null;

  const offset = typeof stop.offset === "number" ? stop.offset : 0;

  return `  ${percent(offset)} { ${declarations.join(" ")} }`;
}

export function keyframesToCss(table: CrKeyframesTable): string {
  const chunks: string[] = [];
  for (const name of Object.keys(table)) {
    const stops = table[name]?.stops;
    const rules = Array.isArray(stops) ? stops.map(stopRule).filter((rule) => rule !== null) : [];
    if (rules.length > 0) chunks.push(`@keyframes ${name} {\n${rules.join("\n")}\n}`);
  }

  return chunks.join("\n");
}
