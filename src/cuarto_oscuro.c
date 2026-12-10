#include <GL/glut.h>
#include <math.h>
#include <stdio.h>
#include "cuarto_oscuro.h"
#include "protagonista.h"
#include "cierre_final.h"

#define PI 3.14159265f
#define OSC_FILAS 11
#define OSC_COLS 7
#define OSC_TAM_BLOQUE 1.8f
#define TEX_PROC_W 64
#define TEX_PROC_H 64

//variables externas compartidas con juego.c
extern float camX, camZ, giroY, giroX;
extern int zonaActual;
extern int juegoPausado;
extern int rostroVisibleEspejo;
extern int auraDarkholdActiva;
extern float AuraRoja;
extern float shakeTimer, shakeIntensidad;
extern int keypadAbierto;
extern int modoKeypad7003;
extern char codigoIngresado[8];
extern int papelOscuroEnInventario;
extern int puertaOscuraAbierta;
extern int velasEncendidas[4];
extern int velaRojaDarkhold[4];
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
extern int esperarClicRealidad;
extern int aceptacionActiva;
extern int terceraPersonaActiva;
extern float rotCuerpo3P;
extern int ultimoResultadoPregunta;
extern int dialogoActivo;

//funciones externas definidas en juego.c y rostro
extern void ActExpEspej(void);
extern void abrirDialogo(const char *titulo, const char *t1, const char *t2, int modoRetrato);
extern void encolarAviso(const char *texto);
extern void apilarZona(int zona);
extern void actualizarRutaJugadorGrafo(void);
extern void otorgarLlave(void);
extern void material(float ar, float ag, float ab, float dr, float dg, float db, float sr, float sg, float sb, float brillo);
extern void caja(float x, float y, float z, float ancho, float alto, float prof);
extern void cajaTexturizadaConTex(GLuint texId, int texCargada, float x, float y, float z,
                                  float ancho, float alto, float prof, float repU, float repV);
extern void cilindro(float x, float y, float z, float radio, float alto, int lados);
extern void espejo(float cx, float cy, float cz);
extern void rostroEnEspejo(float cx, float cy, float cz);
extern void auraEspejo(float cx, float cy, float cz);
extern void flama(float x, float y, float z, int esRoja);
extern void establecerExpresionVillanoEspejo(int exp);

//texturas procedurales exclusivas del cuarto oscuro
static GLuint texProceduralRoca=0;
static int texProceduralRocaCargada=0;
static GLuint texProceduralPisoOscuro=0;
static int texProceduralPisoOscuroCargada=0;
static GLuint texProceduralTechoOscuro=0;
static int texProceduralTechoOscuroCargada=0;

//mapa de bloques del pasillo y cuarto oscuro (1 muro, 0 libre)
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

//coordenadas (X, Z) de las 4 velas del altar en el cuarto oscuro
const float velasPos[4][2]={
    {0.0f, 10.6f},
    {-3.2f, 5.4f},
    {3.2f, 5.4f},
    {0.0f, 0.4f}
};

//coordenadas (X, Z) de los 4 pilares con marcas de clave en el cuarto oscuro
static const float simbolosPos[4][2]={
    {-3.6f, 2.2f},
    {3.6f, 2.2f},
    {-3.6f, -1.8f},
    {3.6f, -1.8f}
};
static const char *simbolosEtiqueta[4]={"7", "0", "0", "3"};

//posicion central del espejo al fondo de la sala
static const float espejoFinalX=0.0f;
static const float espejoFinalZ=-4.2f;

