import {installLinks} from "../elements/link.js";
import {installEventDispatch} from "../event-dispatch.js";
import {featureInstalled} from "../features.js";

installEventDispatch();
installLinks();
featureInstalled("links");
