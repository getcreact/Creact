#include "render/backend/text/system_font_tables.h"

#include "render/backend/text/system_font_platform.h"

namespace creact {
    namespace {
#if defined(CREACT_FONTS_WINDOWS)
        constexpr const char *kSegoeStatic = "segoeui.ttf|segoeuil.ttf|segoeuisl.ttf|seguisb.ttf|segoeuib.ttf|"
                                             "seguibl.ttf|segoeuii.ttf|seguili.ttf|seguisli.ttf|seguisbi.ttf|"
                                             "segoeuiz.ttf|seguibli.ttf";

        constexpr WellKnownFamily kKnown[] = {
            {"segoe ui", kSegoeStatic},
            {"segoe ui variable", kSegoeStatic},
            {"segoe ui variable text", kSegoeStatic},
            {"segoe ui variable display", kSegoeStatic},
            {"segoe ui variable small", kSegoeStatic},
            {"segoe ui emoji", "seguiemj.ttf"},
            {"segoe ui symbol", "seguisym.ttf"},
            {"segoe ui historic", "seguihis.ttf"},
            {"segoe mdl2 assets", "segmdl2.ttf"},
            {"segoe fluent icons", "SegoeIcons.ttf"},
            {"arial", "arial.ttf|arialbd.ttf|ariali.ttf|arialbi.ttf"},
            {"arial black", "ariblk.ttf"},
            {"times new roman", "times.ttf|timesbd.ttf|timesi.ttf|timesbi.ttf"},
            {"consolas", "consola.ttf|consolab.ttf|consolai.ttf|consolaz.ttf"},
            {"courier new", "cour.ttf|courbd.ttf|couri.ttf|courbi.ttf"},
            {"comic sans ms", "comic.ttf|comicbd.ttf|comici.ttf|comicz.ttf"},
            {"impact", "impact.ttf"},
            {"cambria", "cambria.ttc|cambriab.ttf|cambriai.ttf|cambriaz.ttf"},
            {"cambria math", "cambria.ttc"},
            {"calibri", "calibri.ttf|calibrib.ttf|calibrii.ttf|calibriz.ttf|calibril.ttf|calibrili.ttf"},
            {"verdana", "verdana.ttf|verdanab.ttf|verdanai.ttf|verdanaz.ttf"},
            {"tahoma", "tahoma.ttf|tahomabd.ttf"},
            {"georgia", "georgia.ttf|georgiab.ttf|georgiai.ttf|georgiaz.ttf"},
            {"trebuchet ms", "trebuc.ttf|trebucbd.ttf|trebucit.ttf|trebucbi.ttf"},
            {"microsoft yahei", "msyh.ttc|msyhbd.ttc|msyhl.ttc"},
            {"microsoft yahei ui", "msyh.ttc|msyhbd.ttc|msyhl.ttc"},
            {"microsoft jhenghei", "msjh.ttc|msjhbd.ttc|msjhl.ttc"},
            {"yu gothic", "YuGothR.ttc|YuGothM.ttc|YuGothB.ttc|YuGothL.ttc"},
            {"yu gothic ui", "YuGothR.ttc|YuGothM.ttc|YuGothB.ttc|YuGothL.ttc"},
            {"malgun gothic", "malgun.ttf|malgunbd.ttf|malgunsl.ttf"},
            {"nirmala ui", "Nirmala.ttc|Nirmala.ttf|NirmalaB.ttf|NirmalaS.ttf"},
            {"ebrima", "ebrima.ttf|ebrimabd.ttf"},
            {"gadugi", "gadugi.ttf|gadugib.ttf"},
            {"leelawadee ui", "LeelawUI.ttf|LeelaUIb.ttf|LeelUIsl.ttf"},
            {"simsun", "simsun.ttc"},
            {"fangsong", "simfang.ttf"},
        };

        constexpr GenericFamilyDefaults kGeneric = {
            "Segoe UI", "Segoe UI",       "Times New Roman", "Consolas", "Comic Sans MS",
            "Impact",   "Segoe UI Emoji", "Cambria Math",    "FangSong", "Segoe UI",
        };

