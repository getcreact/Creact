import {beforeEach, describe, expect, test} from "bun:test";

import {CommandRing} from "../src/reconciler/wire/command-ring.js";
import {STATIC_VALUE_IDS} from "../src/reconciler/wire/interned-table.js";
import {OP_DEFINE_KEY, OP_SET_PROPS, TAG_STR_ARR, TAG_STR_ID, TAG_UTF8} from "../src/reconciler/wire/opcodes.js";
import {allCommands, commandsWithOp, firstCommandWithOp, RingEngineMock} from "./support/ring.js";
import {type Cmd, definitionOf, entriesOf, firstEntryOf} from "./support/ring-decoder.js";

const VALUE_DEFINITION = 1;

let engine: RingEngineMock;
let ring: CommandRing;

beforeEach(() => {
  engine = new RingEngineMock();
  ring = new CommandRing(engine);
});

function referencedValueIds(cmd: Cmd): number[] {
  return (cmd.entries ?? []).flatMap((e) => {
    if (e.tag === TAG_STR_ID) return [e.value as number];

    return e.tag === TAG_STR_ARR ? (e.value as number[]) : [];
  });
}

function undefinedValueRefs(cmds: readonly Cmd[]): number[] {
  const defined = new Set(STATIC_VALUE_IDS.values());
  const missing: number[] = [];
  for (const cmd of cmds) {
    if (cmd.op === OP_DEFINE_KEY && definitionOf(cmd).kind === VALUE_DEFINITION) defined.add(definitionOf(cmd).id);

    for (const id of referencedValueIds(cmd)) if (!defined.has(id)) missing.push(id);
  }

  return missing;
}

describe("command ring interning", () => {
  test("an unknown key is defined before the setProps that uses it", () => {
    ring.setProps(1, {totallyMadeUpProp: 5}, ["totallyMadeUpProp"]);
    ring.flush();

    const define = firstCommandWithOp(engine, OP_DEFINE_KEY);
    const use = firstCommandWithOp(engine, OP_SET_PROPS);
    expect(define.offset).toBeLessThan(use.offset);
    expect(definitionOf(define).text).toBe("totallyMadeUpProp");
    expect(firstEntryOf(use).keyId).toBe(definitionOf(define).id);
  });

  test("a repeated novel value is inlined once and interned afterwards", () => {
    for (const handle of [1, 2, 3]) ring.setProps(handle, {cursor: "my-custom-cursor"}, ["cursor"]);
    ring.flush();

    expect(commandsWithOp(engine, OP_SET_PROPS).map((c) => firstEntryOf(c).tag)).toEqual([TAG_UTF8, TAG_STR_ID, TAG_STR_ID]);
  });

  test("a repeated novel value is defined after its first inline use", () => {
    for (const handle of [1, 2]) ring.setProps(handle, {cursor: "my-custom-cursor"}, ["cursor"]);
    ring.flush();

    const define = firstCommandWithOp(engine, OP_DEFINE_KEY);
    expect(define.offset).toBeGreaterThan(firstCommandWithOp(engine, OP_SET_PROPS).offset);
    expect(definitionOf(define).text).toBe("my-custom-cursor");
  });

  test("a novel value repeated within one setProps never references an undefined id", () => {
    const props = {cursor: "grab-novel", pointerEvents: "grab-novel", overflow: "grab-novel"};
    ring.setProps(1, props, Object.keys(props));
    ring.flush();

    expect(undefinedValueRefs(allCommands(engine))).toEqual([]);
  });

  test("a string array reusing a queued value never references an undefined id", () => {
    ring.setProps(1, {cursor: "queued-value", class: ["queued-value"]}, ["cursor", "class"]);
    ring.flush();

    expect(undefinedValueRefs(allCommands(engine))).toEqual([]);
  });

  test("class name arrays are interned eagerly and sent as id arrays", () => {
    ring.setProps(1, {class: ["alpha-cls", "beta-cls"]}, ["class"]);
    ring.flush();

    const definitions = commandsWithOp(engine, OP_DEFINE_KEY).map(definitionOf);
    expect(definitions.map((d) => d.text)).toEqual(["alpha-cls", "beta-cls"]);
    expect(entriesOf(firstCommandWithOp(engine, OP_SET_PROPS))).toMatchObject([{tag: TAG_STR_ARR, value: definitions.map((d) => d.id)}]);
  });
});
