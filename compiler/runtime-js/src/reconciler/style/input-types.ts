export const NON_TEXT_INPUTS: ReadonlySet<string> = new Set(["checkbox", "radio", "range", "color", "file", "button", "submit", "reset", "image", "hidden"]);

export function isTextInputType(type: unknown): boolean {
  return !NON_TEXT_INPUTS.has(String(type ?? "").toLowerCase());
}
