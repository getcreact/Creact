import {type CrElementLayer, installElementLayer} from "../../dom/element-layer.js";
import domError from "../../globals/dom-error.js";
import {appendChild, removeChild} from "../children.js";
import {flushCommands} from "../host-ops.js";
import type {CrInstance} from "../instance-types.js";
import {refreshElement} from "../instances.js";
import {currentFocusHandle} from "../pseudo-state.js";
import {isInTopLayer, promoteToTopLayer, removeFromTopLayer, topLayerContainer, topmostModal} from "../top-layer.js";
import {elementState, elementTag, reactPropsOf} from "./element-record.js";
import {focusDialog, restoreFocusAfterDialog} from "./dialog-focus.js";
import {initOpenState, withDefaults, withOpenState} from "./element-props.js";
import {isMounted} from "./element-tree.js";
import keyOf from "./event-keys.js";
import {createTagged} from "./parts.js";
import {registerElementBehavior} from "./registry.js";
import {dispatchSynthetic, dispatchWhenMounted} from "./synthetic-dispatch.js";
import {type CrElementBehavior, type CrElementState, type CrRoutedEvent, DialogPart} from "./types.js";

interface CrDialogState extends CrElementState {
  open?: boolean;
  modal?: boolean;
  returnValue?: string;
  restoreFocus?: number | null;
  backdrop?: CrInstance;
}

function dialogState(node: CrInstance): CrDialogState {
  return elementState(node) as CrDialogState;
}

function restoreFocus(dialog: CrInstance, state: CrDialogState, wasModal: boolean): void {
  const handle = state.restoreFocus;
  delete state.restoreFocus;
  if (typeof handle === "number") restoreFocusAfterDialog(dialog, handle, wasModal);
}

function forwardToDialog(dialog: CrInstance): (event: unknown) => void {
  return (event: unknown): void => {
    if (!isMounted(dialog)) return;

    const {type: _type, target: _target, currentTarget: _current, ...init} = (event ?? {}) as Record<string, unknown>;
    dispatchSynthetic(dialog, "click", init);
  };
}

function addBackdrop(dialog: CrInstance, state: CrDialogState): void {
  if (state.backdrop) return;

  const backdrop = createTagged(DialogPart.Backdrop, "box", {onClick: forwardToDialog(dialog)});
  appendChild(topLayerContainer(dialog), backdrop);
  promoteToTopLayer(backdrop);
  state.backdrop = backdrop;
}

function removeBackdrop(state: CrDialogState): void {
  const backdrop = state.backdrop;
  if (!backdrop) return;

  delete state.backdrop;
  if (backdrop.parent) removeChild(backdrop.parent, backdrop);
}

function closeDialog(node: CrInstance, returnValue: unknown, fireClose: boolean): void {
  const state = dialogState(node);
  if (!state.open) return;

  const wasModal = !!state.modal;
  state.open = false;
  state.modal = false;
  if (returnValue != null) state.returnValue = String(returnValue);

  removeBackdrop(state);
  if (isInTopLayer(node)) removeFromTopLayer(node);
  else refreshElement(node);

  flushCommands();
  restoreFocus(node, state, wasModal);
  if (fireClose) dispatchWhenMounted(node, "close", {});
}

function openDialog(node: CrInstance, modal: boolean): void {
  const state = dialogState(node);
  if (state.open) {
    if (!!state.modal === modal) return;

    throw domError(`creact: ${modal ? "showModal" : "show"}() on a dialog that is already open ${modal ? "non-modal" : "as a modal"}`, "InvalidStateError");
  }

  state.open = true;
  state.modal = modal;
  state.restoreFocus = currentFocusHandle();
  if (modal) {
    addBackdrop(node, state);
    promoteToTopLayer(node, true);
  } else {
    refreshElement(node);
  }

  flushCommands();
  focusDialog(node);
}

function requestCloseNode(node: CrInstance, returnValue?: string): void {
  if (!dialogState(node).open) return;

  if (dispatchSynthetic(node, "cancel", {}, false).defaultPrevented) return;

  closeDialog(node, returnValue, true);
}

const dialogLayer: Partial<CrElementLayer> = {
  showModal: (node) => openDialog(node, true),
  show: (node) => openDialog(node, false),
  close: (node, returnValue) => closeDialog(node, returnValue, true),
  requestClose: requestCloseNode,
  open: (node) => !!dialogState(node).open,
  returnValue: (node) => dialogState(node).returnValue ?? "",
  setReturnValue(node, value) {
    dialogState(node).returnValue = value;
  },
};

const dialogBehavior: CrElementBehavior = {
  init: initOpenState,
  props(props, state) {
    const out = withOpenState(props, state);

    return state.modal ? withDefaults(out, {tabIndex: -1}) : out;
  },
  updated(node, before) {
    const now = !!reactPropsOf(node).open;
    if (now === !!before.open) return;

    const state = dialogState(node);
    if (now && !state.open) {
      state.open = true;
      refreshElement(node);
    } else if (!now && state.open) {
      closeDialog(node, undefined, false);
    }
  },
  released(node) {
    const state = dialogState(node);
    removeBackdrop(state);
    state.open = false;
    state.modal = false;
  },
};

const handledEscapes = new WeakSet<object>();

function firstInDispatch(node: CrInstance, event: CrRoutedEvent): boolean {
  if (handledEscapes.has(event)) return false;

  handledEscapes.add(event);
  const path = event.path;

  return !Array.isArray(path) || path.length === 0 || path[0] === node.hostHandle;
}

const escapeClosesModalBehavior: CrElementBehavior = {
  event(node, event, prevented) {
    if (event.type !== "keyDown" || keyOf(event) !== "Escape" || prevented) return;

    if (!firstInDispatch(node, event)) return;

    const modal = topmostModal();
    if (modal && elementTag(modal) === "dialog") requestCloseNode(modal);
  },
};

export default function installDialog(): void {
  installElementLayer(dialogLayer);
  registerElementBehavior("dialog", dialogBehavior);
  registerElementBehavior("*", escapeClosesModalBehavior);
}
