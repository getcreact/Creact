import type {CrWebNode} from "../engine/types.js";
import {toStagePoint} from "../geometry.js";
import type {CrClientPoint, CrDomEventLike, CrDomRect, CrPoint, CrSize} from "../types.js";
import {PRIMARY_BUTTON} from "./buttons.js";
import {NO_VERDICT, OFF_NODE, modifiersOf, roundToHundredths, timeOf} from "./event-json.js";
import {ancestryOf} from "./paths.js";
import type {CrWireEvent} from "../../reconciler/event-types.js";
import type {CrPointerHost, CrPointerSample, CrSendOptions, CrVerdict} from "./types.js";

const MOUSE_POINTER_ID = 1;

const PRESSED_PRESSURE = 0.5;

interface CrMeasurement {
  readonly local: CrPoint;
  readonly size: CrSize;
}

function localEntry(local: CrPoint, size: CrSize): number[] {
  return [roundToHundredths(local.x), roundToHundredths(local.y), roundToHundredths(size.w), roundToHundredths(size.h)];
}

export class PointerSender {
  pointerType = "mouse";

  pointerId = MOUSE_POINTER_ID;

  private readonly lastSize = new Map<number, CrSize>();

  constructor(private readonly host: CrPointerHost) {}

  identify(event: CrDomEventLike): void {
    this.pointerType = event.pointerType || "mouse";
    this.pointerId = typeof event.pointerId === "number" ? event.pointerId : MOUSE_POINTER_ID;
  }

  resetToMouse(): void {
    this.pointerType = "mouse";
    this.pointerId = MOUSE_POINTER_ID;
  }

  forget(node: CrWebNode): void {
    this.lastSize.delete(node.handle);
  }

  stagePoint(point: CrClientPoint): CrPoint {
    return toStagePoint(this.host.stage, this.scale(), point);
  }

  send(node: CrWebNode, type: string, sample: CrPointerSample, options: CrSendOptions = {}): CrVerdict {
    const {local, size} = this.measure(node, sample);
    const wire = this.wire(type, sample, local, size);
    if (options.extra) Object.assign(wire, options.extra);

    if (options.path) {
      wire.path = options.path.map((pathNode) => pathNode.handle);
      wire.local = this.localsAlong(options.path, sample, {local, size});
    }

    return this.host.deliver(node, wire);
  }

  sendLeave(node: CrWebNode, sample: CrPointerSample): void {
    this.host.deliver(node, this.wire("pointerLeave", sample, OFF_NODE, this.sizeOf(node)));
  }

  sendFromKeyboard(node: CrWebNode, type: "click" | "contextMenu", event: CrDomEventLike): CrVerdict {
    if (!this.host.engine.isAlive(node)) return NO_VERDICT;

    const path = ancestryOf(node);
    const local = path.flatMap((pathNode) => localEntry({x: 0, y: 0}, this.sizeOf(pathNode)));

    return this.host.deliver(node, {
      type,
      x: 0,
      y: 0,
      localX: 0,
      localY: 0,
      tw: local[2],
      th: local[3],
      button: PRIMARY_BUTTON,
      buttons: 0,
      detail: 0,
      pointerId: 0,
      pointerType: "",
      pressure: 0,
      mods: modifiersOf(event),
      t: timeOf(event),
      path: path.map((pathNode) => pathNode.handle),
      local,
    });
  }

  private scale(): number {
    return this.host.scale() || 1;
  }

  private sizeOfRect(rect: CrDomRect): CrSize {
    const scale = this.scale();

    return {w: rect.width / scale, h: rect.height / scale};
  }

  private sizeOf(node: CrWebNode): CrSize {
    return this.lastSize.get(node.handle) ?? this.sizeOfRect(node.element.getBoundingClientRect());
  }

  private measure(node: CrWebNode, point: CrClientPoint): CrMeasurement {
    const scale = this.scale();
    const rect = node.element.getBoundingClientRect();
    const size = this.sizeOfRect(rect);
    this.lastSize.set(node.handle, size);

    return {local: {x: (point.clientX - rect.left) / scale, y: (point.clientY - rect.top) / scale}, size};
  }

  private wire(type: string, sample: CrPointerSample, local: CrPoint, size: CrSize): CrWireEvent {
    const stage = this.stagePoint(sample);

    return {
      type,
      x: roundToHundredths(stage.x),
      y: roundToHundredths(stage.y),
      localX: roundToHundredths(local.x),
      localY: roundToHundredths(local.y),
      tw: roundToHundredths(size.w),
      th: roundToHundredths(size.h),
      button: sample.button,
      buttons: sample.buttons,
      detail: sample.detail,
      pointerId: this.pointerId,
      pointerType: this.pointerType,
      pressure: sample.buttons !== 0 ? PRESSED_PRESSURE : 0,
      mods: sample.mods,
      t: sample.t,
    };
  }

  private localsAlong(path: readonly CrWebNode[], point: CrClientPoint, target: CrMeasurement): number[] {
    const locals = localEntry(target.local, target.size);
    for (const ancestor of path.slice(1)) {
      const {local, size} = this.measure(ancestor, point);
      locals.push(...localEntry(local, size));
    }

    return locals;
  }
}
