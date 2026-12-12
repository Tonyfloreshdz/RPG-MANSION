#include <iostream>
#include <raylib.h>
#include <vector>
#include <string>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <ctime>

using namespace std;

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
Texture2D texturaPalanca; // Lista para cuando Tony pase la imagen de la palanca
Texture2D DOWN1, DOWN2, DOWN3, DOWN4, DOWN5, DOWN6;
Texture2D LF1, LF2, LF3, LF4, LF5, LF6;
Texture2D UP1, UP2, UP3, UP4, UP5, UP6;

enum Pantalla { CARGA, MENU, JUEGO, SALIR, PAUSA, GAMEOVER };
enum Direccion { NINGUNA, ARRIBA, ABAJO, IZQUIERDA, DERECHA };

Direccion direccionJugador = ABAJO;
Direccion direccionSiguiente = NINGUNA;

// =========================================================================
// ESTRUCTURAS MODULARES DE ENIGMAS
// =========================================================================
struct Tamano { int filas; int columnas; };
struct Pos { int x, y; };

struct Puerta {
    Pos pos;
    int mapaDestino;
    Pos llegada;
    bool abierta = true;
};

// 1. Notas con pistas
struct NotaPista {
    Pos pos;
    string titulo;
    string contenido;
};

// 2. Enigma de preguntas/acertijos
struct Enigma {
    bool existe = false;
    bool resuelto = false;
    Pos pos = {0, 0};
    int indicePuertaAbre = 0;
    string pregunta;
    string opciones[3];
    int respuestaCorrecta = 0;
};

// 3. Palancas Izquierda / Derecha sin reinicio automatico
struct PalancaItem {
    Pos pos;
    bool haciaDerecha = false;   // false = IZQUIERDA, true = DERECHA
    bool solucionDerecha = false;// Posicion correcta requerida
};

struct EnigmaPalancas {
    bool existe = false;
    bool resuelto = false;
    int indicePuertaAbre = 0;
    vector<PalancaItem> palancas;
};

// 4. 4 Pedestales de colores con sus 4 llaves correspondientes
struct PedestalColor {
    string nombreColor; // "Roja", "Azul", "Verde", "Amarilla"
    Color color;
    Pos posLlave;
    Pos posPedestal;
    bool llaveRecogida = false;
    bool colocada = false;
};

struct EnigmaPedestalesColores {
    bool existe = false;
    bool resuelto = false;
    int indicePuertaAbre = 0;
    vector<PedestalColor> items;
};

// 5. Teclado numerico de 4 digitos en puerta
struct EnigmaTeclado {
    bool existe = false;
    bool resuelto = false;
    Pos posTeclado = {0, 0}; // Celda junto a la puerta (o la misma puerta)
    string codigoCorrecto = "4829";
    int indicePuertaAbre = 0;
};

struct Mapa {
    // 0=piso, 1=pared, 2=puerta, 3=pared2, 4=der, 5=izq, 6=enigma
    vector<vector<int>> celdas;
    vector<Puerta> puertas;
    vector<NotaPista> notas;
    Enigma enigma;
    EnigmaPalancas palancas;
    EnigmaPedestalesColores pedestalesColores;
    EnigmaTeclado teclado;
};

vector<Mapa> listaMapas;
int mapaActual = 0;
Pos jugadorPos = {1, 1};
Vector2 jugadorPixeles = {80, 80};
bool jugadorMoviendose = false;

// UI activa
bool mostrandoEnigma = false;
int notaAbiertaIdx = -1;
bool mostrandoTeclado = false;
string inputTeclado = "";

string mensajeFeedback = "";
float tiempoFeedback = 0.0f;
Color colorFeedback = GREEN;

