#include "../code/renderer/tr_local.h"
/* The legacy shim rewrites planar array pointers while interleaving them.
 * Restore the original CPU arrays before every shader pass, including sky clouds. */
typedef struct { GLint size; GLenum type; GLsizei stride; const void *pointer; } webArray_t;
static webArray_t webVertex, webColor, webTexcoord[2];
static int webClientUnit;
void Web_ClientActiveTexture(GLenum unit) {
    webClientUnit=unit-GL_TEXTURE0;
    glClientActiveTexture(unit);
}
static void Web_VertexPointer(GLint size, GLenum type, GLsizei stride, const void *pointer) {
    webVertex=(webArray_t){size,type,stride,pointer}; glVertexPointer(size,type,stride,pointer);
}
static void Web_ColorPointer(GLint size, GLenum type, GLsizei stride, const void *pointer) {
    webColor=(webArray_t){size,type,stride,pointer}; glColorPointer(size,type,stride,pointer);
}
static void Web_TexCoordPointer(GLint size, GLenum type, GLsizei stride, const void *pointer) {
    if(webClientUnit<0 || webClientUnit>=2) ri.Error(ERR_FATAL,"Invalid WebGL texture unit");
    webTexcoord[webClientUnit]=(webArray_t){size,type,stride,pointer}; glTexCoordPointer(size,type,stride,pointer);
}
static void Web_RestoreArrays(void) {
    int i;
    if(webVertex.type) glVertexPointer(webVertex.size,webVertex.type,webVertex.stride,webVertex.pointer);
    if(webColor.type) glColorPointer(webColor.size,webColor.type,webColor.stride,webColor.pointer);
    for(i=0;i<2;i++) if(webTexcoord[i].type) {
        glClientActiveTexture(GL_TEXTURE0+i);
        glTexCoordPointer(webTexcoord[i].size,webTexcoord[i].type,webTexcoord[i].stride,webTexcoord[i].pointer);
    }
    glClientActiveTexture(GL_TEXTURE0+webClientUnit);
}
/* The original tessellator stores 32-bit indices; legacy WebGL consumes 16-bit. */
static void Web_DrawElements(GLenum mode, GLsizei count, GLenum type, const void *indices) {
    static GLushort *converted;
    static int capacity;
    int i;
    const GLuint *source=indices;
    Web_RestoreArrays();
    if(type==GL_UNSIGNED_INT) {
        if(count>capacity) { free(converted); converted=malloc(count*sizeof(*converted)); capacity=count; }
        for(i=0;i<count;i++) {
            if(source[i]>65535) ri.Error(ERR_FATAL,"WebGL index exceeds 16-bit range");
            converted[i]=source[i];
        }
        glDrawElements(mode,count,GL_UNSIGNED_SHORT,converted);
    } else glDrawElements(mode,count,type,indices);
}
/* Emscripten only handles enum texture environment modes through glTexEnvi. */
static void Web_TexEnvf(GLenum target, GLenum pname, GLfloat param) {
    if(pname==GL_TEXTURE_ENV_MODE) glTexEnvi(target,pname,(GLint)param);
    else glTexEnvf(target,pname,param);
}
/* Map desktop texture storage and edge modes to WebGL 1 equivalents. */
static void Web_TexImage2D(GLenum target, GLint level, GLint internal, GLsizei w, GLsizei h, GLint border, GLenum format, GLenum type, const void *pixels) {
    glTexImage2D(target,level,format,w,h,0,format,type,pixels);
}
static void Web_TexParameteri(GLenum target, GLenum pname, GLint param) {
    GLint bound; glGetIntegerv(GL_TEXTURE_BINDING_2D,&bound); if(!bound) return;
    glTexParameteri(target,pname,param==GL_CLAMP ? GL_CLAMP_TO_EDGE : param);
}
static void Web_TexParameterf(GLenum target, GLenum pname, GLfloat param) {
    GLint bound; glGetIntegerv(GL_TEXTURE_BINDING_2D,&bound); if(!bound) return;
    glTexParameterf(target,pname,param==GL_CLAMP ? GL_CLAMP_TO_EDGE : param);
}
static void Web_TexParameterfv(GLenum target, GLenum pname, const GLfloat *params) {
    /* Border color is unavailable in WebGL; fog uses clamp-to-edge instead. */
    if(pname==GL_TEXTURE_BORDER_COLOR) return;
    glTexParameterfv(target,pname,params);
}
/* WebGL exposes one browser-managed default framebuffer. */
static void Web_DrawBuffer(GLenum mode) { if(mode!=GL_FRONT && mode!=GL_BACK) ri.Error(ERR_FATAL,"Unsupported draw buffer"); }
static void Web_ArrayElement(GLint i) { ri.Error(ERR_FATAL,"Use r_primitives 2 in the browser"); }
static void Web_CallList(GLuint i) { ri.Error(ERR_FATAL,"Display list surfaces are unsupported in WebGL"); }
  void ( APIENTRY * qglAlphaFunc )(GLenum func, GLclampf ref) = glAlphaFunc;
  void ( APIENTRY * qglArrayElement )(GLint i) = Web_ArrayElement;
  void ( APIENTRY * qglBegin )(GLenum mode) = glBegin;
  void ( APIENTRY * qglBindTexture )(GLenum target, GLuint texture) = glBindTexture;
  void ( APIENTRY * qglBlendFunc )(GLenum sfactor, GLenum dfactor) = glBlendFunc;
  void ( APIENTRY * qglCallList )(GLuint list) = Web_CallList;
  void ( APIENTRY * qglClear )(GLbitfield mask) = glClear;
  void ( APIENTRY * qglClearColor )(GLclampf red, GLclampf green, GLclampf blue, GLclampf alpha) = glClearColor;
  void ( APIENTRY * qglClearDepth )(GLclampd depth) = glClearDepth;
  void ( APIENTRY * qglClearStencil )(GLint s) = glClearStencil;
  void ( APIENTRY * qglClipPlane )(GLenum plane, const GLdouble *equation) = glClipPlane;
  void ( APIENTRY * qglColor3f )(GLfloat red, GLfloat green, GLfloat blue) = glColor3f;
  void ( APIENTRY * qglColor4f )(GLfloat red, GLfloat green, GLfloat blue, GLfloat alpha) = glColor4f;
  void ( APIENTRY * qglColor4ubv )(const GLubyte *v) = glColor4ubv;
  void ( APIENTRY * qglColorMask )(GLboolean red, GLboolean green, GLboolean blue, GLboolean alpha) = glColorMask;
  void ( APIENTRY * qglColorPointer )(GLint size, GLenum type, GLsizei stride, const GLvoid *pointer) = Web_ColorPointer;
  void ( APIENTRY * qglCullFace )(GLenum mode) = glCullFace;
  void ( APIENTRY * qglDeleteTextures )(GLsizei n, const GLuint *textures) = glDeleteTextures;
  void ( APIENTRY * qglDepthFunc )(GLenum func) = glDepthFunc;
  void ( APIENTRY * qglDepthMask )(GLboolean flag) = glDepthMask;
  void ( APIENTRY * qglDepthRange )(GLclampd zNear, GLclampd zFar) = glDepthRange;
  void ( APIENTRY * qglDisable )(GLenum cap) = glDisable;
  void ( APIENTRY * qglDisableClientState )(GLenum array) = glDisableClientState;
  void ( APIENTRY * qglDrawBuffer )(GLenum mode) = Web_DrawBuffer;
  void ( APIENTRY * qglDrawElements )(GLenum mode, GLsizei count, GLenum type, const GLvoid *indices) = Web_DrawElements;
  void ( APIENTRY * qglEnable )(GLenum cap) = glEnable;
  void ( APIENTRY * qglEnableClientState )(GLenum array) = glEnableClientState;
  void ( APIENTRY * qglEnd )(void) = glEnd;
  void ( APIENTRY * qglFinish )(void) = glFinish;
  GLenum ( APIENTRY * qglGetError )(void) = glGetError;
  void ( APIENTRY * qglGetIntegerv )(GLenum pname, GLint *params) = glGetIntegerv;
  void ( APIENTRY * qglLineWidth )(GLfloat width) = glLineWidth;
  void ( APIENTRY * qglLoadIdentity )(void) = glLoadIdentity;
  void ( APIENTRY * qglLoadMatrixf )(const GLfloat *m) = glLoadMatrixf;
  void ( APIENTRY * qglMatrixMode )(GLenum mode) = glMatrixMode;
  void ( APIENTRY * qglOrtho )(GLdouble left, GLdouble right, GLdouble bottom, GLdouble top, GLdouble zNear, GLdouble zFar) = glOrtho;
  void ( APIENTRY * qglPolygonMode )(GLenum face, GLenum mode) = glPolygonMode;
  void ( APIENTRY * qglPolygonOffset )(GLfloat factor, GLfloat units) = glPolygonOffset;
  void ( APIENTRY * qglPopMatrix )(void) = glPopMatrix;
  void ( APIENTRY * qglPushMatrix )(void) = glPushMatrix;
  void ( APIENTRY * qglReadPixels )(GLint x, GLint y, GLsizei width, GLsizei height, GLenum format, GLenum type, GLvoid *pixels) = glReadPixels;
  void ( APIENTRY * qglScissor )(GLint x, GLint y, GLsizei width, GLsizei height) = glScissor;
  void ( APIENTRY * qglShadeModel )(GLenum mode) = glShadeModel;
  void ( APIENTRY * qglStencilFunc )(GLenum func, GLint ref, GLuint mask) = glStencilFunc;
  void ( APIENTRY * qglStencilMask )(GLuint mask) = glStencilMask;
  void ( APIENTRY * qglStencilOp )(GLenum fail, GLenum zfail, GLenum zpass) = glStencilOp;
  void ( APIENTRY * qglTexCoord2f )(GLfloat s, GLfloat t) = glTexCoord2f;
  void ( APIENTRY * qglTexCoord2fv )(const GLfloat *v) = glTexCoord2fv;
  void ( APIENTRY * qglTexCoordPointer )(GLint size, GLenum type, GLsizei stride, const GLvoid *pointer) = Web_TexCoordPointer;
  void ( APIENTRY * qglTexEnvf )(GLenum target, GLenum pname, GLfloat param) = Web_TexEnvf;
  void ( APIENTRY * qglTexImage2D )(GLenum target, GLint level, GLint internalformat, GLsizei width, GLsizei height, GLint border, GLenum format, GLenum type, const GLvoid *pixels) = Web_TexImage2D;
  void ( APIENTRY * qglTexParameterf )(GLenum target, GLenum pname, GLfloat param) = Web_TexParameterf;
  void ( APIENTRY * qglTexParameterfv )(GLenum target, GLenum pname, const GLfloat *params) = Web_TexParameterfv;
  void ( APIENTRY * qglTexSubImage2D )(GLenum target, GLint level, GLint xoffset, GLint yoffset, GLsizei width, GLsizei height, GLenum format, GLenum type, const GLvoid *pixels) = glTexSubImage2D;
  void ( APIENTRY * qglTranslatef )(GLfloat x, GLfloat y, GLfloat z) = glTranslatef;
  void ( APIENTRY * qglVertex2f )(GLfloat x, GLfloat y) = glVertex2f;
  void ( APIENTRY * qglVertex3f )(GLfloat x, GLfloat y, GLfloat z) = glVertex3f;
  void ( APIENTRY * qglVertex3fv )(const GLfloat *v) = glVertex3fv;
  void ( APIENTRY * qglVertexPointer )(GLint size, GLenum type, GLsizei stride, const GLvoid *pointer) = Web_VertexPointer;
  void ( APIENTRY * qglViewport )(GLint x, GLint y, GLsizei width, GLsizei height) = glViewport;
void (APIENTRY *qglGenTextures)(GLsizei n, GLuint *textures) = glGenTextures;
