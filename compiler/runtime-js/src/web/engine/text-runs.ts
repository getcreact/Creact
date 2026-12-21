import type {CrDomDocument, CrDomElement} from "../types.js";
import type {CrWebNode} from "./types.js";

const LINE_BREAK = " ";

const SPAN_CLASS = "cr-span";

const ROOT_PARENT = -1;

const NUMBERS_PER_RUN = 4;

interface CrRun {
  readonly handle: number;
  readonly parent: number;
  readonly start: number;
  readonly end: number;
}

interface CrTextRunsState {
  readonly key: string;
  readonly spans: readonly CrWebNode[];
}

interface CrRunsLayout {
  readonly document: CrDomDocument;
  readonly owner: CrWebNode;
  readonly text: string;
  readonly runs: readonly CrRun[];
  readonly nodes: readonly (CrWebNode | null)[];
}

const states = new WeakMap<CrWebNode, CrTextRunsState>();

function parseRuns(encoded: unknown): CrRun[] | null {
  if (typeof encoded !== "string" || encoded.length === 0) return null;

  const numbers = encoded.split(",").map(Number);
  if (numbers.length % NUMBERS_PER_RUN !== 0 || numbers.some((value) => !Number.isFinite(value))) return null;

  const runs: CrRun[] = [];
  for (let index = 0; index < numbers.length; index += NUMBERS_PER_RUN) {
    const [handle, parent, start, end] = numbers.slice(index, index + NUMBERS_PER_RUN);
    runs.push({handle, parent, start, end});
  }

  return runs;
}

function clear(element: CrDomElement): void {
  while (element.firstChild) element.removeChild(element.firstChild);
}

function appendText(document: CrDomDocument, into: CrDomElement, text: string): void {
  text.split(LINE_BREAK).forEach((line, index) => {
    if (index > 0) into.appendChild(document.createElement("br"));

    if (line.length > 0) into.appendChild(document.createTextNode(line));
  });
}

export function textRunSpans(owner: CrWebNode): readonly CrWebNode[] {
  return states.get(owner)?.spans ?? [];
}

function releaseSpans(owner: CrWebNode): void {
  const state = states.get(owner);
  if (!state) return;

  for (const span of state.spans) {
    const parent = span.parent;
    if (parent === owner || (parent !== null && state.spans.includes(parent))) span.parent = null;
  }

  states.delete(owner);
}

function restorePlainText(owner: CrWebNode, text: string): void {
  if (!states.has(owner)) return;

  releaseSpans(owner);
  clear(owner.element);
  owner.element.textContent = text;
  owner.text = text;
}

function isSpan(layout: CrRunsLayout, node: CrWebNode | null): node is CrWebNode {
  return node !== null && node !== layout.owner;
}

function adoptSpans(layout: CrRunsLayout): void {
  layout.runs.forEach((run, index) => {
    const node = layout.nodes[index];
    if (!isSpan(layout, node)) return;

    clear(node.element);
    if (!node.element.className.split(" ").includes(SPAN_CLASS)) node.element.className += ` ${SPAN_CLASS}`;

    node.parent = run.parent >= 0 ? (layout.nodes[run.parent] ?? layout.owner) : layout.owner;
  });
}

function fill(layout: CrRunsLayout, into: CrDomElement, parent: number, from: number, to: number): void {
  const {document, text, runs, nodes} = layout;
  let at = from;
  runs.forEach((run, index) => {
    if (run.parent !== parent) return;

    appendText(document, into, text.slice(at, run.start));
    at = run.end;
    const node = nodes[index] ?? null;
    const ownText = text.slice(run.start, run.end);
    if (!isSpan(layout, node)) {
      appendText(document, into, ownText);
    } else if (ownText === LINE_BREAK) {
      into.appendChild(document.createElement("br"));
    } else {
      into.appendChild(node.element);
      fill(layout, node.element, index, run.start, run.end);
    }
  });

  appendText(document, into, text.slice(at, to));
}

export function applyTextRuns(owner: CrWebNode, document: CrDomDocument, lookup: (handle: number) => CrWebNode | null): boolean {
  const runs = parseRuns(owner.props.textRuns);
  const text = typeof owner.props.text === "string" ? owner.props.text : "";
  if (!runs) {
    restorePlainText(owner, text);

    return false;
  }

  const key = `${String(owner.props.textRuns)}\u0000${text}`;
  if (states.get(owner)?.key === key) return true;

  releaseSpans(owner);
  const layout: CrRunsLayout = {document, owner, text, runs, nodes: runs.map((run) => lookup(run.handle))};
  adoptSpans(layout);
  clear(owner.element);
  fill(layout, owner.element, ROOT_PARENT, 0, text.length);
  owner.text = text;
  states.set(owner, {key, spans: layout.nodes.filter((node) => isSpan(layout, node))});

  return true;
}
