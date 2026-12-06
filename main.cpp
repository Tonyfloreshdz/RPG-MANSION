#include <iostream>
#include <raylib.h>
#include <vector>
//#include <queue>
//#include <cmath>

#include <cstdlib>
#define PL_MPEG_IMPLEMENTATION
#include "pl_mpeg.h"

using namespace std;

const int tamanoCelda = 80; //50x50pix
//camara
Camera2D camara = { 0 };
//barra de carga
int progreso = 0;
//pausa
bool pausado = false;
//Player
int frameJugador = 0;//caminata
float tiempoFrame = 0.0f;
Texture2D texturaJugador;

Texture2D texturaPared;
Texture2D texturaPared2;
Texture2D texturaz;
Texture2D texturad;

Texture2D texturaPiso;
Texture2D texturaPuerta;

//Abajo
Texture2D DOWN1,DOWN2,DOWN3,DOWN4,DOWN5,DOWN6;
//Derecha e Izquierda
Texture2D LF1,LF2,LF3,LF4,LF5,LF6;
//Arriba
Texture2D UP1,UP2,UP3,UP4,UP5,UP6;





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
Direccion direccionJugador = NINGUNA;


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

void CargarTexturas(){
    texturaJugador = LoadTexture("assets/images/Game/Jugador.png");
    texturaPared = LoadTexture("assets/images/Game/Pared.png");
    texturaPared2 = LoadTexture("assets/images/Game/Pared2.png");
    texturaPiso = LoadTexture("assets/images/Game/Piso.png");
    texturaPuerta = LoadTexture("assets/images/Game/Puerta.png");

    texturaz = LoadTexture("assets/images/Game/Izq.png");
    texturad = LoadTexture("assets/images/Game/Der.png");

    DOWN1 = LoadTexture("assets/images/Game/Jugador/Run1.png");
    DOWN2 = LoadTexture("assets/images/Game/Jugador/Run2.png");
    DOWN3 = LoadTexture("assets/images/Game/Jugador/Run3.png");
    DOWN4 = LoadTexture("assets/images/Game/Jugador/Run4.png");
    DOWN5 = LoadTexture("assets/images/Game/Jugador/Run5.png");
    DOWN6 = LoadTexture("assets/images/Game/Jugador/Run6.png");

    LF1 = LoadTexture("assets/images/Game/Jugador/Run13.png");
    LF2 = LoadTexture("assets/images/Game/Jugador/Run14.png");
    LF3 = LoadTexture("assets/images/Game/Jugador/Run15.png");
    LF4 = LoadTexture("assets/images/Game/Jugador/Run16.png");
    LF5 = LoadTexture("assets/images/Game/Jugador/Run17.png");
    LF6 = LoadTexture("assets/images/Game/Jugador/Run18.png");

    UP1 = LoadTexture("assets/images/Game/Jugador/Run25.png");
    UP2 = LoadTexture("assets/images/Game/Jugador/Run26.png");
    UP3 = LoadTexture("assets/images/Game/Jugador/Run27.png");
    UP4 = LoadTexture("assets/images/Game/Jugador/Run28.png");
    UP5 = LoadTexture("assets/images/Game/Jugador/Run29.png");
    UP6 = LoadTexture("assets/images/Game/Jugador/Run30.png");
}



