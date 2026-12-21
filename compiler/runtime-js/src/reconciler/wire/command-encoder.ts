import {DevWarningKind, devWarnOnce} from "../style/dev-warnings.js";
import {isEncodable, isNumberArray} from "./entry-values.js";
import {DEFINE_PROP_KEY, DEFINE_VALUE, OP_RESET_TABLES, TAG_BOOL, TAG_NULL, TAG_STR_ARR, TAG_STR_ID} from "./opcodes.js";
import {PropsFrameWriter} from "./props-frame-writer.js";
import {StringInterner} from "./string-interner.js";

function warnUnsentObject(key: string): void {
  devWarnOnce(`unsent-object:${key}`, DevWarningKind.ElementProp, `prop ${key} has an object value, which the host cannot receive, so it is dropped`);
}

export class CommandEncoder extends PropsFrameWriter {
  private readonly interner = new StringInterner();

  private readonly keyIds = this.interner.keyIds;

  private readonly valueIds = this.interner.valueIds;

  private readonly writeValueDefineNow = (id: number, text: string): void => {
    const handle = this.suspendFrame();
    this.writeDefine(DEFINE_VALUE, id, text);
    this.resumeFrame(handle);
  };

  private readonly writeQueuedValueDefine = (id: number, text: string): void => {
    this.writeDefine(DEFINE_VALUE, id, text);
  };

  forgetTables(): void {
    this.interner.reset();
  }

  treeCommand(header: number, argWords: number, a: number, b: number, c: number): void {
    this.beginCommand(header, argWords);
    this.u32(a);
    if (argWords > 1) this.u32(b);

    if (argWords > 2) this.u32(c);
  }

  setProps(handle: number, props: Record<string, unknown>, keys: string[]): void {
    this.resetTablesIfNearlyFull();
    this.writeQueuedDefines();
    this.openFrame(handle);
    for (let i = 0; i < keys.length; i++) {
      const key = keys[i];
      if (key === undefined) continue;

      const value = props[key];
      if (value === undefined) continue;

      const keyId = this.keyIds.get(key);
      if (keyId !== undefined) this.writeEntry(keyId, key, value);
      else if (isEncodable(value)) this.writeEntry(this.defineKey(key), key, value);
    }
    this.closeFrame();
  }

  private resetTablesIfNearlyFull(): void {
    if (!this.interner.nearlyFull) return;

    this.interner.reset();
    this.reserve(4);
    this.u32(OP_RESET_TABLES);
    this.stats.commands++;
    this.stats.tableResets++;
  }

  private beginCommand(header: number, argWords: number): void {
    this.writeQueuedDefines();
    this.reserve(4 + argWords * 4);
    this.u32(header);
    this.stats.commands++;
  }

  private writeQueuedDefines(): void {
    if (this.interner.hasQueuedDefines) this.interner.writeQueuedDefines(this.writeQueuedValueDefine);
  }

  private defineKey(key: string): number {
    const id = this.interner.allocateKeyId();
    const handle = this.suspendFrame();
    this.writeDefine(DEFINE_PROP_KEY, id, key);
    this.resumeFrame(handle);
    this.interner.bindKey(key, id);

    return id;
  }

  private writeEntry(keyId: number, key: string, value: unknown): void {
    if (typeof value === "number") {
      this.writeNumberEntry(keyId, value);
    } else if (typeof value === "string") {
      this.writeStringEntry(keyId, key, value);
    } else if (typeof value === "boolean") {
      this.reserve(4);
      this.entryHeader(keyId, TAG_BOOL, value ? 1 : 0);
    } else if (value === null) {
      this.reserve(4);
      this.entryHeader(keyId, TAG_NULL);
    } else if (Array.isArray(value)) {
      this.writeArrayEntry(keyId, value);
    } else if (typeof value === "object") {
      warnUnsentObject(key);
    }
  }

  private writeStringEntry(keyId: number, key: string, text: string): void {
    const id = this.interner.internedValueId(keyId, key, text);
    if (id === undefined) {
      this.writeUtf8Entry(keyId, text);

      return;
    }

    this.reserve(8);
    this.entryHeader(keyId, TAG_STR_ID);
    this.u32(id);
  }

  private writeArrayEntry(keyId: number, values: unknown[]): void {
    if (isNumberArray(values)) {
      this.writeNumberArrayEntry(keyId, values);
    } else {
      this.writeStringArrayEntry(keyId, values);
    }
  }

  private writeStringArrayEntry(keyId: number, values: unknown[]): void {
    const ids: number[] = [];
    for (let i = 0; i < values.length; i++) {
      const text = String(values[i]);
      ids.push(this.valueIds.get(text) ?? this.interner.defineValue(text, this.writeValueDefineNow));
    }
    this.reserve(8 + ids.length * 4);
    this.countedEntryHeader(keyId, TAG_STR_ARR, ids.length);
    for (const id of ids) this.u32(id);
  }
}
