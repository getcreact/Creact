import {installDom} from "../../dom/install.js";
import {installEventDispatch} from "../event-dispatch.js";
import {featureInstalled} from "../features.js";

installEventDispatch();
installDom();
featureInstalled("dom");
