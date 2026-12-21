import type {WebEngine} from "../engine/engine.js";
import type {CrWebNode} from "../engine/types.js";
import type {CrDomEventLike} from "../types.js";
import {keyWire, textWire} from "./event-json.js";
import {activates, type FocusController} from "./focus.js";
import {isDisabled} from "./paths.js";
import type {PointerSender} from "./pointer-sender.js";
import type {CrWireEvent} from "../../reconciler/event-types.js";
import type {CrVerdict} from "./types.js";

interface CrKeyboardHost {
  readonly engine: WebEngine;
  readonly focus: FocusController;
  readonly sender: PointerSender;

  send(node: CrWebNode, wire: CrWireEvent): CrVerdict;
}

interface CrContextMenuKey {
  readonly prevented: boolean;
}

const IME_PROCESS_KEY_CODE = 229;

function isImeKey(event: CrDomEventLike): boolean {
  return event.isComposing === true || event.keyCode === IME_PROCESS_KEY_CODE;
}

function isPrintable(key: string): boolean {
  return key.length === 1 && key.charCodeAt(0) >= 0x20;
}

function suppressesTextInput(event: CrDomEventLike): boolean {
  return event.ctrlKey || event.metaKey || event.altKey;
}

function isContextMenuKey(event: CrDomEventLike): boolean {
  return event.key === "ContextMenu" || (event.key === "F10" && event.shiftKey === true);
}

function isActivatable(node: CrWebNode): boolean {
  return activates(node) && !isDisabled(node);
}

export class KeyboardRouter {
  private spaceArmed: CrWebNode | null = null;

  private contextMenuKey: CrContextMenuKey | null = null;

  constructor(private readonly host: CrKeyboardHost) {}

  takeContextMenuKey(): CrContextMenuKey | null {
    const pressed = this.contextMenuKey;
    this.contextMenuKey = null;

    return pressed;
  }

  forgetContextMenuKey(): void {
    this.contextMenuKey = null;
  }

  forget(node: CrWebNode): void {
    if (this.spaceArmed === node) this.spaceArmed = null;
  }

  onKeyDown(event: CrDomEventLike): void {
    this.contextMenuKey = null;
    const target = this.keyTarget();
    if (!target || isImeKey(event)) return;

    if (this.host.send(target, keyWire("keyDown", event)).defaultPrevented) event.preventDefault();
    else this.keyDownDefault(event);

    const focused = this.host.focus.current();
    if (!focused || this.host.focus.receivesNativeText(focused) || suppressesTextInput(event)) return;

    const key = event.key ?? "";
    if (isPrintable(key)) this.host.send(focused, textWire("textInput", key));
  }

  onKeyUp(event: CrDomEventLike): void {
    const target = this.keyTarget();
    if (!target || isImeKey(event)) return;

    const prevented = this.host.send(target, keyWire("keyUp", event)).defaultPrevented;
    if (prevented) event.preventDefault();

    if (event.key !== " ") return;

    const armed = this.spaceArmed;
    this.spaceArmed = null;
    if (prevented || !armed || armed !== this.host.focus.current() || !isActivatable(armed)) return;

    if (this.host.engine.isAlive(armed)) this.host.sender.sendFromKeyboard(armed, "click", event);
  }

  private keyDownDefault(event: CrDomEventLike): void {
    if (isContextMenuKey(event)) {
      this.openContextMenu(event);

      return;
    }

    const focused = this.host.focus.current();
    if (!focused || !isActivatable(focused)) return;

    if (event.key === "Enter") {
      this.host.sender.sendFromKeyboard(focused, "click", event);
    } else if (event.key === " ") {
      event.preventDefault();
      this.spaceArmed = focused;
    }
  }

  private openContextMenu(event: CrDomEventLike): void {
    const node = this.keyTarget();
    if (!node) return;

    const prevented = this.host.sender.sendFromKeyboard(node, "contextMenu", event).defaultPrevented;
    this.contextMenuKey = {prevented};
    if (prevented) event.preventDefault();
  }

  private keyTarget(): CrWebNode | null {
    return this.host.focus.current() ?? this.host.engine.root();
  }
}
