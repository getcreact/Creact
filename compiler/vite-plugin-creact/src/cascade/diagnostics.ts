import path from "node:path";
import type {Logger} from "vite";

import {kebabToCamel} from "../emit/prop-tables.js";
import type {CrDiagnosticsOptions, CrDropCategory} from "../types.js";
import {dropSummary, pendingSummary} from "./finding-summary.js";
import {matcherFor} from "./ignore-patterns.js";
import {formatSite} from "./source-sites.js";
import type {CrFinding, CrFindingKind, CrSheetNote, CrSourceSite} from "./types.js";

type CrWhere = string | CrSourceSite;

const KIND_LABEL: Readonly<Record<CrFindingKind, string>> = {
  dropped: "dropped",
  approximated: "approximated",
  "not-implemented": "not implemented natively yet",
};

const DROPPED_MESSAGE = /\b(drop|ignor|never match|not applied|not supported|failed)/i;

export function resolveDiagnosticsOptions(value: CrDiagnosticsOptions["level"] | Partial<CrDiagnosticsOptions> | undefined): CrDiagnosticsOptions {
  const given = typeof value === "string" ? {level: value} : (value ?? {});

  return {
    level: given.level ?? "warn",
    ignore: [...(given.ignore ?? [])],
    overlay: given.overlay ?? true,
  };
}

function normalizedPath(file: string): string {
  return file.replace(/\\/g, "/");
}

function isOutside(relative: string): boolean {
  return relative === ".." || relative.startsWith(`..${path.sep}`) || path.isAbsolute(relative);
}

function toSite(where: CrWhere): CrSourceSite {
  return typeof where === "string" ? {file: where} : where;
}

function siteText({selector, declaration}: CrSourceSite): string {
  if (selector && declaration) return `${selector} { ${declaration} }`;

  return declaration || selector || "";
}

function locationKey({site, kind, subject, detail}: CrFinding): string {
  const where = `${site.file}:${site.line ?? ""}:${site.column ?? ""}`;
  const what = site.declaration ?? detail;

  return `${where}|${kind}|${subject ?? ""}|${what}`;
}

export class CrDiagnostics {
  logger: Logger | null = null;

  root = "";

  private readonly level: CrDiagnosticsOptions["level"];

  private readonly ignore: readonly ((facet: string) => boolean)[];

  private readonly printed = new Set<string>();

  private readonly current = new Map<string, {finding: CrFinding; ignored: boolean}>();

  constructor(options: CrDiagnosticsOptions) {
    this.level = options.level;
    this.ignore = options.ignore.map(matcherFor);
  }

  startBuild(): void {
    this.current.clear();
  }

  log(message: string): void {
    const line = `[creact] ${message}`;
    if (this.logger) this.logger.warn(line);
    else console.warn(line);
  }

  private error(message: string): void {
    const line = `[creact] ${message}`;
    if (this.logger) this.logger.error(line);
    else console.error(line);
  }

  warn(where: CrWhere, message: string): void {
    const dropped = DROPPED_MESSAGE.test(message);
    this.report({
      site: toSite(where),
      kind: dropped ? "dropped" : "approximated",
      category: dropped ? "unsupported-value" : null,
      detail: message,
    });
  }

  drop(where: CrWhere, category: CrDropCategory, detail: string): void {
    this.report({site: toSite(where), kind: "dropped", category, detail});
  }

  note(id: string, note: CrSheetNote): void {
    this.report({
      site: note.site ?? {file: id},
      kind: note.kind ?? (note.category ? "dropped" : "approximated"),
      category: note.category,
      detail: note.message,
      subject: note.subject,
    });
  }

  notImplemented(site: CrSourceSite, key: string, detail: string): void {
    this.report({site, kind: "not-implemented", category: null, detail, subject: key});
  }

  summary(): string | null {
    if (this.current.size === 0) return null;

    const findings = this.findings();
    const ignored = this.current.size - findings.length;
    const approximated = findings.filter((finding) => finding.kind === "approximated").length;
    const parts = [
      dropSummary(findings),
      pendingSummary(findings),
      approximated > 0 ? `${approximated} approximated` : null,
      ignored > 0 ? `${ignored} ignored by config` : null,
      this.level === "off" && findings.length > 0 ? "diagnostics are off: set diagnostics.level to warn to list each one" : null,
    ];

    return parts.filter((part) => part !== null).join("; ");
  }

  errorSummary(): string | null {
    if (this.level !== "error") return null;

    const count = this.findings().length;
    if (count === 0) return null;

    return `${count} unsupported style feature(s) with diagnostics.level "error". Fix them or add them to diagnostics.ignore.`;
  }

  private displayFile(file: string): string {
    if (!path.isAbsolute(file)) return normalizedPath(file);

    const relative = path.relative(this.root, file);

    return normalizedPath(isOutside(relative) ? file : relative);
  }

  private facets({site, kind, category, subject}: CrFinding): string[] {
    const facets: string[] = [kind];
    if (category) facets.push(category);

    if (subject) facets.push(subject);

    if (site.property) facets.push(site.property, kebabToCamel(site.property));

    if (site.selector) facets.push(site.selector);

    if (site.declaration) facets.push(site.declaration);

    facets.push(normalizedPath(site.file), this.displayFile(site.file));

    return facets;
  }

  private isIgnored(finding: CrFinding): boolean {
    if (this.ignore.length === 0) return false;

    const facets = this.facets(finding);

    return this.ignore.some((matches) => facets.some(matches));
  }

  private format({site, kind, category, detail}: CrFinding): string {
    const location = formatSite({...site, file: this.displayFile(site.file)});
    const what = siteText(site);
    const dropped = kind === "dropped";
    const tag = dropped && category ? ` [${category}]` : "";
    const message = dropped && /^[\w-]+$/.test(detail) ? `${detail} is not supported` : detail;

    return `${location}${what ? `  ${what}` : ""}  ${KIND_LABEL[kind]}: ${message}${tag}`;
  }

  private report(finding: CrFinding): void {
    const key = locationKey(finding);
    if (this.current.has(key)) return;

    const ignored = this.isIgnored(finding);
    this.current.set(key, {finding, ignored});
    if (ignored || this.level === "off" || this.printed.has(key)) return;

    this.printed.add(key);
    if (this.level === "error") this.error(this.format(finding));
    else this.log(this.format(finding));
  }

  private findings(): CrFinding[] {
    return [...this.current.values()].filter((entry) => !entry.ignored).map((entry) => entry.finding);
  }
}
