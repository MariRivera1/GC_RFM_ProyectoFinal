#include <GL/glut.h>
#include <math.h>
#include <stdlib.h>
#include <stdio.h>

#define PI 3.14159265f
#define MAX_COLA 5
#define MAX_PILA 10
#define MAX_USOS_DARKHOLD 3

typedef struct{
    char mensajes[MAX_COLA][100];
    int frente, final, total;
}ColaAvisos;

typedef struct{
    int datos[MAX_PILA];
    int tope;
}PilaPasos;

typedef struct{
    int cargas[MAX_USOS_DARKHOLD];
    int tope;
}PilaDarkhold;

//Camara y tamano de la sala
static float camX=0.0f, camY=1.45f, camZ=3.2f;
static float giroY=0.0f, giroX=0.0f;
static float tamSala=6.4f;
static int viendoEspejo=0, anchoVentana=1024, altoVentana=640;
static int zonaActual=1;
static int mousePresionado=0, prevMouseX=0, prevMouseY=0;

//Estado del Darkhold, espejo y pistas
static int tieneDarkhold=0;
static int rostroVisibleEspejo=0;
static int pistaEspejoDada=0;

//Estructuras de datos
static ColaAvisos colaAvisos={{""}, 0, -1, 0};
static PilaPasos pilaZonas={{0}, -1};
static PilaDarkhold pilaDarkhold={{0}, -1};

//Matriz del pasillo y cuarto oscuro (0=piso libre, 1=muro)
static int matrizOscura[6][5]={
    {1, 1, 0, 1, 1},
    {1, 0, 0, 0, 1},
    {1, 0, 0, 0, 1},
    {1, 1, 0, 1, 1},
    {1, 1, 0, 1, 1},
    {1, 1, 0, 1, 1}
};

//Luz principal
static const GLfloat light_position[]={2.2f, 2.5f, 3.2f, 1.0f}; // posicion X, Y, Z
static const GLfloat light_ambient[]={0.35f, 0.33f, 0.32f, 1.0f}; // sombras suaves
static const GLfloat light_diffuse[]={0.65f, 0.62f, 0.58f, 1.0f}; // luz directa atenuada
static const GLfloat light_specular[]={0.15f, 0.15f, 0.15f, 1.0f}; // reflejo

//Materiales del rostro y lampara
static const GLfloat mat_piel_ambient[]={0.76f, 0.58f, 0.48f, 1.0f};
static const GLfloat mat_piel_diffuse[]={0.84f, 0.64f, 0.54f, 1.0f};
static const GLfloat mat_piel_specular[]={0.10f, 0.09f, 0.08f, 1.0f};
static const GLfloat mat_piel_shininess[]={10.0f};

const GLfloat mat_foco_ambient[]={0.85f, 0.75f, 0.52f, 1.0f};
const GLfloat mat_foco_diffuse[]={1.00f, 0.92f, 0.65f, 1.0f};
const GLfloat mat_foco_specular[]={0.40f, 0.35f, 0.25f, 1.0f};
const GLfloat mat_foco_shininess[]={28.0f};

extern void dibujarRostroVillanoEspejo(void);

static void encolarAviso(const char *texto){
    if(colaAvisos.total<MAX_COLA){
        colaAvisos.final=(colaAvisos.final+1)%MAX_COLA;
        int i=0;
        while(texto[i]!='\0' && i<99){ colaAvisos.mensajes[colaAvisos.final][i]=texto[i]; i++; }
        colaAvisos.mensajes[colaAvisos.final][i]='\0';
        colaAvisos.total++;
    }
}

static void desencolarAviso(void){
    if(colaAvisos.total>0){
        colaAvisos.frente=(colaAvisos.frente+1)%MAX_COLA;
        colaAvisos.total--;
    }
}

static void apilarZona(int zona){
    if(pilaZonas.tope<MAX_PILA-1){
        pilaZonas.tope++;
        pilaZonas.datos[pilaZonas.tope]=zona;
    }
}

static void cargarDarkhold(void){
    pilaDarkhold.tope=-1;
    for(int i=0; i<MAX_USOS_DARKHOLD; i++){
        pilaDarkhold.tope++;
        pilaDarkhold.cargas[pilaDarkhold.tope]=1;
    }
}

//luz ambient, diffuse, specular y shininess del material
static void material(float ar, float ag, float ab, float dr, float dg, float db, float sr, float sg, float sb, float brillo){
    GLfloat ambient[]={ar, ag, ab, 1.0f};
    GLfloat diffuse[]={dr, dg, db, 1.0f};
    GLfloat specular[]={sr, sg, sb, 1.0f};
    GLfloat shininess[]={brillo};
    glMaterialfv(GL_FRONT, GL_AMBIENT, ambient);
    glMaterialfv(GL_FRONT, GL_DIFFUSE, diffuse);
    glMaterialfv(GL_FRONT, GL_SPECULAR, specular);
    glMaterialfv(GL_FRONT, GL_SHININESS, shininess);
}

//mueble
static void caja(float x, float y, float z, float ancho, float alto, float prof){
    glPushMatrix(); 
    glTranslatef(x, y, z); 
    glScalef(ancho, alto, prof); 
    glutSolidCube(1.0f); 
    glPopMatrix();
}

