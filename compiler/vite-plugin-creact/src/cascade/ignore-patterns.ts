import type {CrIgnorePattern} from "../types.js";

function globToRegExp(glob: string): RegExp {
  const source = glob
    .split(/(\*\*\/?|\*)/)
    .map((part) => {
      if (part === "**" || part === "**/") return ".*";

      if (part === "*") return "[^/]*";

      return part.replace(/[.+?^${}()|[\]\\]/g, "\\$&");
    })
    .join("");

  return new RegExp(`(^|/)${source}$`, "i");
}

export function matcherFor(pattern: CrIgnorePattern): (facet: string) => boolean {
  if (pattern instanceof RegExp) return (facet) => facet.search(pattern) >= 0;

  if (pattern.includes("*")) {
    const glob = globToRegExp(pattern);

    return (facet) => glob.test(facet);
  }

  const lower = pattern.toLowerCase();

  return (facet) => {
    const facetLower = facet.toLowerCase();

    return facetLower === lower || (lower.includes("/") && facetLower.endsWith(`/${lower}`));
  };
}
