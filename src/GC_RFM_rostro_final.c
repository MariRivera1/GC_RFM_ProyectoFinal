/*
El archivo vertices.txt contiene los puntos de mi rostro en un rango de -1 a 1
El archivo fue obtenido mediante un programas llamado capturador.c (elaboración propia),
este archivo carga la foto de mi rostro y yo coloco exactamente 65 puntos en areas especificas
una vez finalizado los 65 puntos se guardan y puedo empezar a jugar con los puntos para crear los aspectos
de feliz, enojado y triste.

Nota: con ayuda de la IA, le pedi que tomara todos los puntos(vertices.txt, vertices_enojado.txt
vertices_feliz.txt y vertices_enojado.txt) y extrajera unicamente los puntos que cambiaban, de ahi salen
los puntos de la funcion aplicarExpresion. Asi mismo le pedi a la IA puntos de Z acorde a mis puntos ya establecidos
*/
//para que gl_triangules y gl_lines puedan estar al mismo tiempo use glEnable(GL_POLYGON_OFFSET_FILL);
//glPolygonOffset(1.0f, 1.0f); eso hace que el rostro se empuje un poco hacia atras y gl_lines este enfrente y no esten empalmadas


#include <GL/glut.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h> //para calculos de vectores normales y circulos de los ojos

#define TOTAL_PUNTOS 65
#define PI 3.1415926 //valor de pi para trazar los ojos 
#define TEX_WIDTH 64
#define TEX_HEIGHT 64
static GLuint textura_id=0;
static int expresionActivaEspejo=0;

typedef struct{ //id, nombre y coordenadas
    int id;
    char nombre[32];
    float x,y,z;
    float u, v; //Coordenadas de textura normalizadas [0.0, 1.0]
}Vertice;

Vertice verticesBase[TOTAL_PUNTOS]; //Mantiene las coordenadas originales para no perder las coordenadas base al deformar
Vertice vertices[TOTAL_PUNTOS]; //coordenadas en uso, este es el que sufre los cambios en feliz, enoado o triste
//Variables de transformacion y camara interactiva
float rotX=0.0f,rotY=0.0f; 
float zoom=2.3f; 
int prevMouseX,prevMouseY;//guardan la ultima posicion del cursor 
int mousePresionado=0; 
float trasx=0.0f, trasy= 0.0f, trasz=0.0f;
float escala=1.0f;

int mostrarMalla=0; 

const GLfloat light_position[]={2.2f,2.5f,3.2f,1.0f};//posicion X,Y,Z  para definir la nariz
const GLfloat light_ambient[]={0.35f,0.33f,0.32f,1.0f};// sombras suaves
const GLfloat light_diffuse[]={0.65f,0.62f,0.58f,1.0f};//luz directa atenuada 
const GLfloat light_specular[]={0.15f,0.15f,0.15f,1.0f};//reflejo 

//material de la piel
const GLfloat mat_piel_ambient[] ={0.76f,0.58f,0.48f, 1.0f };
const GLfloat mat_piel_diffuse[]={0.84f,0.64f,0.54f, 1.0f };
const GLfloat mat_piel_specular[]={0.10f,0.09f,0.08f,1.0f };
const GLfloat mat_piel_shininess[]={ 10.0f }; 

// Labio superior
const GLfloat mat_labio_sup_ambient[]={0.08f,0.015f,0.02f,1.0f};
const GLfloat mat_labio_sup_diffuse[]={0.19f,0.040f,0.055f,1.0f};
const GLfloat mat_labio_sup_specular[]={0.02f,0.01f,0.01f,1.0f}; 
const GLfloat mat_labio_sup_shininess[]={2.0f};

// Labio inferior
const GLfloat mat_labio_inf_ambient[]={0.12f,0.025f,0.035f,1.0f};
const GLfloat mat_labio_inf_diffuse[]={0.30f,0.065f,0.085f,1.0f};
const GLfloat mat_labio_inf_specular[]={0.05f,0.02f,0.02f,1.0f}; 
const GLfloat mat_labio_inf_shininess[]={5.0f};

// Material del globo ocular
const GLfloat mat_ojo_ambient[]={0.05f,0.01f,0.015f,1.0f};
const GLfloat mat_ojo_diffuse[]={0.12f,0.02f,0.03f,1.0f};
const GLfloat mat_ojo_specular[]={0.35f,0.05f,0.08f,1.0f};
const GLfloat mat_ojo_shininess[]={32.0f};

//material del iris  
const GLfloat mat_iris_ambient[]={0.28f,0.16f,0.10f,1.0f};
const GLfloat mat_iris_diffuse[]={0.38f,0.22f,0.14f,1.0f};
const GLfloat mat_iris_specular[]={0.75f,0.70f,0.65f,1.0f};
const GLfloat mat_iris_shininess[]={65.0f}; //brillo  

//material de la pupila 
const GLfloat mat_pupila_ambient[]={0.02f,0.02f,0.02f,1.0f};
const GLfloat mat_pupila_diffuse[]={0.05f,0.05f,0.05f,1.0f};
const GLfloat mat_pupila_specular[]={0.90f,0.90f,0.90f,1.0f};
const GLfloat mat_pupila_shininess[]={90.0f};

//material de las cejas 
const GLfloat mat_ceja_ambient[]={0.22f,0.15f,0.12f,1.0f};
const GLfloat mat_ceja_diffuse[]={0.28f,0.18f,0.14f,1.0f};
const GLfloat mat_ceja_specular[]={0.02f,0.02f,0.02f,1.0f};
const GLfloat mat_ceja_shininess[]={4.0f};

// Tiara darkhold 
const GLfloat mat_tiara_ambient[]={0.18f,0.02f,0.04f,1.0f};
const GLfloat mat_tiara_diffuse[]={0.42f,0.04f,0.06f,1.0f};
const GLfloat mat_tiara_specular[]={0.05f,0.05f,0.05f,1.0f};
const GLfloat mat_tiara_shininess[]={5.0f};

//almacena la normal de cada vertice 
float normalesVertices[TOTAL_PUNTOS][3];

//----Fin de mi avance por ahora
//Esto lo ocupe en la primera versio, la fase 1 para el mallado
const int conexiones[][2]={
    //Contorno y mandibula
    {0,1},{1,3},{3,5},{5,7},{7,9},{9,11},{11,13},{13,12},
    {12,10},{10,8},{8,6},{6,4},{4,2},{2,0},
    //frente y entrecejo
    {0,14},{1,14},{2,14},{1,61},{61,14},{2,62},{62,14},{61,3},{62,4},{61,16},
    {61,17},{62,21},{62,20},{14,17},{14,20},{14,19},{19,17},{19,20},{19,36},
    //Cejas
    {15,16},{16,17},{15,18},{18,16},{18,17},{20,21},{21,22},
    {20,23},{21,23},{22,23},{17,36},{20,36},{15,25},{18,26},{23,31},{22,32},
    //ojos y parpados
    {24,25},{25,26},{26,27},{27,28},{28,29},{29,24},{15,24},{18,25},{17,27},
    {30,31},{31,32},{32,33},{33,34},{34,35},{35,30},{22,33},{23,32},{20,30},{17,26},{20,31},{27,36},{30,36},
    //nariz
    {36,63},{36,64},{36,38},{63,38},{64,38},{27,63},{30,64},{28,63},{35,64},{63,40},
    {64,41},{28,40},{35,41},{29,40},{34,41},{38,40},{38,41},{38,37},{40,37},{41,37},{40,39},{41,39},{37,39},
    //Surco 
    {40,42},{41,43},{39,44},{42,44},{43,44},
    //pomulos y parte facial lateral
    {3,55},{5,55},{24,55},{29,55},{55,59},{59,57},{5,57},{7,57},{59,40},{57,40},{57,47},{4,56},
    {6,56},{33,56},{34,56},{56,60},{60,58},{6,58},{8,58},{60,41},{58,41},{58,49},{40,47},{41,49},{29,59},{34,60},
    //filtrum y arco de cupido
    {44,45},{44,46},{44,48},{45,47},{46,49},{45,48},{46,48},{42,45},{43,46},
    //contorno de los labios
    {47,52},{53,49},{50,51},{52,51},{53,51},{48,50},{47,50},{49,50},
    //mandibula y menton
    {51,54},{57,9},{58,10},{47,9},{49,10},{47,11},{49,12},{54,11},{54,53},
    {54,52},{54,12},{54,13},{52,11},{53,12}
};

