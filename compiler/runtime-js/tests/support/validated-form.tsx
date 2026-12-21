/** @jsxImportSource ../../src */
import type {ReactNode} from "react";

import type {CrElement} from "../../src/dom/element.js";
import type {CrRoot} from "../../src/reconciler/root.js";
import type {CrValidityState} from "../../src/reconciler/validity-types.js";
import {mount} from "./render.js";

export interface CrValidatedForm {
  readonly root: CrRoot;
  readonly form: CrElement;
  control(id: string): CrElement;
}

export function validityOf(element: CrElement): CrValidityState {
  const validity = element.validity;
  if (!validity) throw new Error(`#${element.id} has no validity state`);

  return validity;
}

export async function mountValidatedForm(children: ReactNode): Promise<CrValidatedForm> {
  const ref = {current: null as CrElement | null};
  const root = await mount(<form ref={ref}>{children}</form>);
  const form = ref.current;
  if (!form) throw new Error("the form ref was not attached");

  return {
    root,
    form,
    control(id: string): CrElement {
      const element = form.querySelector(`#${id}`);
      if (!element) throw new Error(`no control #${id} in the form`);

      return element;
    },
  };
}
