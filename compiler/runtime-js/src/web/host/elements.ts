import type {CrDomDocument, CrDomElement} from "../types.js";

export function createElement(document: CrDomDocument, tag: string, className?: string): CrDomElement {
  const element = document.createElement(tag);
  if (className) element.className = className;

  return element;
}

export function createButton(document: CrDomDocument, label: string, onClick: () => void): CrDomElement {
  const button = createElement(document, "button");
  button.textContent = label;
  button.addEventListener("click", onClick);

  return button;
}

export function hasClass(element: CrDomElement, className: string): boolean {
  return element.className.split(/\s+/).includes(className);
}

export function removeClass(element: CrDomElement, className: string): void {
  element.className = element.className
    .split(/\s+/)
    .filter((name) => name && name !== className)
    .join(" ");
}

export function addClass(element: CrDomElement, className: string): void {
  element.className = element.className ? `${element.className} ${className}` : className;
}
