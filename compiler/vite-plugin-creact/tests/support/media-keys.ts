import {extract} from "./extract";

export const BLACK_RULE = "{ .a { color: #000000; } }";

export function mediaKeys(css: string): string[] {
  return Object.keys(extract(css).mq);
}

export function queryKeys(query: string): string[] {
  return mediaKeys(`@media ${query} ${BLACK_RULE}`);
}

export function nestedQueryKeys(outer: string, inner: string): string[] {
  return mediaKeys(`@media ${outer} { @media ${inner} ${BLACK_RULE} }`);
}
