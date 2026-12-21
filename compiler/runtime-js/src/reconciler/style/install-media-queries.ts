import {parseMediaQuery} from "./media-query.js";
import {setMediaQueries} from "./media-tables.js";
import {platformValues} from "./platform-values.js";

export default function installMediaQueries(): void {
  setMediaQueries({parse: parseMediaQuery, platform: platformValues});
}
