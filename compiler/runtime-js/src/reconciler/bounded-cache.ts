export class CrBoundedCache<V> {
  private readonly entries = new Map<string, V>();

  constructor(private readonly limit: number) {}

  get(key: string): V | undefined {
    return this.entries.get(key);
  }

  remember(key: string, value: V): V {
    if (this.entries.size >= this.limit) this.entries.clear();

    this.entries.set(key, value);

    return value;
  }

  getOrCreate(key: string, create: (key: string) => V): V {
    const hit = this.entries.get(key);

    return hit !== undefined ? hit : this.remember(key, create(key));
  }

  clear(): void {
    this.entries.clear();
  }
}
