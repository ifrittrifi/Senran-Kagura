// Minimal headless GL compile checker (Mesa surfaceless EGL, llvmpipe).
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dlfcn.h>
#include <stdint.h>
typedef void* EGLDisplay; typedef void* EGLConfig; typedef void* EGLContext; typedef int EGLint; typedef unsigned EGLenum; typedef unsigned EGLBoolean;
typedef unsigned GLuint; typedef int GLint; typedef unsigned GLenum; typedef char GLchar; typedef int GLsizei;
#define EGL_PLATFORM_SURFACELESS_MESA 0x31DD
#define EGL_OPENGL_API 0x30A2
#define EGL_CONTEXT_MAJOR_VERSION 0x3098
#define EGL_CONTEXT_MINOR_VERSION 0x30FB
#define EGL_CONTEXT_OPENGL_PROFILE_MASK 0x30FD
#define EGL_NONE 0x3038
#define EGL_RENDERABLE_TYPE 0x3040
#define EGL_OPENGL_BIT 0x0008
#define EGL_SURFACE_TYPE 0x3033
#define GL_VERTEX_SHADER 0x8B31
#define GL_FRAGMENT_SHADER 0x8B30
#define GL_COMPILE_STATUS 0x8B81
#define GL_LINK_STATUS 0x8B82
static void* (*gpa)(const char*);
static char* rd(const char* p){FILE*f=fopen(p,"rb");if(!f)return 0;fseek(f,0,2);long n=ftell(f);fseek(f,0,0);char*b=malloc(n+1);fread(b,1,n,f);b[n]=0;fclose(f);return b;}
int main(int argc,char**argv){
  void*h=dlopen("libEGL.so.1",RTLD_NOW); if(!h){printf("no egl\n");return 1;}
  gpa=dlsym(h,"eglGetProcAddress");
  EGLDisplay (*getPD)(EGLenum,void*,const intptr_t*)=gpa("eglGetPlatformDisplay");
  EGLBoolean (*init)(EGLDisplay,EGLint*,EGLint*)=dlsym(h,"eglInitialize");
  EGLBoolean (*choose)(EGLDisplay,const EGLint*,EGLConfig*,EGLint,EGLint*)=dlsym(h,"eglChooseConfig");
  EGLBoolean (*bind)(EGLenum)=dlsym(h,"eglBindAPI");
  EGLContext (*cc)(EGLDisplay,EGLConfig,EGLContext,const EGLint*)=dlsym(h,"eglCreateContext");
  EGLBoolean (*mc)(EGLDisplay,void*,void*,EGLContext)=dlsym(h,"eglMakeCurrent");
  EGLDisplay d=getPD(EGL_PLATFORM_SURFACELESS_MESA,0,0); EGLint ma,mi; if(!init(d,&ma,&mi)){printf("init fail\n");return 1;}
  EGLint ca[]={EGL_RENDERABLE_TYPE,EGL_OPENGL_BIT,EGL_SURFACE_TYPE,0,EGL_NONE}; EGLConfig cfg; EGLint n=0; choose(d,ca,&cfg,1,&n);
  bind(EGL_OPENGL_API);
  EGLint xa[]={EGL_CONTEXT_MAJOR_VERSION,4,EGL_CONTEXT_MINOR_VERSION,3,EGL_CONTEXT_OPENGL_PROFILE_MASK,1,EGL_NONE};
  EGLContext c=cc(d,n?cfg:0,0,xa); if(!c){printf("ctx fail\n");return 1;}
  mc(d,0,0,c);
  GLuint (*CS)(GLenum)=gpa("glCreateShader"); void(*SS)(GLuint,GLsizei,const GLchar**,const GLint*)=gpa("glShaderSource");
  void(*Comp)(GLuint)=gpa("glCompileShader"); void(*GSi)(GLuint,GLenum,GLint*)=gpa("glGetShaderiv"); void(*GSL)(GLuint,GLsizei,GLsizei*,GLchar*)=gpa("glGetShaderInfoLog");
  int bad=0,ok=0;
  for(int i=1;i<argc;i++){char*s=rd(argv[i]); if(!s)continue; GLenum ty=strstr(argv[i],"_vs")?GL_VERTEX_SHADER:GL_FRAGMENT_SHADER;
    GLuint sh=CS(ty); const char*src=s; SS(sh,1,&src,0); Comp(sh); GLint st=0; GSi(sh,GL_COMPILE_STATUS,&st);
    if(!st){char log[2048];GSL(sh,2048,0,log); if(bad<8) printf("%s:\n%s\n",argv[i],log); bad++;} else ok++; free(s);}
  printf("ok %d bad %d\n",ok,bad); return 0;}
