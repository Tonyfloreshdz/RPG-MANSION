#include <iostream>
#include <raylib.h>

using namespace std;


//barra de carga
int progreso = 0;
//tiempo entre movimiento
float tiempoMovimiento = 0;
//Pausa
bool pausado = false;
//Player
Texture2D texturaJugador;

//OPCIONES
enum Pantalla{
    CARGA,
    MENU,
    JUEGO,
    SALIR,
    PAUSA,
    GAMEOVER
};
// DIRECCIONES DE MOVIMIENTO
enum Direccion {
    NINGUNA, //INICIO
    ARRIBA,
    ABAJO,
    IZQUIERDA,
    DERECHA
};
//movimiento
struct JUGADOR{
    int x;
    int y;
};
JUGADOR jugador = {1,1};


//PANTALLA DE CARGA
void pantallaCarga(int progreso){
    ClearBackground(BLACK);
    const char *texto = "CARGANDO...";
    int tamanio=40;
    int x = (GetScreenWidth() - MeasureText(texto, tamanio)) / 2;
    DrawText(texto, x, 150, 40, WHITE);
    //Barra de carga
    int anchoBarra = 500;
    int xBarra = (GetScreenWidth() - anchoBarra) / 2;
    DrawRectangle(xBarra, 250, anchoBarra, 30, DARKGRAY);
    DrawRectangle(xBarra, 250, progreso * 5, 30, GREEN);
}


//MENU
Pantalla pantallaMenu(){
    //color de fondo
    ClearBackground(DARKBLUE);

    //Texto Menu
    const char *texto = "MENU PRINCIPAL";
    int tamanio=40;
    int x = (GetScreenWidth() - MeasureText(texto, tamanio)) / 2;
    DrawText(texto, x, 150, 40, WHITE);

    //Botones               x    y  anch  alt
    Rectangle botonPLAY = {300, 200, 200, 50};
    Rectangle botonSALIR = {300, 300, 200, 50};
    DrawRectangleRec(botonPLAY, BLUE);
    Texture2D imgPlay = LoadTexture("assets/images/Menu/play.png");
    DrawTexturePro(imgPlay,{0, 0, (float)imgPlay.width, (float)imgPlay.height}, botonPLAY, {0,0}, 0.0f, WHITE);
    if(CheckCollisionPointRec(GetMousePosition(), botonPLAY)){
        if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT)){
            return JUEGO;
        }
    }
    DrawRectangleRec(botonSALIR, RED);
    if(CheckCollisionPointRec(GetMousePosition(), botonSALIR)){
        if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT)){
            return SALIR;
        }
    }
    return MENU;
}


//MAPA Y JUGADOR
int mapaJuego[10][10] = {
    {1,1,1,1,1,1,1,1,1,1},
    {1,0,0,0,0,0,0,0,0,1},
    {1,0,1,1,0,0,1,0,0,1},
    {1,0,0,0,0,0,1,0,0,1},
    {1,0,1,0,0,0,0,0,0,1},
    {1,0,1,0,1,1,0,1,0,1},
    {1,0,0,0,0,0,0,1,0,1},
    {1,0,1,1,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,1},
    {1,1,1,1,1,1,1,1,1,1}
};
const int tamanoCelda = 50;
void moverJugador() {
    int nuevaX = jugador.x;
    int nuevaY = jugador.y;

    if(IsKeyPressed(KEY_W)){nuevaY--;}
    else if(IsKeyPressed(KEY_S)){nuevaY++;}
    else if(IsKeyPressed(KEY_A)){nuevaX--;}
    else if(IsKeyPressed(KEY_D)){nuevaX++;}

    if(mapaJuego[nuevaY][nuevaX] != 1){
        jugador.x = nuevaX;
        jugador.y = nuevaY;
    }
}
void dibujarMapa() {
    for(int fila = 0; fila < 10; fila++) {
        for(int columna = 0; columna < 10; columna++) {
            int x = columna * tamanoCelda;
            int y = fila * tamanoCelda;

            if(mapaJuego[fila][columna] == 1){
                DrawRectangle(x, y, tamanoCelda, tamanoCelda, DARKGRAY);
            }else{
                DrawRectangle(x, y, tamanoCelda, tamanoCelda, LIGHTGRAY);
            }
        }
    }
}
void dibujarJugador() {
    DrawTextureEx(
        texturaJugador, //textura
        {
            jugador.x * tamanoCelda,
            jugador.y * tamanoCelda,
        },
        0.0f, //rotacion
        2.5f, //escala
        WHITE
    );
}
void mapa() {
    ClearBackground(BLACK);

    moverJugador();
    dibujarMapa();
    dibujarJugador();
}


int main(){
    int ancho = GetMonitorWidth(0);
    int alto = GetMonitorHeight(0);
    
    InitWindow(ancho, alto, "MANSION DE LOS ENIGMAS");
    texturaJugador = LoadTexture("assets/images/Game/Jugador.png");
    SetTargetFPS(60);
    SetExitKey(KEY_NULL);
    Pantalla PantallaActual = JUEGO;
    
    while(!WindowShouldClose()){
        if(IsKeyPressed(KEY_F11)){
            ToggleFullscreen();
        }
        if(IsKeyPressed(KEY_F4)){
            CloseWindow();
        }
        BeginDrawing();
        switch(PantallaActual){
            case CARGA:
                progreso++;
                if(progreso >= 100){
                    PantallaActual = MENU;
                }
                pantallaCarga(progreso);
                break;

            case MENU:
                PantallaActual = pantallaMenu();
                break;

            case JUEGO:
                if(IsKeyPressed(KEY_ESCAPE)){
                    pausado = !pausado;
                }
                if(!pausado){
                    mapa();
                }else{
                    mapa();
                    DrawRectangle(
                        0, 0,
                        GetScreenWidth(),
                        GetScreenHeight(),
                        Fade(BLACK, 0.5f)
                    );

                    DrawText(
                        "PAUSA",
                        GetScreenWidth()/2 - 80,
                        GetScreenHeight()/2 - 100,
                        40,
                        WHITE
                    );

                    DrawText(
                        "ESC - Continuar",
                        GetScreenWidth()/2 - 120,
                        GetScreenHeight()/2,
                        30,
                        WHITE
                    );
                }
                break;
        }
        EndDrawing();
    }
    CloseWindow();
    return 0;
}