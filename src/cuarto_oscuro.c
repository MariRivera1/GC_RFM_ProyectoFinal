#include <GL/glut.h>
#include <math.h>
#include <stdio.h>
#include "cuarto_oscuro.h"
#include "protagonista.h"

#define PI 3.14159265f
#define OSC_FILAS 11
#define OSC_COLS 7
#define OSC_TAM_BLOQUE 1.8f

extern float camX, camZ, giroY, giroX;
extern int zonaActual;
extern int rostroVisibleEspejo;
extern int auraDarkholdActiva;
extern float AuraRoja;
extern float faseAuraEspejo;
extern float shakeTimer, shakeIntensidad;
extern int keypadAbierto;
extern int modoKeypad7003;
extern char codigoIngresado[8];
extern int velasEncendidas[4];
extern int totalVelas;
extern int velaActiva;
extern int simbolosVistos[4];
extern int totalSimbolos;
extern int enteOscActivo;
extern float enteOscX, enteOscZ, enteOscEmerg, enteOscFase, enteOscAturdido;
extern int espejoListo;
extern int altarLiberado;
extern int revelacionActiva;
extern int pasoRevelacion;
extern int aceptacionActiva;
extern int terceraPersonaActiva;
extern float rotCuerpo3P;
extern int ultimoResultadoPregunta;

extern void ActExpEspej(void);
extern void abrirDialogo(const char *titulo, const char *t1, const char *t2, int modoRetrato);
extern void encolarAviso(const char *texto);
extern void apilarZona(int zona);
extern void material(float ar, float ag, float ab, float dr, float dg, float db, float sr, float sg, float sb, float brillo);
extern void caja(float x, float y, float z, float ancho, float alto, float prof);
extern void cilindro(float x, float y, float z, float radio, float alto, int lados);
extern void dibujarRostroVillanoEspejo(void);
extern void establecerExpresionVillanoEspejo(int exp);

//mapa de distribucion del pasillo y el cuarto oscuro (1 = muro bloqueado, 0 = espacio dispponible)
static int matrizOscura[OSC_FILAS][OSC_COLS]={
    {1, 1, 1, 1, 1, 1, 1},
    {1, 0, 0, 0, 0, 0, 1},
    {1, 0, 0, 0, 0, 0, 1},
    {1, 0, 0, 0, 0, 0, 1},
    {1, 0, 0, 0, 0, 0, 1},
    {1, 0, 0, 0, 0, 0, 1},
    {1, 0, 0, 0, 0, 0, 1},
    {1, 1, 1, 0, 1, 1, 1},
    {1, 1, 1, 0, 1, 1, 1},
    {1, 1, 1, 0, 1, 1, 1},
    {1, 1, 1, 0, 1, 1, 1}
};

static const float velasPos[4][2]={ //coor velas
    {0.0f, 10.6f},
    {-3.2f, 5.4f},
    {3.2f, 5.4f},
    {0.0f, 0.4f}
};

static const float simbolosPos[4][2]={ //cor etiquetas
    {-3.6f, 2.2f},
    {3.6f, 2.2f},
    {-3.6f, -1.8f},
    {3.6f, -1.8f}
};
static const char *simbolosEtiqueta[4]={"7", "0", "0", "3"};

static const float espejoFinalX=0.0f; //pos del espejo final
static const float espejoFinalZ=-4.2f;

static void flamaOsc(float x, float y, float z){ //vela cambiando el color
    glDisable(GL_LIGHTING);
    if(rostroVisibleEspejo && auraDarkholdActiva) glColor3f(0.95f, 0.10f, 0.16f);
    else if(rostroVisibleEspejo) glColor3f(0.55f, 0.65f, 0.90f);
    else glColor3f(1.0f, 0.78f, 0.22f);
    glPushMatrix();
        glTranslatef(x, y, z);
        glScalef(0.65f, 1.45f, 0.65f);
        glutSolidSphere(0.032f, 10, 10);
    glPopMatrix();
    glEnable(GL_LIGHTING);
}

