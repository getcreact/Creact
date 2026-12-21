import {installLabels} from "../labels.js";
import {installEventDispatch} from "../event-dispatch.js";
import {featureInstalled} from "../features.js";

installEventDispatch();
installLabels();
featureInstalled("labels");
