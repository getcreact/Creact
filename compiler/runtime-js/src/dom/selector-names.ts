import type {CrNthTest} from "../reconciler/style/types.js";

export const STATES: ReadonlySet<string> = new Set([
  "hover",
  "active",
  "focus",
  "focus-visible",
  "focus-within",
  "disabled",
  "enabled",
  "checked",
  "indeterminate",
  "read-only",
  "read-write",
  "required",
  "optional",
  "placeholder-shown",
  "link",
  "any-link",
  "open",
  "closed",
  "valid",
  "invalid",
  "user-valid",
  "user-invalid",
]);

export const STRUCTURAL: ReadonlySet<string> = new Set(["first-child", "last-child", "only-child", "first-of-type", "last-of-type", "only-of-type", "empty"]);

export const NTH: Readonly<Record<string, CrNthTest["nth"]>> = {
  "nth-child": "child",
  "nth-last-child": "last-child",
  "nth-of-type": "of-type",
  "nth-last-of-type": "last-of-type",
};

export const NEVER: ReadonlySet<string> = new Set([
  "visited",
  "target",
  "target-within",
  "fullscreen",
  "modal",
  "autofill",
  "playing",
  "paused",
  "defined",
  "before",
  "after",
  "placeholder",
  "selection",
]);

export const NEVER_FUNCTIONS: ReadonlySet<string> = new Set(["lang", "dir", "host", "state"]);

export const ANY_FUNCTIONS: ReadonlySet<string> = new Set(["is", "where", "matches", "-webkit-any"]);

export const ROOT_TAGS: ReadonlySet<string> = new Set(["html", "body"]);

export const ATTR_OPS: ReadonlySet<string> = new Set(["=", "~=", "|=", "^=", "$=", "*="]);