        constexpr const char *kFallbackFamilies[] = {
            "Segoe UI",   "Segoe UI Symbol", "Segoe UI Emoji", "Microsoft YaHei", "Yu Gothic",         "Malgun Gothic",
            "Nirmala UI", "Ebrima",          "Gadugi",         "Leelawadee UI",   "Segoe UI Historic", "Arial",
        };
#elif defined(CREACT_FONTS_MACOS)
        constexpr WellKnownFamily kKnown[] = {
            {"sf pro", "SFNS.ttf"},
            {"sf pro text", "SFNS.ttf"},
            {"sf pro display", "SFNS.ttf"},
            {".sf ns", "SFNS.ttf"},
            {"sf ns", "SFNS.ttf"},
            {"sf pro rounded", "SFNSRounded.ttf"},
            {"sf mono", "SFNSMono.ttf|SFNSMonoItalic.ttf"},
            {"helvetica", "Helvetica.ttc"},
            {"helvetica neue", "HelveticaNeue.ttc"},
            {"times", "Times.ttc"},
            {"times new roman", "Times New Roman.ttf|Times New Roman Bold.ttf|Times New Roman Italic.ttf|"
                                "Times New Roman Bold Italic.ttf"},
            {"menlo", "Menlo.ttc"},
            {"monaco", "Monaco.ttf"},
            {"courier", "Courier.ttc"},
            {"courier new", "Courier New.ttf|Courier New Bold.ttf|Courier New Italic.ttf|Courier New Bold Italic.ttf"},
            {"arial", "Arial.ttf|Arial Bold.ttf|Arial Italic.ttf|Arial Bold Italic.ttf"},
            {"arial unicode ms", "Arial Unicode.ttf"},
            {"apple color emoji", "Apple Color Emoji.ttc"},
            {"apple symbols", "Apple Symbols.ttf"},
            {"hiragino sans", "ヒラギノ角ゴシック W3.ttc|ヒラギノ角ゴシック W6.ttc"},
            {"pingfang sc", "PingFang.ttc"},
            {"apple sd gothic neo", "AppleSDGothicNeo.ttc"},
            {"apple chancery", "Apple Chancery.ttf"},
            {"papyrus", "Papyrus.ttc"},
            {"stix two math", "STIXTwoMath-Regular.otf"},
            {"lucida grande", "LucidaGrande.ttc"},
            {"geneva", "Geneva.ttf"},
            {"georgia", "Georgia.ttf|Georgia Bold.ttf|Georgia Italic.ttf|Georgia Bold Italic.ttf"},
            {"verdana", "Verdana.ttf|Verdana Bold.ttf|Verdana Italic.ttf|Verdana Bold Italic.ttf"},
            {"comic sans ms", "Comic Sans MS.ttf|Comic Sans MS Bold.ttf"},
            {"impact", "Impact.ttf"},
            {"stfangsong", "STFANGSO.ttf"},
        };

        constexpr GenericFamilyDefaults kGeneric = {
            "SF Pro",  "Helvetica",         "Times",         "Menlo",      "Apple Chancery",
            "Papyrus", "Apple Color Emoji", "STIX Two Math", "STFangsong", "SF Pro Rounded",
        };

        constexpr const char *kFallbackFamilies[] = {
            "Helvetica",   "Apple Symbols",       "Apple Color Emoji", "Hiragino Sans",
            "PingFang SC", "Apple SD Gothic Neo", "Arial Unicode MS",
        };
#elif defined(CREACT_FONTS_IOS)
        constexpr WellKnownFamily kKnown[] = {
            {"sf pro", "SFUI.ttf|Core/SFUI.ttf|CoreUI/SFUI.ttf"},
            {"sf pro text", "SFUI.ttf|Core/SFUI.ttf|CoreUI/SFUI.ttf"},
            {"helvetica", "Helvetica.ttc|Core/Helvetica.ttc|Cache/Helvetica.ttc"},
            {"helvetica neue", "HelveticaNeue.ttc|Core/HelveticaNeue.ttc|Cache/HelveticaNeue.ttc"},
            {"times new roman", "Times.ttc|Core/Times.ttc|CoreAddition/Times.ttc"},
            {"menlo", "Menlo.ttc|Core/Menlo.ttc|CoreAddition/Menlo.ttc"},
            {"courier", "Courier.ttc|Core/Courier.ttc|CoreAddition/Courier.ttc"},
            {"apple color emoji", "Core/AppleColorEmoji@2x.ttc|Core/AppleColorEmoji.ttc"},
            {"pingfang sc", "Core/PingFang.ttc|LanguageSupport/PingFang.ttc"},
        };

