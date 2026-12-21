import {featureInstalled} from "../features.js";
import {setVectorHost} from "./vector-host.js";
import {vectorTree} from "./vector-tree.js";

export function installVectorHost(): void {
  setVectorHost(vectorTree);
  featureInstalled("svg");
}
