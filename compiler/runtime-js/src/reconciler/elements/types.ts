import type {CrInstance} from "../instance-types.js";

export type CrProps = Record<string, unknown>;

export type CrElementState = Record<string, unknown>;

export type CrRoutedEvent = {
  type: string;
  stopPropagation?: () => void;
  preventDefault?: () => void;
  defaultPrevented?: boolean;
} & Record<string, unknown>;

export interface CrElementBehavior {
  props?(props: CrProps, state: CrElementState): CrProps;
  init?(props: CrProps, state: CrElementState): void;
  mounted?(node: CrInstance): void;
  updated?(node: CrInstance, before: CrProps): void;
  released?(node: CrInstance): void;
  // biome-ignore lint/suspicious/noConfusingVoidType: most hooks return nothing
  event?(node: CrInstance, event: CrRoutedEvent, prevented: boolean): boolean | void;
}

export interface CrShownTooltip {
  readonly owner: CrInstance;
  readonly box: CrInstance;
  props: Record<string, unknown>;
}

export interface CrSelectPopup {
  readonly select: CrInstance;
  readonly backdrop: CrInstance;
  readonly rows: readonly CrInstance[];
  readonly options: readonly CrInstance[];
  active: number;
}

export enum CheckablePart {
  Checkmark = "cr-checkmark",
  RadioDot = "cr-radio-dot",
}

export enum RangePart {
  Track = "cr-range-track",
  Fill = "cr-range-fill",
  Thumb = "cr-range-thumb",
}

export enum MeterPart {
  ProgressValue = "cr-progress-value",
  MeterValue = "cr-meter-value",
}

export enum MeterRegion {
  Optimum = "optimum",
  Suboptimum = "suboptimum",
  Bad = "bad",
}

export enum SelectLabelPart {
  Label = "cr-select-label",
  Arrow = "cr-select-arrow",
}

export enum SelectPopupPart {
  Backdrop = "cr-select-backdrop",
  Popup = "cr-select-popup",
  Option = "cr-select-option",
}

export enum ListboxPart {
  OptgroupLabel = "cr-optgroup-label",
}

export enum DialogPart {
  Backdrop = "cr-backdrop",
}

export enum TooltipPart {
  Box = "cr-tooltip",
  Text = "cr-tooltip-text",
}
