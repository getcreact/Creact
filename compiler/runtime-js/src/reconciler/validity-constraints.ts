import {elementState, reactPropsOf} from "./elements/element-record.js";
import {selectValues} from "./elements/options.js";
import {controlChecked} from "./elements/view.js";
import {radioGroup} from "./form-owner.js";
import type {CrInstance} from "./instance-types.js";
import type {CrField, CrValidityFlag} from "./validity-types.js";
import {isAbsoluteUrl, isEmail, matchesPattern, splitEmailList} from "./validity-syntax.js";
import {allowedStep, type CrRangeType, isOffStep, parseBound, rangeTypeOf} from "./validity-values.js";

export const VALIDITY_FLAGS: readonly CrValidityFlag[] = [
  "customError",
  "valueMissing",
  "typeMismatch",
  "patternMismatch",
  "tooLong",
  "tooShort",
  "rangeUnderflow",
  "rangeOverflow",
  "stepMismatch",
  "badInput",
];

const NO_VALUE_REQUIRED_TYPES: ReadonlySet<string> = new Set(["range", "color", "image", "submit"]);

const PATTERN_TYPES: ReadonlySet<string> = new Set(["text", "search", "url", "tel", "email", "password"]);

interface CrRangedValue {
  readonly range: CrRangeType;
  readonly value: number;
  readonly min: number | null;
  readonly max: number | null;
}

function radioMissing(radio: CrInstance): boolean {
  const group = radioGroup(radio);

  return group.some((member) => !!reactPropsOf(member).required) && !group.some(controlChecked);
}

function valueMissing(field: CrField): boolean {
  const {node, props, tag, type} = field;
  if (type === "radio") return radioMissing(node);

  if (!props.required || tag === "button" || NO_VALUE_REQUIRED_TYPES.has(type)) return false;

  if (tag === "select") return selectValues(node).every((value) => value === "");

  if (type === "checkbox") return !controlChecked(node);

  return field.value === "";
}

function enteredValues(field: CrField): string[] {
  return field.type === "email" && field.props.multiple ? splitEmailList(field.value) : [field.value];
}

function typeMismatch(field: CrField): boolean {
  if (field.value === "") return false;

  if (field.type === "email") return !enteredValues(field).every(isEmail);

  return field.type === "url" && !isAbsoluteUrl(field.value);
}

function patternMismatch(field: CrField): boolean {
  const {pattern} = field.props;
  if (typeof pattern !== "string" || field.value === "" || !PATTERN_TYPES.has(field.type)) return false;

  return !enteredValues(field).every((value) => matchesPattern(pattern, value));
}

function lengthLimit(field: CrField, prop: "maxLength" | "minLength"): number | null {
  if (!PATTERN_TYPES.has(field.type) && field.tag !== "textarea") return null;

  if (elementState(field.node).editedByUser !== true) return null;

  const limit = Number(field.props[prop]);

  return field.props[prop] != null && Number.isInteger(limit) && limit >= 0 ? limit : null;
}

function tooLong(field: CrField): boolean {
  const limit = lengthLimit(field, "maxLength");

  return limit !== null && field.value.length > limit;
}

function tooShort(field: CrField): boolean {
  const limit = lengthLimit(field, "minLength");

  return limit !== null && field.value !== "" && field.value.length < limit;
}

function rangedValue(field: CrField): CrRangedValue | null {
  const range = rangeTypeOf(field.type);
  const value = range?.parse(field.value) ?? null;
  if (range === null || value === null) return null;

  const {min, max} = field.props;

  return {range, value, min: parseBound(range, min), max: parseBound(range, max)};
}

function isReversedTimeRange(field: CrField, min: number, max: number): boolean {
  return field.type === "time" && min > max;
}

function rangeUnderflow(field: CrField): boolean {
  const ranged = rangedValue(field);
  if (ranged === null || ranged.min === null) return false;

  if (ranged.max !== null && isReversedTimeRange(field, ranged.min, ranged.max)) return ranged.value < ranged.min && ranged.value > ranged.max;

  return ranged.value < ranged.min;
}

function rangeOverflow(field: CrField): boolean {
  const ranged = rangedValue(field);
  if (ranged === null || ranged.max === null) return false;

  if (ranged.min !== null && isReversedTimeRange(field, ranged.min, ranged.max)) return ranged.value < ranged.min && ranged.value > ranged.max;

  return ranged.value > ranged.max;
}

function stepBase(field: CrField, ranged: CrRangedValue): number {
  return ranged.min ?? parseBound(ranged.range, field.props.defaultValue) ?? ranged.range.defaultBase;
}

function stepMismatch(field: CrField): boolean {
  const ranged = rangedValue(field);
  const step = ranged && allowedStep(ranged.range, field.props.step);
  if (ranged === null || step === null) return false;

  return isOffStep(ranged.value, stepBase(field, ranged), step);
}

function badInput(field: CrField): boolean {
  const range = rangeTypeOf(field.type);

  return range !== null && field.value !== "" && range.parse(field.value) === null;
}

export function customValidity(node: CrInstance): string {
  const message = elementState(node).customValidity;

  return typeof message === "string" ? message : "";
}

function customError(field: CrField): boolean {
  return customValidity(field.node) !== "";
}

const CONSTRAINTS: Readonly<Record<CrValidityFlag, (field: CrField) => boolean>> = {
  customError,
  valueMissing,
  typeMismatch,
  patternMismatch,
  tooLong,
  tooShort,
  rangeUnderflow,
  rangeOverflow,
  stepMismatch,
  badInput,
};

export function failsConstraint(flag: CrValidityFlag, field: CrField): boolean {
  return CONSTRAINTS[flag](field);
}
