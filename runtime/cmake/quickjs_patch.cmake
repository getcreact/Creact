include_guard(GLOBAL)

function(_creact_qjs_edit text_var old new)
    string(FIND "${${text_var}}" "${old}" _at)
    if (_at EQUAL -1)
        set(_qjs_patch_complete FALSE PARENT_SCOPE)
        return()
    endif ()

    string(REPLACE "${old}" "${new}" _edited "${${text_var}}")
    set(${text_var} "${_edited}" PARENT_SCOPE)
endfunction()

macro(_creact_qjs_time_zone_hook)
    set(_c_old [=[static int getTimezoneOffset(int64_t time) {
#if defined(_WIN32)
    DWORD r;
    TIME_ZONE_INFORMATION t;
    r = GetTimeZoneInformation(&t);
    if (r == TIME_ZONE_ID_INVALID)
        return 0;
    if (r == TIME_ZONE_ID_DAYLIGHT)
         return (int)(t.Bias + t.DaylightBias);
    return (int)t.Bias;
#else]=])

    set(_c_new [=[/* creact patch: time zone */
static JSTimezoneOffsetFunc *js_creact_tz_func;
static void *js_creact_tz_opaque;

void JS_SetTimezoneOffsetFunc(JSTimezoneOffsetFunc *func, void *opaque)
{
    js_creact_tz_func = func;
    js_creact_tz_opaque = opaque;
}

#if defined(_WIN32)
#define JS_CREACT_FILETIME_EPOCH_MS 11644473600000LL
#define JS_CREACT_TZ_CACHE 4

typedef struct {
    WORD year;
    ULONGLONG stamp;
    TIME_ZONE_INFORMATION tzi;
} JSCreactTzYear;

static SRWLOCK js_creact_tz_lock = SRWLOCK_INIT;
static JSCreactTzYear js_creact_tz_years[JS_CREACT_TZ_CACHE];
static int js_creact_tz_next;

static int64_t js_creact_filetime_ms(const FILETIME *ft)
{
    ULARGE_INTEGER u;
    u.LowPart = ft->dwLowDateTime;
    u.HighPart = ft->dwHighDateTime;
    return (int64_t)(u.QuadPart / 10000) - JS_CREACT_FILETIME_EPOCH_MS;
}

static BOOL js_creact_tz_for_year(WORD year, TIME_ZONE_INFORMATION *out)
{
    ULONGLONG now = GetTickCount64();
    DYNAMIC_TIME_ZONE_INFORMATION dtzi;
    BOOL ok = FALSE;
    int i;

    AcquireSRWLockShared(&js_creact_tz_lock);
    for (i = 0; i < JS_CREACT_TZ_CACHE; i++) {
        JSCreactTzYear *e = &js_creact_tz_years[i];
        if (e->stamp != 0 && e->year == year && now - e->stamp < 1000) {
            *out = e->tzi;
            ok = TRUE;
            break;
        }
    }
    ReleaseSRWLockShared(&js_creact_tz_lock);
    if (ok)
        return TRUE;

    if (GetDynamicTimeZoneInformation(&dtzi) == TIME_ZONE_ID_INVALID)
        return FALSE;
    if (!GetTimeZoneInformationForYear(year, &dtzi, out)) {
        if (GetTimeZoneInformation(out) == TIME_ZONE_ID_INVALID)
            return FALSE;
    }

    AcquireSRWLockExclusive(&js_creact_tz_lock);
    for (i = 0; i < JS_CREACT_TZ_CACHE; i++) {
        if (js_creact_tz_years[i].year == year)
            break;
    }
    if (i == JS_CREACT_TZ_CACHE) {
        i = js_creact_tz_next;
        js_creact_tz_next = (js_creact_tz_next + 1) % JS_CREACT_TZ_CACHE;
    }
    js_creact_tz_years[i].year = year;
    js_creact_tz_years[i].stamp = now ? now : 1;
    js_creact_tz_years[i].tzi = *out;
    ReleaseSRWLockExclusive(&js_creact_tz_lock);
    return TRUE;
}

static int js_creact_win_offset(int64_t time)
{
    ULARGE_INTEGER u;
    FILETIME ft, lft;
    SYSTEMTIME utc, local;
    TIME_ZONE_INFORMATION tzi;

    if (time < -JS_CREACT_FILETIME_EPOCH_MS)
        time = -JS_CREACT_FILETIME_EPOCH_MS;
    if (time > 253402300799000LL)
        time = 253402300799000LL;
    u.QuadPart = (ULONGLONG)(time + JS_CREACT_FILETIME_EPOCH_MS) * 10000;
    ft.dwLowDateTime = u.LowPart;
    ft.dwHighDateTime = u.HighPart;
    if (!FileTimeToSystemTime(&ft, &utc))
        return 0;
    if (!js_creact_tz_for_year(utc.wYear, &tzi))
        return 0;
    if (!SystemTimeToTzSpecificLocalTime(&tzi, &utc, &local) ||
        !SystemTimeToFileTime(&local, &lft))
        return (int)tzi.Bias;
    return (int)((js_creact_filetime_ms(&ft) - js_creact_filetime_ms(&lft)) / 60000);
}
#endif

static int getTimezoneOffset(int64_t time) {
    if (js_creact_tz_func) {
        int offset;
        if (js_creact_tz_func(time, &offset, js_creact_tz_opaque))
            return offset;
    }
#if defined(_WIN32)
    return js_creact_win_offset(time);
#else]=])

    set(_h_old [=[JS_EXTERN void JS_SetDumpFlags(JSRuntime *rt, uint64_t flags);]=])
    set(_h_new [=[JS_EXTERN void JS_SetDumpFlags(JSRuntime *rt, uint64_t flags);

/* creact patch: time zone */
typedef int JSTimezoneOffsetFunc(int64_t time_ms, int *offset_minutes, void *opaque);
JS_EXTERN void JS_SetTimezoneOffsetFunc(JSTimezoneOffsetFunc *func, void *opaque);
#define JS_CREACT_TZ_HOOK 1]=])

    _creact_qjs_edit(_c_text "${_c_old}" "${_c_new}")
    _creact_qjs_edit(_h_text "${_h_old}" "${_h_new}")
endmacro()

macro(_creact_qjs_runtime_time_zone)
    _creact_qjs_edit(_c_text [=[static JSTimezoneOffsetFunc *js_creact_tz_func;
static void *js_creact_tz_opaque;

void JS_SetTimezoneOffsetFunc(JSTimezoneOffsetFunc *func, void *opaque)
{
    js_creact_tz_func = func;
    js_creact_tz_opaque = opaque;
}]=] [=[/* creact patch: runtime time zone */
void JS_SetTimezoneOffsetFunc(JSRuntime *rt, JSTimezoneOffsetFunc *func, void *opaque)
{
    rt->creact_tz_func = func;
    rt->creact_tz_opaque = opaque;
}]=])
    _creact_qjs_edit(_c_text [=[struct JSRuntime {
    JSMallocFunctions mf;]=] [=[struct JSRuntime {
    JSMallocFunctions mf;
    JSTimezoneOffsetFunc *creact_tz_func;
    void *creact_tz_opaque;]=])
    _creact_qjs_edit(_c_text [=[static int getTimezoneOffset(int64_t time) {
    if (js_creact_tz_func) {
        int offset;
        if (js_creact_tz_func(time, &offset, js_creact_tz_opaque))
            return offset;
    }]=] [=[static int getTimezoneOffset(JSContext *ctx, int64_t time) {
    if (ctx->rt->creact_tz_func) {
        int offset;
        if (ctx->rt->creact_tz_func(time, &offset, ctx->rt->creact_tz_opaque))
            return offset;
    }]=])
    _creact_qjs_edit(_c_text [=[tz = -getTimezoneOffset(d);]=] [=[tz = -getTimezoneOffset(ctx, d);]=])
    _creact_qjs_edit(_c_text [=[tv += getTimezoneOffset(ti) * 60000;]=] [=[tv += getTimezoneOffset(ctx, ti) * 60000;]=])
    _creact_qjs_edit(_c_text [=[return js_int64(getTimezoneOffset((int64_t)trunc(v)));]=]
            [=[return js_int64(getTimezoneOffset(ctx, (int64_t)trunc(v)));]=])
    _creact_qjs_edit(_c_text [=[static double set_date_fields(double fields[minimum_length(7)], int is_local) {]=]
            [=[static double set_date_fields(JSContext *ctx, double fields[minimum_length(7)], int is_local) {]=])
    _creact_qjs_edit(_c_text [=[d = set_date_fields(fields, is_local);]=] [=[d = set_date_fields(ctx, fields, is_local);]=])
    _creact_qjs_edit(_c_text [=[set_date_fields(fields, 1)]=] [=[set_date_fields(ctx, fields, 1)]=])
    _creact_qjs_edit(_c_text [=[set_date_fields(fields, 0)]=] [=[set_date_fields(ctx, fields, 0)]=])
    _creact_qjs_edit(_c_text [=[set_date_fields(fields1, is_local)]=] [=[set_date_fields(ctx, fields1, is_local)]=])
    _creact_qjs_edit(_h_text [=[JS_EXTERN void JS_SetTimezoneOffsetFunc(JSTimezoneOffsetFunc *func, void *opaque);
#define JS_CREACT_TZ_HOOK 1]=] [=[/* creact patch: runtime time zone */
JS_EXTERN void JS_SetTimezoneOffsetFunc(JSRuntime *rt, JSTimezoneOffsetFunc *func, void *opaque);
#define JS_CREACT_RUNTIME_TZ_HOOK 1]=])
endmacro()

function(creact_patch_quickjs src_dir)
    set(_time_zone_marker "creact patch: time zone")
    set(_runtime_time_zone_marker "creact patch: runtime time zone")
    set(_c "${src_dir}/quickjs.c")
    set(_h "${src_dir}/quickjs.h")
    if (NOT EXISTS "${_c}" OR NOT EXISTS "${_h}")
        message(FATAL_ERROR "creact: QuickJS sources not found under ${src_dir}; the QuickJS time zone patch "
                "cannot be applied")
    endif ()

    file(READ "${_c}" _c_text)
    file(READ "${_h}" _h_text)
    set(_c_original "${_c_text}")
    set(_qjs_patch_complete TRUE)
    string(FIND "${_c_text}" "${_time_zone_marker}" _time_zone_done)
    if (_time_zone_done EQUAL -1)
        _creact_qjs_time_zone_hook()
    endif ()

    string(FIND "${_c_text}" "${_runtime_time_zone_marker}" _runtime_time_zone_done)
    if (_runtime_time_zone_done EQUAL -1)
        _creact_qjs_runtime_time_zone()
    endif ()

    if (NOT _qjs_patch_complete)
        message(FATAL_ERROR "creact: QuickJS under ${src_dir} does not contain the code quickjs_patch.cmake expects "
                "(was QuickJS-NG upgraded?). Update the time zone patch in runtime/cmake/quickjs_patch.cmake "
                "to match the new sources.")
    endif ()

    if (_c_text STREQUAL _c_original)
        message(STATUS "creact: QuickJS time zone patch already applied")
        return()
    endif ()

    file(WRITE "${_c}" "${_c_text}")
    file(WRITE "${_h}" "${_h_text}")
    message(STATUS "creact: applied the QuickJS time zone patch")
endfunction()
