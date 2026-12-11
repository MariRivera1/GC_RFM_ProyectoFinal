@echo off
cd /d "%~dp0.."
if exist ..\freeglut.dll copy /Y ..\freeglut.dll bin\ >nul 2>&1
C:\raylib\w64devkit\bin\i686-w64-mingw32-gcc.exe src\juego.c src\cuarto_oscuro.c src\cierre_final.c src\protagonista.c src\GC_RFM_rostro_final.c -I src -I .. -L .. -L bin -lfreeglut -lopengl32 -lglu32 -lm -o bin\sala_gl.exe
if %errorlevel% neq 0 pause & exit /b %errorlevel%
C:\raylib\w64devkit\bin\gcc.exe src\menu.c src\cinematica.c -I src -I C:\raylib\raylib\src -L C:\raylib\raylib\src -lraylib -lopengl32 -lgdi32 -lwinmm -o bin\app.exe
if %errorlevel% neq 0 pause & exit /b %errorlevel%
.\bin\app.exe