#include <glad/glad.h>

#include <stddef.h>

PFNGLACTIVETEXTUREPROC glad_glActiveTexture = NULL;
PFNGLBINDFRAMEBUFFERPROC glad_glBindFramebuffer = NULL;
PFNGLCHECKFRAMEBUFFERSTATUSPROC glad_glCheckFramebufferStatus = NULL;
PFNGLDELETEFRAMEBUFFERSPROC glad_glDeleteFramebuffers = NULL;
PFNGLFRAMEBUFFERTEXTURE2DPROC glad_glFramebufferTexture2D = NULL;
PFNGLGENFRAMEBUFFERSPROC glad_glGenFramebuffers = NULL;
PFNGLGETFLOATVPROC glad_glGetFloatv = NULL;
PFNGLUNIFORM4FVPROC glad_glUniform4fv = NULL;
PFNGLDRAWARRAYSPROC glad_glDrawArrays = NULL;
PFNGLBLITFRAMEBUFFERPROC glad_glBlitFramebuffer = NULL;
PFNGLATTACHSHADERPROC glad_glAttachShader = NULL;
PFNGLBINDBUFFERPROC glad_glBindBuffer = NULL;
PFNGLBINDTEXTUREPROC glad_glBindTexture = NULL;
PFNGLBINDVERTEXARRAYPROC glad_glBindVertexArray = NULL;
PFNGLBLENDFUNCSEPARATEPROC glad_glBlendFuncSeparate = NULL;
PFNGLBUFFERDATAPROC glad_glBufferData = NULL;
PFNGLCLEARPROC glad_glClear = NULL;
PFNGLCLEARCOLORPROC glad_glClearColor = NULL;
PFNGLCOMPILESHADERPROC glad_glCompileShader = NULL;
PFNGLCREATEPROGRAMPROC glad_glCreateProgram = NULL;
PFNGLCREATESHADERPROC glad_glCreateShader = NULL;
PFNGLDELETEBUFFERSPROC glad_glDeleteBuffers = NULL;
PFNGLDELETEPROGRAMPROC glad_glDeleteProgram = NULL;
PFNGLDELETESHADERPROC glad_glDeleteShader = NULL;
PFNGLDELETETEXTURESPROC glad_glDeleteTextures = NULL;
PFNGLDELETEVERTEXARRAYSPROC glad_glDeleteVertexArrays = NULL;
PFNGLDISABLEPROC glad_glDisable = NULL;
PFNGLDRAWELEMENTSINSTANCEDPROC glad_glDrawElementsInstanced = NULL;
PFNGLENABLEPROC glad_glEnable = NULL;
PFNGLENABLEVERTEXATTRIBARRAYPROC glad_glEnableVertexAttribArray = NULL;
PFNGLGENBUFFERSPROC glad_glGenBuffers = NULL;
PFNGLGENTEXTURESPROC glad_glGenTextures = NULL;
PFNGLGENVERTEXARRAYSPROC glad_glGenVertexArrays = NULL;
PFNGLGETINTEGERVPROC glad_glGetIntegerv = NULL;
PFNGLGETPROGRAMINFOLOGPROC glad_glGetProgramInfoLog = NULL;
PFNGLGETPROGRAMIVPROC glad_glGetProgramiv = NULL;
PFNGLGETSHADERINFOLOGPROC glad_glGetShaderInfoLog = NULL;
PFNGLGETSHADERIVPROC glad_glGetShaderiv = NULL;
PFNGLGETSTRINGPROC glad_glGetString = NULL;
PFNGLGETUNIFORMLOCATIONPROC glad_glGetUniformLocation = NULL;
PFNGLISENABLEDPROC glad_glIsEnabled = NULL;
PFNGLLINKPROGRAMPROC glad_glLinkProgram = NULL;
PFNGLPIXELSTOREIPROC glad_glPixelStorei = NULL;
PFNGLSCISSORPROC glad_glScissor = NULL;
PFNGLSHADERSOURCEPROC glad_glShaderSource = NULL;
PFNGLTEXIMAGE2DPROC glad_glTexImage2D = NULL;
PFNGLTEXPARAMETERIPROC glad_glTexParameteri = NULL;
PFNGLTEXSUBIMAGE2DPROC glad_glTexSubImage2D = NULL;
PFNGLUNIFORM1IPROC glad_glUniform1i = NULL;
PFNGLUNIFORM2FPROC glad_glUniform2f = NULL;
PFNGLUSEPROGRAMPROC glad_glUseProgram = NULL;
PFNGLVERTEXATTRIBDIVISORPROC glad_glVertexAttribDivisor = NULL;
PFNGLVERTEXATTRIBPOINTERPROC glad_glVertexAttribPointer = NULL;
PFNGLVIEWPORTPROC glad_glViewport = NULL;

