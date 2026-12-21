import type {CrElementBehavior} from "./elements/types.js";
import type {CrStyleNode, CrValidityMarker, CrVariantFlags} from "./style/types.js";
import type {CrSvgRoot, CrVectorNode} from "./svg/types.js";
import type {CrPrimitiveType} from "./types.js";

export type CrEventHandler = (event: unknown) => void;

export type CrEventHandlerMap = Record<string, CrEventHandler>;

export interface CrElementRecord {
  tag: string | undefined;
  behaviors: readonly CrElementBehavior[];
  reactProps: Record<string, unknown>;
  state: Record<string, unknown> | null;
  fiber: unknown;
}

export interface CrInstance extends CrStyleNode {
  readonly type: CrPrimitiveType;
  readonly kind: "element" | "text";
  hostHandle: number;
  rawProps: Record<string, unknown>;
  classKey: string;
  hostProps: Record<string, unknown>;
  parent: CrParent | null;
  children: CrInstance[];
  handlers: CrEventHandlerMap | null;
  variantState: CrVariantFlags;
  hasVariants: boolean;
  hidden: boolean;
  svg: CrSvgRoot | null;
  element: CrElementRecord | null;
  validity?: CrValidityMarker;
}

export interface CrRootContainer extends CrStyleNode {
  readonly isRoot: true;
  hostHandle: number;
  children: CrInstance[];
  readonly parent: null;
}

export type CrParent = CrInstance | CrRootContainer;

export type CrHostInstance = CrInstance | CrVectorNode;

export type CrHostParent = CrParent | CrVectorNode;

export interface CrContextDependents {
  watchesTree(node: CrInstance): boolean;
  track(node: CrInstance): void;
  forget(node: CrInstance): void;
  elementUpdated(node: CrInstance, before: Readonly<Record<string, unknown>>, beforeKey: string): void;
  childrenChanged(parent: CrParent): void;
  restyleDescendantsWatching(ancestor: CrParent, classes: Iterable<string>, stateChanged: boolean): void;
  restyleSiblingsWatching(node: CrInstance): void;
  restyleHasDependents(node: CrParent): void;
  tracked(): Iterable<CrInstance>;
  clear(): void;
}

export interface CrTopLayerHooks {
  isLayerContainer(container: CrRootContainer): boolean;
  rootEntered(root: CrRootContainer): void;
  rootReleased(root: CrRootContainer): void;
  inserted(parent: CrParent, child: CrInstance): void;
  reset(): void;
}

export interface CrPublicInstances {
  forNode(node: CrParent): unknown;
  nodeOf(value: unknown): CrParent | null;
}
