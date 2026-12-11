#include <GL/glut.h>
#include <math.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "protagonista.h"
#include "cierre_final.h"
#include "cuarto_oscuro.h"

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#define PI 3.14159265f
#define MAX_COLA 10
#define MAX_PILA 12
#define MAX_USOS_DARKHOLD 3
#define MAX_OPCIONES 3
#define NUM_MONEDAS_META 4
#define MAX_NODOS_GRAFO 16
#define TEX_PROC_W 64
#define TEX_PROC_H 64

//cola circular FIFO para administrar avisos rapidos en pantalla
typedef struct{
    char mensajes[MAX_COLA][120];
    int frente, final, total;
}ColaAvisos;

//pila LIFO para registrar el historial de zonas recorridas
typedef struct{
    int datos[MAX_PILA];
    int tope;
}PilaPasos;

//pila LIFO que controla las 3 cargas permitidas del Darkhold
typedef struct{
    int cargas[MAX_USOS_DARKHOLD];
    int tope;
}PilaDarkhold;

//lista simplemente enlazada para encadenar los capitulos de la narrativa
typedef struct NodoHistoria{
    char capitulo[56];
    char linea1[115];
    char linea2[115];
    struct NodoHistoria *sig;
}NodoHistoria;

//lista dinamica de entidades activas en la escena principal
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

//arbol ternario de preguntas tecnicas de OpenGL ubicadas en la sala
typedef struct NodoPregunta{
    char titulo[64];
    char pregunta[165];
    char opciones[MAX_OPCIONES][90];
    int respuestaCorrecta;
    struct NodoPregunta *izq;
    struct NodoPregunta *der;
    struct NodoPregunta *extra;
}NodoPregunta;

//grafo de rutas de navegacion entre puntos clave de la sala y el cuarto oscuro
typedef struct{
    int id;
    char nombre[28];
    int zona; //1 sala principal, 2 cuarto oscuro
    float x, z;
}NodoRuta;

typedef struct{
    int numNodos;
    NodoRuta nodos[MAX_NODOS_GRAFO];
    float adyacencia[MAX_NODOS_GRAFO][MAX_NODOS_GRAFO]; //0 sin arista, >0 distancia
}GrafoRutas;

//posicion y giro de la camara en la sala
float camX=0.0f, camY=1.45f, camZ=3.2f;
float giroY=0.0f, giroX=0.0f;
float tamSala=6.4f;
int anchoVentana=1024, altoVentana=640;
int zonaActual=1; //1 sala principal, 2 pasillo y cuarto oscuro
int juegoPausado=0; //0 jugando, 1 pausado con [P]
int mousePresionadoJuego=0, prevMouseXJuego=0, prevMouseYJuego=0;

//vida, energia, cierre y efectos en pantalla
int vidaJugador=100; //Es la salud (HP) de la barra roja
int maxvidaJugador=100;
int vidasJugador=2; //Son las vidas
int maxVidasJugador=2;
int librosJugador=3; //libros jugador--- vida intelectual
int maxLibrosJugador=3;//Representa la cordura o resistencia mental frente a los acertijos y al libro maldito.
int energiaJugador=100; //Es la energía (EN) para usar el Darkhold no exceder el uso
int maxEnergiaJugador=100;
int juegoTerminado=0; //0 jugando, 1 gano, -1 murio
int pantallaGanastePaso=0; //1 caen cadenas, 2 imagen final y botones
float caidaCadenasGanaste=0.0f;
float shakeTimer=0.0f;
float shakeIntensidad=0.0f;
float AuraRoja=0.0f;
int auraDarkholdActiva=0;
float faseAuraEspejo=0.0f;
float pulsoTimer=0.0f;
float radioOndaRoja=0.0f;

//texturas: cinematica final y textura procedural del piso de la sala
GLuint texLiberacion=0;
int texLiberacionCargada=0;
GLuint texProceduralPiso=0;
int texProceduralCargada=0;

//grafo de navegacion activo en la partida
GrafoRutas grafoRutas;
int nodoActualJugador=0;
int nodoObjetivoJugador=2;

//estados de objetos, espejo, notas y puertas
int tieneDarkhold=0;
int tieneLlave=0;
int puertaProhibidaAbierta=0;
int rostroVisibleEspejo=0;
int pistaEspejoDada=0;
int usosDarkhold=0;
int monedas=0;
int nivelGrietaVisual=0;
int monedasEntregar=0;
int papelCodigoEnInventario=0;
int papelOscuroEnInventario=0;
int hojaCodigoVisible=0;
int keypadAbierto=0;
int modoKeypad7003=0;
char codigoIngresado[8]="";
int puertaTraseraAbierta=0;
int puertaOscuraAbierta=0;
char pistaDarkholdTexto[120]="";
float pistaDarkholdTimer=0.0f;

//velas, marcas y persecucion en el cuarto oscuro (logica en cuarto_oscuro.c)
int velasEncendidas[4]={0, 0, 0, 0};
int velaRojaDarkhold[4]={0, 0, 0, 0};
int totalVelas=0;
int velaActiva=-1;
int simbolosVistos[4]={0, 0, 0, 0};
int totalSimbolos=0;
int enteOscActivo=0;
float enteOscX=0.0f, enteOscZ=9.2f, enteOscEmerg=0.0f, enteOscFase=0.0f, enteOscAturdido=0.0f;
int espejoListo=0;
int altarLiberado=0;
int revelacionActiva=0;
int pasoRevelacion=0; //0 inactiva, 1-3 dialogo, 4 clic realidad, 5 llave y salida
int esperarClicRealidad=0;
float animLlaveEpica=0.0f;
int enteOscSalaActivo=0;
float enteOscSalaX=-3.2f, enteOscSalaZ=2.6f, enteOscSalaFase=0.0f, enteOscSalaAturdido=0.0f;
void ActExpEspej(void);
int aceptacionActiva=0;
int terceraPersonaActiva=0;
float distCam3P=2.2f;
float rotCuerpo3P=180.0f;
float pasoAnim3P=0.0f;
float balanceoPaso3P=0.0f;

void material(float ar, float ag, float ab, float dr, float dg, float db, float sr, float sg, float sb, float brillo);
void caja(float x, float y, float z, float ancho, float alto, float prof);
void abrirDialogo(const char *titulo, const char *t1, const char *t2, int modoRetrato);
void encolarAviso(const char *texto);

//cuadro de dialogo inferior
int dialogoActivo=0;
char dialogoTitulo[64]="";
char dialogoTexto1[120]="";
char dialogoTexto2[120]="";
int dialogoModoRetrato=0;

//preguntas de la sala principal
int papelActivo=0;
int preguntaSalaResuelta=0;
int preguntaCortinaResuelta=0;
int preguntaCuadroResuelta=0;
int preguntaCactusResuelta=0;
int ultimoResultadoPregunta=0;

//estructuras de la partida
ColaAvisos colaAvisos={{""}, 0, -1, 0};
PilaPasos pilaZonas={{0}, -1};
PilaDarkhold pilaDarkhold={{0}, -1};
NodoHistoria *listaHistoria=NULL;
NodoProyectil *listaProyectiles=NULL;

