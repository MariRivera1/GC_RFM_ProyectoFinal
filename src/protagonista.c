#include <GL/glut.h>
#include <math.h>
#include "protagonista.h"

//variables externas de animacion
extern float balanceoPaso3P;

//funciones externas del rostro 3D
extern void dibujarRostroVillanoEspejo(void);
extern void establecerExpresionVillanoEspejo(int exp);

//propiedades de la iluminacion
static void matP(float ar, float ag, float ab, float dr, float dg, float db, float sr, float sg, float sb, float br){
    GLfloat a[]={ar, ag, ab, 1.0f}, d[]={dr, dg, db, 1.0f}, s[]={sr, sg, sb, 1.0f}, sh[]={br};
    glMaterialfv(GL_FRONT, GL_AMBIENT, a);
    glMaterialfv(GL_FRONT, GL_DIFFUSE, d);
    glMaterialfv(GL_FRONT, GL_SPECULAR, s);
    glMaterialfv(GL_FRONT, GL_SHININESS, sh);
}

//dibuja un prisma rectangular
static void cajaP(float x, float y, float z, float w, float h, float d){
    glPushMatrix();
    glTranslatef(x, y, z);
    glScalef(w, h, d);
    glutSolidCube(1.0f);
    glPopMatrix();
}

//esfera escalada
static void esfP(float x, float y, float z, float sx, float sy, float sz, float r){
    glPushMatrix();
    glTranslatef(x, y, z);
    glScalef(sx, sy, sz);
    glutSolidSphere(r, 14, 14);
    glPopMatrix();
}

//interpola el giro del personaje por el camino angular mas corto
float girarHaciaAngulo(float actual, float objetivo, float velocidad){
    float diff=objetivo-actual;
    while(diff>180.0f) diff-=360.0f;
    while(diff<-180.0f) diff+=360.0f;
    if(fabsf(diff)<=velocidad) return objetivo;
    return actual + (diff>0.0f ? velocidad : -velocidad);
}

