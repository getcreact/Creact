import {inspect} from "./inspect.js";
import {hasOwn} from "./reflect.js";
import {BUILTIN, brand} from "../webidl/brand.js";

function tableCell(value: unknown): string {
  const keyCount = value !== null && typeof value === "object" && !Array.isArray(value) ? Object.keys(value).length : 0;

  return inspect(value, {depth: keyCount > 2 ? -1 : 0, maxArrayLength: 3, breakLength: Infinity});
}

function renderRow(row: readonly string[], widths: readonly number[]): string {
  const cells = row.map((cell, column) => cell + " ".repeat(widths[column] - cell.length));

  return `│ ${cells.join(" │ ")} │`;
}

function tableRows(columns: readonly (readonly string[])[], widths: number[]): string[][] {
  const rowCount = Math.max(...columns.map((column) => column.length));
  const rows: string[][] = [];
  for (let row = 0; row < rowCount; row++) {
    rows.push(
      columns.map((column, index) => {
        const cell = hasOwn(column, row) ? column[row] : "";
        widths[index] = Math.max(widths[index], cell.length);

        return cell;
      }),
    );
  }

  return rows;
}

function renderTable(head: readonly string[], columns: readonly (readonly string[])[]): string {
  const widths = head.map((title) => title.length);
  const rows = tableRows(columns, widths);
  const divider = widths.map((width) => "─".repeat(width + 2));
  const lines = [`┌${divider.join("┬")}┐`, renderRow(head, widths), `├${divider.join("┼")}┤`];
  for (const row of rows) lines.push(renderRow(row, widths));
  lines.push(`└${divider.join("┴")}┘`);

  return lines.join("\n");
}

function iterationTable(head: readonly string[], columns: readonly (readonly string[])[]): string {
  const indices = Array.from({length: columns[0].length}, (_, index) => tableCell(index));

  return renderTable(["(iteration index)", ...head], [indices, ...columns]);
}

function mapTable(map: Map<unknown, unknown>): string {
  const keys: string[] = [];
  const values: string[] = [];
  map.forEach((value, key) => {
    keys.push(tableCell(key));
    values.push(tableCell(value));
  });

  return iterationTable(["Key", "Values"], [keys, values]);
}

function setTable(set: Set<unknown>): string {
  const values: string[] = [];
  set.forEach((value) => {
    values.push(tableCell(value));
  });

  return iterationTable(["Values"], [values]);
}

function isPrimitive(value: unknown): boolean {
  return value === null || (typeof value !== "function" && typeof value !== "object");
}

function objectTable(data: object, properties: readonly string[] | undefined): string {
  const columns = new Map<string, string[]>();
  const primitives: string[] = [];
  let hasPrimitives = false;
  const indexKeys = Object.keys(data);
  indexKeys.forEach((indexKey, row) => {
    const item = (data as Record<string, unknown>)[indexKey];
    const primitive = isPrimitive(item);
    if (properties === undefined && primitive) {
      hasPrimitives = true;
      primitives[row] = tableCell(item);

      return;
    }

    for (const key of properties ?? Object.keys(item as object)) {
      const column = columns.get(key) ?? [];
      columns.set(key, column);
      const own = !primitive && hasOwn(item as object, key);
      column[row] = own ? tableCell((item as Record<string, unknown>)[key]) : "";
    }
  });
  const head = ["(index)", ...columns.keys()];
  const values = [indexKeys, ...columns.values()];
  if (hasPrimitives) {
    head.push("Values");
    values.push(primitives);
  }

  return renderTable(head, values);
}

export default function formatTable(data: unknown, properties?: readonly string[]): string | undefined {
  if (data === null || typeof data !== "object") return undefined;
  if (typeof brand(BUILTIN.mapSize, data) === "number") return mapTable(data as Map<unknown, unknown>);
  if (typeof brand(BUILTIN.setSize, data) === "number") return setTable(data as Set<unknown>);

  return objectTable(data, properties);
}
