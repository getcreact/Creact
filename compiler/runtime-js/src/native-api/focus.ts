import {handleOf} from "../dom/handle.js";
import {native} from "../dom/native.js";
import type {CrOptionalNodeRef} from "./types.js";

export default function setFocus(node: CrOptionalNodeRef): void {
  native()?.setFocus(node ? handleOf(node) : 0);
}
