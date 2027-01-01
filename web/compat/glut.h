#pragma once
// Browser adapter for the small GLUT/GLU subset used by this application.
// GL4ES supplies the existing desktop OpenGL drawing API.
#include <GL/gl.h>

constexpr unsigned GLUT_DOUBLE=2, GLUT_RGB=0, GLUT_DEPTH=16;
constexpr int GLUT_ELAPSED_TIME=700;
constexpr int GLUT_KEY_LEFT=100, GLUT_KEY_UP=101, GLUT_KEY_RIGHT=102, GLUT_KEY_DOWN=103;
#define GLUT_BITMAP_HELVETICA_12 nullptr

void glutInit(int*,char**);
void glutInitDisplayMode(unsigned);
void glutInitWindowSize(int,int);
int glutCreateWindow(const char*);
void glutDisplayFunc(void (*)());
void glutReshapeFunc(void (*)(int,int));
void glutKeyboardFunc(void (*)(unsigned char,int,int));
void glutSpecialFunc(void (*)(int,int,int));
void glutTimerFunc(unsigned,void (*)(int),int);
void glutMainLoop();
void glutPostRedisplay();
void glutSwapBuffers();
int glutGet(int);
void glutBitmapCharacter(void*,int);
void glutSolidSphere(double,int,int);
void glutSolidTorus(double,double,int,int);

void webRasterPos2f(float,float);
#undef glRasterPos2f
#define glRasterPos2f webRasterPos2f
void gluPerspective(double,double,double,double);
void gluLookAt(double,double,double,double,double,double,double,double,double);
void gluOrtho2D(double,double,double,double);
int gluBuild2DMipmaps(GLenum,GLint,GLsizei,GLsizei,GLenum,GLenum,const void*);
