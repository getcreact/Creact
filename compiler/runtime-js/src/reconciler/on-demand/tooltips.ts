import {installTooltips} from "../elements/tooltip.js";
import {installSelectors} from "../install-selectors.js";
import {registerUaRules} from "../style/ua-styles.js";
import {tooltipUaRules} from "../style/ua-top-layer.js";
import {installEventDispatch} from "../event-dispatch.js";
import {featureInstalled} from "../features.js";

installEventDispatch();
installSelectors();
registerUaRules(tooltipUaRules);
installTooltips();
featureInstalled("tooltips");