//genera textura procedural rocosa con vetas irregulares y juntas de piedra para el cuarto oscuro
static void cargarTexturaRocaOscura(void){
    if(texProceduralRocaCargada) return;
    GLubyte roca[TEX_PROC_H][TEX_PROC_W][3];

    //sintetiza cada texel mezclando ruido pseudoaleatorio con ondas seno/coseno para grietas
    for(int i=0; i<TEX_PROC_H; i++){
        for(int j=0; j<TEX_PROC_W; j++){
            unsigned int h=(unsigned int)(i*73856093u ^ j*19349663u ^ (i/8)*83492791u);
            h=(h^(h>>13))*1274126177u;
            int grano=(int)((h>>24)&0x1F);

            int onda1=(int)(12.0f*sinf((float)j*0.22f + (float)i*0.09f));
            int onda2=(int)(7.0f*cosf((float)i*0.28f - (float)j*0.11f));
            int grietaHorizontal=((i + onda1 + 64)%16 == 0);
            int grietaVertical=((j + onda2 + 64)%16 == 0);
            int vetaRoca=(((i*5 + j*2 + (onda1>>1)) & 0x18) == 0);

            if(grietaHorizontal || grietaVertical){
                roca[i][j][0]=122;
                roca[i][j][1]=116;
                roca[i][j][2]=128;
            }else if(vetaRoca){
                roca[i][j][0]=(GLubyte)(182 + (grano>>2));
                roca[i][j][1]=(GLubyte)(176 + (grano>>2));
                roca[i][j][2]=(GLubyte)(188 + (grano>>2));
            }else{
                roca[i][j][0]=(GLubyte)(218 + (grano>>1));
                roca[i][j][1]=(GLubyte)(214 + (grano>>1));
                roca[i][j][2]=(GLubyte)(226 + (grano>>1));
            }
        }
    }

    //registra la textura 2D en memoria de video con repeticion continua
    glGenTextures(1, &texProceduralRoca);
    glBindTexture(GL_TEXTURE_2D, texProceduralRoca);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, TEX_PROC_W, TEX_PROC_H, 0,
                 GL_RGB, GL_UNSIGNED_BYTE, roca);
    texProceduralRocaCargada=1;
}

//genera textura procedural de losas de piedra para el piso del cuarto oscuro
static void cargarTexturaPisoOscuro(void){
    if(texProceduralPisoOscuroCargada) return;
    GLubyte piso[TEX_PROC_H][TEX_PROC_W][3];

    //alterna el desplazamiento por fila para formar bloques escalonados tipo mamposteria
    for(int i=0; i<TEX_PROC_H; i++){
        for(int j=0; j<TEX_PROC_W; j++){
            int filaLosa=i/16;
            int offsetJ=(filaLosa%2==0) ? 0 : 16;
            int jj=(j + offsetJ)%64;
            int junta=(i%16==0 || jj%32==0);
            int diagonal=((i + jj)%32 == 0);

            if(junta){
                piso[i][j][0]=104;
                piso[i][j][1]=100;
                piso[i][j][2]=116;
            }else if(diagonal){
                piso[i][j][0]=174;
                piso[i][j][1]=170;
                piso[i][j][2]=188;
            }else{
                piso[i][j][0]=214;
                piso[i][j][1]=212;
                piso[i][j][2]=228;
            }
        }
    }

    glGenTextures(1, &texProceduralPisoOscuro);
    glBindTexture(GL_TEXTURE_2D, texProceduralPisoOscuro);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, TEX_PROC_W, TEX_PROC_H, 0,
                 GL_RGB, GL_UNSIGNED_BYTE, piso);
    texProceduralPisoOscuroCargada=1;
}

//genera textura procedural de casetones y vigas para el techo del cuarto oscuro
static void cargarTexturaTechoOscuro(void){
    if(texProceduralTechoOscuroCargada) return;
    GLubyte techo[TEX_PROC_H][TEX_PROC_W][3];

    //dibuja cuadricula de vigas gruesas, molduras internas y centro iluminado
    for(int i=0; i<TEX_PROC_H; i++){
        for(int j=0; j<TEX_PROC_W; j++){
            int vigaMayor=(i%32<4 || j%32<4);
            int moldura=(i%32==4 || i%32==27 || j%32==4 || j%32==27);
            int centro=((i%32>=12 && i%32<=19) && (j%32>=12 && j%32<=19));

            if(vigaMayor){
                techo[i][j][0]=112;
                techo[i][j][1]=108;
                techo[i][j][2]=124;
            }else if(moldura){
                techo[i][j][0]=162;
                techo[i][j][1]=158;
                techo[i][j][2]=176;
            }else if(centro){
                techo[i][j][0]=228;
                techo[i][j][1]=224;
                techo[i][j][2]=240;
            }else{
                techo[i][j][0]=194;
                techo[i][j][1]=190;
                techo[i][j][2]=208;
            }
        }
    }

    glGenTextures(1, &texProceduralTechoOscuro);
    glBindTexture(GL_TEXTURE_2D, texProceduralTechoOscuro);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, TEX_PROC_W, TEX_PROC_H, 0,
                 GL_RGB, GL_UNSIGNED_BYTE, techo);
    texProceduralTechoOscuroCargada=1;
}