//para dibujar figuras curvas como cilindros o conos --Apoyo en la ia
static void cilindro(float x, float y, float z, float radio, float alto, int lados){
    GLUquadric *q=gluNewQuadric();
    glPushMatrix();
        glTranslatef(x, y-alto*0.5f, z); 
        glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
        gluCylinder(q, radio, radio, alto, lados, 1);
        gluDisk(q, 0.0f, radio, lados, 1);
        glTranslatef(0.0f, 0.0f, alto); 
        gluDisk(q, 0.0f, radio, lados, 1);
    glPopMatrix();
    gluDeleteQuadric(q);
}

//forma conica de lampara -- apoyo de la ia
static void cono(float x, float y, float z, float rAbajo, float rArriba, float alto, int lados){
    GLUquadric *q=gluNewQuadric();
    glPushMatrix();
        glTranslatef(x, y-alto*0.5f, z); 
        glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
        gluCylinder(q, rAbajo, rArriba, alto, lados, 1);
    glPopMatrix();
    gluDeleteQuadric(q);
}

//texto en la pantalla
static void textodibujar(float x, float y, const char *texto){
    glRasterPos2f(x, y);
    for(const char *letra=texto; *letra!='\0'; letra++){ 
        glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, *letra); 
    }
}

//el Darkhold en la mesita
static void darkhold(float x, float y, float z, float ancho, float alto, float prof, float rotY){
    glPushMatrix();
        glTranslatef(x, y, z); 
        glRotatef(rotY, 0.0f, 1.0f, 0.0f);

        //Pasta del libro
        material(0.14f, 0.04f, 0.07f, 0.26f, 0.07f, 0.12f, 0.18f, 0.06f, 0.08f, 16.0f);
        caja(0.0f, 0.0f, 0.0f, ancho, alto, prof);
        material(0.22f, 0.05f, 0.09f, 0.40f, 0.09f, 0.16f, 0.20f, 0.08f, 0.10f, 18.0f);
        caja(-ancho*0.44f, 0.0f, prof*0.12f, ancho*0.14f, alto*1.01f, prof*0.85f);

        //Esquinas rojas y ojo con la pupila
        glDisable(GL_LIGHTING); glLineWidth(2.0f); glColor3f(0.95f, 0.14f, 0.22f);
        float margenX=ancho*0.34f, margenZ=prof*0.34f, yTapa=alto*0.5f+0.008f;
        glBegin(GL_LINES);
            glVertex3f(-margenX, yTapa, -margenZ+0.07f); 
            glVertex3f(-margenX, yTapa, -margenZ);
            glVertex3f(-margenX, yTapa, -margenZ); 
            glVertex3f(-margenX+0.07f, yTapa, -margenZ);
            glVertex3f(margenX-0.07f, yTapa, -margenZ); 
            glVertex3f(margenX, yTapa, -margenZ);
            glVertex3f(margenX, yTapa, -margenZ); 
            glVertex3f(margenX, yTapa, -margenZ+0.07f);
            glVertex3f(-margenX, yTapa, margenZ-0.07f); 
            glVertex3f(-margenX, yTapa, margenZ);
            glVertex3f(-margenX, yTapa, margenZ); 
            glVertex3f(-margenX+0.07f, yTapa, margenZ);
            glVertex3f(margenX-0.07f, yTapa, margenZ); 
            glVertex3f(margenX, yTapa, margenZ);
            glVertex3f(margenX, yTapa, margenZ); 
            glVertex3f(margenX, yTapa, margenZ-0.07f);
        glEnd();
        glColor3f(0.96f, 0.12f, 0.20f);
        glPushMatrix(); 
        glTranslatef(0.02f, yTapa+0.004f, 0.0f); 
        glScalef(ancho*0.24f, 0.015f, prof*0.13f); 
        glutSolidSphere(1.0f, 16, 12); glPopMatrix();
        glColor3f(0.08f, 0.02f, 0.04f);
        glPushMatrix(); 
        glTranslatef(0.02f, yTapa+0.010f, 0.0f); 
        glScalef(ancho*0.045f, 0.018f, prof*0.11f); 
        glutSolidSphere(1.0f, 12, 12); glPopMatrix();
        glEnable(GL_LIGHTING);
    glPopMatrix();
}

//lampara colgante con foco en el techo
static void lamparatecho(float x, float yTecho, float z){
    material(0.14f, 0.12f, 0.18f, 0.24f, 0.20f, 0.30f, 0.15f, 0.15f, 0.15f, 16.0f);
    cilindro(x, yTecho-0.03f, z, 0.14f, 0.06f, 16);
    material(0.10f, 0.10f, 0.12f, 0.18f, 0.18f, 0.22f, 0.10f, 0.10f, 0.10f, 10.0f);
    cilindro(x, yTecho-0.28f, z, 0.018f, 0.48f, 8);
    material(0.32f, 0.26f, 0.20f, 0.58f, 0.48f, 0.38f, 0.18f, 0.15f, 0.12f, 18.0f);
    cono(x, yTecho-0.56f, z, 0.36f, 0.12f, 0.24f, 20);

    glMaterialfv(GL_FRONT, GL_AMBIENT, mat_foco_ambient);
    glMaterialfv(GL_FRONT, GL_DIFFUSE, mat_foco_diffuse);
    glMaterialfv(GL_FRONT, GL_SPECULAR, mat_foco_specular);
    glMaterialfv(GL_FRONT, GL_SHININESS, mat_foco_shininess);
    glPushMatrix(); 
    glTranslatef(x, yTecho-0.68f, z); 
    glutSolidSphere(0.085f, 14, 14); 
    glPopMatrix();
}

