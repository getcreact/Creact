creact_grab_dep(
        NAME doctest
        TARGET doctest::doctest
)

add_executable(creact_unit_tests
        allocation_counter.cpp
        buffered_log.cpp
        c_header_sizes.c
        key_consumer.cpp
        main.cpp
        skipped_cases.cpp
        synthetic_bitmap_font.cpp
        synthetic_colr.cpp
        synthetic_font.cpp
        test_affine.cpp
        test_animatable_props.cpp
        test_animation_events.cpp
        test_animation_shorthand.cpp
        test_animation_spec.cpp
        test_animation_timing.cpp
        test_apply_props.cpp
        test_ascii.cpp
        test_auto_min_size.cpp
        test_auto_min_size_measure.cpp
        test_bitmap_glyphs.cpp
        test_blank_codepoints.cpp
        test_blend_mode.cpp
        test_box_shadow_draw.cpp
        test_bytecode_cache.cpp
        test_bytecode_image.cpp
        test_c_api.cpp
        test_c_api_buttons.cpp
        test_c_api_create.cpp
        test_c_api_log.cpp
        test_c_api_sinks.cpp
        test_c_boundary.cpp
        test_c_header.cpp
        test_c_http_sink.cpp
        test_c_web_adapters.cpp
        test_caret_blink.cpp
        test_caret_blink_draw.cpp
        test_caret_blink_host.cpp
        test_clip_path.cpp
        test_clip_shape_stack.cpp
        test_color_bitmap_atlas.cpp
        test_color_glyphs.cpp
        test_colr_atlas.cpp
        test_colr_composite.cpp
        test_colr_paint.cpp
        test_command_ring.cpp
        test_command_ring_bindings.cpp
        test_command_ring_classes.cpp
        test_command_ring_recovery.cpp
        test_command_ring_rejects.cpp
        test_command_ring_values.cpp
        test_compositing_clips.cpp
        test_compositing_hit.cpp
        test_compositing_offscreen.cpp
        test_compositing_opacity.cpp
        test_compositing_outline.cpp
        test_compositing_transforms.cpp
        test_corner_radii.cpp
        test_css_color.cpp
        test_css_list.cpp
        test_css_position.cpp
        test_css_time.cpp
        test_dom_bindings.cpp
        test_dom_events.cpp
        test_dom_focus_events.cpp
        test_dom_key_events.cpp
        test_dom_pointer_events.cpp
        test_dom_scroll_events.cpp
        test_draw_content_opacity.cpp
        test_draw_layer_groups.cpp
        test_draw_layers.cpp
        test_draw_list.cpp
        test_draw_list_clips.cpp
        test_draw_list_images.cpp
        test_draw_list_text.cpp
        test_draw_opacity.cpp
        test_easing.cpp
        test_edit_history.cpp
        test_effect_blur_uniforms.cpp
        test_effect_regions.cpp
        test_effect_uniforms.cpp
        test_emoji_presentation.cpp
        test_event_json.cpp
        test_external_backend.cpp
        test_field_layout.cpp
        test_field_layout_scroll.cpp
        test_field_props.cpp
        test_field_size.cpp
        test_field_wrap.cpp
        test_field_wrap_navigation.cpp
        test_filter_chain.cpp
        test_fixed_compositing.cpp
        test_fixed_layers.cpp
        test_fixed_sticky.cpp
        test_focus_ring.cpp
        test_focus_traversal.cpp
        test_focus_visible.cpp
        test_font_atlas.cpp
        test_font_atlas_faces.cpp
        test_font_atlas_glyphs.cpp
        test_font_atlas_overflow.cpp
        test_font_catalog.cpp
        test_font_fallback.cpp
        test_font_family_selection.cpp
        test_font_file_tables.cpp
        test_font_kerning.cpp
        test_font_manifest.cpp
        test_font_manifest_loading.cpp
        test_font_matching.cpp
        test_font_resolution.cpp
        test_font_size_inheritance.cpp
        test_font_table_robustness.cpp
        test_font_tables.cpp
        test_font_weight_inheritance.cpp
        test_generic_font_families.cpp
        test_gestures.cpp
        test_gif_animations.cpp
        test_gif_decoder.cpp
        test_gif_files.cpp
        test_gif_host.cpp
        test_gif_timeline.cpp
        test_glyph_atlas_eviction.cpp
        test_glyph_atlas_growth.cpp
        test_glyph_atlas_store.cpp
        test_gradient_parser.cpp
        test_gradient_stops.cpp
        test_grapheme.cpp
        test_handle_table.cpp
        test_hit_bounds.cpp
        test_hit_test.cpp
        test_host_diagnostics.cpp
        test_host_events.cpp
        test_host_lifecycle.cpp
        test_host_scroll_api.cpp
        test_host_scroll_clamp.cpp
        test_host_style_table.cpp
        test_host_teardown_memory.cpp
        test_host_tree.cpp
        test_host_viewport.cpp
        test_host_web_platform.cpp
        test_hot_reload.cpp
        test_hover.cpp
        test_hover_transitions.cpp
        test_image_box_paint.cpp
        test_image_events.cpp
        test_image_fit.cpp
        test_image_host.cpp
        test_image_loads.cpp
        test_image_natural_size.cpp
        test_image_probe.cpp
        test_image_reload.cpp
        test_input_hints.cpp
        test_input_hints_by_type.cpp
        test_input_router.cpp
        test_js_bridge.cpp
        test_js_errors.cpp
        test_js_event_loop.cpp
        test_js_runtime.cpp
        test_json_scan.cpp
        test_json_tree.cpp
        test_json_write.cpp
        test_key_consumer.cpp
        test_key_coverage.cpp
        test_key_names.cpp
        test_keyboard_scroll.cpp
        test_keyframe_animation.cpp
        test_keyframe_parser.cpp
        test_keyframe_playback.cpp
        test_layer_groups.cpp
        test_layer_pool.cpp
        test_layer_rect.cpp
        test_layer_shadows.cpp
        test_layer_stack.cpp
        test_layer_targets.cpp
        test_layout_browser_defaults.cpp
        test_layout_classes.cpp
        test_layout_display.cpp
        test_layout_features.cpp
        test_layout_flex.cpp
        test_layout_flow.cpp
        test_layout_flow_defaults.cpp
        test_layout_keywords.cpp
        test_layout_native.cpp
        test_layout_position.cpp
        test_layout_props.cpp
        test_layout_sizing.cpp
        test_layout_tree.cpp
        test_layout_viewport.cpp
        test_layout_warn.cpp
        test_lazy_pipeline_state.cpp
        test_length_expr.cpp
        test_length_math.cpp
        test_length_percentage.cpp
        test_line_placement.cpp
        test_mixed_length_gaps.cpp
        test_mixed_lengths.cpp
        test_module_c_api.cpp
        test_module_manifest.cpp
        test_module_reload.cpp
        test_modules.cpp
        test_motion_context.cpp
        test_motion_events.cpp
        test_motion_specs.cpp
        test_native_stack.cpp
        test_node_box_shapes.cpp
        test_node_coordinates.cpp
        test_node_paint_side_state.cpp
        test_node_side_state.cpp
        test_node_trackers.cpp
        test_node_transform.cpp
        test_os_random.cpp
        test_overflow_axes.cpp
        test_overflow_resolve.cpp
        test_paint_accent_color.cpp
        test_paint_blending.cpp
        test_paint_borders.cpp
        test_paint_clip_path.cpp
        test_paint_filters.cpp
        test_paint_gradients.cpp
        test_paint_inheritance.cpp
        test_paint_key_groups.cpp
        test_paint_keys.cpp
        test_paint_object_fit.cpp
        test_paint_order.cpp
        test_paint_rejected_borders.cpp
        test_paint_rejected_outlines.cpp
        test_paint_rejected_values.cpp
        test_paint_shadows.cpp
        test_paint_text_decoration_keys.cpp
        test_paint_text_keys.cpp
        test_paint_text_values.cpp
        test_paint_value_props.cpp
        test_paint_values.cpp
        test_paint_visibility.cpp
        test_platform_conventions.cpp
        test_platform_conventions_c_api.cpp
        test_platform_conventions_c_struct.cpp
        test_platform_conventions_text_input.cpp
        test_platform_conventions_viewport.cpp
        test_pointer_capture.cpp
        test_pointer_state.cpp
        test_primitive_node.cpp
        test_quiet_events.cpp
        test_redraw.cpp
        test_redraw_input.cpp
        test_render_entry_point.cpp
        test_ring_differential.cpp
        test_ring_recovery_fixture.cpp
        test_rounded_rect.cpp
        test_router_context.cpp
        test_router_cursor.cpp
        test_router_gamepad.cpp
        test_router_geometry_invalidation.cpp
        test_router_keyboard.cpp
        test_router_reentry.cpp
        test_router_text_input_sink.cpp
        test_router_visual_dirty.cpp
        test_scissor_stack.cpp
        test_scroll_anchor.cpp
        test_scroll_extent.cpp
        test_scroll_into_view.cpp
        test_scroll_keys.cpp
        test_scroll_momentum.cpp
        test_scroll_physics.cpp
        test_scroll_route.cpp
        test_scroll_x.cpp
        test_scrollbar_draw.cpp
        test_scrollbar_geometry.cpp
        test_scrollbar_input.cpp
        test_scrollbar_style.cpp
        test_set_vars.cpp
        test_shader_contract.cpp
        test_shaders_built.cpp
        test_shadow_geometry.cpp
        test_shadow_list_parser.cpp
        test_shadow_parser.cpp
        test_skipped_cases.cpp
        test_soft_keyboard_reveal.cpp
        test_starting_style.cpp
        test_sticky_offset.cpp
        test_storage_writer.cpp
        test_style_cascade.cpp
        test_style_reset.cpp
        test_style_table.cpp
        test_style_table_json.cpp
        test_style_to_yoga.cpp
        test_svg.cpp
        test_svg_cache.cpp
        test_svg_markup.cpp
        test_svg_raster.cpp
        test_svg_snapshots.cpp
        test_system_font_index.cpp
        test_system_fonts.cpp
        test_tab_index_order.cpp
        test_tab_stops.cpp
        test_text_boundaries.cpp
        test_text_boundary_edges.cpp
        test_text_case.cpp
        test_text_chars.cpp
        test_text_decoration_waves.cpp
        test_text_decorations.cpp
        test_text_draw.cpp
        test_text_edit_history.cpp
        test_text_editing_clipboard.cpp
        test_text_editing_host.cpp
        test_text_editing_pointer.cpp
        test_text_editing_router.cpp
        test_text_editing_undo.cpp
        test_text_editor.cpp
        test_text_editor_clipboard.cpp
        test_text_editor_keys.cpp
        test_text_editor_pointer.cpp
        test_text_editor_sync.cpp
        test_text_emitter.cpp
        test_text_input_area.cpp
        test_text_input_draw.cpp
        test_text_input_draw_multiline.cpp
        test_text_input_features.cpp
        test_text_input_hints_c_api.cpp
        test_text_layout.cpp
        test_text_layout_engine.cpp
        test_text_layout_features.cpp
        test_text_layout_lines.cpp
        test_text_line_boxes.cpp
        test_text_line_limits.cpp
        test_text_lines.cpp
        test_text_max_length.cpp
        test_text_measure.cpp
        test_text_params.cpp
        test_text_run_metrics.cpp
        test_text_shadow.cpp
        test_text_shadow_commands.cpp
        test_text_span_binding.cpp
        test_text_span_hit.cpp
        test_text_span_host.cpp
        test_text_span_layout.cpp
        test_text_span_paint.cpp
        test_text_style.cpp
        test_texture_handle_cache.cpp
        test_texture_resolver.cpp
        test_timezone.cpp
        test_top_layer.cpp
        test_top_layer_input.cpp
        test_top_layer_paint.cpp
        test_touch_overscroll.cpp
        test_transform_interpolation.cpp
        test_transform_parser.cpp
        test_transform_parser_values.cpp
        test_transform_properties.cpp
        test_transformed_bounds.cpp
        test_transition_baseline.cpp
        test_transition_layout_props.cpp
        test_transition_playback.cpp
        test_transition_properties.cpp
        test_transition_specs.cpp
        test_transition_triggers.cpp
        test_utf8.cpp
        test_utf8_paths.cpp
        test_warn_once.cpp
        test_web_bindings.cpp
        test_web_conventions.cpp
        test_web_http.cpp
        test_web_http_sinks.cpp
        test_web_sinks.cpp
        test_web_socket_sinks.cpp
        test_web_state.cpp
        test_web_timers.cpp
        test_web_websocket.cpp
        test_wheel_input.cpp
        test_wheel_router.cpp
        test_wheel_scrolling.cpp
        test_yoga_insets.cpp
        test_yoga_values.cpp
)