static void espejoOsc(float cx, float cy, float cz){ //rostro y aura dle espejo oscuro
    material(0.24f, 0.18f, 0.18f, 0.44f, 0.34f, 0.32f, 0.15f, 0.12f, 0.12f, 16.0f);
    caja(cx, cy+0.88f, cz, 1.56f, 0.14f, 0.14f);
    caja(cx, cy-0.88f, cz, 1.56f, 0.14f, 0.14f);
    caja(cx-0.72f, cy, cz, 0.14f, 1.76f, 0.14f);
    caja(cx+0.72f, cy, cz, 0.14f, 1.76f, 0.14f);
    material(0.20f, 0.24f, 0.32f, 0.38f, 0.44f, 0.56f, 0.25f, 0.28f, 0.35f, 24.0f);
    caja(cx, cy, cz-0.02f, 1.32f, 1.64f, 0.04f);

    if(rostroVisibleEspejo){
        ActExpEspej();
        glPushMatrix();
            glTranslatef(cx, cy, cz+0.04f);
            dibujarRostroVillanoEspejo();
        glPopMatrix();
    }

    if(auraDarkholdActiva || AuraRoja>0.0f || espejoListo){
        float pico=(AuraRoja>0.0f) ? (AuraRoja/4.5f) : 0.0f;
        if(pico>1.0f) pico=1.0f;
        float intensidad=0.72f + 0.28f*pico;
        float pulso=0.78f + 0.22f*sinf(faseAuraEspejo*7.0f);
        float zFrente=cz+0.06f;

        glDisable(GL_LIGHTING);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE);
        glDepthMask(GL_FALSE);
        glBegin(GL_TRIANGLE_FAN);
            glColor4f(1.0f, 0.10f, 0.16f, 0.78f*pulso*intensidad);
            glVertex3f(cx, cy, zFrente);
            glColor4f(0.85f, 0.04f, 0.10f, 0.42f*pulso*intensidad);
            for(int i=0; i<=32; i++){
                float ang=(2.0f*PI*(float)i)/32.0f;
                float rx=0.72f + 0.08f*sinf(ang*4.0f+faseAuraEspejo*3.0f);
                float ry=0.92f + 0.10f*cosf(ang*3.0f-faseAuraEspejo*2.5f);
                glVertex3f(cx+cosf(ang)*rx, cy+sinf(ang)*ry, zFrente);
            }
        glEnd();
        glDepthMask(GL_TRUE);
        glDisable(GL_BLEND);
        glEnable(GL_LIGHTING);
    }
}

void iniciarCuartoOscuro(void){ //conf la camara
    zonaActual=2;
    apilarZona(2);
    camX=0.0f;
    camZ=12.4f;
    giroY=0.0f;
    giroX=0.0f;
    espejoListo=0;
    velaActiva=-1;
    ultimoResultadoPregunta=0;
    enteOscActivo=0;
    enteOscX=0.0f;
    enteOscZ=9.2f;
    enteOscEmerg=0.0f;
    enteOscFase=0.0f;
    enteOscAturdido=0.0f;
    totalVelas=0;
    totalSimbolos=0;
    for(int i=0; i<4; i++){
        velasEncendidas[i]=0;
        simbolosVistos[i]=0;
    }
    abrirDialogo("CUARTO OSCURO",
                 "Las 4 velas estan apagadas. Acercate a una vela y pulsa [O].",
                 "Al encender las 4 velas, ve al espejo y pulsa [O] para desbloquear.", 0);
    encolarAviso("Cuarto oscuro: enciende las 4 velas con [O].");
}

