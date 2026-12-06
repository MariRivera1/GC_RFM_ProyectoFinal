#include "raylib.h"
#include "rlgl.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#define totalTomas 15

typedef struct {
     float tiempo; 
     const char *texto;
} SubtituloCine;

static int rutas(const char *relativa,char *out,size_t tamOut) {
    const char *bases[]={"","GC_RFM_ProyectoFinal/","../","../../GC_RFM_ProyectoFinal/"};
    for(int i=0;i<4;i++)
    {
        snprintf(out,tamOut,"%s%s",bases[i],relativa);
        if(FileExists(out)) return 1;
    }
    snprintf(out,tamOut,"%s",relativa);
    return 0;
}

static void casa(float tEsc,float durEsc) {
    float prog=(durEsc>0.001f)?(tEsc/durEsc):0.0f;
    if(prog<0.0f)prog=0.0f;
    if(prog>1.0f)prog=1.0f;
    //parpadeo suave de la ventana y movimiento de la nube
    float pulsoLuz=0.92f+0.08f*sinf(prog*PI*4.0f);
    float moverNube=sinf(prog*PI*2.0f)*0.14f;

    //suelo oscuro y luna al fondo
    DrawPlane((Vector3){0.0f,-0.95f,0.0f},(Vector2){14.0f,14.0f},(Color){24,18,44,255});
    DrawSphere((Vector3){2.35f,1.55f,-3.2f},0.42f,(Color){230,218,255,255});

    //nube en el cielo
    float nubeX=-0.55f+moverNube, nubeY=1.32f, nubeZ=-2.2f;
    Color colNube=(Color){68,48,96,235};
    DrawSphere((Vector3){nubeX-0.18f,nubeY-0.02f,nubeZ},0.16f,colNube);
    DrawSphere((Vector3){nubeX,nubeY+0.04f,nubeZ},0.21f,colNube);
    DrawSphere((Vector3){nubeX+0.18f,nubeY-0.01f,nubeZ},0.17f,colNube);

    //arbol secote jajs
    Color colArbol=(Color){26,16,42,255};
    DrawCylinderEx((Vector3){-1.65f,-0.95f,-0.25f},(Vector3){-1.55f,0.35f,-0.25f},0.14f,0.08f,12,colArbol);
    DrawCylinderEx((Vector3){-1.58f,-0.05f,-0.25f},(Vector3){-2.05f,0.45f,-0.25f},0.07f,0.03f,10,colArbol);
    DrawCylinderEx((Vector3){-1.56f,0.15f,-0.25f},(Vector3){-1.15f,0.62f,-0.25f},0.06f,0.025f,10,colArbol);
    DrawCylinderEx((Vector3){-1.55f,0.30f,-0.25f},(Vector3){-1.75f,0.88f,-0.25f},0.055f,0.02f,10,colArbol);
    DrawCylinderEx((Vector3){-1.55f,0.22f,-0.25f},(Vector3){-1.25f,0.82f,-0.25f},0.05f,0.02f,10,colArbol);

    //arbustito cerca de la casa
    Color colArbusto=(Color){38,28,62,255};
    DrawSphere((Vector3){-1.15f,-0.82f,0.25f},0.15f,colArbusto);
    DrawSphere((Vector3){-1.00f,-0.85f,0.28f},0.12f,colArbusto);
    DrawSphere((Vector3){-1.28f,-0.85f,0.28f},0.12f,colArbusto);

    rlPushMatrix();
        rlTranslatef(0.05f,-0.25f,0.0f);
        //casa y chimenea
        DrawCube((Vector3){0.0f,0.0f,0.0f},1.75f,1.35f,1.25f,(Color){92,76,118,255});
        DrawCubeWires((Vector3){0.0f,0.0f,0.0f},1.77f,1.37f,1.27f,(Color){36,24,56,255});
        DrawCube((Vector3){0.52f,0.92f,-0.25f},0.28f,0.72f,0.28f,(Color){62,46,86,255});
        //humo en la chimenea
        for(int i=0;i<5;i++) {
            float paso=fmodf(prog*2.2f+i*0.20f,1.0f);
            float humoX=0.52f+paso*0.26f+sinf(paso*PI*2.0f+i)*0.04f;
            float humoY=1.32f+paso*0.72f;
            float humoZ=-0.25f-paso*0.12f;
            float tamHumo=0.065f+paso*0.085f;
            unsigned char alfaHumo=(unsigned char)((1.0f-paso)*165.0f);
            DrawSphere((Vector3){humoX,humoY,humoZ},tamHumo,(Color){180,165,205,alfaHumo});
        }

        //puerta y ventana iluminada
        DrawCube((Vector3){0.42f,-0.30f,0.635f},0.34f,0.72f,0.04f,(Color){48,34,68,255});

        unsigned char luzR=(unsigned char)(245*pulsoLuz);
        unsigned char luzG=(unsigned char)(185*pulsoLuz);
        unsigned char luzB=(unsigned char)(85*pulsoLuz);
        DrawCube((Vector3){-0.36f,-0.05f,0.635f},0.56f,0.52f,0.04f,(Color){luzR,luzG,luzB,255});
        DrawCube((Vector3){-0.36f,-0.05f,0.658f},0.60f,0.045f,0.02f,(Color){36,24,56,255});
        DrawCube((Vector3){-0.36f,-0.05f,0.658f},0.045f,0.56f,0.02f,(Color){36,24,56,255});
        DrawCube((Vector3){-0.36f,0.22f,0.658f},0.60f,0.045f,0.02f,(Color){36,24,56,255});
        DrawCube((Vector3){-0.36f,-0.32f,0.658f},0.60f,0.045f,0.02f,(Color){36,24,56,255});

        //techo
        float medioAncho=0.96f, medioFondo=0.68f, baseTecho=0.675f, picoTecho=1.38f;
        Color colTecho=(Color){44,30,64,255}, colFronton=(Color){82,66,108,255};
        rlBegin(RL_TRIANGLES);
            rlColor4ub(colTecho.r,colTecho.g,colTecho.b,255);
            rlVertex3f(-medioAncho,baseTecho,medioFondo); rlVertex3f(medioAncho,baseTecho,medioFondo); rlVertex3f(0.0f,picoTecho,medioFondo);
            rlVertex3f(-medioAncho,baseTecho,medioFondo); rlVertex3f(0.0f,picoTecho,medioFondo); rlVertex3f(0.0f,picoTecho,-medioFondo);
            rlVertex3f(-medioAncho,baseTecho,medioFondo); rlVertex3f(0.0f,picoTecho,-medioFondo); rlVertex3f(-medioAncho,baseTecho,-medioFondo);
            rlVertex3f(medioAncho,baseTecho,medioFondo); rlVertex3f(medioAncho,baseTecho,-medioFondo); rlVertex3f(0.0f,picoTecho,-medioFondo);
            rlVertex3f(medioAncho,baseTecho,medioFondo); rlVertex3f(0.0f,picoTecho,-medioFondo); rlVertex3f(0.0f,picoTecho,medioFondo);
            rlColor4ub(colFronton.r,colFronton.g,colFronton.b,255);
            rlVertex3f(-0.875f,baseTecho,0.625f); rlVertex3f(0.875f,baseTecho,0.625f); rlVertex3f(0.0f,picoTecho-0.02f,0.625f);
            rlVertex3f(-0.875f,baseTecho,-0.625f); rlVertex3f(0.0f,picoTecho-0.02f,-0.625f); rlVertex3f(0.875f,baseTecho,-0.625f);
        rlEnd();
    rlPopMatrix();
}

