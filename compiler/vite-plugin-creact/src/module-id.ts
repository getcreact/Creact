export const SCRIPT_FILE_RE = /\.[cm]?[jt]sx?$/;

const JSX_FILE_RE = /\.[jt]sx$/;

export function cleanModuleId(id: string): string {
  return id.replace(/[?#].*$/s, "");
}

export function isScriptModule(id: string): boolean {
  return SCRIPT_FILE_RE.test(cleanModuleId(id));
}

export function isJsxModule(id: string): boolean {
  return JSX_FILE_RE.test(cleanModuleId(id));
}
