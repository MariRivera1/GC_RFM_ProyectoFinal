#ifndef CUARTO_OSCURO_H
#define CUARTO_OSCURO_H
//velas
void iniciarCuartoOscuro(void);
void encenderVela(int idx);
void avanzarRev(void);
int hayMuroOscuro(float x, float z); //ver si choca o colisiona al muro
void inteRoomOscuro(void); //iteracion con el espejo
void renderEnteOscuro(void); //ente
void cuartoOscuro(void); //dibuja el cuarto

#endif