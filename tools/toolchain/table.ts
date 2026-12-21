import type {Check} from "./check.js";

const HEAD = ["CHECK", "STATUS", "DETAIL"];

const MAX_DETAIL_WIDTH = 60;

function columnWidths(rows: readonly (readonly string[])[]): number[] {
  const widths = HEAD.map((heading, column) => Math.max(heading.length, ...rows.map((row) => (row[column] ?? "").length)));
  widths[2] = Math.min(widths[2] ?? 0, MAX_DETAIL_WIDTH);

  return widths;
}

function fitCell(cell: string, width: number): string {
  return cell.length > width ? `...${cell.slice(cell.length - width + 3)}` : cell;
}

function renderRow(cells: readonly string[], widths: readonly number[]): string {
  return cells
    .map((cell, i) => {
      const text = fitCell(cell, widths[i] ?? 0);

      return i === cells.length - 1 ? text : text.padEnd(widths[i] ?? 0);
    })
    .join("  ")
    .trimEnd();
}

export default function renderTable(checks: readonly Check[]): string[] {
  const rows = checks.map((check) => [check.name, check.status, check.detail]);
  const widths = columnWidths(rows);
  const rule = widths.map((width) => "-".repeat(width)).join("  ");

  return [renderRow(HEAD, widths), rule, ...rows.map((row) => renderRow(row, widths))];
}