//inicializa todas las texturas procedurales del escenario oscuro
void cargarTexturasCuartoOscuro(void){
    cargarTexturaRocaOscura();
    cargarTexturaPisoOscuro();
    cargarTexturaTechoOscuro();
}

//libera de GPU las texturas procedurales al cerrar el programa
void liberarTexturasCuartoOscuro(void){
    if(texProceduralRocaCargada && texProceduralRoca!=0){
        glDeleteTextures(1, &texProceduralRoca);
        texProceduralRoca=0;
        texProceduralRocaCargada=0;
    }
    if(texProceduralPisoOscuroCargada && texProceduralPisoOscuro!=0){
        glDeleteTextures(1, &texProceduralPisoOscuro);
        texProceduralPisoOscuro=0;
        texProceduralPisoOscuroCargada=0;
    }
    if(texProceduralTechoOscuroCargada && texProceduralTechoOscuro!=0){
        glDeleteTextures(1, &texProceduralTechoOscuro);
        texProceduralTechoOscuro=0;
        texProceduralTechoOscuroCargada=0;
    }
}

//indica si la vela debe verse en tono rojo
int velaEsRoja(int idx){
    if(idx<0 || idx>=4) return 0;
    if(papelOscuroEnInventario || espejoListo || altarLiberado) return 1;
    return (velaRojaDarkhold[idx]!=0);
}

//revisa si una coordenada cae en un muro bloqueado del cuarto oscuro
int celdaBloqueadaOscuro(float x, float z){
    //permite cruzar el umbral de salida cuando la puerta ya fue desbloqueada
    if(puertaOscuraAbierta && fabsf(x)<=0.88f && z>=11.5f && z<=14.6f) return 0;
    //convierte posicion mundial (X, Z) a indices discretos de matrizOscura
    int col=(int)floorf((x + OSC_TAM_BLOQUE*0.5f)/OSC_TAM_BLOQUE) + (OSC_COLS/2);
    int fila=(OSC_FILAS-1) - (int)floorf(((z + 3.6f) + OSC_TAM_BLOQUE*0.5f)/OSC_TAM_BLOQUE);
    if(fila<0 || fila>=OSC_FILAS || col<0 || col>=OSC_COLS) return 1;
    return (matrizOscura[fila][col]==1);
}

//comprueba colision en las 4 esquinas del radio del jugador dentro del cuarto oscuro
int hayMuroOscuro(float x, float z){
    float r=0.42f;
    return celdaBloqueadaOscuro(x-r, z-r) ||
           celdaBloqueadaOscuro(x+r, z-r) ||
           celdaBloqueadaOscuro(x-r, z+r) ||
           celdaBloqueadaOscuro(x+r, z+r);
}

//prepara las variables e ilumina la entrada al cuarto oscuro
void iniciarCuartoOscuro(void){
    zonaActual=2;
    apilarZona(2);
    camX=0.0f;
    camZ=11.6f;
    giroY=0.0f;
    giroX=0.0f;
    espejoListo=0;
    velaActiva=-1;
    papelOscuroEnInventario=0;
    puertaOscuraAbierta=0;
    ultimoResultadoPregunta=0;
    enteOscActivo=0;
    enteOscX=0.0f;
    enteOscZ=6.8f;
    enteOscEmerg=0.0f;
    enteOscFase=0.0f;
    enteOscAturdido=0.0f;
    totalVelas=0;
    totalSimbolos=0;
    for(int i=0; i<4; i++){
        velasEncendidas[i]=0;
        velaRojaDarkhold[i]=0;
        simbolosVistos[i]=0;
    }
    actualizarFlamas(0);
    actualizarRutaJugadorGrafo();
    abrirDialogo("EL TRASFONDO",
                 "Cuatro velas guardan el eco de este lugar.",
                 "Enciendelas con [O] y al reunir las cuatro reclama la nota con [V].", 0);
    encolarAviso("El aire se vuelve denso entre las velas.");
}

