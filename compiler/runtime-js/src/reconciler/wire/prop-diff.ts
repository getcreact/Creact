export default function mergePropDiff(props: Record<string, unknown>, diff: Readonly<Record<string, unknown>>): void {
  for (const key in diff) {
    if (diff[key] === null) delete props[key];
    else props[key] = diff[key];
  }
}
