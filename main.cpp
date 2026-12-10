#include <iostream>
#include <raylib.h>
#include <vector>
#include <string>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <ctime>

using namespace std;

// =========================================================================
// INTERRUPTOR DE ZONA EXPERIMENTAL (0 = Codigo limpio para el equipo)
// =========================================================================
#define ACTIVAR_ZONA_EXTRA 0

const int tamanoCelda = 80;

// Camara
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

// =========================================================================
// ESTRUCTURAS MODULARES (FACILES DE MOVER DE COORDENADA EN CUALQUIER MAPA)
// =========================================================================
struct Tamano { int filas; int columnas; };
struct Pos { int x, y; };

struct Puerta {
    Pos pos;            // Coordenada de la puerta en este mapa
    int mapaDestino;    // A que mapa lleva
    Pos llegada;        // Coordenada donde aparece el jugador
    bool abierta = true;// Estado individual de ESTA puerta
};

// 1. Notas con pistas repartidas por el mapa
struct NotaPista {
    Pos pos;
    string titulo;
    string contenido;
};

// 2. Enigma de preguntas/acertijos (abre una puerta especifica)
struct Enigma {
    bool existe = false;
    bool resuelto = false;
    Pos pos = {0, 0};
    int indicePuertaAbre = 0; // Que puerta de mapa.puertas abre al resolverse
    string pregunta;
    string opciones[3];
    int respuestaCorrecta = 0;
};

// 3. Enigma de Palancas en secuencia (estilo Resident Evil)
struct EnigmaPalancas {
    bool existe = false;
    bool resuelto = false;
    int indicePuertaAbre = 0;
    vector<Pos> posiciones;     // Coordenadas de cada palanca
    vector<bool> activadas;     // Estado visual de cada palanca
    vector<int> ordenCorrecto;  // Ej: {1, 2, 0} -> Palanca 2, luego 3, luego 1
    vector<int> progresoActual; // Orden que lleva el jugador
};

// 4. Enigma de recoger objeto y ponerlo en una base/pedestal
struct EnigmaPedestal {
    bool existe = false;
    bool objetoRecogido = false;
    bool resuelto = false;
    Pos posObjeto = {0, 0};
    Pos posBase = {0, 0};
    string nombreObjeto = "Llave Antigua";
    int indicePuertaAbre = 0;
};

#if ACTIVAR_ZONA_EXTRA
enum TipoMinijuego { MINIJUEGO_NINGUNO = 0, MINIJUEGO_GANZUA = 1, MINIJUEGO_MEMORIA = 2 };
struct DesafioSala {
    TipoMinijuego tipo = MINIJUEGO_NINGUNO;
    Pos pos = {0, 0};
    int dificultad = 1;
    bool completado = false;
};
#endif

struct Mapa {
    // 0=piso, 1=pared, 2=puerta, 3=pared2, 4=der, 5=izq, 6=enigma, 7=nota, 8=palanca, 9=objeto/base
    vector<vector<int>> celdas;
    vector<Puerta> puertas;
    vector<NotaPista> notas;
    Enigma enigma;
    EnigmaPalancas palancas;
    EnigmaPedestal pedestal;
#if ACTIVAR_ZONA_EXTRA
    DesafioSala desafio;
#endif
};

vector<Mapa> listaMapas;
int mapaActual = 0;
Pos jugadorPos = {1, 1};
Vector2 jugadorPixeles = {80, 80};
bool jugadorMoviendose = false;

// UI de lectura (Enigmas y Notas)
bool mostrandoEnigma = false;
int notaAbiertaIdx = -1;

string mensajeFeedback = "";
float tiempoFeedback = 0.0f;
Color colorFeedback = GREEN;

void mostrarAviso(const string& msg, Color col = GREEN) {
    mensajeFeedback = msg;
    colorFeedback = col;
    tiempoFeedback = 3.0f;
}