//piso blanco simulando los mosaicos
static void mosaicoPiso(float limite){
    int cuadros=16;
    float tam=(limite*2.0f)/(float)cuadros, inicio=-limite;
    for(int fila=0; fila<cuadros; fila++){
        for(int col=0; col<cuadros; col++){
            float cx=inicio+(fila+0.5f)*tam, cz=inicio+(col+0.5f)*tam;
            if((fila+col)%2==0) material(0.36f, 0.35f, 0.38f, 0.68f, 0.67f, 0.70f, 0.08f, 0.08f, 0.10f, 12.0f);
            else material(0.30f, 0.29f, 0.33f, 0.58f, 0.57f, 0.62f, 0.06f, 0.06f, 0.08f, 10.0f);
            caja(cx, -0.025f, cz, tam-0.025f, 0.05f, tam-0.025f);
        }
    }
}

//Dibuja el piso del pasillo y cuarto oscuro usando la matriz
static void pisoCuartoOscuro(void){
    float tamBloque=1.8f;
    for(int fila=0; fila<6; fila++){
        for(int col=0; col<5; col++){
            float x=(col-2)*tamBloque;
            float z=(fila-5)*tamBloque;
            material(0.14f, 0.12f, 0.18f, 0.24f, 0.20f, 0.30f, 0.05f, 0.05f, 0.06f, 8.0f);
            caja(x, -0.025f, z, tamBloque-0.02f, 0.05f, tamBloque-0.02f);
        }
    }
}

//cortina cerrada
static void cortina(float xMuro, float zCentro){
    material(0.18f, 0.16f, 0.22f, 0.32f, 0.29f, 0.38f, 0.20f, 0.18f, 0.24f, 18.0f);
    caja(xMuro+0.12f, 2.92f, zCentro, 0.07f, 0.05f, 2.65f);
    material(0.42f, 0.39f, 0.48f, 0.74f, 0.70f, 0.80f, 0.08f, 0.08f, 0.10f, 10.0f);
    caja(xMuro+0.13f, 1.72f, zCentro, 0.06f, 2.40f, 2.35f);
    material(0.46f, 0.43f, 0.40f, 0.80f, 0.76f, 0.70f, 0.08f, 0.08f, 0.08f, 10.0f);
    caja(xMuro+0.165f, 2.74f, zCentro, 0.03f, 0.26f, 2.38f);
}

//cuadro clavee --Nota: agregar una pista aca
static void cuadro(float x, float y, float z, float rotY){
    glPushMatrix();
        glTranslatef(x, y, z); 
        glRotatef(rotY, 0.0f, 1.0f, 0.0f);
        material(0.22f, 0.18f, 0.16f, 0.40f, 0.33f, 0.28f, 0.10f, 0.08f, 0.08f, 10.0f); 
        caja(0.0f, 0.0f, 0.0f, 0.90f, 1.10f, 0.05f);
        material(0.42f, 0.40f, 0.38f, 0.76f, 0.73f, 0.68f, 0.05f, 0.05f, 0.05f, 8.0f); 
        caja(0.0f, 0.0f, 0.03f, 0.74f, 0.92f, 0.02f);
        material(0.24f, 0.36f, 0.28f, 0.44f, 0.62f, 0.48f, 0.05f, 0.05f, 0.05f, 8.0f); 
        caja(0.0f, -0.02f, 0.045f, 0.26f, 0.36f, 0.015f);
    glPopMatrix();
}

//captus en maceta
static void planta(float x, float z){
    material(0.36f, 0.26f, 0.20f, 0.64f, 0.46f, 0.34f, 0.10f, 0.08f, 0.06f, 10.0f); 
    cilindro(x, 0.24f, z, 0.30f, 0.48f, 16);
    material(0.16f, 0.34f, 0.22f, 0.30f, 0.56f, 0.38f, 0.08f, 0.12f, 0.08f, 10.0f);
    glPushMatrix(); 
    glTranslatef(x, 0.80f, z); 
    glRotatef(22.0f, 0.0f, 0.0f, 1.0f); 
    glScalef(0.13f, 0.38f, 0.06f); 
    glutSolidSphere(1.0f, 12, 12); 
    glPopMatrix();
    glPushMatrix(); 
    glTranslatef(x+0.13f, 0.90f, z+0.04f); 
    glRotatef(-20.0f, 0.0f, 0.0f, 1.0f); 
    glScalef(0.14f, 0.42f, 0.06f); 
    glutSolidSphere(1.0f, 12, 12); 
    glPopMatrix();
}

