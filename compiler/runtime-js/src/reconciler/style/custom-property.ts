const CUSTOM_PROPERTY_PREFIX = "--";

export function isCustomPropertyName(name: string): boolean {
  return name.startsWith(CUSTOM_PROPERTY_PREFIX);
}

export function stripCustomPropertyPrefix(name: string): string {
  return isCustomPropertyName(name) ? name.slice(CUSTOM_PROPERTY_PREFIX.length) : name;
}
