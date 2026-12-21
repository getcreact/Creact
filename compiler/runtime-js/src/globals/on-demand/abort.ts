import {installAbort} from "../abort-controller.js";
import {onDemandInstallers} from "./registry.js";

onDemandInstallers.push(installAbort);
