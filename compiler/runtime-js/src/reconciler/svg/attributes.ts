const CAMEL_CASE_ATTRIBUTES: ReadonlySet<string> = new Set([
  "attributeName",
  "baseFrequency",
  "baseProfile",
  "calcMode",
  "clipPathUnits",
  "diffuseConstant",
  "edgeMode",
  "filterUnits",
  "gradientTransform",
  "gradientUnits",
  "kernelMatrix",
  "kernelUnitLength",
  "keyPoints",
  "keySplines",
  "keyTimes",
  "lengthAdjust",
  "limitingConeAngle",
  "markerHeight",
  "markerUnits",
  "markerWidth",
  "maskContentUnits",
  "maskUnits",
  "numOctaves",
  "pathLength",
  "patternContentUnits",
  "patternTransform",
  "patternUnits",
  "pointsAtX",
  "pointsAtY",
  "pointsAtZ",
  "preserveAlpha",
  "preserveAspectRatio",
  "primitiveUnits",
  "refX",
  "refY",
  "repeatCount",
  "repeatDur",
  "requiredFeatures",
  "specularConstant",
  "specularExponent",
  "spreadMethod",
  "startOffset",
  "stdDeviation",
  "surfaceScale",
  "systemLanguage",
  "tableValues",
  "targetX",
  "targetY",
  "textLength",
  "viewBox",
  "xChannelSelector",
  "yChannelSelector",
  "zoomAndPan",
]);

const RENAMED_ATTRIBUTES: Readonly<Record<string, string>> = {
  className: "class",
  htmlFor: "for",
  xmlnsXlink: "xmlns:xlink",
  xlinkActuate: "xlink:actuate",
  xlinkArcrole: "xlink:arcrole",
  xlinkHref: "xlink:href",
  xlinkRole: "xlink:role",
  xlinkShow: "xlink:show",
  xlinkTitle: "xlink:title",
  xlinkType: "xlink:type",
  xmlBase: "xml:base",
  xmlLang: "xml:lang",
  xmlSpace: "xml:space",
};

const PRESENTATION_ATTRIBUTES: ReadonlySet<string> = new Set([
  "alignmentBaseline",
  "baselineShift",
  "clipPath",
  "clipRule",
  "colorInterpolation",
  "colorInterpolationFilters",
  "colorRendering",
  "dominantBaseline",
  "fill",
  "fillOpacity",
  "fillRule",
  "floodColor",
  "floodOpacity",
  "imageRendering",
  "lightingColor",
  "markerEnd",
  "markerMid",
  "markerStart",
  "mask",
  "paintOrder",
  "shapeRendering",
  "stopColor",
  "stopOpacity",
  "stroke",
  "strokeDasharray",
  "strokeDashoffset",
  "strokeLinecap",
  "strokeLinejoin",
  "strokeMiterlimit",
  "strokeOpacity",
  "strokeWidth",
  "textAnchor",
  "textRendering",
  "vectorEffect",
  "writingMode",
]);

const ROOT_ONLY_ATTRIBUTES: ReadonlySet<string> = new Set(["baseProfile", "preserveAspectRatio", "version", "viewBox", "xmlns", "xmlnsXlink"]);

export const SVG_ELEMENT_TAGS: ReadonlySet<string> = new Set([
  "circle",
  "clipPath",
  "defs",
  "desc",
  "ellipse",
  "filter",
  "foreignObject",
  "g",
  "line",
  "linearGradient",
  "marker",
  "mask",
  "path",
  "pattern",
  "polygon",
  "polyline",
  "radialGradient",
  "rect",
  "stop",
  "symbol",
  "title",
  "tspan",
  "use",
]);

export const TEXT_CONTENT_TAGS: ReadonlySet<string> = new Set(["desc", "style", "title"]);

const UPPERCASE_RE = /[A-Z]/g;

const attributeNames = new Map<string, string>();

function kebabCase(key: string): string {
  return key.replace(UPPERCASE_RE, (letter) => `-${letter.toLowerCase()}`);
}

function computeAttributeName(key: string): string {
  const renamed = RENAMED_ATTRIBUTES[key];
  if (renamed !== undefined) return renamed;
  if (CAMEL_CASE_ATTRIBUTES.has(key) || key.startsWith("--")) return key;

  return kebabCase(key);
}

export function svgAttributeName(key: string): string {
  let name = attributeNames.get(key);
  if (name === undefined) {
    name = computeAttributeName(key);
    attributeNames.set(key, name);
  }

  return name;
}

export function isSvgRootAttribute(key: string): boolean {
  return ROOT_ONLY_ATTRIBUTES.has(key) || PRESENTATION_ATTRIBUTES.has(key);
}
