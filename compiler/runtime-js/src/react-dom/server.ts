export {version} from "./version.js";

function unsupported(name: string): never {
  throw new Error(`creact: react-dom/server ${name}() is not available in a native build`);
}

export function renderToString(_element: unknown, _options?: unknown): never {
  return unsupported("renderToString");
}

export function renderToStaticMarkup(_element: unknown, _options?: unknown): never {
  return unsupported("renderToStaticMarkup");
}

export function renderToPipeableStream(_element: unknown, _options?: unknown): never {
  return unsupported("renderToPipeableStream");
}

export function renderToReadableStream(_element: unknown, _options?: unknown): never {
  return unsupported("renderToReadableStream");
}

export function resume(_element: unknown, _state?: unknown, _options?: unknown): never {
  return unsupported("resume");
}

export default {
  renderToString,
  renderToStaticMarkup,
  renderToPipeableStream,
  renderToReadableStream,
  resume,
};
