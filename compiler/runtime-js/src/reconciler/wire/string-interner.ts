import {DYNAMIC_KEY_BASE, DYNAMIC_VALUE_BASE, MAX_DYNAMIC_KEYS, MAX_DYNAMIC_VALUES, STATIC_KEY_IDS, STATIC_VALUE_IDS} from "./interned-table.js";
import {RingTablesFullError} from "./ring-support.js";

const MAX_INTERNED_VALUE_LENGTH = 24;

const RESET_HEADROOM = 1024;

const KEY_ID_SPACE = 0x10000;

enum Freeform {
  Unknown = 0,
  No = 1,
  Yes = 2,
}

const FREEFORM_VALUE_KEYS: ReadonlySet<string> = new Set([
  "text",
  "textValue",
  "value",
  "placeholder",
  "src",
  "asset",
  "imageAsset",
  "id",
  "testID",
  "name",
  "transform",
  "boxShadow",
  "textShadow",
  "filter",
  "backgroundImage",
  "uv",
  "slices",
  "assetSize",
  "markup",
]);

type CrWriteDefine = (id: number, text: string) => void;

function restoreStatic(ids: Map<string, number>, statics: ReadonlyMap<string, number>): void {
  ids.clear();
  for (const [text, id] of statics) ids.set(text, id);
}

export class StringInterner {
  private readonly keyIdMap = new Map<string, number>(STATIC_KEY_IDS);

  private readonly valueIdMap = new Map<string, number>(STATIC_VALUE_IDS);

  readonly keyIds: ReadonlyMap<string, number> = this.keyIdMap;

  readonly valueIds: ReadonlyMap<string, number> = this.valueIdMap;

  private readonly queuedValueIds = new Map<string, number>();

  private readonly freeformByKeyId = new Uint8Array(KEY_ID_SPACE);

  private nextKeyId = DYNAMIC_KEY_BASE;

  private nextValueId = DYNAMIC_VALUE_BASE;

  get nearlyFull(): boolean {
    return this.nextKeyId - DYNAMIC_KEY_BASE > MAX_DYNAMIC_KEYS - RESET_HEADROOM || this.nextValueId - DYNAMIC_VALUE_BASE > MAX_DYNAMIC_VALUES - RESET_HEADROOM;
  }

  get hasQueuedDefines(): boolean {
    return this.queuedValueIds.size !== 0;
  }

  reset(): void {
    restoreStatic(this.keyIdMap, STATIC_KEY_IDS);
    restoreStatic(this.valueIdMap, STATIC_VALUE_IDS);
    this.queuedValueIds.clear();
    this.freeformByKeyId.fill(Freeform.Unknown);
    this.nextKeyId = DYNAMIC_KEY_BASE;
    this.nextValueId = DYNAMIC_VALUE_BASE;
  }

  allocateKeyId(): number {
    if (this.nextKeyId - DYNAMIC_KEY_BASE >= MAX_DYNAMIC_KEYS) throw new RingTablesFullError();

    return this.nextKeyId++;
  }

  bindKey(key: string, id: number): void {
    this.keyIdMap.set(key, id);
  }

  internedValueId(keyId: number, key: string, value: string): number | undefined {
    if (value.length > MAX_INTERNED_VALUE_LENGTH || this.isFreeform(keyId, key)) return undefined;

    const id = this.valueIdMap.get(value);
    if (id === undefined) this.queueValueDefine(value);

    return id;
  }

  writeQueuedDefines(write: CrWriteDefine): void {
    for (const [value, id] of this.queuedValueIds) {
      write(id, value);
      this.valueIdMap.set(value, id);
    }
    this.queuedValueIds.clear();
  }

  defineValue(value: string, write: CrWriteDefine): number {
    const id = this.queuedValueIds.get(value) ?? this.allocateValueId();
    if (id === undefined) throw new RingTablesFullError();

    write(id, value);
    this.queuedValueIds.delete(value);
    this.valueIdMap.set(value, id);

    return id;
  }

  private isFreeform(keyId: number, key: string): boolean {
    let known = this.freeformByKeyId[keyId] ?? Freeform.Unknown;
    if (known === Freeform.Unknown) {
      known = FREEFORM_VALUE_KEYS.has(key) ? Freeform.Yes : Freeform.No;
      this.freeformByKeyId[keyId] = known;
    }

    return known === Freeform.Yes;
  }

  private queueValueDefine(value: string): void {
    if (this.queuedValueIds.has(value)) return;

    const id = this.allocateValueId();
    if (id !== undefined) this.queuedValueIds.set(value, id);
  }

  private allocateValueId(): number | undefined {
    if (this.nextValueId - DYNAMIC_VALUE_BASE >= MAX_DYNAMIC_VALUES) return undefined;

    return this.nextValueId++;
  }
}