//-----------------------
//   MAPA Y JUGADOR
//-----------------------
const float velocidadJugador = 200.0f;
const float velocidadJugadorCorriendo = 400.0f;
//tamano de mapa
struct Tamano{
    int filas;
    int columnas;
};
//posicion
struct Pos{
    int x,y;
};
//Conecta un mapa
struct Puerta{
    Pos pos;            //puerta
    int mapaDestino;    //mapa al que lleva
    Pos llegada;        //donde aparece
};
//mapas
struct Mapa{
    vector<vector<int>> celdas; //0=libre, 1=pared, 2=puerta
    vector<Puerta> puertas;     //puertas del mapa
};
//Compara dos posiciones
bool mismaPosicion(Pos a, Pos b) {
    if (a.x == b.x && a.y == b.y) {
        return true;
    }
    return false;
}
//Devuelve tamano
Tamano obtenerTamano(const Mapa& mapa){
    Tamano tamano;
    tamano.filas = (int)mapa.celdas.size();
    tamano.columnas = (int)mapa.celdas[0].size();

    return tamano;
}
//movimiento por pixeles
Vector2 celdaAPixeles(Pos celda){
    Vector2 pixeles;
    pixeles.x = (float)(celda.x * tamanoCelda);
    pixeles.y = (float)(celda.y * tamanoCelda);

    return pixeles;
}
//---------------------
// MAPA
//---------------------
vector<Mapa> listaMapas;
int mapaActual = 0;
Pos jugadorPos = {1, 1};
Vector2 jugadorPixeles = {50, 50};
bool jugadorMoviendose = false;
bool puertaAbierta = true;
//---------------------
// MOVIMIENTO Y COMPROBACION
//---------------------
bool moverHaciaObjetivo(Vector2& posicionActual, Vector2 objetivo, float velocidad){
    float distanciaPorMover = velocidad * GetFrameTime();

    // Eje X
    if(posicionActual.x < objetivo.x){
        posicionActual.x = posicionActual.x + distanciaPorMover;
        if(posicionActual.x > objetivo.x){
            posicionActual.x = objetivo.x;   // si se paso, lo dejamos justo en la celda
        }
    }else if(posicionActual.x > objetivo.x){
        posicionActual.x = posicionActual.x - distanciaPorMover;
        if(posicionActual.x < objetivo.x){
            posicionActual.x = objetivo.x;
        }
    }

    // Eje Y
    if(posicionActual.y < objetivo.y){
        posicionActual.y = posicionActual.y + distanciaPorMover;
        if(posicionActual.y > objetivo.y){
            posicionActual.y = objetivo.y;
        }
    }else if(posicionActual.y > objetivo.y){
        posicionActual.y = posicionActual.y - distanciaPorMover;
        if(posicionActual.y < objetivo.y){
            posicionActual.y = objetivo.y;
        }
    }

    // Llego si ya esta exactamente en el objetivo
    if(posicionActual.x == objetivo.x && posicionActual.y == objetivo.y){
        return true;
    }
    return false;
}
void agregarPuerta(int numeroMapa, Pos posicion, int mapaDestino, Pos llegada) {
    Puerta puerta;
    puerta.pos = posicion;
    puerta.mapaDestino = mapaDestino;
    puerta.llegada = llegada;

    listaMapas[numeroMapa].puertas.push_back(puerta);
}
//Mapas
void MapasJuego(){
    listaMapas.resize(3); // Cambia el tamaño del vector a 1 mapa
        // MAPA 0: 10 filas x 10 columnas
        listaMapas[0].celdas = {
            {5,1,1,3,1,1,3,1,1,4},
            {5,0,0,0,0,0,0,0,0,4},
            {5,0,1,1,0,0,1,0,0,4},
            {5,0,0,0,0,0,1,0,0,4},
            {5,0,1,0,0,0,0,0,0,2},   // puerta en columna 9, fila 4
            {5,0,1,0,1,1,0,1,0,4},
            {5,0,0,0,0,0,0,1,0,4},
            {5,0,1,1,0,0,0,0,0,4},
            {5,0,0,0,0,0,0,0,0,4},
            {5,1,1,1,1,1,1,1,1,4}
        };
        // MAPA 1: 5 filas x 20 columnas
        // Todas las filas deben tener la misma cantidad de columnas
        listaMapas[1].celdas = {
            {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
            {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
            {2,0,0,0,1,0,0,0,0,0,0,1,0,0,0,0,0,0,0,2},   // puerta en columna 0, fila 2
            {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
            {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1}
        };
        listaMapas[2].celdas = {
            {5,1,1,3,1,1,3,1,1,3,1,1,3,1,1,3,1,1,3,1,1,3,1,1,3,1,1,3,1,1,3,1,1,3,1,1,3,1,1,4},
            {2,0,0,0,1,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,1,4},
            {5,1,1,0,1,1,1,1,1,0,1,1,1,0,1,0,1,0,1,0,1,1,1,0,1,1,1,1,1,1,1,0,1,0,1,1,1,0,1,4},
            {5,0,1,0,0,0,0,0,1,0,1,0,0,0,1,0,1,0,0,0,1,0,0,0,0,0,0,0,0,0,1,0,1,0,0,0,0,0,1,4},
            {5,0,1,1,1,1,1,0,1,0,1,1,1,0,1,0,1,0,1,1,1,0,1,1,1,1,1,1,1,0,1,0,1,0,1,0,1,0,1,4},
            {5,0,0,0,0,0,1,0,1,0,1,0,0,0,0,0,1,0,0,0,0,0,1,0,0,0,1,0,0,0,1,0,1,0,0,0,1,0,1,4},
            {5,0,1,1,1,1,1,0,1,0,1,0,1,1,1,1,1,1,1,1,1,1,1,0,1,0,1,1,1,1,1,0,1,1,1,1,1,0,1,4},
            {5,0,0,0,1,0,0,0,1,0,1,0,1,0,0,0,0,0,0,0,0,0,1,0,1,0,1,0,0,0,1,0,0,0,0,0,1,0,1,4},
            {5,0,1,0,1,0,1,0,1,0,1,0,1,0,1,1,1,1,1,0,1,1,1,0,1,0,1,0,1,0,1,1,1,1,1,0,1,1,1,4},
            {5,0,1,0,1,0,0,0,1,0,1,0,0,0,0,0,0,0,1,0,1,0,0,0,1,0,0,0,1,0,1,0,0,0,1,0,0,0,1,4},
            {5,0,1,0,1,1,1,0,1,0,1,0,1,1,1,0,1,1,1,0,1,0,1,1,1,1,1,0,1,0,1,0,1,0,1,1,1,0,1,4},
            {5,0,1,0,1,0,0,0,1,0,0,0,0,0,1,0,1,0,0,0,1,0,0,0,1,0,0,0,1,0,0,0,1,0,0,0,0,0,1,4},
            {5,1,1,0,1,0,1,1,1,1,1,1,1,0,1,1,1,0,1,0,1,1,1,0,1,0,1,0,1,1,1,1,1,1,1,1,1,0,1,4},
            {5,0,0,0,1,0,1,0,0,0,1,0,0,0,0,0,0,0,1,0,0,0,0,0,1,0,1,0,0,0,0,0,0,0,0,0,1,0,1,4},
            {5,0,1,0,1,0,1,0,1,0,1,1,1,0,1,0,1,0,1,0,1,1,1,1,1,0,1,1,1,1,1,1,1,0,1,1,1,0,1,4},
            {5,0,1,0,1,0,1,0,1,0,0,0,1,0,0,0,0,0,1,0,0,0,0,0,1,0,1,0,0,0,1,0,0,0,1,0,0,0,1,4},
            {5,0,1,0,1,0,1,0,1,1,1,0,1,1,1,1,1,0,1,1,1,1,1,0,1,0,1,0,1,0,1,1,1,1,1,0,1,1,1,4},
            {5,0,1,0,1,0,0,0,1,0,0,0,1,0,0,0,0,0,1,0,0,0,0,0,1,0,1,0,1,0,0,0,0,0,0,0,1,0,1,4},
            {5,0,1,0,1,0,1,1,1,0,1,1,1,1,1,1,1,1,1,0,1,1,1,1,1,0,1,0,1,1,1,1,1,1,1,1,1,0,1,4},
            {5,0,1,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,1,0,1,0,0,0,1,0,1,0,0,0,0,0,0,0,0,0,1,4},
            {5,0,1,1,1,1,1,1,1,0,1,0,1,1,1,1,1,0,1,1,1,0,1,0,1,0,1,0,1,1,1,1,1,0,1,1,1,0,1,4},
            {5,0,1,0,0,0,0,0,0,0,1,0,1,0,0,0,0,0,1,0,1,0,0,0,1,0,1,0,0,0,0,0,1,0,0,0,1,0,1,4},
            {5,0,1,0,1,1,1,0,1,1,1,0,1,1,1,0,1,0,1,0,1,0,1,1,1,0,1,1,1,1,1,0,1,1,1,0,1,0,1,4},
            {5,0,0,0,1,0,0,0,1,0,0,0,0,0,0,0,1,0,0,0,1,0,0,0,1,0,1,0,0,0,1,0,1,0,0,0,1,0,1,4},
            {5,0,1,1,1,0,1,0,1,0,1,1,1,0,1,0,1,1,1,1,1,1,1,0,1,0,1,0,1,0,1,0,1,0,1,1,1,1,1,4},
            {5,0,0,0,0,0,1,0,1,0,1,0,0,0,1,0,1,0,0,0,0,0,0,0,1,0,1,0,1,0,0,0,1,0,0,0,0,0,1,4},
            {5,1,1,1,1,1,1,0,1,0,1,0,1,1,1,0,1,0,1,1,1,1,1,0,1,0,1,0,1,1,1,1,1,1,1,0,1,0,1,4},
            {5,0,0,0,0,0,1,0,1,0,1,0,1,0,1,0,0,0,1,0,0,0,0,0,1,0,1,0,0,0,0,0,0,0,1,0,1,0,1,4},
            {5,0,1,1,1,0,1,0,1,0,1,0,1,0,1,0,1,1,1,0,1,0,1,1,1,0,1,1,1,1,1,1,1,0,1,0,1,0,1,4},
            {5,0,0,0,1,0,0,0,1,0,1,0,0,0,1,0,0,0,0,0,1,0,0,0,1,0,0,0,0,0,0,0,0,0,1,0,1,0,1,4},
            {5,1,1,0,1,1,1,1,1,1,1,0,1,0,1,1,1,0,1,1,1,0,1,0,1,1,1,1,1,1,1,1,1,1,1,0,1,0,1,4},
            {5,0,1,0,1,0,0,0,0,0,0,0,1,0,0,0,1,0,0,0,1,0,1,0,0,0,1,0,0,0,1,0,0,0,1,0,1,0,1,4},
            {5,0,1,0,1,1,1,0,1,1,1,1,1,1,1,0,1,0,1,0,1,1,1,0,1,0,1,0,1,0,1,0,1,1,1,0,1,0,1,4},
            {5,0,0,0,1,0,0,0,1,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,1,0,1,0,1,0,1,0,0,0,0,0,1,0,1,4},
            {5,0,1,1,1,0,1,1,1,0,1,0,1,0,1,1,1,1,1,1,1,0,1,1,1,0,1,0,1,0,1,1,1,1,1,1,1,0,1,4},
            {5,0,0,0,1,0,1,0,1,0,1,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,1,0,1,0,0,0,0,0,0,0,1,4},
            {5,1,1,0,1,0,1,0,1,0,1,0,1,0,1,1,1,0,1,1,1,0,1,1,1,1,1,0,1,0,1,0,1,1,1,1,1,0,1,4},
            {5,0,0,0,0,0,1,0,0,0,1,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,1,0,0,0,0,0,0,2},
            {5,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,4},
            {5,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,4}
        };

        Pos puertaMapa0 = {9, 4};//Puerta
        Pos llegadaEnMapa1 = {1, 2};//Llegada
        agregarPuerta(0, puertaMapa0, 1, llegadaEnMapa1);

        Pos puertaMapa1 = {0, 2};//Puerta
        Pos llegadaEnMapa0 = {8, 4};//Llegada
        agregarPuerta(1, puertaMapa1, 0, llegadaEnMapa0);
        Pos puertaMapa1_1 = {19, 2};//Puerta
        Pos llegadaEnMapa2 = {1, 1};//Llegada
        agregarPuerta(1, puertaMapa1_1, 2, llegadaEnMapa2);

        Pos puertaMapa2 = {0, 1};//Puerta
        Pos llegadaEnMapa1_1 = {18, 2};//Llegada
        agregarPuerta(2, puertaMapa2, 1, llegadaEnMapa1_1);
}
// Dice si se puede pisar una celda
bool esTransitable(const Mapa& mapa, Pos posicion, bool puertaAbierta){
    Tamano tamano = obtenerTamano(mapa);

    // Fuera de la matriz no se puede pisar
    if(posicion.x < 0){
        return false;
    }
    if(posicion.y < 0){
        return false;
    }
    if(posicion.x >= tamano.columnas){
        return false;
    }
    if(posicion.y >= tamano.filas){
        return false;
    }

    // Primero fila (y), luego columna (x)
    int valorCelda = mapa.celdas[posicion.y][posicion.x];

    if(valorCelda == 1 || valorCelda == 3 || 
        valorCelda == 4 || valorCelda == 5){
        return false;
    }
    if(valorCelda == 2 && puertaAbierta == false){   // 2 = puerta cerrada
        return false;
    }
    return true;
}
// Si el jugador esta sobre una puerta, cambia de mapa
void revisarPuerta(){
    Mapa& mapaDondeEstoy = listaMapas[mapaActual];

    for(int indicePuerta = 0; indicePuerta < (int)mapaDondeEstoy.puertas.size(); indicePuerta = indicePuerta + 1){
        Puerta puertaRevisada = mapaDondeEstoy.puertas[indicePuerta];

        if(mismaPosicion(jugadorPos, puertaRevisada.pos) == true){
            mapaActual = puertaRevisada.mapaDestino;
            jugadorPos = puertaRevisada.llegada;

            // Colocamos tambien al jugador dibujado en la celda de llegada
            jugadorPixeles = celdaAPixeles(jugadorPos);
            jugadorMoviendose = false;
            return;
        }
    }
}
void moverJugador() {
    Mapa& mapaDondeEstoy = listaMapas[mapaActual];

    //si no camina, verificar si hay tecla sostenida
    if(jugadorMoviendose == false){
        Pos posicionNueva = jugadorPos;
        bool MovAnimacion = false;

        bool MovArriba = IsKeyDown(KEY_W);
        bool MovAbajo = IsKeyDown(KEY_S);
        bool MovIzquierda = IsKeyDown(KEY_A);
        bool MovDerecha = IsKeyDown(KEY_D);

        //Si hay control conectado
         if(IsGamepadAvailable(0)){
        float palancaX = GetGamepadAxisMovement(0, GAMEPAD_AXIS_LEFT_X);
        float palancaY = GetGamepadAxisMovement(0, GAMEPAD_AXIS_LEFT_Y);

        // 0.5 = debe empujar la palanca la mitad para que cuente
        if(IsGamepadButtonDown(0, GAMEPAD_BUTTON_LEFT_FACE_UP) || palancaY < -0.5f){
            MovArriba = true;
        }
        if(IsGamepadButtonDown(0, GAMEPAD_BUTTON_LEFT_FACE_DOWN) || palancaY > 0.5f){
            MovAbajo = true;
        }
        if(IsGamepadButtonDown(0, GAMEPAD_BUTTON_LEFT_FACE_LEFT) || palancaX < -0.5f){
            MovIzquierda = true;
        }
        if(IsGamepadButtonDown(0, GAMEPAD_BUTTON_LEFT_FACE_RIGHT) || palancaX > 0.5f){
            MovDerecha = true;
        }
    }

        if(MovArriba){
            posicionNueva.y = posicionNueva.y - 1;
            direccionJugador = ARRIBA;
            MovAnimacion = true;
        }else if(MovAbajo){
            posicionNueva.y = posicionNueva.y + 1;
            direccionJugador = ABAJO;
            MovAnimacion = true;
        }else if(MovIzquierda){
            posicionNueva.x = posicionNueva.x - 1;
            direccionJugador = IZQUIERDA;
            MovAnimacion = true;
        }else if(MovDerecha){
            posicionNueva.x = posicionNueva.x + 1;
            direccionJugador = DERECHA;
            MovAnimacion = true;
        }



        if(MovAnimacion == true){
            if(esTransitable(mapaDondeEstoy, posicionNueva, puertaAbierta) == true){
                jugadorPos = posicionNueva;     // celda a la que va
                jugadorMoviendose = true;       // empieza a caminar hacia ella
            }
        }
    }
    //avanza un poco hacia la celda objetivo
    if(jugadorMoviendose == true){
        Vector2 objetivo = celdaAPixeles(jugadorPos);

        //shift corre
        float velocidadActual = velocidadJugador;
        if(IsKeyDown(KEY_LEFT_SHIFT)){
            velocidadActual = velocidadJugadorCorriendo;
        }

        bool llego = moverHaciaObjetivo(jugadorPixeles, objetivo, velocidadActual);

        //verifica si es puerta
        if(llego == true){
            jugadorMoviendose = false;
            revisarPuerta();
        }

        tiempoFrame += GetFrameTime();
        if(tiempoFrame >= 0.12f){
            tiempoFrame = 0.0f;
            frameJugador++;
            if(frameJugador > 4){
                frameJugador = 0;
            }
        }
    }
}
//Se usa centrar el mapa y el jugador en la pantalla
void dibujarMapa() {
    Mapa& mapaDondeEstoy = listaMapas[mapaActual];
    Tamano tamano = obtenerTamano(mapaDondeEstoy);

    for(int fila = 0; fila < tamano.filas; fila++){
        for(int columna = 0; columna < tamano.columnas; columna++){
            int valorCelda = mapaDondeEstoy.celdas[fila][columna];

            Texture2D textura = texturaPiso;
            if(valorCelda == 1){            // 1 = pared
                textura = texturaPared;
            }else if(valorCelda == 3){
                textura = texturaPared2;
            }else if(valorCelda == 2){            // 2 = puerta
                textura = texturaPuerta;
            }else if(valorCelda == 4){
                textura = texturaz;
            }else if(valorCelda == 5){
                textura = texturad;
            }

            Rectangle origen = {0, 0, (float)textura.width, (float)textura.height};
            Rectangle destino = {
                (float)(columna * tamanoCelda),
                (float)(fila * tamanoCelda),
                (float)tamanoCelda,
                (float)tamanoCelda
            };
            Vector2 pivote = {0, 0};

            DrawTexturePro(textura, origen, destino, pivote, 0.0f, WHITE);
        }
    }
}
void dibujarJugador() {
    Vector2 posicionDibujo = jugadorPixeles;
    
    Texture2D textura = DOWN6;
    bool voltear = false;

    if(direccionJugador == ABAJO){
        textura = DOWN6;
        if(jugadorMoviendose == true){
            if(frameJugador == 0) textura = DOWN1;
            if(frameJugador == 1) textura = DOWN2;
            if(frameJugador == 2) textura = DOWN3;
            if(frameJugador == 3) textura = DOWN4;
            if(frameJugador == 4) textura = DOWN5;
        }
    }
    if(direccionJugador == ARRIBA){
        textura = UP6;
        if(jugadorMoviendose == true){
            if(frameJugador == 0) textura = UP1;
            if(frameJugador == 1) textura = UP2;
            if(frameJugador == 2) textura = UP3;
            if(frameJugador == 3) textura = UP4;
            if(frameJugador == 4) textura = UP5;
        }
    }

    if(direccionJugador == DERECHA || direccionJugador == IZQUIERDA){
        textura = LF6;
        if(jugadorMoviendose == true){
            if(frameJugador == 0) textura = LF1;
            if(frameJugador == 1) textura = LF2;
            if(frameJugador == 2) textura = LF3;
            if(frameJugador == 3) textura = LF4;
            if(frameJugador == 4) textura = LF5;
        }
        if(direccionJugador == IZQUIERDA){
            voltear = true;
        }
    }

     // Dibujo con posible volteo
    float ancho = (float)textura.width;
    float alto  = (float)textura.height;

    Rectangle origen = {0, 0, ancho, alto};
    if(voltear == true){
        origen.width = -ancho;   // ancho negativo = imagen en espejo
    }

    Rectangle destino = {
        posicionDibujo.x,
        posicionDibujo.y,
        ancho * 2.5f,
        alto * 2.5f
    };

    /* rawTextureEx(
        textura, //textura jugador
        posicionDibujo, //posicion
        0.0f, //rotacion
        2.0f, //escala
        WHITE
    ); */
    //          textura, origen, destino, pivote, rotacion, color
    DrawTexturePro(textura, origen, destino, {0, 0}, 0.0f, WHITE);
}
//camara sigue al jugador
void dibujarEscena() {
    ClearBackground(BLACK);

    // La camara mira al centro del jugador
    camara.target.x = jugadorPixeles.x + tamanoCelda / 2.0f;
    camara.target.y = jugadorPixeles.y + tamanoCelda / 2.0f;

    // Ese punto aparece en el centro de la pantalla
    camara.offset.x = GetScreenWidth() / 2.0f;
    camara.offset.y = GetScreenHeight() / 2.0f;

    BeginMode2D(camara);
        dibujarMapa();
        dibujarJugador();
    EndMode2D();
}
void mapa() {
    ClearBackground(BLACK);

    moverJugador();
    dibujarEscena();
    // DEPURACION (borrar despues)
    for(int i = 0; i < 4; i++){
        if(IsGamepadAvailable(i)){
            DrawText(TextFormat("Control %d: %s", i, GetGamepadName(i)), 10, 10 + 20 * i, 20, RED);
        }else{
            DrawText(TextFormat("Control %d: no detectado", i), 10, 10 + 20 * i, 20, RED);
        }
    }
    float ejeX = GetGamepadAxisMovement(0, GAMEPAD_AXIS_LEFT_X);
    float ejeY = GetGamepadAxisMovement(0, GAMEPAD_AXIS_LEFT_Y);
    DrawText(TextFormat("Palanca X: %.2f  Y: %.2f", ejeX, ejeY), 10, 110, 20, RED);
}


void ReproducirIntro(){
    plm_t *plm = plm_create_with_filename("assets/Media/V1.mpg");
    if (!plm) return;                                   // Si no existe, sigue el juego

    int w = plm_get_width(plm), h = plm_get_height(plm);
    unsigned char *px = (unsigned char *)calloc(w * h * 3, 1);
    Texture2D tex = LoadTextureFromImage(Image{ px, w, h, 1, PIXELFORMAT_UNCOMPRESSED_R8G8B8 });

    plm_set_audio_enabled(plm, false);
    SetTargetFPS((int)plm_get_framerate(plm));          // Un cuadro del juego = un cuadro del video

    while (!WindowShouldClose() && !plm_has_ended(plm) && !IsKeyPressed(KEY_ENTER))
    {
        plm_frame_t *f = plm_decode_video(plm);
        if (f) { plm_frame_to_rgb(f, px, w * 3); UpdateTexture(tex, px); }

        BeginDrawing();
        DrawTexturePro(tex, Rectangle{ 0, 0, (float)w, (float)h },
                       Rectangle{ 0, 0, (float)GetScreenWidth(), (float)GetScreenHeight() },
                       Vector2{ 0, 0 }, 0, WHITE);
        EndDrawing();
    }

    UnloadTexture(tex);
    plm_destroy(plm);
    free(px);
    SetTargetFPS(60);
}

int main(){
    int ancho = GetMonitorWidth(0);
    int alto = GetMonitorHeight(0);
    
    InitWindow(ancho, alto, "MANSION DE LOS ENIGMAS");
    CargarTexturas();
    SetTargetFPS(60);
    SetExitKey(KEY_NULL);

    Pantalla PantallaActual = JUEGO;

    MapasJuego();
    jugadorPixeles = celdaAPixeles(jugadorPos);

    //CAMARA
    camara.zoom = 1.0f;       // NUEVO: 1 = tamano normal, 2 = el doble
    camara.rotation = 0.0f;   // NUEVO: sin rotar

    //Audio
    InitAudioDevice();
    Music musica = LoadMusicStream("assets/sounds/M1.mp3");
    musica.looping = true;    // Que se repita
    SetMusicVolume(musica, 0.5f);   // Volumen de 0.0 a 1.0
    PlayMusicStream(musica);

    //video
    ReproducirIntro();

    while(!WindowShouldClose()){
        UpdateMusicStream(musica);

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
                if(IsKeyPressed(KEY_ESCAPE) || IsGamepadButtonPressed(0, GAMEPAD_BUTTON_MIDDLE_LEFT)){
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
    UnloadMusicStream(musica);   // Liberar memoria
    CloseAudioDevice();
    CloseWindow();
    return 0;
}