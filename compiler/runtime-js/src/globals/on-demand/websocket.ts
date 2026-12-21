import {installWebSocket} from "../websocket.js";
import {onDemandInstallers} from "./registry.js";

onDemandInstallers.push(installWebSocket);