const int totalAristas=sizeof(conexiones)/sizeof(conexiones[0]);

//--AVANCE
//malla que forman la piel solida 
const int triangulos[][3]={
    //frente y sienes
    {0,1,14},{1,61,14},{0,14,2},{2,14,62},
    {1,3,61},{2,62,4},
    {3,61,16},{4,62,21},{3,15,16},{4,21,22},
    {3,55,15},{4,22,56},

    //entrecejo y puente nasal sellados
    {61,16,17},{61,17,14},{62,14,20},{62,20,21},
    {14,17,19},{14,19,20},{19,17,36},{19,36,20},
    {17,27,36},{20,36,30},
    {17,26,27},{20,30,31},{62,20,30},

    //cejas
    {15,16,18},{16,17,18},{20,21,23},{21,22,23},

    //parpados superiores
    {15,18,25},{15,25,24},{18,17,26},{18,26,25},
    {20,21,23},{20,23,31},{20,31,30},{23,31,32},{21,22,23},{23,22,32},{22,33,32},

    //cuencas de ojos (base blanca)
    {24,25,29},{25,26,28},{25,28,29},{26,27,28},
    {30,31,35},{31,32,34},{31,34,35},{32,33,34},

    //nariz (con orientacion corregida en el lado derecho)
    {36,63,38},{36,38,64},{27,28,63},{30,64,35},
    {36,27,63},{36,64,30},
    {63,28,40},{64,41,35},{28,29,40},{35,34,41},
    {38,63,40},{38,41,64},{38,40,37},{38,41,37},
    {37,40,39},{37,39,41},

    //pomulos y mejillas (con orientacion corregida en el lado derecho)
    {3,55,5},{15,24,55},{22,33,56},{4,6,56},
    {24,29,55},{29,59,55},{33,56,34},{34,56,60},
    {55,59,57},{5,55,57},{5,57,7},{56,58,60},{6,58,56},{6,8,58},
    {29,40,59},{34,41,60},{59,40,57},{60,41,58},

    //filtrum corregido
    {39,42,40},{39,44,42},{39,41,43},{39,43,44},
    {44,45,42},{44,46,43},{42,47,40}, {42,45,47},{43,49,46},{43,41,49},

    //labios 
    {44,45,48},{44,48,46},
    {45,47,50},{45,50,48},{46,48,50},{46,50,49},
    {47,52,50},{50,52,51},{50,51,53},{49,50,53},

    //mandibula y menton
    {40,47,57},{57,47,9},{7,57,9},{41,58,49},{58,10,49},{8,10,58},
    {47,52,11},{47,11,9},{49,10,12},{49,12,53},
    {52,54,11},{51,52,54},{51,54,53},{53,54,12},
    {54,13,11},{54,12,13}
};

const int totalTriangulos=sizeof(triangulos)/sizeof(triangulos[0]);
//--FIN AVANCE 02/oct

//num positivos-relieves hacia el frente y num negativos-zonas hacia atras
//0-plano
float calcularZ(int id){
    switch(id){
        //1.Nariz 
        case 0: return 0.055f;
        case 14: return 0.060f;
        case 19: return 0.065f;  //zona de las cejas
        case 39: return 0.190f; //Punta nasal 
        case 37: return 0.165f; //Tabique medio
        case 38: return 0.137f; //Dorso superior
        case 36: return 0.080f; //Entrecejo 
        case 63: case 64: return 0.085f; //Laterales del puente
        case 40: case 41: return 0.080f; //Aletas nasales

        //2.Filtrum 
        case 44: return 0.102f;  
        case 42: case 43: return 0.075f;
        case 45: case 46: return 0.100f; //Arco de cupido

        //3.Labios hacia el frente 
        case 48: return 0.114f; //Labio superior ligeramente sobre el inferior
        case 50: return 0.096f; //se mete sutilmente para crear sombra
        case 51: return 0.110f; //Labio inferior
        case 47: case 49: return 0.062f; //Comisuras 
        case 52: case 53: return 0.070f; //Laterales 

        //4.Menton y mandibula 
        case 54: return 0.075f;  //Surco
        case 13: return 0.098f;  //Barbilla suave y redondeada de perfil
        case 11: case 12: return 0.065f; //Laterales con apoyo

        //5.Pomulos y mejillas suaves 
        case 55: case 56: return 0.045f;  //Suaviza la punta del pomulo
        case 59: case 60: return 0.018f;  //cachete
        case 57: case 58: return 0.020f;  //Zona de mandibula media 
        case 3:  case 4:  return -0.060f; //Borde lateral superior
        case 5:  case 6:  return -0.075f; //Borde lateral medio
        case 7:  case 8:  return -0.055f; //Borde lateral inferior

        default: return 0.0f;
    }
}

//Esto fue de la primera version, lo ocupe para resaltar ojos, nariz y boca en el malaldo inicial
int aristaDestacada(int o,int d){//origen, destino, extremos del vertice
    //ordenamos para que no importe si se evalua de ida o regreso
    //si la conexion se evalua de ida (o->d) o de vuelta (d->o)
    int a=(o<d)?o:d;
    int b=(o<d)?d:o;
    //aristas especificas
    if((a==15&&b==16)||(a==16&&b==17)||(a==15&&b==18)||(a==17&&b==18))return 1; //ceja izquierda
    if((a==20&&b==21)||(a==21&&b==22)||(a==20&&b==23)||(a==22&&b==23))return 1;//ceja der
    if((a==24&&b==25)||(a==25&&b==26)||(a==26&&b==27)||(a==27&&b==28)||(a==28&&b==29)||(a==24&&b==29))return 1;
    if((a==30&&b==31)||(a==31&&b==32)||(a==32&&b==33)||(a==33&&b==34)||(a==34&&b==35)||(a==30&&b==35))return 1;
    if((a==40&&b==63)||(a==41&&b==64))return 1; //lateral nasal
    if((a==39&&b==40)||(a==39&&b==41))return 1; //base de la nariz
    if((a==45&&b==47)||(a==45&&b==48)||(a==46&&b==48)||(a==46&&b==49))return 1; //arco del labio sup
    if((a==47&&b==52)||(a==51&&b==52)||(a==51&&b==53)||(a==49&&b==53))return 1;//contorno labio inf
    //otras aristas
    return 0;
}

