import {installForms} from "../forms.js";
import {installEventDispatch} from "../event-dispatch.js";
import {featureInstalled} from "../features.js";

installEventDispatch();
installForms();
featureInstalled("forms");