//actualiza la escena conforme se prenden las velas del cuarto oscuro
void encenderVela(int idx){
    if(idx<0 || idx>=4 || velasEncendidas[idx]) return;
    velasEncendidas[idx]=1;
    totalVelas++;
    actualizarFlamas(totalVelas);
    actualizarRutaJugadorGrafo();

    //vela 1: aparece la sombra en observacion y se revela el rostro en el espejo
    if(totalVelas==1){
        enteOscActivo=1;
        enteOscX=0.0f;
        enteOscZ=6.8f;
        enteOscEmerg=0.35f;
        enteOscFase=0.0f;
        enteOscAturdido=0.0f;
        rostroVisibleEspejo=1;
        ActExpEspej();
        shakeTimer=0.45f;
        shakeIntensidad=0.035f;
        abrirDialogo("PRIMER DESTELLO",
                     "Una llama despierta y algo se forma entre las sombras.",
                     "Por ahora solo observa desde lejos... hasta que avance la noche.", 0);
        encolarAviso("Algo acaba de tomar forma en la penumbra.");
    //vela 2: el ente oscuro comienza la persecucion activa contra el jugador
    }else if(totalVelas==2){
        if(!enteOscActivo){
            enteOscActivo=1;
            enteOscX=0.0f;
            enteOscZ=6.8f;
            enteOscEmerg=0.80f;
        }
        shakeTimer=0.45f;
        shakeIntensidad=0.04f;
        abrirDialogo("PASOS EN LA SOMBRA",
                     "El murmullo se acerca y ahora va tras de ti.",
                     "Usa [Espacio] o [R] para frenarlo si te pisa los talones.", 0);
        encolarAviso("La sombra empieza a seguirte.");
    //vela 3: incrementa la tension antes del ultimo acertijo
    }else if(totalVelas<4){
        shakeTimer=0.45f;
        shakeIntensidad=0.04f;
        encolarAviso("Otra llama responde en la oscuridad.");
    //vela 4: habilita la nota del altar y activa el aura del espejo
    }else{
        rostroVisibleEspejo=1;
        auraDarkholdActiva=1;
        AuraRoja=4.5f;
        ActExpEspej();
        shakeTimer=0.60f;
        shakeIntensidad=0.05f;
        abrirDialogo("LAS CUATRO LLAMAS",
                     "El altar murmura que la nota esta lista para ti.",
                     "Pulsa [V] para recogerla antes de encarar el espejo.", 0);
        encolarAviso("Las cuatro velas arden. Pulsa [V] para tomar la nota.");
    }
}

//avanza los dialogos y la transicion final frente al espejo
void avanzarRev(void){
    pasoRevelacion++;

    //pasos 1 al 3: secuencia de dialogos de revelacion frente al espejo
    if(pasoRevelacion==1){
        ActExpEspej();
        abrirDialogo("EL REFLEJO (1/3)",
                     "¿Todavia no lo entiendes?",
                     "Haz clic o pulsa [Enter] para seguir escuchando.", 1);
    }else if(pasoRevelacion==2){
        ActExpEspej();
        abrirDialogo("EL REFLEJO (2/3)",
                     "Yo soy tu... la parte que intentaste silenciar.",
                     "Haz clic o pulsa [Enter] para mirar de frente.", 1);
    }else if(pasoRevelacion==3){
        ActExpEspej();
        abrirDialogo("EL REFLEJO (3/3)",
                     "Fuiste tu quien cerro estas puertas y levanto estos muros.",
                     "No puedes seguir huyendo.", 1);
    //paso 4: pausa interactiva esperando clic para aceptar la realidad
    }else if(pasoRevelacion==4){
        dialogoActivo=0;
        esperarClicRealidad=1;
        ActExpEspej();
    //paso 5: cambia a tercera persona, abre la puerta del pasillo y entrega la llave
    }else if(pasoRevelacion==5){
        esperarClicRealidad=0;
        revelacionActiva=0;
        aceptacionActiva=1;
        terceraPersonaActiva=1;
        rotCuerpo3P=180.0f;
        rostroVisibleEspejo=1;
        establecerExpresionVillanoEspejo(0);
        puertaOscuraAbierta=1;
        enteOscActivo=1;
        enteOscEmerg=1.0f;
        shakeTimer=0.65f;
        shakeIntensidad=0.05f;
        otorgarLlave();
        abrirDialogo("VERDAD ACEPTADA",
                     "La salida del pasillo cedio y la llave ya es tuya.",
                     "Regresa a la sala principal y abre la puerta sellada con [P].", 1);
        encolarAviso("La puerta del pasillo se abrio. Vuelve a la sala.");
    }else{
        esperarClicRealidad=0;
        revelacionActiva=0;
        pasoRevelacion=0;
        dialogoActivo=0;
    }
}

