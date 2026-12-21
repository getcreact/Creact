import {extract} from "./extract";

export interface CrDeclarationResult {
  readonly style: Record<string, unknown>;
  readonly diagnostics: readonly string[];
}

const DIAGNOSTIC_PATTERN = /(dropped|approximated): .*$/;

export function diagnosticOf(warning: string): string {
  return DIAGNOSTIC_PATTERN.exec(warning)?.[0] ?? warning;
}

export function diagnosticsOf(warnings: readonly string[]): string[] {
  return warnings.map(diagnosticOf);
}

export function compileCss(css: string, key = "x"): CrDeclarationResult {
  const result = extract(css);

  return {style: result.styles[key] ?? {}, diagnostics: diagnosticsOf(result.warnings)};
}

export function compileDeclarations(declarations: string): CrDeclarationResult {
  return compileCss(`.x{${declarations}}`);
}