//---AVANCEE
//identifica si el triangulo es parte de las cejas
int esTrianguloCeja(int a,int b,int c){
    return ((a==15||a==16||a==17||a==18)&&(b==15||b==16||b==17||b==18)&&(c==15||c==16||c==17||c==18))||
           ((a==20||a==21||a==22||a==23)&&(b==20||b==21||b==22||b==23)&&(c==20||c==21||c==22||c==23));
}

//identifica si es parte del blanco del ojo
int esTrianguloOjo(int a,int b,int c){
    return ((a>=24&&a<=29&&b>=24&&b<=29&&c>=24&&c<=29)||
            (a>=30&&a<=35&&b>=30&&b<=35&&c>=30&&c<=35));
}

//identifica si es parte de los labios
int esTrianguloLabio(int a,int b,int c){
    int cuenta=(a>=45&&a<=53)+(b>=45&&b<=53)+(c>=45&&c<=53);
    return (cuenta>=3);
}

//calcula la direccion de una cara
void calcularNormalCara(float v1[3], float v2[3], float v3[3], float n[3]){
    float ax=v2[0]-v1[0], ay=v2[1]-v1[1], az=v2[2]-v1[2];
    float bx=v3[0]-v1[0], by=v3[1]-v1[1], bz=v3[2]-v1[2];
    n[0]=ay*bz-az*by;
    n[1]=az*bx-ax*bz;
    n[2]=ax*by-ay*bx;
    // Si la normal apunta hacia el fondo de la cabeza, la forzamos hacia el frente
    if(n[2]<0.0f) {
        n[0]=-n[0];
        n[1]=-n[1];
        n[2]=-n[2];
    }
    float l=sqrt(n[0]*n[0] + n[1]*n[1] + n[2]*n[2]);
    if(l>0.0001f) {n[0]/=l; n[1]/=l; n[2]/=l; }
}

//promedia las normales en cada punto para que la luz se degrade suave como piel real
void calcularNormalesSuaves(void){
    for(int i=0;i<TOTAL_PUNTOS;i++){
        normalesVertices[i][0]=0.0f;
        normalesVertices[i][1]=0.0f;
        normalesVertices[i][2]=0.0f;
    }
    for(int i=0;i<totalTriangulos;i++){
        int a=triangulos[i][0];
        int b=triangulos[i][1];
        int c=triangulos[i][2];
        float v1[3]={vertices[a].x,vertices[a].y,vertices[a].z};
        float v2[3]={vertices[b].x,vertices[b].y,vertices[b].z};
        float v3[3]={vertices[c].x,vertices[c].y,vertices[c].z};
        float n[3];
        calcularNormalCara(v1,v2,v3,n);
        for(int k=0;k<3;k++){
            normalesVertices[a][k]+=n[k];
            normalesVertices[b][k]+=n[k];
            normalesVertices[c][k]+=n[k];
        }
    }
    for(int i=0;i<TOTAL_PUNTOS;i++){
        float l=sqrt(normalesVertices[i][0]*normalesVertices[i][0]+
                     normalesVertices[i][1]*normalesVertices[i][1]+
                     normalesVertices[i][2]*normalesVertices[i][2]);
        if(l>0.0001f){
            normalesVertices[i][0]/=l;
            normalesVertices[i][1]/=l;
            normalesVertices[i][2]/=l;
        }else{
            normalesVertices[i][2]=1.0f;//hacia el frente
        }
    }
}


// iris rojo 
void dibujarIrisRedondo(float cx, float cy, float cz, float radioIris, float radioPupilaIgnorado){
    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    float zIris=cz + 0.003f;
    int segmentos=32;

    //Corona roja exterior
    float rExterior=radioIris;
    float rInterior=radioIris*0.65f;

    glBegin(GL_QUAD_STRIP);
    for(int i=0; i<=segmentos; i++){
        float theta=2.0f * 3.1415926f *(float)i/(float)segmentos;
        float cosT=cosf(theta);
        float sinT=sinf(theta);

        glColor4f(0.98f, 0.08f, 0.10f, 1.0f);
        glVertex3f(cx + rInterior * cosT, cy + rInterior * sinT, zIris);

        glColor4f(0.30f, 0.01f, 0.02f, 0.4f);
        glVertex3f(cx +rExterior*cosT, cy +rExterior * sinT, zIris);
    }
    glEnd();

    // Centro 
    glBegin(GL_TRIANGLE_FAN);
        glColor3f(0.02f, 0.0f, 0.0f);
        glVertex3f(cx, cy, zIris + 0.001f);
        for(int i =0; i <= segmentos; i++){
            float theta=2.0f *3.1415926f * (float)i/(float)segmentos;
            glVertex3f(cx + rInterior *cosf(theta), cy + rInterior *sinf(theta), zIris + 0.001f);
        }
    glEnd();

    glDisable(GL_BLEND);
    glEnable(GL_LIGHTING);
}
//--FIN AVANCE

//modifica temporalmente la posicion de los vertices sin romper ni alterar la lista de conexiones
void aplicarExpresion(int exp){//limpiar cualquier deformacion previa restaurando al original
    for(int i=0;i<TOTAL_PUNTOS;i++){
        vertices[i]=verticesBase[i];
    }
    switch(exp){
        //se abren, suben, bajan de acuerdo a la expresion
        case 1: //rostro feliz
            vertices[47].x-=0.040f;vertices[47].y+=0.075f;vertices[47].z+=0.020f;
            vertices[49].x+=0.040f;vertices[49].y+=0.075f;vertices[49].z+=0.020f;
            vertices[50].y+=0.040f; 
            vertices[51].y+=0.035f;
            vertices[52].x-=0.020f;vertices[52].y+=0.045f;
            vertices[53].x+=0.020f;vertices[53].y+=0.045f;
            vertices[57].y+=0.030f;vertices[57].z+=0.025f;
            vertices[58].y+=0.030f;vertices[58].z+=0.025f;
            vertices[28].y+=0.020f;vertices[29].y+=0.020f;
            vertices[34].y+=0.020f;vertices[35].y+=0.020f;
            break;

        case 2: //enojado
            vertices[17].x+=0.030f;vertices[17].y-=0.065f;vertices[17].z+=0.020f;
            vertices[20].x-=0.030f;vertices[20].y-=0.065f;vertices[20].z+=0.020f;
            vertices[19].y-=0.030f;vertices[19].z+=0.025f;
            vertices[26].y-=0.035f;vertices[31].y-=0.035f;
            vertices[15].y+=0.015f;vertices[22].y+=0.015f;
            vertices[47].x-=0.015f;vertices[47].y-=0.030f;
            vertices[49].x+=0.015f;vertices[49].y-=0.030f;
            vertices[48].y-=0.015f;
            vertices[51].y+=0.015f;
            break;

        case 3: // triste
            vertices[17].x+=0.020f; vertices[17].y+=0.065f;
            vertices[20].x-=0.020f; vertices[20].y+=0.065f;
            vertices[16].y+=0.032f;
            vertices[21].y+=0.032f;
            vertices[18].y+=0.038f;
            vertices[23].y+=0.038f;
            vertices[15].y-=0.028f; vertices[22].y-=0.028f;
            vertices[26].y+=0.030f; vertices[31].y+=0.030f;
            vertices[47].x+=0.015f; vertices[47].y-=0.075f;
            vertices[49].x-=0.015f; vertices[49].y-=0.075f;
            vertices[50].y+=0.035f;
            vertices[51].y+=0.045f;
            vertices[52].y+=0.025f;
            vertices[53].y+=0.025f;
            vertices[54].y+=0.020f;
            break;
            
        case 0: //se restaura el serio
        default://no se aplica nada, connserva los valores restaurados en el for 
            break;
    }
}

