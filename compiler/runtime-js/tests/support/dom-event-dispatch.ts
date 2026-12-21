import {act, type ReactNode} from "react";

import {input} from "./json-host.js";
import {createTestRoot} from "./render.js";
import {registeredNodes} from "../../src/reconciler/node-registry.js";

export interface CrLooseEvent {
  type: string;
  currentTarget: unknown;
  target: unknown;
  eventPhase: number;
  stopPropagation(): void;
  preventDefault(): void;
  relatedTarget?: unknown;
  cause?: unknown;
  key?: unknown;
  code?: unknown;
  charCode?: unknown;
  value?: unknown;
  data?: unknown;
  text?: unknown;
  movementX?: unknown;
  movementY?: unknown;
  clipboardData?: unknown;
  width?: unknown;
}

export type CrHandleById = (id: string) => number;

export async function mountWithIds(node: ReactNode): Promise<CrHandleById> {
  const root = await createTestRoot();
  await act(async () => {
    root.render(node);
  });
  const handles = new Map<string, number>();
  for (const registered of registeredNodes()) {
    const id = registered.rawProps.id;
    if (typeof id === "string") handles.set(id, registered.hostHandle);
  }

  return (id) => {
    const handle = handles.get(id);
    if (handle === undefined) throw new Error(`no element with id ${id}`);

    return handle;
  };
}

export function send(handle: number, event: Record<string, unknown>): number {
  let verdict = 0;
  act(() => {
    verdict = Number(input.send(handle, event) ?? 0);
  });

  return verdict;
}

export function pointer(type: string, path: number[], extra: Record<string, unknown> = {}): Record<string, unknown> {
  const local = path.flatMap((_, i) => [i, i * 10, 100 + i, 50 + i]);

  return {
    type,
    x: 12,
    y: 34,
    localX: 0,
    localY: 0,
    tw: 100,
    th: 50,
    button: 0,
    buttons: 1,
    detail: 1,
    pointerId: 0,
    pointerType: "mouse",
    pressure: 0.5,
    mods: 0,
    t: 1234.5,
    path,
    local,
    ...extra,
  };
}

export function keyDown(key: string, path: number[], extra: Record<string, unknown> = {}): Record<string, unknown> {
  return {type: "keyDown", key, code: key, mods: 0, repeat: false, path, ...extra};
}
