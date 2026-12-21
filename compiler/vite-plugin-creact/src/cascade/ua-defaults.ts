import type {Declaration} from "lightningcss";

import {cssWideKeywordDeclaration} from "../emit/css-wide-keywords.js";

const UA_PROPS: ReadonlySet<string> = new Set([
  "fontSize",
  "fontWeight",
  "fontStyle",
  "fontFamily",
  "color",
  "backgroundColor",
  "whiteSpace",
  "textDecorationLine",
  "cursor",
  "display",
  "alignSelf",
  "position",
  "left",
  "top",
  "right",
  "bottom",
  "translate",
  "maxWidth",
  "maxHeight",
  "overflow",
  "boxShadow",
  "pointerEvents",
  "width",
  "height",
  "opacity",
  "transform",
  "flexDirection",
  "flexGrow",
  "flexShrink",
  "alignItems",
  "justifyContent",
  "gap",
  "textAlign",
  "overflowY",
]);

const UA_PREFIXES = ["margin", "border", "padding"] as const;

const UA_ROLLBACK_KEYWORDS: ReadonlySet<string> = new Set(["revert", "revert-layer"]);

export function hasUaDefault(prop: string): boolean {
  return UA_PROPS.has(prop) || UA_PREFIXES.some((prefix) => prop.startsWith(prefix));
}

export function cssWideKeyword(declaration: Declaration): string | undefined {
  return cssWideKeywordDeclaration(declaration)?.keyword;
}

export function isUaRollback(keyword: string | undefined): boolean {
  return keyword !== undefined && UA_ROLLBACK_KEYWORDS.has(keyword);
}
