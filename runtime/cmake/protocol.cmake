include_guard(GLOBAL)

add_library(creact_protocol OBJECT
        src/protocol/command_ring.cpp
        src/protocol/command_ring_props.cpp
        src/protocol/command_ring_tables.cpp
)
target_link_libraries(creact_protocol PUBLIC creact_core)
