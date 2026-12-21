import type {CrDropCategory} from "../types.js";

export const DROP_CATEGORY_LABEL: Readonly<Record<CrDropCategory, string>> = {
  gradient: "gradients",
  shadow: "shadows",
  animation: "animations",
  transform: "transforms",
  filter: "filters",
  transition: "transitions",
  "unsupported-prop": "unsupported properties",
  "unsupported-value": "unsupported values",
  "unresolved-var": "unresolved variables",
  "unsupported-unit": "unsupported units",
  "unsupported-color": "unsupported colors",
  "unsupported-rule": "unsupported selectors or at-rules",
};

export const PROPERTY_DROP_CATEGORY: Readonly<Record<string, CrDropCategory>> = {
  "background-image": "gradient",
  "box-shadow": "shadow",
  "text-shadow": "shadow",
  filter: "filter",
  "backdrop-filter": "filter",
  transform: "transform",
};