//marco en el espejo
static void espejo(float cx, float cy, float cz){
    material(0.24f, 0.18f, 0.18f, 0.44f, 0.34f, 0.32f, 0.15f, 0.12f, 0.12f, 16.0f);
    caja(cx, cy+0.88f, cz, 1.56f, 0.14f, 0.14f); 
    caja(cx, cy-0.88f, cz, 1.56f, 0.14f, 0.14f);
    caja(cx-0.72f, cy, cz, 0.14f, 1.76f, 0.14f);
    caja(cx+0.72f, cy, cz, 0.14f, 1.76f, 0.14f);
    material(0.20f, 0.24f, 0.32f, 0.38f, 0.44f, 0.56f, 0.25f, 0.28f, 0.35f, 24.0f);
    caja(cx, cy, cz-0.02f, 1.32f, 1.64f, 0.04f);
}

//Rostro que aparece en el espejo de la sala al tomar el Darkhold
static void rostroEnEspejo(float cx, float cy, float cz){
    if(!rostroVisibleEspejo) return;
    glPushMatrix();
        glTranslatef(cx, cy, cz+0.04f);
        dibujarRostroVillanoEspejo();
    glPopMatrix();
}

//flamita de vela
static void flama(float x, float y, float z){
    glDisable(GL_LIGHTING); 
    if(rostroVisibleEspejo) glColor3f(0.95f, 0.10f, 0.16f);
    else glColor3f(1.0f, 0.78f, 0.22f);
    glPushMatrix(); 
    glTranslatef(x, y, z); 
    glScalef(0.65f, 1.45f, 0.65f); 
    glutSolidSphere(0.032f, 10, 10); 
    glPopMatrix();
    glEnable(GL_LIGHTING);
}

//resplandor sutil detras del rostro en el espejo
static void altarTenebroso(float cx, float cy, float cz){
    if(!rostroVisibleEspejo) return;
    glDisable(GL_LIGHTING); glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); glDepthMask(GL_FALSE);
    glBegin(GL_TRIANGLE_FAN);
        glColor4f(0.45f, 0.02f, 0.06f, 0.35f);
        glVertex3f(cx, cy, cz+0.01f);
        glColor4f(0.10f, 0.01f, 0.02f, 0.0f);
        for(int i=0; i<=28; i++){
            float ang=(2.0f*PI*(float)i)/28.0f;
            glVertex3f(cx+cosf(ang)*0.55f, cy+sinf(ang)*0.68f, cz+0.01f);
        }
    glEnd();
    glDepthMask(GL_TRUE); glDisable(GL_BLEND); glEnable(GL_LIGHTING);
}

//Dibuja el pasillo y cuarto oscuro (piso, muros de matrizOscura y espejo al fondo)
static void cuartoOscuro(void){
    float tamBloque=1.8f;
    for(int fila=0; fila<6; fila++){
        for(int col=0; col<5; col++){
            float x=(col-2)*tamBloque;
            float z=(fila-5)*tamBloque;

            //Piso oscuro y techo
            material(0.14f, 0.12f, 0.18f, 0.24f, 0.20f, 0.30f, 0.05f, 0.05f, 0.06f, 8.0f);
            caja(x, -0.025f, z, tamBloque-0.02f, 0.05f, tamBloque-0.02f);
            caja(x, 3.225f, z, tamBloque, 0.05f, tamBloque);

            //Si hay un 1 en la matriz, levanta un muro
            if(matrizOscura[fila][col]==1){
                material(0.18f, 0.15f, 0.22f, 0.30f, 0.26f, 0.36f, 0.04f, 0.04f, 0.06f, 8.0f);
                caja(x, 1.60f, z, tamBloque, 3.20f, tamBloque);
            }
        }
    }
    //Reutilizando el espejo y las velas al fondo del cuarto oscuro
    flama(-0.48f, 1.25f, -8.35f);
    flama(0.48f, 1.25f, -8.35f);
    espejo(0.0f, 1.95f, -8.85f);
}

//cadena
static void cadena(float x1, float y1, float x2, float y2, float z){
    int eslabones=11;
    float dx=x2-x1, dy=y2-y1, ang=atan2f(dy, dx)*(180.0f/PI);
    material(0.09f, 0.08f, 0.11f, 0.18f, 0.16f, 0.22f, 0.35f, 0.32f, 0.40f, 28.0f);
    for(int i=0; i<=eslabones; i++){
        float avance=(float)i/(float)eslabones;
        glPushMatrix(); 
        glTranslatef(x1+dx*avance, y1+dy*avance, z+0.02f); 
        glRotatef(ang, 0.0f, 0.0f, 1.0f); 
        glScalef(0.18f, 0.085f, 0.055f); 
        glutSolidCube(1.0f); 
        glPopMatrix();
    }
}

