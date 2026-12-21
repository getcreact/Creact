include_guard(GLOBAL)

add_library(creact_assets OBJECT
        src/assets/asset_sources.cpp
)
target_link_libraries(creact_assets PUBLIC creact_core)
