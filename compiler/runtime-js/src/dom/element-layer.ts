import type {CrInstance} from "../reconciler/instance-types.js";
import type {CrValidityState} from "../reconciler/validity-types.js";
import {warnOnce} from "./warn.js";

export interface CrElementLayer {
  checked(node: CrInstance): boolean;
  value(node: CrInstance): string;
  selectedIndex(node: CrInstance): number;
  options(select: CrInstance): CrInstance[];
  selectedOptions(select: CrInstance): CrInstance[];
  selected(option: CrInstance): boolean;
  open(node: CrInstance): boolean;
  showModal(dialog: CrInstance): void;
  show(dialog: CrInstance): void;
  close(dialog: CrInstance, returnValue?: string): void;
  requestClose(dialog: CrInstance, returnValue?: string): void;
  returnValue(dialog: CrInstance): string;
  setReturnValue(dialog: CrInstance, value: string): void;
  requestSubmit(form: CrInstance, submitter: CrInstance | null): void;
  submit(form: CrInstance): void;
  reset(form: CrInstance): void;
  formControls(form: CrInstance): CrInstance[];
  validity(node: CrInstance): CrValidityState | undefined;
  validationMessage(node: CrInstance): string;
  willValidate(node: CrInstance): boolean;
  checkValidity(node: CrInstance): boolean;
  reportValidity(node: CrInstance): boolean;
  setCustomValidity(node: CrInstance, message: string): void;
  defaultActions(node: CrInstance, type: string, prevented: boolean): void;
}

const layer: Partial<CrElementLayer> = {};

export const elementLayer: Readonly<Partial<CrElementLayer>> = layer;

export function installElementLayer(part: Partial<CrElementLayer>): void {
  Object.assign(layer, part);
}

export function layerAction<K extends keyof CrElementLayer>(name: K): CrElementLayer[K] | null {
  const action = layer[name];
  if (!action) warnOnce(`element.${name}() needs the creact element layer (the reconciler)`);

  return (action as CrElementLayer[K] | undefined) ?? null;
}
