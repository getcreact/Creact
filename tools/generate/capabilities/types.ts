export interface NativeCapabilities {
  readonly paint: readonly string[];
  readonly layout: readonly string[];
  readonly motion: readonly string[];
}

export interface NativeKeySources {
  readonly paint: string;
  readonly layout: string;
  readonly motion: string;
}
