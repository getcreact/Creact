import type {CrInstance} from "../../reconciler/instance-types.js";
import {onNodeForgotten} from "../../reconciler/node-registry.js";
import {native} from "../native.js";
import type {CrLayoutClient} from "./types.js";

const clients = new Set<CrLayoutClient>();

let listening = false;

let rafPending = false;

export function notifyLayoutChanged(): void {
  for (const client of [...clients]) {
    try {
      client.check();
    } catch (err) {
      console.error("creact: observer callback threw", err);
    }
  }
}

function forgetWatchesOf(node: CrInstance): void {
  for (const client of [...clients]) client.forget(node);
}

onNodeForgotten(forgetWatchesOf);

function pollFrame(): void {
  rafPending = false;
  if (clients.size === 0 || listening) return;

  notifyLayoutChanged();
  schedulePoll();
}

function schedulePoll(): void {
  if (rafPending || typeof requestAnimationFrame !== "function") return;

  rafPending = true;
  requestAnimationFrame(pollFrame);
}

export function addClient(client: CrLayoutClient): void {
  clients.add(client);
  const nativeShim = native();
  if (!listening && typeof nativeShim?.setLayoutListener === "function") {
    nativeShim.setLayoutListener(notifyLayoutChanged);
    listening = true;
  }

  if (listening) nativeShim?.requestLayoutNotify?.();
  else schedulePoll();
}

export function removeClient(client: CrLayoutClient): void {
  clients.delete(client);
  if (clients.size > 0 || !listening) return;

  native()?.setLayoutListener?.(null);
  listening = false;
}

export function resetObservers(): void {
  clients.clear();
  listening = false;
  rafPending = false;
}
