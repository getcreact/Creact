import {hostProps} from "./elements.js";
import {engine} from "./json-host.js";

export const SVG_NAMESPACE = 'xmlns="http://www.w3.org/2000/svg"';

export function svgProps(): Record<string, unknown> {
  return hostProps(engine.handleFor("svg"));
}

export function svgMarkup(): unknown {
  return svgProps().markup;
}

export function markupSends(): number {
  const handle = engine.handleFor("svg");

  return [engine.createdProps(handle), ...engine.propsSentTo(handle)].filter((props) => "markup" in props).length;
}
