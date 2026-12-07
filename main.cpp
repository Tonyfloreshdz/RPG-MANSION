#include <iostream>
#include <raylib.h>
#include <vector>
#include <string>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <ctime>

using namespace std;

#define ACTIVAR_ZONA_EXTRA 1

const int tamanoCelda = 80;

// Camara (inicializada completa para evitar warnings)
Camera2D camara = { {0.0f, 0.0f}, {0.0f, 0.0f}, 0.0f, 1.0f };
Vector2 camaraActual = { 0.0f, 0.0f };
bool camaraInicializada = false;

// Estados generales
int progreso = 0;
bool pausado = false;

// Texturas
int frameJugador = 5;
float tiempoFrame = 0.0f;
Texture2D texturaJugador, imgPlay;
Texture2D texturaPared, texturaPared2, texturaz, texturad, texturaPiso, texturaPuerta;
Texture2D DOWN1, DOWN2, DOWN3, DOWN4, DOWN5, DOWN6;
Texture2D LF1, LF2, LF3, LF4, LF5, LF6;
Texture2D UP1, UP2, UP3, UP4, UP5, UP6;

enum Pantalla { CARGA, MENU, JUEGO, SALIR, PAUSA, GAMEOVER };
enum Direccion { NINGUNA, ARRIBA, ABAJO, IZQUIERDA, DERECHA };

Direccion direccionJugador = ABAJO;
Direccion direccionSiguiente = NINGUNA;

struct Tamano { int filas; int columnas; };
struct Pos { int x, y; };
struct Puerta { Pos pos; int mapaDestino; Pos llegada; };

struct Enigma {
    bool existe = false;
    bool resuelto = false;
    Pos pos = {0, 0};
    string pregunta;
    string opciones[3];
    int respuestaCorrecta = 0;
};

#if ACTIVAR_ZONA_EXTRA
enum TipoMinijuego {
    MINIJUEGO_NINGUNO = 0,
    MINIJUEGO_GANZUA = 1,
    MINIJUEGO_MEMORIA = 2
};

struct DesafioSala {
    TipoMinijuego tipo = MINIJUEGO_NINGUNO;
    Pos pos = {0, 0};
    int dificultad = 1; // 1 = Facil, 2 = Medio, 3 = Dificil
    bool completado = false;
};
#endif

struct Mapa {
    vector<vector<int>> celdas; // 0=piso, 1=pared, 2=puerta, 3=pared2, 4=der, 5=izq, 6=enigma, 7=ganzua, 8=memoria
    vector<Puerta> puertas;
    bool puertaAbierta = true;
    Enigma enigma;
#if ACTIVAR_ZONA_EXTRA
    DesafioSala desafio;
#endif
};

vector<Mapa> listaMapas;
int mapaActual = 0;
Pos jugadorPos = {1, 1};
Vector2 jugadorPixeles = {80, 80};
bool jugadorMoviendose = false;

bool mostrandoEnigma = false;
string mensajeFeedback = "";
float tiempoFeedback = 0.0f;
Color colorFeedback = GREEN;

void mostrarAviso(const string& msg, Color col = GREEN) {
    mensajeFeedback = msg;
    colorFeedback = col;
    tiempoFeedback = 2.8f;
}

// =========================================================================
// VARIABLES DE TU ZONA SECRETA (MINIJUEGOS + MODDER CON INVENTARIO CREATIVO)
// =========================================================================
#if ACTIVAR_ZONA_EXTRA
bool modoModder = false;
bool noclipActivo = false;
int slotSeleccionado = 1; // 0..8 en la barra creativa (hotbar)
Pos celdaHover = {0, 0};

// Estado activo de minijuegos
bool jugandoMinijuego = false;

// Variables Ganzua (Timing)
float cursorGanzua = 0.0f;
int dirGanzua = 1;
int aciertosGanzua = 0;

// Variables Memoria (Simon Dice)
vector<int> secuenciaMemoria;
int pasoMostrarMemoria = 0;
float timerMemoria = 0.0f;
bool mostrandoSecuencia = true;
int indiceInputMemoria = 0;
int botonIluminado = -1;
#endif

//-----------------------
//   MENUS Y TEXTURAS
//-----------------------
void pantallaCarga(int prog) {
    ClearBackground(BLACK);
    const char *texto = "CARGANDO...";
    int x = (GetScreenWidth() - MeasureText(texto, 40)) / 2;
    DrawText(texto, x, 150, 40, WHITE);

    int anchoBarra = 500;
    int xBarra = (GetScreenWidth() - anchoBarra) / 2;
    DrawRectangle(xBarra, 250, anchoBarra, 30, DARKGRAY);
    DrawRectangle(xBarra, 250, prog * 5, 30, GREEN);
}

Pantalla pantallaMenu() {
    ClearBackground(DARKBLUE);
    const char *texto = "MENU PRINCIPAL";
    int x = (GetScreenWidth() - MeasureText(texto, 40)) / 2;
    DrawText(texto, x, 150, 40, WHITE);

    Rectangle botonPLAY = {300, 200, 200, 50};
    Rectangle botonSALIR = {300, 300, 200, 50};
    DrawRectangleRec(botonPLAY, BLUE);
    DrawTexturePro(imgPlay, {0, 0, (float)imgPlay.width, (float)imgPlay.height}, botonPLAY, {0, 0}, 0.0f, WHITE);

    if (CheckCollisionPointRec(GetMousePosition(), botonPLAY) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) return JUEGO;
    DrawRectangleRec(botonSALIR, RED);
    if (CheckCollisionPointRec(GetMousePosition(), botonSALIR) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) return SALIR;
    return MENU;
}

