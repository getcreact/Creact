import mergePropDiff from "../reconciler/wire/prop-diff.js";
import type {CrEngineDriver} from "../types/shims.js";

export type CrTestProps = Record<string, unknown>;

export interface CrTestNode {
  readonly type: string;
  readonly props: CrTestProps;
  readonly children: number[];
}

function parseProps(propsJSON: string): CrTestProps {
  return propsJSON === "" ? {} : (JSON.parse(propsJSON) as CrTestProps);
}

function insertBeforeSibling(siblings: number[], child: number, before: number): void {
  const at = siblings.indexOf(before);
  if (at >= 0) siblings.splice(at, 0, child);
  else siblings.push(child);
}

function ownText(node: CrTestNode): string {
  return typeof node.props.text === "string" ? node.props.text : "";
}

export class CrTestEngine implements CrEngineDriver {
  readonly nodes = new Map<number, CrTestNode>();

  readonly vars: Record<string, string> = {};

  root = 0;

  private nextHandle = 1;

  createPrimitive = (type: string, propsJSON: string): number => {
    const handle = this.nextHandle++;
    this.nodes.set(handle, {type, props: parseProps(propsJSON), children: []});

    return handle;
  };

  destroyPrimitive = (handle: number): void => {
    this.detach(handle);
    this.nodes.delete(handle);
  };

  setProps = (handle: number, propsJSON: string): void => {
    const node = this.nodes.get(handle);
    if (node) mergePropDiff(node.props, parseProps(propsJSON));
  };

  appendChild = (parent: number, child: number): void => {
    this.detach(child);
    this.nodes.get(parent)?.children.push(child);
  };

  removeChild = (_parent: number, child: number): void => {
    this.detach(child);
  };

  insertBefore = (parent: number, child: number, before: number): void => {
    this.detach(child);
    const siblings = this.nodes.get(parent)?.children;
    if (siblings) insertBeforeSibling(siblings, child, before);
  };

  setRoot = (handle: number): void => {
    this.root = handle;
  };

  setVars = (varsJSON: string, replace?: boolean): void => {
    if (replace) for (const name of Object.keys(this.vars)) delete this.vars[name];

    Object.assign(this.vars, JSON.parse(varsJSON) as Record<string, string>);
  };

  clear(): void {
    this.nodes.clear();
    this.setVars("{}", true);
    this.root = 0;
  }

  text(handle = this.root): string {
    const node = this.nodes.get(handle);
    if (!node) return "";

    return ownText(node) + node.children.map((child) => this.text(child)).join("");
  }

  findByProp(key: string, value: unknown): number {
    for (const [handle, node] of this.nodes) if (node.props[key] === value) return handle;

    throw new Error(`CrTestEngine: no node has ${key}=${String(value)}`);
  }

  ancestry(handle: number): number[] {
    const path: number[] = [];
    for (let at: number | undefined = handle; at !== undefined; at = this.parentOf(at)) path.push(at);

    return path;
  }

  private parentOf(handle: number): number | undefined {
    for (const [parent, node] of this.nodes) if (node.children.includes(handle)) return parent;

    return undefined;
  }

  private detach(child: number): void {
    for (const node of this.nodes.values()) {
      const at = node.children.indexOf(child);
      if (at >= 0) node.children.splice(at, 1);
    }
  }
}
