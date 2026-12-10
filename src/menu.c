#include "raylib.h"
#include <stdio.h>
#include <stdlib.h>

//declaracion de funcion de la API de Windows para ajustar variables de entorno del proceso
int __stdcall SetEnvironmentVariableA(const char *lpName, const char *lpValue);
//funcion que ejecuta la cinematica introductoria
int EjecutarCinematica(int ancho, int alto, int audioCargado, Music audioCine);

int EjecutarJuego(int ancho, int alto){
    (void)ancho;
    (void)alto; 

    //agrega la carpeta de Graficacion al PATH para que el ejecutable encuentre sus DLL necesarias
    SetEnvironmentVariableA("PATH", "C:\\Users\\river\\Documents\\Estructura\\Graficacion"); //uso archivos fregluth

    //ejecuta el binario del juego y verifica si abrio correctamente
    int estado=system("build\\sala_gl.exe");
    if(estado!=0){
        printf("No se pudo abrir build\\sala_gl.exe. Compilalo primero.\n");
    }
    return 0;
}

//busca un archivo probando distintas rutas base relativas y guarda la ruta valida en 'out'
static int rutasMenu(const char *relativa, char *out, size_t tamOut){
    const char *bases[]={"", "GC_RFM_ProyectoFinal/", "../", "../../GC_RFM_ProyectoFinal/"};
    for (int i=0; i<4; i++) {
        snprintf(out, tamOut, "%s%s", bases[i], relativa);
        if(FileExists(out)) return 1; //archivo encontrado
    }
    snprintf(out, tamOut, "%s", relativa);
    return 0; //no se encontro en ninguna ruta base
}

int main(void){
    //configuracion inicial de la ventana y el sistema de audio con raylib
    const int ancho=1024, alto=640;
    InitWindow(ancho, alto, "Umbral de Cenizas: El Juicio final");
    InitAudioDevice();

    //carga el de audio para la cinematica
    Music audioCine={0};
    int audioCargado=0;
    char rutaAudio[240];
    if(rutasMenu("assets/cinematica/cinematica.mp3", rutaAudio, sizeof(rutaAudio))) {
        audioCine=LoadMusicStream(rutaAudio);
        if(audioCine.stream.buffer!=NULL) {
            audioCargado=1;
            audioCine.looping=false; //reproduce una sola vez por cinematica
            SetMusicVolume(audioCine, 0.9f);
        }
    }

    int salir=0;
    SetTargetFPS(60); //limita el bucle principal a 60 cuadros por segundo

    //bucle principal del menu inicial
    while(!WindowShouldClose() && !salir)
    {
        //reproduce la cinematica y, si devuelve 1, inicia el juego
        if(IsKeyPressed(KEY_ONE)) {
            int accion=EjecutarCinematica(ancho, alto, audioCargado, audioCine);
            if(accion==1) EjecutarJuego(ancho, alto);
        }
        // Opcion 2 entra directo al juego sin cinematica
        else if(IsKeyPressed(KEY_TWO)){
            EjecutarJuego(ancho, alto);
        }
        // Opcion 3 marca la bandera para salir del bucle y cerrar el programa
        else if(IsKeyPressed(KEY_THREE)) {
            salir=1;
        }

        //renderizado de la interfaz del menu
        BeginDrawing();
            ClearBackground((Color){18, 15, 24, 255}); // Fondo oscuro purpura/carbon
            DrawText("UMBRAL DE CENIZAS: EL JUICIO DE LA MENTE", 110, 120, 30, RAYWHITE);
            DrawText("[1] Cinematica del juego", 160, 230, 22, GOLD);
            DrawText("[2] Jugar", 160, 275, 22, SKYBLUE);
            DrawText("[3] Salir", 160, 320, 22, LIGHTGRAY);
        EndDrawing();
    }

    //limpieza ordenada de recursos de audio y ventana antes de terminar
    if(audioCargado) UnloadMusicStream(audioCine);
    CloseAudioDevice();
    CloseWindow();
    return 0;
}