//cadenas y cerradura en la puerta prohibida
static void cerradura(float xPuerta, float yPuerta, float zPuerta){
    cadena(xPuerta-0.68f, yPuerta+1.02f, xPuerta+0.68f, yPuerta-1.02f, zPuerta+0.05f);
    cadena(xPuerta+0.68f, yPuerta+1.02f, xPuerta-0.68f, yPuerta-1.02f, zPuerta+0.05f);

    material(0.10f, 0.06f, 0.08f, 0.20f, 0.10f, 0.14f, 0.25f, 0.12f, 0.16f, 24.0f);
    caja(xPuerta, yPuerta, zPuerta+0.09f, 0.42f, 0.48f, 0.08f);

    material(0.16f, 0.14f, 0.18f, 0.28f, 0.25f, 0.32f, 0.35f, 0.30f, 0.40f, 28.0f);
    caja(xPuerta-0.17f, yPuerta+0.20f, zPuerta+0.135f, 0.045f, 0.045f, 0.025f);
    caja(xPuerta+0.17f, yPuerta+0.20f, zPuerta+0.135f, 0.045f, 0.045f, 0.025f);
    caja(xPuerta-0.17f, yPuerta-0.20f, zPuerta+0.135f, 0.045f, 0.045f, 0.025f);
    caja(xPuerta+0.17f, yPuerta-0.20f, zPuerta+0.135f, 0.045f, 0.045f, 0.025f);

    glDisable(GL_LIGHTING);
    glColor3f(0.95f, 0.08f, 0.14f);
    glPushMatrix(); 
    glTranslatef(xPuerta, yPuerta+0.03f, zPuerta+0.145f); 
    glutSolidSphere(0.085f, 16, 16); 
    glPopMatrix();
    glColor3f(0.12f, 0.02f, 0.04f);
    caja(xPuerta, yPuerta-0.08f, zPuerta+0.145f, 0.045f, 0.13f, 0.025f);
    glEnable(GL_LIGHTING);
}

//puerta trasera al siguiente cuarto
static void puertaSigui(float x, float y, float z){
    glPushMatrix();
        glTranslatef(x, y, z); glRotatef(180.0f, 0.0f, 1.0f, 0.0f);
        material(0.20f, 0.16f, 0.15f, 0.38f, 0.30f, 0.26f, 0.10f, 0.08f, 0.08f, 10.0f); caja(0.0f, 0.05f, -0.02f, 1.72f, 2.58f, 0.12f);
        material(0.28f, 0.23f, 0.20f, 0.50f, 0.42f, 0.36f, 0.10f, 0.08f, 0.08f, 10.0f); caja(0.0f, 0.0f, 0.0f, 1.50f, 2.42f, 0.10f);
        material(0.24f, 0.19f, 0.17f, 0.42f, 0.35f, 0.30f, 0.10f, 0.08f, 0.08f, 10.0f);
        caja(0.0f, 0.56f, 0.06f, 0.96f, 0.86f, 0.03f); caja(0.0f, -0.56f, 0.06f, 0.96f, 0.86f, 0.03f);
        material(0.52f, 0.38f, 0.12f, 0.84f, 0.62f, 0.20f, 0.20f, 0.20f, 0.12f, 16.0f); caja(0.56f, 0.22f, 0.115f, 0.10f, 0.06f, 0.02f);
        material(0.45f, 0.36f, 0.20f, 0.75f, 0.60f, 0.32f, 0.30f, 0.25f, 0.15f, 22.0f);
        glPushMatrix(); glTranslatef(0.56f, -0.15f, 0.105f); glutSolidSphere(0.075f, 14, 14); glPopMatrix();
    glPopMatrix();
}

