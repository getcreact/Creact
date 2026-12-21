import type {CrInstance} from "../instance-types.js";
import {refreshElement} from "../instances.js";
import {hideNode, unhideNode} from "../node-props.js";
import {dispatchWhenMounted} from "./synthetic-dispatch.js";
import {elementState, elementTag, reactPropsOf} from "./element-record.js";
import {hostParentOf} from "./element-tree.js";
import {initOpenState, withDefaults, withOpenState} from "./element-props.js";
import {registerElementBehavior} from "./registry.js";
import type {CrElementBehavior, CrElementState, CrProps} from "./types.js";

interface CrDetailsState extends CrElementState {
  open?: boolean;
  ready?: boolean;
}

const HIDDEN_KEY = "detailsHidden";

function detailsState(node: CrInstance): CrDetailsState {
  return elementState(node) as CrDetailsState;
}

function firstSummary(details: CrInstance): CrInstance | null {
  return details.children.find((child) => child.kind === "element" && elementTag(child) === "summary") ?? null;
}

function syncChildren(details: CrInstance): void {
  const open = detailsState(details).open === true;
  const summary = firstSummary(details);
  for (const child of details.children) {
    const hide = !open && child !== summary;
    if (child.kind === "text") {
      if (hide) hideNode(child);
      else unhideNode(child);

      continue;
    }

    const state = elementState(child);
    if (!!state[HIDDEN_KEY] === hide) continue;

    state[HIDDEN_KEY] = hide;
    refreshElement(child);
  }
}

function setOpen(details: CrInstance, open: boolean): void {
  const state = detailsState(details);
  if (!!state.open === open) return;

  state.open = open;
  refreshElement(details);
  syncChildren(details);
  dispatchWhenMounted(details, "toggle", {
    oldState: open ? "closed" : "open",
    newState: open ? "open" : "closed",
  });
}

function withInlineDisplayNone(props: CrProps): CrProps {
  const style = props.style;
  const base = style && typeof style === "object" && !Array.isArray(style) ? style : {};

  return {...props, style: {...base, display: "none"}};
}

const detailsBehavior: CrElementBehavior = {
  init: initOpenState,
  props: withOpenState,
  mounted(node) {
    detailsState(node).ready = true;
    syncChildren(node);
  },
  updated(node, before) {
    const now = !!reactPropsOf(node).open;
    if (now !== !!before.open) setOpen(node, now);
  },
};

const summaryBehavior: CrElementBehavior = {
  props: (props) => withDefaults(props, {tabIndex: 0, role: "button"}),
  event(node, event, prevented) {
    if (event.type !== "click" || prevented) return;

    const details = hostParentOf(node);
    if (!details || elementTag(details) !== "details" || firstSummary(details) !== node) return;

    setOpen(details, detailsState(details).open !== true);
  },
};

const detailsChildBehavior: CrElementBehavior = {
  props(props, state) {
    return state[HIDDEN_KEY] ? withInlineDisplayNone(props) : props;
  },
  mounted(node) {
    const parent = hostParentOf(node);
    if (parent && elementTag(parent) === "details" && detailsState(parent).ready) {
      syncChildren(parent);
    }
  },
};

export default function installDetails(): void {
  registerElementBehavior("details", detailsBehavior);
  registerElementBehavior("summary", summaryBehavior);
  registerElementBehavior("*", detailsChildBehavior);
}
