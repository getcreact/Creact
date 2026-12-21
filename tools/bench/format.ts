export const MISSING = "-";
const MEGABYTE = 1024 * 1024;
const KILOBYTE = 1024;

export function formatGrid(rows: readonly (readonly string[])[]): string {
  const widths: number[] = [];
  for (const row of rows) {
    row.forEach((cell, i) => {
      widths[i] = Math.max(widths[i] ?? 0, cell.length);
    });
  }

  return rows
    .map((row) => row.map((cell, i) => (i === row.length - 1 ? cell : cell.padEnd(widths[i] ?? 0))))
    .map((cells) => `${cells.join("  ")}\n`)
    .join("");
}

export function percentChange(base: number | null, top: number | null): string {
  if (base === null || top === null) return MISSING;

  if (base === 0) return top === 0 ? "0%" : MISSING;

  const change = ((top - base) / base) * 100;
  const sign = change > 0 ? "+" : "";

  return `${sign}${change.toFixed(1)}%`;
}

export function milliseconds(value: number | null): string {
  return value === null ? MISSING : value.toFixed(2);
}

export function megabytes(bytes: number | null): string {
  return bytes === null ? MISSING : (bytes / MEGABYTE).toFixed(1);
}

export function kilobytes(bytes: number | null): string {
  return bytes === null ? MISSING : (bytes / KILOBYTE).toFixed(1);
}
