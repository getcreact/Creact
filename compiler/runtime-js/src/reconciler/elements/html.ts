import setFocus from "../../native-api/focus.js";
import type {CrNodeHandle} from "../types.js";
import {isMounted} from "./element-tree.js";
import {reactPropsOf} from "./element-record.js";
import {registerElementBehavior} from "./registry.js";
import type {CrElementBehavior} from "./types.js";

const imgBehavior: CrElementBehavior = {
  props(props) {
    if (props.src === undefined || props.asset !== undefined) return props;

    const {src, ...rest} = props;

    return {...rest, asset: src};
  },
};

const autoFocusBehavior: CrElementBehavior = {
  mounted(node) {
    if (!reactPropsOf(node).autoFocus) return;

    queueMicrotask(() => {
      if (isMounted(node)) setFocus(node.hostHandle as CrNodeHandle);
    });
  },
};

export default function installHtmlDefaults(): void {
  registerElementBehavior("img", imgBehavior);
  registerElementBehavior("*", autoFocusBehavior);
}
