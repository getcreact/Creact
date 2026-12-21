import {installCrypto} from "../crypto.js";
import {onDemandInstallers} from "./registry.js";

onDemandInstallers.push(installCrypto);
