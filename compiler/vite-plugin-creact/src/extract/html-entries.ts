import {readFileSync} from "node:fs";
import path from "node:path";

const HTML_TAG = /<(script|link)\b([^>]*)>/gi;

const EXTERNAL_URL = /^(?:[a-z][a-z\d+.-]*:|\/\/)/i;

const QUOTED_ATTRIBUTE = /([\w-]+)\s*=\s*["']([^"']*)["']/g;

function attribute(attributes: string, name: string): string | null {
  for (const [, key = "", value = ""] of attributes.matchAll(QUOTED_ATTRIBUTE)) {
    if (key.toLowerCase() === name) return value;
  }

  return null;
}

function tagEntry(tag: string, attributes: string): string | null {
  if (tag.toLowerCase() === "script") {
    return attribute(attributes, "type") === "module" ? attribute(attributes, "src") : null;
  }

  const relations = attribute(attributes, "rel")?.toLowerCase().split(/\s+/);

  return relations?.includes("stylesheet") ? attribute(attributes, "href") : null;
}

function resolveAgainstHtml(htmlFile: string, reference: string): string {
  return reference.startsWith("/") ? reference : path.resolve(path.dirname(htmlFile), reference);
}

export function htmlEntries(htmlFile: string): string[] {
  const entries: string[] = [];
  for (const [, tag = "", attributes = ""] of readFileSync(htmlFile, "utf8").matchAll(HTML_TAG)) {
    const reference = tagEntry(tag, attributes);
    if (reference && !EXTERNAL_URL.test(reference)) entries.push(resolveAgainstHtml(htmlFile, reference));
  }

  return entries;
}
