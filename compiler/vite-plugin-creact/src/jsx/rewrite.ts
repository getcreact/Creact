import {parse} from "@babel/parser";
import type {NodePath} from "@babel/traverse";
import * as t from "@babel/types";
import MagicString from "magic-string";

import traverse from "../babel-traverse.js";
import {RENAME_SRC_TO_ASSET, STRUCTURAL_PROP, TAG_MAP, TAG_PROP} from "./tag-map.js";

interface CrRewriteResult {
  code: string;
  map: ReturnType<MagicString["generateMap"]>;
}

interface CrIntrinsicTag {
  node: t.JSXIdentifier;
  replacement: string;
}

function isLowercaseIntrinsic(name: string): boolean {
  const firstCharacter = name.charCodeAt(0);

  return firstCharacter >= 97 && firstCharacter <= 122;
}

function intrinsicTag(nameNode: t.JSXOpeningElement["name"]): CrIntrinsicTag | null {
  if (!t.isJSXIdentifier(nameNode) || !isLowercaseIntrinsic(nameNode.name)) return null;

  const replacement = Object.hasOwn(TAG_MAP, nameNode.name) ? TAG_MAP[nameNode.name] : undefined;

  return replacement === undefined ? null : {node: nameNode, replacement};
}

function renameTag(edits: MagicString, {node, replacement}: CrIntrinsicTag): boolean {
  if (replacement === node.name || node.start == null || node.end == null) return false;

  edits.overwrite(node.start, node.end, replacement);

  return true;
}

function renameSrcToAsset(edits: MagicString, element: t.JSXOpeningElement): boolean {
  let renamed = false;
  for (const attribute of element.attributes) {
    if (!t.isJSXAttribute(attribute) || !t.isJSXIdentifier(attribute.name, {name: "src"})) continue;

    if (attribute.name.start == null || attribute.name.end == null) continue;

    edits.overwrite(attribute.name.start, attribute.name.end, "asset");
    renamed = true;
  }

  return renamed;
}

function insertAfterName(edits: MagicString, element: t.JSXOpeningElement, text: string): boolean {
  const position = element.name.end;
  if (position == null) return false;

  edits.appendRight(position, text);

  return true;
}

function hasAttribute(element: t.JSXOpeningElement, name: string): boolean {
  return element.attributes.some((attribute) => t.isJSXAttribute(attribute) && t.isJSXIdentifier(attribute.name, {name}));
}

function attributeText(value: string | boolean): string {
  const json = JSON.stringify(value);

  return typeof value === "string" ? json : `{${json}}`;
}

function addStructuralProp(edits: MagicString, element: t.JSXOpeningElement, tag: string): boolean {
  const structural = STRUCTURAL_PROP[tag];
  if (!structural || hasAttribute(element, structural.name)) return false;

  return insertAfterName(edits, element, ` ${structural.name}=${attributeText(structural.value)}`);
}

function addTagProp(edits: MagicString, element: t.JSXOpeningElement, tag: string): boolean {
  return insertAfterName(edits, element, ` ${TAG_PROP}="${tag}"`);
}

function rewriteOpening(edits: MagicString, element: t.JSXOpeningElement): boolean {
  const intrinsic = intrinsicTag(element.name);
  if (intrinsic === null) return false;

  const tag = intrinsic.node.name;
  const renamed = renameTag(edits, intrinsic);
  const assetRenamed = RENAME_SRC_TO_ASSET.has(tag) && renameSrcToAsset(edits, element);
  const structural = addStructuralProp(edits, element, tag);
  const tagged = renamed && addTagProp(edits, element, tag);

  return renamed || assetRenamed || structural || tagged;
}

function rewriteClosing(edits: MagicString, element: t.JSXClosingElement): boolean {
  const intrinsic = intrinsicTag(element.name);

  return intrinsic !== null && renameTag(edits, intrinsic);
}

function rewriteElement(edits: MagicString, element: t.JSXElement): boolean {
  const opening = rewriteOpening(edits, element.openingElement);
  const closing = element.closingElement != null && rewriteClosing(edits, element.closingElement);

  return opening || closing;
}

function isComponentName(name: t.JSXOpeningElement["name"]): boolean {
  if (t.isJSXMemberExpression(name)) return true;

  return t.isJSXIdentifier(name) && !isLowercaseIntrinsic(name.name);
}

function isComponentProp(path: NodePath): boolean {
  if (!path.isJSXAttribute() && !path.isJSXSpreadAttribute()) return false;

  const owner = path.parentPath;

  return owner.isJSXOpeningElement() && isComponentName(owner.node.name);
}

function insideSvg(path: NodePath<t.JSXElement>): boolean {
  for (let ancestor: NodePath | null = path.parentPath; ancestor; ancestor = ancestor.parentPath) {
    if (isComponentProp(ancestor)) return false;

    if (!ancestor.isJSXElement()) continue;

    const name = ancestor.node.openingElement.name;
    if (!t.isJSXIdentifier(name)) continue;

    if (name.name === "svg") return true;

    if (name.name === "foreignObject") return false;
  }

  return false;
}

function parseModule(code: string, filename: string): ReturnType<typeof parse> {
  return parse(code, {
    sourceType: "module",
    sourceFilename: filename,
    plugins: ["jsx", "typescript", "topLevelAwait", "importMeta", "classProperties", "decorators-legacy"],
  });
}

export function rewriteJsxIntrinsics(code: string, filename: string): CrRewriteResult | null {
  if (!/<[A-Za-z]/.test(code)) return null;

  const ast = parseModule(code, filename);
  const edits = new MagicString(code);
  let changed = false;

  traverse(ast, {
    JSXElement(path: NodePath<t.JSXElement>) {
      if (insideSvg(path)) return;

      changed = rewriteElement(edits, path.node) || changed;
    },
  });

  if (!changed) return null;

  return {
    code: edits.toString(),
    map: edits.generateMap({source: filename, includeContent: true, hires: true}),
  };
}