#if ACTIVAR_ZONA_EXTRA
bool modoModder = false;
bool noclipActivo = false;
int slotSeleccionado = 1;
Pos celdaHover = {0, 0};
bool jugandoMinijuego = false;
float cursorGanzua = 0.0f;
int dirGanzua = 1, aciertosGanzua = 0;
vector<int> secuenciaMemoria;
int pasoMostrarMemoria = 0, indiceInputMemoria = 0, botonIluminado = -1;
float timerMemoria = 0.0f;
bool mostrandoSecuencia = true;
#endif

//-----------------------
//   MENUS Y TEXTURAS
//-----------------------
void pantallaCarga(int prog) {
    ClearBackground(BLACK);
    const char *texto = "CARGANDO...";
    DrawText(texto, (GetScreenWidth() - MeasureText(texto, 40)) / 2, 150, 40, WHITE);
    int anchoBarra = 500;
    int xBarra = (GetScreenWidth() - anchoBarra) / 2;
    DrawRectangle(xBarra, 250, anchoBarra, 30, DARKGRAY);
    DrawRectangle(xBarra, 250, prog * 5, 30, GREEN);
}

Pantalla pantallaMenu() {
    ClearBackground(DARKBLUE);
    const char *texto = "MENU PRINCIPAL";
    DrawText(texto, (GetScreenWidth() - MeasureText(texto, 40)) / 2, 150, 40, WHITE);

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

void agregarPuerta(int numMapa, Pos pos, int destino, Pos llegada, bool abiertaInicial = true) {
    listaMapas[numMapa].puertas.push_back({ pos, destino, llegada, abiertaInicial });
}

void abrirPuertaDeMapa(int numMapa, int indicePuerta) {
    if (indicePuerta >= 0 && indicePuerta < (int)listaMapas[numMapa].puertas.size()) {
        listaMapas[numMapa].puertas[indicePuerta].abierta = true;
    }
}

void MapasJuego() {
    listaMapas.resize(3);

    // =====================================================================
    // MAPA 0: Sala inicial con Nota de Pista + Enigma + Puerta derecha
    // =====================================================================
    listaMapas[0].celdas = {
        {5,1,1,3,1,1,3,1,1,4},
        {5,0,7,0,0,0,0,0,0,4}, // '7' en (2,1) = Nota con pista
        {5,0,1,1,0,0,1,0,0,4},
        {5,0,0,0,6,0,1,0,0,4}, // '6' en (4,3) = Enigma
        {5,0,1,0,0,0,0,0,0,2}, // '2' en (9,4) = Puerta derecha (indice 0)
        {5,0,1,0,1,1,0,1,0,4},
        {5,0,0,0,0,0,0,1,0,4},
        {5,0,1,1,0,0,0,0,0,4},
        {5,0,0,0,0,0,0,0,0,4},
        {5,1,1,1,1,1,1,1,1,4}
    };
    agregarPuerta(0, {9, 4}, 1, {1, 2}, false); // Puerta derecha empieza CERRADA

    listaMapas[0].notas.push_back({
        {2, 1},
        "NOTA ARRUGADA EN EL SUELO",
        "El guardian de esta sala mide el tiempo sin hilos ni tela;\nsus manecillas giran sin parar sobre doce numeros."
    });

    listaMapas[0].enigma = {
        true, false, {4, 3}, 0, // Abre la puerta indice 0 (la de la derecha)
        "Tengo agujas pero no coso, tengo numeros pero no cuento. ¿Que soy?",
        {"1) Un reloj", "2) Un cactus", "3) Una brujula"}, 0
    };

    // =====================================================================
    // MAPA 1: Pasillo con Nota de Pista + Enigma de 3 Palancas en Secuencia
    // =====================================================================
    listaMapas[1].celdas = {
        {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
        {1,0,0,7,0,0,8,0,0,0,8,0,0,0,8,0,0,0,0,1}, // '7'=Nota en (3,1) | '8'=Palancas en (6,1), (10,1), (14,1)
        {2,0,0,0,1,0,0,0,0,0,0,1,0,0,0,0,0,0,0,2}, // Puerta izq (0,2) abierta | Puerta der (19,2) cerrada
        {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
        {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1}
    };
    agregarPuerta(1, {0, 2},  0, {8, 4}, true);  // Indice 0: Regreso al Mapa 0 (siempre abierta)
    agregarPuerta(1, {19, 2}, 2, {1, 1}, false); // Indice 1: Avance al Mapa 2 (cerrada hasta resolver palancas)

    listaMapas[1].notas.push_back({
        {3, 1},
        "BITACORA DEL MECANICO",
        "Para abrir la compuerta del fondo, acciona las palancas en orden:\nPrimero la del CENTRO (2), luego la de la DERECHA (3),\ny por ultimo la de la IZQUIERDA (1)."
    });

    listaMapas[1].palancas = {
        true, false, 1, // Abre la puerta indice 1 (la de la derecha)
        { {6, 1}, {10, 1}, {14, 1} }, // Coordenadas faciles de mover
        { false, false, false },
        { 1, 2, 0 }, // Orden: indice 1 (Centro), indice 2 (Derecha), indice 0 (Izquierda)
        {}
    };

    // =====================================================================
    // MAPA 2: Laberinto final con Enigma de Objeto -> Base/Pedestal
    // =====================================================================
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
    agregarPuerta(2, {0, 1},   1, {18, 2}, true);  // Indice 0: Regreso al Mapa 1
    agregarPuerta(2, {39, 37}, 0, {1, 1},  false); // Indice 1: Salida final (cerrada)

    // Enigma de Objeto en Base dentro del Mapa 2 (coordenadas faciles de cambiar)
    listaMapas[2].pedestal = {
        true, false, false,
        {3, 1},   // Donde se recoge la Llave Maestra
        {37, 37}, // Donde esta la base junto a la puerta final
        "Llave de la Boveda",
        1         // Abre la puerta indice 1 (la salida final)
    };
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

bool esTransitable(const Mapa& m, Pos p) {
    Tamano t = obtenerTamano(m);
    if (p.x < 0 || p.y < 0 || p.x >= t.columnas || p.y >= t.filas) return false;

    int c = m.celdas[p.y][p.x];
    if (c == 1 || c == 3 || c == 4 || c == 5) return false;

    // Verificar si la celda es una puerta individual cerrada
    if (c == 2) {
        for (int i = 0; i < (int)m.puertas.size(); i++) {
            if (mismaPosicion(p, m.puertas[i].pos)) {
                return m.puertas[i].abierta;
            }
        }
        return false;
    }
    return true;
}

void revisarPuerta() {
    Mapa& m = listaMapas[mapaActual];
    for (int i = 0; i < (int)m.puertas.size(); i++) {
        if (mismaPosicion(jugadorPos, m.puertas[i].pos) && m.puertas[i].abierta) {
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

        if (esTransitable(m, nueva)) {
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

// =========================================================================
// INTERACCION CON NOTAS, ENIGMAS, PALANCAS Y PEDESTALES
// =========================================================================
int obtenerNotaCercana() {
    Mapa& m = listaMapas[mapaActual];
    for (int i = 0; i < (int)m.notas.size(); i++) {
        if ((abs(jugadorPos.x - m.notas[i].pos.x) + abs(jugadorPos.y - m.notas[i].pos.y)) <= 1) return i;
    }
    return -1;
}

bool jugadorCercaDeEnigma() {
    Enigma& e = listaMapas[mapaActual].enigma;
    if (!e.existe || e.resuelto) return false;
    return (abs(jugadorPos.x - e.pos.x) + abs(jugadorPos.y - e.pos.y)) <= 1;
}

int obtenerPalancaCercana() {
    EnigmaPalancas& p = listaMapas[mapaActual].palancas;
    if (!p.existe || p.resuelto) return -1;
    for (int i = 0; i < (int)p.posiciones.size(); i++) {
        if ((abs(jugadorPos.x - p.posiciones[i].x) + abs(jugadorPos.y - p.posiciones[i].y)) <= 1) return i;
    }
    return -1;
}

void manejarInteraccionesEnigmas() {
    Mapa& m = listaMapas[mapaActual];

    // 1. Si hay una nota abierta, cerrarla con Q o E
    if (notaAbiertaIdx != -1) {
        if (IsKeyPressed(KEY_Q) || IsKeyPressed(KEY_E) || IsKeyPressed(KEY_SPACE)) {
            notaAbiertaIdx = -1;
        }
        return;
    }

    // 2. Si hay un enigma de texto abierto
    if (mostrandoEnigma) {
        Enigma& e = m.enigma;
        int eleccion = -1;
        if (IsKeyPressed(KEY_ONE) || IsKeyPressed(KEY_KP_1)) eleccion = 0;
        if (IsKeyPressed(KEY_TWO) || IsKeyPressed(KEY_KP_2)) eleccion = 1;
        if (IsKeyPressed(KEY_THREE) || IsKeyPressed(KEY_KP_3)) eleccion = 2;
        if (IsKeyPressed(KEY_Q)) mostrandoEnigma = false;

        if (eleccion != -1) {
            if (eleccion == e.respuestaCorrecta) {
                e.resuelto = true;
                abrirPuertaDeMapa(mapaActual, e.indicePuertaAbre);
                mostrandoEnigma = false;
                mostrarAviso("¡Enigma resuelto! Se ha desbloqueado la puerta.", GREEN);
            } else {
                mostrarAviso("Respuesta incorrecta. Lee las pistas e intenta de nuevo.", RED);
            }
        }
        return;
    }

    // 3. Interaccion con tecla [E] en el mundo
    if (IsKeyPressed(KEY_E)) {
        // A) Leer nota cercana
        int idxNota = obtenerNotaCercana();
        if (idxNota != -1) {
            notaAbiertaIdx = idxNota;
            return;
        }

        // B) Abrir enigma de texto
        if (jugadorCercaDeEnigma()) {
            mostrandoEnigma = true;
            return;
        }

        // C) Accionar palanca cercana
        int idxPalanca = obtenerPalancaCercana();
        if (idxPalanca != -1) {
            EnigmaPalancas& p = m.palancas;
            if (p.activadas[idxPalanca]) {
                mostrarAviso("Esta palanca ya esta bajada.", YELLOW);
                return;
            }

            p.activadas[idxPalanca] = true;
            p.progresoActual.push_back(idxPalanca);

            int paso = (int)p.progresoActual.size() - 1;
            if (p.progresoActual[paso] != p.ordenCorrecto[paso]) {
                // Orden equivocado -> Reiniciar todas las palancas
                for (int k = 0; k < (int)p.activadas.size(); k++) p.activadas[k] = false;
                p.progresoActual.clear();
                mostrarAviso("¡Secuencia incorrecta! Las palancas volvieron a su posicion.", RED);
            } else if (p.progresoActual.size() == p.ordenCorrecto.size()) {
                // Secuencia completada
                p.resuelto = true;
                abrirPuertaDeMapa(mapaActual, p.indicePuertaAbre);
                mostrarAviso("¡Mecanismo activado! La puerta del fondo se ha abierto.", LIME);
            } else {
                mostrarAviso(TextFormat("Palanca %d activada (%d/%d)...", idxPalanca + 1, (int)p.progresoActual.size(), (int)p.ordenCorrecto.size()), SKYBLUE);
            }
            return;
        }

        // D) Recoger objeto o colocarlo en base/pedestal
        EnigmaPedestal& ped = m.pedestal;
        if (ped.existe && !ped.resuelto) {
            if (!ped.objetoRecogido && (abs(jugadorPos.x - ped.posObjeto.x) + abs(jugadorPos.y - ped.posObjeto.y)) <= 1) {
                ped.objetoRecogido = true;
                mostrarAviso("Recogiste: " + ped.nombreObjeto, GOLD);
                return;
            }
            if ((abs(jugadorPos.x - ped.posBase.x) + abs(jugadorPos.y - ped.posBase.y)) <= 1) {
                if (ped.objetoRecogido) {
                    ped.resuelto = true;
                    abrirPuertaDeMapa(mapaActual, ped.indicePuertaAbre);
                    mostrarAviso("¡" + ped.nombreObjeto + " colocada! Puerta desbloqueada.", LIME);
                } else {
                    mostrarAviso("Falta un objeto para activar este pedestal...", YELLOW);
                }
                return;
            }
        }
    }
}

void dibujarUIEnigmasYNotas() {
    Mapa& m = listaMapas[mapaActual];
    int cx = GetScreenWidth() / 2;
    int h = GetScreenHeight();

    // Prompts contextuales abajo
    if (notaAbiertaIdx == -1 && !mostrandoEnigma) {
        string avisoAccion = "";
        if (obtenerNotaCercana() != -1) avisoAccion = "Presiona [E] para leer la nota";
        else if (jugadorCercaDeEnigma()) avisoAccion = "Presiona [E] para examinar el enigma";
        else if (obtenerPalancaCercana() != -1) avisoAccion = "Presiona [E] para accionar la palanca";
        else if (m.pedestal.existe && !m.pedestal.resuelto) {
            if (!m.pedestal.objetoRecogido && (abs(jugadorPos.x - m.pedestal.posObjeto.x) + abs(jugadorPos.y - m.pedestal.posObjeto.y)) <= 1)
                avisoAccion = "Presiona [E] para recoger " + m.pedestal.nombreObjeto;
            else if ((abs(jugadorPos.x - m.pedestal.posBase.x) + abs(jugadorPos.y - m.pedestal.posBase.y)) <= 1)
                avisoAccion = "Presiona [E] para examinar el pedestal";
        }

        if (!avisoAccion.empty()) {
            int w = MeasureText(avisoAccion.c_str(), 18) + 40;
            DrawRectangle(cx - w / 2, h - 125, w, 40, Fade(BLACK, 0.85f));
            DrawText(avisoAccion.c_str(), cx - w / 2 + 20, h - 114, 18, YELLOW);
        }
    }

    // Ventana de Nota abierta
    if (notaAbiertaIdx != -1) {
        NotaPista& n = m.notas[notaAbiertaIdx];
        int w = 720, boxH = 260;
        int x = cx - w / 2, y = h / 2 - boxH / 2;
        DrawRectangle(x, y, w, boxH, Fade(BEIGE, 0.96f));
        DrawRectangleLinesEx({(float)x, (float)y, (float)w, (float)boxH}, 4, DARKBROWN);
        DrawText(n.titulo.c_str(), x + 25, y + 20, 22, DARKBROWN);
        DrawText(n.contenido.c_str(), x + 25, y + 70, 20, BLACK);
        DrawText("Presiona [E] o [Q] para guardar la nota", x + 25, y + 220, 16, DARKGRAY);
    }

    // Ventana de Enigma de texto
    if (mostrandoEnigma) {
        Enigma& e = m.enigma;
        int w = 760, boxH = 300;
        int x = cx - w / 2, y = h / 2 - boxH / 2;
        DrawRectangle(x, y, w, boxH, Fade(DARKBLUE, 0.95f));
        DrawRectangleLinesEx({(float)x, (float)y, (float)w, (float)boxH}, 3, GOLD);
        DrawText("ENIGMA DE LA SALA", x + 20, y + 20, 24, GOLD);
        DrawText(e.pregunta.c_str(), x + 20, y + 65, 20, WHITE);
        for (int i = 0; i < 3; i++) DrawText(e.opciones[i].c_str(), x + 40, y + 125 + (i * 35), 22, LIGHTGRAY);
        DrawText("Presiona [1], [2] o [3] para responder  |  [Q] para salir", x + 20, y + 255, 16, GRAY);
    }
}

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
            Color tinte = WHITE;

            // Pintar de rojo SOLO las puertas individuales que sigan cerradas
            if (val == 2) {
                for (int i = 0; i < (int)m.puertas.size(); i++) {
                    if (m.puertas[i].pos.x == c && m.puertas[i].pos.y == f && !m.puertas[i].abierta) {
                        tinte = RED;
                    }
                }
            }

            DrawTexturePro(tex, {0, 0, (float)tex.width, (float)tex.height}, dest, {0, 0}, 0.0f, tinte);

            // Enigma de texto
            if (val == 6) {
                DrawRectangle(c * tamanoCelda + 20, f * tamanoCelda + 20, 40, 40, m.enigma.resuelto ? DARKGREEN : GOLD);
                DrawText("?", c * tamanoCelda + 34, f * tamanoCelda + 26, 28, BLACK);
            }
        }
    }

    // Dibujar Notas con pistas
    for (int i = 0; i < (int)m.notas.size(); i++) {
        int nx = m.notas[i].pos.x * tamanoCelda;
        int ny = m.notas[i].pos.y * tamanoCelda;
        DrawRectangle(nx + 24, ny + 22, 32, 36, RAYWHITE);
        DrawRectangleLines(nx + 24, ny + 22, 32, 36, DARKBROWN);
        DrawLine(nx + 29, ny + 30, nx + 50, ny + 30, GRAY);
        DrawLine(nx + 29, ny + 38, nx + 50, ny + 38, GRAY);
        DrawLine(nx + 29, ny + 46, nx + 44, ny + 46, GRAY);
    }

    // Dibujar Palancas en secuencia
    if (m.palancas.existe) {
        for (int i = 0; i < (int)m.palancas.posiciones.size(); i++) {
            int px = m.palancas.posiciones[i].x * tamanoCelda;
            int py = m.palancas.posiciones[i].y * tamanoCelda;
            bool on = m.palancas.activadas[i];
            DrawRectangle(px + 22, py + 22, 36, 36, DARKGRAY);
            DrawRectangle(px + 36, on ? py + 38 : py + 16, 8, 26, on ? LIME : ORANGE);
            DrawText(TextFormat("%d", i + 1), px + 26, py + 24, 14, WHITE);
        }
    }

    // Dibujar Objeto y Pedestal
    if (m.pedestal.existe) {
        if (!m.pedestal.objetoRecogido) {
            int ox = m.pedestal.posObjeto.x * tamanoCelda;
            int oy = m.pedestal.posObjeto.y * tamanoCelda;
            DrawCircle(ox + 40, oy + 40, 14, GOLD);
            DrawText("K", ox + 35, oy + 32, 18, BLACK);
        }
        int bx = m.pedestal.posBase.x * tamanoCelda;
        int by = m.pedestal.posBase.y * tamanoCelda;
        DrawRectangle(bx + 20, by + 20, 40, 40, m.pedestal.resuelto ? LIME : DARKPURPLE);
        DrawRectangleLines(bx + 20, by + 20, 40, 40, WHITE);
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
    EndMode2D();
}

void mapa() {
    ClearBackground(BLACK);
    manejarInteraccionesEnigmas();

    if (!mostrandoEnigma && notaAbiertaIdx == -1) {
        moverJugador();
    }

    dibujarEscena();
    dibujarUIEnigmasYNotas();

    // Indicador de inventario si el jugador lleva el objeto del pedestal
    if (listaMapas[mapaActual].pedestal.existe &&
        listaMapas[mapaActual].pedestal.objetoRecogido &&
        !listaMapas[mapaActual].pedestal.resuelto) {
        DrawRectangle(20, 20, 290, 38, Fade(BLACK, 0.8f));
        DrawText(("Objeto: " + listaMapas[mapaActual].pedestal.nombreObjeto).c_str(), 32, 30, 18, GOLD);
    }

    if (tiempoFeedback > 0.0f) {
        tiempoFeedback -= GetFrameTime();
        int anchoMsg = MeasureText(mensajeFeedback.c_str(), 20) + 40;
        DrawRectangle((GetScreenWidth() - anchoMsg) / 2, 35, anchoMsg, 42, Fade(BLACK, 0.85f));
        DrawText(mensajeFeedback.c_str(), (GetScreenWidth() - anchoMsg) / 2 + 20, 46, 20, colorFeedback);
    }
}

int main() {
    srand((unsigned int)time(nullptr));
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