//resuelve el uso del espejo, marcas del muro o velas en la zona oscura
void inteRoomOscuro(void){
    float dxEsp=camX-espejoFinalX;
    float dzEsp=camZ-espejoFinalZ;
    float distEsp=sqrtf(dxEsp*dxEsp+dzEsp*dzEsp);

    //exige recoger la nota del inventario antes de interactuar con el espejo final
    if(totalVelas>=4 && !papelOscuroEnInventario){
        encolarAviso("Pulsa [V] primero para recoger la nota que dejaron las velas.");
        return;
    }

    //interaccion con el espejo: primero pide clave en keypad y luego dispara la revelacion
    if(totalVelas>=4 && distEsp<=3.8f){
        if(!espejoListo){
            modoKeypad7003=1;
            codigoIngresado[0]='\0';
            keypadAbierto=1;
            encolarAviso("Introduce la combinacion anotada para abrir el espejo.");
        }else if(!altarLiberado){
            altarLiberado=1;
            rostroVisibleEspejo=1;
            auraDarkholdActiva=1;
            AuraRoja=4.5f;
            shakeTimer=0.70f;
            shakeIntensidad=0.06f;
            revelacionActiva=1;
            pasoRevelacion=0;
            avanzarRev();
            encolarAviso("El cristal se abre y muestra tu verdad.");
        }else{
            otorgarLlave();
            encolarAviso("La salida del pasillo ya esta abierta.");
        }
        return;
    }

    //revisa cercania con alguno de los 4 pilares que revelan digitos del codigo
    for(int s=0; s<4; s++){
        float dx=camX-simbolosPos[s][0];
        float dz=camZ-simbolosPos[s][1];
        if(sqrtf(dx*dx+dz*dz)<=1.8f){
            if(!simbolosVistos[s]){
                simbolosVistos[s]=1;
                totalSimbolos++;
            }
            char l1[120], l2[120];
            snprintf(l1, sizeof(l1), "Marca [%d/4] grabada en el muro: '%s'.",
                     totalSimbolos, simbolosEtiqueta[s]);
            snprintf(l2, sizeof(l2), "Velas encendidas: %d/4. Busca las llamas con [O].",
                     totalVelas);
            abrirDialogo("MARCA EN LA PIEDRA", l1, l2, 0);
            encolarAviso("Marca de piedra registrada.");
            return;
        }
    }

    //revisa cercania con las 4 velas para lanzar el acertijo correspondiente
    for(int i=0; i<4; i++){
        float dx=camX-velasPos[i][0];
        float dz=camZ-velasPos[i][1];
        if(sqrtf(dx*dx+dz*dz)<=2.1f){
            if(!velasEncendidas[i]){
                velaActiva=i;
                ultimoResultadoPregunta=0;
                encolarAviso("Responde (1, 2 o 3) para encender esta vela.");
            }else{
                encolarAviso("Esta vela ya esta encendida.");
            }
            return;
        }
    }

    if(distEsp<=4.2f){
        char faltan[120];
        snprintf(faltan, sizeof(faltan), "Aun faltan llamas por despertar (%d/4).", totalVelas);
        encolarAviso(faltan);
        return;
    }

    encolarAviso("Acercate a una vela para encenderla o ve hacia el espejo.");
}

