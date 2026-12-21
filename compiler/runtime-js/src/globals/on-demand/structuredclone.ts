import {installStructuredClone} from "../structured-clone.js";
import {onDemandInstallers} from "./registry.js";

onDemandInstallers.push(installStructuredClone);
