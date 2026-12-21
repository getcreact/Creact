import type {Declaration} from "lightningcss";

import {KNOWN_PROPS, kebabToCamel} from "./prop-tables.js";
import {CUSTOM_TOKEN_EMITTERS} from "./token-properties.js";
import {TEXT_CUSTOM_TOKEN_EMITTERS} from "./white-space.js";
import {asObject} from "../values/lcss.js";
import {stripWhitespaceTokens} from "../values/tokens.js";
import type {CrEmitContext} from "../types.js";

type CrCustomDeclaration = Extract<Declaration, {property: "custom"}>;

function identOrNumber(token: unknown): string | number | null {
  const node = asObject(token);
  const inner = node?.type === "token" ? asObject(node.value) : null;
  if (inner?.type === "ident" && typeof inner.value === "string") return inner.value;

  if (inner?.type === "number" && typeof inner.value === "number") return inner.value;

  return null;
}

export function emitCustomProperty(declaration: CrCustomDeclaration, context: CrEmitContext): void {
  const name: unknown = declaration.value?.name;
  const tokens = declaration.value?.value;
  if (typeof name !== "string" || !Array.isArray(tokens)) return;

  if (name.startsWith("--")) {
    context.vars.set(name, tokens);

    return;
  }

  const tokenEmitter = CUSTOM_TOKEN_EMITTERS[name] ?? TEXT_CUSTOM_TOKEN_EMITTERS[name];
  if (tokenEmitter) {
    tokenEmitter(context, name, tokens);

    return;
  }

  const camel = kebabToCamel(name);
  if (!KNOWN_PROPS.has(camel)) {
    context.drop("unsupported-prop", name);

    return;
  }

  const meaningful = stripWhitespaceTokens(tokens);
  if (meaningful.length !== 1) {
    context.drop("unsupported-value", `${name}: complex value`);

    return;
  }

  const value = identOrNumber(meaningful[0]);
  if (value == null) {
    context.drop("unsupported-value", `${name}: cannot interpret value`);

    return;
  }

  context.out[camel] = value;
}
