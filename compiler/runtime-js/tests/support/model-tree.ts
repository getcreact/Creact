import type {JsonEngineMock} from "./json-engine.js";

export type CrModelProps = Record<string, unknown>;

interface CrModelNode {
  props: CrModelProps;
  children: number[];
}

interface CrReplayedNode extends CrModelNode {
  type: string;
}

function mergeProps(props: CrModelProps, diff: CrModelProps): void {
  for (const key in diff) {
    if (diff[key] === null) delete props[key];
    else props[key] = diff[key];
  }
}

function detach(nodes: Map<number, CrModelNode>, child: number): void {
  for (const n of nodes.values()) {
    const at = n.children.indexOf(child);
    if (at >= 0) n.children.splice(at, 1);
  }
}

function insertChildBefore(siblings: number[], child: number, before: number): void {
  const at = siblings.indexOf(before);
  if (at >= 0) siblings.splice(at, 0, child);
  else siblings.push(child);
}

export class ModelTree {
  readonly nodes = new Map<number, CrModelNode>();

  root = 0;

  setProps(handle: number, diff: CrModelProps): void {
    mergeProps(this.node(handle).props, diff);
  }

  appendChild(parent: number, child: number): void {
    detach(this.nodes, child);
    this.node(parent).children.push(child);
  }

  insertBefore(parent: number, child: number, before: number): void {
    detach(this.nodes, child);
    insertChildBefore(this.node(parent).children, child, before);
  }

  removeChild(_parent: number, child: number): void {
    detach(this.nodes, child);
  }

  destroy(handle: number): void {
    detach(this.nodes, handle);
    this.nodes.delete(handle);
  }

  setRoot(handle: number): void {
    this.root = handle;
  }

  propsOf(handle: number): CrModelProps {
    const node = this.nodes.get(handle);
    if (!node) throw new Error(`handle ${handle} is not in the model tree`);

    return node.props;
  }

  private node(handle: number): CrModelNode {
    let node = this.nodes.get(handle);
    if (!node) {
      node = {props: {}, children: []};
      this.nodes.set(handle, node);
    }

    return node;
  }
}

function replayCall(nodes: Map<number, CrReplayedNode>, op: string, args: unknown[]): void {
  const [a, b, c] = args as [number, number, number];
  if (op === "createPrimitive") {
    nodes.set(c, {type: String(args[0]), props: JSON.parse(String(args[1]) || "{}"), children: []});
  } else if (op === "setProps") {
    const node = nodes.get(a);
    if (node) mergeProps(node.props, JSON.parse(String(args[1])));
  } else if (op === "appendChild") {
    detach(nodes, b);
    nodes.get(a)?.children.push(b);
  } else if (op === "insertBefore") {
    detach(nodes, b);
    const siblings = nodes.get(a)?.children;
    if (siblings) insertChildBefore(siblings, b, c);
  } else if (op === "removeChild") {
    detach(nodes, b);
  } else if (op === "destroyPrimitive") {
    nodes.delete(a);
  }
}

export function replayTree(engine: JsonEngineMock): Map<number, CrReplayedNode> {
  const nodes = new Map<number, CrReplayedNode>();
  for (const {op, args} of engine.calls) replayCall(nodes, op, args);

  return nodes;
}
