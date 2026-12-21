import {plugin} from "bun";

(globalThis as {IS_REACT_ACT_ENVIRONMENT?: boolean}).IS_REACT_ACT_ENVIRONMENT = true;

plugin({
  name: "creact:virtual-styles-stub",
  setup(build) {
    build.module("virtual:creact-styles", () => ({
      contents: "export default {};",
      loader: "js",
    }));
  },
});