static void corazon(Vector3 pos,float escala,float rotZ,Color col) {
    rlPushMatrix();
        rlTranslatef(pos.x,pos.y,pos.z);
        rlRotatef(rotZ,0.0f,0.0f,1.0f);
        rlScalef(escala,escala,escala);

        //corazon pendiente ***
        DrawSphere((Vector3){-0.042f,0.035f,0.0f},0.052f,col);
        DrawSphere((Vector3){0.042f,0.035f,0.0f},0.052f,col);
        rlBegin(RL_TRIANGLES);
            rlColor4ub(col.r,col.g,col.b,col.a);
            rlVertex3f(-0.094f,0.025f,0.005f);
            rlVertex3f(0.094f,0.025f,0.005f);
            rlVertex3f(0.000f,-0.115f,0.005f);
        rlEnd();
    rlPopMatrix();
}

static void polaroidBase(float anchoFoto,float altoFoto,float zOffset) {
    DrawCube((Vector3){0.0f,0.0f,zOffset},anchoFoto,altoFoto,0.025f,(Color){236,224,242,255});
    DrawCubeWires((Vector3){0.0f,0.0f,zOffset},anchoFoto+0.01f,altoFoto+0.01f,0.03f,(Color){52,26,66,255});
    DrawCube((Vector3){0.0f,altoFoto*0.08f,zOffset+0.016f},anchoFoto*0.84f,altoFoto*0.68f,0.01f,(Color){142,126,178,255});
}

