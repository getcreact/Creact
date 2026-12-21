import {CrDOMException} from "../dom-exception.js";

export const STORAGE_QUOTA = 5 * 1024 * 1024;

function itemSize(key: string, value: string | undefined): number {
  return value === undefined ? 0 : key.length + value.length;
}

function quotaExceeded(key: string): CrDOMException {
  return new CrDOMException(`Failed to execute 'setItem' on 'Storage': Setting the value of '${key}' exceeded the quota.`, "QuotaExceededError");
}

export class StorageArea {
  private items: Map<string, string> | null = null;
  private used = 0;

  constructor(
    private readonly load: () => Map<string, string>,
    private readonly changed: () => void,
  ) {}

  map(): Map<string, string> {
    if (this.items === null) {
      this.items = this.load();
      for (const [key, value] of this.items) this.used += itemSize(key, value);
    }

    return this.items;
  }

  set(key: string, value: string): void {
    const items = this.map();
    const previous = items.get(key);
    if (previous === value) return;

    const used = this.used - itemSize(key, previous) + itemSize(key, value);
    if (used > STORAGE_QUOTA) throw quotaExceeded(key);

    items.set(key, value);
    this.used = used;
    this.changed();
  }

  remove(key: string): void {
    const items = this.map();
    const previous = items.get(key);
    if (previous === undefined) return;

    items.delete(key);
    this.used -= itemSize(key, previous);
    this.changed();
  }

  clear(): void {
    const items = this.map();
    if (items.size === 0) return;

    items.clear();
    this.used = 0;
    this.changed();
  }
}