void mostrarListaNodos(void){//impresion
    printf("  \n       LISTA DE VERTICES BASE     \n");
    printf("-------------------------------------------------------------------------\n");
    printf(" %-4s | %-24s | %-9s | %-9s | %-9s\n","ID","Nombre","X","Y","Z");
    printf("-------------------------------------------------------------------------\n");
    for(int i=0;i<TOTAL_PUNTOS;i++){ //Recorre todos los nodos del arreglo de respaldo e imprime sus datos 
        printf(" [%02d] | %-24s | %9.4f | %9.4f | %9.4f\n",verticesBase[i].id,verticesBase[i].nombre,verticesBase[i].x,verticesBase[i].y,verticesBase[i].z);
    }  printf("-------------------------------------------------------------------------\n\n");
}

//lee vertices.txt 1-si cargo 0-error
int cargarVertices(const char* archivo){
    FILE* f=fopen(archivo,"r");//leer
    if(!f){
        char rutaAlt[240];
        snprintf(rutaAlt, sizeof(rutaAlt), "src/%s", archivo);
        f=fopen(rutaAlt,"r");
    }
    if(!f){
        char rutaAlt2[240];
        snprintf(rutaAlt2, sizeof(rutaAlt2), "../src/%s", archivo);
        f=fopen(rutaAlt2,"r");
    }
    if(!f)return 0;//eror/no existe/no puede leer
    for(int i=0;i<TOTAL_PUNTOS;i++){
        //lee en cada linea, ID (int), Nombre (string), X (float) and Y (float)
        if(fscanf(f,"%d %s %f %f",&vertices[i].id,vertices[i].nombre,&vertices[i].x,&vertices[i].y)!=4){
            fclose(f);
            return 0;
        }
        ///asigna la coordenada de profundidad
        vertices[i].z=calcularZ(vertices[i].id);

        //oordenadas U V normalizadas en rango [0.0, 1.0]
        vertices[i].u= (vertices[i].x +1.0f)*0.5f;
        vertices[i].v=(vertices[i].y+ 1.0f)* 0.5f;
        verticesBase[i]=vertices[i];//clona los valores para el respaldo (incluyendo u,v)
    }
    fclose(f);
    return 1;
}


// Identifica si un vertice pertenece a los puntos  principales o a los de relleno
int puntoClave(int id){
    // Puntos de relleno 
    if(id >= 55) return 0;
    return 1; // Puntos base (0 al 54)
}

//Identifica las caras del labio superior
int esTrianguloLabioSup(int a,int b,int c){
    return((a==45&&b==47&&c==50)||(a==45&&b==50&&c==48)||
            (a==46&&b==48&&c==50)||(a==46&&b==50&&c==49));
}

//Identifica las caras del labio inferior
int esTrianguloLabioInf(int a,int b,int c){
    return((a==47&&b==52&&c==50)||(a==50&&b==52&&c==51)||
            (a==50&&b==51&&c==53)||(a==49&&b==50&&c==53));
}

// Dibuja la tiara de la Bruja Escarlata mediante arreglo de puntos e índices de triángulos
void dibujarTiara(void){
    glMaterialfv(GL_FRONT, GL_AMBIENT, mat_tiara_ambient);
    glMaterialfv(GL_FRONT, GL_DIFFUSE, mat_tiara_diffuse);
    glMaterialfv(GL_FRONT, GL_SPECULAR, mat_tiara_specular);
    glMaterialfv(GL_FRONT, GL_SHININESS, mat_tiara_shininess);

    float separacionPiel=0.028f;

    //Arreglo de puntos de apoyo
    float p[18][3] = {        //v17 y v20 cejas *0.5 que es entre 2=x(ancho)  y=alto +0.003 z=profundidad +separacionPiel
    /*0:Centro bajo(punta V)*/{(vertices[17].x + vertices[20].x) * 0.5f, (vertices[19].y + vertices[36].y) * 0.5f + 0.003f, vertices[19].z + separacionPiel },
    /*1:Centro alto*/ {(vertices[17].x + vertices[20].x) * 0.5f, vertices[14].y + 0.038f, vertices[14].z + separacionPiel },
    /*2:Ceja izq interior*/ {vertices[17].x, vertices[17].y + 0.040f, vertices[17].z + separacionPiel },
    /*3:Ceja izq medio*/ {vertices[16].x, vertices[16].y + 0.048f,vertices[16].z + separacionPiel },
    /*4:Ceja izq exterior*/ {vertices[15].x, vertices[15].y + 0.038f, vertices[15].z + separacionPiel },
    /*5:Ceja der interior*/ {vertices[20].x, vertices[20].y + 0.040f, vertices[20].z + separacionPiel },
    /*6:Ceja der medio*/ {vertices[21].x, vertices[21].y + 0.048f, vertices[21].z + separacionPiel },
    /*7:Ceja der exterior*/ {vertices[22].x, vertices[22].y + 0.038f, vertices[22].z + separacionPiel },
    /*8:Banda superior izq*/ {vertices[1].x, vertices[1].y + 0.015f, vertices[1].z + separacionPiel },
    /*9:Banda superior der*/ {vertices[2].x, vertices[2].y + 0.015f, vertices[2].z + separacionPiel },
    /*10:Sien izq*/ {vertices[3].x - 0.010f, vertices[3].y + 0.045f, vertices[3].z + separacionPiel },
    /*11:Sien der*/ {vertices[4].x + 0.010f, vertices[4].y + 0.045f, vertices[4].z + separacionPiel },
    /*12:Punta cuerno izq*/ {vertices[1].x - 0.025f, vertices[0].y + 0.195f,vertices[1].z + 0.040f },
    /*13:Punta cuerno der*/ {vertices[2].x + 0.025f, vertices[0].y + 0.195f,vertices[2].z + 0.040f },
    /*14:Lateral cara izq*/ {vertices[5].x, vertices[5].y + 0.015f,vertices[5].z + separacionPiel },
    /*15:Lateral cara der*/ {vertices[6].x, vertices[6].y + 0.015f, vertices[6].z + separacionPiel },
    /*16:Garra pomulo izq*/ {vertices[55].x - 0.020f, vertices[55].y - 0.020f, vertices[55].z + separacionPiel },
    /*17:Garra pomulo der*/ {vertices[56].x + 0.020f, vertices[56].y - 0.020f, vertices[56].z + separacionPiel }
    };

    //Tabla de triangulos
    const int caras[][3]={
        {0,2,1}, {0,1,5},// V Central frontal
        {2,3,1}, {1,3,8}, {3,4, 8}, {4, 10,8},//contorno izquierdo
        {8,12,10},//Cuerno izquierdo
        {5,1,6}, {1,9,6}, {6, 9,7}, {7,9, 11}, //contorno derecho
        {9,11,13}, //Cuerno derecho
        {4,14,10}, {7,11, 15},// Sellado lateral hacia las sienes
        {10,14,16}, {11,17, 15}//Garras que bajan a los pómulos
    };

    int totalCaras =sizeof(caras)/sizeof(caras[0]);

    //Dibujado de las caras calculando las normales
    glBegin(GL_TRIANGLES);
    for(int i=0; i<totalCaras; i++){
        int a=caras[i][0];
        int b=caras[i][1];
        int c=caras[i][2];

        float normal[3];
        calcularNormalCara(p[a], p[b], p[c], normal); // Utiliza el calculo de normales ya existente
        glNormal3fv(normal);
        glVertex3fv(p[a]);
        glVertex3fv(p[b]);
        glVertex3fv(p[c]);
    }
    glEnd();
}