//renderiza la presencia oscura dentro del cuarto oscuro
void renderEnteOscuro(void){
    if(zonaActual!=2 || !enteOscActivo) return;

    //calcula altura emergente y detiene oscilacion si el juego o el ente estan congelados
    float subida=enteOscEmerg;
    if(subida<0.2f) subida=0.2f;
    int congelado=(juegoPausado || keypadAbierto || revelacionActiva || esperarClicRealidad || enteOscAturdido>0.0f || totalVelas<2);
    float osc=congelado ? 0.0f : sinf(enteOscFase)*0.05f;

    glPushMatrix();
        //orienta el cuerpo de la entidad hacia la posicion actual del jugador
        glTranslatef(enteOscX, 0.0f, enteOscZ);
        float angMirar=atan2f(camX-enteOscX, camZ-enteOscZ)*(180.0f/PI);
        glRotatef(angMirar, 0.0f, 1.0f, 0.0f);
        glScalef(1.0f, subida, 1.0f);

        //cambia material del cuerpo si el ente se encuentra aturdido
        if(enteOscAturdido>0.0f)
            material(0.32f, 0.20f, 0.10f, 0.55f, 0.35f, 0.14f, 0.20f, 0.14f, 0.06f, 12.0f);
        else
            material(0.10f, 0.03f, 0.07f, 0.22f, 0.05f, 0.12f, 0.22f, 0.05f, 0.10f, 16.0f);
        cilindro(0.0f, 0.56f, 0.0f, 0.20f, 1.08f, 14);

        //cabeza y extremidades superiores de la entidad
        glPushMatrix();
            glTranslatef(0.0f, 1.26f+osc, 0.0f);
            glScalef(0.86f, 1.15f, 0.86f);
            glutSolidSphere(0.18f, 14, 14);
        glPopMatrix();

        caja(-0.26f, 0.88f+osc, 0.12f, 0.10f, 0.50f, 0.10f);
        caja( 0.26f, 0.88f-osc, 0.12f, 0.10f, 0.50f, 0.10f);

        //ojos emisivos sin iluminacion escena (amarillos aturdido, rojos activo)
        glDisable(GL_LIGHTING);
        if(enteOscAturdido>0.0f) glColor3f(1.0f, 0.78f, 0.22f);
        else glColor3f(1.0f, 0.15f, 0.22f);
        glPushMatrix(); glTranslatef(-0.06f, 1.28f+osc, 0.15f); glutSolidSphere(0.032f, 10, 10); glPopMatrix();
        glPushMatrix(); glTranslatef( 0.06f, 1.28f+osc, 0.15f); glutSolidSphere(0.032f, 10, 10); glPopMatrix();
        glEnable(GL_LIGHTING);
    glPopMatrix();
}

