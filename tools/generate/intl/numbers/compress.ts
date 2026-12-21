import fail from "./fail.ts";
import type {CompactLists, CompressedNumberData, NumberData} from "./types.ts";
import {CURRENCIES, UNITS} from "./vocabulary.ts";

export function dedupeWidths([long, short]: readonly string[]): string[] {
  return short === long ? [long] : [long, short];
}

function dedupeEachWidths(record: Readonly<Record<string, readonly string[]>>): Record<string, string[]> {
  return Object.fromEntries(Object.entries(record).map(([key, specs]) => [key, dedupeWidths(specs)]));
}

function widenZeros(spec: string): string {
  return spec.replace(/0+/g, "$&0");
}

function compressCompact(specs: readonly string[]): string[] {
  const list = [...specs];
  for (let i = list.length - 1; i > 0; i--) {
    if (list[i] !== "" && list[i] !== "=" && list[i] === widenZeros(list[i - 1])) list[i] = "^";
  }
  while (list.at(-1) === "" || list.at(-1) === "^") list.pop();

  return list;
}

function compressCompactLists({s, l, c}: CompactLists): CompactLists {
  const short = compressCompact(s);
  const long = compressCompact(l.map((spec, i) => (spec !== "" && spec === s[i] ? "=" : spec)));
  while (long.length > short.length && long.at(-1) === "=") long.pop();

  return {s: short, l: long, c: compressCompact(c)};
}

function compressCurrency(code: string, entry: readonly string[]): string[] {
  const compressed = [...entry];
  if (compressed[2] === code) compressed.pop();
  if (compressed[0] === code) compressed[0] = "";
  while (compressed.at(-1) === "") compressed.pop();

  return compressed;
}

function joinFields(fields: readonly string[]): string {
  if (fields.some((field) => field.includes("~"))) fail(`"~" in ${fields}`);

  return fields.join("~");
}

export function compress(data: NumberData): CompressedNumberData {
  return {
    sym: data.sym,
    grp: data.grp,
    pat: data.pat,
    rng: data.rng,
    cmp: compressCompactLists(data.cmp),
    cur: CURRENCIES.map((code) => joinFields(compressCurrency(code, data.cur[code]))),
    cun: data.cun,
    unit: UNITS.map((unit) => joinFields(dedupeWidths(data.unit[unit]))),
    per: dedupeWidths(data.per),
    perUnit: dedupeEachWidths(data.perUnit),
    cmpd: dedupeEachWidths(data.cmpd),
  };
}
