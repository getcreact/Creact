import type {PrimitiveTypeName} from "../../reconciler/wire/opcodes.js";
import type {CrDeclarations, CrDomElement} from "../types.js";

export interface CrWebNode {
  readonly handle: number;
  readonly type: PrimitiveTypeName;
  readonly element: CrDomElement;
  props: Record<string, unknown>;
  css: CrDeclarations;
  attrs: CrDeclarations;
  text: string | null;
  parent: CrWebNode | null;
  readonly children: CrWebNode[];
}