        constexpr GenericFamilyDefaults kGeneric = {
            "SF Pro",          "SF Pro",         "Times New Roman",   "Menlo",
            "Snell Roundhand", "Papyrus",        "Apple Color Emoji", "STIX Two Math",
            "STFangsong",      "SF Pro Rounded",
        };

        constexpr const char *kFallbackFamilies[] = {
            "Helvetica", "Apple Symbols", "Apple Color Emoji", "PingFang SC", "Hiragino Sans", "Apple SD Gothic Neo",
        };
#elif defined(CREACT_FONTS_ANDROID)
        constexpr WellKnownFamily kKnown[] = {
            {"roboto", "Roboto-Regular.ttf|RobotoStatic-Regular.ttf|Roboto-Bold.ttf|Roboto-Italic.ttf|"
                       "Roboto-BoldItalic.ttf|Roboto-Medium.ttf|Roboto-Light.ttf|Roboto-Thin.ttf|Roboto-Black.ttf"},
            {"noto serif", "NotoSerif-Regular.ttf|NotoSerif-Bold.ttf|NotoSerif-Italic.ttf|NotoSerif-BoldItalic.ttf"},
            {"droid sans mono", "DroidSansMono.ttf"},
            {"cutive mono", "CutiveMono.ttf"},
            {"dancing script", "DancingScript-Regular.ttf|DancingScript-Bold.ttf"},
            {"coming soon", "ComingSoon.ttf"},
            {"noto color emoji", "NotoColorEmoji.ttf|NotoColorEmojiFlags.ttf"},
            {"noto sans cjk", "NotoSansCJK-Regular.ttc"},
            {"notosanscjk", "NotoSansCJK-Regular.ttc"},
            {"noto sans symbols", "NotoSansSymbols-Regular-Subsetted.ttf|NotoSansSymbols-Regular-Subsetted2.ttf"},
            {"notosanssymbols", "NotoSansSymbols-Regular-Subsetted.ttf|NotoSansSymbols-Regular-Subsetted2.ttf"},
            {"droid sans fallback", "DroidSansFallback.ttf|DroidSansFallbackFull.ttf"},
            {"droidsansfallback", "DroidSansFallback.ttf|DroidSansFallbackFull.ttf"},
        };

        constexpr GenericFamilyDefaults kGeneric = {
            "Roboto", "Roboto",           "Noto Serif", "Droid Sans Mono", "Dancing Script",
            "Roboto", "Noto Color Emoji", "Roboto",     "Roboto",          "Roboto",
        };

