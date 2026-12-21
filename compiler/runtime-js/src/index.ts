import "./globals/setup.js";

import "./reconciler/types.js";

export {createRoot} from "./reconciler/root.js";
export type {CrRoot, CrCreateRootOptions} from "./reconciler/root.js";

export {
  BridgeProvider,
  useBridge,
  useBridgeEvent,
  useBridgeEventValue,
  useBridgeQuery,
} from "./bridge/hooks.js";

export {LocalBridge} from "./bridge/local-bridge.js";
export {MockBridge} from "./bridge/mock-bridge.js";

export type {
  CrBridge,
  CrAnyBridge,
  CrMessage,
  CrAnyMessage,
  CrEventHandler,
  CrUnsubscribe,
  CrQuery,
  CrQueryMap,
  CrQueryName,
  CrQueryProtocol,
  CrRuntimeCommand,
  CrMockBridgeOptions,
  CrMockQueries,
  CrMockQueryAnswer,
  CrBridgeProviderProps,
  CrQueryArgs,
  CrQueryState,
} from "./bridge/types.js";

export type {
  CrPrimitiveType,
  CrBoxProps,
  CrTextProps,
  CrImageProps,
  CrNineSliceProps,
  CrSpriteProps,
  CrTextInputProps,
  CrCommonProps,
  CrPropsByType,
  CrStyleExtras,
  CrCSSProperties,
  CrColor,
  CrNodeHandle,
  CrQuad,
} from "./reconciler/types.js";
export type {
  CrEventBase,
  CrPointerEvent,
  CrPointerButtonEvent,
  CrKeyboardEvent,
  CrFocusEvent,
  CrTextInputEvent,
  CrCompositionUpdateEvent,
  CrCompositionEndEvent,
  CrCompositionEvent,
  CrWheelEvent,
  CrClipboardEvent,
  CrScrollEvent,
  CrSubmitEvent,
  CrModifierFlags,
  CrTextSelection,
  CrTextChangeEvent,
  CrTextSelectEvent,
} from "./reconciler/event-types.js";
export type {CrEventHandlers} from "./reconciler/event-handler-types.js";
export type {
  CrSvgProps,
  CrSvgRootProps,
  CrSvgNumber,
  CrSvgPresentationProps,
  CrVectorProps,
  CrShapeProps,
  CrPathProps,
  CrCircleProps,
  CrEllipseProps,
  CrRectProps,
  CrLineProps,
  CrPolyProps,
  CrClipPathProps,
  CrMaskProps,
  CrGradientProps,
  CrLinearGradientProps,
  CrRadialGradientProps,
  CrStopProps,
  CrUseProps,
} from "./reconciler/svg/types.js";
export type {CrAnimationEvent, CrTransitionEvent} from "./jsx/types.js";

export {setCreactVars, useCreactVars} from "./theme/vars.js";
export type {CrSetVarsOptions} from "./theme/vars.js";

export {
  scrollBy,
  scrollTo,
  getScrollX,
  getScrollY,
  getContentWidth,
  getContentHeight,
  getViewportWidth,
  getViewportHeight,
  getMaxScroll,
  getMaxScrollX,
} from "./native-api/scroll.js";
export {default as setFocus} from "./native-api/focus.js";
export {getNodeRect, getCursorState} from "./native-api/geometry.js";
export type {CrCursorState, CrNodeRect, CrNodeRef, CrScrollDelta} from "./native-api/types.js";

export {CR_HANDLE, handleOf} from "./dom/handle.js";
export {CrElement, elementForHandle, isCrElement} from "./dom/element.js";
export type {CrDomEvent, CrDomListener, CrDomListenerOptions, CrFocusOptions} from "./dom/types.js";
export {CrClassList} from "./dom/attributes.js";
export {CrDOMRect} from "./dom/geometry.js";
export {creactDocument} from "./dom/document.js";
export type {CrDocument} from "./dom/document.js";
export {CrIntersectionObserver} from "./dom/observers/intersection-observer.js";
export {CrMutationObserver} from "./dom/observers/mutation-observer.js";
export {CrResizeObserver} from "./dom/observers/resize-observer.js";
export type {
  CrIntersectionObserverCallback,
  CrIntersectionObserverEntry,
  CrIntersectionObserverInit,
  CrResizeObserverCallback,
  CrResizeObserverEntry,
  CrResizeObserverSize,
} from "./dom/observers/types.js";
export type {CrScrollIntoViewOptions, CrScrollLogicalPosition, CrScrollToOptions} from "./dom/scroll.js";

export {followLink, setLinkNavigator} from "./reconciler/elements/link.js";
export type {CrLinkNavigation, CrLinkNavigator} from "./reconciler/elements/link.js";
export type {CrFormData} from "./globals/form-data.js";
export {formDataOf, requestSubmit, resetForm} from "./reconciler/forms-api.js";
export {ELEMENT_PROPS, isElementProp} from "./reconciler/elements/supported-props.js";
