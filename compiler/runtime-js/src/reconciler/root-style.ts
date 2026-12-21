import {engineOrNull, flushCommands, opSetProps} from "./host-ops.js";
import {shallowDiff} from "./host-props.js";
import {reportMissingFeature} from "./features.js";
import type {CrRootContainer} from "./instance-types.js";
import {subscribeStyleChanges} from "./style/invalidation.js";
import {allStyleTables} from "./style/style-tables.js";
import type {CrStyleObject} from "./style/types.js";

export const ROOT_BOX_PROPS: Readonly<Record<string, unknown>> = Object.freeze({width: "100%", height: "100%"});

const ROOT_RULE_KEYS = ["&:root", "&body"];

type CrRootRules = () => CrStyleObject;

let rootRules: CrRootRules | null = null;

const sentProps = new Map<CrRootContainer, Record<string, unknown>>();

let unsubscribe: (() => void) | null = null;

export function setRootRules(next: CrRootRules | null): void {
  rootRules = next;
}

function tablesHaveRootRules(): boolean {
  return allStyleTables().some((table) => ROOT_RULE_KEYS.some((key) => key in table));
}

function reportUnappliedRootRules(): void {
  if (tablesHaveRootRules()) reportMissingFeature("rootstyles", "a :root or body rule");
}

function rootProps(rules: CrRootRules): Record<string, unknown> {
  return {...ROOT_BOX_PROPS, ...rules()};
}

function sendRootStyle(container: CrRootContainer, props: Record<string, unknown>): boolean {
  const diff = shallowDiff(sentProps.get(container) ?? ROOT_BOX_PROPS, props);
  sentProps.set(container, props);
  if (!diff) return false;

  opSetProps(container.hostHandle, diff);

  return true;
}

function reapplyAll(): void {
  if (!engineOrNull() || !rootRules) return;

  const props = rootProps(rootRules);
  let sentAny = false;
  for (const container of sentProps.keys()) sentAny = sendRootStyle(container, props) || sentAny;
  if (sentAny) flushCommands();
}

export function trackRootContainer(container: CrRootContainer): void {
  if (!rootRules) {
    reportUnappliedRootRules();

    return;
  }

  unsubscribe ??= subscribeStyleChanges(reapplyAll);
  sendRootStyle(container, rootProps(rootRules));
}

export function untrackRootContainer(container: CrRootContainer): void {
  sentProps.delete(container);
  if (sentProps.size > 0 || !unsubscribe) return;

  unsubscribe();
  unsubscribe = null;
}

export function stopRootStyles(): void {
  sentProps.clear();
  unsubscribe?.();
  unsubscribe = null;
}