static void recuerdos(float tEsc,float durEsc) {

    float prog=(durEsc>0.001f)?(tEsc/durEsc):0.0f;
    if(prog<0.0f)prog=0.0f;
    if(prog>1.0f)prog=1.0f;

    float flotar=0.025f*sinf(prog*PI*2.0f);
    Color colSilueta=(Color){62,46,86,255};
    //lineas de fondo
    rlBegin(RL_LINES);
        rlColor4ub(76,36,92,130);
        for(int i=-6;i<=6;i++) {
            float lineaY=i*0.24f;
            rlVertex3f(-2.6f,lineaY,-0.45f);
            rlVertex3f(2.6f,lineaY,-0.45f);
        }
    rlEnd();

    //foto de los dos niños
    rlPushMatrix();
        rlTranslatef(-0.56f,0.05f+flotar,0.02f);
        rlRotatef(11.0f+sinf(prog*PI)*3.0f,0.0f,0.0f,1.0f);
        rlRotatef(8.0f,0.0f,1.0f,0.0f);
        polaroidBase(0.92f,1.08f,0.0f);
        float zNinos=0.025f;
        DrawSphere((Vector3){-0.14f,0.14f,zNinos},0.105f,colSilueta);
        DrawCylinderEx((Vector3){-0.17f,-0.22f,zNinos},(Vector3){-0.12f,0.05f,zNinos},0.13f,0.085f,14,colSilueta);
        DrawSphere((Vector3){0.13f,0.16f,zNinos},0.095f,colSilueta);
        DrawSphere((Vector3){0.16f,0.11f,zNinos},0.075f,colSilueta);
        DrawCylinderEx((Vector3){0.10f,-0.22f,zNinos},(Vector3){0.14f,0.07f,zNinos},0.12f,0.075f,14,colSilueta);
    rlPopMatrix();

    //foto del ser amado
    rlPushMatrix();
        rlTranslatef(0.62f,0.36f-flotar*0.7f,-0.03f);
        rlRotatef(-12.0f-sinf(prog*PI)*3.0f,0.0f,0.0f,1.0f);
        rlRotatef(-10.0f,0.0f,1.0f,0.0f);
        polaroidBase(0.68f,0.80f,0.0f);
        float zPareja=0.025f;
        DrawSphere((Vector3){0.02f,0.10f,zPareja},0.092f,colSilueta);
        DrawCylinderEx((Vector3){-0.02f,-0.18f,zPareja},(Vector3){0.03f,0.03f,zPareja},0.12f,0.075f,14,colSilueta);
        corazon((Vector3){0.02f,0.25f,zPareja+0.02f},0.45f,0.0f,(Color){235,85,125,255});
    rlPopMatrix();

    // foto del perrito con la nariz
    rlPushMatrix();
        rlTranslatef(0.22f,-0.30f+flotar*0.8f,0.06f);
        rlRotatef(-8.0f+sinf(prog*PI)*4.0f,0.0f,0.0f,1.0f);
        rlRotatef(-4.0f,0.0f,1.0f,0.0f);
        polaroidBase(0.66f,0.78f,0.0f);
        float zPerro=0.025f;
        DrawCylinderEx((Vector3){0.0f,-0.18f,zPerro},(Vector3){0.0f,-0.02f,zPerro},0.11f,0.095f,14,(Color){225,215,210,255});
        DrawSphere((Vector3){0.0f,0.08f,zPerro+0.01f},0.115f,(Color){168,108,78,255});
        DrawSphere((Vector3){0.0f,0.058f,zPerro+0.105f},0.055f,(Color){238,226,220,255});
        DrawCylinderEx((Vector3){-0.11f,0.12f,zPerro+0.01f},(Vector3){-0.15f,-0.03f,zPerro+0.01f},0.045f,0.032f,10,(Color){125,74,52,255});
        DrawCylinderEx((Vector3){0.11f,0.12f,zPerro+0.01f},(Vector3){0.15f,-0.03f,zPerro+0.01f},0.045f,0.032f,10,(Color){125,74,52,255});
        DrawSphere((Vector3){-0.042f,0.10f,zPerro+0.115f},0.015f,(Color){28,18,24,255});
        DrawSphere((Vector3){0.042f,0.10f,zPerro+0.115f},0.015f,(Color){28,18,24,255});
        DrawSphere((Vector3){0.000f,0.066f,zPerro+0.162f},0.014f,(Color){20,10,16,255});
    rlPopMatrix();
}

