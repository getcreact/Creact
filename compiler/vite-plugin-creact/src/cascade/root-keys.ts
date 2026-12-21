import type {CrInheritedScope} from "./types.js";

export const ROOT_STYLE_KEYS: Readonly<Record<CrInheritedScope, string>> = {
  root: "&:root",
  body: "&body",
};

export const UNIVERSAL_STYLE_KEY = "&*";