NodoPregunta preguntaCactus={
    "NOTA JUNTO AL CACTUS",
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

NodoPregunta preguntaCuadro={
    "NOTA TRAS EL CUADRO",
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

NodoPregunta preguntaCortina={
    "NOTA EN LA CORTINA",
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

NodoPregunta preguntaSala={
    "NOTA SOBRE EL SOFA",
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
NodoPregunta preguntasVelas[4]={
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
        "VELA II",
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
        "VELA III",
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
        "VELA IV",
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

//luces propias de la sala (puntual superior + spotlight carmesi sobre el espejo)
const GLfloat sala_light_position[]={0.0f, 2.65f, 0.0f, 1.0f};
const GLfloat sala_light_ambient[]={0.25f, 0.22f, 0.24f, 1.0f};
const GLfloat sala_light_diffuse[]={0.56f, 0.50f, 0.44f, 1.0f};
const GLfloat sala_light_specular[]={0.16f, 0.14f, 0.12f, 1.0f};

const GLfloat spot_position[]={-0.2f, 2.75f, -4.8f, 1.0f};
const GLfloat spot_direction[]={0.0f, -0.35f, -0.93f};
const GLfloat spot_diffuse[]={0.95f, 0.25f, 0.32f, 1.0f};
const GLfloat spot_ambient[]={0.12f, 0.04f, 0.06f, 1.0f};

const GLfloat mat_foco_ambient[]={0.95f, 0.85f, 0.58f, 1.0f};
const GLfloat mat_foco_diffuse[]={1.00f, 0.94f, 0.72f, 1.0f};
const GLfloat mat_foco_specular[]={0.45f, 0.40f, 0.28f, 1.0f};
const GLfloat mat_foco_shininess[]={28.0f};

extern void dibujarRostroVillanoEspejo(void);
extern void establecerExpresionVillanoEspejo(int exp);

//agrega un nodo al grafo de rutas de navegacion
void agregarNodoGrafo(int id, const char *nombre, int zona, float x, float z){
    if(id<0 || id>=MAX_NODOS_GRAFO) return;
    grafoRutas.nodos[id].id=id;
    snprintf(grafoRutas.nodos[id].nombre, sizeof(grafoRutas.nodos[id].nombre), "%s", nombre);
    grafoRutas.nodos[id].zona=zona;
    grafoRutas.nodos[id].x=x;
    grafoRutas.nodos[id].z=z;
    if(id+1>grafoRutas.numNodos) grafoRutas.numNodos=id+1;
}

//conecta dos nodos no dirigidos calculando su distancia euclidiana
void conectarNodosGrafo(int a, int b){
    if(a<0 || b<0 || a>=grafoRutas.numNodos || b>=grafoRutas.numNodos) return;
    float dx=grafoRutas.nodos[a].x - grafoRutas.nodos[b].x;
    float dz=grafoRutas.nodos[a].z - grafoRutas.nodos[b].z;
    float dist=sqrtf(dx*dx+dz*dz);
    if(dist<0.01f) dist=0.01f;
    grafoRutas.adyacencia[a][b]=dist;
    grafoRutas.adyacencia[b][a]=dist;
}

//inicializa los puntos clave y aristas del mapa en sala y cuarto oscuro
void inicializarGrafoRutas(void){
    grafoRutas.numNodos=0;
    for(int i=0; i<MAX_NODOS_GRAFO; i++){
        for(int j=0; j<MAX_NODOS_GRAFO; j++){
            grafoRutas.adyacencia[i][j]=0.0f;
        }
    }

    //nodos zona 1 (sala principal)
    agregarNodoGrafo(0, "Centro Sala",     1,  0.0f,  1.2f);
    agregarNodoGrafo(1, "Mesita Darkhold", 1, -1.4f, -1.0f);
    agregarNodoGrafo(2, "Espejo Cenizas",  1, -0.2f, -4.8f);
    agregarNodoGrafo(3, "Sofa",            1, -4.2f,  1.9f);
    agregarNodoGrafo(4, "Cortina",         1, -4.8f, -3.5f);
    agregarNodoGrafo(5, "Cuadro",          1, -2.5f,  4.8f);
    agregarNodoGrafo(6, "Cactus",          1,  2.6f,  4.6f);
    agregarNodoGrafo(7, "Puerta Trasera",  1,  0.0f,  5.2f);
    agregarNodoGrafo(8, "Puerta Sellada",  1,  3.6f, -4.8f);

    //nodos zona 2 (pasillo y cuarto oscuro)
    agregarNodoGrafo(9,  "Entrada Oscura", 2,  0.0f, 11.6f);
    agregarNodoGrafo(10, "Vela I",         2,  0.0f,  9.2f);
    agregarNodoGrafo(11, "Vela II",        2, -2.4f,  5.4f);
    agregarNodoGrafo(12, "Vela III",       2,  2.4f,  5.4f);
    agregarNodoGrafo(13, "Vela IV",        2,  0.0f,  1.6f);
    agregarNodoGrafo(14, "Espejo Final",   2,  0.0f, -2.4f);

    //aristas sala principal
    conectarNodosGrafo(0, 1);
    conectarNodosGrafo(0, 3);
    conectarNodosGrafo(0, 5);
    conectarNodosGrafo(0, 6);
    conectarNodosGrafo(0, 7);
    conectarNodosGrafo(1, 2);
    conectarNodosGrafo(1, 4);
    conectarNodosGrafo(1, 8);
    conectarNodosGrafo(3, 4);
    conectarNodosGrafo(5, 7);
    conectarNodosGrafo(6, 7);
    conectarNodosGrafo(2, 8);

    //aristas cuarto oscuro
    conectarNodosGrafo(9, 10);
    conectarNodosGrafo(10, 11);
    conectarNodosGrafo(10, 12);
    conectarNodosGrafo(11, 13);
    conectarNodosGrafo(12, 13);
    conectarNodosGrafo(13, 14);
}

//devuelve el nodo del grafo mas cercano a una coordenada (x, z) en la zona dada
int nodoCercanoGrafo(int zona, float x, float z){
    int mejor=-1;
    float mejorDist=1e9f;
    for(int i=0; i<grafoRutas.numNodos; i++){
        if(grafoRutas.nodos[i].zona!=zona) continue;
        float dx=grafoRutas.nodos[i].x - x;
        float dz=grafoRutas.nodos[i].z - z;
        float d=dx*dx+dz*dz;
        if(d<mejorDist){
            mejorDist=d;
            mejor=i;
        }
    }
    return mejor;
}

//calcula el siguiente nodo en la ruta mas corta (Dijkstra) desde origen hacia destino
int siguienteNodoRutaGrafo(int origen, int destino){
    int n=grafoRutas.numNodos;
    if(origen<0 || destino<0 || origen>=n || destino>=n || origen==destino) return destino;

    float dist[MAX_NODOS_GRAFO];
    int previo[MAX_NODOS_GRAFO];
    int visitado[MAX_NODOS_GRAFO];

    for(int i=0; i<n; i++){
        dist[i]=1e9f;
        previo[i]=-1;
        visitado[i]=0;
    }
    dist[origen]=0.0f;

    //relaja distancias minimas nodo por nodo
    for(int paso=0; paso<n; paso++){
        int u=-1;
        float mejor=1e9f;
        for(int i=0; i<n; i++){
            if(!visitado[i] && dist[i]<mejor){
                mejor=dist[i];
                u=i;
            }
        }
        if(u==-1 || u==destino) break;
        visitado[u]=1;

        for(int v=0; v<n; v++){
            float peso=grafoRutas.adyacencia[u][v];
            if(!visitado[v] && peso>0.0f && dist[u]+peso<dist[v]){
                dist[v]=dist[u]+peso;
                previo[v]=u;
            }
        }
    }

    //reconstruye el camino hacia atras para devolver el primer salto inmediato
    if(previo[destino]==-1) return destino;
    int actual=destino;
    while(previo[actual]!=-1 && previo[actual]!=origen){
        actual=previo[actual];
    }
    return actual;
}

//actualiza el nodo actual y el siguiente objetivo del jugador en el grafo
void actualizarRutaJugadorGrafo(void){
    nodoActualJugador=nodoCercanoGrafo(zonaActual, camX, camZ);
    if(zonaActual==1){
        if(!tieneDarkhold) nodoObjetivoJugador=1;
        else if(!preguntaSalaResuelta) nodoObjetivoJugador=3;
        else if(!preguntaCortinaResuelta) nodoObjetivoJugador=4;
        else if(!preguntaCuadroResuelta) nodoObjetivoJugador=5;
        else if(!preguntaCactusResuelta) nodoObjetivoJugador=6;
        else if(monedas>=NUM_MONEDAS_META && !monedasEntregar) nodoObjetivoJugador=2;
        else if(papelCodigoEnInventario && !puertaTraseraAbierta) nodoObjetivoJugador=7;
        else if(tieneLlave) nodoObjetivoJugador=8;
        else nodoObjetivoJugador=7;
    }else{
        if(totalVelas<4){
            int mejorVela=10;
            for(int i=0; i<4; i++){
                if(!velasEncendidas[i]){
                    mejorVela=10+i;
                    break;
                }
            }
            nodoObjetivoJugador=mejorVela;
        }else if(!espejoListo || !altarLiberado){
            nodoObjetivoJugador=14;
        }else{
            nodoObjetivoJugador=9;
        }
    }
}

//genera textura procedural en memoria para modular piso y muros de la sala
void cargarTexturaProcedural(void){
    if(texProceduralCargada) return;
    GLubyte imagen[TEX_PROC_H][TEX_PROC_W][3];

    //sintetiza patron de loseta con borde biselado y vetas diagonales
    for(int i=0; i<TEX_PROC_H; i++){
        for(int j=0; j<TEX_PROC_W; j++){
            int borde=(i<2 || j<2 || i>=TEX_PROC_H-2 || j>=TEX_PROC_W-2);
            int veta=(((i*3 + j*5) & 0x10) != 0);
            if(borde){
                imagen[i][j][0]=168;
                imagen[i][j][1]=162;
                imagen[i][j][2]=176;
            }else if(veta){
                imagen[i][j][0]=238;
                imagen[i][j][1]=232;
                imagen[i][j][2]=242;
            }else{
                imagen[i][j][0]=216;
                imagen[i][j][1]=210;
                imagen[i][j][2]=222;
            }
        }
    }

    glGenTextures(1, &texProceduralPiso);
    glBindTexture(GL_TEXTURE_2D, texProceduralPiso);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, TEX_PROC_W, TEX_PROC_H, 0,
                 GL_RGB, GL_UNSIGNED_BYTE, imagen);
    texProceduralCargada=1;
}

//carga la textura png de la cinematica final
void cargarTexturaLiberacion(void){
    if(texLiberacionCargada) return;
    int w=0, h=0, canales=0;
    //invierte eje vertical para alinear el origen UV de OpenGL con stb_image
    stbi_set_flip_vertically_on_load(1);
    unsigned char *data=stbi_load("assets/cinematica/liberacion.png", &w, &h, &canales, 3);
    if(!data){
        data=stbi_load("../assets/cinematica/liberacion.png", &w, &h, &canales, 3);
    }
    if(!data){
        data=stbi_load("liberacion.png", &w, &h, &canales, 3);
    }
    if(data){
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        glGenTextures(1, &texLiberacion);
        glBindTexture(GL_TEXTURE_2D, texLiberacion);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, w, h, 0, GL_RGB, GL_UNSIGNED_BYTE, data);
        stbi_image_free(data);
        texLiberacionCargada=1;
    }
}

//libera memoria dinamica y elimina texturas al cerrar o reiniciar
void liberarMemoria(void){
    NodoHistoria *h=listaHistoria;
    while(h!=NULL){
        NodoHistoria *sig=h->sig;
        free(h);
        h=sig;
    }
    listaHistoria=NULL;

    NodoProyectil *p=listaProyectiles;
    while(p!=NULL){
        NodoProyectil *sig=p->sig;
        free(p);
        p=sig;
    }
    listaProyectiles=NULL;

    if(texLiberacionCargada && texLiberacion!=0){
        glDeleteTextures(1, &texLiberacion);
        texLiberacion=0;
        texLiberacionCargada=0;
    }
    if(texProceduralCargada && texProceduralPiso!=0){
        glDeleteTextures(1, &texProceduralPiso);
        texProceduralPiso=0;
        texProceduralCargada=0;
    }
    liberarTexturasCuartoOscuro();
}

//apila el identificador de la zona visitada
void apilarZona(int zona){
    if(pilaZonas.tope<MAX_PILA-1){
        pilaZonas.tope++;
        pilaZonas.datos[pilaZonas.tope]=zona;
    }
}

//guarda un aviso corto en la cola para mostrarlo arriba
void encolarAviso(const char *texto){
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

//elimina el aviso actual del frente de la cola si existe alguno pendiente
void desencolarAviso(void){
    if(colaAvisos.total>0){
        colaAvisos.frente=(colaAvisos.frente+1)%MAX_COLA;
        colaAvisos.total--;
    }
}

//restablece todo al inicio de la partida
void reiniciarJuego(void){
    NodoHistoria *h=listaHistoria;
    while(h!=NULL){
        NodoHistoria *sig=h->sig;
        free(h);
        h=sig;
    }
    listaHistoria=NULL;

    NodoProyectil *p=listaProyectiles;
    while(p!=NULL){
        NodoProyectil *sig=p->sig;
        free(p);
        p=sig;
    }
    listaProyectiles=NULL;
    colaAvisos.frente=0;
    colaAvisos.final=-1;
    colaAvisos.total=0;
    pilaZonas.tope=-1;
    pilaDarkhold.tope=-1;
    camX=0.0f; camY=1.45f; camZ=3.2f;
    giroY=0.0f; giroX=0.0f;
    zonaActual=1;
    juegoPausado=0;
    mousePresionadoJuego=0; prevMouseXJuego=0; prevMouseYJuego=0;

    vidaJugador=maxvidaJugador;
    vidasJugador=maxVidasJugador;
    librosJugador=maxLibrosJugador;
    energiaJugador=maxEnergiaJugador;
    juegoTerminado=0;
    pantallaGanastePaso=0;
    caidaCadenasGanaste=0.0f;
    shakeTimer=0.0f;
    shakeIntensidad=0.0f;
    AuraRoja=0.0f;
    auraDarkholdActiva=0;
    faseAuraEspejo=0.0f;
    pulsoTimer=0.0f;
    radioOndaRoja=0.0f;

    tieneDarkhold=0;
    tieneLlave=0;
    puertaProhibidaAbierta=0;
    rostroVisibleEspejo=0;
    pistaEspejoDada=0;
    usosDarkhold=0;
    monedas=0;
    nivelGrietaVisual=0;
    monedasEntregar=0;
    papelCodigoEnInventario=0;
    papelOscuroEnInventario=0;
    hojaCodigoVisible=0;
    keypadAbierto=0;
    modoKeypad7003=0;
    codigoIngresado[0]='\0';
    puertaTraseraAbierta=0;
    puertaOscuraAbierta=0;
    pistaDarkholdTexto[0]='\0';
    pistaDarkholdTimer=0.0f;

    for(int i=0; i<4; i++){
        velasEncendidas[i]=0;
        velaRojaDarkhold[i]=0;
        simbolosVistos[i]=0;
    }
    totalVelas=0;
    velaActiva=-1;
    totalSimbolos=0;
    enteOscActivo=0;
    enteOscX=0.0f; enteOscZ=9.2f; enteOscEmerg=0.0f; enteOscFase=0.0f; enteOscAturdido=0.0f;
    espejoListo=0;
    altarLiberado=0;
    revelacionActiva=0;
    pasoRevelacion=0;
    esperarClicRealidad=0;
    animLlaveEpica=0.0f;
    enteOscSalaActivo=0;
    enteOscSalaX=-3.2f; enteOscSalaZ=2.6f; enteOscSalaFase=0.0f; enteOscSalaAturdido=0.0f;
    aceptacionActiva=0;
    terceraPersonaActiva=0;
    rotCuerpo3P=180.0f;
    pasoAnim3P=0.0f;
    balanceoPaso3P=0.0f;
    dialogoActivo=0;
    dialogoTitulo[0]='\0';
    dialogoTexto1[0]='\0';
    dialogoTexto2[0]='\0';
    dialogoModoRetrato=0;
    papelActivo=0;
    preguntaSalaResuelta=0;
    preguntaCortinaResuelta=0;
    preguntaCuadroResuelta=0;
    preguntaCactusResuelta=0;
    ultimoResultadoPregunta=0;

    initCierre();
    actualizarRutaJugadorGrafo();
    apilarZona(1);
    encolarAviso("Todo volvio al inicio. La puerta del fondo sigue sellada.");
}

//muestra un cuadro de dialogo en la parte inferior de la pantalla
void abrirDialogo(const char *titulo, const char *t1, const char *t2, int modoRetrato){
    snprintf(dialogoTitulo, sizeof(dialogoTitulo), "%s", titulo);
    snprintf(dialogoTexto1, sizeof(dialogoTexto1), "%s", t1);
    snprintf(dialogoTexto2, sizeof(dialogoTexto2), "%s", t2);
    dialogoModoRetrato=modoRetrato;
    dialogoActivo=1;
}

//cambia la expresion del rostro en el espejo segun el momento
void ActExpEspej(void){
    if(!rostroVisibleEspejo) return;
    if(revelacionActiva){
        if(pasoRevelacion==1) establecerExpresionVillanoEspejo(2);
        else if(pasoRevelacion==2) establecerExpresionVillanoEspejo(3);
        else if(pasoRevelacion==3) establecerExpresionVillanoEspejo(0);
        else if(pasoRevelacion>=4) establecerExpresionVillanoEspejo(1);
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

//agrega un fragmento nuevo al final de la lista enlazada de historia
void historyLista(const char *cap, const char *l1, const char *l2){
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

//devuelve el ultimo capitulo registrado en la lista de historia
NodoHistoria* ultimaHistory(void){
    if(listaHistoria==NULL) return NULL;
    NodoHistoria *actual=listaHistoria;
    while(actual->sig!=NULL) actual=actual->sig;
    return actual;
}

//descuenta un mini libro por respuesta erronea o abuso del Darkhold
void perderLibro(const char *motivo){
    if(juegoTerminado!=0) return;
    shakeTimer=0.45f;
    shakeIntensidad=0.06f;

    if(librosJugador<=1){
        restarLibro("Te quedaste sin libritos.");
        pantallaGanastePaso=0;
        esperarClicRealidad=0;
        revelacionActiva=0;
        papelActivo=0;
        velaActiva=-1;
        keypadAbierto=0;
        hojaCodigoVisible=0;
    }else{
        char msg[120];
        snprintf(msg, sizeof(msg), "%s (-1 librito | %d/3)", motivo, librosJugador-1);
        restarLibro(msg);
    }
}

//aplica dano de vida y energia cuando un ente alcanza al jugador
void registrarGolpeJugador(int dano, const char *motivo){
    if(juegoTerminado!=0) return;
    vidaJugador-=dano;
    energiaJugador-=dano;
    if(vidaJugador<0) vidaJugador=0;
    if(energiaJugador<0) energiaJugador=0;
    shakeTimer=0.40f;
    shakeIntensidad=0.055f;

    //si llega a cero consume una oportunidad o dispara pantalla de derrota
    if(vidaJugador==0 || energiaJugador==0){
        if(vidasJugador>1){
            vidasJugador--;
            vidaJugador=maxvidaJugador;
            energiaJugador=maxEnergiaJugador;
            encolarAviso("Respiras hondo y recuperas fuerzas por poco.");
        }else{
            vidasJugador=0;
            vidaJugador=0;
            energiaJugador=0;
            juegoTerminado=-1;
            pantallaGanastePaso=0;
            dialogoActivo=0;
            esperarClicRealidad=0;
            revelacionActiva=0;
            papelActivo=0;
            velaActiva=-1;
            keypadAbierto=0;
            hojaCodigoVisible=0;
            abrirDialogo("HAS MUERTO",
                         "La sombra absorbio lo ultimo que te quedaba.",
                         "Pulsa Reiniciar o [R] para intentarlo otra vez.", 1);
            encolarAviso("La oscuridad te vencio.");
        }
    }else{
        encolarAviso(motivo);
    }
}

//instancia el ente de la grieta en la lista dinamica de enemigos
void crearEnte(void){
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

//activa o reposiciona al ente de la grieta al abrir el cerrojo trasero
void activarGrieta(int reaparecerEsperando){
    if(!puertaTraseraAbierta || zonaActual!=1) return;

    NodoProyectil *actual=listaProyectiles;
    int encontrado=0;
    while(actual!=NULL){
        if(actual->esEnteGrieta){
            actual->activo=1;
            actual->aturdidoTimer=0.0f;
            if(reaparecerEsperando){
                actual->emergencia=1.0f;
                actual->x=-1.4f;
                actual->z=1.4f;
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

//llena la pila con los 3 usos permitidos del Darkhold
void cargarDarkhold(void){
    pilaDarkhold.tope=-1;
    usosDarkhold=0;
    for(int i=0; i<MAX_USOS_DARKHOLD; i++){
        pilaDarkhold.tope++;
        pilaDarkhold.cargas[pilaDarkhold.tope]=1;
    }
    ActExpEspej();
}

//entrega la llave de salida al inventario del jugador
void otorgarLlave(void){
    if(tieneLlave || puertaProhibidaAbierta) return;
    tieneLlave=1;
    animLlaveEpica=1.0f;
    actualizarRutaJugadorGrafo();
    encolarAviso("La llave aparece en tus manos.");
}

//activa la onda expansiva para aturdir o frenar a los entes cercanos
void PoderAct(void){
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
        if(enteOscSalaActivo){
            float dx2=enteOscSalaX-camX;
            float dz2=enteOscSalaZ-camZ;
            if(sqrtf(dx2*dx2+dz2*dz2)<=6.5f){
                enteOscSalaAturdido=4.5f;
                golpeados++;
            }
        }
        if(golpeados>0){
            encolarAviso("El pulso detiene a la sombra por unos segundos.");
        }else{
            encolarAviso("Liberas un pulso carmesi.");
        }
    }else if(zonaActual==2 && enteOscActivo){
        float dx=enteOscX-camX;
        float dz=enteOscZ-camZ;
        if(sqrtf(dx*dx+dz*dz)<=7.5f){
            enteOscAturdido=5.0f;
            encolarAviso("La onda frena a la sombra en la penumbra.");
        }else{
            encolarAviso("Liberas un pulso carmesi.");
        }
    }else{
        encolarAviso("Liberas un pulso carmesi.");
    }
}

//consulta el darkhold para obtener una pista sin revelar codigos
void DarkholEnIvent(void){
    if(!tieneDarkhold){
        encolarAviso("Primero recoge el libro de la mesita.");
        return;
    }
    //penaliza con un mini libro si se excede el limite de 3 consultas
    if(pilaDarkhold.tope<0 || usosDarkhold>=MAX_USOS_DARKHOLD){
        usosDarkhold++;
        auraDarkholdActiva=1;
        AuraRoja=4.5f;
        perderLibro("El libro cobro demasiado por tu insistencia");
        return;
    }
    int costoEnergia=10 + usosDarkhold*5;
    if(energiaJugador<costoEnergia){
        perderLibro("No te queda energia para abrir el libro");
        return;
    }

    energiaJugador-=costoEnergia;
    pilaDarkhold.tope--;
    usosDarkhold++;

    auraDarkholdActiva=1;
    shakeTimer=1.0f;
    shakeIntensidad=0.075f + 0.02f*(float)usosDarkhold;
    AuraRoja=4.5f;
    ActExpEspej();

    //en el cuarto oscuro revela la respuesta del acertijo de la vela mas cercana
    if(zonaActual==2){
        int idxVela=velaActiva;
        if(idxVela<0 || idxVela>=4){
            float mejorDist=2.8f;
            for(int i=0; i<4; i++){
                float dx=camX-velasPos[i][0];
                float dz=camZ-velasPos[i][1];
                float d=sqrtf(dx*dx+dz*dz);
                if(d<=mejorDist){
                    mejorDist=d;
                    idxVela=i;
                }
            }
        }
        if(idxVela>=0 && idxVela<4){
            velaRojaDarkhold[idxVela]=1;
            int resp=preguntasVelas[idxVela].respuestaCorrecta;
            snprintf(pistaDarkholdTexto, sizeof(pistaDarkholdTexto),
                     "SUSURRO (%d/%d): Vela %d -> %s",
                     usosDarkhold, MAX_USOS_DARKHOLD, idxVela+1,
                     preguntasVelas[idxVela].opciones[resp-1]);
            pistaDarkholdTimer=7.0f;
            if(velaActiva<0){
                abrirDialogo("SUSURRO OSCURO", pistaDarkholdTexto, "Acercate con [O] y elige esa respuesta.", 1);
            }
            encolarAviso(pistaDarkholdTexto);
        }else{
            snprintf(pistaDarkholdTexto, sizeof(pistaDarkholdTexto),
                     "SUSURRO (%d/%d): Prende las 4 velas y recoge la nota con [V].",
                     usosDarkhold, MAX_USOS_DARKHOLD);
            pistaDarkholdTimer=7.0f;
            abrirDialogo("SUSURRO OSCURO", pistaDarkholdTexto, "Ponte cerca de una vela para escuchar su pista.", 1);
            encolarAviso(pistaDarkholdTexto);
        }
        return;
    }

    if(papelActivo==1 || !preguntaSalaResuelta){
        snprintf(pistaDarkholdTexto, sizeof(pistaDarkholdTexto),
                 "SUSURRO (%d/%d): Sofa -> 1. Luz ambiental (GL_AMBIENT)",
                 usosDarkhold, MAX_USOS_DARKHOLD);
    }else if(papelActivo==2 || !preguntaCortinaResuelta){
        snprintf(pistaDarkholdTexto, sizeof(pistaDarkholdTexto),
                 "SUSURRO (%d/%d): Cortina -> 2. GLUT_DOUBLE",
                 usosDarkhold, MAX_USOS_DARKHOLD);
    }else if(papelActivo==3 || !preguntaCuadroResuelta){
        snprintf(pistaDarkholdTexto, sizeof(pistaDarkholdTexto),
                 "SUSURRO (%d/%d): Cuadro -> 3. GL_MODELVIEW",
                 usosDarkhold, MAX_USOS_DARKHOLD);
    }else if(papelActivo==4 || !preguntaCactusResuelta){
        snprintf(pistaDarkholdTexto, sizeof(pistaDarkholdTexto),
                 "SUSURRO (%d/%d): Cactus -> 1. glEnable(GL_DEPTH_TEST)",
                 usosDarkhold, MAX_USOS_DARKHOLD);
    }else{
        snprintf(pistaDarkholdTexto, sizeof(pistaDarkholdTexto),
                 "SUSURRO (%d/%d): Lleva tus hallazgos al espejo y pulsa [V].",
                 usosDarkhold, MAX_USOS_DARKHOLD);
    }
    pistaDarkholdTimer=6.0f;
    if(papelActivo==0){
        abrirDialogo("SUSURRO OSCURO", pistaDarkholdTexto, "Si abusas mas de 3 veces, perderas un librito.", 1);
    }
    encolarAviso(pistaDarkholdTexto);
}

//verifica si el jugador esta cerca y orientado hacia un objeto en XZ
int estaFrenteAObjeto(float objX, float objZ, float distMax){
    float dx=objX-camX;
    float dz=objZ-camZ;
    float dist=sqrtf(dx*dx+dz*dz);
    if(dist>distMax || dist<0.0001f) return 0;

    //calcula el producto punto entre la direccion de mirada y el vector al objeto
    float nx=dx/dist;
    float nz=dz/dist;
    float angY=giroY*(PI/180.0f);
    float mirX=-sinf(angY);
    float mirZ=-cosf(angY);
    return ((mirX*nx + mirZ*nz)>=0.45f);
}

//inicia la secuencia final de liberacion y victoria
void activarCinematicaLiberacion(void){
    cargarTexturaLiberacion();
    tieneLlave=0;
    puertaProhibidaAbierta=1;
    juegoTerminado=1;
    pantallaGanastePaso=1;
    caidaCadenasGanaste=0.0f;
    enteOscSalaActivo=0;
    shakeTimer=0.0f;
    shakeIntensidad=0.0f;
    AuraRoja=0.0f;
    auraDarkholdActiva=0;
    dialogoActivo=0;
    encolarAviso("Las cadenas caen. Pulsa [Enter] para seguir.");
}

//abre la puerta prohibida si el jugador cuenta con la llave
void intentarAbrirPuertaProhibida(void){
    if(puertaProhibidaAbierta || tieneLlave){
        activarCinematicaLiberacion();
    }else{
        encolarAviso("La puerta no cede: te falta la llave.");
    }
}

//cuenta un fragmento distinto de historia en cada etapa de la sala
void historyPregunta(int etapa){
    if(etapa==1){
        historyLista("HISTORIA I",
                     "Llegaste buscando respuestas tras perder lo que amabas.",
                     "Algo te trajo hasta este umbral sin guia.");
        encolarAviso("Una fisura se abre en el muro. Revisa la cortina.");
    }else if(etapa==2){
        historyLista("HISTORIA II",
                     "Te encerraron por miedo cuando tu poder desperto.",
                     "Desde entonces las paredes guardan tu encierro.");
        encolarAviso("La fisura se agranda. Mira el cuadro del fondo.");
    }else if(etapa==3){
        historyLista("HISTORIA III",
                     "Caminaste en silencio entre sombras y cenizas.",
                     "Cada paso reavivo lo que quedo olvidado aqui.");
        encolarAviso("La fisura sigue subiendo. Acercate al cactus.");
    }else if(etapa==4){
        historyLista("HISTORIA IV",
                     "Reuniste las cuatro marcas de tu pasado.",
                     "El espejo ya reconoce tu presencia.");
        encolarAviso("Ve frente al espejo y pulsa [V].");
    }
    NodoHistoria *ult=ultimaHistory();
    if(ult){
        abrirDialogo(ult->capitulo, ult->linea1, ult->linea2, 2);
    }
}

//configura las propiedades de reflexion ambiental, difusa y especular
void material(float ar, float ag, float ab, float dr, float dg, float db, float sr, float sg, float sb, float brillo){
    GLfloat ambient[]={ar, ag, ab, 1.0f};
    GLfloat diffuse[]={dr, dg, db, 1.0f};
    GLfloat specular[]={sr, sg, sb, 1.0f};
    GLfloat shininess[]={brillo};
    glMaterialfv(GL_FRONT, GL_AMBIENT, ambient);
    glMaterialfv(GL_FRONT, GL_DIFFUSE, diffuse);
    glMaterialfv(GL_FRONT, GL_SPECULAR, specular);
    glMaterialfv(GL_FRONT, GL_SHININESS, shininess);
}

//dibuja un prisma rectangular centrado en (x, y, z)
void caja(float x, float y, float z, float ancho, float alto, float prof){
    glPushMatrix();
    glTranslatef(x, y, z);
    glScalef(ancho, alto, prof);
    glutSolidCube(1.0f);
    glPopMatrix();
}

//caja con coordenadas de textura UV usando la textura procedural de la zona
void cajaTexturizadaConTex(GLuint texId, int texCargada, float x, float y, float z,
                           float ancho, float alto, float prof, float repU, float repV){
    if(!texCargada || texId==0){
        caja(x, y, z, ancho, alto, prof);
        return;
    }
    float hx=ancho*0.5f, hy=alto*0.5f, hz=prof*0.5f;
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, texId);
    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);

    glPushMatrix();
    glTranslatef(x, y, z);
    glBegin(GL_QUADS);
        //cara superior
        glNormal3f(0.0f, 1.0f, 0.0f);
        glTexCoord2f(0.0f, 0.0f); glVertex3f(-hx,  hy,  hz);
        glTexCoord2f(repU, 0.0f); glVertex3f( hx,  hy,  hz);
        glTexCoord2f(repU, repV); glVertex3f( hx,  hy, -hz);
        glTexCoord2f(0.0f, repV); glVertex3f(-hx,  hy, -hz);

        //cara inferior
        glNormal3f(0.0f, -1.0f, 0.0f);
        glTexCoord2f(0.0f, 0.0f); glVertex3f(-hx, -hy, -hz);
        glTexCoord2f(repU, 0.0f); glVertex3f( hx, -hy, -hz);
        glTexCoord2f(repU, repV); glVertex3f( hx, -hy,  hz);
        glTexCoord2f(0.0f, repV); glVertex3f(-hx, -hy,  hz);

        //cara frontal
        glNormal3f(0.0f, 0.0f, 1.0f);
        glTexCoord2f(0.0f, 0.0f); glVertex3f(-hx, -hy,  hz);
        glTexCoord2f(repU, 0.0f); glVertex3f( hx, -hy,  hz);
        glTexCoord2f(repU, repV); glVertex3f( hx,  hy,  hz);
        glTexCoord2f(0.0f, repV); glVertex3f(-hx,  hy,  hz);

        //cara trasera
        glNormal3f(0.0f, 0.0f, -1.0f);
        glTexCoord2f(0.0f, 0.0f); glVertex3f( hx, -hy, -hz);
        glTexCoord2f(repU, 0.0f); glVertex3f(-hx, -hy, -hz);
        glTexCoord2f(repU, repV); glVertex3f(-hx,  hy, -hz);
        glTexCoord2f(0.0f, repV); glVertex3f( hx,  hy, -hz);

        //cara izquierda
        glNormal3f(-1.0f, 0.0f, 0.0f);
        glTexCoord2f(0.0f, 0.0f); glVertex3f(-hx, -hy, -hz);
        glTexCoord2f(repU, 0.0f); glVertex3f(-hx, -hy,  hz);
        glTexCoord2f(repU, repV); glVertex3f(-hx,  hy,  hz);
        glTexCoord2f(0.0f, repV); glVertex3f(-hx,  hy, -hz);

        //cara derecha
        glNormal3f(1.0f, 0.0f, 0.0f);
        glTexCoord2f(0.0f, 0.0f); glVertex3f( hx, -hy,  hz);
        glTexCoord2f(repU, 0.0f); glVertex3f( hx, -hy, -hz);
        glTexCoord2f(repU, repV); glVertex3f( hx,  hy, -hz);
        glTexCoord2f(0.0f, repV); glVertex3f( hx,  hy,  hz);
    glEnd();
    glPopMatrix();

    glDisable(GL_TEXTURE_2D);
}

void cajaTexturizada(float x, float y, float z, float ancho, float alto, float prof, float repU, float repV){
    cajaTexturizadaConTex(texProceduralPiso, texProceduralCargada, x, y, z, ancho, alto, prof, repU, repV);
}

//dibuja un cilindro cerrado con tapas superior e inferior
void cilindro(float x, float y, float z, float radio, float alto, int lados){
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

//dibuja un cono truncado o completo orientado en el eje Y
void cono(float x, float y, float z, float rAbajo, float rArriba, float alto, int lados){
    GLUquadric *q=gluNewQuadric();
    glPushMatrix();
        glTranslatef(x, y-alto*0.5f, z);
        glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
        gluCylinder(q, rAbajo, rArriba, alto, lados, 1);
    glPopMatrix();
    gluDeleteQuadric(q);
}

//renderiza el cono volumetrico translucido de la lampara de techo
void hazLuzLampara(float x, float yFoco, float z){
    float altoHaz=yFoco - 0.02f;
    float rSup=0.12f;
    float rInf=1.15f;
    int lados=28;

    //usa blending aditivo sin escritura en Z-buffer para simular haz volumetrico
    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    glDepthMask(GL_FALSE);

    glBegin(GL_QUAD_STRIP);
        for(int i=0; i<=lados; i++){
            float ang=(2.0f*PI*(float)i)/(float)lados;
            float ca=cosf(ang), sa=sinf(ang);
            glColor4f(1.0f, 0.90f, 0.65f, 0.09f);
            glVertex3f(x + ca*rSup, yFoco, z + sa*rSup);
            glColor4f(1.0f, 0.87f, 0.58f, 0.01f);
            glVertex3f(x + ca*rInf, yFoco - altoHaz, z + sa*rInf);
        }
    glEnd();

    glBegin(GL_TRIANGLE_FAN);
        glColor4f(1.0f, 0.90f, 0.65f, 0.07f);
        glVertex3f(x, 0.02f, z);
        glColor4f(1.0f, 0.87f, 0.58f, 0.0f);
        for(int i=0; i<=lados; i++){
            float ang=(2.0f*PI*(float)i)/(float)lados;
            glVertex3f(x + cosf(ang)*rInf, 0.02f, z + sinf(ang)*rInf);
        }
    glEnd();

    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
    glEnable(GL_LIGHTING);
}

//renderiza texto bitmap 2D en pantalla
void textodibujar(float x, float y, const char *texto){
    glRasterPos2f(x, y);
    for(const char *letra=texto; *letra!='\0'; letra++){
        glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, *letra);
    }
}

//dibuja un rectangulo solido en coordenadas 2D
void rect2D(float x, float y, float w, float h, float r, float g, float b){
    glColor3f(r, g, b);
    glBegin(GL_QUADS);
        glVertex2f(x, y);
        glVertex2f(x+w, y);
        glVertex2f(x+w, y+h);
        glVertex2f(x, y+h);
    glEnd();
}

//dibuja el contorno rectangular 2D de un elemento de interfaz
void borde(float x, float y, float w, float h, float r, float g, float b, float grosor){
    glLineWidth(grosor);
    glColor3f(r, g, b);
    glBegin(GL_LINE_LOOP);
        glVertex2f(x, y);
        glVertex2f(x+w, y);
        glVertex2f(x+w, y+h);
        glVertex2f(x, y+h);
    glEnd();
}

//dibuja el icono 2D del Darkhold para el inventario y dialogos
void miniDarkhold(float cx, float cy, float w, float h){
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

//dibuja cada mini libro de oportunidades encima de la barra de vida
void miniLibro(float cx, float cy, float w, float h, int activo){
    if(activo){
        rect2D(cx, cy, w, h, 0.28f, 0.06f, 0.12f);
        borde(cx, cy, w, h, 0.96f, 0.78f, 0.24f, 1.5f);
        rect2D(cx+3.0f, cy+3.0f, w-6.0f, h-6.0f, 0.88f, 0.16f, 0.24f);
    }else{
        rect2D(cx, cy, w, h, 0.12f, 0.10f, 0.12f);
        borde(cx, cy, w, h, 0.36f, 0.30f, 0.32f, 1.2f);
    }
}

//dibuja el icono 2D de una flama azul o roja en el inventario
void miniFlama(float cx, float cy, float w, float h, int esRoja){
    float mx=cx+w*0.5f;
    if(esRoja){
        glColor3f(0.95f, 0.12f, 0.20f);
        glBegin(GL_TRIANGLES);
            glVertex2f(mx, cy+h-2.0f);
            glVertex2f(cx+4.0f, cy+5.0f);
            glVertex2f(cx+w-4.0f, cy+5.0f);
        glEnd();
        glColor3f(1.0f, 0.42f, 0.48f);
        glBegin(GL_TRIANGLES);
            glVertex2f(mx, cy+h-7.0f);
            glVertex2f(cx+7.0f, cy+6.0f);
            glVertex2f(cx+w-7.0f, cy+6.0f);
        glEnd();
    }else{
        glColor3f(0.16f, 0.52f, 1.0f);
        glBegin(GL_TRIANGLES);
            glVertex2f(mx, cy+h-2.0f);
            glVertex2f(cx+4.0f, cy+5.0f);
            glVertex2f(cx+w-4.0f, cy+5.0f);
        glEnd();
        glColor3f(0.55f, 0.85f, 1.0f);
        glBegin(GL_TRIANGLES);
            glVertex2f(mx, cy+h-7.0f);
            glVertex2f(cx+7.0f, cy+6.0f);
            glVertex2f(cx+w-7.0f, cy+6.0f);
        glEnd();
    }
}

//dibuja el icono 2D de una moneda dorada en el inventario
void dibujaMoneda(float cx, float cy, float r){
    rect2D(cx-r, cy-r, r*2.0f, r*2.0f, 0.92f, 0.72f, 0.18f);
    borde(cx-r, cy-r, r*2.0f, r*2.0f, 0.45f, 0.28f, 0.06f, 1.2f);
}

//dibuja el icono 2D de la llave en el inventario
void miniLlave(float cx, float cy, float w, float h){
    float cabX=cx+w*0.28f, cabY=cy+h*0.66f, rad=w*0.18f;
    rect2D(cx+w*0.44f, cy+h*0.18f, w*0.12f, h*0.36f, 0.95f, 0.76f, 0.20f);
    rect2D(cx+w*0.56f, cy+h*0.20f, w*0.16f, h*0.08f, 0.95f, 0.76f, 0.20f);
    rect2D(cx+w*0.56f, cy+h*0.32f, w*0.13f, h*0.08f, 0.95f, 0.76f, 0.20f);
    glColor3f(0.95f, 0.76f, 0.20f);
    glBegin(GL_POLYGON);
        for(int i=0; i<16; i++){
            float ang=2.0f*PI*(float)i/16.0f;
            glVertex2f(cabX+cosf(ang)*rad, cabY+sinf(ang)*rad);
        }
    glEnd();
    borde(cabX-rad, cabY-rad, rad*2.0f, rad*2.0f, 0.45f, 0.28f, 0.06f, 1.2f);
}

//dibuja el icono 2D de la nota de codigo en el inventario
void miniPapelCodigo(float cx, float cy, float w, float h){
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

//dibuja barras de vida, energia, ruta del grafo, pausa e inventario en pantalla (HUD)
void dibujarHUD(void){
    float vx=24.0f, vy=(float)altoVentana-66.0f, vw=255.0f, vh=18.0f;

    //dibuja los 3 mini libros de oportunidades sobre la barra superior
    for(int b=0; b<maxLibrosJugador; b++){
        miniLibro(vx+(float)b*30.0f, vy+vh+8.0f, 22.0f, 17.0f, b<librosJugador);
    }

    float pxEstado=vx + 96.0f;
    float pyEstado=vy + vh + 8.0f;
    if(juegoPausado){
        rect2D(pxEstado, pyEstado, 159.0f, 18.0f, 0.68f, 0.16f, 0.20f);
        borde(pxEstado, pyEstado, 159.0f, 18.0f, 0.98f, 0.82f, 0.30f, 1.3f);
        glColor3f(1.0f, 0.96f, 0.88f);
        textodibujar(pxEstado+10.0f, pyEstado+2.0f, "PAUSA [P]");
    }else{
        rect2D(pxEstado, pyEstado, 159.0f, 18.0f, 0.14f, 0.10f, 0.18f);
        borde(pxEstado, pyEstado, 159.0f, 18.0f, 0.45f, 0.40f, 0.56f, 1.2f);
        glColor3f(0.84f, 0.82f, 0.92f);
        textodibujar(pxEstado+10.0f, pyEstado+2.0f, "[P] Pausa");
    }

    rect2D(vx-2.0f, vy-2.0f, vw+4.0f, vh+4.0f, 0.12f, 0.08f, 0.14f);
    rect2D(vx, vy, vw, vh, 0.25f, 0.08f, 0.10f);
    float ratio=(float)vidaJugador/(float)maxvidaJugador;
    if(ratio<0.0f) ratio=0.0f;
    rect2D(vx, vy, vw*ratio, vh, 0.85f, 0.18f, 0.24f);
    borde(vx, vy, vw, vh, 0.92f, 0.88f, 0.95f, 1.5f);
    char txtVida[48];
    snprintf(txtVida, sizeof(txtVida), "HP %d | VIDAS %d/%d", vidaJugador, vidasJugador, maxVidasJugador);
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
                 energiaJugador, totalVelas, papelOscuroEnInventario ? "NOTA LISTA" : "ALTAR");
    }else{
        snprintf(txtEn, sizeof(txtEn), "EN %d | GRIETA %d/4", energiaJugador, nivelGrietaVisual);
    }
    glColor3f(1.0f, 0.94f, 0.95f);
    textodibujar(vx+8.0f, ey+1.0f, txtEn);

    //consulta el siguiente nodo sugerido por Dijkstra en el grafo de navegacion
    int sigNodo=siguienteNodoRutaGrafo(nodoActualJugador, nodoObjetivoJugador);
    if(nodoActualJugador>=0 && sigNodo>=0 && sigNodo<grafoRutas.numNodos){
        float ry=ey-22.0f;
        rect2D(vx-2.0f, ry-2.0f, vw+4.0f, 17.0f, 0.10f, 0.09f, 0.15f);
        borde(vx-2.0f, ry-2.0f, vw+4.0f, 17.0f, 0.42f, 0.36f, 0.54f, 1.0f);
        char txtRuta[64];
        snprintf(txtRuta, sizeof(txtRuta), "RUTA: %s", grafoRutas.nodos[sigNodo].nombre);
        glColor3f(0.84f, 0.88f, 0.96f);
        textodibujar(vx+8.0f, ry+1.0f, txtRuta);
    }

    //renderiza las 6 casillas del inventario en la esquina superior derecha
    float casTam=28.0f, sep=4.0f, pad=6.0f;
    float panelW=pad*2.0f + 6.0f*casTam + 5.0f*sep;
    float panelH=pad*2.0f + casTam;
    float panelX=(float)anchoVentana - panelW - 14.0f;
    float panelY=(float)altoVentana - panelH - 14.0f;

    rect2D(panelX, panelY, panelW, panelH, 0.62f, 0.34f, 0.26f);
    borde(panelX, panelY, panelW, panelH, 0.12f, 0.06f, 0.05f, 1.8f);

    float gridX=panelX+pad;
    float filaY=panelY+pad;
    for(int c=0; c<6; c++){
        float cx=gridX+c*(casTam+sep);
        rect2D(cx, filaY, casTam, casTam, 0.24f, 0.14f, 0.11f);
        borde(cx, filaY, casTam, casTam, 0.10f, 0.05f, 0.04f, 1.3f);
        if(c==0 && tieneDarkhold){
            miniDarkhold(cx+3.0f, filaY+3.0f, casTam-6.0f, casTam-6.0f);
        }else if(zonaActual==2 && c>=1 && c<=4){
            if(c==4 && papelOscuroEnInventario) miniPapelCodigo(cx+3.0f, filaY+3.0f, casTam-6.0f, casTam-6.0f);
            else if(velasEncendidas[c-1]) miniFlama(cx+3.0f, filaY+3.0f, casTam-6.0f, casTam-6.0f, velaEsRoja(c-1));
        }else if(c>=1 && c<=monedas){
            dibujaMoneda(cx+casTam*0.5f, filaY+casTam*0.5f, 7.5f);
        }else if(c==4 && papelCodigoEnInventario){
            miniPapelCodigo(cx+3.0f, filaY+3.0f, casTam-6.0f, casTam-6.0f);
        }else if(c==5 && tieneLlave){
            miniLlave(cx+3.0f, filaY+3.0f, casTam-6.0f, casTam-6.0f);
        }
    }

    if(pulsoTimer>0.0f){
        borde(10.0f, 10.0f, (float)anchoVentana-20.0f, (float)altoVentana-20.0f,
              0.98f, 0.18f, 0.26f, 3.5f);
    }

    if(juegoPausado && juegoTerminado==0){
        float pw=380.0f, ph=118.0f;
        float px=((float)anchoVentana-pw)*0.5f;
        float py=((float)altoVentana-ph)*0.5f;
        rect2D(px-4.0f, py-4.0f, pw+8.0f, ph+8.0f, 0.90f, 0.72f, 0.24f);
        rect2D(px, py, pw, ph, 0.11f, 0.07f, 0.16f);
        borde(px, py, pw, ph, 0.96f, 0.88f, 0.94f, 1.8f);
        glColor3f(1.0f, 0.90f, 0.36f);
        textodibujar(px+122.0f, py+ph-36.0f, "JUEGO EN PAUSA");
        glColor3f(0.94f, 0.93f, 0.98f);
        textodibujar(px+56.0f, py+28.0f, "Pulsa [P] para continuar la partida");
    }
}

//dibuja banners de llave, transicion final y derrota
void cuadrosEpicos(void){
    if(animLlaveEpica>0.0f && juegoTerminado==0){
        float bw=460.0f, bh=52.0f;
        float bx=((float)anchoVentana-bw)*0.5f;
        float by=(float)altoVentana-142.0f;

        rect2D(bx-4.0f, by-4.0f, bw+8.0f, bh+8.0f, 0.94f, 0.74f, 0.22f);
        rect2D(bx, by, bw, bh, 0.15f, 0.03f, 0.08f);
        borde(bx, by, bw, bh, 1.0f, 0.22f, 0.30f, 2.2f);

        glColor3f(1.0f, 0.88f, 0.34f);
        textodibujar(bx+112.0f, by+19.0f, "* *  L L A V E   O B T E N I D A  * *");
    }

    if(esperarClicRealidad){
        float cw=360.0f, ch=46.0f;
        float cx=((float)anchoVentana-cw)*0.5f;
        float cy=120.0f;

        rect2D(cx-3.0f, cy-3.0f, cw+6.0f, ch+6.0f, 0.98f, 0.82f, 0.28f);
        rect2D(cx, cy, cw, ch, 0.22f, 0.05f, 0.10f);
        borde(cx, cy, cw, ch, 1.0f, 0.96f, 0.86f, 2.0f);

        glColor3f(1.0f, 0.96f, 0.88f);
        textodibujar(cx+38.0f, cy+16.0f, "Haz clic para aceptar la realidad");
    }

    if(juegoTerminado!=0){
        if(juegoTerminado==1){
            //paso 1 de victoria: animacion de caida de cadenas sobre el centro
            if(pantallaGanastePaso==1){
                float mx=(float)anchoVentana*0.5f;
                float my=(float)altoVentana*0.5f;
                float drop=caidaCadenasGanaste*240.0f;

                glColor3f(0.18f, 0.16f, 0.22f);
                glLineWidth(6.0f);
                glBegin(GL_LINES);
                    glVertex2f(mx-150.0f, my+135.0f-drop);
                    glVertex2f(mx+150.0f, my-115.0f-drop);
                    glVertex2f(mx+150.0f, my+135.0f-drop);
                    glVertex2f(mx-150.0f, my-115.0f-drop);
                glEnd();

                glColor3f(0.95f, 0.78f, 0.22f);
                for(int i=-5; i<=5; i++){
                    float t=(float)(i+5)/10.0f;
                    float ex1=(mx-150.0f)+t*300.0f;
                    float ey1=(my+135.0f)-t*250.0f - drop;
                    borde(ex1-12.0f, ey1-8.0f, 24.0f, 16.0f, 0.78f, 0.64f, 0.24f, 2.0f);

                    float ex2=(mx+150.0f)-t*300.0f;
                    float ey2=(my+135.0f)-t*250.0f - drop;
                    borde(ex2-12.0f, ey2-8.0f, 24.0f, 16.0f, 0.78f, 0.64f, 0.24f, 2.0f);
                }

                float gw=360.0f, gh=96.0f;
                float gx=mx-gw*0.5f, gy=my-gh*0.5f;
                rect2D(gx-4.0f, gy-4.0f, gw+8.0f, gh+8.0f, 0.96f, 0.78f, 0.24f);
                rect2D(gx, gy, gw, gh, 0.12f, 0.06f, 0.16f);
                borde(gx, gy, gw, gh, 1.0f, 0.92f, 0.42f, 2.0f);

                glColor3f(1.0f, 0.92f, 0.42f);
                textodibujar(gx+138.0f, gy+54.0f, "GANASTE");
                glColor3f(0.94f, 0.92f, 0.98f);
                textodibujar(gx+72.0f, gy+20.0f, "Pulsa [ENTER] para continuar");
            //paso 2 de victoria: despliega la textura liberacion.png y botones finales
            }else{
                rect2D(0.0f, 0.0f, (float)anchoVentana, (float)altoVentana, 0.03f, 0.01f, 0.04f);

                if(texLiberacionCargada && texLiberacion!=0){
                    float margenY=64.0f;
                    float altoImg=(float)altoVentana - margenY*2.0f;
                    float anchoImg=altoImg*(4.0f/3.0f);
                    if(anchoImg > (float)anchoVentana - 40.0f){
                        anchoImg=(float)anchoVentana - 40.0f;
                        altoImg=anchoImg*(3.0f/4.0f);
                    }
                    float imgX=((float)anchoVentana - anchoImg)*0.5f;
                    float imgY=((float)altoVentana - altoImg)*0.5f + 6.0f;

                    glEnable(GL_TEXTURE_2D);
                    glBindTexture(GL_TEXTURE_2D, texLiberacion);
                    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_REPLACE);
                    glBegin(GL_QUADS);
                        glTexCoord2f(0.0f, 0.0f); glVertex2f(imgX, imgY);
                        glTexCoord2f(1.0f, 0.0f); glVertex2f(imgX+anchoImg, imgY);
                        glTexCoord2f(1.0f, 1.0f); glVertex2f(imgX+anchoImg, imgY+altoImg);
                        glTexCoord2f(0.0f, 1.0f); glVertex2f(imgX, imgY+altoImg);
                    glEnd();
                    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
                    glDisable(GL_TEXTURE_2D);
                    borde(imgX, imgY, anchoImg, altoImg, 0.96f, 0.78f, 0.24f, 2.0f);
                }

                glColor3f(1.0f, 0.92f, 0.42f);
                textodibujar(((float)anchoVentana*0.5f) - 42.0f, (float)altoVentana - 34.0f, "GANASTE");

                float bw=150.0f, bh=36.0f, sepB=20.0f;
                float totalW=bw*2.0f + sepB;
                float startBX=((float)anchoVentana-totalW)*0.5f;
                float by=14.0f;

                rect2D(startBX, by, bw, bh, 0.22f, 0.08f, 0.14f);
                borde(startBX, by, bw, bh, 0.96f, 0.82f, 0.32f, 1.8f);
                glColor3f(1.0f, 0.96f, 0.85f);
                textodibujar(startBX+42.0f, by+10.0f, "CERRAR");

                float repX=startBX+bw+sepB;
                rect2D(repX, by, bw, bh, 0.14f, 0.20f, 0.12f);
                borde(repX, by, bw, bh, 0.72f, 0.94f, 0.56f, 1.8f);
                glColor3f(0.92f, 1.0f, 0.88f);
                textodibujar(repX+38.0f, by+10.0f, "REPETIR");
            }
        }else{
            float fw=540.0f, fh=172.0f;
            float fx=((float)anchoVentana-fw)*0.5f;
            float fy=((float)altoVentana-fh)*0.5f;

            rect2D(fx-4.0f, fy-4.0f, fw+8.0f, fh+8.0f, 0.88f, 0.14f, 0.18f);
            rect2D(fx, fy, fw, fh, 0.08f, 0.05f, 0.10f);

            glColor3f(1.0f, 0.24f, 0.28f);
            textodibujar(fx+196.0f, fy+fh-38.0f, "H A S   M U E R T O");
            glColor3f(0.95f, 0.95f, 0.98f);
            textodibujar(fx+54.0f, fy+fh-74.0f, "La casa cerro su paso antes de que salieras.");

            float bw=170.0f, bh=36.0f;
            float bx=fx+(fw-bw)*0.5f;
            float by=fy+18.0f;
            rect2D(bx, by, bw, bh, 0.22f, 0.10f, 0.16f);
            borde(bx, by, bw, bh, 0.96f, 0.82f, 0.32f, 1.8f);
            glColor3f(1.0f, 0.96f, 0.85f);
            textodibujar(bx+34.0f, by+10.0f, "REINICIAR [R]");
        }
    }
}

//dibuja la libreta con el codigo numerico encontrado en cada zona
void codeHoja(void){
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
        textodibujar(margenX+18.0f, hy+hh-78.0f, "NOTA DE LAS VELAS");
        glColor3f(0.75f, 0.10f, 0.16f);
        textodibujar(margenX+36.0f, hy+hh-148.0f, "7 0 0 3");
    }else{
        textodibujar(margenX+18.0f, hy+hh-78.0f, "NOTA DEL ESPEJO");
        glColor3f(0.75f, 0.10f, 0.16f);
        textodibujar(margenX+36.0f, hy+hh-148.0f, "3 0 0 7");
    }
    glColor3f(0.28f, 0.30f, 0.38f);
    textodibujar(margenX+18.0f, hy+22.0f, "[C] cerrar");
}

//dibuja el cuadro inferior de dialogo narrativo con su retrato lateral
void cajaDialog(void){
    if(!dialogoActivo || juegoTerminado==1) return;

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

//devuelve el nodo del arbol de preguntas o acertijo de vela que esta abierto
NodoPregunta* preguntaActiva(void){
    if(zonaActual==2 && velaActiva>=0 && velaActiva<4){
        return &preguntasVelas[velaActiva];
    }
    if(papelActivo==1) return &preguntaSala;
    if(papelActivo==2) return preguntaSala.izq;
    if(papelActivo==3) return preguntaSala.der;
    if(papelActivo==4) return preguntaSala.extra;
    return NULL;
}

//dibuja el pergamino con las 3 opciones de respuesta de la pregunta activa
void paperPregunta(void){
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

    if(pistaDarkholdTimer>0.0f && pistaDarkholdTexto[0]!='\0'){
        rect2D(px+24.0f, py+12.0f, pw-48.0f, 34.0f, 0.22f, 0.05f, 0.10f);
        borde(px+24.0f, py+12.0f, pw-48.0f, 34.0f, 0.96f, 0.76f, 0.22f, 1.6f);
        glColor3f(1.0f, 0.92f, 0.45f);
        textodibujar(px+34.0f, py+22.0f, pistaDarkholdTexto);
    }else if(ultimoResultadoPregunta==-1){
        glColor3f(0.68f, 0.10f, 0.14f);
        textodibujar(px+24.0f, py+16.0f, "Esa respuesta no abre el paso (-1 librito).");
    }
}

//dibuja el teclado numerico modal en pantalla
void KeypadCode(void){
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

//renderiza el modelo 3D del libro Darkhold sobre la mesita
void darkhold(float x, float y, float z, float ancho, float alto, float prof, float rotY){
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

//renderiza la lampara colgante del techo con su foco y cono de luz
void lamparatecho(float x, float yTecho, float z){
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
    glutSolidSphere(0.095f, 14, 14);
    glPopMatrix();

    hazLuzLampara(x, yTecho-0.68f, z);
}

//renderiza las losetas texturizadas del piso de la sala
void mosaicoPiso(float limite){
    int cuadros=16;
    float tam=(limite*2.0f)/(float)cuadros, inicio=-limite;
    for(int fila=0; fila<cuadros; fila++){
        for(int col=0; col<cuadros; col++){
            float cx=inicio+(fila+0.5f)*tam, cz=inicio+(col+0.5f)*tam;
            if((fila+col)%2==0) material(0.32f, 0.31f, 0.34f, 0.62f, 0.61f, 0.65f, 0.08f, 0.08f, 0.10f, 12.0f);
            else material(0.26f, 0.25f, 0.29f, 0.52f, 0.51f, 0.56f, 0.06f, 0.06f, 0.08f, 10.0f);
            cajaTexturizada(cx, -0.025f, cz, tam-0.025f, 0.05f, tam-0.025f, 1.0f, 1.0f);
        }
    }
}

//renderiza la cortina de la pared izquierda
void cortina(float xMuro, float zCentro){
    material(0.18f, 0.16f, 0.22f, 0.32f, 0.29f, 0.38f, 0.20f, 0.18f, 0.24f, 18.0f);
    caja(xMuro+0.12f, 2.92f, zCentro, 0.07f, 0.05f, 2.65f);
    material(0.42f, 0.39f, 0.48f, 0.74f, 0.70f, 0.80f, 0.08f, 0.08f, 0.10f, 10.0f);
    caja(xMuro+0.13f, 1.72f, zCentro, 0.06f, 2.40f, 2.35f);
    material(0.46f, 0.43f, 0.40f, 0.80f, 0.76f, 0.70f, 0.08f, 0.08f, 0.08f, 10.0f);
    caja(xMuro+0.165f, 2.74f, zCentro, 0.03f, 0.26f, 2.38f);
}

//renderiza el cuadro colgado en el muro trasero
void cuadro(float x, float y, float z, float rotY){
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

//renderiza una maceta con cactus en las esquinas de la sala
void planta(float x, float z){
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

//renderiza el marco y superficie cristalina del espejo
void espejo(float cx, float cy, float cz){
    material(0.24f, 0.18f, 0.18f, 0.44f, 0.34f, 0.32f, 0.15f, 0.12f, 0.12f, 16.0f);
    caja(cx, cy+0.88f, cz, 1.56f, 0.14f, 0.14f);
    caja(cx, cy-0.88f, cz, 1.56f, 0.14f, 0.14f);
    caja(cx-0.72f, cy, cz, 0.14f, 1.76f, 0.14f);
    caja(cx+0.72f, cy, cz, 0.14f, 1.76f, 0.14f);
    material(0.20f, 0.24f, 0.32f, 0.38f, 0.44f, 0.56f, 0.25f, 0.28f, 0.35f, 24.0f);
    caja(cx, cy, cz-0.02f, 1.32f, 1.64f, 0.04f);
}

//proyecta el rostro 3D del reflejo dentro del espejo cuando esta activo
void rostroEnEspejo(float cx, float cy, float cz){
    if(!rostroVisibleEspejo) return;
    ActExpEspej();
    glPushMatrix();
        glTranslatef(cx, cy, cz+0.04f);
        dibujarRostroVillanoEspejo();
    glPopMatrix();
}

//dibuja la flama 3D encima de una vela
void flama(float x, float y, float z, int esRoja){
    glDisable(GL_LIGHTING);
    if(esRoja) glColor3f(0.95f, 0.10f, 0.16f);
    else glColor3f(0.22f, 0.62f, 1.0f);
    glPushMatrix();
    glTranslatef(x, y, z);
    glScalef(0.65f, 1.45f, 0.65f);
    glutSolidSphere(0.032f, 10, 10);
    glPopMatrix();
    glEnable(GL_LIGHTING);
}

//renderiza el aura carmesi pulsante alrededor del espejo
void auraEspejo(float cx, float cy, float cz){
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

//dibuja la grieta oscura creciente en el muro norte segun las preguntas resueltas
void grietaNegraEnPared(void){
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

//renderiza los entes activos de la grieta y la onda expansiva en la sala
void renderEnteGrieta(void){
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

//renderiza la figura oscura que persigue al jugador al regresar a la sala
void renderEnteOscSala(void){
    if(zonaActual!=1 || !enteOscSalaActivo) return;

    float osc=(juegoPausado || enteOscSalaAturdido>0.0f) ? 0.0f : sinf(enteOscSalaFase)*0.07f;
    glPushMatrix();
        glTranslatef(enteOscSalaX, 0.0f, enteOscSalaZ);
        float angMirar=atan2f(camX-enteOscSalaX, camZ-enteOscSalaZ)*(180.0f/PI);
        glRotatef(angMirar, 0.0f, 1.0f, 0.0f);

        if(enteOscSalaAturdido>0.0f)
            material(0.32f, 0.20f, 0.10f, 0.55f, 0.35f, 0.14f, 0.20f, 0.14f, 0.06f, 12.0f);
        else
            material(0.09f, 0.02f, 0.07f, 0.22f, 0.05f, 0.12f, 0.25f, 0.05f, 0.10f, 16.0f);
        cilindro(0.0f, 0.56f, 0.0f, 0.20f, 1.08f, 14);

        glPushMatrix();
            glTranslatef(0.0f, 1.26f+osc, 0.0f);
            glScalef(0.86f, 1.15f, 0.86f);
            glutSolidSphere(0.18f, 14, 14);
        glPopMatrix();

        caja(-0.26f, 0.88f+osc, 0.12f, 0.10f, 0.50f, 0.10f);
        caja(0.26f, 0.88f-osc, 0.12f, 0.10f, 0.50f, 0.10f);

        glDisable(GL_LIGHTING);
        if(enteOscSalaAturdido>0.0f) glColor3f(1.0f, 0.78f, 0.22f);
        else glColor3f(1.0f, 0.15f, 0.22f);
        glPushMatrix(); glTranslatef(-0.06f, 1.28f+osc, 0.15f); glutSolidSphere(0.032f, 10, 10); glPopMatrix();
        glPushMatrix(); glTranslatef( 0.06f, 1.28f+osc, 0.15f); glutSolidSphere(0.032f, 10, 10); glPopMatrix();
        glEnable(GL_LIGHTING);
    glPopMatrix();
}

//dibuja una cadena diagonal compuesta por eslabones 3D
void cadena(float x1, float y1, float x2, float y2, float z){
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

//dibuja las cadenas y el cerrojo carmesi sobre la puerta sellada
void cerradura(float xPuerta, float yPuerta, float zPuerta){
    if(puertaProhibidaAbierta) return;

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

//renderiza el corredor luminoso tras abrir la puerta sellada
void pasilloSalida(float xPuerta, float zPuerta){
    if(!puertaProhibidaAbierta) return;

    float largo=4.2f;
    float zMid=zPuerta-largo*0.5f;

    material(0.28f, 0.26f, 0.34f, 0.54f, 0.52f, 0.62f, 0.12f, 0.12f, 0.14f, 12.0f);
    caja(xPuerta, -0.02f, zMid, 1.80f, 0.05f, largo);
    caja(xPuerta, 2.65f, zMid, 1.80f, 0.08f, largo);
    caja(xPuerta-0.90f, 1.30f, zMid, 0.14f, 2.70f, largo);
    caja(xPuerta+0.90f, 1.30f, zMid, 0.14f, 2.70f, largo);

    glDisable(GL_LIGHTING);
    glColor3f(0.98f, 0.94f, 0.74f);
    glBegin(GL_QUADS);
        glVertex3f(xPuerta-0.78f, 0.02f, zPuerta-largo+0.10f);
        glVertex3f(xPuerta+0.78f, 0.02f, zPuerta-largo+0.10f);
        glVertex3f(xPuerta+0.78f, 2.52f, zPuerta-largo+0.10f);
        glVertex3f(xPuerta-0.78f, 2.52f, zPuerta-largo+0.10f);
    glEnd();
    glEnable(GL_LIGHTING);
}

//renderiza la puerta trasera con cerrojo que lleva al cuarto oscuro
void puertaSigui(float x, float y, float z){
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

//arma los muebles, muros, puertas y espejo de la sala principal
void sala(void){
    float yTecho=3.40f;
    mosaicoPiso(tamSala);
    material(0.26f, 0.21f, 0.35f, 0.46f, 0.39f, 0.60f, 0.06f, 0.06f, 0.08f, 8.0f);
    caja(0.0f, yTecho+0.05f, 0.0f, tamSala*2.0f, 0.10f, tamSala*2.0f);
    lamparatecho(0.0f, yTecho, 0.0f);

    material(0.36f, 0.33f, 0.31f, 0.62f, 0.58f, 0.54f, 0.05f, 0.05f, 0.05f, 8.0f);
    if(puertaProhibidaAbierta){
        caja(-1.825f, 1.70f, -tamSala, 9.15f, 3.40f, 0.20f);
        caja(5.425f, 1.70f, -tamSala, 1.95f, 3.40f, 0.20f);
        caja(3.6f, 2.975f, -tamSala, 1.70f, 0.85f, 0.20f);
    }else{
        caja(0.0f, 1.70f, -tamSala, tamSala*2.0f, 3.40f, 0.20f);
    }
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

    material(0.22f, 0.14f, 0.09f, 0.40f, 0.26f, 0.17f, 0.08f, 0.06f, 0.05f, 10.0f);
    caja(-1.4f, 0.34f, -1.0f, 1.15f, 0.10f, 1.75f);
    caja(-1.82f, 0.17f, -1.72f, 0.10f, 0.34f, 0.10f);
    caja(-0.98f, 0.17f, -1.72f, 0.10f, 0.34f, 0.10f);
    caja(-1.82f, 0.17f, -0.28f, 0.10f, 0.34f, 0.10f);
    caja(-0.98f, 0.17f, -0.28f, 0.10f, 0.34f, 0.10f);
    if(!tieneDarkhold) darkhold(-1.4f, 0.43f, -1.0f, 0.36f, 0.08f, 0.46f, -12.0f);

    material(0.16f, 0.14f, 0.16f, 0.28f, 0.25f, 0.28f, 0.08f, 0.08f, 0.08f, 10.0f);
    cilindro(-5.5f, 0.04f, -4.9f, 0.26f, 0.08f, 16); cilindro(-5.5f, 0.80f, -4.9f, 0.045f, 1.50f, 12);
    material(0.55f, 0.45f, 0.36f, 0.84f, 0.70f, 0.56f, 0.12f, 0.12f, 0.10f, 12.0f);
    cono(-5.5f, 1.65f, -4.9f, 0.42f, 0.22f, 0.48f, 18);

    grietaNegraEnPared();

    float xConsola=-0.2f, zConsola=-tamSala+0.55f;
    material(0.20f, 0.15f, 0.12f, 0.38f, 0.28f, 0.22f, 0.08f, 0.06f, 0.06f, 10.0f);
    caja(xConsola, 0.45f, zConsola, 2.20f, 0.90f, 0.75f);
    material(0.58f, 0.52f, 0.46f, 0.88f, 0.80f, 0.70f, 0.12f, 0.12f, 0.10f, 10.0f);
    cilindro(xConsola-0.72f, 1.02f, zConsola, 0.06f, 0.24f, 12);
    cilindro(xConsola-0.56f, 1.08f, zConsola, 0.06f, 0.36f, 12);
    cilindro(xConsola-0.42f, 0.99f, zConsola, 0.05f, 0.18f, 12);
    flama(xConsola-0.72f, 1.18f, zConsola, 1);
    flama(xConsola-0.56f, 1.30f, zConsola, 1);
    flama(xConsola-0.42f, 1.12f, zConsola, 1);
    material(0.20f, 0.30f, 0.25f, 0.36f, 0.54f, 0.45f, 0.12f, 0.15f, 0.14f, 12.0f);
    cilindro(xConsola+0.72f, 1.04f, zConsola, 0.13f, 0.28f, 14);
    espejo(xConsola, 1.95f, -tamSala+0.16f);
    rostroEnEspejo(xConsola, 1.95f, -tamSala+0.16f);
    auraEspejo(xConsola, 1.95f, -tamSala+0.16f);

    float xPuerta=3.6f, yPuerta=1.25f, zPuerta=-tamSala+0.14f;
    material(0.18f, 0.15f, 0.15f, 0.34f, 0.28f, 0.28f, 0.08f, 0.06f, 0.06f, 10.0f);
    caja(xPuerta, yPuerta+0.05f, zPuerta-0.02f, 1.65f, 2.55f, 0.12f);
    if(!puertaProhibidaAbierta){
        material(0.26f, 0.21f, 0.21f, 0.48f, 0.40f, 0.40f, 0.08f, 0.06f, 0.06f, 10.0f);
        caja(xPuerta, yPuerta, zPuerta, 1.45f, 2.40f, 0.10f);
        cerradura(xPuerta, yPuerta, zPuerta);
    }else{
        pasilloSalida(xPuerta, zPuerta);
    }

    puertaSigui(0.0f, 1.25f, tamSala-0.14f);
    cuadro(-2.5f, 2.05f, tamSala-0.13f, 180.0f);
    planta(2.6f, tamSala-0.55f);
    planta(tamSala-0.55f, 1.8f);
    if(terceraPersonaActiva){
        cuerpoProtagonista3P(camX, 0.0f, camZ, rotCuerpo3P);
    }
    renderEnteGrieta();
    renderEnteOscSala();
}

//callback principal de renderizado 3D y superposicion 2D
static void display(void){
    if(zonaActual==1) glClearColor(0.46f, 0.42f, 0.52f, 1.0f);
    else glClearColor(0.07f, 0.06f, 0.13f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    float shakeX=0.0f, shakeY=0.0f;
    if(shakeTimer>0.0f && juegoTerminado==0 && !juegoPausado){
        shakeX=((float)(rand()%200-100)/100.0f)*shakeIntensidad;
        shakeY=((float)(rand()%200-100)/100.0f)*shakeIntensidad;
    }

    //configura la camara en tercera persona con anti-colision o en primera persona
    float angY=giroY*(PI/180.0f), angX=giroX*(PI/180.0f), dirX=-sinf(angY), dirZ=-cosf(angY);
    if(terceraPersonaActiva){
        float distReal=distCam3P;
        if(zonaActual==2){
            while(distReal>0.30f && celdaBloqueadaOscuro(camX - dirX*distReal, camZ - dirZ*distReal)){
                distReal-=0.12f;
            }
        }
        float eyeX=camX - dirX*distReal + shakeX;
        float eyeY=camY + 0.45f - sinf(angX)*1.1f + shakeY;
        float eyeZ=camZ - dirZ*distReal;
        gluLookAt(eyeX, eyeY, eyeZ,
                  camX + dirX*1.2f, camY + 0.15f + sinf(angX)*1.2f, camZ + dirZ*1.2f,
                  0.0f, 1.0f, 0.0f);
    }else{
        gluLookAt(camX+shakeX, camY+shakeY, camZ,
                  camX+dirX*cosf(angX), camY+sinf(angX), camZ+dirZ*cosf(angX),
                  0.0f, 1.0f, 0.0f);
    }

    GLfloat spotDinamico[]={0.95f, 0.25f, 0.32f, 1.0f};
    if((auraDarkholdActiva || AuraRoja>0.0f) && juegoTerminado==0){
        spotDinamico[0]=1.0f;
        spotDinamico[1]=0.06f;
        spotDinamico[2]=0.10f;
    }

    glLightfv(GL_LIGHT0, GL_POSITION, sala_light_position);
    glLightfv(GL_LIGHT1, GL_POSITION, spot_position);
    glLightfv(GL_LIGHT1, GL_SPOT_DIRECTION, spot_direction);
    glLightfv(GL_LIGHT1, GL_DIFFUSE, spotDinamico);
    glLightf(GL_LIGHT1, GL_SPOT_CUTOFF, ((auraDarkholdActiva || AuraRoja>0.0f) && juegoTerminado==0) ? 62.0f : 38.0f);
    glLightf(GL_LIGHT1, GL_SPOT_EXPONENT, 8.0f);

    //renderiza la escena 3D activa (sala iluminada o cuarto oscuro con niebla)
    if(zonaActual==1){
        glDisable(GL_FOG);
        glClearColor(0.46f, 0.42f, 0.52f, 1.0f);
        glLightfv(GL_LIGHT0, GL_AMBIENT, sala_light_ambient);
        glLightfv(GL_LIGHT0, GL_DIFFUSE, sala_light_diffuse);
        glLightfv(GL_LIGHT0, GL_POSITION, sala_light_position);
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

    //cambia a proyeccion ortogonal 2D para dibujar HUD, dialogos y ventanas modales
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
        glOrtho(0, anchoVentana, 0, altoVentana, -1, 1);
        glMatrixMode(GL_MODELVIEW);
        glLoadIdentity();
        glDisable(GL_LIGHTING);
        glDisable(GL_DEPTH_TEST);

        if(colaAvisos.total>0 && juegoTerminado!=1){
            glColor3f(0.95f, 0.78f, 0.22f);
            textodibujar(290.0f, (float)altoVentana-34.0f, colaAvisos.mensajes[colaAvisos.frente]);
        }
        if(juegoTerminado!=1){
            glColor3f(0.84f, 0.82f, 0.90f);
            if(zonaActual==2){
                textodibujar(22.0f, 14.0f, "[WASD] Mover | [O] Vela / Espejo | [V] Tomar nota | [N] Ver nota | [P] Pausa | [Espacio] Onda");
            }else{
                textodibujar(22.0f, 14.0f, "[WASD] Mover | [F] Libro | [O] Pista/Puerta | [P] Pausa / Llave | [V] Entregar | [Espacio/R] Onda");
            }

            cajaDialog();
            dibujarHUD();
        }
        cuadrosEpicos();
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

//mueve una entidad hacia (objX, objZ) guiada por el siguiente nodo del grafo de rutas
void avanzarConGrafo(int zona, float *px, float *pz, float objX, float objZ, float rapidez){
    int nodoEnte=nodoCercanoGrafo(zona, *px, *pz);
    int nodoMeta=nodoCercanoGrafo(zona, objX, objZ);
    float metaX=objX, metaZ=objZ;

    if(nodoEnte!=-1 && nodoMeta!=-1 && nodoEnte!=nodoMeta){
        int sig=siguienteNodoRutaGrafo(nodoEnte, nodoMeta);
        if(sig>=0 && sig<grafoRutas.numNodos){
            metaX=grafoRutas.nodos[sig].x;
            metaZ=grafoRutas.nodos[sig].z;
        }
    }

    float dx=metaX - (*px);
    float dz=metaZ - (*pz);
    float dist=sqrtf(dx*dx+dz*dz);
    if(dist>0.001f){
        float nx=(*px) + (dx/dist)*rapidez;
        float nz=(*pz) + (dz/dist)*rapidez;
        if(zona==1){
            *px=nx;
            *pz=nz;
        }else{
            if(!hayMuroOscuro(nx, *pz)) *px=nx;
            if(!hayMuroOscuro(*px, nz)) *pz=nz;
        }
    }
}

//avanza persecucion, aturdimiento y efectos en cada tick
void timerJuego(int valor){
    (void)valor;
    if(juegoPausado){
        glutTimerFunc(16, timerJuego, 0);
        return;
    }

    int redibujo=0;

    if(juegoTerminado==1 && pantallaGanastePaso==1){
        if(caidaCadenasGanaste<1.0f){
            caidaCadenasGanaste+=0.025f;
            if(caidaCadenasGanaste>1.0f) caidaCadenasGanaste=1.0f;
            redibujo=1;
        }
    }

    if(pistaDarkholdTimer>0.0f){
        pistaDarkholdTimer-=0.016f;
        if(pistaDarkholdTimer<=0.0f){
            pistaDarkholdTimer=0.0f;
            pistaDarkholdTexto[0]='\0';
        }
        redibujo=1;
    }

    if(animLlaveEpica>0.0f){
        animLlaveEpica-=0.012f;
        if(animLlaveEpica<0.0f) animLlaveEpica=0.0f;
        redibujo=1;
    }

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

    //actualiza persecucion en sala principal (ente de grieta y figura oscura)
    if(zonaActual==1 && juegoTerminado==0){
        NodoProyectil *actual=listaProyectiles;
        while(actual!=NULL){
            if(actual->activo && actual->esEnteGrieta){
                if(actual->aturdidoTimer>0.0f){
                    actual->aturdidoTimer-=0.016f;
                    if(actual->aturdidoTimer<0.0f) actual->aturdidoTimer=0.0f;
                    redibujo=1;
                }else{
                    float rapidez=enteOscSalaActivo ? 0.016f : 0.026f;
                    float dx=camX-actual->x;
                    float dz=camZ-actual->z;
                    float dist=sqrtf(dx*dx+dz*dz);
                    avanzarConGrafo(1, &actual->x, &actual->z, camX, camZ, rapidez);
                    actual->emergencia+=0.025f;
                    if(actual->emergencia>1.0f) actual->emergencia=1.0f;
                    actual->faseAnim+=0.14f;
                    redibujo=1;

                    if(dist<=0.70f){
                        actual->x=-2.85f;
                        actual->z=-tamSala+0.35f;
                        actual->aturdidoTimer=2.2f;
                        registrarGolpeJugador(20, "La sombra de la grieta te alcanzo (-20 HP).");
                    }
                }
            }
            actual=actual->sig;
        }

        if(enteOscSalaActivo){
            if(enteOscSalaAturdido>0.0f){
                enteOscSalaAturdido-=0.016f;
                if(enteOscSalaAturdido<0.0f) enteOscSalaAturdido=0.0f;
                redibujo=1;
            }else{
                float dx=camX-enteOscSalaX;
                float dz=camZ-enteOscSalaZ;
                float dist=sqrtf(dx*dx+dz*dz);
                avanzarConGrafo(1, &enteOscSalaX, &enteOscSalaZ, camX, camZ, 0.030f);
                enteOscSalaFase+=0.12f;
                redibujo=1;

                if(dist<=0.70f){
                    enteOscSalaX=0.0f;
                    enteOscSalaZ=tamSala-0.75f;
                    enteOscSalaAturdido=2.2f;
                    registrarGolpeJugador(15, "La figura oscura te golpeo (-15 HP).");
                }
            }
        }
    //actualiza persecucion de la entidad dentro del cuarto oscuro
    }else if(zonaActual==2 && enteOscActivo && juegoTerminado==0){
        int puedePerseguir=(totalVelas>=2 || aceptacionActiva);
        if(!puedePerseguir || keypadAbierto || revelacionActiva || esperarClicRealidad){
            redibujo=1;
        }else if(enteOscAturdido>0.0f){
            enteOscAturdido-=0.016f;
            if(enteOscAturdido<0.0f) enteOscAturdido=0.0f;
            redibujo=1;
        }else{
            float rapidez=0.0065f + 0.0012f*(float)totalVelas;
            if(aceptacionActiva) rapidez=0.0080f;
            if(rapidez>0.010f) rapidez=0.010f;

            float dx=camX-enteOscX;
            float dz=camZ-enteOscZ;
            float dist=sqrtf(dx*dx+dz*dz);
            avanzarConGrafo(2, &enteOscX, &enteOscZ, camX, camZ, rapidez);
            enteOscEmerg+=0.025f;
            if(enteOscEmerg>1.0f) enteOscEmerg=1.0f;
            enteOscFase+=0.12f;
            redibujo=1;

            if(dist<=0.70f){
                enteOscX=0.0f;
                enteOscZ=6.8f;
                enteOscAturdido=2.4f;
                registrarGolpeJugador(20, "La presencia de la penumbra te alcanzo (-20 HP).");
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

//ajusta la proyeccion perspectiva al redimensionar la ventana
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

//atiende las entradas del teclado para movimiento, pausa e interacciones
void keyboard(unsigned char tecla, int x, int y){
    (void)x; (void)y;
    if(tecla==27){
        liberarMemoria();
        exit(0);
    }

    if(juegoTerminado!=0){
        if(juegoTerminado==1 && pantallaGanastePaso==1 && (tecla==13 || tecla==10)){
            pantallaGanastePaso=2;
            encolarAviso("GANASTE");
        }else if(juegoTerminado==-1 && (tecla=='r' || tecla=='R')){
            reiniciarJuego();
        }
        glutPostRedisplay();
        return;
    }

    if(tecla=='p' || tecla=='P'){
        if(!juegoPausado && zonaActual==1 && tieneLlave && estaFrenteAObjeto(3.6f, -tamSala+0.14f, 3.4f)){
            intentarAbrirPuertaProhibida();
            glutPostRedisplay();
            return;
        }
        juegoPausado=!juegoPausado;
        encolarAviso(juegoPausado ? "Juego en pausa. Pulsa [P] para continuar." : "Juego reanudado.");
        glutPostRedisplay();
        return;
    }

    if(juegoPausado){
        glutPostRedisplay();
        return;
    }

    if(hojaCodigoVisible){
        if(tecla=='c' || tecla=='C' || tecla==13 || tecla==10){
            hojaCodigoVisible=0;
            dialogoActivo=0;
        }
        glutPostRedisplay();
        return;
    }

    if(keypadAbierto){
        glutPostRedisplay();
        return;
    }

    //evalua respuestas [1-3] cuando un acertijo de vela esta activo
    if(velaActiva>=0){
        if(tecla=='c' || tecla=='C'){
            velaActiva=-1;
            ultimoResultadoPregunta=0;
            pistaDarkholdTimer=0.0f;
        }else if(tecla=='1' || tecla=='2' || tecla=='3'){
            int sel=tecla-'0';
            if(sel==preguntasVelas[velaActiva].respuestaCorrecta){
                int vIdx=velaActiva;
                velaActiva=-1;
                ultimoResultadoPregunta=0;
                pistaDarkholdTimer=0.0f;
                encenderVela(vIdx);
            }else{
                ultimoResultadoPregunta=-1;
                perderLibro("El acertijo de la vela te rechazo");
            }
        }
        glutPostRedisplay();
        return;
    }

    if(papelActivo!=0){
        if(tecla=='c' || tecla=='C'){
            papelActivo=0;
            ultimoResultadoPregunta=0;
            pistaDarkholdTimer=0.0f;
        }
        glutPostRedisplay();
        return;
    }

    float angY=giroY*(PI/180.0f), dirX=-sinf(angY), dirZ=-cosf(angY), ladoX=cosf(angY), ladoZ=-sinf(angY), vel=0.18f;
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
            if(papelCodigoEnInventario || papelOscuroEnInventario) hojaCodigoVisible=!hojaCodigoVisible;
            break;
        case 'v': case 'V':
            if(zonaActual==2 && totalVelas>=4 && !papelOscuroEnInventario){
                papelOscuroEnInventario=1;
                hojaCodigoVisible=1;
                actualizarRutaJugadorGrafo();
                abrirDialogo("NOTA REVELADA",
                             "Las cuatro llamas dejan al descubierto una nota.",
                             "Llevala al espejo y pulsa [O] para probar la combinacion.", 2);
                encolarAviso("Guardaste la nota de las velas.");
            }else if(zonaActual==1 && monedas>=NUM_MONEDAS_META && !monedasEntregar &&
               estaFrenteAObjeto(-0.2f, -tamSala+0.16f, 3.2f)){
                monedasEntregar=1;
                monedas=0;
                papelCodigoEnInventario=1;
                hojaCodigoVisible=1;
                AuraRoja=3.5f;
                actualizarRutaJugadorGrafo();
                abrirDialogo("OFRENDA EN EL ESPEJO",
                             "El cristal acepta lo que reuniste en la sala.",
                             "Una nota queda en tu poder; revisala con [N] si lo necesitas.", 2);
                encolarAviso("Nota guardada en el bolsillo.");
            }else if(zonaActual==1 && monedas>=NUM_MONEDAS_META && !monedasEntregar)
                encolarAviso("Ponte frente al espejo y pulsa [V].");
            break;
        case 'z': case 'Z': giroX+=2.5f; if(giroX>60.0f) giroX=60.0f; break;
        case 'x': case 'X': giroX-=2.5f; if(giroX<-60.0f) giroX=-60.0f; break;

        case 13: case 10:
            if(esperarClicRealidad) avanzarRev();
            else if(revelacionActiva) avanzarRev();
            else if(dialogoActivo) dialogoActivo=0;
            else desencolarAviso();
            break;

        case 'f': case 'F': {
            float dxL=camX-(-1.4f), dzL=camZ-(-1.0f);
            if(zonaActual==1 && !tieneDarkhold && sqrtf(dxL*dxL+dzL*dzL)<=2.4f){
                tieneDarkhold=1; rostroVisibleEspejo=1; cargarDarkhold();
                actualizarRutaJugadorGrafo();
                abrirDialogo("EL DARKHOLD",
                             "Al abrir el tomo, el espejo parece cobrar vida.",
                             "Una mirada te sigue desde el cristal.", 0);
                encolarAviso("Tomaste el Darkhold.");
            }else if(zonaActual==1 && tieneLlave && estaFrenteAObjeto(3.6f, -tamSala+0.14f, 3.4f)){
                intentarAbrirPuertaProhibida();
            }else if(zonaActual==2) inteRoomOscuro();
            else if(!tieneDarkhold) encolarAviso("Acercate a la mesita del centro.");
            break;
        }
        case 'o': case 'O': {
            if(zonaActual==2){
                if(esperarClicRealidad) avanzarRev();
                else if(revelacionActiva) avanzarRev();
                else inteRoomOscuro();
                break;
            }

            if(estaFrenteAObjeto(3.6f, -tamSala+0.14f, 3.4f)){
                intentarAbrirPuertaProhibida();
                break;
            }

            if(estaFrenteAObjeto(0.0f, tamSala-0.14f, 3.0f)){
                if(puertaTraseraAbierta) iniciarCuartoOscuro();
                else{
                    modoKeypad7003=0;
                    codigoIngresado[0]='\0';
                    keypadAbierto=1;
                    encolarAviso("Marca la combinacion del cerrojo.");
                }
                break;
            }

            if(!preguntaSalaResuelta){
                if(estaFrenteAObjeto(-5.45f, 1.9f, 3.2f)){ papelActivo=1; ultimoResultadoPregunta=0; }
                else encolarAviso("Revisa el sofa de la sala.");
            }else if(!preguntaCortinaResuelta){
                if(estaFrenteAObjeto(-tamSala+0.13f, -3.5f, 3.0f)){ papelActivo=2; ultimoResultadoPregunta=0; }
                else encolarAviso("Acercate a la cortina izquierda.");
            }else if(!preguntaCuadroResuelta){
                if(estaFrenteAObjeto(-2.5f, tamSala-0.13f, 3.0f)){ papelActivo=3; ultimoResultadoPregunta=0; }
                else encolarAviso("Mira el cuadro de la pared.");
            }else if(!preguntaCactusResuelta){
                if(estaFrenteAObjeto(2.6f, tamSala-0.55f, 3.2f) || estaFrenteAObjeto(tamSala-0.55f, 1.8f, 3.2f)){
                    papelActivo=4;
                    ultimoResultadoPregunta=0;
                }else encolarAviso("Acercate a una planta con cactus.");
            }else if(monedas>=NUM_MONEDAS_META) encolarAviso("Ve al espejo y pulsa [V].");
            break;
        }
    }

    if(nx!=camX || nz!=camZ){
        float dx=nx-camX, dz=nz-camZ;
        float ang=atan2f(dx, dz)*(180.0f/PI);
        rotCuerpo3P=girarHaciaAngulo(rotCuerpo3P, ang, 18.0f);
        pasoAnim3P+=0.35f;
        balanceoPaso3P=sinf(pasoAnim3P);
    }

    //aplica colisiones de limites y transiciones de zona entre sala y cuarto oscuro
    if(zonaActual==1){
        if(puertaTraseraAbierta && !tieneLlave && !puertaProhibidaAbierta && nz>=tamSala-0.65f && fabsf(nx)<=0.95f){
            iniciarCuartoOscuro();
            glutPostRedisplay();
            return;
        }
        if(puertaProhibidaAbierta && fabsf(nx-3.6f)<=0.72f && nz<-tamSala+0.5f){
            if(nz<=-tamSala-3.5f){
                activarCinematicaLiberacion();
            }
        }else if(nz<-tamSala+0.5f){
            nz=-tamSala+0.5f;
        }
        if(nx<-tamSala+0.5f) nx=-tamSala+0.5f;
        if(nx>tamSala-0.5f) nx=tamSala-0.5f;
        if(nz>tamSala-0.5f) nz=tamSala-0.5f;
        camX=nx; camZ=nz;
        actualizarRutaJugadorGrafo();
    }else if(!hayMuroOscuro(nx, nz)){
        camX=nx; camZ=nz;
        actualizarRutaJugadorGrafo();
        if(puertaOscuraAbierta && camZ>=13.0f && fabsf(camX)<=0.92f){
            zonaActual=1;
            apilarZona(1);
            camX=0.0f;
            camZ=tamSala-1.1f;
            giroY=0.0f;
            rotCuerpo3P=180.0f;
            pasoAnim3P=0.0f;
            balanceoPaso3P=0.0f;
            enteOscSalaActivo=1;
            enteOscSalaX=0.0f;
            enteOscSalaZ=tamSala-0.45f;
            enteOscSalaFase=0.0f;
            enteOscSalaAturdido=0.0f;
            activarGrieta(1);
            actualizarRutaJugadorGrafo();
            abrirDialogo("DE VUELTA EN LA SALA",
                         "La sombra cruzo el umbral detras de ti.",
                         "Corre hacia la puerta sellada y usa [P] con la llave.", 1);
            encolarAviso("¡No te detengas! Ve a la puerta y pulsa [P].");
        }
    }

    if(zonaActual==1 && tieneDarkhold && !pistaEspejoDada){
        float dxE=camX-(-0.2f), dzE=camZ-(-tamSala+0.16f);
        if(sqrtf(dxE*dxE+dzE*dzE)<=2.5f){
            pistaEspejoDada=1;
            abrirDialogo("ESPEJO DE CENIZAS",
                         "Alguien te dejo aqui hace tiempo.",
                         "¿Donde solias descansar en esta habitacion?", 0);
            encolarAviso("Hay un detalle esperando en el sofa.");
        }
    }
    glutPostRedisplay();
}

//controla la rotacion de camara con las flechas de direccion
void specialKeys(int key, int x, int y){
    (void)x; (void)y;
    if(juegoPausado) return;
    if(key==GLUT_KEY_RIGHT) giroY-=5.0f;
    else if(key==GLUT_KEY_LEFT) giroY+=5.0f;
    else if(key==GLUT_KEY_UP) giroX+=5.0f;
    else if(key==GLUT_KEY_DOWN) giroX-=5.0f;

    if(giroX>60.0f) giroX=60.0f;
    if(giroX<-60.0f) giroX=-60.0f;
    glutPostRedisplay();
}

//valida el codigo del teclado numerico segun la puerta o el espejo
void validarClaveKeypad(void){
    if(modoKeypad7003){
        if(strcmp(codigoIngresado, "7003")==0){
            espejoListo=1;
            altarLiberado=1;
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
            actualizarRutaJugadorGrafo();
            avanzarRev();
            encolarAviso("El espejo cede y comienza a hablar.");
        }else{
            codigoIngresado[0]='\0';
            encolarAviso("No encaja. Intenta otra combinacion.");
        }
        return;
    }

    if(strcmp(codigoIngresado, "3007")==0){
        puertaTraseraAbierta=1;
        keypadAbierto=0;
        codigoIngresado[0]='\0';
        activarGrieta(0);
        actualizarRutaJugadorGrafo();
        encolarAviso("El cerrojo cede y algo despierta tras la grieta.");
    }else{
        codigoIngresado[0]='\0';
        encolarAviso("Ese no es el ajuste correcto.");
    }
}

//procesa los clics sobre las teclas del panel numerico
void manejarClicKeypad(float fx, float my){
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
    float dispY=ky+kh-76.0f;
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
                    encolarAviso("Tablero limpio.");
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

//atiende los clics del raton sobre la interfaz, inventario y cuestionarios
void mouse(int boton, int estado, int x, int y){
    if(boton==GLUT_LEFT_BUTTON){
        if(estado==GLUT_DOWN){
            if(juegoPausado) return;
            float my=(float)(altoVentana-y);
            float fx=(float)x;

            if(juegoTerminado!=0){
                if(juegoTerminado==1){
                    if(pantallaGanastePaso==1){
                        pantallaGanastePaso=2;
                        encolarAviso("GANASTE");
                    }else{
                        float bw=150.0f, bh=36.0f, sepB=20.0f;
                        float totalW=bw*2.0f + sepB;
                        float startBX=((float)anchoVentana-totalW)*0.5f;
                        float repX=startBX+bw+sepB;
                        float by=14.0f;
                        if(fx>=startBX && fx<=startBX+bw && my>=by && my<=by+bh){
                            liberarMemoria();
                            exit(0);
                        }else if(fx>=repX && fx<=repX+bw && my>=by && my<=by+bh){
                            reiniciarJuego();
                        }
                    }
                }else{
                    float fw=540.0f, fh=172.0f;
                    float fxPanel=((float)anchoVentana-fw)*0.5f;
                    float fyPanel=((float)altoVentana-fh)*0.5f;
                    float bw=170.0f, bh=36.0f;
                    float bx=fxPanel+(fw-bw)*0.5f;
                    float by=fyPanel+18.0f;
                    if(fx>=bx && fx<=bx+bw && my>=by && my<=by+bh){
                        reiniciarJuego();
                    }
                }
                glutPostRedisplay();
                return;
            }

            if(esperarClicRealidad){
                avanzarRev();
                glutPostRedisplay();
                return;
            }

            if(revelacionActiva){
                avanzarRev();
                glutPostRedisplay();
                return;
            }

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

            //detecta clics en las casillas del inventario superior derecho
            float casTam=28.0f, sep=4.0f, pad=6.0f;
            float panelW=pad*2.0f + 6.0f*casTam + 5.0f*sep;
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
            if((papelCodigoEnInventario || papelOscuroEnInventario) && fx>=cas5X && fx<=cas5X+casTam && my>=filaY && my<=filaY+casTam){
                hojaCodigoVisible=!hojaCodigoVisible;
                glutPostRedisplay();
                return;
            }

            float cas6X=gridX+5.0f*(casTam+sep);
            if(tieneLlave && fx>=cas6X && fx<=cas6X+casTam && my>=filaY && my<=filaY+casTam){
                if(zonaActual==1 && estaFrenteAObjeto(3.6f, -tamSala+0.14f, 3.4f))
                    intentarAbrirPuertaProhibida();
                else
                    encolarAviso("Usa la llave frente a la puerta sellada con [P].");
                glutPostRedisplay();
                return;
            }

            //evalua seleccion de opcion con clic sobre el pergamino de pregunta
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
                                pistaDarkholdTimer=0.0f;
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
                                    pistaDarkholdTimer=0.0f;
                                    ActExpEspej();
                                    actualizarRutaJugadorGrafo();
                                    historyPregunta(etapa);
                                }
                            }
                        }else{
                            ultimoResultadoPregunta=-1;
                            perderLibro("No era la respuesta esperada");
                        }
                        glutPostRedisplay();
                        return;
                    }
                }
            }

            mousePresionadoJuego=1;
            prevMouseXJuego=x;
            prevMouseYJuego=y;
        }else{
            mousePresionadoJuego=0;
        }
    }
}

//gira la vista al arrastrar el raton con el boton izquierdo presionado
void mouseMov(int x, int y){
    if(juegoPausado) return;
    if(mousePresionadoJuego){
        giroY-=(float)(x-prevMouseXJuego)*0.45f;
        giroX-=(float)(y-prevMouseYJuego)*0.45f;
        if(giroX>60.0f) giroX=60.0f;
        if(giroX<-60.0f) giroX=-60.0f;
        prevMouseXJuego=x;
        prevMouseYJuego=y;
        glutPostRedisplay();
    }
}

//punto de entrada e inicializacion de OpenGL, GLUT y recursos
int main(int argc, char **argv){
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE|GLUT_RGB|GLUT_DEPTH);
    glutInitWindowSize(anchoVentana, altoVentana);
    glutCreateWindow("Umbral de Cenizas");

    //habilita prueba de profundidad, normales unitarias, sombreado suave y dos luces
    glEnable(GL_DEPTH_TEST); glEnable(GL_NORMALIZE); glShadeModel(GL_SMOOTH);
    glClearColor(0.46f, 0.42f, 0.52f, 1.0f);
    glEnable(GL_LIGHTING); glEnable(GL_LIGHT0); glEnable(GL_LIGHT1);
    glLightfv(GL_LIGHT0, GL_AMBIENT, sala_light_ambient);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, sala_light_diffuse);
    glLightfv(GL_LIGHT0, GL_SPECULAR, sala_light_specular);
    glLightfv(GL_LIGHT1, GL_AMBIENT, spot_ambient);
    glLightfv(GL_LIGHT1, GL_DIFFUSE, spot_diffuse);

    //inicializa estado, grafo de navegacion y texturas procedurales y externas
    initCierre();
    inicializarGrafoRutas();
    actualizarRutaJugadorGrafo();
    cargarTexturaProcedural();
    cargarTexturasCuartoOscuro();
    cargarTexturaLiberacion();

    //registra callbacks de renderizado, entrada y bucle principal
    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutKeyboardFunc(keyboard);
    glutSpecialFunc(specialKeys);
    glutMouseFunc(mouse);
    glutMotionFunc(mouseMov);
    glutTimerFunc(16, timerJuego, 0);
    apilarZona(1);
    encolarAviso("La puerta principal permanece sellada.");
    glutMainLoop();
    return 0;
}
