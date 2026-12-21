export function flag(args: readonly string[], name: string): boolean {
  return args.includes(`--${name}`);
}

export function option(args: readonly string[], name: string): string | undefined {
  const inline = args.find((arg) => arg.startsWith(`--${name}=`));
  if (inline) return inline.slice(name.length + 3);

  const index = args.indexOf(`--${name}`);

  return index >= 0 ? args[index + 1] : undefined;
}

export function positionals(args: readonly string[], valueOptions: readonly string[] = []): string[] {
  return args.filter((arg, i) => !arg.startsWith("-") && !valueOptions.some((name) => args[i - 1] === `--${name}`));
}
