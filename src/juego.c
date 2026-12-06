#include "raylib.h"
//pruebas
int EjecutarJuego(int ancho,int alto) {
    while(!WindowShouldClose()) {
        if(IsKeyPressed(KEY_M)||IsKeyPressed(KEY_ESCAPE))return 2;

        BeginDrawing();
            // fondo negro puro
            ClearBackground(BLACK);
            DrawText("Juego (ventana negra) - [M] para volver al menu",24,24,18,GRAY);
        EndDrawing();
    }

    return 0;
}