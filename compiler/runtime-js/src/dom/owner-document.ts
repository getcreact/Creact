let ownerDocument: unknown = null;

export function setOwnerDocument(owner: unknown): void {
  ownerDocument = owner;
}

export function currentOwnerDocument(): unknown {
  return ownerDocument;
}
