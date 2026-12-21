import type {
  CrClipboardEvent,
  CrCompositionEndEvent,
  CrCompositionEvent,
  CrCompositionUpdateEvent,
  CrEventBase,
  CrFocusEvent,
  CrKeyboardEvent,
  CrPointerEvent,
  CrScrollEvent,
  CrSubmitEvent,
  CrTextChangeEvent,
  CrTextInputEvent,
  CrWheelEvent,
} from "./event-types.js";

type CrHandler<E> = (event: E) => void;

interface CrEventHandlerProps {
  onPointerDown?: CrHandler<CrPointerEvent>;
  onPointerUp?: CrHandler<CrPointerEvent>;
  onPointerMove?: CrHandler<CrPointerEvent>;
  onPointerCancel?: CrHandler<CrPointerEvent>;
  onPointerOver?: CrHandler<CrPointerEvent>;
  onPointerOut?: CrHandler<CrPointerEvent>;
  onPointerEnter?: CrHandler<CrPointerEvent>;
  onPointerLeave?: CrHandler<CrPointerEvent>;
  onGotPointerCapture?: CrHandler<CrPointerEvent>;
  onLostPointerCapture?: CrHandler<CrPointerEvent>;
  onMouseDown?: CrHandler<CrPointerEvent>;
  onMouseUp?: CrHandler<CrPointerEvent>;
  onMouseMove?: CrHandler<CrPointerEvent>;
  onMouseOver?: CrHandler<CrPointerEvent>;
  onMouseOut?: CrHandler<CrPointerEvent>;
  onMouseEnter?: CrHandler<CrPointerEvent>;
  onMouseLeave?: CrHandler<CrPointerEvent>;
  onClick?: CrHandler<CrPointerEvent>;
  onAuxClick?: CrHandler<CrPointerEvent>;
  onDoubleClick?: CrHandler<CrPointerEvent>;
  onContextMenu?: CrHandler<CrPointerEvent>;
  onWheel?: CrHandler<CrWheelEvent>;
  onScroll?: CrHandler<CrScrollEvent>;
  onFocus?: CrHandler<CrFocusEvent>;
  onBlur?: CrHandler<CrFocusEvent>;
  onKeyDown?: CrHandler<CrKeyboardEvent>;
  onKeyUp?: CrHandler<CrKeyboardEvent>;
  onKeyPress?: CrHandler<CrKeyboardEvent>;
  onBeforeInput?: CrHandler<CrTextInputEvent>;
  onTextInput?: CrHandler<CrTextInputEvent>;
  onInput?: CrHandler<CrTextChangeEvent>;
  onSubmit?: CrHandler<CrSubmitEvent>;
  onReset?: CrHandler<CrEventBase>;
  onCompositionStart?: CrHandler<CrCompositionEvent>;
  onCompositionUpdate?: CrHandler<CrCompositionUpdateEvent>;
  onCompositionEnd?: CrHandler<CrCompositionEndEvent>;
  onCopy?: CrHandler<CrClipboardEvent>;
  onCut?: CrHandler<CrClipboardEvent>;
  onPaste?: CrHandler<CrClipboardEvent>;
}

export type CrEventHandlers = CrEventHandlerProps & {
  [K in keyof CrEventHandlerProps as `${K}Capture`]: CrEventHandlerProps[K];
};
