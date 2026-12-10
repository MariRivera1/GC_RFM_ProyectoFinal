#ifndef CIERRE_FINAL_H
#define CIERRE_FINAL_H

extern int libros;
extern int flamas;
extern int llaveSalida;
extern int PuertaSalida;
extern int estadoFin; //0=jugando, 1=gano, 2=murio

void initCierre(void);
void restarLibro(const char *av);
void actualizarFlamas(int n);
void darLlaveSalida(float *cx, float *cz);
void dibujarPuertaSalida(float x, float z);
void moverEntePersecucion(float *ex, float *ez, float tx, float tz, float vel, int aturdido);
void quitarVidaFinal(int dmg, const char *av);
void hudCierre(int w, int h, int usosDh, int maxDh);
void finJuego2D(int w, int h);

#endif