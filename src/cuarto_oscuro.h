#ifndef CUARTO_OSCURO_H
#define CUARTO_OSCURO_H

//interfaz del cuarto oscuro: texturas procedurales, colisiones, velas, ente y espejo final
extern const float velasPos[4][2];

void cargarTexturasCuartoOscuro(void);
void liberarTexturasCuartoOscuro(void);

int velaEsRoja(int idx);
int celdaBloqueadaOscuro(float x, float z);
int hayMuroOscuro(float x, float z);
void iniciarCuartoOscuro(void);
void encenderVela(int idx);
void avanzarRev(void);
void inteRoomOscuro(void);
void renderEnteOscuro(void);
void cuartoOscuro(void);

#endif