import type {Declaration} from "lightningcss";

import type {CrSourceSite} from "./types.js";

const DECLARATION_SITES = new WeakMap<object, CrSourceSite>();

export function declarationProperty(declaration: Declaration): string {
  if (declaration.property === "unparsed") return String(declaration.value.propertyId.property);

  if (declaration.property === "custom") return declaration.value.name;

  return declaration.property;
}

export function declarationSite(declaration: Declaration, file: string): CrSourceSite {
  return DECLARATION_SITES.get(declaration) ?? {file, property: declarationProperty(declaration)};
}

export function rememberDeclarationSite(declaration: Declaration, site: CrSourceSite): void {
  DECLARATION_SITES.set(declaration, site);
}

export function formatSite(site: CrSourceSite): string {
  if (site.line === undefined) return site.file;

  return `${site.file}:${site.line}:${site.column ?? 1}`;
}