//maquillaje estilo Darkhold con deteccion
void sombreado(void){
    //Si la cabeza esta rotada viendo hacia atras, no dibujar
    float angY=fmodf(fabsf(rotY),360.0f);
    if(angY>90.0f&&angY<270.0f)return;

    glDisable(GL_LIGHTING); //apagamos luces para el maquillaje
    glEnable(GL_BLEND);//para usar transparencias
    glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);//combina el color piel con el nuevo
    glDepthMask(GL_FALSE);//bloq la escritura del buffer para que  la sombra no tape otras cosas
    glEnable(GL_POLYGON_OFFSET_FILL);//para evitar parpadeos
    glPolygonOffset(-2.0f,-2.0f);//empujar a z para que quede enfrente

    float cX_izq=(vertices[24].x+vertices[27].x)*0.5f;//pos x ojoizq *0.5(lagrimal)
    float cY_izq=(vertices[25].y+vertices[28].y)*0.5f;//pos y parpado

    float cX_der=(vertices[30].x+vertices[33].x)*0.5f; //lo mismo en ojo der
    float cY_der=(vertices[31].y+vertices[34].y)*0.5f;

   //ojo Izquierdo
    //Arreglo con la vuelta completa al contorno del ojo
    int ojoIzq[]={24,25,26,27,28,29,24};
    glBegin(GL_TRIANGLE_STRIP);//Inicia franja de triangulos conectados: alterna un punto interno y uno externo
    for(int i=0;i<7;i++){
        int id=ojoIzq[i];//Toma el indice del vertice del ojo
        float vx=vertices[id].x;//Posicion X del parpado
        float vy=vertices[id].y;//Posicion Y del parpado
        float vz=vertices[id].z+0.008f;//Adelanta en Z para que no choque con el ojo

        //Vertice interior: color negro rojizo muy opaco (borde del parpado)
        glColor4f(0.04f,0.01f,0.02f,0.90f);
        glVertex3f(vx,vy,vz);

        //Calcula la distancia desde el centro del ojo
        float dx=vx-cX_izq;
        float dy=vy-cY_izq;
        //Expande mas hacia la sien (izquierda) y hacia la ceja (arriba)
        float factorX=(dx<0.0f)?1.35f:1.20f;
        float factorY=(dy>0.0f)?2.10f:1.55f;

        //Vertice exterior, mismo tono pero completamente transparente
        glColor4f(0.12f,0.02f,0.03f,0.0f);
        //Dibuja el punto proyectado hacia afuera para crear el degradado suave
        glVertex3f(cX_izq+dx*factorX,cY_izq+dy*factorY,vz+0.006f);
    }
    glEnd();//Cierra la franja de triangulos

    // Ojo Derecho
    int ojoDer[]={30,31,32,33,34,35,30};
    glBegin(GL_TRIANGLE_STRIP);
    for(int i=0;i<7;i++){
        int id=ojoDer[i];
        float vx=vertices[id].x;
        float vy=vertices[id].y;
        float vz=vertices[id].z+0.008f;

        glColor4f(0.04f,0.01f,0.02f,0.90f);
        glVertex3f(vx,vy,vz);

        float dx=vx-cX_der;
        float dy=vy-cY_der;
        float factorX=(dx>0.0f)?1.35f:1.20f;
        float factorY=(dy>0.0f)?2.10f:1.55f;

        glColor4f(0.12f,0.02f,0.03f,0.0f);
        glVertex3f(cX_der+dx*factorX,cY_der+dy*factorY,vz+0.006f);
    }
    glEnd();

    glPolygonOffset(-5.0f,-5.0f);//parpadeo

    glBegin(GL_TRIANGLES);

    //Lateral externo
    glColor4f(0.03f,0.01f,0.01f,0.95f);
    glVertex3f(vertices[29].x-0.003f,vertices[29].y,vertices[29].z+0.012f);
    glVertex3f(vertices[29].x+0.003f,vertices[29].y,vertices[29].z+0.012f);
    glColor4f(0.06f,0.01f,0.02f,0.15f);
    glVertex3f(vertices[29].x-0.012f,vertices[29].y-0.075f,vertices[29].z+0.025f);

    // Pico medio-externo
    glColor4f(0.03f,0.01f,0.01f,0.92f);
    glVertex3f((vertices[28].x+vertices[29].x)*0.5f-0.0025f,vertices[28].y,vertices[28].z+0.012f);
    glVertex3f((vertices[28].x+vertices[29].x)*0.5f+0.0025f,vertices[28].y,vertices[28].z+0.012f);
    glColor4f(0.06f,0.01f,0.02f,0.15f);
    glVertex3f((vertices[28].x+vertices[29].x)*0.5f-0.006f,vertices[28].y-0.105f,vertices[28].z+0.030f);

    // Pico central principal 
    glColor4f(0.02f,0.00f,0.01f,0.98f);
    glVertex3f(vertices[28].x-0.0035f,vertices[28].y,vertices[28].z+0.012f);
    glVertex3f(vertices[28].x+0.0035f,vertices[28].y,vertices[28].z+0.012f);
    glColor4f(0.06f,0.01f,0.02f,0.10f);
    glVertex3f(vertices[28].x-0.001f,vertices[28].y-0.165f,vertices[28].z+0.035f);

    // Pico interno lagrimal
    glColor4f(0.03f,0.01f,0.01f,0.85f);
    glVertex3f(vertices[27].x-0.002f,vertices[27].y-0.003f,vertices[27].z+0.012f);
    glVertex3f(vertices[27].x+0.002f,vertices[27].y-0.003f,vertices[27].z+0.012f);
    glColor4f(0.06f,0.01f,0.02f,0.15f);
    glVertex3f(vertices[27].x+0.004f,vertices[27].y-0.055f,vertices[27].z+0.024f);

    //OJo der
    //Pico Lateral externo
    glColor4f(0.03f,0.01f,0.01f,0.95f);
    glVertex3f(vertices[34].x-0.003f,vertices[34].y,vertices[34].z+0.012f);
    glVertex3f(vertices[34].x+0.003f,vertices[34].y,vertices[34].z+0.012f);
    glColor4f(0.06f,0.01f,0.02f,0.15f);
    glVertex3f(vertices[34].x+0.012f,vertices[34].y-0.075f,vertices[34].z+0.025f);

    // Pico medio-externo
    glColor4f(0.03f,0.01f,0.01f,0.92f);
    glVertex3f((vertices[34].x+vertices[35].x)*0.5f-0.0025f,vertices[35].y,vertices[34].z+0.012f);
    glVertex3f((vertices[34].x+vertices[35].x)*0.5f+0.0025f,vertices[35].y,vertices[34].z+0.012f);
    glColor4f(0.06f,0.01f,0.02f,0.15f);
    glVertex3f((vertices[34].x+vertices[35].x)*0.5f+0.006f,vertices[35].y-0.105f,vertices[34].z+0.030f);

    // Pico central principal
    glColor4f(0.02f,0.00f,0.01f,0.98f);
    glVertex3f(vertices[35].x-0.0035f,vertices[35].y,vertices[35].z+0.012f);
    glVertex3f(vertices[35].x+0.0035f,vertices[35].y,vertices[35].z+0.012f);
    glColor4f(0.06f,0.01f,0.02f,0.10f);
    glVertex3f(vertices[35].x+0.001f,vertices[35].y-0.165f,vertices[35].z+0.035f);

    //Pico interno lagrimal
    glColor4f(0.03f,0.01f,0.01f,0.85f);
    glVertex3f(vertices[30].x-0.002f,vertices[30].y-0.003f,vertices[30].z+0.012f);
    glVertex3f(vertices[30].x+0.002f,vertices[30].y-0.003f,vertices[30].z+0.012f);
    glColor4f(0.06f,0.01f,0.02f,0.15f);
    glVertex3f(vertices[30].x-0.004f,vertices[30].y-0.055f,vertices[30].z+0.024f);

    glEnd();

    glDisable(GL_POLYGON_OFFSET_FILL);
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
    glEnable(GL_LIGHTING);
}


