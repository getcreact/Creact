import type {ReactNode} from "react";
import type {CrHostParent, CrInstance} from "../instance-types.js";
import type {CrCSSProperties} from "../types.js";

export const VECTOR_TEXT_TAG = "#text";

export type CrVectorParent = CrVectorNode | CrInstance;

export interface CrVectorNode {
  readonly kind: "vector";
  readonly tag: string;
  props: Record<string, unknown>;
  text: string;
  parent: CrVectorParent | null;
  children: CrVectorNode[];
  hidden: boolean;
}

export interface CrVectorHost {
  isVectorTag(type: string): boolean;
  isRootAttribute(key: string): boolean;
  createSvgRoot(): CrSvgRoot;
  createNode(tag: string, props: Record<string, unknown>): CrVectorNode;
  createText(text: string): CrVectorNode;
  placeChild(parent: CrHostParent, child: CrVectorNode, before: CrVectorNode | null): void;
  removeChild(child: CrVectorNode): void;
  updateProps(node: CrVectorNode, props: Record<string, unknown>): void;
  updateText(node: CrVectorNode, text: string): void;
  setHidden(node: CrVectorNode, hidden: boolean): void;
  markChanged(svg: CrInstance): void;
  prepareMarkup(svg: CrInstance): void;
  flushMarkup(): void;
  forget(svg: CrInstance): void;
  pendingCount(): number;
  reset(): void;
}

export interface CrSvgRoot {
  children: CrVectorNode[];
  markup: string;
}

export type CrSvgNumber = number | string;

export interface CrSvgPresentationProps {
  fill?: string;
  fillOpacity?: CrSvgNumber;
  fillRule?: "nonzero" | "evenodd" | "inherit";
  stroke?: string;
  strokeWidth?: CrSvgNumber;
  strokeLinecap?: "butt" | "round" | "square" | "inherit";
  strokeLinejoin?: "miter" | "round" | "bevel" | "arcs" | "miter-clip" | "inherit";
  strokeDasharray?: CrSvgNumber | readonly number[];
  strokeDashoffset?: CrSvgNumber;
  strokeMiterlimit?: CrSvgNumber;
  strokeOpacity?: CrSvgNumber;
  opacity?: CrSvgNumber;
  clipPath?: string;
  clipRule?: "nonzero" | "evenodd" | "inherit";
  mask?: string;
  transform?: string;
  color?: string;
  display?: string;
  visibility?: string;
  stopColor?: string;
  stopOpacity?: CrSvgNumber;
  paintOrder?: string;
  vectorEffect?: string;
}

export interface CrVectorProps extends CrSvgPresentationProps {
  id?: string;
  className?: string;
  style?: CrSvgPresentationProps & Record<`--${string}`, string | number>;
  children?: ReactNode;
}

export interface CrShapeProps extends CrVectorProps {
  pathLength?: CrSvgNumber;
}

export interface CrPathProps extends CrShapeProps {
  d?: string;
}

export interface CrCircleProps extends CrShapeProps {
  cx?: CrSvgNumber;
  cy?: CrSvgNumber;
  r?: CrSvgNumber;
}

export interface CrEllipseProps extends CrShapeProps {
  cx?: CrSvgNumber;
  cy?: CrSvgNumber;
  rx?: CrSvgNumber;
  ry?: CrSvgNumber;
}

export interface CrRectProps extends CrShapeProps {
  x?: CrSvgNumber;
  y?: CrSvgNumber;
  width?: CrSvgNumber;
  height?: CrSvgNumber;
  rx?: CrSvgNumber;
  ry?: CrSvgNumber;
}

export interface CrLineProps extends CrShapeProps {
  x1?: CrSvgNumber;
  y1?: CrSvgNumber;
  x2?: CrSvgNumber;
  y2?: CrSvgNumber;
}

export interface CrPolyProps extends CrShapeProps {
  points?: string | readonly number[];
}

export interface CrClipPathProps extends CrVectorProps {
  clipPathUnits?: "userSpaceOnUse" | "objectBoundingBox";
}

export interface CrMaskProps extends CrVectorProps {
  maskUnits?: "userSpaceOnUse" | "objectBoundingBox";
  maskContentUnits?: "userSpaceOnUse" | "objectBoundingBox";
  maskType?: "luminance" | "alpha";
  x?: CrSvgNumber;
  y?: CrSvgNumber;
  width?: CrSvgNumber;
  height?: CrSvgNumber;
}

export interface CrGradientProps extends CrVectorProps {
  gradientUnits?: "userSpaceOnUse" | "objectBoundingBox";
  gradientTransform?: string;
  spreadMethod?: "pad" | "reflect" | "repeat";
  href?: string;
  xlinkHref?: string;
}

export interface CrLinearGradientProps extends CrGradientProps {
  x1?: CrSvgNumber;
  y1?: CrSvgNumber;
  x2?: CrSvgNumber;
  y2?: CrSvgNumber;
}

export interface CrRadialGradientProps extends CrGradientProps {
  cx?: CrSvgNumber;
  cy?: CrSvgNumber;
  r?: CrSvgNumber;
  fx?: CrSvgNumber;
  fy?: CrSvgNumber;
  fr?: CrSvgNumber;
}

export interface CrStopProps extends CrVectorProps {
  offset?: CrSvgNumber;
}

export interface CrUseProps extends CrVectorProps {
  href?: string;
  xlinkHref?: string;
  x?: CrSvgNumber;
  y?: CrSvgNumber;
  width?: CrSvgNumber;
  height?: CrSvgNumber;
}

export interface CrSvgRootProps {
  viewBox?: string;
  preserveAspectRatio?: string;
  xmlns?: string;
  xmlnsXlink?: string;
  version?: string;
}

export type CrSvgProps = CrCSSProperties & CrSvgRootProps;
