import type {Declaration, DeclarationBlock, Rule, Selector} from "lightningcss";

import type {CrDropCategory} from "../types.js";
import {andConditions, isUnbounded} from "./conditions.js";
import {ignoredAtRuleNote} from "./ignored-at-rules.js";
import {joinLayer} from "./layers.js";
import {mediaCondition} from "./media-query.js";
import {matchedTargets} from "./matched-targets.js";
import {resolveNesting, unnested} from "./nesting.js";
import {propertyInitialTokens} from "./property-rule.js";
import {declarationEntries, keyframesName, locOf} from "./rule-values.js";
import type {CrSourceLocator} from "./source-locator.js";
import {supportsConditionHolds} from "./supports.js";
import type {CrCondition, CrDeclarationsOwner, CrKeyframesRule, CrMediaRule, CrNestedSelector, CrParsedSheet, CrRuleLoc, CrSheetEnv, CrSheetNote, CrSourceSite} from "./types.js";
import emConverterForRule from "../values/em-converter.js";

export interface CrScope {
  readonly condition: CrCondition;
  readonly layer: string;
  readonly parents: readonly CrNestedSelector[] | null;
  readonly parentSelector?: string;
  readonly starting: boolean;
}

interface CrRuleAt {
  readonly site: CrSourceSite;
  readonly loc?: CrRuleLoc;
}

const UNSUPPORTED_MEDIA_NOTE =
  "@media has an unsupported query that never matches (only width/height in px, rem or em, aspect-ratio, orientation, resolution, hover, any-hover, pointer, any-pointer and the prefers-*/forced-colors preferences)";

export class SheetBuilder {
  readonly sheet: CrParsedSheet;

  private anonymousLayers = 0;

  private at: CrRuleAt;

  constructor(
    id: string,
    private readonly env: CrSheetEnv,
    private readonly locator: CrSourceLocator,
  ) {
    this.sheet = {id, styles: [], keyframes: [], properties: [], layers: [], notes: []};
    this.at = {site: {file: id}};
  }

  note(message: string, category: CrDropCategory | null = null, extra: Partial<CrSheetNote> = {}): void {
    this.sheet.notes.push({message, category, site: this.at.site, ...extra});
  }

  noteParserProblem(message: string, loc: CrRuleLoc | undefined): void {
    this.note(message, "unsupported-rule", {site: this.locator.parserSite(loc)});
  }

  walk(rules: readonly Rule[], scope: CrScope): void {
    for (const rule of rules) {
      const outer = this.at;
      this.at = this.ruleAt(rule, scope) ?? outer;
      this.visit(rule, scope);
      this.at = outer;
    }
  }

  private ruleAt(rule: Rule, scope: CrScope): CrRuleAt | null {
    const loc = locOf(rule);
    if (!loc) return null;

    if (rule.type === "nested-declarations") {
      return {site: this.locator.nestedDeclarationsSite(loc, scope.parentSelector), loc};
    }

    return {site: this.locator.ruleSite(loc), loc};
  }

  private visit(rule: Rule, scope: CrScope): void {
    switch (rule.type) {
      case "style":
        this.enterStyle(rule.value.selectors, rule.value.declarations, rule.value.rules, scope);

        return;
      case "nested-declarations":
        if (scope.parents) {
          this.addStyle(scope.parents, rule.value.declarations, scope, "nested-declarations");
        }

        return;
      case "media":
        this.enterMedia(rule.value, scope);

        return;
      case "supports":
        if (supportsConditionHolds(rule.value.condition, this.env)) {
          this.walk(rule.value.rules, scope);
        }

        return;
      case "layer-block":
        this.enterLayer(rule.value.name, rule.value.rules, scope);

        return;
      case "layer-statement":
        for (const name of rule.value.names) this.declareLayer(scope.layer, name);

        return;
      case "starting-style":
        this.walk(rule.value.rules, {...scope, starting: true});

        return;
      case "keyframes":
        this.addKeyframes(rule.value, scope);

        return;
      case "property":
        this.addProperty(rule.value.name, rule.value.initialValue, rule.value.inherits);

        return;
      case "font-face":
        return;
      default:
        this.ignoreAtRule(rule);
    }
  }

  private ignoreAtRule(rule: Rule): void {
    if (rule.type === "ignored") return;

    const {reason, subject} = ignoredAtRuleNote(rule);
    this.note(reason, "unsupported-rule", {subject});
  }

  private enterMedia(value: CrMediaRule, scope: CrScope): void {
    const media = mediaCondition(value.query);
    if (media.unsupported) {
      this.note(UNSUPPORTED_MEDIA_NOTE, "unsupported-rule");
    }

    this.walk(value.rules, {...scope, condition: andConditions(scope.condition, media.condition)});
  }

  private declareLayer(parent: string, name: readonly string[]): string {
    const path = name.reduce(joinLayer, parent);
    this.sheet.layers.push(path);

    return path;
  }

  private enterLayer(name: string[] | null | undefined, rules: readonly Rule[], scope: CrScope): void {
    const parts = name ?? [`\u0000anonymous:${this.sheet.id}:${this.anonymousLayers++}`];
    const layer = this.declareLayer(scope.layer, parts);
    this.walk(rules, {...scope, layer});
  }

  private enterStyle(selectors: Selector[], block: DeclarationBlock | undefined, nested: readonly Rule[] | undefined, scope: CrScope): void {
    const resolved = scope.parents ? resolveNesting(scope.parents, selectors, this.env.variantPseudos) : unnested(selectors);
    this.addStyle(resolved, block, scope, "style");
    if (nested && nested.length > 0) {
      this.walk(nested, {...scope, parents: resolved, parentSelector: this.at.site.selector});
    }
  }

  private addStyle(selectors: readonly CrNestedSelector[], block: DeclarationBlock | undefined, scope: CrScope, owner: CrDeclarationsOwner): void {
    const normal = block?.declarations ?? [];
    const important = block?.importantDeclarations ?? [];
    if (normal.length + important.length === 0 || scope.condition.length === 0) return;

    this.registerSites(owner, [normal, important]);
    const all = [...normal, ...important];
    const matchScope = {starting: scope.starting, variantPseudos: this.env.variantPseudos};
    const targets = matchedTargets(selectors, all, matchScope, (message) => this.note(message, "unsupported-rule"));
    if (targets.length === 0) return;

    this.sheet.styles.push({
      targets,
      condition: scope.condition,
      layer: scope.layer,
      declarations: declarationEntries(normal, important),
      conv: emConverterForRule(all, this.env.conv),
      starting: scope.starting,
    });
  }

  private registerSites(owner: CrDeclarationsOwner, groups: readonly (readonly Declaration[])[]): void {
    const {site, loc} = this.at;
    this.locator.registerDeclarations(site, loc, groups, owner);
  }

  private addKeyframes(value: CrKeyframesRule, scope: CrScope): void {
    const name = keyframesName(value);
    if (!name || scope.condition.length === 0) return;

    if (!scope.condition.some(isUnbounded)) {
      this.note(`@keyframes ${name} inside @media is applied at every viewport size`);
    }

    this.sheet.keyframes.push({name, rule: value, layer: scope.layer});
  }

  private addProperty(name: string, initialValue: unknown, inherits: boolean): void {
    this.sheet.properties.push({name, initial: propertyInitialTokens(initialValue), inherits});
  }
}
