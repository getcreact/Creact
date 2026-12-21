import type {CrStyleTable} from "../../src/types";

function entryWithWidth(styles: CrStyleTable, width: number): Record<string, unknown> | undefined {
  return Object.values(styles).find((entry) => entry.width === width);
}

export function whenOfWidth(styles: CrStyleTable, width: number): unknown {
  return entryWithWidth(styles, width)?._when;
}

export function rankOfWidth(styles: CrStyleTable, width: number): unknown {
  return entryWithWidth(styles, width)?._rank;
}
