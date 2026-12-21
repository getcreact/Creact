export function withTrailingSlash(base: string): string {
  return base.endsWith("/") ? base : `${base}/`;
}

export function withBase(base: string, url: string): string {
  const relative = url.replace(/^\/+/, "");

  return base === "" || base === "./" ? `./${relative}` : `${withTrailingSlash(base)}${relative}`;
}
