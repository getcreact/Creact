import type {Plugin} from "vite";

import {bundleConfigPlugin} from "./bundle/config-plugin.js";
import {featureScanPlugin} from "./bundle/feature-scan-plugin.js";
import nativeModulesManifestPlugin from "./bundle/native-modules-plugin.js";
import {onDemandGlobalsPlugin} from "./bundle/on-demand-plugin.js";
import {StyleAccumulator} from "./extract/accumulator.js";
import {fontFaceManifestPlugin} from "./extract/font-faces.js";
import {styleExtractorPlugin} from "./extract/plugin.js";
import {jsxShimPlugin} from "./jsx/shim.js";
import {resolveOptions} from "./options.js";
import {runtimeResolverPlugin} from "./runtime/resolver.js";
import type {CrPluginOptions} from "./types.js";

export {buildAppBundle} from "./bundle/build.js";
export type {CrFeature} from "./bundle/on-demand-features.js";
export type {CrOnDemandGlobal} from "./bundle/on-demand-globals.js";
export type {CrModuleManifest, CrNativeModule} from "./bundle/native-modules.js";
export type {CrBuildAppBundleOptions, CrBuildAppBundleResult, CrFeaturesOptions, CrGlobalsOptions} from "./bundle/types.js";
export type {
  CrPluginOptions,
  CrNormalizedStyle,
  CrStyleEntry,
  CrStyleEntryValue,
  CrStyleTable,
  CrStyleValue,
  CrVariantPseudo,
} from "./types.js";

export default function creact(pluginOptions?: CrPluginOptions): Plugin[] {
  const options = resolveOptions(pluginOptions);
  const accumulator = new StyleAccumulator(options);
  const onDemand = onDemandGlobalsPlugin(options, accumulator, process.platform);

  return [
    ...(options.jsxIntrinsicShim ? [jsxShimPlugin(options)] : []),
    runtimeResolverPlugin(options, process.cwd()),
    fontFaceManifestPlugin(options),
    styleExtractorPlugin(options, accumulator),
    bundleConfigPlugin(options),
    onDemand,
    featureScanPlugin(options, process.platform),
    nativeModulesManifestPlugin(options, onDemand.api),
  ];
}