static void Darkhold(float tEsc,float durEsc) {
    float prog=(durEsc>0.001f)?(tEsc/durEsc):0.0f;
    if (prog<0.0f)prog =0.0f;
    if (prog>1.0f)prog= 1.0f;
    float flotar = 0.045f*sinf(prog*PI*2.0f);
    float pulso=1.0f+0.04f*sinf(prog*PI*4.0f);

    //anillos morados detras del libro como espirales
    rlPushMatrix();
        rlTranslatef(0.0f,0.03f+flotar,-0.30f);
        rlRotatef(prog*75.0f,0.0f,0.0f,1.0f);
        DrawCircle3D((Vector3){0.0f,0.0f,0.0f},0.96f*pulso,(Vector3){0,0,1},0.0f,(Color){125,65,175,110});
        DrawCircle3D((Vector3){0.0f,0.0f,0.0f},0.68f*pulso,(Vector3){0,0,1},0.0f,(Color){165,85,215,130});
    rlPopMatrix();

    //destellos rojos alrededor del libro
    rlBegin(RL_LINES);
        for (int i=0;i<6;i++) {
            float ang=i*(2.0f*PI/6.0f)+prog*2.6f;
            float onda=sinf(prog*PI*6.0f+i*1.4f)*0.05f;
            unsigned char alfa= (unsigned char)(120+80*sinf(prog*PI*4.0f+i));
            rlColor4ub(225,35,55,alfa);
            float x0 =cosf(ang)*0.48f, y0=sinf(ang)*0.48f+flotar;
            float xm= cosf(ang+onda)*0.56f, ym=sinf(ang+onda)*0.56f+flotar;
            float x1= cosf(ang-onda)*0.64f, y1=sinf(ang-onda)*0.64f+flotar;
            rlVertex3f(x0,y0,-0.15f); rlVertex3f(xm,ym,-0.15f);
            rlVertex3f(xm,ym,-0.15f); rlVertex3f(x1,y1,-0.15f);
        }
    rlEnd();

    //libro flotando
    rlPushMatrix();
        rlTranslatef(0.0f,0.03f+flotar,0.02f);
        rlRotatef(-18.0f+sinf(prog*PI)*14.0f,0.0f,1.0f,0.0f);
        rlRotatef(13.0f,0.0f,0.0f,1.0f);
        float anchoLibro=0.58f, altoLibro=0.76f, grosorLibro=0.14f;
        DrawCube((Vector3){0.02f,0.0f,0.0f},anchoLibro*0.92f,altoLibro*0.90f,grosorLibro*0.78f,(Color){155,118,128,255});
        DrawCube((Vector3){-anchoLibro*0.48f,0.0f,0.0f},0.04f,altoLibro+0.02f,grosorLibro+0.02f,(Color){72,24,58,255});
        DrawCube((Vector3){0.0f,0.0f,grosorLibro*0.45f},anchoLibro,altoLibro,0.03f,(Color){24,12,32,255});
        DrawCubeWires((Vector3){0.0f,0.0f,grosorLibro*0.45f},anchoLibro+0.02f,altoLibro+0.02f,0.045f,(Color){185,55,95,220});
        DrawCube((Vector3){0.0f,0.0f,-grosorLibro*0.45f},anchoLibro,altoLibro,0.03f,(Color){20,10,26,255});

        // ojo con picos en la portada
        float zCara=grosorLibro*0.45f+0.020f;
        int picos=14;
        float rBase=0.11f, rPunta=0.185f*pulso;

        rlBegin(RL_TRIANGLES);
            for(int i=0;i<picos;i++) {
                float a0=i*(2.0f*PI/picos), a1=(i+1)*(2.0f*PI/picos), am=(a0+a1)*0.5f;
                float escPico=(i%2==0)?1.0f:0.78f;
                float bx0=cosf(a0)*rBase*1.15f, by0=sinf(a0)*rBase*0.85f;
                float bx1=cosf(a1)*rBase*1.15f, by1=sinf(a1)*rBase*0.85f;
                float px=cosf(am)*rPunta*escPico*1.15f, py=sinf(am)*rPunta*escPico*0.85f;

                rlColor4ub(185,25,55,225);
                rlVertex3f(bx0,by0,zCara); rlVertex3f(bx1,by1,zCara); rlVertex3f(px,py,zCara);
            }

            int segOjo=22;
            for(int i=0;i<segOjo;i++) {
                float t0=-PI+i*(2.0f*PI/segOjo), t1=-PI+(i+1)*(2.0f*PI/segOjo);
                float x0=cosf(t0)*0.14f, y0=sinf(t0)*0.075f*fabsf(cosf(t0*0.5f));
                float x1=cosf(t1)*0.14f, y1=sinf(t1)*0.075f*fabsf(cosf(t1*0.5f));

                rlColor4ub(215,32,62,245);
                rlVertex3f(0.0f,0.0f,zCara+0.002f); rlVertex3f(x0,y0,zCara+0.002f); rlVertex3f(x1,y1,zCara+0.002f);
            }

            for(int i=0;i<16;i++) {
                float a0=i*(2.0f*PI/16.0f), a1=(i+1)*(2.0f*PI/16.0f);
                rlColor4ub(14,6,18,255);
                rlVertex3f(0.0f,0.0f,zCara+0.005f);
                rlVertex3f(cosf(a0)*0.032f,sinf(a0)*0.048f,zCara+0.005f);
                rlVertex3f(cosf(a1)*0.032f,sinf(a1)*0.048f,zCara+0.005f);
            }
        rlEnd();
    rlPopMatrix();

    //chispitas moradas alrededor
    for(int i=0;i<8;i++) {
        float ang=i*(2.0f*PI/8.0f)+prog*1.8f;
        float rad=0.54f+0.12f*sinf(prog*PI*2.0f+i);
        Vector3 pt={cosf(ang)*rad,sinf(ang)*rad+0.03f+flotar,0.06f+0.08f*cosf(prog*PI*2.0f+i)};
        DrawSphere(pt,0.015f,(Color){185,110,235,190});
    }
}

