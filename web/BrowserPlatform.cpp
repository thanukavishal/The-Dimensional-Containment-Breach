#include "WebPlatform.h"
#include <emscripten.h>
#include <emscripten/html5.h>
#include <gl4esinit.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

// Browser chrome pauses the actual simulation scheduler, including flood time.
extern "C" EMSCRIPTEN_KEEPALIVE void webPause(int paused) {
    if (paused) emscripten_pause_main_loop();
    else emscripten_resume_main_loop();
}

namespace {
constexpr double PI=3.141592653589793;
int width=950,height=700;
double started=0,timerDue=-1;
void (*displayCallback)()=nullptr;
void (*reshapeCallback)(int,int)=nullptr;
void (*keyboardCallback)(unsigned char,int,int)=nullptr;
void (*specialCallback)(int,int,int)=nullptr;
void (*timerCallback)(int)=nullptr;
int timerValue=0;
float textX=0,textY=0;
bool textVisible=true;

EM_JS(void,clearText,(),{
    const canvas=document.getElementById('text-overlay');
    if(canvas.width!==Module.canvas.width || canvas.height!==Module.canvas.height) {
        canvas.width=Module.canvas.width; canvas.height=Module.canvas.height;
    }
    canvas.getContext('2d').clearRect(0,0,canvas.width,canvas.height);
});
EM_JS(void,drawCharacter,(int character,float x,float y),{
    const canvas=document.getElementById('text-overlay');
    const context=canvas.getContext('2d');
    // Keep browser HUD text legible independently of the emulated GL color state.
    context.font='12px monospace'; context.fillStyle='#e0e6bf';
    context.fillText(String.fromCharCode(character),x,canvas.height-y);
});
EM_JS(void,showReady,(),{
    document.getElementById('status').textContent='Ready — click the scene to use the keyboard';
    Module.canvas.focus();
});

EM_BOOL keyDown(int,const EmscriptenKeyboardEvent* event,void*) {
    int special=0;
    if(!std::strcmp(event->key,"ArrowLeft")) special=GLUT_KEY_LEFT;
    if(!std::strcmp(event->key,"ArrowRight")) special=GLUT_KEY_RIGHT;
    if(!std::strcmp(event->key,"ArrowUp")) special=GLUT_KEY_UP;
    if(!std::strcmp(event->key,"ArrowDown")) special=GLUT_KEY_DOWN;
    if(special) {
        if(specialCallback) specialCallback(special,0,0);
        return EM_TRUE;
    }
    unsigned char key=0;
    if(event->key[0] && !event->key[1]) key=static_cast<unsigned char>(event->key[0]);
    else if(!std::strcmp(event->key,"Enter")) key=13;
    else if(!std::strcmp(event->key,"Backspace")) key=8;
    else if(!std::strcmp(event->key,"Escape")) key=27;
    if(key && !event->ctrlKey && !event->altKey && !event->metaKey) {
        if(keyboardCallback) keyboardCallback(key,0,0);
        return EM_TRUE;
    }
    return EM_FALSE;
}

void frame() {
    int w,h;
    emscripten_get_canvas_element_size("#canvas",&w,&h);
    if(w!=width || h!=height) {
        width=w; height=h;
        if(reshapeCallback) reshapeCallback(w,h);
    }
    if(timerCallback && emscripten_get_now()>=timerDue) {
        auto callback=timerCallback;
        int value=timerValue;
        timerCallback=nullptr;
        callback(value);
    }
    clearText();
    if(displayCallback) displayCallback();
}
}

void glutInit(int*,char**) { started=emscripten_get_now(); }
void glutInitDisplayMode(unsigned) {}
void glutInitWindowSize(int w,int h) {width=w;height=h;}
int glutCreateWindow(const char*) {
    emscripten_set_canvas_element_size("#canvas",width,height);
    EmscriptenWebGLContextAttributes attributes;
    emscripten_webgl_init_context_attributes(&attributes);
    attributes.alpha=EM_FALSE;
    attributes.depth=EM_TRUE;
    attributes.antialias=EM_TRUE;
    attributes.majorVersion=1;
    auto context=emscripten_webgl_create_context("#canvas",&attributes);
    if(context<=0 || emscripten_webgl_make_context_current(context)!=EMSCRIPTEN_RESULT_SUCCESS) {
        std::fprintf(stderr,"Could not create a WebGL context. Enable hardware acceleration and reload.\n");
        std::abort();
    }
    setenv("LIBGL_ES","2",1);
    initialize_gl4es();
    emscripten_set_keydown_callback("#canvas",nullptr,EM_FALSE,keyDown);
    return 1;
}
void glutDisplayFunc(void (*callback)()) {displayCallback=callback;}
void glutReshapeFunc(void (*callback)(int,int)) {reshapeCallback=callback;}
void glutKeyboardFunc(void (*callback)(unsigned char,int,int)) {keyboardCallback=callback;}
void glutSpecialFunc(void (*callback)(int,int,int)) {specialCallback=callback;}
void glutTimerFunc(unsigned delay,void (*callback)(int),int value) {
    timerDue=emscripten_get_now()+delay;timerCallback=callback;timerValue=value;
}
void glutMainLoop() {
    if(reshapeCallback) reshapeCallback(width,height);
    showReady();
    emscripten_set_main_loop(frame,0,0);
}
void glutPostRedisplay() {}
void glutSwapBuffers() {glFlush();}
int glutGet(int name) {return name==GLUT_ELAPSED_TIME?int(emscripten_get_now()-started):0;}
void webRasterPos2f(float x,float y) {
    GLfloat model[16],projection[16];
    GLint viewport[4];
    glGetFloatv(GL_MODELVIEW_MATRIX,model);
    glGetFloatv(GL_PROJECTION_MATRIX,projection);
    glGetIntegerv(GL_VIEWPORT,viewport);
    GLfloat eye[4],clip[4];
    for(int row=0;row<4;++row) eye[row]=model[row]*x+model[4+row]*y+model[12+row];
    for(int row=0;row<4;++row) {
        clip[row]=0;
        for(int column=0;column<4;++column) clip[row]+=projection[column*4+row]*eye[column];
    }
    textVisible=clip[3]>0 && std::fabs(clip[0])<=clip[3] && std::fabs(clip[1])<=clip[3]
        && std::fabs(clip[2])<=clip[3];
    if(textVisible) {
        textX=viewport[0]+(clip[0]/clip[3]+1)*viewport[2]*0.5f;
        textY=viewport[1]+(clip[1]/clip[3]+1)*viewport[3]*0.5f;
    }
}
void glutBitmapCharacter(void*,int character) {
    if(textVisible) drawCharacter(character,textX,textY);
    textX+=7.2f;
}

