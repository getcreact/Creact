import {transform as lcssTransform} from "lightningcss";
import type {Declaration} from "lightningcss";

import {lcssColorToHex} from "./color.js";
import type {CrProbedRule} from "./types.js";

const PROBE_FILENAME = "creact-declaration-probe.css";

export function probeStyleRules(css: string): CrProbedRule[] | null {
  const rules: CrProbedRule[] = [];
  try {
    lcssTransform({
      filename: PROBE_FILENAME,
      code: Buffer.from(css),
      visitor: {
        Rule: {
          style: (rule) => {
            rules.push({
              selectors: rule.value.selectors,
              declarations: rule.value.declarations?.declarations ?? [],
            });

            return undefined;
          },
        },
      },
    });
  } catch {
    return null;
  }

  return rules;
}

export function parseDeclaration(property: string, value: string): Declaration | null {
  const declarations = probeStyleRules(`.__cr_probe{${property}:${value}}`)?.flatMap((rule) => rule.declarations);

  return declarations?.length === 1 ? (declarations[0] ?? null) : null;
}

export function parseColorText(text: string): string | null {
  const declaration = parseDeclaration("color", text);

  return declaration?.property === "color" ? lcssColorToHex(declaration.value) : null;
}
