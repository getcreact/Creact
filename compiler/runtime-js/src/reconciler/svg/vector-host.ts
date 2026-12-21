import {needFeature} from "../features.js";
import type {CrHostParent, CrInstance} from "../instance-types.js";
import type {CrSvgRoot, CrVectorHost, CrVectorNode} from "./types.js";

type CrProps = Record<string, unknown>;

let host: CrVectorHost | null = null;

export function setVectorHost(next: CrVectorHost | null): void {
  host = next;
}

export function drawsVectors(): boolean {
  return host !== null;
}

export function isVectorNode(node: unknown): node is CrVectorNode {
  return host !== null && (node as CrVectorNode | null)?.kind === "vector";
}

export function isVectorTag(type: string): boolean {
  return host?.isVectorTag(type) ?? false;
}

export function isSvgRootAttribute(key: string): boolean {
  return host?.isRootAttribute(key) ?? false;
}

export function createSvgRoot(): CrSvgRoot | null {
  needFeature("svg", "<svg>");

  return host === null ? null : host.createSvgRoot();
}

function installedHost(): CrVectorHost {
  if (host === null) throw new Error("creact: <svg> content needs the svg feature, which is not installed");

  return host;
}

export function createVectorNode(tag: string, props: CrProps): CrVectorNode {
  return installedHost().createNode(tag, props);
}

export function createVectorText(text: string): CrVectorNode {
  return installedHost().createText(text);
}

export function placeVectorChild(parent: CrHostParent, child: CrVectorNode, before: CrVectorNode | null): void {
  host?.placeChild(parent, child, before);
}

export function removeVectorChild(child: CrVectorNode): void {
  host?.removeChild(child);
}

export function updateVectorProps(node: CrVectorNode, props: CrProps): void {
  host?.updateProps(node, props);
}

export function updateVectorText(node: CrVectorNode, text: string): void {
  host?.updateText(node, text);
}

export function setVectorHidden(node: CrVectorNode, hidden: boolean): void {
  host?.setHidden(node, hidden);
}

export function markSvgChanged(svg: CrInstance): void {
  host?.markChanged(svg);
}

export function prepareSvgMarkup(svg: CrInstance): void {
  host?.prepareMarkup(svg);
}

export function flushSvgMarkup(): void {
  host?.flushMarkup();
}

export function forgetSvg(svg: CrInstance): void {
  host?.forget(svg);
}

export function pendingSvgCount(): number {
  return host?.pendingCount() ?? 0;
}

export function resetVectorTree(): void {
  host?.reset();
}
