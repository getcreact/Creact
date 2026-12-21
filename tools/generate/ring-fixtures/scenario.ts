import {MAX_IMMEDIATE} from "../../../compiler/runtime-js/src/reconciler/wire/entry-values.js";
import {PRIMITIVE_TYPES, longFormProps, randomProps} from "./props.js";
import type {SeededRandom} from "./random.js";
import type {FixtureRecorder} from "./recorder.js";
import wireAt from "./wire-at.js";

const SHORT_FORM_LIMIT = MAX_IMMEDIATE + 1;

const COLUMN_COUNT = 4;

function createWithProps(recorder: FixtureRecorder, random: SeededRandom, type: string, depth: number): number {
  const wire = recorder.create(type);
  recorder.setProps(wire, randomProps(random, type, depth));

  return wire;
}

function buildRoot(recorder: FixtureRecorder): number {
  const root = recorder.create("box");
  recorder.setProps(root, {flexDirection: "column", width: 1280, height: 720, padding: 8});
  recorder.setRoot(root);

  return root;
}

function buildColumns(recorder: FixtureRecorder, random: SeededRandom, root: number): number[] {
  const columns: number[] = [];
  for (let index = 0; index < COLUMN_COUNT; index++) {
    const column = createWithProps(recorder, random, "box", 0);
    recorder.appendChild(root, column);
    columns.push(column);
  }

  return columns;
}

function buildChildren(recorder: FixtureRecorder, random: SeededRandom, column: number): number[] {
  const children: number[] = [];
  const count = 4 + random.int(4);
  for (let index = 0; index < count; index++) {
    const type = random.pick(PRIMITIVE_TYPES);
    const child = createWithProps(recorder, random, type, 1);
    recorder.appendChild(column, child);
    children.push(child);
    if (type === "box" && random.chance(0.6)) {
      const leaf = createWithProps(recorder, random, random.pick(PRIMITIVE_TYPES), 2);
      recorder.appendChild(child, leaf);
    }
  }

  return children;
}

function fillColumn(recorder: FixtureRecorder, random: SeededRandom, columns: readonly number[], column: number): void {
  const children = buildChildren(recorder, random, column);
  if (children.length >= 3) {
    const inserted = createWithProps(recorder, random, "text", 1);
    recorder.insertBefore(column, inserted, wireAt(children, 1));
  }

  if (children.length >= 2 && random.chance(0.7)) {
    const moved = wireAt(children, children.length - 1);
    recorder.removeChild(column, moved);
    recorder.appendChild(wireAt(columns, 0), moved);
  }

  if (children.length >= 4 && random.chance(0.6)) recorder.destroy(wireAt(children, 2));
}

function restyleAll(recorder: FixtureRecorder, random: SeededRandom, root: number): void {
  for (const wire of [...recorder.nodes.keys()].sort((a, b) => a - b)) {
    if (wire === root) continue;

    recorder.setProps(wire, randomProps(random, recorder.typeOf(wire), 1));
  }
}

export function recordScenario(recorder: FixtureRecorder, random: SeededRandom): void {
  const root = buildRoot(recorder);
  const columns = buildColumns(recorder, random, root);
  for (const column of columns) fillColumn(recorder, random, columns, column);
  restyleAll(recorder, random, root);

  const longForm = recorder.create("text");
  recorder.setProps(longForm, longFormProps(SHORT_FORM_LIMIT));
  recorder.appendChild(wireAt(columns, 1), longForm);
  recorder.flush();
}
