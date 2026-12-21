export function tsStringArray(name: string, items: readonly string[], {exported}: {exported: boolean}): string {
  const body = items.map((item) => `  ${JSON.stringify(item)},`).join("\n");

  return `${exported ? "export " : ""}const ${name}: readonly string[] = [\n${body}\n];`;
}

export function hex(value: number): string {
  return `0x${value.toString(16)}`;
}
