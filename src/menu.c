#include "raylib.h"
#include <stdio.h>
#include <stdlib.h>

//funcion que ejecuta la cinematica introductoria
int EjecutarCinematica(int ancho, int alto, int audioCargado, Music audioCine);

//busca un archivo probando distintas rutas base relativas y guarda la ruta valida en 'out'
static int rutasMenu(const char *relativa, char *out, size_t tamOut){
    const char *bases[]={"", "GC_RFM_ProyectoFinal/", "../", "../../GC_RFM_ProyectoFinal/"};
    for(int i=0; i<4; i++){
        snprintf(out, tamOut, "%s%s", bases[i], relativa);
        if(FileExists(out)) return 1;
    }
    snprintf(out, tamOut, "%s", relativa);
    return 0;
}

int EjecutarJuego(int ancho, int alto){
    (void)ancho;
    (void)alto;

    char rutaExe[240];
    int encontrado=rutasMenu("bin/sala_gl.exe", rutaExe, sizeof(rutaExe));
    if(!encontrado){
        encontrado=rutasMenu("sala_gl.exe", rutaExe, sizeof(rutaExe));
    }

    if(!encontrado){
        printf("No se pudo encontrar sala_gl.exe. Compilalo primero.\n");
        return 0;
    }

    //convierte '/' a '\' para que system() en Windows lo ejecute sin error
    for(int i=0; rutaExe[i]!='\0'; i++){
        if(rutaExe[i]=='/') rutaExe[i]='\\';
    }

    int estado=system(rutaExe);
    if(estado!=0){
        printf("No se pudo abrir %s. Verifica sus DLL.\n", rutaExe);
    }
    return 0;
}

int main(void){
    const int ancho=1024, alto=640;
    InitWindow(ancho, alto, "Umbral de Cenizas: El Juicio final");
    InitAudioDevice();

    Music audioCine={0};
    int audioCargado=0;
    char rutaAudio[240];
    if(rutasMenu("assets/cinematica/cinematica.mp3", rutaAudio, sizeof(rutaAudio))){
        audioCine=LoadMusicStream(rutaAudio);
        if(audioCine.stream.buffer!=NULL){
            audioCargado=1;
            audioCine.looping=false;
            SetMusicVolume(audioCine, 0.9f);
        }
    }

    int salir=0;
    SetTargetFPS(60);

    while(!WindowShouldClose() && !salir){
        if(IsKeyPressed(KEY_ONE)){
            int accion=EjecutarCinematica(ancho, alto, audioCargado, audioCine);
            if(accion==1) EjecutarJuego(ancho, alto);
        }
        else if(IsKeyPressed(KEY_TWO)){
            EjecutarJuego(ancho, alto);
        }
        else if(IsKeyPressed(KEY_THREE)){
            salir=1;
        }

        BeginDrawing();
            ClearBackground((Color){18, 15, 24, 255});
            DrawText("UMBRAL DE CENIZAS: EL JUICIO DE LA MENTE", 110, 120, 30, RAYWHITE);
            DrawText("[1] Cinematica del juego", 160, 230, 22, GOLD);
            DrawText("[2] Jugar", 160, 275, 22, SKYBLUE);
            DrawText("[3] Salir", 160, 320, 22, LIGHTGRAY);
        EndDrawing();
    }

    if(audioCargado) UnloadMusicStream(audioCine);
    CloseAudioDevice();
    CloseWindow();
    return 0;
}