if (CREACT_BACKEND_OPENGL)
    target_sources(creact_unit_tests PRIVATE
            test_gl_renderer_lifecycle.cpp
            test_gl_shader_sources.cpp
    )
endif ()

if (CREACT_BACKEND_OPENGL AND TARGET SDL3::SDL3)
    target_sources(creact_unit_tests PRIVATE
            test_gl_borders.cpp
            test_gl_compositing.cpp
            test_gl_effect_backdrop.cpp
            test_gl_effect_blending.cpp
            test_gl_effect_blur.cpp
            test_gl_effect_masks.cpp
            test_gl_effects.cpp
            test_gl_gradients.cpp
            test_gl_layer_targets.cpp
            test_gl_opacity_blend.cpp
            test_gl_paint.cpp
            test_gl_shadows.cpp
            test_gl_text_paint.cpp
            test_host_redraw_gl.cpp
    )
endif ()

if (TARGET SDL3::SDL3)
    target_sources(creact_unit_tests PRIVATE
            test_sdl_event_shim.cpp
            test_sdl_text_events.cpp
    )
endif ()

if (CREACT_BACKEND_SDL3GPU)
    target_sources(creact_unit_tests PRIVATE
            test_sdlgpu_lazy_pipelines.cpp
            test_sdlgpu_pipeline_report.cpp
    )
