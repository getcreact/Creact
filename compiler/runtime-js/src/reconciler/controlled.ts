import {reactPropsOf} from "./elements/element-record.js";
import {opSetProps} from "./host-ops.js";
import {nodeForHandle} from "./node-registry.js";
import {flushSyncWork} from "./sync-work.js";

export function restoreControlledValue(handle: number, event: Readonly<Record<string, unknown>>): void {
  flushSyncWork();
  const node = nodeForHandle(handle);
  if (node?.type !== "textinput" || reactPropsOf(node).value == null) return;

  const shown = String(node.hostProps.value ?? "");
  if (shown !== event.value) opSetProps(handle, {value: shown});
}
