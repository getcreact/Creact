import {customValidity} from "./validity-constraints.js";
import type {CrField, CrValidityFlag} from "./validity-types.js";

const MISSING_MESSAGES: Readonly<Record<string, string>> = {
  checkbox: "Please check this box if you want to proceed.",
  radio: "Please select one of these options.",
  select: "Please select an item in the list.",
  file: "Please select a file.",
};

function missingMessage(field: CrField): string {
  return MISSING_MESSAGES[field.type] ?? "Please fill out this field.";
}

function typeMismatchMessage(field: CrField): string {
  return field.type === "email" ? "Please enter an email address." : "Please enter a URL.";
}

function lengthMessage(field: CrField, change: string, limit: unknown, bound: string): string {
  return `Please ${change} this text to ${String(limit)} characters or ${bound} (you are currently using ${field.value.length} characters).`;
}

function badInputMessage(field: CrField): string {
  return field.type === "number" ? "Please enter a number." : "Please enter a valid value.";
}

const MESSAGES: Readonly<Record<CrValidityFlag, (field: CrField) => string>> = {
  customError: (field) => customValidity(field.node),
  valueMissing: missingMessage,
  typeMismatch: typeMismatchMessage,
  patternMismatch: () => "Please match the requested format.",
  tooLong: (field) => lengthMessage(field, "shorten", field.props.maxLength, "less"),
  tooShort: (field) => lengthMessage(field, "lengthen", field.props.minLength, "more"),
  rangeUnderflow: (field) => `Value must be greater than or equal to ${String(field.props.min)}.`,
  rangeOverflow: (field) => `Value must be less than or equal to ${String(field.props.max)}.`,
  stepMismatch: () => "Please enter a valid value.",
  badInput: badInputMessage,
};

export function validationMessageFor(field: CrField, failed: CrValidityFlag | null): string {
  return failed === null ? "" : MESSAGES[failed](field);
}