void encenderVela(int idx){ //encender velas validas y mensajes
    if(idx<0 || idx>=4 || velasEncendidas[idx]) return;
    velasEncendidas[idx]=1;
    totalVelas++;

    if(!enteOscActivo){
        enteOscActivo=1;
        enteOscX=0.0f;
        enteOscZ=9.2f;
        enteOscEmerg=0.30f;
    }

    if(totalVelas==1){
        rostroVisibleEspejo=1;
        ActExpEspej();
        shakeTimer=0.45f;
        shakeIntensidad=0.035f;
        abrirDialogo("1.A VELA ENCENDIDA",
                     "Un rostro aparece en el espejo. El ente surge en la oscuridad.",
                     "Enciende las demas velas con [O].", 0);
        encolarAviso("1.a vela: aparece la cara en el espejo.");
    }else if(totalVelas<4){
        shakeTimer=0.45f;
        shakeIntensidad=0.04f;
        encolarAviso("Vela encendida: el ente avanza lento.");
    }else{
        rostroVisibleEspejo=1;
        auraDarkholdActiva=1;
        AuraRoja=4.5f;
        ActExpEspej();
        shakeTimer=0.60f;
        shakeIntensidad=0.05f;
        abrirDialogo("4/4 VELAS ENCENDIDAS",
                     "El aura roja rodea la cara en el espejo. Ve al espejo y pulsa [O].",
                     "Ingresa el codigo y luego pulsa [O] de nuevo para liberar el altar.", 0);
        encolarAviso("4/4 velas: aura + cara listas. Pulsa [O] en el espejo.");
    }
}

void avanzarRev(void){ //secuencia narrativa y activa la tercera persona al completar el ciclo
    pasoRevelacion++;

    if(pasoRevelacion==1){
        ActExpEspej();
        abrirDialogo("REVELACION (1/4)",
                     "¿Todavia no lo entiendes?",
                     "Pulsa [Enter] o [O] para continuar.", 1);
    }else if(pasoRevelacion==2){
        ActExpEspej();
        abrirDialogo("REVELACION (2/4)",
                     "Yo soy tu... la parte que intentaste silenciar.",
                     "Pulsa [Enter] o [O] para continuar.", 1);
    }else if(pasoRevelacion==3){
        ActExpEspej();
        abrirDialogo("REVELACION (3/4)",
                     "Fuiste tu quien cerro estas puertas y levanto estos muros.",
                     "Recuerdos en cadenas y miedos en muros. [Enter] o [O].", 1);
    }else if(pasoRevelacion==4){
        ActExpEspej();
        abrirDialogo("REVELACION (4/4)",
                     "La prision eres tu... y solo tu puedes liberarte.",
                     "Enfrentate a ti mismo... o permanece aqui para siempre.", 1);
    }else if(pasoRevelacion==5){
        revelacionActiva=0;
        aceptacionActiva=1;
        terceraPersonaActiva=1;
        rostroVisibleEspejo=1;
        establecerExpresionVillanoEspejo(0);
        abrirDialogo("ACEPTACION",
                     "Acepto lo que fui... y el peso de mi pasado.",
                     "Muevete con WASD o gira la camara para verte.", 1);
        encolarAviso("Aceptacion completada: tercera persona activa.");
    }else{
        revelacionActiva=0;
        pasoRevelacion=0;
    }
}

