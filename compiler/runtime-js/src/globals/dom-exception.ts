import {defineHidden, defineTag, installMissing} from "./webidl/define.js";

const LEGACY_ERRORS: readonly (readonly [constant: string, name?: string])[] = [
  ["INDEX_SIZE_ERR", "IndexSizeError"],
  ["DOMSTRING_SIZE_ERR"],
  ["HIERARCHY_REQUEST_ERR", "HierarchyRequestError"],
  ["WRONG_DOCUMENT_ERR", "WrongDocumentError"],
  ["INVALID_CHARACTER_ERR", "InvalidCharacterError"],
  ["NO_DATA_ALLOWED_ERR"],
  ["NO_MODIFICATION_ALLOWED_ERR", "NoModificationAllowedError"],
  ["NOT_FOUND_ERR", "NotFoundError"],
  ["NOT_SUPPORTED_ERR", "NotSupportedError"],
  ["INUSE_ATTRIBUTE_ERR", "InUseAttributeError"],
  ["INVALID_STATE_ERR", "InvalidStateError"],
  ["SYNTAX_ERR", "SyntaxError"],
  ["INVALID_MODIFICATION_ERR", "InvalidModificationError"],
  ["NAMESPACE_ERR", "NamespaceError"],
  ["INVALID_ACCESS_ERR", "InvalidAccessError"],
  ["VALIDATION_ERR"],
  ["TYPE_MISMATCH_ERR", "TypeMismatchError"],
  ["SECURITY_ERR", "SecurityError"],
  ["NETWORK_ERR", "NetworkError"],
  ["ABORT_ERR", "AbortError"],
  ["URL_MISMATCH_ERR", "URLMismatchError"],
  ["QUOTA_EXCEEDED_ERR", "QuotaExceededError"],
  ["TIMEOUT_ERR", "TimeoutError"],
  ["INVALID_NODE_TYPE_ERR", "InvalidNodeTypeError"],
  ["DATA_CLONE_ERR", "DataCloneError"],
];

const LEGACY_CODES = new Map<string, number>();

interface CrDOMExceptionOptions {
  name?: string;
  cause?: unknown;
}

export class CrDOMException extends Error {
  declare readonly name: string;
  declare readonly code: number;

  constructor(message?: string, options?: string | CrDOMExceptionOptions) {
    super(message === undefined ? "" : String(message));
    const optionsObject = typeof options === "object" && options !== null ? options : undefined;
    const name = optionsObject !== undefined ? String(optionsObject.name ?? "Error") : String(options ?? "Error");
    defineHidden(this, "name", name);
    defineHidden(this, "code", LEGACY_CODES.get(name) ?? 0);
    if (optionsObject !== undefined && "cause" in optionsObject) defineHidden(this, "cause", optionsObject.cause);
  }
}

defineTag(CrDOMException.prototype, "DOMException");

LEGACY_ERRORS.forEach(([constant, name], index) => {
  const code = index + 1;
  if (name !== undefined) LEGACY_CODES.set(name, code);
  const descriptor: PropertyDescriptor = {value: code, enumerable: true};
  Object.defineProperty(CrDOMException, constant, descriptor);
  Object.defineProperty(CrDOMException.prototype, constant, descriptor);
});

export function installDOMException(globals: object): void {
  installMissing(globals, {DOMException: CrDOMException});
}
