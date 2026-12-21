import {installEventTarget} from "../event-target.js";
import {onDemandInstallers} from "./registry.js";

onDemandInstallers.push(installEventTarget);
