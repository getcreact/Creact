import {CollationGroup} from "./types.js";
import {STEP} from "./weights.js";

type RootOrder = readonly [group: CollationGroup, primary: number, tertiary: number];

const PUNCTUATION = "\t\n\u000b\u000c\r\u0085\u2028\u2029 ‾_‗-‐‒–—―⁓〜〰,、;⁏:!¡?¿‽.。·⁕⁖⁘⁙⁚⁛⁜⁝⁞'‹›\"«»()[]{}⁅⁆〈〉《》「」『』【】〔〕〖〗〘〙〚〛‖§¶⁋@*⁎⁑/\\&⁊#%‰‱†‡•‣‧⁃⁌⁍′‵〃〽‸※‿⁔⁀⁐⁁⁂";
const SYMBOLS = "`´^¯¨¸°©®℄℈℔℗℘℞℟℣℥℧℩℮℺⅁⅂⅃⅄⅊⅌⅏←→↑↓↔↕↖↗↘↙∀∁∂∃∅∆∇∈∊∋∍∎∏∐∑+±÷×<=>¬|¦~−⁒⁄⅋〄〒〓〠〷〾〿";
const CURRENCY = "¤¢$£¥₠₡₢₣₤₥₦₩₪₫€₭₮₯₰₱₲₳₴₵₶₷₸₹₺₻₼₽₾₿⃀";
const QUOTE_VARIANTS = ["'‘’‚‛", '"“”„‟〝〞〟'];
const LATIN =
  "aɐɑɒbʙƀɓƃcȼƈɕdʥʤɖɗƌȡẟeɇǝəɛɘɚɜɝɞʚɤfʩƒgɡɢǥɠʛɣƣhʜƕɦɧiıɪɨɩjȷɉʝɟʄkƙʞlʟƚɫɬɭȴɮƛʎmɱnɴɲƞɳȵŋoɶɔɵɷȣpƥɸqʠɋĸrʀɍɹɺɻɼɽɾɿʁsʂȿẜẝʃƪʅʆtʨʧŧƫƭʈȶʇuʉɥʮʯɯɰʊvʋỽʌwʍxyʏɏƴỿȝzƶȥʐʑɀʒƹƺʓþƿƻƨƽƅʔɂʕʡʢʖǀǁǂǃʗʘʬʭ";
const GREEK = "αβγδεϝͷϛζͱηθιϳκϗλμνξοπϻϟϙρϼσͼͻͽτυφχψωϡͳϸϣϥϧϩϫϭϯ";
const CYRILLIC = "аәӕбвгғӻҕӷдԁђԃҙеєжԫҗзԅԑѕӡԇиҋійјкқӄҡҟҝԟԛлӆԯԓԡљԉԕмӎнԩӊңӈԣҥњԋоөпԥҧҁрҏԗсԍҫтԏҭћуүұѹфхӽӿҳһԧѡѿѽѻцҵчԭҷӌҹҽҿџшщъыьҍѣэюяԙѥѧѫѩѭѯѱѳѵҩԝӏ";
const MARKS =
  "\u0332\u0313\u0314\u0301\u0300\u0306\u0302\u030c\u030a\u0342\u0308\u030b\u0303\u0307\u0338\u0327\u0328\u0304(\u030d\u030e\u0312\u0315\u031a\u033d\u033e\u033f\u0346\u034a\u034b\u034c\u0350\u0351\u0352\u0357\u035b\u035d\u035e)(\u0316\u0317\u0318\u0319\u031c\u031d\u031e\u031f\u0320\u0329\u032a\u032b\u032c\u032f\u0333\u033a\u033b\u033c\u0347\u0348\u0349\u034d\u034e\u0353\u0354\u0355\u0356\u0359\u035a\u035c\u035f\u0362)(\u0336\u0337)\u3099\u309a\u0335\u0305\u0309\u030f\u0310\u0311\u031b\u0321\u0322\u0323\u0324\u0325\u0326\u032d\u032e\u0330\u0331\u0334\u0339\u0345\u0358\u0360\u0361\u0363\u0368\u0369\u0000\u0364\u036a\u0365\u036b\u0366\u036c\u036d\u0367\u036e\u036f";
const MARK_BASE = 64;
const EXPANSION_MARK = "\u0000";

function addOrder(order: Map<string, RootOrder>, characters: string, group: CollationGroup): void {
  let index = 0;
  for (const character of characters) order.set(character, [group, index++ * STEP, 0]);
}

function addQuoteVariants(order: Map<string, RootOrder>): void {
  for (const variants of QUOTE_VARIANTS) {
    const base = order.get(variants.charAt(0));
    if (!base) continue;

    const [group, primary] = base;
    let tertiary = 0;
    for (const character of variants) order.set(character, [group, primary, tertiary++]);
  }
}

function rootOrder(): Map<string, RootOrder> {
  const order = new Map<string, RootOrder>();
  addOrder(order, PUNCTUATION, CollationGroup.Punctuation);
  addOrder(order, SYMBOLS, CollationGroup.Symbol);
  addOrder(order, CURRENCY, CollationGroup.Currency);
  addOrder(order, LATIN, CollationGroup.Latin);
  addOrder(order, GREEK, CollationGroup.Greek);
  addOrder(order, CYRILLIC, CollationGroup.Cyrillic);
  addQuoteVariants(order);

  return order;
}

function markWeights(): Map<string, number> {
  const weights = new Map<string, number>();
  let weight = MARK_BASE;
  let inGroup = false;
  for (const character of MARKS) {
    if (character === "(") inGroup = true;
    else if (character === ")") {
      inGroup = false;
      weight++;
    } else {
      weights.set(character, weight);
      if (!inGroup) weight++;
    }
  }

  return weights;
}

export const ROOT_ORDER: ReadonlyMap<string, RootOrder> = rootOrder();
export const MARK_WEIGHTS: ReadonlyMap<string, number> = markWeights();
export const EXPANSION_SECONDARY = MARK_WEIGHTS.get(EXPANSION_MARK) ?? MARK_BASE;
