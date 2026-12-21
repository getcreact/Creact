import type {CSSProperties as ReactCSSProperties, ReactNode} from "react";
import type {CrEventHandlers} from "./event-handler-types.js";
import type {CrTextChangeEvent, CrTextSelectEvent} from "./event-types.js";
import type {CrSvgProps} from "./svg/types.js";
import type {PrimitiveTypeName} from "./wire/opcodes.js";

export type CrColor = string;

export type CrNodeHandle = number & {readonly __crNodeHandle: true};

export type CrQuad = [number, number, number, number] | string;

export interface CrStyleExtras {
  paddingX?: number | string;
  paddingY?: number | string;
  paddingHorizontal?: number | string;
  paddingVertical?: number | string;
  marginX?: number | string;
  marginY?: number | string;
  marginHorizontal?: number | string;
  marginVertical?: number | string;

  tint?: CrColor;
  imageTint?: CrColor;
  blur?: number | string;

  asset?: string;
  imageAsset?: string;
  src?: string;
  uv?: CrQuad;
  slices?: CrQuad;
  assetSize?: [number, number] | string;

  textColor?: CrColor;
  textValue?: string;
}

export type CrCSSProperties = ReactCSSProperties & CrStyleExtras;

declare module "react" {
  interface CSSProperties extends CrStyleExtras {}
}

export type CrPrimitiveType = PrimitiveTypeName;

export type CrBoxProps = CrCSSProperties;

export interface CrTextProps extends CrCSSProperties {
  text?: string;
}

export type CrImageProps = CrCSSProperties;

export type CrNineSliceProps = CrImageProps;

export type CrSpriteProps = CrImageProps;

export interface CrTextInputProps extends CrCSSProperties {
  value?: string;
  text?: string;
  placeholder?: string;
  placeholderColor?: CrColor;
  selectionColor?: CrColor;
  caretPos?: number;
  focused?: boolean;
  secure?: boolean;
  multiline?: boolean;
  readOnly?: boolean;
  onChange?: (event: CrTextChangeEvent) => void;
  onSelect?: (event: CrTextSelectEvent) => void;
}

export interface CrCommonProps extends CrEventHandlers {
  id?: string;
  testID?: string;
  name?: string;
  role?: string;
  tabIndex?: number;
  title?: string;
  disabled?: boolean;
  selected?: boolean;
  checked?: boolean;
  className?: string | string[];
  style?: CrCSSProperties;
  children?: ReactNode;
}

export type ByPrimitive<T extends Record<CrPrimitiveType, unknown>> = T;

export type CrPropsByType = ByPrimitive<{
  box: CrBoxProps & CrCommonProps;
  text: CrTextProps & CrCommonProps;
  image: CrImageProps & CrCommonProps;
  nineslice: CrNineSliceProps & CrCommonProps;
  sprite: CrSpriteProps & CrCommonProps;
  textinput: CrTextInputProps & CrCommonProps;
  svg: CrSvgProps & CrCommonProps;
}>;