//construye y anima el modelo articulado mediante pilas matriciales
void cuerpoProtagonista3P(float x, float y, float z, float rotY){
    float angP=balanceoPaso3P*32.0f, angB=-balanceoPaso3P*26.0f, rebY=fabsf(balanceoPaso3P)*0.03f;

    glPushMatrix();
    glTranslatef(x, y+rebY, z);
    glRotatef(rotY, 0.0f, 1.0f, 0.0f);

    //pierna izq
    matP(0.06f, 0.05f, 0.07f, 0.14f, 0.12f, 0.16f, 0.10f, 0.08f, 0.12f, 12.0f);
    glPushMatrix();
    glTranslatef(-0.13f, 0.72f, 0.0f);
    glRotatef(angP, 1.0f, 0.0f, 0.0f);
    cajaP(0.0f, -0.36f, 0.0f, 0.22f, 0.72f, 0.24f);
    matP(0.45f, 0.05f, 0.09f, 0.80f, 0.08f, 0.14f, 0.20f, 0.05f, 0.08f, 16.0f);
    cajaP(-0.115f, -0.36f, 0.0f, 0.02f, 0.66f, 0.10f);
    glPopMatrix();

    //pierna der
    matP(0.06f, 0.05f, 0.07f, 0.14f, 0.12f, 0.16f, 0.10f, 0.08f, 0.12f, 12.0f);
    glPushMatrix();
    glTranslatef(0.13f, 0.72f, 0.0f);
    glRotatef(-angP, 1.0f, 0.0f, 0.0f);
    cajaP(0.0f, -0.36f, 0.0f, 0.22f, 0.72f, 0.24f);
    matP(0.45f, 0.05f, 0.09f, 0.80f, 0.08f, 0.14f, 0.20f, 0.05f, 0.08f, 16.0f);
    cajaP(0.115f, -0.36f, 0.0f, 0.02f, 0.66f, 0.10f);
    glPopMatrix();

    //torso
    matP(0.45f, 0.05f, 0.09f, 0.80f, 0.08f, 0.14f, 0.20f, 0.05f, 0.08f, 16.0f);
    cajaP(0.0f, 0.76f, 0.0f, 0.50f, 0.10f, 0.26f);

    matP(0.06f, 0.05f, 0.07f, 0.14f, 0.12f, 0.16f, 0.12f, 0.10f, 0.14f, 14.0f);
    cajaP(0.0f, 1.06f, 0.0f, 0.50f, 0.52f, 0.26f);

    matP(0.45f, 0.05f, 0.09f, 0.80f, 0.08f, 0.14f, 0.20f, 0.05f, 0.08f, 16.0f);
    cajaP(0.0f, 1.18f, 0.0f, 0.51f, 0.07f, 0.27f);

    //brazo izq
    glPushMatrix();
    glTranslatef(-0.39f, 1.29f, 0.0f);
    glRotatef(angB, 1.0f, 0.0f, 0.0f);
    matP(0.06f, 0.05f, 0.07f, 0.14f, 0.12f, 0.16f, 0.12f, 0.10f, 0.14f, 14.0f);
    cajaP(0.0f, -0.25f, 0.0f, 0.22f, 0.50f, 0.24f);
    matP(0.45f, 0.05f, 0.09f, 0.80f, 0.08f, 0.14f, 0.20f, 0.05f, 0.08f, 16.0f);
    cajaP(0.0f, -0.17f, 0.0f, 0.23f, 0.08f, 0.25f);
    matP(0.42f, 0.28f, 0.24f, 0.76f, 0.56f, 0.48f, 0.08f, 0.06f, 0.06f, 10.0f);
    cajaP(0.0f, -0.55f, 0.0f, 0.20f, 0.12f, 0.22f);
    glPopMatrix();

    //brazo der
    glPushMatrix();
    glTranslatef(0.39f, 1.29f, 0.0f);
    glRotatef(-angB, 1.0f, 0.0f, 0.0f);
    matP(0.06f, 0.05f, 0.07f, 0.14f, 0.12f, 0.16f, 0.12f, 0.10f, 0.14f, 14.0f);
    cajaP(0.0f, -0.25f, 0.0f, 0.22f, 0.50f, 0.24f);
    matP(0.45f, 0.05f, 0.09f, 0.80f, 0.08f, 0.14f, 0.20f, 0.05f, 0.08f, 16.0f);
    cajaP(0.0f, -0.17f, 0.0f, 0.23f, 0.08f, 0.25f);
    matP(0.42f, 0.28f, 0.24f, 0.76f, 0.56f, 0.48f, 0.08f, 0.06f, 0.06f, 10.0f);
    cajaP(0.0f, -0.55f, 0.0f, 0.20f, 0.12f, 0.22f);
    glPopMatrix();

    //cuello que une torso y cabeza sin hueco
    matP(0.42f, 0.28f, 0.24f, 0.76f, 0.56f, 0.48f, 0.08f, 0.06f, 0.06f, 10.0f);
    cajaP(0.0f, 1.34f, 0.0f, 0.12f, 0.12f, 0.12f);

    //cabeza redondeada y cabello pegado sin traspasarse
    glPushMatrix();
    glTranslatef(0.0f, 1.48f, 0.0f);

    matP(0.42f, 0.28f, 0.24f, 0.76f, 0.56f, 0.48f, 0.08f, 0.06f, 0.06f, 10.0f);
    esfP(0.0f, 0.0f, 0.0f, 1.0f, 1.04f, 0.96f, 0.115f);

    //rostro neutro del avatar
    establecerExpresionVillanoEspejo(0);
    glPushMatrix();
    glTranslatef(0.0f, 0.0f, 0.112f);
    glScalef(0.22f, 0.22f, 0.22f);
    dibujarRostroVillanoEspejo();
    glPopMatrix();

    //cabello vino oscuro con forma suave y caida trasera
    matP(0.28f, 0.04f, 0.08f, 0.54f, 0.06f, 0.12f, 0.18f, 0.05f, 0.09f, 18.0f);
    esfP(0.0f, 0.035f, -0.015f, 1.08f, 1.06f, 1.06f, 0.122f);
    esfP(0.0f, -0.07f, -0.095f, 1.02f, 1.48f, 0.68f, 0.115f);
    esfP(-0.105f, -0.02f, -0.015f, 0.55f, 1.25f, 0.95f, 0.065f);
    esfP( 0.105f, -0.02f, -0.015f, 0.55f, 1.25f, 0.95f, 0.065f);
    esfP(-0.062f, 0.085f, 0.098f, 0.90f, 0.58f, 0.48f, 0.048f);
    esfP( 0.062f, 0.085f, 0.098f, 0.90f, 0.58f, 0.48f, 0.048f);
    glPopMatrix();

    glPopMatrix();
}