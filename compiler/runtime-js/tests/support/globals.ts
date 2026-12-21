const HOST_GLOBALS = ["__cr_engine", "__cr_input", "__cr_native", "__cr_host", "__cr_styles", "__cr_styles_mq", "__cr_vars", "__cr_viewport", "__cr_force_json"] as const;

type HostGlobalName = (typeof HOST_GLOBALS)[number];

type HostGlobals = Partial<Record<HostGlobalName, unknown>>;

export const hostGlobals = globalThis as unknown as HostGlobals;

export function clearHostGlobals(...names: HostGlobalName[]): void {
  for (const key of names.length > 0 ? names : HOST_GLOBALS) delete hostGlobals[key];
}

export function setHostGlobals(values: HostGlobals): void {
  clearHostGlobals();
  Object.assign(hostGlobals, values);
}

export function saveHostGlobals(...names: HostGlobalName[]): () => void {
  const saved = names.map((name) => [name, hostGlobals[name]] as const);

  return () => {
    for (const [name, value] of saved) {
      if (value === undefined) delete hostGlobals[name];
      else hostGlobals[name] = value;
    }
  };
}