static void mano(float tEsc,float durEsc) {
    float prog=(durEsc>0.001f)?(tEsc/durEsc):0.0f;
    if(prog<0.0f)prog=0.0f;
    if(prog>1.0f)prog=1.0f;
    //rejas verticales atras como carcel para simular que esta encerrado
    for(int i=-3;i<=3;i++) {
        float rejaX=i*0.44f;
        DrawCylinder((Vector3){rejaX,-1.2f,-0.55f},0.042f,0.042f,2.4f,12,(Color){32,22,48,255});
    }

    rlPushMatrix();
        rlTranslatef(0.02f,-0.10f+0.02f*sinf(prog*PI*2.0f),0.0f);
        rlRotatef(62.0f+sinf(prog*PI)*5.0f,0.0f,0.0f,1.0f);

        //manga, antebrazo y manita
        DrawCylinderEx((Vector3){-0.74f,-0.32f,-0.02f},(Vector3){-0.25f,-0.10f,0.0f},0.15f,0.115f,16,(Color){95,16,26,255});
        DrawCylinderEx((Vector3){-0.25f,-0.10f,0.0f},(Vector3){0.12f,0.038f,0.015f},0.11f,0.090f,16,(Color){210,130,120,255});
        DrawCube((Vector3){0.17f,0.04f,0.015f},0.24f,0.19f,0.065f,(Color){210,130,120,255});

        //pulgar y cuatro dedos
        float angulosDedos[5]={0.72f,0.02f,-0.24f,-0.48f,-0.70f};
        float largosDedos[5]={0.14f,0.23f,0.25f,0.22f,0.18f};
        for(int d=0;d<5;d++) {
            float ang=angulosDedos[d]+0.03f*sinf(prog*PI*2.0f+d);
            float len=largosDedos[d];
            float ox=(d==0)?0.14f:0.27f;
            float oy=(d==0)?0.11f:(0.10f-(d-1)*0.048f);
            Vector3 p0={ox,oy,0.015f};
            Vector3 p1={ox+cosf(ang)*len,oy+sinf(ang)*len,0.015f};
            DrawSphere(p0,0.028f,(Color){210,130,120,255});
            DrawCylinderEx(p0,p1,0.030f,0.021f,12,(Color){210,130,120,255});
        }
    rlPopMatrix();
}

static Vector3 lerpVec3(Vector3 a,Vector3 b,float t){
    if(t<0.0f)t=0.0f;
    if(t>1.0f)t=1.0f;
    return (Vector3){a.x+(b.x-a.x)*t,a.y+(b.y-a.y)*t,a.z+(b.z-a.z)*t};
}

static Color aplicarFiltro(Color c,float sat,int flashRojo) {
    if(sat<0.0f)sat=0.0f;
    if(sat>1.0f)sat=1.0f;
    int gris=(int)(0.299f*c.r+0.587f*c.g+0.114f*c.b);
    int r=(int)(gris+(c.r-gris)*sat);
    int g=(int)(gris+(c.g-gris)*sat);
    int b=(int)(gris+(c.b-gris)*sat);
    if(flashRojo>0){ r+=flashRojo; if(r>255)r=255; g-=flashRojo/3; if(g<0)g=0; b-=flashRojo/3; if(b<0)b=0; }
    return (Color){(unsigned char)r,(unsigned char)g,(unsigned char)b,c.a};
}

static float satCine(float t,float duraTotalCine){
    if(t<22.0f)return 1.0f;
    if(t<26.0f)return 1.0f-((t-22.0f)/4.0f);
    if(t<98.0f)return 0.0f;
    if(t<duraTotalCine)return (t-98.0f)/(duraTotalCine-98.0f);
    return 1.0f;
}

