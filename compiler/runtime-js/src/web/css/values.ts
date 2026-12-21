import {isCustomPropertyName} from "../../reconciler/style/custom-property.js";
import {splitTopLevelCommas, splitTopLevelSpaces} from "../../reconciler/style/text-scan.js";
import {ALIGN_PROPS, RENAMED_PROPS, UNITLESS_PROPS} from "./property-tables.js";

export function camelToKebab(name: string): string {
  if (isCustomPropertyName(name)) return name;

  return name.replace(/[A-Z]/g, (upper) => `-${upper.toLowerCase()}`);
}

export function cssPropertyName(property: string): string {
  return RENAMED_PROPS[property] ?? camelToKebab(property);
}

function alignValue(value: string): string {
  const trimmed = value.trim();
  if (trimmed === "start") return "flex-start";

  if (trimmed === "end") return "flex-end";

  return trimmed;
}

export function formatValue(property: string, raw: unknown): string | null {
  if (typeof raw === "number") {
    if (!Number.isFinite(raw)) return null;

    return UNITLESS_PROPS.has(property) ? String(raw) : `${raw}px`;
  }

  if (typeof raw === "string") {
    if (raw.length === 0) return null;

    return ALIGN_PROPS.has(property) ? alignValue(raw) : raw;
  }

  if (Array.isArray(raw)) {
    const parts = raw.map((item) => formatValue(property, item)).filter((part) => part !== null);

    return parts.length > 0 ? parts.join(" ") : null;
  }

  return null;
}

export function isSingleToken(value: string): boolean {
  const trimmed = value.trim();

  return splitTopLevelSpaces(trimmed).length === 1 && splitTopLevelCommas(trimmed).length === 1;
}

function toNumbers(raw: unknown): number[] | null {
  if (typeof raw === "string") {
    const tokens = raw.split(/[\s,]+/).filter(Boolean);

    return tokens.map(Number);
  }

  if (Array.isArray(raw)) return raw.map(Number);

  if (typeof raw === "number") return [raw];

  return null;
}

export function numberList(raw: unknown): number[] | null {
  const parts = toNumbers(raw);

  return parts?.every(Number.isFinite) ? parts : null;
}
