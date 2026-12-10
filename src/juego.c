#include <GL/glut.h>
#include <math.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "protagonista.h"

#define PI 3.14159265f
#define MAX_COLA 10
#define MAX_PILA 12
#define MAX_USOS_DARKHOLD 3
#define MAX_OPCIONES 3
#define NUM_MONEDAS_META 4
#define OSC_FILAS 11
#define OSC_COLS 7
#define OSC_TAM_BLOQUE 1.8f

typedef struct{
    char mensajes[MAX_COLA][120];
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

typedef struct NodoHistoria{
    char capitulo[56];
    char linea1[115];
    char linea2[115];
    struct NodoHistoria *sig;
}NodoHistoria;

typedef struct NodoProyectil{
    float x, y, z;
    float vx, vy, vz;
    float emergencia;
    float faseAnim;
    float aturdidoTimer;
    int esEnteGrieta;
    int activo;
    struct NodoProyectil *sig;
}NodoProyectil;

typedef struct NodoPregunta{
    char titulo[64];
    char pregunta[165];
    char opciones[MAX_OPCIONES][90];
    int respuestaCorrecta;
    struct NodoPregunta *izq;
    struct NodoPregunta *der;
    struct NodoPregunta *extra;
}NodoPregunta;

//camara, vida, energia y tamano de la sala
static float camX=0.0f, camY=1.45f, camZ=3.2f;
static float giroY=0.0f, giroX=0.0f;
static float tamSala=6.4f;
static int anchoVentana=1024, altoVentana=640;
static int zonaActual=1;
static int mousePresionado=0, prevMouseX=0, prevMouseY=0;

//BARRA de vida, energia, luz roja del espejo y hoja de codigo
static int vidaJugador=100;
static int maxVidaJugador=100;
static int energiaJugador=100;
static int maxEnergiaJugador=100;
static float shakeTimer=0.0f;
static float shakeIntensidad=0.0f;
static float AuraRoja=0.0f;
static int auraDarkholdActiva=0;
static float faseAuraEspejo=0.0f;
static float pulsoTimer=0.0f;
static float radioOndaRoja=0.0f;

//estado del Darkhold, espejo, monedas, codigo y puerta
static int tieneDarkhold=0;
static int rostroVisibleEspejo=0;
static int pistaEspejoDada=0;
static int usosDarkhold=0;
static int monedas=0;
static int nivelGrietaVisual=0;
static int monedasEntregar=0;
static int papelCodigoEnInventario=0;
static int hojaCodigoVisible=0;
static int keypadAbierto=0;
static int modoKeypad7003=0;
static char codigoIngresado[8]="";
static int puertaTraseraAbierta=0;

//estado del cuarto oscuro hasta ingresar el codigo en el espejo
static int velasEncendidas[4]={0, 0, 0, 0};
static int totalVelas=0;
static int velaActiva=-1;
static int simbolosVistos[4]={0, 0, 0, 0};
static int totalSimbolos=0;
static int enteOscActivo=0;
static float enteOscX=0.0f, enteOscZ=9.2f, enteOscEmerg=0.0f, enteOscFase=0.0f, enteOscAturdido=0.0f;
static int espejoListo=0;
static int altarLiberado=0;
static int revelacionActiva=0;
static int pasoRevelacion=0; //0=inactiva, 1=enojado, 2=triste, 3=serio, 4=feliz
static void ActExpEspej(void);
static void avanzarRev(void);
static int aceptacionActiva=0;
static int terceraPersonaActiva=0;
static float distCam3P=2.2f;
float rotCuerpo3P=180.0f;
float pasoAnim3P=0.0f;
float balanceoPaso3P=0.0f;

static void material(float ar, float ag, float ab, float dr, float dg, float db, float sr, float sg, float sb, float brillo);
static void caja(float x, float y, float z, float ancho, float alto, float prof);

//caja de dialogo
static int dialogoActivo=0;
static char dialogoTitulo[64]="";
static char dialogoTexto1[120]="";
static char dialogoTexto2[120]="";
static int dialogoModoRetrato=0;

//papel activo: 0=ninguno, 1=sala, 2=cortina, 3=cuadro, 4=cactus
static int papelActivo=0;
static int preguntaSalaResuelta=0;
static int preguntaCortinaResuelta=0;
static int preguntaCuadroResuelta=0;
static int preguntaCactusResuelta=0;
static int ultimoResultadoPregunta=0;

//Estructuras de datos (Cola, Pilas, Listas Enlazadas, Arbol, Matriz)
static ColaAvisos colaAvisos={{""}, 0, -1, 0};
static PilaPasos pilaZonas={{0}, -1};
static PilaDarkhold pilaDarkhold={{0}, -1};
static NodoHistoria *listaHistoria=NULL;
static NodoProyectil *listaProyectiles=NULL;

static NodoPregunta preguntaCactus={
    "PAPEL DEL CACTUS",
    "Que funcion de OpenGL habilita el Z-buffer?",
    {
        "1. glEnable(GL_DEPTH_TEST)",
        "2. glDisable(GL_LIGHTING)",
        "3. glClear(GL_ACCUM_BUFFER_BIT)"
    },
    1,
    NULL,
    NULL,
    NULL
};

static NodoPregunta preguntaCuadro={
    "PAPEL DEL CUADRO",
    "Que matriz coloca y orienta los objetos 3D en la escena?",
    {
        "1. GL_PROJECTION",
        "2. GL_TEXTURE",
        "3. GL_MODELVIEW"
    },
    3,
    NULL,
    NULL,
    NULL
};

static NodoPregunta preguntaCortina={
    "PAPEL DE LA CORTINA",
    "Que modo de GLUT activa el doble buffer?",
    {
        "1. GLUT_SINGLE",
        "2. GLUT_DOUBLE",
        "3. GLUT_ACCUM"
    },
    2,
    NULL,
    NULL,
    NULL
};

static NodoPregunta preguntaSala={
    "PAPEL DE LA SALA",
    "Que componente de OpenGL aporta luz base uniforme?",
    {
        "1. Luz ambiental (GL_AMBIENT)",
        "2. Luz difusa (GL_DIFFUSE)",
        "3. Luz especular (GL_SPECULAR)"
    },
    1,
    &preguntaCortina,
    &preguntaCuadro,
    &preguntaCactus
};

//acertijos de las 4 velas del cuarto oscuro
static NodoPregunta preguntasVelas[4]={
    {
        "VELA I",
        "Puedo mostrarte todo, pero no hablar. Muestro tu rostro, mas no lo que eres.",
        {
            "1. Una fotografia",
            "2. Un espejo",
            "3. Una ventana"
        },
        2,
        NULL, NULL, NULL
    },
    {
        "VELA II - EL RECUERDO PERDIDO",
        "Sin voz hago recordar, sin vida guardo momentos que ya no volveran.",
        {
            "1. Una fotografia",
            "2. Un reloj",
            "3. Una puerta"
        },
        1,
        NULL, NULL, NULL
    },
    {
        "VELA III - LA OSCURIDAD CRECIENTE",
        "Cuanto mas de mi existe, menos ves. Sin cuerpo lleno cualquier habitacion.",
        {
            "1. El viento",
            "2. El silencio",
            "3. La oscuridad"
        },
        3,
        NULL, NULL, NULL
    },
    {
        "VELA IV - EL ALTAR OLVIDADO",
        "Naci para iluminar, pero muero al cumplirlo.",
        {
            "1. Una estrella",
            "2. Una lampara",
            "3. Una vela"
        },
        3,
        NULL, NULL, NULL
    }
};

//matriz del pasillo y cuarto oscuro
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

//posicion de las 4 velas en el cuarto oscuro
static const float velasPos[4][2]={
    {0.0f, 10.6f},
    {-3.2f, 5.4f},
    {3.2f, 5.4f},
    {0.0f, 0.4f}
};

//simbolos 7003 (3007 al reves)
static const float simbolosPos[4][2]={
    {-3.6f, 2.2f},
    {3.6f, 2.2f},
    {-3.6f, -1.8f},
    {3.6f, -1.8f}
};
static const char *simbolosEtiqueta[4]={"7", "0", "0", "3"};

static const float espejoFinalX=0.0f;
static const float espejoFinalZ=-4.2f;

//luz principal y spotlight sobre el espejo
static const GLfloat light_position[]={2.2f, 2.5f, 3.2f, 1.0f};
static const GLfloat light_ambient[]={0.35f, 0.33f, 0.32f, 1.0f};
static const GLfloat light_diffuse[]={0.65f, 0.62f, 0.58f, 1.0f};
static const GLfloat light_specular[]={0.15f, 0.15f, 0.15f, 1.0f};

static const GLfloat spot_position[]={-0.2f, 2.75f, -4.8f, 1.0f};
static const GLfloat spot_direction[]={0.0f, -0.35f, -0.93f};
static const GLfloat spot_diffuse[]={0.95f, 0.25f, 0.32f, 1.0f};
static const GLfloat spot_ambient[]={0.12f, 0.04f, 0.06f, 1.0f};

//materiales de lampara
const GLfloat mat_foco_ambient[]={0.85f, 0.75f, 0.52f, 1.0f};
const GLfloat mat_foco_diffuse[]={1.00f, 0.92f, 0.65f, 1.0f};
const GLfloat mat_foco_specular[]={0.40f, 0.35f, 0.25f, 1.0f};
const GLfloat mat_foco_shininess[]={28.0f};

extern void dibujarRostroVillanoEspejo(void);
extern void establecerExpresionVillanoEspejo(int exp);

static void abrirDialogo(const char *titulo, const char *t1, const char *t2, int modoRetrato){
    snprintf(dialogoTitulo, sizeof(dialogoTitulo), "%s", titulo);
    snprintf(dialogoTexto1, sizeof(dialogoTexto1), "%s", t1);
    snprintf(dialogoTexto2, sizeof(dialogoTexto2), "%s", t2);
    dialogoModoRetrato=modoRetrato;
    dialogoActivo=1;
}

static void ActExpEspej(void){
    if(!rostroVisibleEspejo) return;
    if(revelacionActiva){
        if(pasoRevelacion==1) establecerExpresionVillanoEspejo(2);      // enojado
        else if(pasoRevelacion==2) establecerExpresionVillanoEspejo(3); // triste
        else if(pasoRevelacion==3) establecerExpresionVillanoEspejo(0); // serio
        else if(pasoRevelacion>=4) establecerExpresionVillanoEspejo(1); // feliz
        return;
    }
    if(auraDarkholdActiva || AuraRoja>0.0f){
        establecerExpresionVillanoEspejo(2);
    }else if(nivelGrietaVisual>0){
        establecerExpresionVillanoEspejo(3);
    }else{
        establecerExpresionVillanoEspejo(0);
    }
}

//Cola FIFO para avisos superiores: muestra siempre el aviso mas reciente
static void encolarAviso(const char *texto){
    if(colaAvisos.total>=MAX_COLA){
        colaAvisos.frente=(colaAvisos.frente+1)%MAX_COLA;
        colaAvisos.total--;
    }
    colaAvisos.final=(colaAvisos.final+1)%MAX_COLA;
    int i=0;
    while(texto[i]!='\0' && i<119){
        colaAvisos.mensajes[colaAvisos.final][i]=texto[i];
        i++;
    }
    colaAvisos.mensajes[colaAvisos.final][i]='\0';
    colaAvisos.total++;
    while(colaAvisos.total>1){
        colaAvisos.frente=(colaAvisos.frente+1)%MAX_COLA;
        colaAvisos.total--;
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

static void historyLista(const char *cap, const char *l1, const char *l2){
    NodoHistoria *nuevo=(NodoHistoria*)malloc(sizeof(NodoHistoria));
    if(!nuevo) return;
    snprintf(nuevo->capitulo, sizeof(nuevo->capitulo), "%s", cap);
    snprintf(nuevo->linea1, sizeof(nuevo->linea1), "%s", l1);
    snprintf(nuevo->linea2, sizeof(nuevo->linea2), "%s", l2);
    nuevo->sig=NULL;

    if(listaHistoria==NULL){
        listaHistoria=nuevo;
    }else{
        NodoHistoria *actual=listaHistoria;
        while(actual->sig!=NULL) actual=actual->sig;
        actual->sig=nuevo;
    }
}

static NodoHistoria* ultimaHistory(void){
    if(listaHistoria==NULL) return NULL;
    NodoHistoria *actual=listaHistoria;
    while(actual->sig!=NULL) actual=actual->sig;
    return actual;
}

//Lista enlazada de entes que salen desde la grieta de la sala principal
static void crearEnte(void){
    NodoProyectil *p=(NodoProyectil*)malloc(sizeof(NodoProyectil));
    if(!p) return;

    p->x=-2.85f;
    p->y=0.05f;
    p->z=-tamSala+0.35f;
    p->vx=0.0f;
    p->vy=0.0f;
    p->vz=0.0f;
    p->emergencia=0.20f;
    p->faseAnim=0.0f;
    p->aturdidoTimer=0.0f;
    p->esEnteGrieta=1;
    p->activo=1;
    p->sig=listaProyectiles;
    listaProyectiles=p;
}

static void activarGrieta(int reaparecerEsperando){
    if(!puertaTraseraAbierta || zonaActual!=1) return;

    NodoProyectil *actual=listaProyectiles;
    int encontrado=0;
    while(actual!=NULL){
        if(actual->esEnteGrieta){
            actual->activo=1;
            actual->aturdidoTimer=0.0f;
            if(reaparecerEsperando){
                actual->emergencia=1.0f;
                actual->x=-0.6f;
                actual->z=1.6f;
            }else{
                actual->emergencia=0.25f;
                actual->x=-2.85f;
                actual->z=-tamSala+0.35f;
            }
            encontrado=1;
        }
        actual=actual->sig;
    }
    if(!encontrado){
        crearEnte();
    }
}

//inicia el cuarto oscuro con las 4 velas apagadas
static void iniciarCuartoOscuro(void){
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

//enciende la vela al acertar su pregunta
static void encenderVela(int idx){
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

static void avanzarRev(void){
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
        rotCuerpo3P=180.0f;
        rostroVisibleEspejo=1;
        establecerExpresionVillanoEspejo(0); // rostro serio
        abrirDialogo("ACEPTACION",
                     "Acepto lo que fui... y el peso de mi pasado.",
                     "Muevete con WASD o gira la camara para verte.", 1);
        encolarAviso("Aceptacion completada: tercera persona activa.");
    }else{
        revelacionActiva=0;
        pasoRevelacion=0;
        dialogoActivo=0;
    }
}

//Onda expansiva q aturde al ente de la grieta o al ente del cuarto oscuro
static void PoderAct(void){
    pulsoTimer=0.45f;
    radioOndaRoja=0.25f;

    int golpeados=0;
    if(zonaActual==1){
        NodoProyectil *actual=listaProyectiles;
        while(actual!=NULL){
            if(actual->activo && actual->esEnteGrieta){
                float dx=actual->x-camX;
                float dz=actual->z-camZ;
                if(sqrtf(dx*dx+dz*dz)<=6.5f){
                    actual->aturdidoTimer=4.5f;
                    golpeados++;
                }
            }
            actual=actual->sig;
        }
        if(golpeados>0){
            encolarAviso("Ente aturdido, cruza la puerta.");
        }else{
            encolarAviso("Onda roja liberada.");
        }
    }else if(zonaActual==2 && enteOscActivo){
        float dx=enteOscX-camX;
        float dz=enteOscZ-camZ;
        if(sqrtf(dx*dx+dz*dz)<=7.5f){
            enteOscAturdido=5.0f;
            encolarAviso("Ente pausado con la onda roja.");
        }else{
            encolarAviso("Onda roja liberada.");
        }
    }else{
        encolarAviso("Onda roja liberada.");
    }
}

static void cargarDarkhold(void){
    pilaDarkhold.tope=-1;
    usosDarkhold=0;
    for(int i=0; i<MAX_USOS_DARKHOLD; i++){
        pilaDarkhold.tope++;
        pilaDarkhold.cargas[pilaDarkhold.tope]=1;
    }
    ActExpEspej();
}

static void DarkholEnIvent(void){
    if(!tieneDarkhold){
        encolarAviso("Toma el Darkhold de la mesita.");
        return;
    }
    if(pilaDarkhold.tope<0 || usosDarkhold>=MAX_USOS_DARKHOLD){
        encolarAviso("Sin cargas en el Darkhold.");
        return;
    }
    int costoEnergia=20 + usosDarkhold*5;
    if(energiaJugador<costoEnergia){
        encolarAviso("Energia insuficiente.");
        return;
    }

    energiaJugador-=costoEnergia;
    pilaDarkhold.tope--;
    usosDarkhold++;

    //desde el primer uso del Darkhold el aura del espejo permanece encendida sin detenerse
    auraDarkholdActiva=1;
    shakeTimer=1.0f;
    shakeIntensidad=0.075f + 0.02f*(float)usosDarkhold;
    AuraRoja=4.5f;
    ActExpEspej();

    if(zonaActual==2){
        char p2[120];
        snprintf(p2, sizeof(p2), "Darkhold (%d/%d): clave 7003. Velas %d/4 | Simbolos %d/4.",
                 usosDarkhold, MAX_USOS_DARKHOLD, totalVelas, totalSimbolos);
        abrirDialogo("DARKHOLD", p2, "El espejo arde en rojo.", 1);
        encolarAviso("El espejo arde en rojo.");
        return;
    }

    char p1[120];
    if(papelActivo==1 || !preguntaSalaResuelta){
        snprintf(p1, sizeof(p1), "Pista (%d/%d): opcion 1 (GL_AMBIENT).", usosDarkhold, MAX_USOS_DARKHOLD);
    }else if(papelActivo==2 || !preguntaCortinaResuelta){
        snprintf(p1, sizeof(p1), "Pista (%d/%d): opcion 2 (GLUT_DOUBLE).", usosDarkhold, MAX_USOS_DARKHOLD);
    }else if(papelActivo==3 || !preguntaCuadroResuelta){
        snprintf(p1, sizeof(p1), "Pista (%d/%d): opcion 3 (GL_MODELVIEW).", usosDarkhold, MAX_USOS_DARKHOLD);
    }else if(papelActivo==4 || !preguntaCactusResuelta){
        snprintf(p1, sizeof(p1), "Pista (%d/%d): opcion 1 (GL_DEPTH_TEST).", usosDarkhold, MAX_USOS_DARKHOLD);
    }else{
        snprintf(p1, sizeof(p1), "Pista (%d/%d): 4 monedas en el espejo con V.", usosDarkhold, MAX_USOS_DARKHOLD);
    }
    abrirDialogo("DARKHOLD", p1, "El espejo arde en rojo.", 1);
    encolarAviso("El espejo arde en rojo.");
}

static int estaFrenteAObjeto(float objX, float objZ, float distMax){
    float dx=objX-camX;
    float dz=objZ-camZ;
    float dist=sqrtf(dx*dx+dz*dz);
    if(dist>distMax || dist<0.0001f) return 0;

    float nx=dx/dist;
    float nz=dz/dist;
    float angY=giroY*(PI/180.0f);
    float mirX=-sinf(angY);
    float mirZ=-cosf(angY);
    return ((mirX*nx + mirZ*nz)>=0.45f);
}

//cuadro inferior q solo narra la historia de como llego
static void historyPregunta(int etapa){
    if(etapa==1){
        historyLista("HISTORIA I",
                     "Llegaste buscando respuestas tras perder lo que amabas.",
                     "La magia te trajo hasta este umbral sin guia.");
        encolarAviso("La grieta se abre. Revisa la cortina izquierda.");
    }else if(etapa==2){
        historyLista("HISTORIA II",
                     "Te encerraron por miedo cuando tu poder desperto.",
                     "Desde entonces las paredes guardan tu encierro.");
        encolarAviso("La grieta crece. Revisa el cuadro de la pared.");
    }else if(etapa==3){
        historyLista("HISTORIA III",
                     "Caminaste en silencio entre sombras y cenizas.",
                     "Cada paso reavivo lo que quedo olvidado aqui.");
        encolarAviso("La grieta sube mas. Revisa el cactus.");
    }else if(etapa==4){
        historyLista("HISTORIA IV",
                     "Reuniste las cuatro marcas de tu pasado.",
                     "El umbral responde a tu llegada.");
        encolarAviso("Ve al espejo y pulsa [V] para entregar monedas.");
    }
    NodoHistoria *ult=ultimaHistory();
    if(ult){
        abrirDialogo(ult->capitulo, ult->linea1, ult->linea2, 2);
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

static void rect2D(float x, float y, float w, float h, float r, float g, float b){
    glColor3f(r, g, b);
    glBegin(GL_QUADS);
        glVertex2f(x, y);
        glVertex2f(x+w, y);
        glVertex2f(x+w, y+h);
        glVertex2f(x, y+h);
    glEnd();
}

static void borde(float x, float y, float w, float h, float r, float g, float b, float grosor){
    glLineWidth(grosor);
    glColor3f(r, g, b);
    glBegin(GL_LINE_LOOP);
        glVertex2f(x, y);
        glVertex2f(x+w, y);
        glVertex2f(x+w, y+h);
        glVertex2f(x, y+h);
    glEnd();
}

static void miniDarkhold(float cx, float cy, float w, float h){
    rect2D(cx, cy, w, h, 0.16f, 0.04f, 0.08f);
    borde(cx, cy, w, h, 0.90f, 0.16f, 0.24f, 1.5f);
    glColor3f(0.95f, 0.14f, 0.22f);
    glBegin(GL_POLYGON);
        for(int i=0; i<16; i++){
            float ang=2.0f*PI*(float)i/16.0f;
            glVertex2f(cx+w*0.5f+cosf(ang)*(w*0.24f), cy+h*0.5f+sinf(ang)*(h*0.22f));
        }
    glEnd();
    glColor3f(0.06f, 0.02f, 0.04f);
    glBegin(GL_POLYGON);
        for(int i=0; i<12; i++){
            float ang=2.0f*PI*(float)i/12.0f;
            glVertex2f(cx+w*0.5f+cosf(ang)*(w*0.07f), cy+h*0.5f+sinf(ang)*(h*0.14f));
        }
    glEnd();
}

static void dibujaMoneda(float cx, float cy, float r){
    rect2D(cx-r, cy-r, r*2.0f, r*2.0f, 0.92f, 0.72f, 0.18f);
    borde(cx-r, cy-r, r*2.0f, r*2.0f, 0.45f, 0.28f, 0.06f, 1.2f);
}

static void miniPapelCodigo(float cx, float cy, float w, float h){
    rect2D(cx, cy, w, h, 0.95f, 0.93f, 0.86f);
    borde(cx, cy, w, h, 0.25f, 0.20f, 0.18f, 1.3f);
    glLineWidth(1.2f);
    glColor3f(0.75f, 0.14f, 0.20f);
    glBegin(GL_LINES);
        glVertex2f(cx+5.0f, cy+h-6.0f);
        glVertex2f(cx+w-5.0f, cy+h-6.0f);
        glVertex2f(cx+5.0f, cy+h-12.0f);
        glVertex2f(cx+w-8.0f, cy+h-12.0f);
    glEnd();
}

static void dibujarHUD(void){
    float vx=24.0f, vy=(float)altoVentana-56.0f, vw=245.0f, vh=18.0f;
    rect2D(vx-2.0f, vy-2.0f, vw+4.0f, vh+4.0f, 0.12f, 0.08f, 0.14f);
    rect2D(vx, vy, vw, vh, 0.25f, 0.08f, 0.10f);
    float ratio=(float)vidaJugador/(float)maxVidaJugador;
    if(ratio<0.0f) ratio=0.0f;
    rect2D(vx, vy, vw*ratio, vh, 0.85f, 0.18f, 0.24f);
    borde(vx, vy, vw, vh, 0.92f, 0.88f, 0.95f, 1.5f);
    char txtVida[32];
    snprintf(txtVida, sizeof(txtVida), "HP %d", vidaJugador);
    glColor3f(1.0f, 0.96f, 0.96f);
    textodibujar(vx+8.0f, vy+2.0f, txtVida);

    float ey=vy-24.0f, eh=15.0f;
    rect2D(vx-2.0f, ey-2.0f, vw+4.0f, eh+4.0f, 0.10f, 0.08f, 0.16f);
    rect2D(vx, ey, vw, eh, 0.10f, 0.12f, 0.24f);
    float ratioEn=(float)energiaJugador/(float)maxEnergiaJugador;
    if(ratioEn<0.0f) ratioEn=0.0f;
    rect2D(vx, ey, vw*ratioEn, eh, 0.88f, 0.24f, 0.32f);
    borde(vx, ey, vw, eh, 0.92f, 0.72f, 0.76f, 1.3f);
    char txtEn[48];
    if(zonaActual==2){
        snprintf(txtEn, sizeof(txtEn), "EN %d | VELAS %d/4 | %s",
                 energiaJugador, totalVelas, espejoListo ? "CLAVE OK" : "7003");
    }else{
        snprintf(txtEn, sizeof(txtEn), "EN %d | GRIETA %d/4", energiaJugador, nivelGrietaVisual);
    }
    glColor3f(1.0f, 0.94f, 0.95f);
    textodibujar(vx+8.0f, ey+1.0f, txtEn);

    float casTam=28.0f, sep=4.0f, pad=6.0f;
    float panelW=pad*2.0f + 5.0f*casTam + 4.0f*sep;
    float panelH=pad*2.0f + casTam;
    float panelX=(float)anchoVentana - panelW - 14.0f;
    float panelY=(float)altoVentana - panelH - 14.0f;

    rect2D(panelX, panelY, panelW, panelH, 0.62f, 0.34f, 0.26f);
    borde(panelX, panelY, panelW, panelH, 0.12f, 0.06f, 0.05f, 1.8f);

    float gridX=panelX+pad;
    float filaY=panelY+pad;
    for(int c=0; c<5; c++){
        float cx=gridX+c*(casTam+sep);
        rect2D(cx, filaY, casTam, casTam, 0.24f, 0.14f, 0.11f);
        borde(cx, filaY, casTam, casTam, 0.10f, 0.05f, 0.04f, 1.3f);
        if(c==0 && tieneDarkhold){
            miniDarkhold(cx+3.0f, filaY+3.0f, casTam-6.0f, casTam-6.0f);
        }else if(c>=1 && c<=monedas){
            dibujaMoneda(cx+casTam*0.5f, filaY+casTam*0.5f, 7.5f);
        }else if(c==4 && papelCodigoEnInventario){
            miniPapelCodigo(cx+3.0f, filaY+3.0f, casTam-6.0f, casTam-6.0f);
        }
    }

    if(pulsoTimer>0.0f){
        borde(10.0f, 10.0f, (float)anchoVentana-20.0f, (float)altoVentana-20.0f,
              0.98f, 0.18f, 0.26f, 3.5f);
    }
}

//Hoja tipo cuaderno con el codigo revelado al entregar las 4 monedas
static void codeHoja(void){
    if(!hojaCodigoVisible) return;

    float hw=320.0f, hh=380.0f;
    float hx=((float)anchoVentana-hw)*0.5f;
    float hy=((float)altoVentana-hh)*0.5f + 16.0f;

    rect2D(hx+6.0f, hy-6.0f, hw, hh, 0.04f, 0.03f, 0.06f);
    rect2D(hx, hy, hw, hh, 0.96f, 0.94f, 0.88f);
    borde(hx, hy, hw, hh, 0.25f, 0.22f, 0.30f, 2.0f);

    float margenX=hx+48.0f;
    glLineWidth(1.5f);
    glColor3f(0.82f, 0.24f, 0.28f);
    glBegin(GL_LINES);
        glVertex2f(margenX, hy+8.0f);
        glVertex2f(margenX, hy+hh-8.0f);
    glEnd();

    glLineWidth(1.0f);
    glColor3f(0.56f, 0.70f, 0.86f);
    glBegin(GL_LINES);
        for(float ly=hy+28.0f; ly<hy+hh-16.0f; ly+=24.0f){
            glVertex2f(hx+8.0f, ly);
            glVertex2f(hx+hw-8.0f, ly);
        }
    glEnd();

    for(int a=0; a<7; a++){
        float ax=hx+24.0f + (float)a*44.0f;
        rect2D(ax, hy+hh-12.0f, 12.0f, 20.0f, 0.18f, 0.18f, 0.22f);
    }

    float bx=hx+hw-38.0f, by=hy+hh-42.0f, bw=28.0f, bh=28.0f;
    rect2D(bx, by, bw, bh, 0.84f, 0.24f, 0.28f);
    glColor3f(1.0f, 0.98f, 0.98f);
    textodibujar(bx+8.0f, by+7.0f, "X");

    glColor3f(0.14f, 0.16f, 0.26f);
    if(zonaActual==2){
        textodibujar(margenX+18.0f, hy+hh-78.0f, "REFLEJO DE CLAVE");
        glColor3f(0.75f, 0.10f, 0.16f);
        textodibujar(margenX+36.0f, hy+hh-148.0f, "7 0 0 3");
    }else{
        textodibujar(margenX+18.0f, hy+hh-78.0f, "CLAVE DEL UMBRAL");
        glColor3f(0.75f, 0.10f, 0.16f);
        textodibujar(margenX+36.0f, hy+hh-148.0f, "3 0 0 7");
    }
    glColor3f(0.28f, 0.30f, 0.38f);
    textodibujar(margenX+18.0f, hy+22.0f, "[C] cerrar");
}

static void cajaDialog(void){
    if(!dialogoActivo) return;

    float bx=22.0f, by=44.0f;
    float bw=(float)anchoVentana-44.0f;
    float bh=112.0f;

    rect2D(bx-3.0f, by-3.0f, bw+6.0f, bh+6.0f, 0.92f, 0.90f, 0.96f);
    rect2D(bx, by, bw, bh, 0.18f, 0.13f, 0.24f);
    borde(bx+4.0f, by+4.0f, bw-8.0f, bh-8.0f, 0.52f, 0.44f, 0.64f, 1.8f);

    float rx=bx+12.0f, ry=by+12.0f, rw=88.0f, rh=88.0f;
    rect2D(rx, ry, rw, rh, 0.11f, 0.08f, 0.16f);
    borde(rx, ry, rw, rh, 0.85f, 0.78f, 0.95f, 1.8f);

    if(dialogoModoRetrato==1 || auraDarkholdActiva){
        miniDarkhold(rx+14.0f, ry+14.0f, rw-28.0f, rh-28.0f);
    }else if(dialogoModoRetrato==2){
        dibujaMoneda(rx+rw*0.5f, ry+rh*0.5f, 22.0f);
    }else{
        rect2D(rx+22.0f, ry+20.0f, rw-44.0f, rh-40.0f, 0.76f, 0.58f, 0.48f);
        rect2D(rx+30.0f, ry+50.0f, 10.0f, 7.0f, 0.12f, 0.05f, 0.08f);
        rect2D(rx+48.0f, ry+50.0f, 10.0f, 7.0f, 0.12f, 0.05f, 0.08f);
        rect2D(rx+34.0f, ry+32.0f, 20.0f, 5.0f, 0.20f, 0.04f, 0.06f);
    }

    float tx=rx+rw+18.0f;
    if(dialogoModoRetrato==1) glColor3f(1.0f, 0.45f, 0.52f);
    else if(dialogoModoRetrato==2) glColor3f(0.98f, 0.84f, 0.36f);
    else glColor3f(0.68f, 0.92f, 1.0f);
    textodibujar(tx, by+bh-30.0f, dialogoTitulo);

    glColor3f(0.95f, 0.94f, 0.98f);
    textodibujar(tx, by+bh-58.0f, dialogoTexto1);
    textodibujar(tx, by+bh-82.0f, dialogoTexto2);
}

static NodoPregunta* preguntaActiva(void){
    if(zonaActual==2 && velaActiva>=0 && velaActiva<4){
        return &preguntasVelas[velaActiva];
    }
    if(papelActivo==1) return &preguntaSala;
    if(papelActivo==2) return preguntaSala.izq;
    if(papelActivo==3) return preguntaSala.der;
    if(papelActivo==4) return preguntaSala.extra;
    return NULL;
}

static void paperPregunta(void){
    NodoPregunta *nodo=preguntaActiva();
    if(!nodo) return;

    float px=(float)anchoVentana*0.14f;
    float py=(float)altoVentana*0.28f;
    float pw=(float)anchoVentana*0.66f;
    float ph=(float)altoVentana*0.50f;

    rect2D(px+6.0f, py-6.0f, pw, ph, 0.03f, 0.02f, 0.05f);
    rect2D(px, py, pw, ph, 0.92f, 0.88f, 0.78f);
    borde(px, py, pw, ph, 0.25f, 0.14f, 0.10f, 2.5f);

    glColor3f(0.14f, 0.09f, 0.07f);
    textodibujar(px+24.0f, py+ph-36.0f, nodo->titulo);
    textodibujar(px+24.0f, py+ph-68.0f, nodo->pregunta);

    for(int i=0; i<MAX_OPCIONES; i++){
        float opX=px+28.0f;
        float opH=38.0f;
        float opW=pw-56.0f;
        float opY=py+ph-125.0f-(float)i*50.0f;
        rect2D(opX, opY, opW, opH, 0.84f, 0.79f, 0.67f);
        borde(opX, opY, opW, opH, 0.35f, 0.20f, 0.14f, 1.5f);
        glColor3f(0.10f, 0.07f, 0.06f);
        textodibujar(opX+14.0f, opY+12.0f, nodo->opciones[i]);
    }

    if(ultimoResultadoPregunta==-1){
        glColor3f(0.68f, 0.10f, 0.14f);
        textodibujar(px+24.0f, py+16.0f, "Respuesta incorrecta.");
    }
}

static void KeypadCode(void){
    if(!keypadAbierto) return;

    float cx=(float)anchoVentana*0.5f;
    float cy=(float)altoVentana*0.5f;
    float panelW=360.0f, panelH=420.0f;
    float px=cx-panelW*0.5f, py=cy-panelH*0.5f;

    rect2D(0.0f, 0.0f, (float)anchoVentana, (float)altoVentana, 0.04f, 0.04f, 0.05f);
    rect2D(px, py, panelW, panelH, 0.56f, 0.58f, 0.57f);
    borde(px, py, panelW, panelH, 0.18f, 0.20f, 0.20f, 2.0f);

    float bx=px+panelW-44.0f, by=py+panelH-44.0f, bw=34.0f, bh=34.0f;
    rect2D(bx, by, bw, bh, 0.28f, 0.28f, 0.30f);
    borde(bx, by, bw, bh, 0.10f, 0.10f, 0.12f, 1.5f);
    glColor3f(0.95f, 0.95f, 0.98f);
    textodibujar(bx+11.0f, by+9.0f, "X");

    float kx=px+72.0f, ky=py+26.0f, kw=216.0f, kh=355.0f;
    rect2D(kx, ky, kw, kh, 0.09f, 0.15f, 0.14f);
    borde(kx, ky, kw, kh, 0.25f, 0.65f, 0.55f, 2.0f);

    float dispX=kx+22.0f, dispY=ky+kh-76.0f, dispW=kw-44.0f, dispH=42.0f;
    rect2D(dispX, dispY, dispW, dispH, 0.58f, 0.88f, 0.45f);
    borde(dispX, dispY, dispW, dispH, 0.10f, 0.25f, 0.12f, 1.5f);
    glColor3f(0.06f, 0.14f, 0.06f);
    textodibujar(dispX+16.0f, dispY+12.0f, codigoIngresado[0] ? codigoIngresado : "----");

    const char *teclas[4][3]={
        {"1", "2", "3"},
        {"4", "5", "6"},
        {"7", "8", "9"},
        {"C", "0", "*"}
    };

    float btnW=54.0f, btnH=44.0f, sepX=12.0f, sepY=10.0f;
    float startX=kx+15.0f;
    float startY=dispY-btnH-18.0f;

    for(int fila=0; fila<4; fila++){
        for(int col=0; col<3; col++){
            float tx=startX+col*(btnW+sepX);
            float ty=startY-fila*(btnH+sepY);
            rect2D(tx, ty, btnW, btnH, 0.14f, 0.22f, 0.21f);
            borde(tx, ty, btnW, btnH, 0.30f, 0.55f, 0.48f, 1.2f);
            glColor3f(0.95f, 0.98f, 0.97f);
            textodibujar(tx+21.0f, ty+14.0f, teclas[fila][col]);
        }
    }
}

//el Darkhold en la mesita
static void darkhold(float x, float y, float z, float ancho, float alto, float prof, float rotY){
    glPushMatrix();
        glTranslatef(x, y, z); 
        glRotatef(rotY, 0.0f, 1.0f, 0.0f);

        material(0.14f, 0.04f, 0.07f, 0.26f, 0.07f, 0.12f, 0.18f, 0.06f, 0.08f, 16.0f);
        caja(0.0f, 0.0f, 0.0f, ancho, alto, prof);
        material(0.22f, 0.05f, 0.09f, 0.40f, 0.09f, 0.16f, 0.20f, 0.08f, 0.10f, 18.0f);
        caja(-ancho*0.44f, 0.0f, prof*0.12f, ancho*0.14f, alto*1.01f, prof*0.85f);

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

//cortina cerrada
static void cortina(float xMuro, float zCentro){
    material(0.18f, 0.16f, 0.22f, 0.32f, 0.29f, 0.38f, 0.20f, 0.18f, 0.24f, 18.0f);
    caja(xMuro+0.12f, 2.92f, zCentro, 0.07f, 0.05f, 2.65f);
    material(0.42f, 0.39f, 0.48f, 0.74f, 0.70f, 0.80f, 0.08f, 0.08f, 0.10f, 10.0f);
    caja(xMuro+0.13f, 1.72f, zCentro, 0.06f, 2.40f, 2.35f);
    material(0.46f, 0.43f, 0.40f, 0.80f, 0.76f, 0.70f, 0.08f, 0.08f, 0.08f, 10.0f);
    caja(xMuro+0.165f, 2.74f, zCentro, 0.03f, 0.26f, 2.38f);
}

//cuadro clave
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

//cactus en maceta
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
    ActExpEspej();
    glPushMatrix();
        glTranslatef(cx, cy, cz+0.04f);
        dibujarRostroVillanoEspejo();
    glPopMatrix();
}

//flamita de vela
static void flama(float x, float y, float z){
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

//Espejo ardiendo en luz roja de forma continua desde el primer uso del Darkhold
static void auraEspejo(float cx, float cy, float cz){
    if(!auraDarkholdActiva && AuraRoja<=0.0f && !espejoListo) return;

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

    glBegin(GL_TRIANGLE_FAN);
        glColor4f(0.95f, 0.08f, 0.14f, 0.48f*pulso*intensidad);
        glVertex3f(cx, cy, zFrente-0.01f);
        glColor4f(0.20f, 0.01f, 0.02f, 0.0f);
        for(int i=0; i<=32; i++){
            float ang=(2.0f*PI*(float)i)/32.0f;
            float rx=1.22f + 0.18f*sinf(ang*3.0f+faseAuraEspejo);
            float ry=1.42f + 0.20f*cosf(ang*2.0f-faseAuraEspejo);
            glVertex3f(cx+cosf(ang)*rx, cy+sinf(ang)*ry, zFrente-0.01f);
        }
    glEnd();

    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
    glEnable(GL_LIGHTING);
}

//Grieta negra en la pared
static void grietaNegraEnPared(void){
    if(nivelGrietaVisual<=0) return;

    float gx=-2.85f;
    float gz=-tamSala+0.115f;
    float nivel=(float)nivelGrietaVisual/(float)NUM_MONEDAS_META;
    if(nivel>1.0f) nivel=1.0f;

    float altura=0.95f + nivel*2.30f;
    float ancho=0.28f + nivel*0.65f;

    glDisable(GL_LIGHTING);
    glColor3f(0.03f, 0.02f, 0.03f);
    glBegin(GL_POLYGON);
        glVertex3f(gx-ancho*0.48f, 0.01f, gz+0.01f);
        glVertex3f(gx+ancho*0.52f, 0.01f, gz+0.01f);
        glVertex3f(gx+ancho*0.36f, altura*0.32f, gz+0.01f);
        glVertex3f(gx+ancho*0.66f, altura*0.66f, gz+0.01f);
        glVertex3f(gx+ancho*0.22f, altura, gz+0.01f);
        glVertex3f(gx-ancho*0.20f, altura*0.88f, gz+0.01f);
        glVertex3f(gx-ancho*0.58f, altura*0.50f, gz+0.01f);
        glVertex3f(gx-ancho*0.26f, altura*0.22f, gz+0.01f);
    glEnd();
    glEnable(GL_LIGHTING);
}

//Ente que sale de la grieta en la sala principal
static void renderEnteGrieta(void){
    if(zonaActual!=1) return;

    NodoProyectil *actual=listaProyectiles;
    while(actual!=NULL){
        if(actual->activo && actual->esEnteGrieta){
            float subida=actual->emergencia;
            if(subida<0.15f) subida=0.15f;
            float osc=(actual->aturdidoTimer>0.0f) ? 0.0f : sinf(actual->faseAnim)*0.08f;

            glPushMatrix();
                glTranslatef(actual->x, 0.0f, actual->z);
                float angMirar=atan2f(camX-actual->x, camZ-actual->z)*(180.0f/PI);
                glRotatef(angMirar, 0.0f, 1.0f, 0.0f);
                glScalef(1.0f, subida, 1.0f);

                if(actual->aturdidoTimer>0.0f)
                    material(0.28f, 0.12f, 0.16f, 0.45f, 0.18f, 0.24f, 0.20f, 0.08f, 0.12f, 12.0f);
                else
                    material(0.12f, 0.03f, 0.06f, 0.24f, 0.05f, 0.10f, 0.25f, 0.05f, 0.08f, 16.0f);
                cilindro(0.0f, 0.55f, 0.0f, 0.19f, 1.05f, 14);

                glPushMatrix();
                    glTranslatef(0.0f, 1.24f+osc, 0.0f);
                    glScalef(0.85f, 1.15f, 0.85f);
                    glutSolidSphere(0.18f, 14, 14);
                glPopMatrix();

                caja(-0.26f, 0.88f+osc, 0.14f, 0.10f, 0.52f, 0.10f);
                caja(0.26f, 0.88f-osc, 0.14f, 0.10f, 0.52f, 0.10f);

                glDisable(GL_LIGHTING);
                if(actual->aturdidoTimer>0.0f) glColor3f(0.95f, 0.72f, 0.22f);
                else glColor3f(1.0f, 0.18f, 0.25f);
                glPushMatrix(); 
                glTranslatef(-0.06f, 1.26f+osc, 0.15f); 
                glutSolidSphere(0.032f, 10, 10); 
                glPopMatrix();
                glPushMatrix(); 
                glTranslatef(0.06f, 1.26f+osc, 0.15f); 
                glutSolidSphere(0.032f, 10, 10); 
                glPopMatrix();
                glEnable(GL_LIGHTING);
            glPopMatrix();
        }
        actual=actual->sig;
    }

    if(pulsoTimer>0.0f){
        float alpha=pulsoTimer/0.45f;
        glDisable(GL_LIGHTING);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE);
        glDepthMask(GL_FALSE);

        glLineWidth(5.0f);
        glColor4f(1.0f, 0.14f, 0.22f, 0.90f*alpha);
        glBegin(GL_LINE_LOOP);
            for(int i=0; i<36; i++){
                float ang=2.0f*PI*(float)i/36.0f;
                glVertex3f(camX+cosf(ang)*radioOndaRoja, 0.85f, camZ+sinf(ang)*radioOndaRoja);
            }
        glEnd();

        glDepthMask(GL_TRUE);
        glDisable(GL_BLEND);
        glEnable(GL_LIGHTING);
    }
}

//ente en el cuarto oscuro (queda congelado mientras ingresas el codigo)
static void renderEnteOscuro(void){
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
        caja(0.26f, 0.88f-osc, 0.12f, 0.10f, 0.50f, 0.10f);

        glDisable(GL_LIGHTING);
        if(enteOscAturdido>0.0f) glColor3f(1.0f, 0.78f, 0.22f);
        else glColor3f(1.0f, 0.15f, 0.22f);
        glPushMatrix(); glTranslatef(-0.06f, 1.28f+osc, 0.15f); glutSolidSphere(0.032f, 10, 10); glPopMatrix();
        glPushMatrix(); glTranslatef( 0.06f, 1.28f+osc, 0.15f); glutSolidSphere(0.032f, 10, 10); glPopMatrix();
        glEnable(GL_LIGHTING);
    glPopMatrix();
}

//Dibuja el pasillo y cuarto oscuro con las 4 velas y el espejo
static void cuartoOscuro(void){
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

    //4 velas: inician apagadas hasta encenderlas con [O]
    for(int i=0; i<4; i++){
        float vx=velasPos[i][0];
        float vz=velasPos[i][1];
        material(0.26f, 0.20f, 0.34f, 0.46f, 0.36f, 0.58f, 0.12f, 0.10f, 0.16f, 12.0f);
        caja(vx, 0.26f, vz, 0.42f, 0.52f, 0.42f);
        material(0.62f, 0.54f, 0.48f, 0.90f, 0.82f, 0.74f, 0.12f, 0.12f, 0.10f, 10.0f);
        cilindro(vx, 0.70f, vz, 0.095f, 0.38f, 14);
        if(velasEncendidas[i]){
            flama(vx, 0.96f, vz);
        }
    }

    //4 pilares con simbolos 7003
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

    espejo(espejoFinalX, 1.95f, espejoFinalZ);
    rostroEnEspejo(espejoFinalX, 1.95f, espejoFinalZ);
    auraEspejo(espejoFinalX, 1.95f, espejoFinalZ);
    if(terceraPersonaActiva){
        cuerpoProtagonista3P(camX, 0.0f, camZ, rotCuerpo3P);
    }
    renderEnteOscuro();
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

//puerta trasera al siguiente cuarto (con vano negro al abrirse)
static void puertaSigui(float x, float y, float z){
    if(puertaTraseraAbierta){
        glDisable(GL_LIGHTING);
        glColor3f(0.02f, 0.02f, 0.03f);
        glBegin(GL_QUADS);
            glVertex3f(x-0.75f, y-1.21f, z+0.02f);
            glVertex3f(x+0.75f, y-1.21f, z+0.02f);
            glVertex3f(x+0.75f, y+1.21f, z+0.02f);
            glVertex3f(x-0.75f, y+1.21f, z+0.02f);
        glEnd();
        glEnable(GL_LIGHTING);
    }

    glPushMatrix();
        glTranslatef(x, y, z);
        if(puertaTraseraAbierta){
            glTranslatef(-0.85f, 0.0f, -0.65f);
            glRotatef(85.0f, 0.0f, 1.0f, 0.0f);
        }else{
            glRotatef(180.0f, 0.0f, 1.0f, 0.0f);
        }
        material(0.20f, 0.16f, 0.15f, 0.38f, 0.30f, 0.26f, 0.10f, 0.08f, 0.08f, 10.0f); caja(0.0f, 0.05f, -0.02f, 1.72f, 2.58f, 0.12f);
        material(0.28f, 0.23f, 0.20f, 0.50f, 0.42f, 0.36f, 0.10f, 0.08f, 0.08f, 10.0f); caja(0.0f, 0.0f, 0.0f, 1.50f, 2.42f, 0.10f);
        material(0.24f, 0.19f, 0.17f, 0.42f, 0.35f, 0.30f, 0.10f, 0.08f, 0.08f, 10.0f);
        caja(0.0f, 0.56f, 0.06f, 0.96f, 0.86f, 0.03f); caja(0.0f, -0.56f, 0.06f, 0.96f, 0.86f, 0.03f);
        material(0.52f, 0.38f, 0.12f, 0.84f, 0.62f, 0.20f, 0.20f, 0.20f, 0.12f, 16.0f); caja(0.56f, 0.22f, 0.115f, 0.10f, 0.06f, 0.02f);
        material(0.45f, 0.36f, 0.20f, 0.75f, 0.60f, 0.32f, 0.30f, 0.25f, 0.15f, 22.0f);
        glPushMatrix(); glTranslatef(0.56f, -0.15f, 0.105f); glutSolidSphere(0.075f, 14, 14); glPopMatrix();
    glPopMatrix();
}

//armando toda la sala de dia
static void sala(void){
    float yTecho=3.40f;
    mosaicoPiso(tamSala);
    material(0.32f, 0.26f, 0.42f, 0.54f, 0.46f, 0.70f, 0.06f, 0.06f, 0.08f, 8.0f);
    caja(0.0f, yTecho+0.05f, 0.0f, tamSala*2.0f, 0.10f, tamSala*2.0f);
    lamparatecho(0.0f, yTecho, 0.0f);

    //paredes (abierto para entrar)
    material(0.42f, 0.39f, 0.36f, 0.72f, 0.68f, 0.63f, 0.05f, 0.05f, 0.05f, 8.0f);
    caja(0.0f, 1.70f, -tamSala, tamSala*2.0f, 3.40f, 0.20f); 
    caja(-tamSala, 1.70f, 0.0f, 0.20f, 3.40f, tamSala*2.0f);
    caja(tamSala, 1.70f, 0.0f, 0.20f, 3.40f, tamSala*2.0f); 
    caja(-3.625f, 1.70f, tamSala, 5.55f, 3.40f, 0.20f);
    caja(3.625f, 1.70f, tamSala, 5.55f, 3.40f, 0.20f);
    caja(0.0f, 2.975f, tamSala, 1.70f, 0.85f, 0.20f);

    material(0.18f, 0.16f, 0.20f, 0.32f, 0.29f, 0.36f, 0.06f, 0.06f, 0.08f, 8.0f);
    caja(0.0f, 0.10f, -tamSala+0.12f, tamSala*2.0f, 0.20f, 0.08f); 
    caja(0.0f, 3.25f, -tamSala+0.12f, tamSala*2.0f, 0.22f, 0.10f);
    caja(-3.625f, 0.10f, tamSala-0.12f, 5.55f, 0.20f, 0.08f);
    caja(3.625f, 0.10f, tamSala-0.12f, 5.55f, 0.20f, 0.08f);
    caja(0.0f, 3.25f, tamSala-0.12f, tamSala*2.0f, 0.22f, 0.10f);

    //cortina y sofa cafe con almohadas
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

    //grieta negra pura en la pared izquierda
    grietaNegraEnPared();

    //velas con flama, florero y espejo ardiendo tras usar el Darkhold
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
    espejo(xConsola, 1.95f, -tamSala+0.16f);
    rostroEnEspejo(xConsola, 1.95f, -tamSala+0.16f);
    auraEspejo(xConsola, 1.95f, -tamSala+0.16f);

    //puerta prohibida con cadenas
    float xPuerta=3.6f, yPuerta=1.25f, zPuerta=-tamSala+0.14f;
    material(0.18f, 0.15f, 0.15f, 0.34f, 0.28f, 0.28f, 0.08f, 0.06f, 0.06f, 10.0f); 
    caja(xPuerta, yPuerta+0.05f, zPuerta-0.02f, 1.65f, 2.55f, 0.12f);
    material(0.26f, 0.21f, 0.21f, 0.48f, 0.40f, 0.40f, 0.08f, 0.06f, 0.06f, 10.0f); 
    caja(xPuerta, yPuerta, zPuerta, 1.45f, 2.40f, 0.10f);
    cerradura(xPuerta, yPuerta, zPuerta);

    //Puerta trasera, decoracion y ente que sale de la grieta
    puertaSigui(0.0f, 1.25f, tamSala-0.14f);
    cuadro(-2.5f, 2.05f, tamSala-0.13f, 180.0f);
    planta(2.6f, tamSala-0.55f); 
    planta(tamSala-0.55f, 1.8f);
    if(terceraPersonaActiva){
        cuerpoProtagonista3P(camX, 0.0f, camZ, rotCuerpo3P);
    }
    renderEnteGrieta();

}

//escena y texto
static void display(void){
    if(zonaActual==1) glClearColor(0.56f, 0.52f, 0.62f, 1.0f);
    else glClearColor(0.07f, 0.06f, 0.13f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
    glMatrixMode(GL_MODELVIEW); 
    glLoadIdentity();
    float shakeX=0.0f, shakeY=0.0f;
    if(shakeTimer>0.0f){
        shakeX=((float)(rand()%200-100)/100.0f)*shakeIntensidad;
        shakeY=((float)(rand()%200-100)/100.0f)*shakeIntensidad;
    }

    float angY=giroY*(PI/180.0f), angX=giroX*(PI/180.0f), dirX=-sinf(angY), dirZ=-cosf(angY);
    if(terceraPersonaActiva){
        float eyeX=camX - dirX*distCam3P + shakeX;
        float eyeY=camY + 0.45f - sinf(angX)*1.1f + shakeY;
        float eyeZ=camZ - dirZ*distCam3P;
        gluLookAt(eyeX, eyeY, eyeZ,
                  camX + dirX*1.2f, camY + 0.15f + sinf(angX)*1.2f, camZ + dirZ*1.2f,
                  0.0f, 1.0f, 0.0f);
    }else{
        gluLookAt(camX+shakeX, camY+shakeY, camZ,
                  camX+dirX*cosf(angX), camY+sinf(angX), camZ+dirZ*cosf(angX),
                  0.0f, 1.0f, 0.0f);
    }

    GLfloat spotDinamico[]={0.95f, 0.25f, 0.32f, 1.0f};
    if(auraDarkholdActiva || AuraRoja>0.0f){
        spotDinamico[0]=1.0f;
        spotDinamico[1]=0.06f;
        spotDinamico[2]=0.10f;
    }

    glLightfv(GL_LIGHT0, GL_POSITION, light_position);
    glLightfv(GL_LIGHT1, GL_POSITION, spot_position);
    glLightfv(GL_LIGHT1, GL_SPOT_DIRECTION, spot_direction);
    glLightfv(GL_LIGHT1, GL_DIFFUSE, spotDinamico);
    glLightf(GL_LIGHT1, GL_SPOT_CUTOFF, (auraDarkholdActiva || AuraRoja>0.0f) ? 62.0f : 38.0f);
    glLightf(GL_LIGHT1, GL_SPOT_EXPONENT, 8.0f);

    if(zonaActual==1){
        glDisable(GL_FOG);
        glClearColor(0.56f, 0.52f, 0.62f, 1.0f);
        glLightfv(GL_LIGHT0, GL_AMBIENT, light_ambient);
        glLightfv(GL_LIGHT0, GL_DIFFUSE, light_diffuse);
        glLightfv(GL_LIGHT0, GL_POSITION, light_position);
        sala();
    }else{
        GLfloat nocheAmb[]={0.18f, 0.16f, 0.26f, 1.0f};
        GLfloat nocheDif[]={0.42f, 0.36f, 0.54f, 1.0f};
        GLfloat colorNiebla[]={0.08f, 0.06f, 0.15f, 1.0f};
        GLfloat luzLinterna[]={camX, camY+1.1f, camZ, 1.0f};
        glClearColor(0.07f, 0.06f, 0.13f, 1.0f);
        glLightfv(GL_LIGHT0, GL_AMBIENT, nocheAmb);
        glLightfv(GL_LIGHT0, GL_DIFFUSE, nocheDif);
        glLightfv(GL_LIGHT0, GL_POSITION, luzLinterna);

        glEnable(GL_FOG);
        glFogi(GL_FOG_MODE, GL_EXP2);
        glFogfv(GL_FOG_COLOR, colorNiebla);
        glFogf(GL_FOG_DENSITY, 0.038f);
        cuartoOscuro();
        glDisable(GL_FOG);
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
            textodibujar(290.0f, (float)altoVentana-34.0f, colaAvisos.mensajes[colaAvisos.frente]);
        }
        glColor3f(0.84f, 0.82f, 0.90f);
        if(zonaActual==2){
            textodibujar(22.0f, 14.0f, "[WASD] Mover | [O] Vela / Clave | [N] Papel | [Espacio/R] Pausar");
        }else{
            textodibujar(22.0f, 14.0f, "[WASD] Mover | [F] Libro | [O] Papel/Codigo | [V] Entregar | [Espacio/R] Onda roja");
        }

        cajaDialog();
        dibujarHUD();
        paperPregunta();
        codeHoja();
        KeypadCode();
    
        glEnable(GL_DEPTH_TEST); 
        glEnable(GL_LIGHTING);
        glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
    glutSwapBuffers();
}

static void timerJuego(int valor){
    (void)valor;
    int redibujo=0;

    if(auraDarkholdActiva || AuraRoja>0.0f){
        faseAuraEspejo+=0.08f;
        if(AuraRoja>0.0f){
            AuraRoja-=0.016f;
            if(AuraRoja<0.0f) AuraRoja=0.0f;
        }
        redibujo=1;
    }

    if(shakeTimer>0.0f){
        shakeTimer-=0.016f;
        if(shakeTimer<0.0f) shakeTimer=0.0f;
        redibujo=1;
    }

    if(pulsoTimer>0.0f){
        pulsoTimer-=0.016f;
        radioOndaRoja+=0.26f;
        if(pulsoTimer<0.0f) pulsoTimer=0.0f;
        redibujo=1;
    }

    if(zonaActual==1){
        NodoProyectil *actual=listaProyectiles;
        while(actual!=NULL){
            if(actual->activo && actual->esEnteGrieta){
                if(actual->aturdidoTimer>0.0f){
                    actual->aturdidoTimer-=0.016f;
                    if(actual->aturdidoTimer<0.0f) actual->aturdidoTimer=0.0f;
                    redibujo=1;
                }else{
                    float rapidez=0.030f;
                    float dx=camX-actual->x;
                    float dz=camZ-actual->z;
                    float dist=sqrtf(dx*dx+dz*dz);
                    if(dist>0.001f){
                        actual->vx=(dx/dist)*rapidez;
                        actual->vz=(dz/dist)*rapidez;
                    }
                    actual->x+=actual->vx;
                    actual->z+=actual->vz;
                    actual->emergencia+=0.045f;
                    if(actual->emergencia>1.0f) actual->emergencia=1.0f;
                    actual->faseAnim+=0.22f;
                    redibujo=1;

                    if(dist<=0.75f){
                        actual->x=-2.85f;
                        actual->z=-tamSala+0.35f;
                        actual->aturdidoTimer=1.8f;
                        vidaJugador-=15;
                        if(vidaJugador<0) vidaJugador=0;
                        shakeTimer=0.40f;
                        shakeIntensidad=0.055f;
                        encolarAviso("El ente te alcanzo (-15 HP).");
                    }
                }
            }
            actual=actual->sig;
        }
    }else if(zonaActual==2 && enteOscActivo){
        if(keypadAbierto){
            redibujo=1;
        }else if(enteOscAturdido>0.0f){
            enteOscAturdido-=0.016f;
            if(enteOscAturdido<0.0f) enteOscAturdido=0.0f;
            redibujo=1;
        }else if(totalVelas>=2){
            float rapidez=0.005f + 0.003f*(float)(totalVelas-2);
            if(rapidez>0.011f) rapidez=0.011f;

            float dx=camX-enteOscX;
            float dz=camZ-enteOscZ;
            float dist=sqrtf(dx*dx+dz*dz);
            if(dist>0.001f){
                enteOscX+=(dx/dist)*rapidez;
                enteOscZ+=(dz/dist)*rapidez;
            }
            enteOscEmerg+=0.03f;
            if(enteOscEmerg>1.0f) enteOscEmerg=1.0f;
            enteOscFase+=0.11f;
            redibujo=1;

            if(dist<=0.72f){
                enteOscX=0.0f;
                enteOscZ=9.2f;
                enteOscAturdido=2.0f;
                vidaJugador-=10;
                if(vidaJugador<0) vidaJugador=0;
                shakeTimer=0.35f;
                shakeIntensidad=0.05f;
                encolarAviso("El ente te alcanzo (-10 HP).");
            }
        }
    }

    if(terceraPersonaActiva){
        balanceoPaso3P*=0.85f;
        if(fabsf(balanceoPaso3P)<0.01f) balanceoPaso3P=0.0f;
        redibujo=1;
    }

    if(redibujo) glutPostRedisplay();
    glutTimerFunc(16, timerJuego, 0);
}

//ajustar la vista al cambiar tam de ventana
static void reshape(int ancho, int alto){
    if(alto==0) alto=1;
    anchoVentana=ancho; 
    altoVentana=alto;
    glViewport(0, 0, ancho, alto);
    glMatrixMode(GL_PROJECTION); 
    glLoadIdentity();
    gluPerspective(58.0, (double)ancho/(double)alto, 0.1, 45.0);
    glMatrixMode(GL_MODELVIEW);
}

//Verifica si una posicion (x, z) choca con un muro 1 en matrizOscura
static int hayMuroOscuro(float x, float z){
    int col=(int)((x+OSC_TAM_BLOQUE*0.5f)/OSC_TAM_BLOQUE)+(OSC_COLS/2);
    int fila=(OSC_FILAS-1)-(int)(((z+3.6f)+OSC_TAM_BLOQUE*0.5f)/OSC_TAM_BLOQUE);
    if(fila<0 || fila>=OSC_FILAS || col<0 || col>=OSC_COLS) return 1;
    return (matrizOscura[fila][col]==1);
}

//interaccion en cuarto oscuro
static void inteRoomOscuro(void){
    float dxEsp=camX-espejoFinalX;
    float dzEsp=camZ-espejoFinalZ;
    float distEsp=sqrtf(dxEsp*dxEsp+dzEsp*dzEsp);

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

//teclado
static void keyboard(unsigned char tecla, int x, int y){
    (void)x; (void)y;
    if(hojaCodigoVisible){
        if(tecla=='c' || tecla=='C' || tecla==13 || tecla==10 || tecla==27){
            hojaCodigoVisible=0;
            dialogoActivo=0;
        }
        glutPostRedisplay();
        return;
    }

    if(keypadAbierto){
        if(tecla==27){
            keypadAbierto=0;
            modoKeypad7003=0;
            codigoIngresado[0]='\0';
        }
        glutPostRedisplay();
        return;
    }

    if(velaActiva>=0){
        if(tecla=='c' || tecla=='C' || tecla==27){
            velaActiva=-1;
            ultimoResultadoPregunta=0;
        }else if(tecla=='1' || tecla=='2' || tecla=='3'){
            int sel=tecla-'0';
            if(sel==preguntasVelas[velaActiva].respuestaCorrecta){
                int vIdx=velaActiva;
                velaActiva=-1;
                ultimoResultadoPregunta=0;
                encenderVela(vIdx);
            }else{
                ultimoResultadoPregunta=-1;
                encolarAviso("Respuesta incorrecta.");
            }
        }
        glutPostRedisplay();
        return;
    }

    if(papelActivo!=0){
        if(tecla=='c' || tecla=='C' || tecla==27){
            papelActivo=0;
            ultimoResultadoPregunta=0;
        }
        glutPostRedisplay();
        return;
    }

    float angY=giroY*(PI/180.0f), dirX=-sinf(angY), dirZ=-cosf(angY), ladoX=cosf(angY), ladoZ=-sinf(angY), vel=0.16f;
    float nx=camX, nz=camZ;

    switch(tecla){
        case 'w': case 'W': nx+=dirX*vel; nz+=dirZ*vel; break;
        case 's': case 'S': nx-=dirX*vel; nz-=dirZ*vel; break;
        case 'd': case 'D': nx+=ladoX*vel; nz+=ladoZ*vel; break;
        case 'a': case 'A': nx-=ladoX*vel; nz-=ladoZ*vel; break;
        case 'q': case 'Q': giroY+=3.5f; break;
        case 'e': case 'E': giroY-=3.5f; break;
        case 'r': case 'R':
        case ' ':
            PoderAct();
            break;
        case 'n': case 'N':
            if(papelCodigoEnInventario || zonaActual==2) hojaCodigoVisible=!hojaCodigoVisible;
            break;
        case 'v': case 'V':
            if(zonaActual==1 && monedas>=NUM_MONEDAS_META && !monedasEntregar &&
               estaFrenteAObjeto(-0.2f, -tamSala+0.16f, 3.2f)){
                monedasEntregar=1;
                monedas=0;
                papelCodigoEnInventario=1;
                hojaCodigoVisible=1;
                AuraRoja=3.5f;
                abrirDialogo("ESPEJO DE CENIZAS",
                             "Entregaste las monedas en el espejo.",
                             "El papel con el codigo esta en tu inventario.", 2);
                encolarAviso("Papel guardado en inventario.");
            }else if(zonaActual==1 && monedas>=NUM_MONEDAS_META && !monedasEntregar)
                encolarAviso("Colocate frente al espejo y pulsa [V].");
            break;
        case 'z': case 'Z': giroX+=2.5f; if(giroX>60.0f) giroX=60.0f; break;
        case 'x': case 'X': giroX-=2.5f; if(giroX<-60.0f) giroX=-60.0f; break;

        case 13: case 10:
            if(revelacionActiva) avanzarRev();
            else if(dialogoActivo) dialogoActivo=0;
            else desencolarAviso();
            break;

        case 'f': case 'F': {
            float dxL=camX-(-1.4f), dzL=camZ-(-1.0f);
            if(zonaActual==1 && !tieneDarkhold && sqrtf(dxL*dxL+dzL*dzL)<=2.4f){
                tieneDarkhold=1; rostroVisibleEspejo=1; cargarDarkhold();
                abrirDialogo("EL DARKHOLD",
                             "Abriste el libro y el espejo tiene vida.",
                             "Un reflejo te observa desde el cristal.", 0);
                encolarAviso("Darkhold obtenido.");
            }else if(zonaActual==2) inteRoomOscuro();
            else if(!tieneDarkhold) encolarAviso("Acercate a la mesita.");
            break;
        }
        case 'o': case 'O': {
            if(zonaActual==2){
                if(revelacionActiva) avanzarRev();
                else inteRoomOscuro();
                break;
            }

            if(estaFrenteAObjeto(0.0f, tamSala-0.14f, 3.0f)){
                if(puertaTraseraAbierta) iniciarCuartoOscuro();
                else{
                    modoKeypad7003=0;
                    codigoIngresado[0]='\0';
                    keypadAbierto=1;
                    encolarAviso("Ingresa el codigo.");
                }
                break;
            }

            if(!preguntaSalaResuelta){
                if(estaFrenteAObjeto(-5.45f, 1.9f, 3.2f)){ papelActivo=1; ultimoResultadoPregunta=0; }
                else encolarAviso("Ve frente al sofa de la sala.");
            }else if(!preguntaCortinaResuelta){
                if(estaFrenteAObjeto(-tamSala+0.13f, -3.5f, 3.0f)){ papelActivo=2; ultimoResultadoPregunta=0; }
                else encolarAviso("Ve frente a la cortina izquierda.");
            }else if(!preguntaCuadroResuelta){
                if(estaFrenteAObjeto(-2.5f, tamSala-0.13f, 3.0f)){ papelActivo=3; ultimoResultadoPregunta=0; }
                else encolarAviso("Ve frente al cuadro de la pared.");
            }else if(!preguntaCactusResuelta){
                if(estaFrenteAObjeto(2.6f, tamSala-0.55f, 3.2f) || estaFrenteAObjeto(tamSala-0.55f, 1.8f, 3.2f)){
                    papelActivo=4;
                    ultimoResultadoPregunta=0;
                }else encolarAviso("Ve frente al cactus.");
            }else if(monedas>=NUM_MONEDAS_META) encolarAviso("Ve al espejo y pulsa [V].");
            break;
        }
        case 'p': case 'P':
            if(zonaActual==1){
                if(!puertaTraseraAbierta) encolarAviso("Puerta cerrada.");
                else iniciarCuartoOscuro();
            }else{
                zonaActual=1; apilarZona(1);
                camX=0.0f; camZ=3.2f; giroY=0.0f; rotCuerpo3P=0.0f;
                activarGrieta(1);
                encolarAviso("El ente te espera en la sala.");
            }
            break;
        case 27: exit(0); break;
    }

    if(nx!=camX || nz!=camZ){
        float dx=nx-camX, dz=nz-camZ;
        float ang=atan2f(dx, dz)*(180.0f/PI);
        rotCuerpo3P=girarHaciaAngulo(rotCuerpo3P, ang, 18.0f);
        pasoAnim3P+=0.35f;
        balanceoPaso3P=sinf(pasoAnim3P);
    }

    if(zonaActual==1){
        if(puertaTraseraAbierta && nz>=tamSala-0.65f && fabsf(nx)<=0.95f){
            iniciarCuartoOscuro();
            glutPostRedisplay();
            return;
        }
        if(nx<-tamSala+0.5f) nx=-tamSala+0.5f;
        if(nx>tamSala-0.5f) nx=tamSala-0.5f;
        if(nz<-tamSala+0.5f) nz=-tamSala+0.5f;
        if(nz>tamSala-0.5f) nz=tamSala-0.5f;
        camX=nx; camZ=nz;
    }else if(!hayMuroOscuro(nx, nz)){
        camX=nx; camZ=nz;
    }

    if(zonaActual==1 && tieneDarkhold && !pistaEspejoDada){
        float dxE=camX-(-0.2f), dzE=camZ-(-tamSala+0.16f);
        if(sqrtf(dxE*dxE+dzE*dzE)<=2.5f){
            pistaEspejoDada=1;
            abrirDialogo("ESPEJO DE CENIZAS",
                         "Alguien te encerro aqui hace tiempo.",
                         "¿En donde descansarias?.", 0);
            encolarAviso("Pista en el sofa de la sala.");
        }
    }
    glutPostRedisplay();
}

//controles con flechas 
static void specialKeys(int key, int x, int y){
    (void)x; (void)y;
    if(key==GLUT_KEY_RIGHT) giroY-=5.0f;
    else if(key==GLUT_KEY_LEFT) giroY+=5.0f;
    else if(key==GLUT_KEY_UP) giroX+=5.0f;
    else if(key==GLUT_KEY_DOWN) giroX-=5.0f;

    if(giroX>60.0f) giroX=60.0f;
    if(giroX<-60.0f) giroX=-60.0f;
    glutPostRedisplay();
}

static void validarClaveKeypad(void){
    if(modoKeypad7003){
        if(strcmp(codigoIngresado, "7003")==0){
            espejoListo=1;
            altarLiberado=1;
            enteOscActivo=0;
            rostroVisibleEspejo=1;
            auraDarkholdActiva=1;
            AuraRoja=4.5f;
            shakeTimer=0.70f;
            shakeIntensidad=0.06f;
            keypadAbierto=0;
            modoKeypad7003=0;
            codigoIngresado[0]='\0';
            revelacionActiva=1;
            pasoRevelacion=0;
            avanzarRev();
            encolarAviso("Clave 7003 aceptada: revelacion iniciada.");
        }else{
            codigoIngresado[0]='\0';
            encolarAviso("Clave incorrecta.");
        }
        return;
    }

    if(strcmp(codigoIngresado, "3007")==0){
        puertaTraseraAbierta=1;
        keypadAbierto=0;
        codigoIngresado[0]='\0';
        activarGrieta(0);
        encolarAviso("Puerta abierta! El ente sale de la grieta.");
    }else{
        codigoIngresado[0]='\0';
        encolarAviso("Codigo incorrecto.");
    }
}

static void manejarClicKeypad(float fx, float my){
    float cx=(float)anchoVentana*0.5f;
    float cy=(float)altoVentana*0.5f;
    float panelW=360.0f, panelH=420.0f;
    float px=cx-panelW*0.5f, py=cy-panelH*0.5f;

    float bx=px+panelW-44.0f, by=py+panelH-44.0f, bw=34.0f, bh=34.0f;
    if(fx>=bx && fx<=bx+bw && my>=by && my<=by+bh){
        keypadAbierto=0;
        modoKeypad7003=0;
        codigoIngresado[0]='\0';
        return;
    }

    float kx=px+72.0f, ky=py+26.0f, kw=216.0f, kh=355.0f;
    float dispY=ky+kh-76.0f, dispH=42.0f;
    float btnW=54.0f, btnH=44.0f, sepX=12.0f, sepY=10.0f;
    float startX=kx+15.0f;
    float startY=dispY-btnH-18.0f;

    const char *teclas[4][3]={
        {"1", "2", "3"},
        {"4", "5", "6"},
        {"7", "8", "9"},
        {"C", "0", "*"}
    };

    for(int fila=0; fila<4; fila++){
        for(int col=0; col<3; col++){
            float tx=startX+col*(btnW+sepX);
            float ty=startY-fila*(btnH+sepY);
            if(fx>=tx && fx<=tx+btnW && my>=ty && my<=ty+btnH){
                const char *tk=teclas[fila][col];
                if(tk[0]=='C'){
                    codigoIngresado[0]='\0';
                    encolarAviso("Codigo limpiado.");
                }else if(tk[0]=='*'){
                    validarClaveKeypad();
                }else{
                    int len=(int)strlen(codigoIngresado);
                    if(len<4){
                        codigoIngresado[len]=tk[0];
                        codigoIngresado[len+1]='\0';
                        if((modoKeypad7003 && strcmp(codigoIngresado, "7003")==0) ||
                           (!modoKeypad7003 && strcmp(codigoIngresado, "3007")==0)){
                            validarClaveKeypad();
                        }
                    }
                }
                return;
            }
        }
    }
}

static void mouse(int boton, int estado, int x, int y){
    if(boton==GLUT_LEFT_BUTTON){
        if(estado==GLUT_DOWN){
            float my=(float)(altoVentana-y);
            float fx=(float)x;

            if(hojaCodigoVisible){
                float hw=320.0f, hh=380.0f;
                float hx=((float)anchoVentana-hw)*0.5f;
                float hy=((float)altoVentana-hh)*0.5f + 16.0f;
                float bx=hx+hw-38.0f, by=hy+hh-42.0f, bw=28.0f, bh=28.0f;
                if(fx>=bx && fx<=bx+bw && my>=by && my<=by+bh){
                    hojaCodigoVisible=0;
                }
                glutPostRedisplay();
                return;
            }

            if(keypadAbierto){
                manejarClicKeypad(fx, my);
                glutPostRedisplay();
                return;
            }

            float casTam=28.0f, sep=4.0f, pad=6.0f;
            float panelW=pad*2.0f + 5.0f*casTam + 4.0f*sep;
            float panelH=pad*2.0f + casTam;
            float panelX=(float)anchoVentana - panelW - 14.0f;
            float panelY=(float)altoVentana - panelH - 14.0f;
            float gridX=panelX+pad;
            float filaY=panelY+pad;

            if(fx>=gridX && fx<=gridX+casTam && my>=filaY && my<=filaY+casTam){
                DarkholEnIvent();
                glutPostRedisplay();
                return;
            }

            float cas5X=gridX+4.0f*(casTam+sep);
            if(papelCodigoEnInventario && fx>=cas5X && fx<=cas5X+casTam && my>=filaY && my<=filaY+casTam){
                hojaCodigoVisible=!hojaCodigoVisible;
                glutPostRedisplay();
                return;
            }

            NodoPregunta *nodo=preguntaActiva();
            if(nodo!=NULL){
                float px=(float)anchoVentana*0.14f;
                float py=(float)altoVentana*0.28f;
                float pw=(float)anchoVentana*0.66f;
                float ph=(float)altoVentana*0.50f;
                float opX=px+28.0f, opW=pw-56.0f, opH=38.0f;

                for(int i=0; i<MAX_OPCIONES; i++){
                    float opY=py+ph-125.0f-(float)i*50.0f;
                    if(fx>=opX && fx<=opX+opW && my>=opY && my<=opY+opH){
                        int elegida=i+1;
                        if(elegida==nodo->respuestaCorrecta){
                            if(zonaActual==2 && velaActiva>=0 && velaActiva<4){
                                int vIdx=velaActiva;
                                velaActiva=-1;
                                ultimoResultadoPregunta=0;
                                encenderVela(vIdx);
                            }else{
                                int etapa=0;
                                if(papelActivo==1 && !preguntaSalaResuelta){
                                    preguntaSalaResuelta=1;
                                    etapa=1;
                                }else if(papelActivo==2 && !preguntaCortinaResuelta){
                                    preguntaCortinaResuelta=1;
                                    etapa=2;
                                }else if(papelActivo==3 && !preguntaCuadroResuelta){
                                    preguntaCuadroResuelta=1;
                                    etapa=3;
                                }else if(papelActivo==4 && !preguntaCactusResuelta){
                                    preguntaCactusResuelta=1;
                                    etapa=4;
                                }
                                if(etapa>0){
                                    monedas++;
                                    nivelGrietaVisual++;
                                    papelActivo=0;
                                    ultimoResultadoPregunta=0;
                                    ActExpEspej();
                                    historyPregunta(etapa);
                                }
                            }
                        }else{
                            ultimoResultadoPregunta=-1;
                            encolarAviso("Respuesta incorrecta.");
                        }
                        glutPostRedisplay();
                        return;
                    }
                }
            }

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
    glEnable(GL_LIGHTING); glEnable(GL_LIGHT0); glEnable(GL_LIGHT1);
    glLightfv(GL_LIGHT0, GL_AMBIENT, light_ambient);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, light_diffuse);
    glLightfv(GL_LIGHT0, GL_SPECULAR, light_specular);
    glLightfv(GL_LIGHT1, GL_AMBIENT, spot_ambient);
    glLightfv(GL_LIGHT1, GL_DIFFUSE, spot_diffuse);
    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutKeyboardFunc(keyboard); 
    glutSpecialFunc(specialKeys);
    glutMouseFunc(mouse);
    glutMotionFunc(mouseMov);
    glutTimerFunc(16, timerJuego, 0);
    apilarZona(1);
    encolarAviso("Puerta principal PROHIBIDA.");
    glutMainLoop();
    return 0;
}
