const WINDOW_ALIASES = ["self", "top", "parent", "frames"] as const;

export default function installWindowAliases(globals: object): void {
  const target = globals as Record<string, unknown>;
  for (const name of WINDOW_ALIASES) if (target[name] === undefined) target[name] = globals;
}