endif ()

if (TARGET creact_bench_support)
    target_sources(creact_unit_tests PRIVATE
            test_bench_options.cpp
            test_bench_probes.cpp
            test_bench_report.cpp
            test_bench_stats.cpp
    )
    target_link_libraries(creact_unit_tests PRIVATE creact_bench_support)
endif ()

get_target_property(_creact_shaders_dir creact CREACT_COMPILED_SHADERS_DIR)
get_target_property(_creact_shader_extensions creact CREACT_COMPILED_SHADER_EXTENSIONS)
if (_creact_shaders_dir AND _creact_shader_extensions)
    list(JOIN _creact_shader_extensions "," _creact_shader_extension_list)
    target_compile_definitions(creact_unit_tests PRIVATE
            CREACT_SHADERS_BUILD_DIR="${_creact_shaders_dir}"
            CREACT_SHADER_BLOB_EXTENSIONS="${_creact_shader_extension_list}")
    if (TARGET creact_shaders)
        add_dependencies(creact_unit_tests creact_shaders)
    endif ()
endif ()

target_link_libraries(creact_unit_tests
        PRIVATE
        creact
        creact_module_browser_layout
        creact_module_svg_raster
        creact_diagnostics
        creact_core
        creact_assets
        creact_protocol
        creact_render
        creact_texture_resolver
        creact_layout
        creact_input
        creact_engine
        doctest::doctest
)