static int flashCine(float t){
    if(t>=22.0f&&t<=26.0f)
    {
        float x=(t-22.0f)/4.0f;
        return (int)(sinf(x*PI)*135.0f);
    }
    return 0;
}

static void dibujarEscena(Texture2D tex,const char *nombreArchivo,int escena,int idxEscena2_1, float tEscena,float durEscena,
 float sat,int filtro,int ancho,int alto){

    float prog=(durEscena>0.001f)?(tEscena/durEscena):0.0f;
    if(prog<0.0f)prog=0.0f;
    if(prog>1.0f)prog=1.0f;

    float zoom=1.0f+0.08f*sinf(prog*PI);
    float paneoX=sinf(prog*PI*2.0f)*18.0f;
    float paneoY=cosf(prog*PI)*10.0f;
    Color tinte=aplicarFiltro(WHITE,sat,filtro);

    if (tex.id!=0){
        Rectangle src={0.0f,0.0f,(float)tex.width,(float)tex.height};
        float wDst=(float)ancho*zoom, hDst=(float)alto*zoom;
        Rectangle dst={((float)ancho-wDst)*0.5f+paneoX,((float)alto-hDst)*0.5f+paneoY,wDst,hDst};
        DrawTexturePro(tex,src,dst,(Vector2){0.0f,0.0f},0.0f,tinte);

        //pulso en la toma 4
        if (escena==3){
            float pulsoVentana=0.06f+0.04f*sinf(prog*PI*3.0f);
            DrawRectangle(0,0,ancho,alto,(Color){125,65,195,(unsigned char)(pulsoVentana*255.0f)});
        }

        if (escena==idxEscena2_1&&tEscena<1.2f){
            float fade=1.0f-(tEscena/1.2f);
            float alphaRojo=0.35f*fade;
            if(alphaRojo>0.0f)DrawRectangle(0,0,ancho,alto,(Color){210,18,28,(unsigned char)(alphaRojo*255.0f)});
        }
    }
    else {
        ClearBackground(aplicarFiltro((Color){36,24,54,255},sat,filtro));
        DrawText(TextFormat("Falta: assets/cinematica/%s",nombreArchivo),160,alto/2-30,22,GOLD);
        DrawText("Vista previa de respaldo activa",160,alto/2+5,18,LIGHTGRAY);
    }
}

