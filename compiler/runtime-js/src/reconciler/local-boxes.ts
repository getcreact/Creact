import type {CrLocalBoxes} from "./event-dispatch-types.js";
import type {CrSyntheticEvent} from "./synthetic-event.js";
import type {CrWireEvent} from "./event-types.js";

export function localBoxes(wire: CrWireEvent): CrLocalBoxes | null {
  const {path, local} = wire;
  if (!Array.isArray(path) || !Array.isArray(local)) return null;

  const boxes = new Map<number, readonly number[]>();
  for (let index = 0, at = 0; index < path.length && at + 3 < local.length; index++, at += 4) {
    boxes.set(path[index] as number, local.slice(at, at + 4) as number[]);
  }

  return boxes;
}

export function setLocalBox(event: CrSyntheticEvent, box: readonly number[] | undefined): void {
  if (!box) return;

  event.localX = box[0];
  event.localY = box[1];
  event.tw = box[2];
  event.th = box[3];
}
