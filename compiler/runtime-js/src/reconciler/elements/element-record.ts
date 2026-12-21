import {needFeature} from "../features.js";
import type {CrElementRecord, CrInstance} from "../instance-types.js";
import {TAG_PROP} from "../style/element-tag.js";
import type {CrPrimitiveType} from "../types.js";
import {behaviorsFor} from "./registry.js";
import featureOfTag from "./tag-features.js";
import {HTML_TAG_PRIMITIVES, PRIMITIVE_TYPES, primitiveForTag} from "./tags.js";
import type {CrElementState, CrProps} from "./types.js";

interface CrPreparedElement {
  readonly primitive: CrPrimitiveType;
  readonly props: CrProps;
  readonly record: CrElementRecord;
}

const NO_STATE: CrElementState = Object.freeze({});

function htmlTagOf(type: string, props: CrProps): string | undefined {
  const tag = props[TAG_PROP];
  if (typeof tag === "string") return tag;

  return HTML_TAG_PRIMITIVES[type] !== undefined ? type : undefined;
}

function stateOf(record: CrElementRecord): CrElementState {
  record.state ??= {};

  return record.state;
}

function normalize(record: CrElementRecord): CrProps {
  const {tag, reactProps} = record;
  let props = tag === undefined || reactProps[TAG_PROP] === tag ? reactProps : {...reactProps, [TAG_PROP]: tag};
  const state = record.state ?? NO_STATE;
  record.behaviors = behaviorsFor(tag);
  for (const behavior of record.behaviors) {
    if (behavior.props) props = behavior.props(props, state);
  }

  return props.hidden == null || props.hidden === false ? props : {...props, display: "none"};
}

function requireTagFeature(tag: string | undefined): void {
  const feature = tag === undefined ? undefined : featureOfTag(tag);
  if (feature) needFeature(feature, `<${tag}>`);
}

export function prepareElement(type: string, props: CrProps, fiber: unknown): CrPreparedElement {
  const tag = htmlTagOf(type, props);
  requireTagFeature(tag);
  const fallback = (PRIMITIVE_TYPES.has(type) ? type : "box") as CrPrimitiveType;
  const primitive = tag === undefined ? fallback : primitiveForTag(tag, props, fallback);
  const behaviors = behaviorsFor(tag);
  const record: CrElementRecord = {tag, behaviors, reactProps: props, state: null, fiber};
  for (const behavior of behaviors) behavior.init?.(props, stateOf(record));

  return {primitive, props: normalize(record), record};
}

export function attachElement(node: CrInstance, record: CrElementRecord): void {
  node.element = record;
}

export function propsForUpdate(node: CrInstance, props: CrProps): CrProps {
  const record = node.element;
  if (!record) return props;

  record.reactProps = props;

  return normalize(record);
}

export function propsForRefresh(node: CrInstance): CrProps | null {
  const record = node.element;

  return record ? normalize(record) : null;
}

export function elementMounted(node: CrInstance): void {
  for (const behavior of behaviorsFor(node.element?.tag)) behavior.mounted?.(node);
}

export function elementUpdated(node: CrInstance, before: CrProps): void {
  for (const behavior of node.element?.behaviors ?? []) behavior.updated?.(node, before);
}

export function elementReleased(node: CrInstance): void {
  for (const behavior of behaviorsFor(node.element?.tag)) behavior.released?.(node);
}

export function elementTag(node: CrInstance): string | undefined {
  return node.element?.tag;
}

export function reactPropsOf(node: CrInstance): CrProps {
  return node.element?.reactProps ?? node.rawProps;
}

export function fiberOf(node: CrInstance): unknown {
  return node.element?.fiber ?? null;
}

export function elementState(node: CrInstance): CrElementState {
  let record = node.element;
  if (!record) {
    record = {tag: undefined, behaviors: [], reactProps: node.rawProps, state: null, fiber: null};
    node.element = record;
  }

  return stateOf(record);
}
