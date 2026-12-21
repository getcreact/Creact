import {installEventListenerShim} from "../event-listeners.js";
import {onDemandInstallers} from "./registry.js";

onDemandInstallers.push(installEventListenerShim);
