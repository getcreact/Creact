import {asObject, typeTag} from "./lcss.js";
import {percentText} from "./number-format.js";
import {calcFailure, lengthPercentText, percentageOf, pxText, serialized, unsupported} from "./serialized.js";
import type {CrUnitConverter} from "../types.js";
import type {CrPositionOptions, CrSerialized} from "./types.js";

interface CrEdgeOffset {
  readonly length: string;
  readonly percent: number | null;
}

type CrPositionWord = {readonly keyword: string} | CrEdgeOffset;

interface CrEdgePair {
  readonly edge: string;
  offset?: CrEdgeOffset;
}

export const KEYWORD_PERCENT: Readonly<Record<string, number>> = {
  left: 0,
  top: 0,
  center: 50,
  right: 100,
  bottom: 100,
};

const X_EDGES: ReadonlySet<string> = new Set(["left", "right"]);
const Y_EDGES: ReadonlySet<string> = new Set(["top", "bottom"]);

function isPositionKeyword(word: string): boolean {
  return Object.hasOwn(KEYWORD_PERCENT, word);
}

function keywordText(keyword: string): string {
  return `${KEYWORD_PERCENT[keyword]}%`;
}

function offsetFromEdge(edge: string, offset: CrEdgeOffset): CrSerialized {
  if (KEYWORD_PERCENT[edge] === 0) return serialized(offset.length);

  if (offset.percent != null) return serialized(percentText(1 - offset.percent));

  return unsupported(`offsets from ${edge} in px are not supported (use a percentage)`);
}

function edgeOffsetOf(value: unknown, conv: CrUnitConverter): CrEdgeOffset | null {
  const percent = percentageOf(value);
  if (percent != null) return {length: percentText(percent), percent};

  const length = lengthPercentText(value, conv);

  return length == null ? null : {length, percent: null};
}

function positionComponent(component: unknown, conv: CrUnitConverter, options: CrPositionOptions): CrSerialized {
  const node = asObject(component);
  const type = typeTag(node);
  if (type === "center") return serialized(options.keywordsAsPercent ? "50%" : "center");

  if (type === "length") {
    const text = lengthPercentText(node?.value, conv);

    return text == null ? unsupported(`position: ${calcFailure(node?.value)}`) : serialized(text);
  }

  const side = typeof node?.side === "string" ? node.side : null;
  if (type !== "side" || side == null || !isPositionKeyword(side)) {
    return unsupported("unsupported position");
  }

  if (node?.offset == null) return serialized(options.keywordsAsPercent ? keywordText(side) : side);

  const offset = edgeOffsetOf(node.offset, conv);
  if (offset == null) return unsupported(`position: ${calcFailure(node.offset)}`);

  const text = offsetFromEdge(side, offset);

  return text.ok ? text : unsupported(`position ${text.reason}`);
}

export function positionText(position: unknown, conv: CrUnitConverter, options: CrPositionOptions): CrSerialized {
  const node = asObject(position);
  const x = positionComponent(node?.x, conv, options);
  if (!x.ok) return x;

  const y = positionComponent(node?.y, conv, options);

  return y.ok ? serialized(`${x.text} ${y.text}`) : y;
}

function positionWord(token: unknown, conv: CrUnitConverter): CrPositionWord | null {
  const node = asObject(token);
  const inner = asObject(node?.value);
  if (node?.type === "length") {
    const length = pxText(inner, conv);

    return length == null ? null : {length, percent: null};
  }

  if (node?.type !== "token" || inner == null) return null;

  if (inner.type === "ident" && typeof inner.value === "string") {
    const keyword = inner.value.toLowerCase();

    return isPositionKeyword(keyword) ? {keyword} : null;
  }

  const percent = percentageOf(inner);
  if (percent != null) return {length: percentText(percent), percent};

  return inner.type === "number" && inner.value === 0 ? {length: "0px", percent: null} : null;
}

function isWord(word: CrPositionWord | null): word is CrPositionWord {
  return word != null;
}

function isEdge(word: CrPositionWord, edges: ReadonlySet<string>): boolean {
  return "keyword" in word && edges.has(word.keyword);
}

function wordText(word: CrPositionWord): string {
  return "keyword" in word ? keywordText(word.keyword) : word.length;
}

function simplePosition(first: CrPositionWord, second: CrPositionWord | undefined): CrSerialized {
  if (second == null) return serialized(isEdge(first, Y_EDGES) ? `50% ${wordText(first)}` : `${wordText(first)} 50%`);

  const swap = "keyword" in first && "keyword" in second && (isEdge(first, Y_EDGES) || isEdge(second, X_EDGES));
  const [x, y] = swap ? [second, first] : [first, second];
  if (isEdge(x, Y_EDGES) || isEdge(y, X_EDGES)) return unsupported("invalid position");

  return serialized(`${wordText(x)} ${wordText(y)}`);
}

function edgePairs(words: readonly CrPositionWord[]): CrEdgePair[] | null {
  const pairs: CrEdgePair[] = [];
  for (const word of words) {
    const last = pairs.at(-1);
    if ("keyword" in word) pairs.push({edge: word.keyword});
    else if (last != null && last.offset == null) last.offset = word;
    else return null;
  }

  return pairs.length === 2 ? pairs : null;
}

function edgePairText(pair: CrEdgePair): CrSerialized {
  return pair.offset == null ? serialized(keywordText(pair.edge)) : offsetFromEdge(pair.edge, pair.offset);
}

function edgePairsPosition(words: readonly CrPositionWord[]): CrSerialized {
  const pairs = edgePairs(words);
  if (pairs == null) return unsupported("invalid position");

  const [first, second] = pairs;
  const xFirst = X_EDGES.has(first.edge) || Y_EDGES.has(second.edge);
  const [x, y] = xFirst ? [first, second] : [second, first];
  const badAxis = Y_EDGES.has(x.edge) || X_EDGES.has(y.edge);
  const centerOffset = [x, y].some((pair) => pair.edge === "center" && pair.offset != null);
  if (badAxis || centerOffset) return unsupported("invalid position");

  const xText = edgePairText(x);
  if (!xText.ok) return xText;

  const yText = edgePairText(y);

  return yText.ok ? serialized(`${xText.text} ${yText.text}`) : yText;
}

export function objectPositionText(tokens: readonly unknown[], conv: CrUnitConverter): CrSerialized {
  const words = tokens.map((token) => positionWord(token, conv));
  if (words.length === 0 || words.length > 4 || !words.every(isWord)) {
    return unsupported("unrecognized position");
  }

  return words.length <= 2 ? simplePosition(words[0], words[1]) : edgePairsPosition(words);
}
