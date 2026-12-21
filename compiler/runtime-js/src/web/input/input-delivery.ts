import type {CrWireEvent} from "../../reconciler/event-types.js";
import {isDefaultPrevented, isStopped} from "../../reconciler/input-verdict.js";
import type {CrInputListener} from "../../types/shims.js";
import type {CrWebNode} from "../engine/types.js";
import type {TokenSubscribers} from "../subscribers.js";
import type {CrVerdict} from "./types.js";

export function deliverToSubscribers(subscribers: TokenSubscribers<CrInputListener>, node: CrWebNode, wire: CrWireEvent): CrVerdict {
  const json = JSON.stringify(wire);
  let stopped = false;
  let defaultPrevented = false;
  subscribers.notify((listener) => {
    const verdict = listener(node.handle, json);
    if (isStopped(verdict)) stopped = true;

    if (isDefaultPrevented(verdict)) defaultPrevented = true;
  });

  return {stopped, defaultPrevented};
}
