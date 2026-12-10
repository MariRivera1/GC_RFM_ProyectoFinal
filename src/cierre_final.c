#include <GL/glut.h>
#include <math.h>
#include <stdio.h>
#include "cierre_final.h"

int libros=3;
int flamas=0;
int llaveSalida=0;
int PuertaSalida=0;
int estadoFin=0;

//grafo de puntos clave entre sala, cuarto oscuro y salida
static float nodosX[5]={0.0f, -2.85f, 0.0f, 0.0f, 0.0f};
static float nodosZ[5]={3.2f, -6.05f, 12.4f, -4.2f, 14.4f};

extern void encolarAviso(const char *texto);
extern void abrirDialogo(const char *titulo, const char *t1, const char *t2, int modoRetrato);
extern int vidaJugador;
//// Aplica color base, luz ambiental y emision a un material
static void matFin(float r, float g, float b, float em){
    GLfloat a[]={r*0.35f, g*0.35f, b*0.35f, 1.0f};
    GLfloat d[]={r, g, b, 1.0f};
    GLfloat e[]={r*em, g*em, b*em, 1.0f};
    glMaterialfv(GL_FRONT, GL_AMBIENT, a);
    glMaterialfv(GL_FRONT, GL_DIFFUSE, d);
    glMaterialfv(GL_FRONT, GL_EMISSION, e);
}

//reinicia los valores iniciales del cierre de partida
void initCierre(void){
    libros=3;
    flamas=0;
    llaveSalida=0;
    PuertaSalida=0;
    estadoFin=0;
}

void restarLibro(const char *av){
    if(estadoFin!=0) return;
    if(libros>0) libros--;
    if(libros<=0){
        estadoFin=2;
        abrirDialogo("SIN LIBROS", "Se acabaron tus 3 mini libros.", "La oscuridad cerro el umbral sobre ti.", 1);
        encolarAviso("Derrota: sin mini libros.");
    }else if(av) encolarAviso(av);
}

//contador de flamas
void actualizarFlamas(int n){
    flamas=n;
    if(flamas>4) flamas=4;
}

void darLlaveSalida(float *cx, float *cz){
    llaveSalida=1;
    PuertaSalida=1;
    *cx=0.0f;
    *cz=11.0f;
    abrirDialogo("LLAVE OBTENIDA", "Tienes la llaveSalida y se abrio la PuertaSalida.", "Corre hacia la salida: ambos entes te persiguen.", 2);
    encolarAviso("Llave obtenida! PuertaSalida abierta.");
}

void dibujarPuertaSalida(float x, float z){
    glPushMatrix();
    glTranslatef(x, 0.0f, z);

    //marco iluminado de la salida
    matFin(PuertaSalida ? 0.95f : 0.45f, PuertaSalida ? 0.72f : 0.15f, PuertaSalida ? 0.20f : 0.20f, PuertaSalida ? 0.50f : 0.12f);
    glPushMatrix(); glTranslatef(-1.15f, 1.35f, 0.0f); glScalef(0.22f, 2.70f, 0.35f); glutSolidCube(1.0f); glPopMatrix();
    glPushMatrix(); glTranslatef( 1.15f, 1.35f, 0.0f); glScalef(0.22f, 2.70f, 0.35f); glutSolidCube(1.0f); glPopMatrix();
    glPushMatrix(); glTranslatef( 0.0f,  2.75f, 0.0f); glScalef(2.52f, 0.22f, 0.35f); glutSolidCube(1.0f); glPopMatrix();

    //hoja de puerta abierta o cerrada
    matFin(0.22f, 0.07f, 0.10f, 0.10f);
    glPushMatrix();
    if(PuertaSalida){ glTranslatef(-0.95f, 1.30f, -0.75f); glRotatef(75.0f, 0.0f, 1.0f, 0.0f); }
    else glTranslatef(0.0f, 1.30f, 0.0f);
    glScalef(1.95f, 2.50f, 0.14f);
    glutSolidCube(1.0f);
    glPopMatrix();

    //llave brillante cuando ya se obtuvo
    if(llaveSalida){
        matFin(1.0f, 0.82f, 0.25f, 0.80f);
        glPushMatrix(); glTranslatef(0.0f, 1.65f, -1.4f); glScalef(0.18f, 0.18f, 0.45f); glutSolidCube(1.0f); glPopMatrix();
        glPushMatrix(); glTranslatef(0.0f, 1.65f, -1.65f); glutSolidSphere(0.16f, 12, 12); glPopMatrix();
    }

    GLfloat cero[]={0.0f, 0.0f, 0.0f, 1.0f};
    glMaterialfv(GL_FRONT, GL_EMISSION, cero);
    glPopMatrix();
}

void moverEntePersecucion(float *ex, float *ez, float tx, float tz, float vel, int aturdido){
    if(estadoFin!=0 || aturdido) return;
    float gx=tx, gz=tz;

    //si ya esta abierta la salida, busca el nodo del grafo mas cercano al destino
    if(PuertaSalida){
        int idx=0; float best=1e9f;
        for(int i=0; i<5; i++){
            float d=(nodosX[i]-tx)*(nodosX[i]-tx)+(nodosZ[i]-tz)*(nodosZ[i]-tz);
            if(d<best){ best=d; idx=i; }
        }
        float dEnte=(nodosX[idx]-(*ex))*(nodosX[idx]-(*ex))+(nodosZ[idx]-(*ez))*(nodosZ[idx]-(*ez));
        if(dEnte>0.6f){ gx=nodosX[idx]; gz=nodosZ[idx]; }
    }

    float dx=gx-(*ex), dz=gz-(*ez), dist=sqrtf(dx*dx+dz*dz);
    if(dist>0.15f){ *ex+=(dx/dist)*vel; *ez+=(dz/dist)*vel; }
}