void cargar_textura(void){
    GLubyte imagen[TEX_HEIGHT][TEX_WIDTH][3];

    for(int i=0; i<TEX_HEIGHT; i++){
        for(int j=0; j< TEX_WIDTH; j++){
            // Distancia normalizada desde el centro de la textura [0.0 a 1.0]
            float dx=(float)(j -TEX_WIDTH/2)/(TEX_WIDTH /2.0f);
            float dy=(float)(i -TEX_HEIGHT/2)/(TEX_HEIGHT/ 2.0f);
            float r=sqrtf(dx * dx + dy * dy);
            if(r>1.0f) r=1.0f;

            // Centro q se atenua hacia los bordes
            GLubyte vR=(GLubyte)(255-(int)(10.0f * r));
            GLubyte vG=(GLubyte)(253-(int)(12.0f * r));
            GLubyte vB=(GLubyte)(250-(int)(15.0f * r));

            imagen[i][j][0]=vR;
            imagen[i][j][1]=vG;
            imagen[i][j][2]=vB;
        }
    }

    glGenTextures(1, &textura_id);
    glBindTexture(GL_TEXTURE_2D, textura_id);

    //para evitar pixelado
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);

    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, TEX_WIDTH, TEX_HEIGHT, 0,
                 GL_RGB, GL_UNSIGNED_BYTE, imagen);
}

void display(void){
    glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);//limpia buffers
    glLoadIdentity();//reinicia matriz
    gluLookAt(0.0,0.0,zoom,0.0,0.0,0.0,0.0,1.0,0.0);//camara observador

    //transformaciones interactivas
    glTranslatef(trasx,trasy,trasz);
    glScalef(escala,escala,escala);
    glRotatef(rotX,1.0f,0.0f,0.0f);
    glRotatef(rotY,0.0f,1.0f,0.0f);

    if(mostrarMalla){
        //fase 1: lineas de conexiones, aristas destacadas y nodos
        glDisable(GL_LIGHTING);
        glDisable(GL_TEXTURE_2D);
        glLineWidth(1.8f);
        glBegin(GL_LINES);
        for(int i=0;i<totalAristas;i++){
            int o=conexiones[i][0];
            int d=conexiones[i][1];
            if(aristaDestacada(o,d)){
                glColor3f(1.0f,0.55f,0.30f);
            }else{
                glColor3f(0.85f,0.85f,0.90f);
            }
            glVertex3f(vertices[o].x,vertices[o].y,vertices[o].z);
            glVertex3f(vertices[d].x,vertices[d].y,vertices[d].z);
        }
        glEnd();

        glPointSize(7.0f);
        glColor3f(0.45f,0.75f,0.90f);//puntos secundariosdsss
        glBegin(GL_POINTS);
        for(int i=0;i<TOTAL_PUNTOS;i++){
            if(!puntoClave(i)){
                glVertex3f(vertices[i].x,vertices[i].y,vertices[i].z);
            }
        }
        glEnd();

        glPointSize(13.0f);
        glColor3f(0.95f,0.2f,0.2f);//puntos principales de aristadestacadaa
        glBegin(GL_POINTS);
        for(int i=0;i<TOTAL_PUNTOS;i++){
            if(puntoClave(i)){
                glVertex3f(vertices[i].x,vertices[i].y,vertices[i].z);
            }
        }
        glEnd();
    }else{
        //textura con iluminacion
        glEnable(GL_LIGHTING);
        glEnable(GL_LIGHT0);
        glLightfv(GL_LIGHT0,GL_POSITION,light_position);

        calcularNormalesSuaves();

        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D,textura_id);
        glTexEnvf(GL_TEXTURE_ENV,GL_TEXTURE_ENV_MODE,GL_MODULATE);

        glBegin(GL_TRIANGLES);
        for(int i=0;i<totalTriangulos;i++){
            int a=triangulos[i][0];
            int b=triangulos[i][1];
            int c=triangulos[i][2];

            if(esTrianguloLabioSup(a,b,c)){
                glMaterialfv(GL_FRONT,GL_AMBIENT,mat_labio_sup_ambient);
                glMaterialfv(GL_FRONT,GL_DIFFUSE,mat_labio_sup_diffuse);
                glMaterialfv(GL_FRONT,GL_SPECULAR,mat_labio_sup_specular);
                glMaterialfv(GL_FRONT,GL_SHININESS,mat_labio_sup_shininess);
            }else if(esTrianguloLabioInf(a,b,c)){
                glMaterialfv(GL_FRONT,GL_AMBIENT,mat_labio_inf_ambient);
                glMaterialfv(GL_FRONT,GL_DIFFUSE,mat_labio_inf_diffuse);
                glMaterialfv(GL_FRONT,GL_SPECULAR,mat_labio_inf_specular);
                glMaterialfv(GL_FRONT,GL_SHININESS,mat_labio_inf_shininess);
            }else if(esTrianguloOjo(a,b,c)){
                glMaterialfv(GL_FRONT,GL_AMBIENT,mat_ojo_ambient);
                glMaterialfv(GL_FRONT,GL_DIFFUSE,mat_ojo_diffuse);
                glMaterialfv(GL_FRONT,GL_SPECULAR,mat_ojo_specular);
                glMaterialfv(GL_FRONT,GL_SHININESS,mat_ojo_shininess);
            }else if(esTrianguloCeja(a,b,c)){
                glMaterialfv(GL_FRONT,GL_AMBIENT,mat_ceja_ambient);
                glMaterialfv(GL_FRONT,GL_DIFFUSE,mat_ceja_diffuse);
                glMaterialfv(GL_FRONT,GL_SPECULAR,mat_ceja_specular);
                glMaterialfv(GL_FRONT,GL_SHININESS,mat_ceja_shininess);
            }else{
                glMaterialfv(GL_FRONT,GL_AMBIENT,mat_piel_ambient);
                glMaterialfv(GL_FRONT,GL_DIFFUSE,mat_piel_diffuse);
                glMaterialfv(GL_FRONT,GL_SPECULAR,mat_piel_specular);
                glMaterialfv(GL_FRONT,GL_SHININESS,mat_piel_shininess);
            }

            glNormal3fv(normalesVertices[a]);
            glTexCoord2f(vertices[a].u,vertices[a].v);
            glVertex3f(vertices[a].x,vertices[a].y,vertices[a].z);

            glNormal3fv(normalesVertices[b]);
            glTexCoord2f(vertices[b].u,vertices[b].v);
            glVertex3f(vertices[b].x,vertices[b].y,vertices[b].z);

            glNormal3fv(normalesVertices[c]);
            glTexCoord2f(vertices[c].u,vertices[c].v);
            glVertex3f(vertices[c].x,vertices[c].y,vertices[c].z);
        }
        glEnd();
        glDisable(GL_TEXTURE_2D);
        sombreado();
        float ojoIzqX=(vertices[24].x+vertices[25].x+vertices[26].x+vertices[27].x+vertices[28].x+vertices[29].x)/6.0f-0.012f;
        float ojoIzqY=(vertices[24].y+vertices[25].y+vertices[26].y+vertices[27].y+vertices[28].y+vertices[29].y)/6.0f;
        float ojoIzqZ=(vertices[24].z+vertices[25].z+vertices[26].z+vertices[27].z+vertices[28].z+vertices[29].z)/6.0f;

        float ojoDerX=(vertices[30].x+vertices[31].x+vertices[32].x+vertices[33].x+vertices[34].x+vertices[35].x)/6.0f+0.012f;
        float ojoDerY=(vertices[30].y+vertices[31].y+vertices[32].y+vertices[33].y+vertices[34].y+vertices[35].y)/6.0f;
        float ojoDerZ=(vertices[30].z+vertices[31].z+vertices[32].z+vertices[33].z+vertices[34].z+vertices[35].z)/6.0f;

        dibujarIrisRedondo(ojoIzqX,ojoIzqY,ojoIzqZ,0.048f,0.022f);
        dibujarIrisRedondo(ojoDerX,ojoDerY,ojoDerZ,0.048f,0.022f);

        glDisable(GL_LIGHTING);
        glLineWidth(2.2f);
        glColor3f(0.18f,0.10f,0.08f);
        glBegin(GL_LINE_STRIP);
            glVertex3f(vertices[24].x,vertices[24].y,vertices[24].z+0.002f);
            glVertex3f(vertices[25].x,vertices[25].y,vertices[25].z+0.002f);
            glVertex3f(vertices[26].x,vertices[26].y,vertices[26].z+0.002f);
            glVertex3f(vertices[27].x,vertices[27].y,vertices[27].z+0.002f);
        glEnd();

        glBegin(GL_LINE_STRIP);
            glVertex3f(vertices[30].x,vertices[30].y,vertices[30].z+0.002f);
            glVertex3f(vertices[31].x,vertices[31].y,vertices[31].z+0.002f);
            glVertex3f(vertices[32].x,vertices[32].y,vertices[32].z+0.002f);
            glVertex3f(vertices[33].x,vertices[33].y,vertices[33].z+0.002f);
        glEnd();
        glEnable(GL_LIGHTING);

        dibujarTiara();
    }
    glutSwapBuffers();
}