//Armando toda la sala de dia
static void sala(void){
    float yTecho=3.40f;
    mosaicoPiso(tamSala);
    material(0.32f, 0.26f, 0.42f, 0.54f, 0.46f, 0.70f, 0.06f, 0.06f, 0.08f, 8.0f);
    caja(0.0f, yTecho+0.05f, 0.0f, tamSala*2.0f, 0.10f, tamSala*2.0f);
    lamparatecho(0.0f, yTecho, 0.0f);

    //Paredes
    material(0.42f, 0.39f, 0.36f, 0.72f, 0.68f, 0.63f, 0.05f, 0.05f, 0.05f, 8.0f);
    caja(0.0f, 1.70f, -tamSala, tamSala*2.0f, 3.40f, 0.20f); 
    caja(-tamSala, 1.70f, 0.0f, 0.20f, 3.40f, tamSala*2.0f);
    caja(tamSala, 1.70f, 0.0f, 0.20f, 3.40f, tamSala*2.0f); 
    caja(0.0f, 1.70f, tamSala, tamSala*2.0f, 3.40f, 0.20f);
    material(0.18f, 0.16f, 0.20f, 0.32f, 0.29f, 0.36f, 0.06f, 0.06f, 0.08f, 8.0f);
    caja(0.0f, 0.10f, -tamSala+0.12f, tamSala*2.0f, 0.20f, 0.08f); 
    caja(0.0f, 3.25f, -tamSala+0.12f, tamSala*2.0f, 0.22f, 0.10f);
    caja(0.0f, 0.10f, tamSala-0.12f, tamSala*2.0f, 0.20f, 0.08f); 
    caja(0.0f, 3.25f, tamSala-0.12f, tamSala*2.0f, 0.22f, 0.10f);

    //Cortina y sofa cafe con almohadas
    cortina(-tamSala, -3.5f);
    float xSofa=-5.45f, zSofa=1.9f;

    material(0.24f, 0.20f, 0.18f, 0.44f, 0.38f, 0.35f, 0.06f, 0.06f, 0.06f, 8.0f);
    caja(xSofa, 0.42f, zSofa, 1.25f, 0.50f, 2.35f); 
    caja(xSofa-0.46f, 0.85f, zSofa, 0.32f, 0.85f, 2.35f);
    caja(xSofa, 0.62f, zSofa-1.08f, 1.25f, 0.55f, 0.22f); 
    caja(xSofa, 0.62f, zSofa+1.08f, 1.25f, 0.55f, 0.22f);
    material(0.28f, 0.24f, 0.23f, 0.50f, 0.44f, 0.42f, 0.06f, 0.06f, 0.06f, 8.0f);
    caja(xSofa-0.16f, 0.80f, zSofa-0.58f, 0.18f, 0.38f, 0.40f); 
    caja(xSofa-0.16f, 0.80f, zSofa+0.58f, 0.18f, 0.38f, 0.40f);

    //mesita y el Darkhold
    material(0.22f, 0.14f, 0.09f, 0.40f, 0.26f, 0.17f, 0.08f, 0.06f, 0.05f, 10.0f);
    caja(-1.4f, 0.34f, -1.0f, 1.15f, 0.10f, 1.75f);
    caja(-1.82f, 0.17f, -1.72f, 0.10f, 0.34f, 0.10f); 
    caja(-0.98f, 0.17f, -1.72f, 0.10f, 0.34f, 0.10f);
    caja(-1.82f, 0.17f, -0.28f, 0.10f, 0.34f, 0.10f); 
    caja(-0.98f, 0.17f, -0.28f, 0.10f, 0.34f, 0.10f);
    if(!tieneDarkhold) darkhold(-1.4f, 0.43f, -1.0f, 0.36f, 0.08f, 0.46f, -12.0f);

    //lampara del sofa
    material(0.16f, 0.14f, 0.16f, 0.28f, 0.25f, 0.28f, 0.08f, 0.08f, 0.08f, 10.0f);
    cilindro(-5.5f, 0.04f, -4.9f, 0.26f, 0.08f, 16); cilindro(-5.5f, 0.80f, -4.9f, 0.045f, 1.50f, 12);
    material(0.55f, 0.45f, 0.36f, 0.84f, 0.70f, 0.56f, 0.12f, 0.12f, 0.10f, 12.0f);
    cono(-5.5f, 1.65f, -4.9f, 0.42f, 0.22f, 0.48f, 18);

    //velas con flama, florero y espejo
    float xConsola=-0.2f, zConsola=-tamSala+0.55f;
    material(0.20f, 0.15f, 0.12f, 0.38f, 0.28f, 0.22f, 0.08f, 0.06f, 0.06f, 10.0f); 
    caja(xConsola, 0.45f, zConsola, 2.20f, 0.90f, 0.75f);
    material(0.58f, 0.52f, 0.46f, 0.88f, 0.80f, 0.70f, 0.12f, 0.12f, 0.10f, 10.0f);
    cilindro(xConsola-0.72f, 1.02f, zConsola, 0.06f, 0.24f, 12); 
    cilindro(xConsola-0.56f, 1.08f, zConsola, 0.06f, 0.36f, 12); 
    cilindro(xConsola-0.42f, 0.99f, zConsola, 0.05f, 0.18f, 12);
    flama(xConsola-0.72f, 1.18f, zConsola); 
    flama(xConsola-0.56f, 1.30f, zConsola); 
    flama(xConsola-0.42f, 1.12f, zConsola);
    material(0.20f, 0.30f, 0.25f, 0.36f, 0.54f, 0.45f, 0.12f, 0.15f, 0.14f, 12.0f); 
    cilindro(xConsola+0.72f, 1.04f, zConsola, 0.13f, 0.28f, 14);
    altarTenebroso(xConsola, 1.95f, -tamSala+0.16f);
    espejo(xConsola, 1.95f, -tamSala+0.16f);
    rostroEnEspejo(xConsola, 1.95f, -tamSala+0.16f);

    //puerta prohibida con cadenas
    float xPuerta=3.6f, yPuerta=1.25f, zPuerta=-tamSala+0.14f;
    material(0.18f, 0.15f, 0.15f, 0.34f, 0.28f, 0.28f, 0.08f, 0.06f, 0.06f, 10.0f); 
    caja(xPuerta, yPuerta+0.05f, zPuerta-0.02f, 1.65f, 2.55f, 0.12f);
    material(0.26f, 0.21f, 0.21f, 0.48f, 0.40f, 0.40f, 0.08f, 0.06f, 0.06f, 10.0f); 
    caja(xPuerta, yPuerta, zPuerta, 1.45f, 2.40f, 0.10f);
    cerradura(xPuerta, yPuerta, zPuerta);

    //Puerta trasera y decoracion
    puertaSigui(0.0f, 1.25f, tamSala-0.14f);
    cuadro(-2.5f, 2.05f, tamSala-0.13f, 180.0f);
    planta(2.6f, tamSala-0.55f); 
    planta(tamSala-0.55f, 1.8f);
}

