import type {Rule} from "lightningcss";

const IGNORED_AT_RULES: ReadonlyMap<string, string> = new Map([
  ["container", "@container rules are not applied (no container queries at runtime)"],
  ["scope", "@scope rules are not applied (no scoped selectors at runtime)"],
  ["import", "@import was not inlined by the bundler, so its rules are missing"],
  ["page", "@page rules are not applied (no paged media)"],
  ["counter-style", "@counter-style rules are not applied (no list markers at runtime)"],
  ["font-palette-values", "@font-palette-values rules are not applied"],
  ["font-feature-values", "@font-feature-values rules are not applied"],
  ["namespace", "@namespace rules are not applied"],
  ["viewport", "@viewport rules are not applied"],
  ["view-transition", "@view-transition rules are not applied (no view transitions at runtime)"],
  ["position-try", "@position-try rules are not applied (no anchor positioning at runtime)"],
  ["custom-media", "@custom-media rules are not applied"],
  ["moz-document", "@-moz-document rules are not applied"],
]);

const WRITTEN_AT_RULE_NAMES: ReadonlyMap<string, string> = new Map([["moz-document", "-moz-document"]]);

function atRuleName(rule: Rule): string {
  const name = rule.type === "unknown" ? rule.value.name : rule.type;

  return WRITTEN_AT_RULE_NAMES.get(name) ?? name;
}

export function ignoredAtRuleNote(rule: Rule): {reason: string; subject: string} {
  const name = atRuleName(rule);

  return {reason: IGNORED_AT_RULES.get(rule.type) ?? `@${name} rules are not supported, the rule is ignored`, subject: `@${name}`};
}
