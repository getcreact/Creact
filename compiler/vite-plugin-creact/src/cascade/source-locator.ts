import type {Declaration} from "lightningcss";

import {declarationProperty, rememberDeclarationSite} from "./source-sites.js";
import {blankNestedBlocks, collapsedText, findProperty, firstMatchFrom, lineIndexAt, lineStartsOf, maskCommentsAndStrings, previousDelimiter} from "./source-text.js";
import {type CrRewrite, type CrSourceEdit, originalOffset} from "./system-values.js";
import type {CrDeclarationsOwner, CrRuleLoc, CrSourceSite} from "./types.js";

interface CrBlock {
  readonly start: number;
  readonly end: number;
  readonly topLevel: string;
}

interface CrPosition {
  readonly line: number;
  readonly column: number;
}

type CrDeclarationGroups = readonly (readonly Declaration[])[];

function registerWithoutLocation(site: CrSourceSite, groups: CrDeclarationGroups): void {
  for (const group of groups) for (const declaration of group) rememberDeclarationSite(declaration, site);
}

export class CrSourceLocator {
  private readonly masked: string;

  private readonly lineStarts: readonly number[];

  private readonly parsedLineStarts: readonly number[];

  private readonly parsedLength: number;

  private readonly edits: readonly CrSourceEdit[];

  constructor(
    private readonly file: string,
    private readonly source: string,
    parsed: CrRewrite = {code: source, edits: []},
  ) {
    this.masked = maskCommentsAndStrings(source);
    this.lineStarts = lineStartsOf(source);
    this.parsedLineStarts = parsed.edits.length === 0 ? this.lineStarts : lineStartsOf(parsed.code);
    this.parsedLength = parsed.code.length;
    this.edits = parsed.edits;
  }

  parserSite(loc: CrRuleLoc | undefined): CrSourceSite {
    if (!loc) return {file: this.file};

    const offset = this.offsetOf({line: loc.line - 1, column: loc.column});

    return {file: this.file, ...this.position(offset)};
  }

  ruleSite(loc: CrRuleLoc): CrSourceSite {
    const offset = this.offsetOf(loc);
    const end = firstMatchFrom(/[{;]/g, this.masked, offset, this.source.length);
    const prelude = collapsedText(this.source.slice(offset, end));

    return {file: this.file, ...this.position(offset), selector: prelude || undefined};
  }

  nestedDeclarationsSite(loc: CrRuleLoc, selector: string | undefined): CrSourceSite {
    const start = this.declarationRunStart(this.offsetOf(loc));

    return {file: this.file, ...this.position(start), selector};
  }

  registerDeclarations(site: CrSourceSite, loc: CrRuleLoc | undefined, groups: CrDeclarationGroups, owner: CrDeclarationsOwner): void {
    if (!loc) {
      registerWithoutLocation(site, groups);

      return;
    }

    const block = owner === "nested-declarations" ? this.declarationRunAt(loc) : this.blockAt(loc);
    const taken = new Set<number>();
    for (const group of groups) this.registerGroup(site, block, group, taken);
  }

  private offsetOf(loc: CrRuleLoc): number {
    const start = this.parsedLineStarts[loc.line] ?? this.parsedLength;
    const parsedOffset = Math.min(start + Math.max(loc.column - 1, 0), this.parsedLength);

    return originalOffset(this.edits, parsedOffset);
  }

  private position(offset: number): CrPosition {
    const line = lineIndexAt(this.lineStarts, offset);

    return {line: line + 1, column: offset - (this.lineStarts[line] ?? 0) + 1};
  }

  private blockRange(offset: number): [start: number, end: number] {
    const open = this.masked.indexOf("{", offset);
    if (open < 0) return [offset, offset];

    let depth = 0;
    for (let index = open; index < this.masked.length; index++) {
      const char = this.masked[index];
      if (char === "{") depth++;
      else if (char === "}" && --depth === 0) return [open + 1, index];
    }

    return [open + 1, this.masked.length];
  }

  private declarationAt(offset: number, end: number): string {
    let index = offset;
    let depth = 0;
    for (; index < end; index++) {
      const char = this.masked[index];
      if (char === "(") depth++;
      else if (char === ")") depth--;
      else if (depth <= 0 && (char === ";" || char === "{" || char === "}")) break;
    }

    return collapsedText(this.source.slice(offset, index));
  }

  private blockAt(loc: CrRuleLoc): CrBlock {
    const [start, end] = this.blockRange(this.offsetOf(loc));

    return {start, end, topLevel: blankNestedBlocks(this.masked.slice(start, end))};
  }

  private declarationRunStart(offset: number): number {
    return firstMatchFrom(/\S/g, this.masked, previousDelimiter(this.masked, offset) + 1, offset);
  }

  private declarationRunAt(loc: CrRuleLoc): CrBlock {
    const offset = this.offsetOf(loc);
    const start = this.declarationRunStart(offset);
    const end = firstMatchFrom(/[{}]/g, this.masked, offset, this.masked.length);

    return {start, end, topLevel: this.masked.slice(start, end)};
  }

  private locatedSite(site: CrSourceSite, property: string, offset: number, end: number): CrSourceSite {
    return {
      ...site,
      ...this.position(offset),
      property,
      declaration: this.declarationAt(offset, end),
    };
  }

  private registerGroup(site: CrSourceSite, block: CrBlock, group: readonly Declaration[], taken: Set<number>): void {
    let cursor = 0;
    for (const declaration of group) {
      const property = declarationProperty(declaration);
      const found = findProperty(block.topLevel, property, cursor, taken);
      if (found === null) {
        rememberDeclarationSite(declaration, {...site, property});
        continue;
      }

      taken.add(found);
      cursor = found + property.length;
      rememberDeclarationSite(declaration, this.locatedSite(site, property, block.start + found, block.end));
    }
  }
}
