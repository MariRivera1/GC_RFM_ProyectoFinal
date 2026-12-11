# Umbral de Cenizas: El Juicio final (Proyecto Final GC)

Videojuego interactivo 3D de terror psicológico y tipo *Escape Room* desarrollado en lenguaje C utilizando **Raylib** y **OpenGL (GLUT/GLU)**. Integra una cinemática introductoria sincronizada con audio, cámaras dinámicas en primera y tercera persona, iluminación local, texturizado procedural, estructuras de datos aplicadas y personaje basado en un modelo facial 3D de 65 vértices con expresiones dinámicas.

## Estructura del Repositorio
- `src/`: Código fuente en C y cabeceras, junto con las mallas faciales (`vertices*.txt`).
- `assets/`: Texturas, ilustraciones de cinemática y audio 
- `doc/`: Documento técnico final en PDF y diagramas de arquitectura del sistema.
- `bin/`: Ejecutables compilados (`menu.exe`, `app.exe`), biblioteca dinámica (`freeglut.dll`) y script de inicio (`run.bat`).

## Clonación
```bash
git clone https://github.com/MariRivera1/ProyectoFinalGC_RiveraFelipe_Mariana.git
cd ProyectoFinalGC_RiveraFelipe_Mariana
```

## Dependencias y Compilación
- **Librerías:** Raylib + OpenGL (`raylib`, `freeglut`, `opengl32`, `glu32`, `gdi32`, `winmm`)


## Controles
- **Desplazamiento:** `W`, `A`, `S`, `D`
- **Rotar cámara:** Flechas de dirección / Ratón (arrastre)
- **Recoger el Darkhold:** `F`
- **Inspeccionar pistas, abrir teclados y encender velas:** `O`
- **Responder acertijos / Elegir opción en menú:** `1`, `2`, `3` / Clic
- **Entregar monedas al espejo / Recoger nota de velas:** `V`
- **Abrir / cerrar libreta de códigos:** `N` / `C`
- **Pulso / onda expansiva (aturdir al ente):** `Espacio` / `R`
- **Pausa / Reanudar (o abrir puerta con llave):** `P`
- **Avanzar diálogos / Continuar:** `Enter` / Clic
- **Salir:** `ESC`