target_compile_definitions(creact_unit_tests PRIVATE
        CREACT_RING_FIXTURES_DIR="${CMAKE_CURRENT_SOURCE_DIR}/fixtures"
        CREACT_SHADER_SOURCE_DIR="${PROJECT_SOURCE_DIR}/runtime/shaders"
        CREACT_VAR_NUMBER_FIXTURE="${PROJECT_SOURCE_DIR}/compiler/runtime-js/tests/fixtures/var-number-format.json"
        CREACT_ENABLE_COMMAND_RING=$<BOOL:${CREACT_COMMAND_RING}>)

target_include_directories(creact_unit_tests PRIVATE
        ${PROJECT_SOURCE_DIR}/runtime/src
        ${PROJECT_SOURCE_DIR}/runtime/include
)

creact_stage_runtime_dlls_for(creact_unit_tests)

add_test(NAME creact_unit COMMAND creact_unit_tests)

add_test(NAME creact_quickjs_patch_mismatch
        COMMAND ${CMAKE_COMMAND} -DWORK_DIR=${CMAKE_CURRENT_BINARY_DIR}
        -P ${PROJECT_SOURCE_DIR}/runtime/tests/cmake/quickjs_patch_mismatch.cmake)
set_tests_properties(creact_quickjs_patch_mismatch PROPERTIES
        PASS_REGULAR_EXPRESSION "does[ \r\n]+not[ \r\n]+contain[ \r\n]+the[ \r\n]+code")

add_test(NAME creact_shader_staging_restages
        COMMAND ${CMAKE_COMMAND} -DWORK_DIR=${CMAKE_CURRENT_BINARY_DIR} "-DGENERATOR=${CMAKE_GENERATOR}"
        -P ${PROJECT_SOURCE_DIR}/runtime/tests/cmake/shader_staging_restages.cmake)