void keyboard01(int key,int x,int y){
    switch(key){
        case GLUT_KEY_RIGHT://flecha der para rotar en eje y
            rotY+=5.0f;
            break;
        case GLUT_KEY_LEFT://izquierda eje y
            rotY-=5.0f;
            break;
        case GLUT_KEY_UP://arriba en eje x
            rotX+=5.0f;
            break;
        case GLUT_KEY_DOWN://abajo en eje x
            rotX-=5.0f;
            break;
        
    }
    glutPostRedisplay();//redibujar
}


void keyboard02(unsigned char key,int x,int y){
    switch(key){
        case '1':aplicarExpresion(0); break;
        case '2': aplicarExpresion(1); break;
        case '3':aplicarExpresion(2); break;
        case '4': aplicarExpresion(3); break;

        case 'm': case 'M':mostrarMalla=!mostrarMalla; break;
        //traslacion en X e Y
        case 'i':case 'I': trasx-=0.05f;break; //izquierda
        case 'd':case 'D': trasx+= 0.05f;break; //Derecha
        case 'a':case 'A': trasy+= 0.05f;break; //Arriba
        case 'u':case 'U': trasy-=0.05f; break; //abajo
        //traslacion en Z
        case 'Z': trasz += 0.08f; break; //adelante
        case 'z': trasz -= 0.08f; break; //atras
        //escalado
        case '+': escala += 0.05f; break; // grande
        case '-':
            escala-=0.05f; 
            if(escala<0.2f) escala=0.2f; 
            break;
        case 'r':
        case 'R':
            rotX=0.0f;
            rotY=0.0f;
            trasx=0.0f;
            trasy=0.0f;
            trasz=0.0f;
            escala=1.0f;
            zoom=2.3f;
            break;
        case 27://tecla esc
        case 'q':
        case 'Q':
            exit(0);
            break;
    }
    glutPostRedisplay();
}

void mouseRostro(int boton,int estado,int x,int y){
    if(boton==GLUT_LEFT_BUTTON){//control click izq
        if(estado==GLUT_DOWN){
            mousePresionado=1;//al presionar se activa y se guarda la posi inicial
            prevMouseX=x;
            prevMouseY=y;
        }else{
            mousePresionado=0;//al soltar el click
        }
    }else if(boton==3){//rodar hacia arriba(acercar)
        zoom-=0.1f;
        if(zoom<0.8f)zoom=0.8f;//tope para acercar
        glutPostRedisplay();
    }else if(boton==4){//hacia abajo(alejar)
        zoom+=0.1f;
        if(zoom>5.0f)zoom=5.0f;
        glutPostRedisplay();//redibujar
    }
}

void mouseMovRostro(int x,int y){
    if(mousePresionado){//solo gira si el clic izquierdo sigue sostenido
        rotY+=(float)(x-prevMouseX)*0.45f;//gira la cara a los lados segun la distancia horizontal que arrastraste el raton
        rotX+=(float)(y-prevMouseY)*0.45f;//0.45f giro de 45° suave
        prevMouseX=x;//act coordenadas para el siguiente cuadro de movimiento
        prevMouseY=y;
        glutPostRedisplay();
    }
}


void reshape(int w,int h){
    if(h==0)h=1;//evita division por cero cuando la ventana se minimiza
    glViewport(0,0,w,h);//tamano del lienzo
    glMatrixMode(GL_PROJECTION);//lente de camara
    glLoadIdentity();

    //calculo de la relacion de aspecto
    float ancho=(float)w;
    float alto=(float)h;
    float relacion=ancho/alto;

    //planos de corte de la camara
    float cercano=1.0f;//plano cerca
    float lejano=20.0f;//plano lejos
    float fov=45.0f;//campo visual en grados

    //limites de la ventana de perspectiva
    float arriba=cercano*tanf((fov*0.5f)*(PI/180.0f));
    float abajo=-arriba;
    float derecha=arriba*relacion;
    float izquierda=-derecha;

    //camara en perspectiva con glFrustum 
    glFrustum(izquierda,derecha,abajo,arriba,cercano,lejano);

    glMatrixMode(GL_MODELVIEW);
}

static int rostroVillanoListo=0;
void establecerExpresionVillanoEspejo(int exp) {
    expresionActivaEspejo = exp;
    aplicarExpresion(expresionActivaEspejo);
}