static const char *glad_missing = NULL;

const char *gladMissingGLFunction(void) { return glad_missing; }

#define CREACT_GLAD_LOAD(target, type, name)                    \
    do {                                                        \
        void* p = load(name);                                   \
        if (p == NULL) { if (!glad_missing) glad_missing = name; } \
        target = (type)p;                                       \
    } while (0)

int gladLoadGLLoader(GLADloadproc load) {
    if (load == NULL) return 0;
    glad_missing = NULL;

    CREACT_GLAD_LOAD(glad_glActiveTexture, PFNGLACTIVETEXTUREPROC, "glActiveTexture");
    CREACT_GLAD_LOAD(glad_glAttachShader, PFNGLATTACHSHADERPROC, "glAttachShader");
    CREACT_GLAD_LOAD(glad_glBindBuffer, PFNGLBINDBUFFERPROC, "glBindBuffer");
    CREACT_GLAD_LOAD(glad_glBindTexture, PFNGLBINDTEXTUREPROC, "glBindTexture");
    CREACT_GLAD_LOAD(glad_glBindVertexArray, PFNGLBINDVERTEXARRAYPROC, "glBindVertexArray");
    CREACT_GLAD_LOAD(glad_glBlendFuncSeparate, PFNGLBLENDFUNCSEPARATEPROC, "glBlendFuncSeparate");
    CREACT_GLAD_LOAD(glad_glBufferData, PFNGLBUFFERDATAPROC, "glBufferData");
    CREACT_GLAD_LOAD(glad_glClear, PFNGLCLEARPROC, "glClear");
    CREACT_GLAD_LOAD(glad_glClearColor, PFNGLCLEARCOLORPROC, "glClearColor");
    CREACT_GLAD_LOAD(glad_glCompileShader, PFNGLCOMPILESHADERPROC, "glCompileShader");
    CREACT_GLAD_LOAD(glad_glCreateProgram, PFNGLCREATEPROGRAMPROC, "glCreateProgram");
    CREACT_GLAD_LOAD(glad_glCreateShader, PFNGLCREATESHADERPROC, "glCreateShader");
    CREACT_GLAD_LOAD(glad_glDeleteBuffers, PFNGLDELETEBUFFERSPROC, "glDeleteBuffers");
    CREACT_GLAD_LOAD(glad_glDeleteProgram, PFNGLDELETEPROGRAMPROC, "glDeleteProgram");
    CREACT_GLAD_LOAD(glad_glDeleteShader, PFNGLDELETESHADERPROC, "glDeleteShader");
    CREACT_GLAD_LOAD(glad_glDeleteTextures, PFNGLDELETETEXTURESPROC, "glDeleteTextures");
    CREACT_GLAD_LOAD(glad_glDeleteVertexArrays, PFNGLDELETEVERTEXARRAYSPROC, "glDeleteVertexArrays");
    CREACT_GLAD_LOAD(glad_glDisable, PFNGLDISABLEPROC, "glDisable");
    CREACT_GLAD_LOAD(glad_glDrawElementsInstanced, PFNGLDRAWELEMENTSINSTANCEDPROC, "glDrawElementsInstanced");
    CREACT_GLAD_LOAD(glad_glEnable, PFNGLENABLEPROC, "glEnable");
    CREACT_GLAD_LOAD(glad_glEnableVertexAttribArray, PFNGLENABLEVERTEXATTRIBARRAYPROC, "glEnableVertexAttribArray");
    CREACT_GLAD_LOAD(glad_glGenBuffers, PFNGLGENBUFFERSPROC, "glGenBuffers");
    CREACT_GLAD_LOAD(glad_glGenTextures, PFNGLGENTEXTURESPROC, "glGenTextures");
    CREACT_GLAD_LOAD(glad_glGenVertexArrays, PFNGLGENVERTEXARRAYSPROC, "glGenVertexArrays");
    CREACT_GLAD_LOAD(glad_glGetIntegerv, PFNGLGETINTEGERVPROC, "glGetIntegerv");
    CREACT_GLAD_LOAD(glad_glGetProgramInfoLog, PFNGLGETPROGRAMINFOLOGPROC, "glGetProgramInfoLog");
    CREACT_GLAD_LOAD(glad_glGetProgramiv, PFNGLGETPROGRAMIVPROC, "glGetProgramiv");
    CREACT_GLAD_LOAD(glad_glGetShaderInfoLog, PFNGLGETSHADERINFOLOGPROC, "glGetShaderInfoLog");
    CREACT_GLAD_LOAD(glad_glGetShaderiv, PFNGLGETSHADERIVPROC, "glGetShaderiv");
    CREACT_GLAD_LOAD(glad_glGetString, PFNGLGETSTRINGPROC, "glGetString");
    CREACT_GLAD_LOAD(glad_glGetUniformLocation, PFNGLGETUNIFORMLOCATIONPROC, "glGetUniformLocation");
    CREACT_GLAD_LOAD(glad_glIsEnabled, PFNGLISENABLEDPROC, "glIsEnabled");
    CREACT_GLAD_LOAD(glad_glLinkProgram, PFNGLLINKPROGRAMPROC, "glLinkProgram");
    CREACT_GLAD_LOAD(glad_glPixelStorei, PFNGLPIXELSTOREIPROC, "glPixelStorei");
    CREACT_GLAD_LOAD(glad_glScissor, PFNGLSCISSORPROC, "glScissor");
    CREACT_GLAD_LOAD(glad_glShaderSource, PFNGLSHADERSOURCEPROC, "glShaderSource");
    CREACT_GLAD_LOAD(glad_glTexImage2D, PFNGLTEXIMAGE2DPROC, "glTexImage2D");
    CREACT_GLAD_LOAD(glad_glTexParameteri, PFNGLTEXPARAMETERIPROC, "glTexParameteri");
    CREACT_GLAD_LOAD(glad_glTexSubImage2D, PFNGLTEXSUBIMAGE2DPROC, "glTexSubImage2D");
    CREACT_GLAD_LOAD(glad_glUniform1i, PFNGLUNIFORM1IPROC, "glUniform1i");
    CREACT_GLAD_LOAD(glad_glUniform2f, PFNGLUNIFORM2FPROC, "glUniform2f");
    CREACT_GLAD_LOAD(glad_glUseProgram, PFNGLUSEPROGRAMPROC, "glUseProgram");
    CREACT_GLAD_LOAD(glad_glVertexAttribDivisor, PFNGLVERTEXATTRIBDIVISORPROC, "glVertexAttribDivisor");
    CREACT_GLAD_LOAD(glad_glVertexAttribPointer, PFNGLVERTEXATTRIBPOINTERPROC, "glVertexAttribPointer");
    CREACT_GLAD_LOAD(glad_glViewport, PFNGLVIEWPORTPROC, "glViewport");
    CREACT_GLAD_LOAD(glad_glBindFramebuffer, PFNGLBINDFRAMEBUFFERPROC, "glBindFramebuffer");
    CREACT_GLAD_LOAD(glad_glCheckFramebufferStatus, PFNGLCHECKFRAMEBUFFERSTATUSPROC, "glCheckFramebufferStatus");
    CREACT_GLAD_LOAD(glad_glDeleteFramebuffers, PFNGLDELETEFRAMEBUFFERSPROC, "glDeleteFramebuffers");
    CREACT_GLAD_LOAD(glad_glFramebufferTexture2D, PFNGLFRAMEBUFFERTEXTURE2DPROC, "glFramebufferTexture2D");
    CREACT_GLAD_LOAD(glad_glGenFramebuffers, PFNGLGENFRAMEBUFFERSPROC, "glGenFramebuffers");
    CREACT_GLAD_LOAD(glad_glGetFloatv, PFNGLGETFLOATVPROC, "glGetFloatv");
    CREACT_GLAD_LOAD(glad_glUniform4fv, PFNGLUNIFORM4FVPROC, "glUniform4fv");
    CREACT_GLAD_LOAD(glad_glDrawArrays, PFNGLDRAWARRAYSPROC, "glDrawArrays");
    CREACT_GLAD_LOAD(glad_glBlitFramebuffer, PFNGLBLITFRAMEBUFFERPROC, "glBlitFramebuffer");

    return glad_missing == NULL ? 1 : 0;
}
