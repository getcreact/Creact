#ifndef CREACT_TESTS_UNIT_KEYFRAME_FIXTURES_H
#define CREACT_TESTS_UNIT_KEYFRAME_FIXTURES_H

namespace creact::test {
    inline constexpr const char *kSampleKeyframes = R"json({
  "fade": [
    { "offset": 0, "props": { "opacity": 0 } },
    { "offset": 1, "props": { "opacity": 0.2 } }
  ],
  "slide": [
    { "offset": 0, "props": { "transform": "translateX(0px)" } },
    { "offset": 1, "props": { "transform": "translateX(100px)" } }
  ],
  "grow": [
    { "offset": 0, "props": { "width": 0, "marginTop": 0 } },
    { "offset": 1, "props": { "width": 100, "marginTop": 20 } }
  ],
  "to-only": [
    { "offset": 1, "props": { "opacity": 0 } }
  ],
  "eased": [
    { "offset": 0, "props": { "opacity": 0, "animationTimingFunction": "steps(2)" } },
    { "offset": 0.5, "props": { "opacity": 0.5 } },
    { "offset": 1, "props": { "opacity": 1 } }
  ],
  "spin": [
    { "offset": 0, "props": { "transform": "rotate(0deg)" } },
    { "offset": 1, "props": { "transform": "rotate(360deg)" } }
  ]
})json";
}

#endif