void mostrarAviso(const string& msg, Color col = GREEN) {
    mensajeFeedback = msg;
    colorFeedback = col;
    tiempoFeedback = 3.0f;
}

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

    // Carga la imagen de la palanca si existe en la carpeta Game
    if (FileExists("assets/images/Game/Palanca.png")) {
        texturaPalanca = LoadTexture("assets/images/Game/Palanca.png");
    }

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
    if (texturaPalanca.id > 0) UnloadTexture(texturaPalanca);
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
    // MAPA 0: Sala inicial (Nota + Enigma de texto + Puerta derecha)
    // =====================================================================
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
    agregarPuerta(0, {9, 4}, 1, {1, 2}, false);

    listaMapas[0].notas.push_back({
        {2, 1},
        "NOTA EN EL SUELO",
        "Mido el tiempo sin hilos ni tela;\nmis agujas giran sobre doce numeros."
    });

    listaMapas[0].enigma = {
        true, false, {4, 3}, 0,
        "Tengo agujas pero no coso, tengo numeros pero no cuento. ¿Que soy?",
        {"1) Un reloj", "2) Un cactus", "3) Una brujula"}, 0
    };

    // =====================================================================
    // MAPA 1: Pasillo (Nota + 4 Palancas Izq/Der sin reinicio automatico)
    // =====================================================================
    listaMapas[1].celdas = {
        {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
        {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
        {2,0,0,0,1,0,0,0,0,0,0,1,0,0,0,0,0,0,0,2},
        {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
        {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1}
    };
    agregarPuerta(1, {0, 2},  0, {8, 4}, true);
    agregarPuerta(1, {19, 2}, 2, {1, 1}, false);

    listaMapas[1].notas.push_back({
        {2, 1},
        "ESQUEMA DE PALANCAS",
        "Ajusta los 4 interruptores sin que nadie te avise si fallas:\n1: IZQUIERDA  |  2: DERECHA  |  3: DERECHA  |  4: IZQUIERDA"
    });

    // Todas empiezan en IZQUIERDA (false); solucion: IZQ, DER, DER, IZQ
    listaMapas[1].palancas = {
        true, false, 1,
        {
            { {5, 1},  false, false },
            { {8, 1},  false, true  },
            { {12, 1}, false, true  },
            { {15, 1}, false, false }
        }
    };

    // =====================================================================
    // MAPA 2: Laberinto (4 Pedestales de Colores + Teclado de 4 Digitos)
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
    agregarPuerta(2, {0, 1},   1, {18, 2}, true);
    agregarPuerta(2, {39, 37}, 0, {1, 1},  false);

    // Nota con pista del codigo de 4 digitos
    listaMapas[2].notas.push_back({
        {34, 37},
        "NOTA JUNTO A LA SALIDA",
        "El codigo del teclado de seguridad es: 2580"
    });

    // 4 Pedestales de colores y sus 4 llaves (coordenadas faciles de mover)
    listaMapas[2].pedestalesColores = {
        true, false, 1, // Abre puerta indice 1 (o pueden conectarlo a otra puerta)
        {
            { "Roja",     RED,    {3, 1},   {33, 37}, false, false },
            { "Azul",     SKYBLUE,{15, 5},  {34, 37}, false, false },
            { "Verde",    LIME,   {25, 13}, {35, 37}, false, false },
            { "Amarilla", GOLD,   {7, 29},  {36, 37}, false, false }
        }
    };

    // Teclado numerico de 4 digitos en la puerta final {39, 37}
    listaMapas[2].teclado = {
        true, false, {39, 37}, "2580", 1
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

    if (c == 2) {
        for (int i = 0; i < (int)m.puertas.size(); i++) {
            if (mismaPosicion(p, m.puertas[i].pos)) return m.puertas[i].abierta;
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
// LOGICA DE ENIGMAS: NOTAS, PALANCAS IZQ/DER, 4 PEDESTALES Y TECLADO
// =========================================================================
bool estaCerca(Pos a, Pos b) {
    return (abs(a.x - b.x) + abs(a.y - b.y)) <= 1;
}

int obtenerNotaCercana() {
    Mapa& m = listaMapas[mapaActual];
    for (int i = 0; i < (int)m.notas.size(); i++) {
        if (estaCerca(jugadorPos, m.notas[i].pos)) return i;
    }
    return -1;
}

int obtenerPalancaCercana() {
    EnigmaPalancas& ep = listaMapas[mapaActual].palancas;
    if (!ep.existe) return -1;
    for (int i = 0; i < (int)ep.palancas.size(); i++) {
        if (estaCerca(jugadorPos, ep.palancas[i].pos)) return i;
    }
    return -1;
}

void manejarInteraccionesEnigmas() {
    Mapa& m = listaMapas[mapaActual];

    // 1. Nota abierta
    if (notaAbiertaIdx != -1) {
        if (IsKeyPressed(KEY_Q) || IsKeyPressed(KEY_E) || IsKeyPressed(KEY_SPACE)) notaAbiertaIdx = -1;
        return;
    }

    // 2. Enigma de texto abierto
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
                mostrarAviso("¡Enigma resuelto! La puerta se ha abierto.", GREEN);
            } else {
                mostrarAviso("Respuesta incorrecta.", RED);
            }
        }
        return;
    }

    // 3. Teclado numerico de 4 digitos en la puerta
    if (mostrandoTeclado) {
        if (IsKeyPressed(KEY_Q) || IsKeyPressed(KEY_ESCAPE)) {
            mostrandoTeclado = false;
            return;
        }
        if (IsKeyPressed(KEY_BACKSPACE) && !inputTeclado.empty()) {
            inputTeclado.pop_back();
        }
        // Capturar teclas 0..9 (teclado normal y numpad)
        for (int n = 0; n <= 9; n++) {
            if ((IsKeyPressed(KEY_ZERO + n) || IsKeyPressed(KEY_KP_0 + n)) && inputTeclado.size() < 4) {
                inputTeclado += to_string(n);
            }
        }
        // Validar automaticamente al completar 4 digitos o presionar ENTER
        if (inputTeclado.size() == 4 || IsKeyPressed(KEY_ENTER)) {
            if (inputTeclado == m.teclado.codigoCorrecto) {
                m.teclado.resuelto = true;
                abrirPuertaDeMapa(mapaActual, m.teclado.indicePuertaAbre);
                mostrandoTeclado = false;
                mostrarAviso("¡Codigo correcto! Puerta desbloqueada.", LIME);
            } else if (inputTeclado.size() == 4) {
                mostrarAviso("Codigo incorrecto.", RED);
                inputTeclado = "";
            }
        }
        return;
    }

    // 4. Interaccion en el mapa con tecla [E]
    if (IsKeyPressed(KEY_E)) {
        // A) Leer nota
        int idxNota = obtenerNotaCercana();
        if (idxNota != -1) {
            notaAbiertaIdx = idxNota;
            return;
        }

        // B) Enigma de texto
        if (m.enigma.existe && !m.enigma.resuelto && estaCerca(jugadorPos, m.enigma.pos)) {
            mostrandoEnigma = true;
            return;
        }

        // C) Palancas Izquierda / Derecha (sin reinicio automatico)
        int idxPalanca = obtenerPalancaCercana();
        if (idxPalanca != -1) {
            EnigmaPalancas& ep = m.palancas;
            ep.palancas[idxPalanca].haciaDerecha = !ep.palancas[idxPalanca].haciaDerecha;
            string lado = ep.palancas[idxPalanca].haciaDerecha ? "DERECHA" : "IZQUIERDA";
            mostrarAviso(TextFormat("Palanca %d movida a la %s", idxPalanca + 1, lado.c_str()), SKYBLUE);

            // Comprobar si todas estan en la posicion correcta
            if (!ep.resuelto) {
                bool todasBien = true;
                for (int k = 0; k < (int)ep.palancas.size(); k++) {
                    if (ep.palancas[k].haciaDerecha != ep.palancas[k].solucionDerecha) {
                        todasBien = false;
                        break;
                    }
                }
                if (todasBien) {
                    ep.resuelto = true;
                    abrirPuertaDeMapa(mapaActual, ep.indicePuertaAbre);
                    mostrarAviso("Se escucha un mecanismo abrirse a lo lejos...", LIME);
                }
            }
            return;
        }

        // D) 4 Pedestales de colores y sus llaves
        if (m.pedestalesColores.existe && !m.pedestalesColores.resuelto) {
            for (int i = 0; i < (int)m.pedestalesColores.items.size(); i++) {
                PedestalColor& item = m.pedestalesColores.items[i];

                // Recoger llave
                if (!item.llaveRecogida && estaCerca(jugadorPos, item.posLlave)) {
                    item.llaveRecogida = true;
                    mostrarAviso("Recogiste la Llave " + item.nombreColor, item.color);
                    return;
                }

                // Colocar en su pedestal del mismo color
                if (!item.colocada && estaCerca(jugadorPos, item.posPedestal)) {
                    if (item.llaveRecogida) {
                        item.colocada = true;
                        mostrarAviso("Colocaste la Llave " + item.nombreColor + " en su pedestal.", item.color);

                        // Verificar si los 4 pedestales tienen su llave
                        bool todosListos = true;
                        for (int k = 0; k < (int)m.pedestalesColores.items.size(); k++) {
                            if (!m.pedestalesColores.items[k].colocada) todosListos = false;
                        }
                        if (todosListos) {
                            m.pedestalesColores.resuelto = true;
                            abrirPuertaDeMapa(mapaActual, m.pedestalesColores.indicePuertaAbre);
                            mostrarAviso("¡Los 4 pedestales estan completos!", LIME);
                        }
                    } else {
                        mostrarAviso("Este pedestal requiere la Llave " + item.nombreColor + ".", item.color);
                    }
                    return;
                }
            }
        }

        // E) Abrir teclado numerico en puerta
        if (m.teclado.existe && !m.teclado.resuelto && estaCerca(jugadorPos, m.teclado.posTeclado)) {
            mostrandoTeclado = true;
            inputTeclado = "";
            return;
        }
    }
}

void dibujarUIEnigmasYNotas() {
    Mapa& m = listaMapas[mapaActual];
    int cx = GetScreenWidth() / 2;
    int h = GetScreenHeight();

    // Prompts contextuales abajo
    if (notaAbiertaIdx == -1 && !mostrandoEnigma && !mostrandoTeclado) {
        string prompt = "";
        if (obtenerNotaCercana() != -1) prompt = "Presiona [E] para leer la nota";
        else if (m.enigma.existe && !m.enigma.resuelto && estaCerca(jugadorPos, m.enigma.pos)) prompt = "Presiona [E] para examinar el enigma";
        else if (obtenerPalancaCercana() != -1) prompt = "Presiona [E] para mover la palanca (Izq / Der)";
        else if (m.teclado.existe && !m.teclado.resuelto && estaCerca(jugadorPos, m.teclado.posTeclado)) prompt = "Presiona [E] para ingresar codigo de 4 digitos";
        else if (m.pedestalesColores.existe && !m.pedestalesColores.resuelto) {
            for (int i = 0; i < (int)m.pedestalesColores.items.size(); i++) {
                PedestalColor& it = m.pedestalesColores.items[i];
                if (!it.llaveRecogida && estaCerca(jugadorPos, it.posLlave)) prompt = "Presiona [E] para recoger Llave " + it.nombreColor;
                else if (!it.colocada && estaCerca(jugadorPos, it.posPedestal)) prompt = "Presiona [E] para interactuar con Pedestal " + it.nombreColor;
            }
        }

        if (!prompt.empty()) {
            int w = MeasureText(prompt.c_str(), 18) + 40;
            DrawRectangle(cx - w / 2, h - 125, w, 40, Fade(BLACK, 0.85f));
            DrawText(prompt.c_str(), cx - w / 2 + 20, h - 114, 18, YELLOW);
        }
    }

    // UI Nota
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

    // UI Enigma de texto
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

    // UI Teclado numerico de 4 digitos
    if (mostrandoTeclado) {
        int w = 360, boxH = 420;
        int x = cx - w / 2, y = h / 2 - boxH / 2;
        DrawRectangle(x, y, w, boxH, Fade(BLACK, 0.95f));
        DrawRectangleLinesEx({(float)x, (float)y, (float)w, (float)boxH}, 3, SKYBLUE);

        DrawText("TECLADO DE PUERTA", x + 65, y + 20, 20, SKYBLUE);

        // Pantalla digital de 4 digitos
        DrawRectangle(x + 40, y + 55, w - 80, 55, DARKGRAY);
        string display = inputTeclado;
        while (display.size() < 4) display += "-";
        DrawText(display.c_str(), x + 115, y + 66, 36, LIME);

        // Teclas visuales 1..9 y 0 (tambien clickeables con mouse)
        int nums[10] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 0};
        for (int i = 0; i < 10; i++) {
            int col = (i < 9) ? (i % 3) : 1;
            int row = (i < 9) ? (i / 3) : 3;
            Rectangle btn = { (float)(x + 55 + col * 85), (float)(y + 130 + row * 60), 75, 50 };
            bool hover = CheckCollisionPointRec(GetMousePosition(), btn);
            DrawRectangleRec(btn, hover ? GRAY : DARKGRAY);
            DrawRectangleLinesEx(btn, 2, LIGHTGRAY);
            DrawText(TextFormat("%d", nums[i]), (int)btn.x + 30, (int)btn.y + 13, 24, WHITE);

            if (hover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && inputTeclado.size() < 4) {
                inputTeclado += to_string(nums[i]);
                if (inputTeclado.size() == 4) {
                    if (inputTeclado == m.teclado.codigoCorrecto) {
                        m.teclado.resuelto = true;
                        abrirPuertaDeMapa(mapaActual, m.teclado.indicePuertaAbre);
                        mostrandoTeclado = false;
                        mostrarAviso("¡Codigo correcto! Puerta desbloqueada.", LIME);
                    } else {
                        mostrarAviso("Codigo incorrecto.", RED);
                        inputTeclado = "";
                    }
                }
            }
        }
        DrawText("Usa numeros [0-9] o clic  |  [Q] Salir", x + 42, y + 385, 15, LIGHTGRAY);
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

            if (val == 2) {
                for (int i = 0; i < (int)m.puertas.size(); i++) {
                    if (m.puertas[i].pos.x == c && m.puertas[i].pos.y == f && !m.puertas[i].abierta) tinte = RED;
                }
            }

            DrawTexturePro(tex, {0, 0, (float)tex.width, (float)tex.height}, dest, {0, 0}, 0.0f, tinte);

            if (val == 6) {
                DrawRectangle(c * tamanoCelda + 20, f * tamanoCelda + 20, 40, 40, m.enigma.resuelto ? DARKGREEN : GOLD);
                DrawText("?", c * tamanoCelda + 34, f * tamanoCelda + 26, 28, BLACK);
            }
        }
    }

    // Dibujar Notas
    for (int i = 0; i < (int)m.notas.size(); i++) {
        int nx = m.notas[i].pos.x * tamanoCelda;
        int ny = m.notas[i].pos.y * tamanoCelda;
        DrawRectangle(nx + 24, ny + 22, 32, 36, RAYWHITE);
        DrawRectangleLines(nx + 24, ny + 22, 32, 36, DARKBROWN);
    }

    // Dibujar Palancas Izquierda / Derecha (o la textura de Tony si existe)
    if (m.palancas.existe) {
        for (int i = 0; i < (int)m.palancas.palancas.size(); i++) {
            PalancaItem& p = m.palancas.palancas[i];
            int px = p.pos.x * tamanoCelda;
            int py = p.pos.y * tamanoCelda;

            if (texturaPalanca.id > 0) {
                float w = (float)texturaPalanca.width;
                float h = (float)texturaPalanca.height;
                Rectangle src = { 0, 0, p.haciaDerecha ? -w : w, h }; // Voltea segun Izq/Der
                DrawTexturePro(texturaPalanca, src, {(float)px + 10, (float)py + 10, 60, 60}, {0, 0}, 0.0f, WHITE);
            } else {
                DrawRectangle(px + 20, py + 24, 40, 32, DARKGRAY);
                DrawRectangleLines(px + 20, py + 24, 40, 32, WHITE);
                // Palanca inclinada a la izquierda o derecha
                Vector2 base = { (float)(px + 40), (float)(py + 46) };
                Vector2 punta = p.haciaDerecha ? Vector2{(float)(px + 58), (float)(py + 18)} : Vector2{(float)(px + 22), (float)(py + 18)};
                DrawLineEx(base, punta, 6.0f, ORANGE);
                DrawCircleV(punta, 5.0f, RED);
            }
            DrawText(p.haciaDerecha ? "DER" : "IZQ", px + 26, py + 60, 12, WHITE);
        }
    }

    // Dibujar 4 Pedestales de colores y sus 4 llaves
    if (m.pedestalesColores.existe) {
        for (int i = 0; i < (int)m.pedestalesColores.items.size(); i++) {
            PedestalColor& it = m.pedestalesColores.items[i];
            // Llave en el mapa si aun no se recoge
            if (!it.llaveRecogida) {
                int lx = it.posLlave.x * tamanoCelda;
                int ly = it.posLlave.y * tamanoCelda;
                DrawCircle(lx + 40, ly + 40, 13, it.color);
                DrawCircleLines(lx + 40, ly + 40, 13, WHITE);
                DrawText("K", lx + 35, ly + 32, 16, BLACK);
            }
            // Pedestal de color
            int bx = it.posPedestal.x * tamanoCelda;
            int by = it.posPedestal.y * tamanoCelda;
            DrawRectangle(bx + 18, by + 18, 44, 44, Fade(it.color, it.colocada ? 0.95f : 0.35f));
            DrawRectangleLinesEx({(float)(bx + 18), (float)(by + 18), 44, 44}, 3, it.color);
            if (it.colocada) DrawCircle(bx + 40, by + 40, 10, WHITE);
        }
    }

    // Dibujar indicador de teclado en la puerta
    if (m.teclado.existe && !m.teclado.resuelto) {
        int tx = m.teclado.posTeclado.x * tamanoCelda;
        int ty = m.teclado.posTeclado.y * tamanoCelda;
        DrawRectangle(tx + 8, ty + 24, 18, 26, DARKBLUE);
        DrawRectangleLines(tx + 8, ty + 24, 18, 26, SKYBLUE);
        DrawText("#", tx + 13, ty + 29, 16, WHITE);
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

    if (!mostrandoEnigma && notaAbiertaIdx == -1 && !mostrandoTeclado) {
        moverJugador();
    }

    dibujarEscena();
    dibujarUIEnigmasYNotas();

    // HUD de llaves de colores recogidas
    if (listaMapas[mapaActual].pedestalesColores.existe && !listaMapas[mapaActual].pedestalesColores.resuelto) {
        int hx = 20;
        for (int i = 0; i < (int)listaMapas[mapaActual].pedestalesColores.items.size(); i++) {
            PedestalColor& it = listaMapas[mapaActual].pedestalesColores.items[i];
            if (it.llaveRecogida && !it.colocada) {
                DrawRectangle(hx, 20, 130, 34, Fade(BLACK, 0.8f));
                DrawCircle(hx + 18, 37, 8, it.color);
                DrawText(("Llave " + it.nombreColor).c_str(), hx + 32, 29, 15, WHITE);
                hx += 140;
            }
        }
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

            default:
                break;
        }
        EndDrawing();
    }
    DescargarTexturas();
    CloseWindow();
    return 0;
}