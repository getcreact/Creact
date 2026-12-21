import type {PrimitiveTypeName} from "../../reconciler/wire/opcodes.js";
import type {CrDeclarations} from "../types.js";
import {numberList} from "./values.js";

const ASSET_PROPS = ["imageAsset", "src", "asset"] as const;

function assetUrl(base: string, asset: string): string {
  if (/^(https?:|data:|blob:|\/)/i.test(asset)) return asset;

  const root = base.endsWith("/") ? base.slice(0, -1) : base;

  return `${root}/${asset}`;
}

function pickAsset(props: Record<string, unknown>): string | null {
  for (const key of ASSET_PROPS) {
    const value = props[key];
    if (typeof value === "string" && value.length > 0) return value;
  }

  return null;
}

function tintOf(props: Record<string, unknown>): string | null {
  const tint = props.imageTint;

  return typeof tint === "string" && tint.length > 0 ? tint : null;
}

function imageCss(css: CrDeclarations, attrs: CrDeclarations, props: Record<string, unknown>, assetsBase: string): void {
  const asset = pickAsset(props);
  if (asset) attrs.src = assetUrl(assetsBase, asset);

  const tint = tintOf(props);
  if (tint) {
    css["background-color"] = tint;
    css["mix-blend-mode"] = "multiply";
  }

  if (css["object-fit"] === undefined) css["object-fit"] = "fill";
}

function nineSliceCss(css: CrDeclarations, url: string, slices: readonly number[]): void {
  const [top, right, bottom, left] = slices;
  css["border-image-source"] = url;
  css["border-image-slice"] = `${top} ${right} ${bottom} ${left} fill`;
  css["border-image-width"] = `${top}px ${right}px ${bottom}px ${left}px`;
  css["border-image-repeat"] = "stretch";
}

function atlasFrameCss(css: CrDeclarations, props: Record<string, unknown>): void {
  const uv = numberList(props.uv);
  const assetSize = numberList(props.assetSize);
  if (uv?.length !== 4 || assetSize?.length !== 2) {
    css["background-size"] = "100% 100%";

    return;
  }

  const [frameX, frameY, frameWidth, frameHeight] = uv;
  const [assetWidth, assetHeight] = assetSize;
  if (frameWidth <= 0 || frameHeight <= 0) return;

  css["background-size"] = `${(assetWidth / frameWidth).toFixed(4)}px ${(assetHeight / frameHeight).toFixed(4)}px`;
  css["background-position"] = `${(-frameX * assetWidth).toFixed(4)}px ${(-frameY * assetHeight).toFixed(4)}px`;
}

function slicedImageCss(css: CrDeclarations, type: "nineslice" | "sprite", props: Record<string, unknown>, assetsBase: string): void {
  const asset = pickAsset(props);
  if (asset) {
    const url = `url("${assetUrl(assetsBase, asset)}")`;
    const slices = numberList(props.slices);
    if (type === "nineslice" && slices?.length === 4) {
      nineSliceCss(css, url, slices);
    } else {
      css["background-image"] = url;
      css["background-repeat"] = "no-repeat";
      atlasFrameCss(css, props);
    }
  }

  const tint = tintOf(props);
  if (tint) {
    css["background-color"] = tint;
    css["background-blend-mode"] = "multiply";
  }
}

export default function applyAssetProps(type: PrimitiveTypeName, props: Record<string, unknown>, assetsBase: string, css: CrDeclarations, attrs: CrDeclarations): void {
  if (type === "image") imageCss(css, attrs, props, assetsBase);
  else if (type === "nineslice" || type === "sprite") slicedImageCss(css, type, props, assetsBase);
}