//regresa 1 para ir al juego y 2 para volver al menu
int EjecutarCinematica(int ancho,int alto,int audioCargado,Music musicaCine){
    const char *archivosCine[totalTomas]={
        "escena_01.png","escena_02.png","escena_2_1.png","escena_03.png","escena_04.png",
        "escena_05.png","escena_06.png","escena_07.png","escena_08.png","escena_8_1.png",
        "escena_09.png","escena_11.png","escena_12.png","escena_13.png","escena_14.png"
    };
    const int idxCasa=0, idxRecuerdos=1, idxEscena2_1=2, idxDarkhold=11, idxMano=13;

    float duracionesCine[totalTomas]={
        5.4f,8.0f,8.5f,7.5f,6.5f,8.0f,6.5f,7.5f,8.5f,11.5f,11.5f,9.0f,8.5f,7.5f,10.5f
    };

    float duraTotalCine=0.0f;
    for (int i=0;i<totalTomas;i++)duraTotalCine+=duracionesCine[i];

    Texture2D texCine[totalTomas]={0};
    for (int i=0;i<totalTomas;i++)
    {
        if (i==idxCasa||i==idxRecuerdos||i==idxDarkhold||i==idxMano) continue;
        char rel[160], resuelta[240];
        snprintf (rel,sizeof(rel),"assets/cinematica/%s",archivosCine[i]);
        if (rutas(rel,resuelta,sizeof(resuelta)))texCine[i]=LoadTexture(resuelta);
    }

    SubtituloCine subs[]={
        {0.0f,"Habia un tiempo en que esta casa era un hogar... hasta que lo perdió todo."},
        {5.0f,"Perdió a quien mas amaba... a sus hijos, a su hermano..."},
        {10.0f,"...e incluso a su perro. El calor se fue apagando y solo quedó el silencio."},
        {15.0f,"Cuando todo se vino abajo, nadie fue a ayudarla, nadie le tendió la mano."},
        {20.0f,"Nadie le enseño a controlar lo que despertaba dentro de ella... solo grietas, niebla.."},
        {25.0f,"y el eco de su propia soledad."},
        {29.0f,"Wanda: Rompes las reglas y te vuelves un heroe, yo lo hago y me vuelvo el enemigo..."},
        {33.0f,"no es justo verdad?..."},
        {36.0f,"Wanda: Abandonaré esta realidad e iré donde pueda estar con mis hijos."},
        {42.0f,"Steven: Tuviste que hacer terribles sacrificios."},
        {44.0f,"Wanda: Tuve que fue atraverzarle el craneo al hombre que amaba... y fue para nada."},
        {50.0f,"Steven: No podemos dejar que entres en el multiverso!!!"},
        {54.0f,"Wanda: No soy un moustro Steven...soy una madre."},
        {58.0f,"Steven: Wanda, no tienes hijos... | Wanda: Se que ahi estan..."},
        {62.0f,"porque en sueños los puedo ver... y los veo cada noche"},
        {67.0f,"(Niños: Mamaaá! | Wanda en otro universo: Tranquilos, tranquilos!) | Wanda: Alejate de ellos!!"},
        {76.0f,"Niños: Mamaaá... vete de nuestra casa!, no eres mamaaá, largoo, largatee!  | Wanda: Dije basta!."},
        {85.0f,"Niños: No nos hagas daño....por favor... | Wanda: Yo jamas les haria daño.. jamás!."},
        {95.0f,"Entonces apareció el Darkhold... susurrandole promesas a la oscuridad."},
        {100.0f,"Le dijo que podia llenar el vacio.. que podia llenar el dolor si aceptaba su poder."},
        {105.0f,"Pero cada vez que cedía, algo mas de ella quedaba atrapado."},
        {110.0f,"Algo la tiene encadenada en esta pesadilla...y si no rompe este encierro, se va perder para siempre..."}
    };
    int totalSubs=(int)(sizeof(subs)/sizeof(subs[0]));

    Camera3D cam={0};
    cam.up=(Vector3){0.0f,1.0f,0.0f};
    cam.fovy=58.0f;
    cam.projection=CAMERA_PERSPECTIVE;

    int cinePausada=0, finCinematica=0, terminado=0, accionSalida=1;
    float tiempoCine=0.0f;

    Rectangle btnMenuFin={(float)ancho*0.5f-225.0f,(float)alto*0.5f+20.0f,210.0f,46.0f};
    Rectangle btnJuegoFin={(float)ancho*0.5f+15.0f,(float)alto*0.5f+20.0f,210.0f,46.0f};

    if (audioCargado){
        StopMusicStream(musicaCine);
        PlayMusicStream(musicaCine);
    }

    while (!WindowShouldClose()&&!terminado){
        float dt=GetFrameTime();
        if (audioCargado)UpdateMusicStream(musicaCine);

        if(!finCinematica&&(IsKeyPressed(KEY_P)||IsKeyPressed(KEY_SPACE))){
            cinePausada=!cinePausada;
            if (audioCargado){
                if (cinePausada)PauseMusicStream(musicaCine);
                else ResumeMusicStream(musicaCine);
            }
        }
        if(IsKeyPressed(KEY_R)){
            tiempoCine=0.0f;
            cinePausada=0;
            finCinematica=0;
            if(audioCargado){StopMusicStream(musicaCine);PlayMusicStream(musicaCine);}
        }

        //si ya termino la cinematica, hay que seleccionar si volver o jugar
        if(finCinematica){
            Vector2 mouse=GetMousePosition();
            if ((IsMouseButtonPressed(MOUSE_LEFT_BUTTON)&&CheckCollisionPointRec(mouse,btnMenuFin))||IsKeyPressed(KEY_M)){
                accionSalida=2;
                terminado=1;
            }
            if ((IsMouseButtonPressed(MOUSE_LEFT_BUTTON)&&CheckCollisionPointRec(mouse,btnJuegoFin))||IsKeyPressed(KEY_ENTER)){
                accionSalida=1;
                terminado=1;
            }
        } else if (!cinePausada){
            if(audioCargado){
                tiempoCine=GetMusicTimePlayed(musicaCine);
                if(tiempoCine>=duraTotalCine||!IsMusicStreamPlaying(musicaCine)){
                    tiempoCine=duraTotalCine;
                    finCinematica=1;
                    StopMusicStream(musicaCine);
                }
            } else {
                tiempoCine+=dt;
                if(tiempoCine>=duraTotalCine){
                    tiempoCine=duraTotalCine;
                    finCinematica=1;
                }
            }
        }

        int escena= totalTomas-1;
        float ac=0.0f, tE=0.0f, dE=duracionesCine[escena];
        for (int i=0;i<totalTomas;i++) {
            if(tiempoCine<ac+duracionesCine[i]){
                escena=i; tE=tiempoCine-ac; dE=duracionesCine[i];
                break;
            }
            ac+=duracionesCine[i];
        }
        float pEsc=(dE>0.001f)?(tE/dE):0.0f;

        if (escena==idxCasa){
            cam.position=lerpVec3((Vector3){0.35f,0.25f,3.60f},(Vector3){-0.25f,0.12f,2.85f},pEsc);
            cam.target=(Vector3){0.0f,0.05f,0.0f};
        }
        else if (escena==idxRecuerdos) {
            cam.position=lerpVec3((Vector3){-0.18f,0.10f,1.95f},(Vector3){0.18f,-0.06f,1.55f},pEsc);
            cam.target=(Vector3){0.04f,0.0f,0.0f};
        }
        else if (escena==idxDarkhold) {
            cam.position=lerpVec3((Vector3){0.22f,0.10f,1.75f},(Vector3){-0.22f,-0.05f,1.35f},pEsc);
            cam.target=(Vector3){0.0f,0.04f,0.0f};
        }
        else if(escena==idxMano) {
            cam.position=lerpVec3((Vector3){-0.20f,0.12f,1.65f},(Vector3){0.22f,-0.06f,1.30f},pEsc);
            cam.target=(Vector3){0.08f,-0.02f,0.0f};
        }
        float sat=satCine(tiempoCine,duraTotalCine);
        int filtro=flashCine(tiempoCine);

        BeginDrawing();
            if(escena==idxCasa){
                ClearBackground((Color){28,18,52,255});
                BeginMode3D(cam); casa(tE,dE); EndMode3D();
            }
            else if(escena==idxRecuerdos) {
                ClearBackground((Color){44,18,56,255});
                BeginMode3D(cam); recuerdos(tE,dE); EndMode3D();
            }
            else if (escena==idxDarkhold){
                ClearBackground((Color){36,16,52,255});
                BeginMode3D(cam); Darkhold(tE,dE); EndMode3D();
            }
            else if(escena==idxMano){
                ClearBackground((Color){38,22,62,255});
                BeginMode3D(cam); mano(tE,dE); EndMode3D();
            }
            else {
                dibujarEscena(texCine[escena],archivosCine[escena],escena,idxEscena2_1,tE,dE,sat,filtro,ancho,alto);
            }

            if (filtro>0) DrawRectangle(0,0,ancho,alto,(Color){210,15,25,(unsigned char)(filtro*1.5f)});
            const char *subActual =subs[0].texto;
            for (int i=0;i<totalSubs;i++) if(tiempoCine>=subs[i].tiempo)subActual =subs[i].texto;
            DrawRectangle(40,alto-115,ancho-80,65,(Color){0,0,0,185});
            if (subActual)DrawText(subActual,60,alto-95,18,RAYWHITE);

            DrawText(TextFormat("Toma %d/%d (%s) | %.1f / %.1fs | [P] %s | [R] Reiniciar",
                     escena+1,totalTomas,
                     (escena==idxCasa)?"CASA_3D":
                     (escena==idxRecuerdos)?"RECUERDOS_3D":
                     (escena==idxDarkhold)?"DARKHOLD_3D":
                     (escena==idxMano)?"MANO_3D":archivosCine[escena],
                     tiempoCine,duraTotalCine,cinePausada?"Reanudar":"Pausar"),20,16,16,LIGHTGRAY);

            //botones al terminar la cinematica
            if (finCinematica){
                DrawRectangle(0,0,ancho,alto,(Color){10,6,18,175});
                DrawRectangle(ancho/2-255,alto/2-75,510,165,(Color){26,18,40,245});
                DrawRectangleLines(ancho/2-255,alto/2-75,510,165,GOLD);
                DrawText("Fin de la cinematica",ancho/2-125,alto/2-50,26,RAYWHITE);

                DrawRectangleRec(btnMenuFin,(Color){55,38,82,255});
                DrawRectangleLinesEx(btnMenuFin,2,RAYWHITE);
                DrawText("Volver a menu [M]",(int)btnMenuFin.x+18,(int)btnMenuFin.y+13,19,RAYWHITE);

                DrawRectangleRec(btnJuegoFin,(Color){40,105,72,255});
                DrawRectangleLinesEx(btnJuegoFin,2,RAYWHITE);
                DrawText("Ir al juego [Enter]",(int)btnJuegoFin.x+20,(int)btnJuegoFin.y+13,19,RAYWHITE);
            }
        EndDrawing();
    }
    if (audioCargado)StopMusicStream(musicaCine);
    for (int i=0;i<totalTomas;i++)if(texCine[i].id!=0)UnloadTexture(texCine[i]);
    if (WindowShouldClose()) return 2;
    return accionSalida;
}