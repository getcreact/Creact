import type {Key, Ref} from "react";

import type {CrElement} from "../dom/element.js";
import type {CrBoxTag, CrTextInputTag, CrTextTag} from "./tags.js";

import type {ByPrimitive, CrBoxProps, CrCommonProps, CrImageProps, CrNineSliceProps, CrSpriteProps, CrTextInputProps, CrTextProps} from "../reconciler/types.js";
import type {CrEventBase, CrTextChangeEvent} from "../reconciler/event-types.js";
import type {
  CrCircleProps,
  CrClipPathProps,
  CrEllipseProps,
  CrLineProps,
  CrLinearGradientProps,
  CrMaskProps,
  CrPathProps,
  CrPolyProps,
  CrRadialGradientProps,
  CrRectProps,
  CrStopProps,
  CrSvgProps,
  CrUseProps,
  CrVectorProps,
} from "../reconciler/svg/types.js";

export interface CrKeyed {
  key?: Key | null | undefined;
}

export interface CrHandleRef {
  ref?: Ref<CrElement> | undefined;
}

export interface CrHtmlPassthrough {
  id?: string;
  title?: string;
  role?: string;
  tabIndex?: number;
  href?: string;
  target?: string;
  rel?: string;
  alt?: string;
  name?: string;
  type?: string;
  disabled?: boolean;
  htmlFor?: string;
  colSpan?: number;
  rowSpan?: number;
  hidden?: boolean;
  autoFocus?: boolean;
}

export interface CrHtmlElementProps {
  value?: string | number | readonly string[];
  defaultValue?: string | number | readonly string[];
  defaultChecked?: boolean;
  indeterminate?: boolean;
  required?: boolean;
  readOnly?: boolean;
  placeholder?: string;
  min?: number | string;
  max?: number | string;
  step?: number | string;
  low?: number;
  high?: number;
  optimum?: number;
  maxLength?: number;
  minLength?: number;
  pattern?: string;
  rows?: number;
  cols?: number;
  wrap?: "soft" | "hard" | "off";
  multiple?: boolean;
  size?: number;
  label?: string;
  form?: string;
  action?: string | ((formData: never) => unknown);
  formAction?: string | ((formData: never) => unknown);
  method?: string;
  noValidate?: boolean;
  formNoValidate?: boolean;
  formMethod?: string;
  inputMode?: "none" | "text" | "decimal" | "numeric" | "tel" | "search" | "email" | "url";
  enterKeyHint?: string;
  autoComplete?: string;
  autoCapitalize?: string;
  autoCorrect?: string;
  spellCheck?: boolean;
  open?: boolean;
  replace?: boolean;
  download?: boolean | string;
}

interface CrHtmlElementEventProps {
  onChange?: (event: CrTextChangeEvent) => void;
  onInvalid?: (event: CrEventBase) => void;
  onToggle?: (event: CrEventBase) => void;
  onCancel?: (event: CrEventBase) => void;
  onClose?: (event: CrEventBase) => void;
  onLoad?: (event: CrEventBase) => void;
  onError?: (event: CrEventBase) => void;
}

type CrHtmlElementEvents = CrHtmlElementEventProps & {
  [K in keyof CrHtmlElementEventProps as `${K}Capture`]: CrHtmlElementEventProps[K];
};

export interface CrTransitionEvent extends CrEventBase {
  type: "transitionrun" | "transitionstart" | "transitionend" | "transitioncancel";
  propertyName: string;
  elapsedTime: number;
  pseudoElement: string;
}

export interface CrAnimationEvent extends CrEventBase {
  type: "animationstart" | "animationiteration" | "animationend" | "animationcancel";
  animationName: string;
  elapsedTime: number;
  pseudoElement: string;
}

export interface CrMotionHandlers {
  onTransitionRun?: (event: CrTransitionEvent) => void;
  onTransitionStart?: (event: CrTransitionEvent) => void;
  onTransitionEnd?: (event: CrTransitionEvent) => void;
  onTransitionCancel?: (event: CrTransitionEvent) => void;
  onAnimationStart?: (event: CrAnimationEvent) => void;
  onAnimationIteration?: (event: CrAnimationEvent) => void;
  onAnimationEnd?: (event: CrAnimationEvent) => void;
  onAnimationCancel?: (event: CrAnimationEvent) => void;
}

export interface CrVectorRef {
  ref?: Ref<unknown> | undefined;
}

type CrPrimitive<P> = P & CrCommonProps & CrMotionHandlers & CrKeyed & CrHandleRef;
type CrVector<P> = P & CrKeyed & CrVectorRef;
type CrPassthrough<P> = P & CrCommonProps & CrMotionHandlers & CrHtmlPassthrough & CrHtmlElementProps & CrHtmlElementEvents & CrKeyed & CrHandleRef;

export type CrPrimitiveElementMap = ByPrimitive<{
  box: CrPrimitive<CrBoxProps>;
  text: CrPrimitive<CrTextProps>;
  image: CrPrimitive<CrImageProps>;
  nineslice: CrPrimitive<CrNineSliceProps>;
  sprite: CrPrimitive<CrSpriteProps>;
  textinput: CrPrimitive<CrTextInputProps>;
  svg: CrPrimitive<CrSvgProps> & CrHtmlPassthrough;
}>;

export interface CrVectorElementMap {
  g: CrVector<CrVectorProps>;
  defs: CrVector<CrVectorProps>;
  symbol: CrVector<CrVectorProps & {viewBox?: string; preserveAspectRatio?: string}>;
  path: CrVector<CrPathProps>;
  circle: CrVector<CrCircleProps>;
  ellipse: CrVector<CrEllipseProps>;
  rect: CrVector<CrRectProps>;
  line: CrVector<CrLineProps>;
  polyline: CrVector<CrPolyProps>;
  polygon: CrVector<CrPolyProps>;
  clipPath: CrVector<CrClipPathProps>;
  mask: CrVector<CrMaskProps>;
  linearGradient: CrVector<CrLinearGradientProps>;
  radialGradient: CrVector<CrRadialGradientProps>;
  stop: CrVector<CrStopProps>;
  use: CrVector<CrUseProps>;
  title: CrVector<CrVectorProps>;
  desc: CrVector<CrVectorProps>;
}

interface CrSrcImageElements {
  img: CrPassthrough<Omit<CrImageProps, "asset"> & {src: string}>;
  picture: CrPassthrough<CrImageProps>;
}

export type CrIntrinsicElementMap = CrPrimitiveElementMap &
  CrVectorElementMap &
  CrSrcImageElements &
  Record<CrBoxTag, CrPassthrough<CrBoxProps>> &
  Record<CrTextTag, CrPassthrough<CrTextProps>> &
  Record<CrTextInputTag, CrPassthrough<CrTextInputProps>>;