//escena y texto
static void display(void){
    if(zonaActual==1) glClearColor(0.56f, 0.52f, 0.62f, 1.0f); //dia en la sala
    else glClearColor(0.06f, 0.05f, 0.11f, 1.0f); //noche en pasillo y cuarto oscuro
    glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
    glMatrixMode(GL_MODELVIEW); 
    glLoadIdentity();

    float angY=giroY*(PI/180.0f), angX=giroX*(PI/180.0f), dirX=-sinf(angY), dirZ=-cosf(angY);
    if(viendoEspejo){
        gluLookAt(-0.2f, 1.95f, -tamSala+2.35f, -0.2f, 1.95f, -tamSala+0.16f, 0.0f, 1.0f, 0.0f); 
    } 
    else{
        gluLookAt(camX, camY, camZ, camX+dirX*cosf(angX), camY+sinf(angX), camZ+dirZ*cosf(angX), 0.0f, 1.0f, 0.0f);
    }

    glLightfv(GL_LIGHT0, GL_POSITION, light_position);
    if(zonaActual==1){
        glClearColor(0.56f, 0.52f, 0.62f, 1.0f); // dia en la sala
        glLightfv(GL_LIGHT0, GL_AMBIENT, light_ambient);
        glLightfv(GL_LIGHT0, GL_DIFFUSE, light_diffuse);
        glLightfv(GL_LIGHT0, GL_POSITION, light_position);
        sala();
    }else{
        GLfloat nocheAmb[]={0.16f, 0.15f, 0.24f, 1.0f};
        GLfloat nocheDif[]={0.38f, 0.34f, 0.50f, 1.0f};
        GLfloat luzLinterna[]={camX, camY+1.1f, camZ, 1.0f};
        glClearColor(0.06f, 0.05f, 0.11f, 1.0f); // noche visible en pasillo y cuarto oscuro
        glLightfv(GL_LIGHT0, GL_AMBIENT, nocheAmb);
        glLightfv(GL_LIGHT0, GL_DIFFUSE, nocheDif);
        glLightfv(GL_LIGHT0, GL_POSITION, luzLinterna);
        cuartoOscuro();
    }

    glMatrixMode(GL_PROJECTION); 
    glPushMatrix();
    glLoadIdentity();
        glOrtho(0, anchoVentana, 0, altoVentana, -1, 1);
        glMatrixMode(GL_MODELVIEW); 
        glLoadIdentity();
        glDisable(GL_LIGHTING); 
        glDisable(GL_DEPTH_TEST);

        if(colaAvisos.total>0){
            glColor3f(0.95f, 0.78f, 0.22f);
            textodibujar(24.0f, (float)altoVentana-34.0f, colaAvisos.mensajes[colaAvisos.frente]);
        }
        glColor3f(0.82f, 0.80f, 0.88f);
        textodibujar(20.0f, 20.0f, "WASD:Caminar Flechas: Mover | [F]: Tomar libro | [P]: Cambiar cuarto | [Espacio]: Siguiente aviso | [V]: Espejo");
        if(tieneDarkhold){
            char hudCargas[64];
            snprintf(hudCargas, sizeof(hudCargas), "Cargas Darkhold (Pila): %d / %d", pilaDarkhold.tope+1, MAX_USOS_DARKHOLD);
            glColor3f(0.95f, 0.45f, 0.55f);
            textodibujar(20.0f, 44.0f, hudCargas);
        }
        
        glEnable(GL_DEPTH_TEST); 
        glEnable(GL_LIGHTING);
        glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
    glutSwapBuffers();
}

//Ajustar la vista al cambiar tam de ventana
static void reshapeGL(int ancho, int alto){
    if(alto==0) alto=1;
    anchoVentana=ancho; 
    altoVentana=alto;
    glViewport(0, 0, ancho, alto);
    glMatrixMode(GL_PROJECTION); 
    glLoadIdentity();
    gluPerspective(58.0, (double)ancho/(double)alto, 0.1, 40.0);
    glMatrixMode(GL_MODELVIEW);
}

//Verifica si una posicion (x, z) choca con un muro 1 en matrizOscura
static int hayMuroOscuro(float x, float z){
    float tamBloque=1.8f;
    int col=(int)((x+tamBloque*0.5f)/tamBloque)+2;
    int fila=(int)((z+tamBloque*0.5f)/tamBloque)+5;
    if(fila<0 || fila>=6 || col<0 || col>=5) return 1;
    return (matrizOscura[fila][col]==1);
}

