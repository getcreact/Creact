import {DYNAMIC_KEY_BASE, DYNAMIC_VALUE_BASE, MAX_DYNAMIC_KEYS, MAX_DYNAMIC_VALUES} from "../../src/reconciler/wire/interned-table.js";
import {STATIC_KEYWORD_VALUES} from "../../src/reconciler/wire/static-keyword-values.js";
import {STATIC_PROP_KEYS} from "../../src/reconciler/wire/static-prop-keys.js";
import {
  DEFINE_PROP_KEY,
  OP_APPEND_CHILD,
  OP_DEFINE_KEY,
  OP_DESTROY,
  OP_INSERT_BEFORE,
  OP_REMOVE_CHILD,
  OP_RESET_TABLES,
  OP_SET_PROPS,
  OP_SET_ROOT,
  TAG_STR_ARR,
  TAG_STR_ID,
} from "../../src/reconciler/wire/opcodes.js";
import {type CrModelProps, ModelTree} from "./model-tree.js";
import {type Cmd, decode, type Entry} from "./ring-decoder.js";
import {RingEngineMock} from "./ring.js";

type CrResolved = {ok: true; value: unknown} | {ok: false; why: string};

function staticTable(names: readonly string[]): Map<number, string> {
  return new Map(names.map((name, i) => [i + 1, name] as const));
}

function inDynamicRange(id: number, base: number, max: number): boolean {
  return id >= base && id - base < max;
}

export class StrictRingHost extends RingEngineMock {
  readonly tree = new ModelTree();

  readonly failures: string[] = [];

  readonly jsonOps: string[] = [];

  private keys = staticTable(STATIC_PROP_KEYS);

  private values = staticTable(STATIC_KEYWORD_VALUES);

  flush = (n: number): number => {
    const cmds = decode(this.captureFlush(n));
    for (const cmd of cmds) {
      const why = this.injectedRejection(cmd) ?? this.apply(cmd);
      if (why !== null) return this.fail(why, cmd.offset);
    }

    return cmds.length;
  };

  setProps = (handle: number, json: string): void => {
    this.jsonOps.push(`setProps ${handle}`);
    this.tree.setProps(handle, JSON.parse(json) as CrModelProps);
  };

  appendChild = (parent: number, child: number): void => {
    this.jsonOps.push(`appendChild ${parent} ${child}`);
    this.tree.appendChild(parent, child);
  };

  removeChild = (parent: number, child: number): void => {
    this.jsonOps.push(`removeChild ${parent} ${child}`);
    this.tree.removeChild(parent, child);
  };

  insertBefore = (parent: number, child: number, before: number): void => {
    this.jsonOps.push(`insertBefore ${parent} ${child} ${before}`);
    this.tree.insertBefore(parent, child, before);
  };

  destroyPrimitive = (handle: number): void => {
    this.jsonOps.push(`destroy ${handle}`);
    this.tree.destroy(handle);
  };

  setRoot = (handle: number): void => {
    this.jsonOps.push(`setRoot ${handle}`);
    this.tree.setRoot(handle);
  };

  private injectedRejection(cmd: Cmd): string | null {
    return this.takeRejection(cmd) ? "injected rejection" : null;
  }

  private fail(why: string, offset: number): number {
    this.failures.push(why);
    this.resetTables();

    return -1 - offset;
  }

  private resetTables(): void {
    this.keys = staticTable(STATIC_PROP_KEYS);
    this.values = staticTable(STATIC_KEYWORD_VALUES);
  }

  private apply(cmd: Cmd): string | null {
    const [a = 0, b = 0, c = 0] = cmd.words;
    switch (cmd.op) {
      case OP_DEFINE_KEY:
        return this.define(cmd.define!.kind, cmd.define!.id, cmd.define!.text);
      case OP_RESET_TABLES:
        this.resetTables();

        return null;
      case OP_SET_PROPS:
        return this.applyEntries(a, cmd.entries!);
      case OP_DESTROY:
        this.tree.destroy(a);

        return null;
      case OP_APPEND_CHILD:
        this.tree.appendChild(a, b);

        return null;
      case OP_REMOVE_CHILD:
        this.tree.removeChild(a, b);

        return null;
      case OP_INSERT_BEFORE:
        this.tree.insertBefore(a, b, c);

        return null;
      case OP_SET_ROOT:
        this.tree.setRoot(a);

        return null;
      default:
        return null;
    }
  }

  private define(kind: number, id: number, text: string): string | null {
    if (kind === DEFINE_PROP_KEY) {
      if (!inDynamicRange(id, DYNAMIC_KEY_BASE, MAX_DYNAMIC_KEYS)) return "key id out of range";

      this.keys.set(id, text);

      return null;
    }

    if (!inDynamicRange(id, DYNAMIC_VALUE_BASE, MAX_DYNAMIC_VALUES)) return "value id out of range";

    this.values.set(id, text);

    return null;
  }

  private applyEntries(handle: number, entries: Entry[]): string | null {
    const props: CrModelProps = {};
    for (const entry of entries) {
      const key = this.keys.get(entry.keyId);
      if (key === undefined) return "undefined key id";

      const resolved = this.resolve(entry);
      if (!resolved.ok) return resolved.why;

      props[key] = resolved.value;
    }
    this.tree.setProps(handle, props);

    return null;
  }

  private resolve(entry: Entry): CrResolved {
    if (entry.tag === TAG_STR_ID) return this.resolveValues([entry.value as number], false);

    if (entry.tag === TAG_STR_ARR) return this.resolveValues(entry.value as number[], true);

    return {ok: true, value: entry.value};
  }

  private resolveValues(ids: number[], asArray: boolean): CrResolved {
    const texts: string[] = [];
    for (const id of ids) {
      const text = this.values.get(id);
      if (text === undefined) return {ok: false, why: "undefined value id"};

      texts.push(text);
    }

    return {ok: true, value: asArray ? texts : texts[0]};
  }
}