void dibujarRostroVillanoEspejo(void) {
    if (!rostroVillanoListo) {
        if (!cargarVertices("vertices.txt")) {
            return;
        }
        cargar_textura();
        rostroVillanoListo=1;
    }
    aplicarExpresion(expresionActivaEspejo);
    
    calcularNormalesSuaves();

    glPushMatrix();
        //Ajusta escala y posicion para encajar dentro del marco del espejo
        glTranslatef(0.0f, -0.03f, 0.05f);
        glScalef(0.78f, 0.78f, 0.78f);

        glEnable(GL_LIGHTING);
        glEnable(GL_LIGHT0);
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, textura_id);
        glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);

        glBegin(GL_TRIANGLES);
        for (int i=0; i<totalTriangulos; i++) {
            int a=triangulos[i][0];
            int b=triangulos[i][1];
            int c=triangulos[i][2];

            if(esTrianguloLabioSup(a, b, c)) {
                glMaterialfv(GL_FRONT, GL_AMBIENT, mat_labio_sup_ambient);
                glMaterialfv(GL_FRONT, GL_DIFFUSE, mat_labio_sup_diffuse);
                glMaterialfv(GL_FRONT, GL_SPECULAR, mat_labio_sup_specular);
                glMaterialfv(GL_FRONT, GL_SHININESS, mat_labio_sup_shininess);
            } else if(esTrianguloLabioInf(a, b, c)) {
                glMaterialfv(GL_FRONT, GL_AMBIENT, mat_labio_inf_ambient);
                glMaterialfv(GL_FRONT, GL_DIFFUSE, mat_labio_inf_diffuse);
                glMaterialfv(GL_FRONT, GL_SPECULAR, mat_labio_inf_specular);
                glMaterialfv(GL_FRONT, GL_SHININESS, mat_labio_inf_shininess);
            } else if(esTrianguloOjo(a, b, c)) {
                glMaterialfv(GL_FRONT, GL_AMBIENT, mat_ojo_ambient);
                glMaterialfv(GL_FRONT, GL_DIFFUSE, mat_ojo_diffuse);
                glMaterialfv(GL_FRONT, GL_SPECULAR, mat_ojo_specular);
                glMaterialfv(GL_FRONT, GL_SHININESS, mat_ojo_shininess);
            } else if(esTrianguloCeja(a, b, c)) {
                glMaterialfv(GL_FRONT, GL_AMBIENT, mat_ceja_ambient);
                glMaterialfv(GL_FRONT, GL_DIFFUSE, mat_ceja_diffuse);
                glMaterialfv(GL_FRONT, GL_SPECULAR, mat_ceja_specular);
                glMaterialfv(GL_FRONT, GL_SHININESS, mat_ceja_shininess);
            } else {
                glMaterialfv(GL_FRONT, GL_AMBIENT, mat_piel_ambient);
                glMaterialfv(GL_FRONT, GL_DIFFUSE, mat_piel_diffuse);
                glMaterialfv(GL_FRONT, GL_SPECULAR, mat_piel_specular);
                glMaterialfv(GL_FRONT, GL_SHININESS, mat_piel_shininess);
            }

            glNormal3fv(normalesVertices[a]);
            glTexCoord2f(vertices[a].u, vertices[a].v);
            glVertex3f(vertices[a].x, vertices[a].y, vertices[a].z);

            glNormal3fv(normalesVertices[b]);
            glTexCoord2f(vertices[b].u, vertices[b].v);
            glVertex3f(vertices[b].x, vertices[b].y, vertices[b].z);

            glNormal3fv(normalesVertices[c]);
            glTexCoord2f(vertices[c].u, vertices[c].v);
            glVertex3f(vertices[c].x, vertices[c].y, vertices[c].z);
        }
        glEnd();

        glDisable(GL_TEXTURE_2D);
        sombreado();

        float ojoIzqX=(vertices[24].x + vertices[25].x + vertices[26].x + vertices[27].x + vertices[28].x + vertices[29].x) / 6.0f - 0.012f;
        float ojoIzqY=(vertices[24].y + vertices[25].y + vertices[26].y + vertices[27].y + vertices[28].y + vertices[29].y) / 6.0f;
        float ojoIzqZ=(vertices[24].z + vertices[25].z + vertices[26].z + vertices[27].z + vertices[28].z + vertices[29].z) / 6.0f;

        float ojoDerX=(vertices[30].x + vertices[31].x + vertices[32].x + vertices[33].x + vertices[34].x + vertices[35].x) / 6.0f + 0.012f;
        float ojoDerY=(vertices[30].y + vertices[31].y + vertices[32].y + vertices[33].y + vertices[34].y + vertices[35].y) / 6.0f;
        float ojoDerZ=(vertices[30].z + vertices[31].z + vertices[32].z + vertices[33].z + vertices[34].z + vertices[35].z) / 6.0f;

        dibujarIrisRedondo(ojoIzqX, ojoIzqY, ojoIzqZ, 0.048f, 0.022f);
        dibujarIrisRedondo(ojoDerX, ojoDerY, ojoDerZ, 0.048f, 0.022f);
        dibujarTiara();

    glPopMatrix();
}

int main_rostro_solitario(int argc,char** argv){
    //carga txt
    if(!cargarVertices("vertices.txt")){
        printf("Error: No se pudo leer 'vertices.txt'. Debe tener 65 puntos.\n");
        return 1;
    }

    mostrarListaNodos();
    //crear ventana
    glutInit(&argc,argv);
    //habilita doble buffer (GLUT_DOUBLE para evitar parpadeo), color RGB y buffer de profundidad (GLUT_DEPTH)
    glutInitDisplayMode(GLUT_DOUBLE|GLUT_RGB|GLUT_DEPTH);
    glutInitWindowSize(800,850);//tamaño ventana
    glutCreateWindow("Malla facial con textura P2");

    glEnable(GL_DEPTH_TEST);//prueba de profundidad para planos 3d
    glEnable(GL_LINE_SMOOTH);//suaviza las lineas
    glEnable(GL_BLEND);//permite la mezcla de color
    glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);//algoritmo de transparencia para suavizado de lineas

    glClearColor(0.04f,0.08f,0.15f,1.0f);//fondo azul oscuro

    //motor de iluminacion
    glShadeModel(GL_SMOOTH);//sombreado suave 
    glEnable(GL_NORMALIZE);//normaliza vectores para calculos de luz
    glEnable(GL_LIGHTING);//enciende el motor de luz
    glEnable(GL_LIGHT0);//activa la fuente de luz 
    glLightfv(GL_LIGHT0,GL_AMBIENT,light_ambient);
    glLightfv(GL_LIGHT0,GL_DIFFUSE,light_diffuse);
    glLightfv(GL_LIGHT0,GL_SPECULAR,light_specular);

    cargar_textura();    
    glutReshapeFunc(reshape);//cambiar tam de ventana
    glutDisplayFunc(display);//renderizado
    glutSpecialFunc(keyboard01);
    glutKeyboardFunc(keyboard02);
    glutMouseFunc(mouseRostro);
    glutMotionFunc(mouseMovRostro);

    printf("   ROSTROS \n");
    printf("...........................................\n");
    printf("Expresiones disponibles:\n");
    printf("   [1] Serio / Base\n");
    printf("   [2] Feliz\n");
    printf("   [3] Enojado\n");
    printf("   [4] Triste\n");
    printf("...........................................\n");
    printf("CONTROLES-FASE 2 \n");
    printf("   Girar cara: Flechas del teclado o Raton\n");
    printf("   Moverse X/Y: [A] Arriba | [U] Abajo | [I] Izquierda | [D] Derecha\n");
    printf("   Moverse Z: [Z] Adelante  | [z] Atras\n");
    printf("   Escalado: [+] Agrandar | [-] Achicar\n");
    printf("   Zoom camara: Rueda del raton\n");
    printf("   Reiniciar: [R]\n");
    printf("   [M/m] Activar/desactivar el mallado\n");
    printf("   [Q/q/Esc/] para cerrar\n");
    printf("...........................................\n");

    glutMainLoop();//mantiene abierto la ventana
    return 0;//adiosin!!!
}