//teclado
static void keyboard(unsigned char tecla, int x, int y){
    (void)x; (void)y;
    float angY=giroY*(PI/180.0f), dirX=-sinf(angY), dirZ=-cosf(angY), ladoX=cosf(angY), ladoZ=-sinf(angY), vel=0.16f;
    float nuevaX=camX, nuevaZ=camZ;

    switch(tecla){
        case 'w': case 'W': nuevaX+=dirX*vel; nuevaZ+=dirZ*vel; break;
        case 's': case 'S': nuevaX-=dirX*vel; nuevaZ-=dirZ*vel; break;
        case 'd': case 'D': nuevaX+=ladoX*vel; nuevaZ+=ladoZ*vel; break;
        case 'a': case 'A': nuevaX-=ladoX*vel; nuevaZ-=ladoZ*vel; break;
        case 'q': case 'Q': giroY+=3.5f; break;
        case 'e': case 'E': giroY-=3.5f; break;
        case 'v': case 'V': viendoEspejo=!viendoEspejo; break;
        case 'z': case 'Z': giroX+=2.5f; if(giroX>60.0f) giroX=60.0f; break;
        case 'x': case 'X': giroX-=2.5f; if(giroX<-60.0f) giroX=-60.0f; break;
        case ' ': desencolarAviso(); break;
        case 'f': case 'F': {
            float dxLibro=camX-(-1.4f), dzLibro=camZ-(-1.0f);
            if(zonaActual==1 && !tieneDarkhold && sqrtf(dxLibro*dxLibro+dzLibro*dzLibro)<=2.4f){
                tieneDarkhold=1; rostroVisibleEspejo=1; cargarDarkhold();
                encolarAviso("Tomaste el Darkhold (3 usos). Un rostro aparecio en el espejo.");
            }else if(!tieneDarkhold){
                encolarAviso("Acercate a la mesita del centro para tomar el Darkhold [F].");
            }
            break;
        }
        case 'p': case 'P':
            if(zonaActual==1){
                zonaActual=2; apilarZona(2);
                camX=0.0f; camZ=-0.3f; giroY=0.0f;
                encolarAviso("Entraste al pasillo tenebroso hacia el cuarto oscuro.");
            }else{
                zonaActual=1; apilarZona(1);
                camX=0.0f; camZ=3.2f; giroY=0.0f;
                encolarAviso("Regresaste a la sala principal.");
            }
            break;
        case 27: exit(0); break;
    }

    if(zonaActual==1){
        if(nuevaX<-tamSala+0.5f) nuevaX=-tamSala+0.5f;
        if(nuevaX>tamSala-0.5f) nuevaX=tamSala-0.5f;
        if(nuevaZ<-tamSala+0.5f) nuevaZ=-tamSala+0.5f;
        if(nuevaZ>tamSala-0.5f) nuevaZ=tamSala-0.5f;
        camX=nuevaX; camZ=nuevaZ;
    }else{
        if(!hayMuroOscuro(nuevaX, nuevaZ)){
            camX=nuevaX; camZ=nuevaZ;
        }
    }

    if(zonaActual==1 && tieneDarkhold && !pistaEspejoDada){
        float dxEsp=camX-(-0.2f), dzEsp=camZ-(-tamSala+0.16f);
        if(sqrtf(dxEsp*dxEsp+dzEsp*dzEsp)<=2.5f){
            pistaEspejoDada=1;
            encolarAviso("Pista 1: Cruzaste el umbral buscando respuestas y el libro te ato aqui.");
        }
    }
    glutPostRedisplay();
}

//Controles con flechas 
static void specialKeys(int key, int x, int y){
    (void)x; (void)y;
    //Flecha der
    if(key==GLUT_KEY_RIGHT)
        giroY-=5.0f;
    //Flecha izq
    else if(key==GLUT_KEY_LEFT)
        giroY+=5.0f;
    //Flecha arriba
    else if(key==GLUT_KEY_UP)
        giroX+=5.0f;
    //Flecha abajo
    else if(key==GLUT_KEY_DOWN)
        giroX-=5.0f;

    if(giroX>60.0f) giroX=60.0f;
    if(giroX<-60.0f) giroX=-60.0f;
    glutPostRedisplay();
}

//de rostro a aca jeje 
static void mouse(int boton, int estado, int x, int y){
    if(boton==GLUT_LEFT_BUTTON){
        if(estado==GLUT_DOWN){
            mousePresionado=1;
            prevMouseX=x;
            prevMouseY=y;
        }else{
            mousePresionado=0;
        }
    }
}

static void mouseMov(int x, int y){
    if(mousePresionado){
        giroY-=(float)(x-prevMouseX)*0.45f;
        giroX-=(float)(y-prevMouseY)*0.45f;
        if(giroX>60.0f) giroX=60.0f;
        if(giroX<-60.0f) giroX=-60.0f;
        prevMouseX=x;
        prevMouseY=y;
        glutPostRedisplay();
    }
}

int main(int argc, char **argv){
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE|GLUT_RGB|GLUT_DEPTH);
    glutInitWindowSize(anchoVentana, altoVentana);
    glutCreateWindow("Umbral de Cenizas");

    glEnable(GL_DEPTH_TEST); glEnable(GL_NORMALIZE); glShadeModel(GL_SMOOTH);
    glClearColor(0.56f, 0.52f, 0.62f, 1.0f);
    glEnable(GL_LIGHTING); glEnable(GL_LIGHT0);
    glLightfv(GL_LIGHT0, GL_AMBIENT, light_ambient);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, light_diffuse);
    glLightfv(GL_LIGHT0, GL_SPECULAR, light_specular);
    glutDisplayFunc(display);
    glutReshapeFunc(reshapeGL);
    glutKeyboardFunc(keyboard); 
    glutSpecialFunc(specialKeys);
    glutMouseFunc(mouse);
    glutMotionFunc(mouseMov);
    apilarZona(1);
    encolarAviso("Puerta principal PROHIBIDA. Explora la sala.");

    glutMainLoop();
    return 0;
}