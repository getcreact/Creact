import type {CrInstance} from "../instance-types.js";
import {reactPropsOf} from "./element-record.js";
import {withDefaults} from "./element-props.js";
import keyOf from "./event-keys.js";
import {registerElementBehavior} from "./registry.js";
import type {CrProps, CrRoutedEvent} from "./types.js";

export interface CrLinkNavigation {
  readonly href: string;
  readonly target: string | null;
  readonly replace: boolean;
}

// biome-ignore lint/suspicious/noConfusingVoidType: routers' navigate functions return nothing
export type CrLinkNavigator = (href: string, options: CrLinkNavigation) => boolean | void;

let linkNavigator: CrLinkNavigator | null = null;

let warnedNowhereToGo = false;

export function setLinkNavigator(next: CrLinkNavigator | null): void {
  linkNavigator = next;
}

const URL_SCHEME = /^[a-z][a-z0-9+.-]*:/i;

function openExternally(href: string, target: string | null): boolean {
  const open = (globalThis as {open?: (url: string, target?: string) => unknown}).open;
  if (typeof open !== "function") return false;

  open(href, target ?? "_blank");

  return true;
}

export function followLink(href: string, target: string | null = null, replace = false): void {
  const external = URL_SCHEME.test(href) && !href.startsWith("javascript:");
  const targetsOtherContext = target !== null && target !== "_self" && target !== "";
  const navigate = linkNavigator;
  if (!targetsOtherContext && navigate && navigate(href, {href, target, replace}) === true) return;

  if (!targetsOtherContext && !external && navigate) return;

  if (href.startsWith("#") || href.startsWith("javascript:")) return;

  if ((external || targetsOtherContext) && openExternally(href, target)) return;

  if (warnedNowhereToGo) return;

  warnedNowhereToGo = true;
  console.warn(`creact: <a href="${href}"> has nowhere to go: register a navigator with setLinkNavigator() or give the host window.open for external URLs.`);
}

function isPlainActivation(event: CrRoutedEvent): boolean {
  if (event.type === "click") return Number(event.button ?? 0) === 0;

  return event.type === "keyDown" && keyOf(event) === "Enter";
}

function linkEvent(node: CrInstance, event: CrRoutedEvent, prevented: boolean): boolean {
  if (prevented || !isPlainActivation(event)) return false;

  const props = reactPropsOf(node);
  if (props.href == null || props.href === "") return false;

  const modified = !!(event.ctrlKey || event.metaKey || event.ctrl || event.meta);
  const target = modified ? "_blank" : typeof props.target === "string" ? props.target : null;
  followLink(String(props.href), target, !!props.replace);

  return true;
}

function linkDefaults(props: CrProps): CrProps {
  return props.href == null ? props : withDefaults(props, {tabIndex: 0});
}

export function installLinks(): void {
  registerElementBehavior("a", {props: linkDefaults, event: linkEvent});
}