void quitarVidaFinal(int dmg, const char *av){
    if(estadoFin!=0) return;
    vidaJugador-=dmg;
    if(vidaJugador<=0){
        vidaJugador=0;
        estadoFin=2;
        abrirDialogo("HAS MUERTO", "Los entes agotaron tu vida.", "Pulsa [ESC] para salir.", 1);
        encolarAviso("Moriste: vida en 0.");
    }else if(av) encolarAviso(av);
}

static void txt2D(float x, float y, const char *s){
    glRasterPos2f(x, y);
    for(int i=0; s[i]!='\0'; i++) glutBitmapCharacter(GLUT_BITMAP_9_BY_15, s[i]);
}

//dibuja el panel superior derecho del HUD de cierre
void hudCierre(int w, int h, int usosDh, int maxDh){
    glMatrixMode(GL_PROJECTION); glPushMatrix(); glLoadIdentity(); gluOrtho2D(0, w, 0, h);
    glMatrixMode(GL_MODELVIEW); glPushMatrix(); glLoadIdentity();
    glDisable(GL_LIGHTING); glDisable(GL_DEPTH_TEST);
//calcula posicion y dibuja fondo
    float px=w-250.0f, py=h-88.0f;
    glColor4f(0.08f, 0.06f, 0.10f, 0.78f);
    glBegin(GL_QUADS);
    glVertex2f(px, py); glVertex2f(w-14.0f, py); glVertex2f(w-14.0f, h-14.0f); glVertex2f(px, h-14.0f);
    glEnd();

    //3 mini libros
    for(int i=0; i<3; i++){
        float lx=px+12.0f+i*24.0f, ly=h-38.0f;
        glColor3f(i<libros ? 0.85f : 0.25f, i<libros ? 0.16f : 0.22f, i<libros ? 0.22f : 0.26f);
        glBegin(GL_QUADS);
        glVertex2f(lx, ly); glVertex2f(lx+16.0f, ly); glVertex2f(lx+16.0f, ly+20.0f); glVertex2f(lx, ly+20.0f);
        glEnd();
    }

    //4 flamitas por velas en inventario
    for(int i=0; i<4; i++){
        float fx=px+105.0f+i*20.0f, fy=h-34.0f;
        glColor3f(i<flamas ? 1.0f : 0.25f, i<flamas ? 0.45f : 0.22f, i<flamas ? 0.08f : 0.25f);
        glBegin(GL_TRIANGLES);
        glVertex2f(fx, fy); glVertex2f(fx+12.0f, fy); glVertex2f(fx+6.0f, fy+16.0f);
        glEnd();
    }

    char buf[64];
    snprintf(buf, sizeof(buf), "DH %d/%d | %s", usosDh, maxDh, llaveSalida ? "LLAVE" : "NO LLAVE");
    glColor3f(llaveSalida ? 1.0f : 0.85f, llaveSalida ? 0.82f : 0.78f, llaveSalida ? 0.25f : 0.75f);
    txt2D(px+12.0f, h-62.0f, buf);

    glEnable(GL_DEPTH_TEST); glEnable(GL_LIGHTING);
    glPopMatrix(); glMatrixMode(GL_PROJECTION); glPopMatrix(); glMatrixMode(GL_MODELVIEW);
}
//dibuja la victoria
void finJuego2D(int w, int h){
    if(estadoFin==0) return;
    glMatrixMode(GL_PROJECTION); glPushMatrix(); glLoadIdentity(); gluOrtho2D(0, w, 0, h);
    glMatrixMode(GL_MODELVIEW); glPushMatrix(); glLoadIdentity();
    glDisable(GL_LIGHTING); glDisable(GL_DEPTH_TEST);

    //semitransparente
    glColor4f(0.05f, 0.04f, 0.07f, 0.85f);
    glBegin(GL_QUADS);
    glVertex2f(0, 0); glVertex2f(w, 0); glVertex2f(w, h); glVertex2f(0, h);
    glEnd();
//titulo de si gano o no
    glColor3f(estadoFin==1 ? 1.0f : 0.92f, estadoFin==1 ? 0.84f : 0.20f, estadoFin==1 ? 0.30f : 0.25f);
    txt2D(w*0.5f-120.0f, h*0.5f+16.0f, estadoFin==1 ? "SALISTE CON llaveSalida" : "MORISTE EN EL UMBRAL");
    glColor3f(0.90f, 0.90f, 0.92f);
    txt2D(w*0.5f-100.0f, h*0.5f-14.0f, "Pulsa [ESC] para salir.");

    glEnable(GL_DEPTH_TEST); 
    glEnable(GL_LIGHTING);
    glPopMatrix(); 
    glMatrixMode(GL_PROJECTION); 
    glPopMatrix(); 
    glMatrixMode(GL_MODELVIEW);
}