export default function isEngineHost(globals: object): boolean {
  return typeof (globals as {__cr_native?: unknown}).__cr_native === "object";
}
