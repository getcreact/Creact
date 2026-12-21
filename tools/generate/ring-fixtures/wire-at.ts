export default function wireAt(wires: readonly number[], index: number): number {
  const wire = wires[index];
  if (wire === undefined) throw new Error(`ring-fixtures: no wire at index ${index}`);

  return wire;
}
