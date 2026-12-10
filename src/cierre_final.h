#ifndef CIERRE_FINAL
#define CIERRE_FINAL

//variables globales de estado para el cierre de la partida
extern int libros;
extern int flamas;
extern int llaveSalida;
extern int PuertaSalida;
extern int estadoFin; //0=jugando, 1=gano, 2=murio

//funciones de inicializacion, inventario, persecucion y cierre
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