        constexpr const char *kFallbackFamilies[] = {
            "Roboto", "NotoSansCJK", "NotoSansSymbols", "Noto Color Emoji", "DroidSansFallback",
        };
#else
        constexpr WellKnownFamily kKnown[] = {
            {"dejavu sans", "truetype/dejavu/DejaVuSans.ttf|truetype/dejavu/DejaVuSans-Bold.ttf|"
                            "truetype/dejavu/DejaVuSans-Oblique.ttf|truetype/dejavu/DejaVuSans-BoldOblique.ttf|"
                            "dejavu/DejaVuSans.ttf|dejavu/DejaVuSans-Bold.ttf|dejavu/DejaVuSans-Oblique.ttf|"
                            "dejavu/DejaVuSans-BoldOblique.ttf|dejavu-sans-fonts/DejaVuSans.ttf|"
                            "dejavu-sans-fonts/DejaVuSans-Bold.ttf"},
            {"dejavu serif", "truetype/dejavu/DejaVuSerif.ttf|truetype/dejavu/DejaVuSerif-Bold.ttf|"
                             "dejavu/DejaVuSerif.ttf|dejavu/DejaVuSerif-Bold.ttf|dejavu-serif-fonts/DejaVuSerif.ttf"},
            {"dejavu sans mono", "truetype/dejavu/DejaVuSansMono.ttf|truetype/dejavu/DejaVuSansMono-Bold.ttf|"
                                 "dejavu/DejaVuSansMono.ttf|dejavu/DejaVuSansMono-Bold.ttf|"
                                 "dejavu-sans-mono-fonts/DejaVuSansMono.ttf"},
            {"liberation sans",
             "truetype/liberation/LiberationSans-Regular.ttf|truetype/liberation/LiberationSans-Bold.ttf|"
             "truetype/liberation/LiberationSans-Italic.ttf|truetype/liberation/LiberationSans-BoldItalic.ttf|"
             "liberation/LiberationSans-Regular.ttf|liberation/LiberationSans-Bold.ttf|"
             "liberation-sans/LiberationSans-Regular.ttf|liberation-sans/LiberationSans-Bold.ttf"},
            {"liberation serif",
             "truetype/liberation/LiberationSerif-Regular.ttf|truetype/liberation/LiberationSerif-Bold.ttf|"
             "liberation/LiberationSerif-Regular.ttf|liberation-serif/LiberationSerif-Regular.ttf"},
            {"liberation mono",
             "truetype/liberation/LiberationMono-Regular.ttf|truetype/liberation/LiberationMono-Bold.ttf|"
             "liberation/LiberationMono-Regular.ttf|liberation-mono/LiberationMono-Regular.ttf"},
            {"noto sans", "truetype/noto/NotoSans-Regular.ttf|truetype/noto/NotoSans-Bold.ttf|"
                          "truetype/noto/NotoSans-Italic.ttf|truetype/noto/NotoSans-BoldItalic.ttf|"
                          "google-noto/NotoSans-Regular.ttf|google-noto/NotoSans-Bold.ttf|noto/NotoSans-Regular.ttf|"
                          "noto/NotoSans-Bold.ttf"},
            {"noto serif", "truetype/noto/NotoSerif-Regular.ttf|truetype/noto/NotoSerif-Bold.ttf|"
                           "google-noto/NotoSerif-Regular.ttf|noto/NotoSerif-Regular.ttf"},
            {"noto sans mono", "truetype/noto/NotoSansMono-Regular.ttf|truetype/noto/NotoSansMono-Bold.ttf|"
                               "google-noto/NotoSansMono-Regular.ttf|noto/NotoSansMono-Regular.ttf"},
            {"noto sans cjk", "opentype/noto/NotoSansCJK-Regular.ttc|opentype/noto/NotoSansCJK-Bold.ttc|"
                              "google-noto-cjk/NotoSansCJK-Regular.ttc|noto-cjk/NotoSansCJK-Regular.ttc"},
            {"noto sans symbols", "truetype/noto/NotoSansSymbols-Regular.ttf|google-noto/NotoSansSymbols-Regular.ttf"},
            {"noto sans symbols2",
             "truetype/noto/NotoSansSymbols2-Regular.ttf|google-noto/NotoSansSymbols2-Regular.ttf"},
            {"noto color emoji", "truetype/noto/NotoColorEmoji.ttf|google-noto-emoji/NotoColorEmoji.ttf|"
                                 "noto/NotoColorEmoji.ttf"},
            {"cantarell", "opentype/cantarell/Cantarell-Regular.otf|opentype/cantarell/Cantarell-Bold.otf|"
                          "cantarell/Cantarell-VF.otf|abattis-cantarell-vf-fonts/Cantarell-VF.otf"},
            {"droid sans fallback", "truetype/droid/DroidSansFallbackFull.ttf|google-droid/DroidSansFallbackFull.ttf"},
        };

        constexpr GenericFamilyDefaults kGeneric = {
            "Cantarell, Noto Sans, DejaVu Sans, Liberation Sans",
            "Noto Sans, DejaVu Sans, Liberation Sans",
            "Noto Serif, DejaVu Serif, Liberation Serif",
            "Noto Sans Mono, DejaVu Sans Mono, Liberation Mono",
            "Comic Neue, URW Chancery L",
            "Impact",
            "Noto Color Emoji",
            "Noto Sans Math, DejaVu Math TeX Gyre",
            "AR PL UKai CN",
            "Noto Sans, DejaVu Sans",
        };

        constexpr const char *kFallbackFamilies[] = {
            "DejaVu Sans",        "Noto Sans",        "Noto Sans CJK",       "Noto Sans Symbols",
            "Noto Sans Symbols2", "Noto Color Emoji", "Droid Sans Fallback",
        };
#endif
    }

    std::span<const WellKnownFamily> wellKnownFamilyFiles() {
        return kKnown;
    }

    const GenericFamilyDefaults &genericFamilyDefaults() {
        return kGeneric;
    }

    std::span<const char *const> systemFallbackFamilies() {
        return kFallbackFamilies;
    }
}
