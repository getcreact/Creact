import {type Rule, transform} from "lightningcss";

import {ALWAYS} from "./conditions.js";
import {UNLAYERED} from "./layers.js";
import {SheetBuilder} from "./sheet-builder.js";
import {CrSourceLocator} from "./source-locator.js";
import {rewriteSystemValues} from "./system-values.js";
import type {CrParsedSheet, CrRuleLoc, CrSheetEnv} from "./types.js";

interface CrParseWarning {
  readonly message: string;
  readonly type?: string;
  readonly loc?: CrRuleLoc;
}

interface CrParsedRules {
  readonly rules: readonly Rule[];
  readonly warnings: readonly CrParseWarning[];
}

interface CrParseFailure {
  readonly message: string;
  readonly loc?: CrRuleLoc;
}

function parseRules(source: string, id: string): CrParsedRules {
  let rules: Rule[] = [];
  const result = transform({
    filename: id,
    code: Buffer.from(source),
    errorRecovery: true,
    visitor: {
      StyleSheet(stylesheet) {
        rules = stylesheet.rules;

        return undefined;
      },
    },
  });

  return {rules, warnings: result.warnings as CrParseWarning[]};
}

function parseFailure(error: unknown): CrParseFailure {
  if (typeof error !== "object" || error === null) return {message: String(error)};

  const {message, loc} = error as {message?: unknown; loc?: CrRuleLoc};

  return {message: String(message ?? error), loc};
}

function parsedRules(builder: SheetBuilder, code: string, id: string): CrParsedRules | null {
  try {
    return parseRules(code, id);
  } catch (error) {
    const failure = parseFailure(error);
    builder.noteParserProblem(`failed to parse CSS: ${failure.message}`, failure.loc);

    return null;
  }
}

function noteParserWarnings(builder: SheetBuilder, warnings: readonly CrParseWarning[]): void {
  for (const warning of warnings) {
    if (warning.type === "AtRuleInvalid") continue;

    builder.noteParserProblem(`invalid CSS skipped by the parser: ${warning.message}`, warning.loc);
  }
}

export function parseSheet(source: string, id: string, env: CrSheetEnv): CrParsedSheet {
  const rewrite = rewriteSystemValues(source);
  const builder = new SheetBuilder(id, env, new CrSourceLocator(id, source, rewrite));
  const parsed = parsedRules(builder, rewrite.code, id);
  if (parsed) {
    noteParserWarnings(builder, parsed.warnings);
    builder.walk(parsed.rules, {
      condition: ALWAYS,
      layer: UNLAYERED,
      parents: null,
      starting: false,
    });
  }

  return builder.sheet;
}