//convierte coordenadas (x, z) a indices de matrizOscura y devuelve 1 si hay muro o limite
int hayMuroOscuro(float x, float z){
    int col=(int)((x+OSC_TAM_BLOQUE*0.5f)/OSC_TAM_BLOQUE)+(OSC_COLS/2);
    int fila=(OSC_FILAS-1)-(int)(((z+3.6f)+OSC_TAM_BLOQUE*0.5f)/OSC_TAM_BLOQUE);
    if(fila<0 || fila>=OSC_FILAS || col<0 || col>=OSC_COLS) return 1;
    return (matrizOscura[fila][col]==1);
}
//Resuelve la interaccion cercana con el espejo final, los simbolos o las velas
void inteRoomOscuro(void){
    float dxEsp=camX-espejoFinalX;
    float dzEsp=camZ-espejoFinalZ;
    float distEsp=sqrtf(dxEsp*dxEsp+dzEsp*dzEsp);
//abrir keypad
    if(totalVelas>=4 && distEsp<=3.8f){
        if(!espejoListo){
            modoKeypad7003=1;
            codigoIngresado[0]='\0';
            keypadAbierto=1;
            encolarAviso("Espejo listo: LIBERAME.");
        }else if(!altarLiberado){
            altarLiberado=1;
            enteOscActivo=0;
            rostroVisibleEspejo=1;
            auraDarkholdActiva=1;
            AuraRoja=4.5f;
            shakeTimer=0.70f;
            shakeIntensidad=0.06f;
            revelacionActiva=1;
            pasoRevelacion=0;
            avanzarRev();
            encolarAviso("Altar liberado: lee el espejo con [Enter] u [O].");
        }else{
            encolarAviso("El altar ya esta liberado.");
        }
        return;
    }

    //revisa si el jugador esta junto a alguno de los 4 pilares con simbolos
    for(int s=0; s<4; s++){
        float dx=camX-simbolosPos[s][0];
        float dz=camZ-simbolosPos[s][1];
        if(sqrtf(dx*dx+dz*dz)<=1.8f){
            if(!simbolosVistos[s]){
                simbolosVistos[s]=1;
                totalSimbolos++;
            }
            char l1[120], l2[120];
            snprintf(l1, sizeof(l1), "Simbolo [%d/4] marcado: '%s' .",
                     totalSimbolos, simbolosEtiqueta[s]);
            snprintf(l2, sizeof(l2), "Velas encendidas: %d/4. Pulsa [O] junto a una vela.",
                     totalVelas);
            abrirDialogo("CODIGO 7003", l1, l2, 0);
            encolarAviso("Codigo 7003 registrado.");
            return;
        }
    }
    //revisa si el jugador esta junto a una vela apagada para abrir su acertijo
    for(int i=0; i<4; i++){
        float dx=camX-velasPos[i][0];
        float dz=camZ-velasPos[i][1];
        if(sqrtf(dx*dx+dz*dz)<=2.1f){
            if(!velasEncendidas[i]){
                velaActiva=i;
                ultimoResultadoPregunta=0;
                encolarAviso("Responde el acertijo (1, 2 o 3) para encender la vela.");
            }else{
                encolarAviso("Esa vela ya esta encendida.");
            }
            return;
        }
    }

    if(distEsp<=4.2f){
        char faltan[120];
        snprintf(faltan, sizeof(faltan), "Primero enciende las 4 velas (%d/4).", totalVelas);
        encolarAviso(faltan);
        return;
    }

    encolarAviso("Acercate a las velas y luego al espejo.");
}
//dibuja el ente del cuarto oscuro orientado hacia la camara y con estado normal o aturdido
void renderEnteOscuro(void){
    if(zonaActual!=2 || !enteOscActivo) return;

    float subida=enteOscEmerg;
    if(subida<0.2f) subida=0.2f;
    int congelado=(keypadAbierto || enteOscAturdido>0.0f || totalVelas<2);
    float osc=congelado ? 0.0f : sinf(enteOscFase)*0.05f;

    glPushMatrix();
        glTranslatef(enteOscX, 0.0f, enteOscZ);
        float angMirar=atan2f(camX-enteOscX, camZ-enteOscZ)*(180.0f/PI);
        glRotatef(angMirar, 0.0f, 1.0f, 0.0f);
        glScalef(1.0f, subida, 1.0f);

        if(enteOscAturdido>0.0f)
            material(0.32f, 0.20f, 0.10f, 0.55f, 0.35f, 0.14f, 0.20f, 0.14f, 0.06f, 12.0f);
        else
            material(0.10f, 0.03f, 0.07f, 0.22f, 0.05f, 0.12f, 0.22f, 0.05f, 0.10f, 16.0f);
        cilindro(0.0f, 0.56f, 0.0f, 0.20f, 1.08f, 14);

        glPushMatrix();
            glTranslatef(0.0f, 1.26f+osc, 0.0f);
            glScalef(0.86f, 1.15f, 0.86f);
            glutSolidSphere(0.18f, 14, 14);
        glPopMatrix();

        caja(-0.26f, 0.88f+osc, 0.12f, 0.10f, 0.50f, 0.10f);
        caja( 0.26f, 0.88f-osc, 0.12f, 0.10f, 0.50f, 0.10f);

        glDisable(GL_LIGHTING);
        if(enteOscAturdido>0.0f) glColor3f(1.0f, 0.78f, 0.22f);
        else glColor3f(1.0f, 0.15f, 0.22f);
        glPushMatrix(); glTranslatef(-0.06f, 1.28f+osc, 0.15f); glutSolidSphere(0.032f, 10, 10); glPopMatrix();
        glPushMatrix(); glTranslatef( 0.06f, 1.28f+osc, 0.15f); glutSolidSphere(0.032f, 10, 10); glPopMatrix();
        glEnable(GL_LIGHTING);
    glPopMatrix();
}
//entorno cuarto oscuro
void cuartoOscuro(void){
    for(int fila=0; fila<OSC_FILAS; fila++){
        for(int col=0; col<OSC_COLS; col++){
            float x=(col-(OSC_COLS/2))*OSC_TAM_BLOQUE;
            float z=((OSC_FILAS-1)-fila)*OSC_TAM_BLOQUE - 3.6f;

            material(0.14f, 0.12f, 0.18f, 0.24f, 0.20f, 0.30f, 0.05f, 0.05f, 0.06f, 8.0f);
            caja(x, -0.025f, z, OSC_TAM_BLOQUE-0.02f, 0.05f, OSC_TAM_BLOQUE-0.02f);
            caja(x, 3.225f, z, OSC_TAM_BLOQUE, 0.05f, OSC_TAM_BLOQUE);

            if(matrizOscura[fila][col]==1){
                material(0.18f, 0.15f, 0.22f, 0.30f, 0.26f, 0.36f, 0.04f, 0.04f, 0.06f, 8.0f);
                caja(x, 1.60f, z, OSC_TAM_BLOQUE, 3.20f, OSC_TAM_BLOQUE);
            }
        }
    }

    for(int i=0; i<4; i++){
        float vx=velasPos[i][0];
        float vz=velasPos[i][1];
        material(0.26f, 0.20f, 0.34f, 0.46f, 0.36f, 0.58f, 0.12f, 0.10f, 0.16f, 12.0f);
        caja(vx, 0.26f, vz, 0.42f, 0.52f, 0.42f);
        material(0.62f, 0.54f, 0.48f, 0.90f, 0.82f, 0.74f, 0.12f, 0.12f, 0.10f, 10.0f);
        cilindro(vx, 0.70f, vz, 0.095f, 0.38f, 14);
        if(velasEncendidas[i]){
            flamaOsc(vx, 0.96f, vz);
        }
    }

    for(int s=0; s<4; s++){
        float sx=simbolosPos[s][0];
        float sz=simbolosPos[s][1];
        material(0.22f, 0.18f, 0.28f, 0.38f, 0.32f, 0.48f, 0.12f, 0.10f, 0.16f, 12.0f);
        caja(sx, 0.65f, sz, 0.42f, 1.30f, 0.24f);

        glDisable(GL_LIGHTING);
        if(simbolosVistos[s]) glColor3f(1.0f, 0.26f, 0.36f);
        else glColor3f(0.68f, 0.58f, 0.88f);
        glPushMatrix();
            glTranslatef(sx, 1.05f, sz+0.13f);
            glutSolidSphere(0.085f, 12, 12);
        glPopMatrix();
        glEnable(GL_LIGHTING);
    }

    espejoOsc(espejoFinalX, 1.95f, espejoFinalZ);
    if(terceraPersonaActiva){
        cuerpoProtagonista3P(camX, 0.0f, camZ, rotCuerpo3P);
    }
    renderEnteOscuro();
}