void CargarTexturas() {
    imgPlay = LoadTexture("assets/images/Menu/play.png");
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

void DescargarTexturas() {
    UnloadTexture(imgPlay); UnloadTexture(texturaJugador);
    UnloadTexture(texturaPared); UnloadTexture(texturaPared2);
    UnloadTexture(texturaPiso); UnloadTexture(texturaPuerta);
    UnloadTexture(texturaz); UnloadTexture(texturad);
    UnloadTexture(DOWN1); UnloadTexture(DOWN2); UnloadTexture(DOWN3);
    UnloadTexture(DOWN4); UnloadTexture(DOWN5); UnloadTexture(DOWN6);
    UnloadTexture(LF1); UnloadTexture(LF2); UnloadTexture(LF3);
    UnloadTexture(LF4); UnloadTexture(LF5); UnloadTexture(LF6);
    UnloadTexture(UP1); UnloadTexture(UP2); UnloadTexture(UP3);
    UnloadTexture(UP4); UnloadTexture(UP5); UnloadTexture(UP6);
}

//-----------------------
//   MAPAS Y UTILIDADES
//-----------------------
const float velocidadJugador = 220.0f;
const float velocidadJugadorCorriendo = 420.0f;

bool mismaPosicion(Pos a, Pos b) { return (a.x == b.x && a.y == b.y); }
Tamano obtenerTamano(const Mapa& m) { return { (int)m.celdas.size(), (int)m.celdas[0].size() }; }
Vector2 celdaAPixeles(Pos c) { return { (float)(c.x * tamanoCelda), (float)(c.y * tamanoCelda) }; }

void agregarPuerta(int numMapa, Pos pos, int destino, Pos llegada) {
    listaMapas[numMapa].puertas.push_back({ pos, destino, llegada });
}

void MapasJuego() {
#if ACTIVAR_ZONA_EXTRA
    listaMapas.resize(6); // 0,1,2 del equipo + 3,4,5 de tu zona de desafios
#else
    listaMapas.resize(3); // Solo los 3 mapas del equipo
#endif

    // === MAPAS DEL EQUIPO (0, 1 y 2) ===
    listaMapas[0].celdas = {
        {5,1,1,3,1,1,3,1,1,4},
        {5,0,0,0,0,0,0,0,0,4},
        {5,0,1,1,0,0,1,0,0,4},
        {5,0,0,0,6,0,1,0,0,4},
        {5,0,1,0,0,0,0,0,0,2},
        {5,0,1,0,1,1,0,1,0,4},
        {5,0,0,0,0,0,0,1,0,4},
        {5,0,1,1,0,0,0,0,0,4},
        {5,0,0,0,0,0,0,0,0,4},
        {5,1,1,1,1,1,1,1,1,4}
    };
    listaMapas[0].puertaAbierta = false;
    listaMapas[0].enigma = {
        true, false, {4, 3},
        "Tengo agujas pero no coso, tengo numeros pero no cuento. ¿Que soy?",
        {"1) Un reloj", "2) Un cactus", "3) Una brujula"}, 0
    };

    listaMapas[1].celdas = {
        {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
        {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
        {2,0,0,0,1,0,0,0,0,6,0,1,0,0,0,0,0,0,0,2},
        {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
        {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1}
    };
    listaMapas[1].puertaAbierta = false;
    listaMapas[1].enigma = {
        true, false, {9, 2},
        "Cuanto mas quitas, mas grande me vuelvo. ¿Que soy?",
        {"1) Una deuda", "2) Un agujero", "3) El silencio"}, 1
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

    agregarPuerta(0, {9, 4}, 1, {1, 2});
    agregarPuerta(1, {0, 2}, 0, {8, 4});
    agregarPuerta(1, {19, 2}, 2, {1, 1});
    agregarPuerta(2, {0, 1}, 1, {18, 2});

#if ACTIVAR_ZONA_EXTRA
    // === TU ZONA SECRETA: 3 SALAS DE DESAFIOS PROGRESIVOS (SALAS 3, 4 Y 5) ===

    // SALA 3 (Nivel 1: Ganzua Facil)
    listaMapas[3].celdas = {
        {5,1,1,3,1,1,3,1,1,3,1,1,4},
        {5,0,0,0,0,0,0,0,0,0,0,0,4},
        {5,0,1,1,0,0,0,0,1,1,0,0,4},
        {5,0,0,0,0,7,0,0,0,0,0,2,4}, // '7' en (5,3) = Ganzua Nv.1
        {5,0,1,1,0,0,0,0,1,1,0,0,4},
        {5,0,0,0,0,0,0,0,0,0,0,0,4},
        {5,1,1,1,1,1,1,1,1,1,1,1,4}
    };
    listaMapas[3].puertaAbierta = false;
    listaMapas[3].desafio = { MINIJUEGO_GANZUA, {5, 3}, 1, false };

    // SALA 4 (Nivel 2: Memoria de Secuencia)
    listaMapas[4].celdas = {
        {5,1,1,3,1,1,3,1,1,3,1,1,3,1,4},
        {5,0,0,0,1,0,0,0,0,1,0,0,0,0,4},
        {5,0,0,0,0,0,1,1,0,0,0,0,0,0,4},
        {2,0,0,0,0,0,8,0,0,0,0,0,0,2,4}, // '8' en (6,3) = Memoria Nv.2
        {5,0,0,0,0,0,1,1,0,0,0,0,0,0,4},
        {5,0,0,0,1,0,0,0,0,1,0,0,0,0,4},
        {5,1,1,1,1,1,1,1,1,1,1,1,1,1,4}
    };
    listaMapas[4].puertaAbierta = false;
    listaMapas[4].desafio = { MINIJUEGO_MEMORIA, {6, 3}, 2, false };

    // SALA 5 (Nivel 3: Ganzua Dificil / Maestra)
    listaMapas[5].celdas = {
        {5,1,1,3,1,1,3,1,1,3,1,1,3,1,3,1,4},
        {5,0,0,0,0,1,0,0,0,0,1,0,0,0,0,0,4},
        {5,0,1,1,0,1,0,1,1,0,1,0,1,1,0,0,4},
        {2,0,0,0,0,0,0,7,0,0,0,0,0,0,0,2,4}, // '7' en (7,3) = Ganzua Nv.3
        {5,0,1,1,0,1,0,1,1,0,1,0,1,1,0,0,4},
        {5,0,0,0,0,1,0,0,0,0,1,0,0,0,0,0,4},
        {5,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,4}
    };
    listaMapas[5].puertaAbierta = false;
    listaMapas[5].desafio = { MINIJUEGO_GANZUA, {7, 3}, 3, false };

    // Conexion entre tus 3 salas
    agregarPuerta(3, {11, 3}, 4, {1, 3});
    agregarPuerta(4, {0, 3},  3, {10, 3});
    agregarPuerta(4, {13, 3}, 5, {1, 3});
    agregarPuerta(5, {0, 3},  4, {12, 3});
    agregarPuerta(5, {15, 3}, 0, {1, 1}); // Al ganar la sala final regresa al inicio
#endif
}

//-----------------------
//   MOVIMIENTO
//-----------------------
bool moverHaciaObjetivo(Vector2& posActual, Vector2 objetivo, float vel) {
    float dist = vel * GetFrameTime();
    if (posActual.x < objetivo.x) { posActual.x += dist; if (posActual.x > objetivo.x) posActual.x = objetivo.x; }
    else if (posActual.x > objetivo.x) { posActual.x -= dist; if (posActual.x < objetivo.x) posActual.x = objetivo.x; }
    if (posActual.y < objetivo.y) { posActual.y += dist; if (posActual.y > objetivo.y) posActual.y = objetivo.y; }
    else if (posActual.y > objetivo.y) { posActual.y -= dist; if (posActual.y < objetivo.y) posActual.y = objetivo.y; }
    return (posActual.x == objetivo.x && posActual.y == objetivo.y);
}

bool esTransitable(const Mapa& m, Pos p, bool puertaAbierta) {
    Tamano t = obtenerTamano(m);
    if (p.x < 0 || p.y < 0 || p.x >= t.columnas || p.y >= t.filas) return false;

#if ACTIVAR_ZONA_EXTRA
    if (modoModder && noclipActivo) return true;
#endif

    int c = m.celdas[p.y][p.x];
    if (c == 1 || c == 3 || c == 4 || c == 5) return false;
    if (c == 2 && !puertaAbierta) return false;
    return true;
}

void revisarPuerta() {
    Mapa& m = listaMapas[mapaActual];
    for (int i = 0; i < (int)m.puertas.size(); i++) {
        if (mismaPosicion(jugadorPos, m.puertas[i].pos)) {
            mapaActual = m.puertas[i].mapaDestino;
            jugadorPos = m.puertas[i].llegada;
            jugadorPixeles = celdaAPixeles(jugadorPos);
            jugadorMoviendose = false;
            direccionSiguiente = NINGUNA;
            camaraInicializada = false;
            return;
        }
    }
}

void leerInputContinuo() {
    if (IsKeyDown(KEY_W)) direccionSiguiente = ARRIBA;
    else if (IsKeyDown(KEY_S)) direccionSiguiente = ABAJO;
    else if (IsKeyDown(KEY_A)) direccionSiguiente = IZQUIERDA;
    else if (IsKeyDown(KEY_D)) direccionSiguiente = DERECHA;
    else if (!jugadorMoviendose) direccionSiguiente = NINGUNA;
}

void moverJugador() {
    Mapa& m = listaMapas[mapaActual];
    leerInputContinuo();

    if (!jugadorMoviendose && direccionSiguiente != NINGUNA) {
        Pos nueva = jugadorPos;
        direccionJugador = direccionSiguiente;
        if (direccionJugador == ARRIBA) nueva.y--;
        else if (direccionJugador == ABAJO) nueva.y++;
        else if (direccionJugador == IZQUIERDA) nueva.x--;
        else if (direccionJugador == DERECHA) nueva.x++;

        if (esTransitable(m, nueva, m.puertaAbierta)) {
            jugadorPos = nueva;
            jugadorMoviendose = true;
        }
        if (!IsKeyDown(KEY_W) && !IsKeyDown(KEY_S) && !IsKeyDown(KEY_A) && !IsKeyDown(KEY_D)) {
            direccionSiguiente = NINGUNA;
        }
    }

    if (jugadorMoviendose) {
        Vector2 obj = celdaAPixeles(jugadorPos);
        bool corriendo = IsKeyDown(KEY_LEFT_SHIFT);
        float vel = corriendo ? velocidadJugadorCorriendo : velocidadJugador;
        bool llego = moverHaciaObjetivo(jugadorPixeles, obj, vel);

        tiempoFrame += GetFrameTime();
        if (tiempoFrame >= (corriendo ? 0.07f : 0.11f)) {
            tiempoFrame = 0.0f;
            frameJugador = (frameJugador + 1) % 6;
        }

        if (llego) {
            jugadorMoviendose = false;
            revisarPuerta();
            if (IsKeyDown(KEY_W) || IsKeyDown(KEY_S) || IsKeyDown(KEY_A) || IsKeyDown(KEY_D)) {
                moverJugador();
            }
        }
    } else {
        frameJugador = 5;
        tiempoFrame = 0.0f;
    }
}

//-----------------------
//   SISTEMA DE ENIGMAS (EQUIPO)
//-----------------------
bool jugadorCercaDeEnigma() {
    Enigma& e = listaMapas[mapaActual].enigma;
    if (!e.existe || e.resuelto) return false;
    return (abs(jugadorPos.x - e.pos.x) + abs(jugadorPos.y - e.pos.y)) <= 1;
}

void manejarEnigma() {
    Enigma& e = listaMapas[mapaActual].enigma;
    if (!mostrandoEnigma && jugadorCercaDeEnigma() && IsKeyPressed(KEY_E)) {
        mostrandoEnigma = true;
    }
    if (mostrandoEnigma) {
        int eleccion = -1;
        if (IsKeyPressed(KEY_ONE) || IsKeyPressed(KEY_KP_1)) eleccion = 0;
        if (IsKeyPressed(KEY_TWO) || IsKeyPressed(KEY_KP_2)) eleccion = 1;
        if (IsKeyPressed(KEY_THREE) || IsKeyPressed(KEY_KP_3)) eleccion = 2;
        if (IsKeyPressed(KEY_Q)) mostrandoEnigma = false;

        if (eleccion != -1) {
            if (eleccion == e.respuestaCorrecta) {
                e.resuelto = true;
                listaMapas[mapaActual].puertaAbierta = true;
                mostrandoEnigma = false;
                mostrarAviso("¡Enigma resuelto! La puerta se ha abierto.", GREEN);
            } else {
                mostrarAviso("Respuesta incorrecta. Intenta de nuevo.", RED);
            }
        }
    }
}

void dibujarUIEnigma() {
    if (!mostrandoEnigma && jugadorCercaDeEnigma()) {
        DrawRectangle(GetScreenWidth() / 2 - 180, GetScreenHeight() - 130, 360, 40, Fade(BLACK, 0.8f));
        DrawText("Presiona [E] para examinar el enigma", GetScreenWidth() / 2 - 165, GetScreenHeight() - 120, 18, YELLOW);
    }

    if (mostrandoEnigma) {
        Enigma& e = listaMapas[mapaActual].enigma;
        int w = 760, h = 300;
        int x = (GetScreenWidth() - w) / 2;
        int y = (GetScreenHeight() - h) / 2;
        DrawRectangle(x, y, w, h, Fade(DARKBLUE, 0.95f));
        DrawRectangleLinesEx({(float)x, (float)y, (float)w, (float)h}, 3, GOLD);
        DrawText("ENIGMA DE LA SALA", x + 20, y + 20, 24, GOLD);
        DrawText(e.pregunta.c_str(), x + 20, y + 65, 20, WHITE);
        for (int i = 0; i < 3; i++) DrawText(e.opciones[i].c_str(), x + 40, y + 125 + (i * 35), 22, LIGHTGRAY);
        DrawText("Presiona [1], [2] o [3] para responder  |  [Q] para salir", x + 20, y + 255, 16, GRAY);
    }
}

// =========================================================================
// LOGICA DE TU ZONA SECRETA: MINIJUEGOS PROGRESIVOS Y MODDER CREATIVO
// =========================================================================
#if ACTIVAR_ZONA_EXTRA

bool jugadorCercaDeDesafio() {
    DesafioSala& d = listaMapas[mapaActual].desafio;
    if (d.tipo == MINIJUEGO_NINGUNO || d.completado) return false;
    return (abs(jugadorPos.x - d.pos.x) + abs(jugadorPos.y - d.pos.y)) <= 1;
}

void iniciarMinijuego(DesafioSala& d) {
    jugandoMinijuego = true;
    if (d.tipo == MINIJUEGO_GANZUA) {
        cursorGanzua = 0.0f;
        dirGanzua = 1;
        aciertosGanzua = 0;
    } else if (d.tipo == MINIJUEGO_MEMORIA) {
        secuenciaMemoria.clear();
        int longitud = 2 + d.dificultad; // Nv.1=3, Nv.2=4, Nv.3=5
        for (int i = 0; i < longitud; i++) {
            secuenciaMemoria.push_back(GetRandomValue(0, 3));
        }
        pasoMostrarMemoria = 0;
        timerMemoria = 0.6f;
        mostrandoSecuencia = true;
        indiceInputMemoria = 0;
        botonIluminado = -1;
    }
}

void manejarMinijuego() {
    DesafioSala& d = listaMapas[mapaActual].desafio;

    // Atajo secreto F2 para entrar directo a tu zona de salas progresivas
    if (IsKeyPressed(KEY_F2)) {
        mapaActual = 3;
        jugadorPos = {1, 3};
        jugadorPixeles = celdaAPixeles(jugadorPos);
        jugadorMoviendose = false;
        camaraInicializada = false;
        mostrarAviso("Teletransportado a tu Zona de Desafios (Sala 3)", GOLD);
    }

    if (!jugandoMinijuego && jugadorCercaDeDesafio() && IsKeyPressed(KEY_E)) {
        iniciarMinijuego(d);
        return;
    }

    if (!jugandoMinijuego) return;

    if (IsKeyPressed(KEY_Q)) {
        jugandoMinijuego = false;
        return;
    }

    // --- MINIJUEGO 1: GANZUA DE SINCRONIZACION ---
    if (d.tipo == MINIJUEGO_GANZUA) {
        float velocidad = 360.0f + (d.dificultad * 150.0f);
        float anchoBarra = 500.0f;
        cursorGanzua += dirGanzua * velocidad * GetFrameTime();
        if (cursorGanzua >= anchoBarra) { cursorGanzua = anchoBarra; dirGanzua = -1; }
        if (cursorGanzua <= 0.0f) { cursorGanzua = 0.0f; dirGanzua = 1; }

        float anchoZona = 140.0f - (d.dificultad * 28.0f);
        float inicioZona = (anchoBarra - anchoZona) / 2.0f;
        int metaAciertos = 1 + d.dificultad; // Nv.1=2, Nv.2=3, Nv.3=4

        if (IsKeyPressed(KEY_SPACE)) {
            if (cursorGanzua >= inicioZona && cursorGanzua <= inicioZona + anchoZona) {
                aciertosGanzua++;
                if (aciertosGanzua >= metaAciertos) {
                    d.completado = true;
                    listaMapas[mapaActual].puertaAbierta = true;
                    jugandoMinijuego = false;
                    mostrarAviso("¡Cerradura abierta! Siguiente sala desbloqueada.", LIME);
                }
            } else {
                aciertosGanzua = 0; // Fallo reinicia la racha
                mostrarAviso("¡Fallaste el ritmo! Intenta de nuevo.", RED);
            }
        }
    }

    // --- MINIJUEGO 2: MEMORIA DE SECUENCIA (SIMON DICE) ---
    if (d.tipo == MINIJUEGO_MEMORIA) {
        float intervalo = 0.55f - (d.dificultad * 0.07f);
        if (intervalo < 0.22f) intervalo = 0.22f;

        if (mostrandoSecuencia) {
            timerMemoria -= GetFrameTime();
            if (timerMemoria <= 0.0f) {
                if (botonIluminado != -1) {
                    botonIluminado = -1;
                    timerMemoria = 0.2f;
                } else {
                    if (pasoMostrarMemoria < (int)secuenciaMemoria.size()) {
                        botonIluminado = secuenciaMemoria[pasoMostrarMemoria];
                        pasoMostrarMemoria++;
                        timerMemoria = intervalo;
                    } else {
                        mostrandoSecuencia = false;
                        botonIluminado = -1;
                    }
                }
            }
        } else {
            int tecla = -1;
            if (IsKeyPressed(KEY_ONE) || IsKeyPressed(KEY_KP_1)) tecla = 0;
            if (IsKeyPressed(KEY_TWO) || IsKeyPressed(KEY_KP_2)) tecla = 1;
            if (IsKeyPressed(KEY_THREE) || IsKeyPressed(KEY_KP_3)) tecla = 2;
            if (IsKeyPressed(KEY_FOUR) || IsKeyPressed(KEY_KP_4)) tecla = 3;

            if (tecla != -1) {
                botonIluminado = tecla;
                if (tecla == secuenciaMemoria[indiceInputMemoria]) {
                    indiceInputMemoria++;
                    if (indiceInputMemoria >= (int)secuenciaMemoria.size()) {
                        d.completado = true;
                        listaMapas[mapaActual].puertaAbierta = true;
                        jugandoMinijuego = false;
                        mostrarAviso("¡Secuencia correcta! Puerta desbloqueada.", LIME);
                    }
                } else {
                    mostrarAviso("¡Secuencia incorrecta! Observa de nuevo.", RED);
                    iniciarMinijuego(d);
                }
            }
        }
    }
}

void dibujarUIMinijuego() {
    if (!jugandoMinijuego && jugadorCercaDeDesafio()) {
        DrawRectangle(GetScreenWidth() / 2 - 195, GetScreenHeight() - 130, 390, 40, Fade(BLACK, 0.85f));
        DrawText("Presiona [E] para iniciar el desafio", GetScreenWidth() / 2 - 175, GetScreenHeight() - 120, 18, SKYBLUE);
    }

    if (!jugandoMinijuego) return;

    DesafioSala& d = listaMapas[mapaActual].desafio;
    int cx = GetScreenWidth() / 2;
    int cy = GetScreenHeight() / 2;

    DrawRectangle(cx - 320, cy - 160, 640, 320, Fade(BLACK, 0.94f));
    DrawRectangleLinesEx({(float)(cx - 320), (float)(cy - 160), 640, 320}, 3, SKYBLUE);

    if (d.tipo == MINIJUEGO_GANZUA) {
        int metaAciertos = 1 + d.dificultad;
        DrawText(TextFormat("DESAFIO DE GANZUA - NIVEL %d", d.dificultad), cx - 180, cy - 135, 22, GOLD);
        DrawText(TextFormat("Aciertos: %d / %d", aciertosGanzua, metaAciertos), cx - 75, cy - 95, 20, LIME);

        float anchoBarra = 500.0f;
        float bx = cx - anchoBarra / 2.0f;
        float by = cy - 15.0f;
        DrawRectangle((int)bx, (int)by, (int)anchoBarra, 36, DARKGRAY);

        float anchoZona = 140.0f - (d.dificultad * 28.0f);
        float inicioZona = (anchoBarra - anchoZona) / 2.0f;
        DrawRectangle((int)(bx + inicioZona), (int)by, (int)anchoZona, 36, GREEN);

        // Cursor movil
        DrawRectangle((int)(bx + cursorGanzua - 5), (int)by - 8, 10, 52, YELLOW);

        DrawText("Presiona [ESPACIO] dentro de la zona verde  |  [Q] Salir", cx - 235, cy + 95, 17, LIGHTGRAY);
    }

    if (d.tipo == MINIJUEGO_MEMORIA) {
        DrawText(TextFormat("MEMORIA DE SECUENCIA - NIVEL %d", d.dificultad), cx - 195, cy - 135, 22, GOLD);
        DrawText(mostrandoSecuencia ? "OBSERVA EL ORDEN..." : "TU TURNO: PRESIONA 1, 2, 3 o 4", cx - 150, cy - 95, 19,
                 mostrandoSecuencia ? YELLOW : LIME);

        Color coloresBase[4] = { MAROON, DARKGREEN, DARKBLUE, ORANGE };
        Color coloresBrillo[4] = { RED, LIME, SKYBLUE, YELLOW };
        const char* etiquetas[4] = { "1", "2", "3", "4" };

        for (int i = 0; i < 4; i++) {
            int rx = cx - 220 + (i * 115);
            int ry = cy - 35;
            bool activo = (botonIluminado == i);
            DrawRectangle(rx, ry, 95, 95, activo ? coloresBrillo[i] : coloresBase[i]);
            DrawRectangleLines(rx, ry, 95, 95, WHITE);
            DrawText(etiquetas[i], rx + 40, ry + 32, 30, WHITE);
        }
        DrawText(TextFormat("Progreso: %d / %d  |  [Q] Salir", indiceInputMemoria, (int)secuenciaMemoria.size()), cx - 130, cy + 100, 17, LIGHTGRAY);
    }
}

// --- MODO MODDER CON INVENTARIO ESTILO MINECRAFT CREATIVO ---
void exportarMapaATexto() {
    Mapa& m = listaMapas[mapaActual];
    FILE* archivo = fopen("mapa_exportado.txt", "w");
    if (!archivo) return;

    fprintf(archivo, "// Sala %d exportada desde Modo Modder\n", mapaActual);
    fprintf(archivo, "listaMapas[%d].celdas = {\n", mapaActual);
    for (int f = 0; f < (int)m.celdas.size(); f++) {
        fprintf(archivo, "    {");
        for (int c = 0; c < (int)m.celdas[f].size(); c++) {
            fprintf(archivo, "%d%s", m.celdas[f][c], (c + 1 < (int)m.celdas[f].size()) ? "," : "");
        }
        fprintf(archivo, "}%s\n", (f + 1 < (int)m.celdas.size()) ? "," : "");
    }
    fprintf(archivo, "};\n");
    fclose(archivo);
    mostrarAviso("¡Mapa exportado a mapa_exportado.txt!", LIME);
}

void manejarModder() {
    if (IsKeyPressed(KEY_F1)) {
        modoModder = !modoModder;
        if (!modoModder) noclipActivo = false;
    }
    if (!modoModder) return;

    if (IsKeyPressed(KEY_N)) noclipActivo = !noclipActivo;
    if (IsKeyPressed(KEY_G)) exportarMapaATexto();

    // Seleccion rapida con teclas 1..9 (como la hotbar de Minecraft)
    for (int k = 0; k < 9; k++) {
        if (IsKeyPressed(KEY_ONE + k)) slotSeleccionado = k;
    }

    // Seleccion con rueda del raton
    float rueda = GetMouseWheelMove();
    if (rueda > 0) slotSeleccionado = (slotSeleccionado + 1) % 9;
    if (rueda < 0) slotSeleccionado = (slotSeleccionado + 8) % 9;

    Vector2 mouseMundo = GetScreenToWorld2D(GetMousePosition(), camara);
    celdaHover.x = (int)floor(mouseMundo.x / tamanoCelda);
    celdaHover.y = (int)floor(mouseMundo.y / tamanoCelda);

    Mapa& m = listaMapas[mapaActual];
    Tamano tam = obtenerTamano(m);

    // Evitar pintar si el mouse esta encima de la barra creativa inferior
    bool sobreHotbar = (GetMouseY() > GetScreenHeight() - 95);

    if (!sobreHotbar && celdaHover.x >= 0 && celdaHover.y >= 0 &&
        celdaHover.x < tam.columnas && celdaHover.y < tam.filas) {

        if (IsKeyDown(KEY_T) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            jugadorPos = celdaHover;
            jugadorPixeles = celdaAPixeles(jugadorPos);
            jugadorMoviendose = false;
            return;
        }

        if (IsMouseButtonDown(MOUSE_BUTTON_LEFT) && !IsKeyDown(KEY_T)) {
            m.celdas[celdaHover.y][celdaHover.x] = slotSeleccionado;
            if (slotSeleccionado == 6) { m.enigma.existe = true; m.enigma.pos = celdaHover; }
            if (slotSeleccionado == 7) { m.desafio = { MINIJUEGO_GANZUA, celdaHover, 1, false }; }
            if (slotSeleccionado == 8) { m.desafio = { MINIJUEGO_MEMORIA, celdaHover, 2, false }; }
        }

        if (IsMouseButtonDown(MOUSE_BUTTON_RIGHT)) {
            m.celdas[celdaHover.y][celdaHover.x] = 0;
        }
    }
}

void dibujarCursorModder() {
    if (!modoModder) return;
    Tamano tam = obtenerTamano(listaMapas[mapaActual]);
    if (celdaHover.x >= 0 && celdaHover.y >= 0 && celdaHover.x < tam.columnas && celdaHover.y < tam.filas) {
        Rectangle rec = { (float)(celdaHover.x * tamanoCelda), (float)(celdaHover.y * tamanoCelda), (float)tamanoCelda, (float)tamanoCelda };
        DrawRectangleRec(rec, Fade(YELLOW, 0.25f));
        DrawRectangleLinesEx(rec, 3, YELLOW);
    }
}

void dibujarInventarioCreativoModder() {
    if (!modoModder) return;

    // Panel superior compacto de controles
    DrawRectangle(15, 15, 475, 115, Fade(BLACK, 0.85f));
    DrawRectangleLines(15, 15, 475, 115, YELLOW);
    DrawText("MODO CREATIVO / MODDER [F1: Salir | F2: Zona Desafios]", 25, 23, 15, YELLOW);
    DrawText(TextFormat("[N] Atravesar paredes (Noclip): %s", noclipActivo ? "ACTIVADO" : "DESACTIVADO"), 25, 46, 15, noclipActivo ? LIME : RED);
    DrawText("Clic Izq: Colocar objeto  |  Clic Der: Borrar (Piso)", 25, 68, 14, WHITE);
    DrawText("T + Clic: Teletransportar  |  [G]: Guardar mapa en .txt", 25, 90, 14, LIGHTGRAY);

    // Barra de inventario inferior estilo Minecraft (9 Slots)
    const char* nombres[9] = { "Piso", "Pared", "Puerta", "Pared2", "BordeD", "BordeI", "Enigma", "Ganzua", "Memoria" };
    Texture2D* iconos[9] = { &texturaPiso, &texturaPared, &texturaPuerta, &texturaPared2, &texturaz, &texturad, nullptr, nullptr, nullptr };

    int slotSize = 68;
    int padding = 6;
    int anchoTotal = 9 * slotSize + 8 * padding;
    int startX = (GetScreenWidth() - anchoTotal) / 2;
    int startY = GetScreenHeight() - slotSize - 18;

    DrawRectangle(startX - 10, startY - 10, anchoTotal + 20, slotSize + 20, Fade(BLACK, 0.88f));

    for (int i = 0; i < 9; i++) {
        int sx = startX + i * (slotSize + padding);
        Rectangle recSlot = { (float)sx, (float)startY, (float)slotSize, (float)slotSize };

        // Permitir seleccionar slot haciendo clic sobre el
        if (CheckCollisionPointRec(GetMousePosition(), recSlot) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            slotSeleccionado = i;
        }

        bool sel = (slotSeleccionado == i);
        DrawRectangleRec(recSlot, sel ? Fade(GOLD, 0.35f) : Fade(DARKGRAY, 0.7f));
        DrawRectangleLinesEx(recSlot, sel ? 3.0f : 1.5f, sel ? GOLD : LIGHTGRAY);

        // Dibujar miniatura del objeto dentro del slot
        if (iconos[i] != nullptr) {
            DrawTexturePro(*iconos[i], {0, 0, (float)iconos[i]->width, (float)iconos[i]->height},
                           {(float)sx + 14, (float)startY + 8, 40, 40}, {0, 0}, 0.0f, WHITE);
        } else if (i == 6) {
            DrawRectangle(sx + 18, startY + 10, 32, 32, GOLD);
            DrawText("?", sx + 29, startY + 14, 24, BLACK);
        } else if (i == 7) {
            DrawRectangle(sx + 18, startY + 10, 32, 32, SKYBLUE);
            DrawText("G", sx + 27, startY + 14, 24, BLACK);
        } else if (i == 8) {
            DrawRectangle(sx + 18, startY + 10, 32, 32, PURPLE);
            DrawText("M", sx + 26, startY + 14, 24, WHITE);
        }

        DrawText(TextFormat("%d", i + 1), sx + 5, startY + 3, 12, YELLOW);
        DrawText(nombres[i], sx + (slotSize - MeasureText(nombres[i], 11)) / 2, startY + 52, 11, WHITE);
    }
}
#endif

//-----------------------
//   DIBUJO DEL MUNDO
//-----------------------
void dibujarMapa() {
    Mapa& m = listaMapas[mapaActual];
    Tamano t = obtenerTamano(m);

    for (int f = 0; f < t.filas; f++) {
        for (int c = 0; c < t.columnas; c++) {
            int val = m.celdas[f][c];
            Texture2D tex = texturaPiso;
            if (val == 1) tex = texturaPared;
            else if (val == 3) tex = texturaPared2;
            else if (val == 2) tex = texturaPuerta;
            else if (val == 4) tex = texturaz;
            else if (val == 5) tex = texturad;

            Rectangle dest = { (float)(c * tamanoCelda), (float)(f * tamanoCelda), (float)tamanoCelda, (float)tamanoCelda };
            Color tinte = (val == 2 && !m.puertaAbierta) ? RED : WHITE;
            DrawTexturePro(tex, {0, 0, (float)tex.width, (float)tex.height}, dest, {0, 0}, 0.0f, tinte);

            if (val == 6) {
                DrawRectangle(c * tamanoCelda + 20, f * tamanoCelda + 20, 40, 40, m.enigma.resuelto ? DARKGREEN : GOLD);
                DrawText("?", c * tamanoCelda + 34, f * tamanoCelda + 26, 28, BLACK);
            }
#if ACTIVAR_ZONA_EXTRA
            if (val == 7) {
                DrawRectangle(c * tamanoCelda + 18, f * tamanoCelda + 18, 44, 44, m.desafio.completado ? DARKGREEN : SKYBLUE);
                DrawText("G", c * tamanoCelda + 31, f * tamanoCelda + 25, 28, BLACK);
            }
            if (val == 8) {
                DrawRectangle(c * tamanoCelda + 18, f * tamanoCelda + 18, 44, 44, m.desafio.completado ? DARKGREEN : PURPLE);
                DrawText("M", c * tamanoCelda + 30, f * tamanoCelda + 25, 28, WHITE);
            }
#endif
        }
    }
}

void dibujarJugador() {
    Texture2D tex = DOWN6;
    bool voltear = false;

    if (direccionJugador == ABAJO) {
        if (!jugadorMoviendose) tex = DOWN6;
        else if (frameJugador == 0) tex = DOWN1; else if (frameJugador == 1) tex = DOWN2;
        else if (frameJugador == 2) tex = DOWN3; else if (frameJugador == 3) tex = DOWN4;
        else if (frameJugador == 4) tex = DOWN5; else tex = DOWN6;
    } else if (direccionJugador == ARRIBA) {
        if (!jugadorMoviendose) tex = UP6;
        else if (frameJugador == 0) tex = UP1; else if (frameJugador == 1) tex = UP2;
        else if (frameJugador == 2) tex = UP3; else if (frameJugador == 3) tex = UP4;
        else if (frameJugador == 4) tex = UP5; else tex = UP6;
    } else if (direccionJugador == DERECHA || direccionJugador == IZQUIERDA) {
        if (!jugadorMoviendose) tex = LF6;
        else if (frameJugador == 0) tex = LF1; else if (frameJugador == 1) tex = LF2;
        else if (frameJugador == 2) tex = LF3; else if (frameJugador == 3) tex = LF4;
        else if (frameJugador == 4) tex = LF5; else tex = LF6;
        if (direccionJugador == IZQUIERDA) voltear = true;
    }

    float w = (float)tex.width, h = (float)tex.height;
    float dw = w * 2.5f, dh = h * 2.5f;
    Rectangle dest = {
        jugadorPixeles.x + (tamanoCelda - dw) / 2.0f,
        jugadorPixeles.y + (tamanoCelda - dh) / 2.0f,
        dw, dh
    };
    DrawTexturePro(tex, {0, 0, voltear ? -w : w, h}, dest, {0, 0}, 0.0f, WHITE);
}

void dibujarEscena() {
    ClearBackground(BLACK);
    Vector2 objCamara = { jugadorPixeles.x + tamanoCelda / 2.0f, jugadorPixeles.y + tamanoCelda / 2.0f };
    if (!camaraInicializada) { camaraActual = objCamara; camaraInicializada = true; }

    float suavizado = 10.0f * GetFrameTime();
    if (suavizado > 1.0f) suavizado = 1.0f;
    camaraActual.x += (objCamara.x - camaraActual.x) * suavizado;
    camaraActual.y += (objCamara.y - camaraActual.y) * suavizado;

    camara.target = camaraActual;
    camara.offset = { GetScreenWidth() / 2.0f, GetScreenHeight() / 2.0f };

    BeginMode2D(camara);
        dibujarMapa();
        dibujarJugador();
#if ACTIVAR_ZONA_EXTRA
        dibujarCursorModder();
#endif
    EndMode2D();
}

void mapa() {
    ClearBackground(BLACK);
#if ACTIVAR_ZONA_EXTRA
    manejarModder();
    manejarMinijuego();
#endif
    manejarEnigma();

    bool bloqueadoPorUI = mostrandoEnigma;
#if ACTIVAR_ZONA_EXTRA
    if (jugandoMinijuego) bloqueadoPorUI = true;
#endif
    if (!bloqueadoPorUI) moverJugador();

    dibujarEscena();
    dibujarUIEnigma();

#if ACTIVAR_ZONA_EXTRA
    dibujarUIMinijuego();
    dibujarInventarioCreativoModder();
#endif

    if (tiempoFeedback > 0.0f) {
        tiempoFeedback -= GetFrameTime();
        int anchoMsg = MeasureText(mensajeFeedback.c_str(), 20) + 40;
        DrawRectangle((GetScreenWidth() - anchoMsg) / 2, 35, anchoMsg, 42, Fade(BLACK, 0.85f));
        DrawText(mensajeFeedback.c_str(), (GetScreenWidth() - anchoMsg) / 2 + 20, 46, 20, colorFeedback);
    }
}

int main() {
    srand((unsigned int)time(nullptr));

    // Ventana redimensionable y minimizable (ideal para Windows, Debian y grabar con OBS)
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_VSYNC_HINT);
    InitWindow(1280, 720, "MANSION DE LOS ENIGMAS");
    CargarTexturas();
    SetTargetFPS(60);
    SetExitKey(KEY_NULL);

    Pantalla PantallaActual = JUEGO;
    MapasJuego();
    jugadorPixeles = celdaAPixeles(jugadorPos);

    bool salirJuego = false;

    while (!WindowShouldClose() && !salirJuego) {
        if (IsKeyPressed(KEY_F11)) ToggleFullscreen();
        if (IsKeyPressed(KEY_F4)) salirJuego = true;

        BeginDrawing();
        switch (PantallaActual) {
            case CARGA:
                progreso++;
                if (progreso >= 100) PantallaActual = MENU;
                pantallaCarga(progreso);
                break;

            case MENU:
                PantallaActual = pantallaMenu();
                if (PantallaActual == SALIR) salirJuego = true;
                break;

            case JUEGO:
                if (IsKeyPressed(KEY_ESCAPE)) pausado = !pausado;
                if (!pausado) {
                    mapa();
                } else {
                    dibujarEscena();
                    DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Fade(BLACK, 0.65f));
                    int cx = GetScreenWidth() / 2, cy = GetScreenHeight() / 2;

                    DrawText("PAUSA", cx - MeasureText("PAUSA", 40) / 2, cy - 120, 40, GOLD);
                    DrawText("ESC - Continuar", cx - MeasureText("ESC - Continuar", 28) / 2, cy - 40, 28, WHITE);

                    Rectangle btnSalir = { (float)(cx - 130), (float)(cy + 25), 260, 50 };
                    bool hover = CheckCollisionPointRec(GetMousePosition(), btnSalir);
                    DrawRectangleRec(btnSalir, hover ? MAROON : RED);
                    DrawRectangleLinesEx(btnSalir, 2, WHITE);
                    DrawText("X - Salir del juego", cx - MeasureText("X - Salir del juego", 22) / 2, cy + 39, 22, WHITE);

                    if (IsKeyPressed(KEY_X) || (hover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT))) salirJuego = true;
                }
                break;

            case SALIR:
                salirJuego = true;
                break;

            case PAUSA:
            case GAMEOVER:
            default:
                break;
        }
        EndDrawing();
    }
    DescargarTexturas();
    CloseWindow();
    return 0;
}
