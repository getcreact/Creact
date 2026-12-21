import {installContextDependents} from "./context-dependents.js";
import installContextMatcher from "./style/install-context-matcher.js";

export function installSelectors(): void {
  installContextMatcher();
  installContextDependents();
}
