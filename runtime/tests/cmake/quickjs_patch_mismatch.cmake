include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/quickjs_patch.cmake")

set(_dir "${WORK_DIR}/quickjs_patch_mismatch")
file(REMOVE_RECURSE "${_dir}")
file(MAKE_DIRECTORY "${_dir}")
file(WRITE "${_dir}/quickjs.c" "static int getTimezoneOffset(int64_t time) { return 0; }\n")
file(WRITE "${_dir}/quickjs.h" "JS_EXTERN void JS_SetDumpFlags(JSRuntime *rt, uint64_t flags);\n")

creact_patch_quickjs("${_dir}")