void gluPerspective(double fov,double aspect,double nearPlane,double farPlane) {
    double top=nearPlane*std::tan(fov*PI/360);
    glFrustum(-top*aspect,top*aspect,-top,top,nearPlane,farPlane);
}
void gluOrtho2D(double left,double right,double bottom,double top) {glOrtho(left,right,bottom,top,-1,1);}
void gluLookAt(double ex,double ey,double ez,double cx,double cy,double cz,double ux,double uy,double uz) {
    double fx=cx-ex,fy=cy-ey,fz=cz-ez;
    double length=std::sqrt(fx*fx+fy*fy+fz*fz);fx/=length;fy/=length;fz/=length;
    double sx=fy*uz-fz*uy,sy=fz*ux-fx*uz,sz=fx*uy-fy*ux;
    length=std::sqrt(sx*sx+sy*sy+sz*sz);sx/=length;sy/=length;sz/=length;
    ux=sy*fz-sz*fy;uy=sz*fx-sx*fz;uz=sx*fy-sy*fx;
    GLfloat matrix[]={float(sx),float(ux),float(-fx),0,float(sy),float(uy),float(-fy),0,
        float(sz),float(uz),float(-fz),0,0,0,0,1};
    glMultMatrixf(matrix);glTranslatef(float(-ex),float(-ey),float(-ez));
}
int gluBuild2DMipmaps(GLenum target,GLint internal,GLsizei w,GLsizei h,GLenum format,GLenum type,const void* pixels) {
    glTexImage2D(target,0,internal,w,h,0,format,type,pixels);
    glGenerateMipmap(target);
    return 0;
}

GLuint webLoadTexture(const char* filename) {
    int w=0,h=0;
    auto* image=reinterpret_cast<unsigned char*>(emscripten_get_preloaded_image_data(filename,&w,&h));
    if(!image || w<=0 || h<=0) {
        std::fprintf(stderr,"Texture failed to load: %s\n",filename);
        std::free(image);
        return 0;
    }
    // WebGL 1 requires power-of-two images for repeating, mipmapped textures.
    int tw=1,th=1;
    while(tw<w && tw<2048) tw*=2;
    while(th<h && th<2048) th*=2;
    std::vector<unsigned char> pixels(tw*th*4);
    for(int y=0;y<th;++y) for(int x=0;x<tw;++x) {
        int source=((h-1-y*h/th)*w+x*w/tw)*4;
        std::memcpy(&pixels[(y*tw+x)*4],image+source,4);
    }
    std::free(image);
    GLuint texture=0;glGenTextures(1,&texture);glBindTexture(GL_TEXTURE_2D,texture);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,tw,th,0,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
    glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_REPEAT);
    return texture;
}

void glutSolidSphere(double radius,int slices,int stacks) {
    for(int row=0;row<stacks;++row) {
        glBegin(GL_QUAD_STRIP);
        for(int slice=0;slice<=slices;++slice) for(int edge=0;edge<2;++edge) {
            double latitude=-PI/2+(row+edge)*PI/stacks,longitude=slice*2*PI/slices;
            float x=float(std::cos(latitude)*std::cos(longitude)),y=float(std::sin(latitude)),z=float(std::cos(latitude)*std::sin(longitude));
            glNormal3f(x,y,z);glVertex3f(float(radius*x),float(radius*y),float(radius*z));
        }
        glEnd();
    }
}
void glutSolidTorus(double tube,double ring,int sides,int rings) {
    for(int row=0;row<rings;++row) {
        glBegin(GL_QUAD_STRIP);
        for(int side=0;side<=sides;++side) for(int edge=0;edge<2;++edge) {
            double a=(row+edge)*2*PI/rings,b=side*2*PI/sides;
            float nx=float(std::cos(a)*std::cos(b)),ny=float(std::sin(a)*std::cos(b)),nz=float(std::sin(b));
            glNormal3f(nx,ny,nz);
            glVertex3f(float((ring+tube*std::cos(b))*std::cos(a)),float((ring+tube*std::cos(b))*std::sin(a)),float(tube*std::sin(b)));
        }
        glEnd();
    }
}
