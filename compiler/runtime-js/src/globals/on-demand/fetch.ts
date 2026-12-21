import {installFetch} from "../fetch.js";
import {onDemandInstallers} from "./registry.js";

onDemandInstallers.push(installFetch);
