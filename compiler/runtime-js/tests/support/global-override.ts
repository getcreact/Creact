const globals = globalThis as Record<string, unknown>;

export function withGlobal(name: string, value: unknown, run: () => void): void {
  const had = Object.getOwnPropertyDescriptor(globals, name);
  Object.defineProperty(globals, name, {value, configurable: true, writable: true});

  try {
    run();
  } finally {
    if (had) Object.defineProperty(globals, name, had);
    else delete globals[name];
  }
}
