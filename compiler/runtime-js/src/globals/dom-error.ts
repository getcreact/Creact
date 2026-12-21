type CrDOMExceptionConstructor = new (message: string, name: string) => Error;

function namedError(message: string, name: string): Error {
  const error = new Error(message);
  error.name = name;

  return error;
}

export default function domError(message: string, name: string): Error {
  const Installed = (globalThis as {DOMException?: CrDOMExceptionConstructor}).DOMException;

  return typeof Installed === "function" ? new Installed(message, name) : namedError(message, name);
}
