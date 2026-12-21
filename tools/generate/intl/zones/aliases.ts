const ALIAS_CANDIDATES = `
Africa/Asmara Africa/Timbuktu America/Argentina/Buenos_Aires America/Argentina/Catamarca
America/Argentina/ComodRivadavia America/Argentina/Cordoba America/Argentina/Jujuy America/Argentina/Mendoza
America/Atka America/Atikokan America/Ensenada America/Fort_Wayne America/Indiana/Indianapolis
America/Kentucky/Louisville America/Knox_IN America/Montreal America/Nipigon America/Nuuk America/Pangnirtung
America/Porto_Acre America/Rainy_River America/Rosario America/Santa_Isabel America/Shiprock America/Thunder_Bay
America/Virgin America/Yellowknife Antarctica/South_Pole Asia/Ashkhabad Asia/Chongqing Asia/Chungking
Asia/Dacca Asia/Ho_Chi_Minh Asia/Harbin Asia/Istanbul Asia/Kathmandu Asia/Kolkata Asia/Macao Asia/Tel_Aviv
Asia/Thimbu Asia/Ujung_Pandang Asia/Ulan_Bator Asia/Yangon Atlantic/Faroe Atlantic/Jan_Mayen Australia/ACT
Australia/Canberra Australia/Currie Australia/LHI Australia/NSW Australia/North Australia/Queensland
Australia/South Australia/Tasmania Australia/Victoria Australia/West Australia/Yancowinna Brazil/Acre
Brazil/DeNoronha Brazil/East Brazil/West Canada/Atlantic Canada/Central Canada/Eastern Canada/Mountain
Canada/Newfoundland Canada/Pacific Canada/Saskatchewan Canada/Yukon CET Chile/Continental Chile/EasterIsland
CST6CDT Cuba EET EST EST5EDT Egypt Eire Etc/GMT Etc/GMT+0 Etc/GMT-0 Etc/GMT0 Etc/Greenwich Etc/UCT Etc/UTC
Etc/Universal Etc/Zulu Europe/Belfast Europe/Kyiv Europe/Nicosia Europe/Tiraspol Europe/Uzhgorod
Europe/Zaporozhye GB GB-Eire GMT GMT+0 GMT-0 GMT0 Greenwich HST Hongkong Iceland Iran Israel Jamaica Japan
Kwajalein Libya MET MST MST7MDT Mexico/BajaNorte Mexico/BajaSur Mexico/General NZ NZ-CHAT Navajo PRC PST8PDT
Pacific/Chuuk Pacific/Enderbury Pacific/Johnston Pacific/Kanton Pacific/Pohnpei Pacific/Samoa Pacific/Yap
Poland Portugal ROC ROK Singapore Turkey UCT US/Alaska US/Aleutian US/Arizona US/Central US/East-Indiana
US/Eastern US/Hawaii US/Indiana-Starke US/Michigan US/Mountain US/Pacific US/Samoa UTC Universal W-SU WET Zulu
Asia/Calcutta Asia/Saigon Asia/Katmandu Asia/Rangoon Europe/Kiev America/Godthab Pacific/Truk Pacific/Ponape
America/Buenos_Aires America/Catamarca America/Cordoba America/Jujuy America/Mendoza America/Indianapolis
America/Louisville America/Coral_Harbour Africa/Asmera Atlantic/Faeroe Asia/Thimphu Asia/Ulaanbaatar Asia/Macau
Asia/Dhaka Europe/Belgrade Antarctica/McMurdo America/Ciudad_Juarez Europe/Busingen Asia/Famagusta
`
  .split(/\s+/)
  .filter(Boolean);

function canonicalOf(name: string): string | null {
  try {
    return new Intl.DateTimeFormat("en", {timeZone: name}).resolvedOptions().timeZone;
  } catch {
    return null;
  }
}

export default function zoneAliases(canonical: ReadonlySet<string>): [string, string][] {
  const aliases: [string, string][] = [];
  for (const name of [...new Set(ALIAS_CANDIDATES)].sort()) {
    if (canonical.has(name)) continue;
    const target = canonicalOf(name);
    if (!target || target === name) continue;
    if (target !== "UTC" && !canonical.has(target)) throw new Error(`alias ${name} -> ${target} not canonical`);
    aliases.push([name, target]);
  }

  return aliases;
}