//arma el escenario completo del pasillo y cuarto oscuro
void cuartoOscuro(void){
    float zSalidaOsc=13.5f;

    //recorre la cuadricula matrizOscura para construir piso, techo y muros procedurales
    for(int fila=0; fila<OSC_FILAS; fila++){
        for(int col=0; col<OSC_COLS; col++){
            float x=(col-(OSC_COLS/2))*OSC_TAM_BLOQUE;
            float z=((OSC_FILAS-1)-fila)*OSC_TAM_BLOQUE - 3.6f;

            if(!(puertaOscuraAbierta && col==(OSC_COLS/2) && fila==(OSC_FILAS-1))){
                material(0.20f, 0.18f, 0.26f, 0.36f, 0.33f, 0.46f, 0.06f, 0.06f, 0.08f, 10.0f);
                cajaTexturizadaConTex(texProceduralPisoOscuro, texProceduralPisoOscuroCargada,
                                      x, -0.025f, z, OSC_TAM_BLOQUE-0.02f, 0.05f, OSC_TAM_BLOQUE-0.02f, 1.5f, 1.5f);
            }
            material(0.16f, 0.15f, 0.22f, 0.30f, 0.28f, 0.40f, 0.05f, 0.05f, 0.07f, 8.0f);
            cajaTexturizadaConTex(texProceduralTechoOscuro, texProceduralTechoOscuroCargada,
                                  x, 3.225f, z, OSC_TAM_BLOQUE, 0.05f, OSC_TAM_BLOQUE, 1.5f, 1.5f);

            if(matrizOscura[fila][col]==1){
                material(0.28f, 0.24f, 0.30f, 0.48f, 0.42f, 0.50f, 0.06f, 0.06f, 0.07f, 10.0f);
                cajaTexturizadaConTex(texProceduralRoca, texProceduralRocaCargada,
                                      x, 1.60f, z, OSC_TAM_BLOQUE, 3.20f, OSC_TAM_BLOQUE, 2.0f, 3.0f);
            }
        }
    }

    //marco arquitectonico de la puerta al final del pasillo
    material(0.28f, 0.20f, 0.22f, 0.48f, 0.36f, 0.38f, 0.12f, 0.10f, 0.10f, 12.0f);
    caja(-0.92f, 1.35f, zSalidaOsc, 0.18f, 2.70f, 0.22f);
    caja( 0.92f, 1.35f, zSalidaOsc, 0.18f, 2.70f, 0.22f);
    caja( 0.00f, 2.62f, zSalidaOsc, 2.02f, 0.18f, 0.22f);

    //renderiza hoja cerrada o puerta abatida a 80 grados con umbral negro de salida
    if(!puertaOscuraAbierta){
        material(0.28f, 0.20f, 0.18f, 0.48f, 0.36f, 0.32f, 0.12f, 0.10f, 0.10f, 12.0f);
        caja(0.0f, 1.26f, zSalidaOsc, 1.68f, 2.52f, 0.14f);
        material(0.55f, 0.42f, 0.18f, 0.85f, 0.65f, 0.25f, 0.25f, 0.20f, 0.10f, 18.0f);
        caja(0.56f, 1.20f, zSalidaOsc-0.09f, 0.08f, 0.18f, 0.06f);
    }else{
        material(0.26f, 0.18f, 0.20f, 0.44f, 0.32f, 0.34f, 0.12f, 0.10f, 0.10f, 12.0f);
        glPushMatrix();
            glTranslatef(-0.82f, 1.26f, zSalidaOsc-0.65f);
            glRotatef(80.0f, 0.0f, 1.0f, 0.0f);
            caja(0.0f, 0.0f, 0.0f, 1.55f, 2.50f, 0.12f);
        glPopMatrix();

        glDisable(GL_LIGHTING);
        glDisable(GL_FOG);
        glColor3f(0.0f, 0.0f, 0.0f);
        glPushMatrix();
            glTranslatef(0.0f, 1.26f, zSalidaOsc + 0.03f);
            glScalef(1.66f, 2.52f, 0.16f);
            glutSolidCube(1.0f);
        glPopMatrix();
        glEnable(GL_FOG);
        glEnable(GL_LIGHTING);
    }

    //dibuja los 4 pedestales, velas cilindricas y sus flamas dinamicas
    for(int i=0; i<4; i++){
        float vx=velasPos[i][0];
        float vz=velasPos[i][1];
        material(0.26f, 0.20f, 0.34f, 0.46f, 0.36f, 0.58f, 0.12f, 0.10f, 0.16f, 12.0f);
        caja(vx, 0.26f, vz, 0.42f, 0.52f, 0.42f);
        material(0.62f, 0.54f, 0.48f, 0.90f, 0.82f, 0.74f, 0.12f, 0.12f, 0.10f, 10.0f);
        cilindro(vx, 0.70f, vz, 0.095f, 0.38f, 14);
        if(velasEncendidas[i]){
            flama(vx, 0.96f, vz, velaEsRoja(i));
        }
    }

    //dibuja los 4 pilares con esferas indicadoras de marcas descubiertas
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

    //renderiza el espejo central, el rostro reflejado, el personaje 3P y la entidad
    espejo(espejoFinalX, 1.95f, espejoFinalZ);
    rostroEnEspejo(espejoFinalX, 1.95f, espejoFinalZ);
    auraEspejo(espejoFinalX, 1.95f, espejoFinalZ);
    if(terceraPersonaActiva){
        cuerpoProtagonista3P(camX, 0.0f, camZ, rotCuerpo3P);
    }
    renderEnteOscuro();
}