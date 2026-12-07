#include <iostream>
#include <raylib.h>
#include <vector>
#include <string>
#include <cmath>
#include <fstream>
#include <sstream>

using namespace std;

const int tamanoCelda = 80; // 80x80 pix

// Camara
Camera2D camara = { 0 };

// Barra de carga
int progreso = 0;

// Pausa
bool pausado = false;
bool diarioAbierto = false;
bool cerrando = false;
float animDiario = 0.0f;
float animentrada = 0.0f;

// Player
int frameJugador = 0; // caminata
float tiempoFrame = 0.0f;
Texture2D texturaJugador;

Texture2D texturaPared;
Texture2D texturaPared2;
Texture2D texturaz;
Texture2D texturad;
Texture2D texturaPiso;
Texture2D texturaPuerta;
Texture2D texturaDiario;
Texture2D texturaFlechaBlanca;
Texture2D texturaFlechaRoja;
Texture2D texturaFlechaDiario;

// Abajo
Texture2D DOWN1, DOWN2, DOWN3, DOWN4, DOWN5, DOWN6;
// Derecha e Izquierda
Texture2D LF1, LF2, LF3, LF4, LF5, LF6;
// Arriba
Texture2D UP1, UP2, UP3, UP4, UP5, UP6;

// Flechas
int seccionA = 0;
float animFlecha[4] = {1.0f, 0.0f, 0.0f, 0.0f};
float animCerrar = 0.0f;

// OPCIONES
enum Pantalla {
    CARGA,
    MENU,
    JUEGO,
    SALIR,
    PAUSA,
    GAMEOVER
};

// DIRECCIONES DE MOVIMIENTO
enum Direccion {
    NINGUNA, // INICIO
    ARRIBA,
    ABAJO,
    IZQUIERDA,
    DERECHA
};

// Movimiento
struct JUGADOR {
    int x;
    int y;
};
JUGADOR jugador = {1, 1};
Direccion direccionJugador = NINGUNA;

//codex
struct CodexNotas{
    string tituloC;
    string texto;
    bool desbloqueado;
};

vector<CodexNotas> codex = {
    {"INTRODUCCIÓN", "assets/codex/prueba.txt", true},
    {"NOTA 1", "assets/codex/nota1.txt", true}
};

// Inventario

struct items{
    string nombre;
    string descripcion;
    Texture2D icono;
};

vector<items>InventarioFuera;
vector<items>InventarioDentro;

struct NotasTxt{
    string titulo;
    string texto;
    bool desbloqueado;
};

int paginaCodex = 0;
int paginaNotas = 0;

vector<NotasTxt> notas = {
    {"INTRODUCCIÓN", "assets/codex/preuba.txt", true}
};

// PANTALLA DE CARGA
void pantallaCarga(int progreso) {
    ClearBackground(BLACK);
    const char *texto = "CARGANDO...";
    int tamanio = 40;
    int x = (GetScreenWidth() - MeasureText(texto, tamanio)) / 2;
    DrawText(texto, x, 150, 40, WHITE);

    // Barra de carga
    int anchoBarra = 500;
    int xBarra = (GetScreenWidth() - anchoBarra) / 2;
    DrawRectangle(xBarra, 250, anchoBarra, 30, DARKGRAY);
    DrawRectangle(xBarra, 250, progreso * 5, 30, GREEN);
}

// MENU
Pantalla pantallaMenu() {
    ClearBackground(DARKBLUE);

    const char *texto = "MENU PRINCIPAL";
    int tamanio = 40;
    int x = (GetScreenWidth() - MeasureText(texto, tamanio)) / 2;
    DrawText(texto, x, 150, 40, WHITE);

    Rectangle botonPLAY = {300, 200, 200, 50};
    Rectangle botonSALIR = {300, 300, 200, 50};
    DrawRectangleRec(botonPLAY, BLUE);
    Texture2D imgPlay = LoadTexture("assets/images/Menu/play.png");
    DrawTexturePro(imgPlay, {0, 0, (float)imgPlay.width, (float)imgPlay.height}, botonPLAY, {0, 0}, 0.0f, WHITE);

    if (CheckCollisionPointRec(GetMousePosition(), botonPLAY)) {
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            return JUEGO;
        }
    }
    DrawRectangleRec(botonSALIR, RED);
    if (CheckCollisionPointRec(GetMousePosition(), botonSALIR)) {
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            return SALIR;
        }
    }
    return MENU;
}

string LeerNota(const string& ruta){

    ifstream archivo(ruta);

    if(!archivo){
        return "Error";
    }

    stringstream buff;
    buff << archivo.rdbuf();
    return buff.str();

}

// Secciones
void Codex(Rectangle dstDiario){
    
    DrawText("Codex", (int)(dstDiario.x + 30.0f), (int)(dstDiario.y + 30.0f), 40, BLACK);
    DrawText(codex[paginaCodex].tituloC.c_str(), (int)dstDiario.x + 100, (int)dstDiario.y + 90, 30, DARKBLUE);
    string textoC = LeerNota(codex[paginaCodex].texto);
    Rectangle FlechaIzq = {0.0f, 0.0f, (float)texturaFlechaDiario.width, (float)texturaFlechaDiario.height};
    Rectangle BIzq = {dstDiario.x + 10, dstDiario.y + dstDiario.height * 0.5f - 40, 80, 80};
    Rectangle FlechaDer = {0.0f, 0.0f, -(float)texturaFlechaDiario.width, (float)texturaFlechaDiario.height};
    Rectangle BDer = {dstDiario.x + dstDiario.width - 90, dstDiario.y + dstDiario.height * 0.5f - 40, 80, 80};
    //DrawTexturePro(texturaFlechaDiario, FlechaIzq, BIzq, {0.0f,0.0f}, 0.0f, WHITE);
    //DrawTexturePro(texturaFlechaDiario, FlechaDer, BDer, {0.0f,0.0f}, 0.0f, WHITE);
    DrawRectangleRec(BIzq, RED);
    DrawRectangleRec(BDer, RED);
    DrawText(textoC.c_str(), (int)(dstDiario.x + 120), (int)(dstDiario.y + 140), 25, BLACK);

    if(CheckCollisionPointRec(GetMousePosition(), BIzq)){

        if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT)){
            if(paginaCodex > 0){
                paginaCodex--;
            }
        }
    }

    if(CheckCollisionPointRec(GetMousePosition(), BDer)){

        if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT)){
            if(paginaCodex < codex.size() - 1){
                if(codex[paginaCodex + 1].desbloqueado){
                    paginaCodex++;
                }
            }
        }
    }

    string paginaTexto = to_string(paginaCodex + 1) + "/" + to_string(codex.size());
    DrawText(paginaTexto.c_str(), (int)dstDiario.x + dstDiario.width - 150, (int)dstDiario.y + dstDiario.height - 50, 25, BLACK);
} 

void Personajes(Rectangle dstDiario){

    DrawText("Personajes", (int)(dstDiario.x + 30.0f), (int)(dstDiario.y + 30.0f), 40, BLACK);

} 

void Inventario(Rectangle dstDiario){

    DrawText("Inventario", (int)(dstDiario.x + 50.0f), (int)(dstDiario.y + 30.0f), 40, BLACK);

    if(InventarioFuera.empty() && InventarioDentro.empty()){
        DrawText("Inventario vacio", (int)(dstDiario.x + 50.0f), (int)(dstDiario.y + 100.0f), 30, BLACK);
    }

    //for(size_t i=0; i<InventarioFuera.size(); i++){

    //}

} 

void Notas(Rectangle dstDiario){

    DrawText("Notas", (int)(dstDiario.x + 30.0f), (int)(dstDiario.y + 30.0f), 40, BLACK);

}

Rectangle DistDiario(float& animentrada, float& fo){

    float velEntrada = 2.0f;
    float x = GetFrameTime();
    
    if(!cerrando){
        animentrada += x * velEntrada;

        if(animentrada > 1.0f){
            animentrada = 1.0f;
        }
    }else{
        animentrada -= x * velEntrada;

        if(animentrada < 0.0f){
            animentrada = 0.0f;
            diarioAbierto = false;
            cerrando = false;
        }
    }
    

    float f = 1.0f -powf(1.0f - animentrada, 3.0f);
    fo = f;
    float anchoPantalla = (float)GetScreenWidth();
    float altoPantalla = (float)GetScreenHeight();
    float tamy = altoPantalla * 0.93f;
    float Relaspecto = (texturaDiario.height > 0) ? ((float)texturaDiario.width/(float)texturaDiario.height):(960.0f/1080.0f);
    float tamx = tamy*Relaspecto;
    float posy = (altoPantalla - tamy) * 0.5f;
    float inicio = anchoPantalla + tamx + 40.0f;
    float fin = anchoPantalla - tamx;
    float posx = inicio + (fin-inicio)*f;
    return {posx, posy, tamx, tamy};
}

void animacionDiario(Texture2D texturaDiario, float& animentrada);

void animacionDiario(
    Texture2D texturaDiario,
    float& animentrada
){
    float tf = GetFrameTime();
    float f = 0.0f;
    Rectangle dstDiario = DistDiario(animentrada, f);

    float anchoPantalla = (float)GetScreenWidth();
    Vector2 mousepos = GetMousePosition();
    const char* etiquetas[4] = {"Codex", "Personajes", "Inventario", "Notas"};
    float altoFlecha = 150.0f;
    float anchoFlecha = altoFlecha * ((float)texturaFlechaBlanca.width / (float)texturaFlechaBlanca.height);
    float separacion= 15.0f;
    float baseY = 45.0f;

    //flechaBlanca

    for(int i = 0; i<4; i++){

        float inicio = dstDiario.x - (anchoFlecha * 0.5f); //mitad oculta
        float fin = dstDiario.x - anchoFlecha + 25.0f;
        float sua = 1.0f - powf(1.0f - animFlecha[i], 3.0f); //suavizado
        float Dest = inicio + (fin - inicio) * sua;
        float posx = Dest;
        float posy = baseY + i * (altoFlecha + separacion);
        
        Rectangle rectFlecha = {posx, posy, anchoFlecha, altoFlecha};
        bool hoverFlecha = CheckCollisionPointRec(mousepos, rectFlecha);
        if(CheckCollisionPointRec(mousepos, dstDiario)){
            hoverFlecha = false;
        }

        float obj = (hoverFlecha || i == seccionA) ? 1.0f : 0.0f;
        float velFlecha = 8.0f;

        if(animFlecha[i] < obj){
            animFlecha[i] += tf * velFlecha;

            if(animFlecha[i] > obj) animFlecha[i] = obj;
        }else if (animFlecha[i] > obj){
            animFlecha[i] -= tf* velFlecha;
            if(animFlecha[i] < obj) animFlecha[i] = obj;
        }

        if(IsTextureValid(texturaFlechaBlanca)){
            Rectangle FB = {0.0f, 0.0f, (float)texturaFlechaBlanca.width, (float)texturaFlechaBlanca.height};
            DrawTexturePro(texturaFlechaBlanca, FB, rectFlecha, {0.0f, 0.0f}, 0.0f, WHITE);   
        }else{
            DrawRectangleRec(rectFlecha, (i == seccionA) ? BLACK : RED);
        }

        int postexto = MeasureText(etiquetas[i], 30);
        int textox = (int)(rectFlecha.x + (rectFlecha.width - postexto) * 0.15f);
        int textoy = (int)(rectFlecha.y + (rectFlecha.height - 30) * 0.5f);
        DrawText(etiquetas[i], textox, textoy, 30, BLACK);

        if(hoverFlecha && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)){
            seccionA = i;
        }
    }

    //Flecha Roja

    float altoRoja = 150.0f;
    float anchoRoja = altoRoja * ((float)texturaFlechaRoja.width / (float)texturaFlechaRoja.height);
    float inicioRoja = dstDiario.x - (anchoRoja * 0.5f);
    float finRoja = dstDiario.x - anchoRoja + 25.0f;
    float mFueraR = anchoPantalla + anchoRoja + 40.0f;
    float suaCerrar = 1.0f - pow(1.0f - animCerrar, 3.0f);
    float DestR = inicioRoja + (finRoja - inicioRoja) * suaCerrar;
    float margensuperior = 45.0f;
    float posYR = dstDiario.y + dstDiario.height - altoRoja - margensuperior;
    Rectangle rectRoja = {mFueraR + (DestR - mFueraR) * f, posYR, anchoRoja, altoRoja};
    bool hoverRoja = CheckCollisionPointRec(mousepos,rectRoja);
    float cerrarRoja = hoverRoja ? 1.0f : 0.0f;
    if(CheckCollisionPointRec(mousepos, dstDiario)){
        hoverRoja = false;
    }

    if(animCerrar < cerrarRoja){
        animCerrar += tf * 8.0f;

        if(animCerrar > 1.0f){
            animCerrar = 1.0f;
        }

    }else if(animCerrar > cerrarRoja){
        animCerrar -= tf * 8.0f;

        if(animCerrar > 0.0f){
            animCerrar = 0.0f;
        }
    }
    
    if(IsTextureValid(texturaFlechaRoja)){
        Rectangle FR = {0.0f, 0.0f, (float)texturaFlechaRoja.width, (float)texturaFlechaRoja.height};
        DrawTexturePro(texturaFlechaRoja, FR, rectRoja, {0.0f, 0.0f}, 0.0f, hoverRoja ? WHITE : WHITE);  
    }else{
        DrawRectangleRec(rectRoja, RED);
    }

    const char* textoRoja = "Cerrar";
    int postextoR = MeasureText(textoRoja, 30);
    int textoRx = (int)(rectRoja.x + (rectRoja.width - postextoR) * 0.15f);
    int textoRy = (int)(rectRoja.y + (rectRoja.height - 30) * 0.5f);
    DrawText(textoRoja, textoRx, textoRy, 30, BLACK);

    if(hoverRoja && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)){
        cerrando = true;
    }

    if(IsTextureValid(texturaDiario)){
        Rectangle DiarioIm = {0.0f, 0.0f, (float)texturaDiario.width, (float)texturaDiario.height};
        DrawTexturePro(texturaDiario, DiarioIm, dstDiario, {0.0f, 0.0f}, 0.0f, WHITE);
    }

    switch(seccionA){
        case 0:
            Codex(dstDiario);
            break;
        
        case 1:
            Personajes(dstDiario);
            break;

        case 2:
            Inventario(dstDiario);
            break;

        case 3:
            Notas(dstDiario);
            break;

    }
}

void Diario(float& animentrada){

    animacionDiario(texturaDiario, animentrada);
    
}

void validarDiario(){

    float tf = GetFrameTime();
    float anchoPantalla = (float)GetScreenWidth();
    Vector2 mousepos = GetMousePosition();
    float altoB = 150.0f;
    float anchoB = altoB * ((float)texturaFlechaBlanca.width / (float)texturaFlechaBlanca.height);
    float posBy = 50.0f;
    float InicioB = anchoPantalla - (anchoB * 0.5f);
    float finB = anchoPantalla - anchoB + 25.0f;
    float posBx = InicioB + (finB - InicioB) * animDiario;
    if(animFlecha[0] == 0.0f) posBx = InicioB;

    Rectangle rectB = {posBx, posBy, anchoB, altoB};
    bool hoverB = CheckCollisionPointRec(mousepos, rectB);
    float velB = 5.0f;

    if(IsTextureValid(texturaFlechaBlanca)){
        Rectangle scF = {0.0f, 0.0f, (float)texturaFlechaBlanca.width, (float)texturaFlechaBlanca.height};
        DrawTexturePro(texturaFlechaBlanca, scF, rectB, {0.0f, 0.0f}, 0.0f, WHITE);

    }else{
        DrawRectangleRec(rectB, WHITE);
    }

    const char* textoDiario = "Diario";
    int anchoTexto = MeasureText(textoDiario, 30);
    int textox = (int)(rectB.x + (rectB.width - anchoTexto)* 0.15f);
    int textoy = (int)(rectB.y + (rectB.height - 30)* 0.5f);
    DrawText(textoDiario, textox, textoy, 30, hoverB ? RED: BLACK);

    if(!diarioAbierto){
        float objB = hoverB ? 1.0f : 0.0f;
        
        if(animDiario < objB){
            animDiario += tf * velB;

            if(animDiario > objB) animDiario = objB;
        }else if (animDiario > objB){
            animDiario -= tf* velB;
            if(animDiario < objB) animDiario = objB;
        }

        if(hoverB && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)){
            diarioAbierto=true;
            cerrando = false;
            animentrada = 0.0f;
            animDiario = 0.0f;
            seccionA = 0;
            animFlecha[0] = 1.0f;
            animFlecha[1] = 0.0f;
            animFlecha[2] = 0.0f;
            animFlecha[3] = 0.0f;
        }
    }else{
        
        Diario(animentrada);
    }
}

void CargarTexturas() {
    texturaJugador = LoadTexture("assets/images/Game/Jugador.png");
    texturaPared = LoadTexture("assets/images/Game/Pared.png");
    texturaPared2 = LoadTexture("assets/images/Game/Pared2.png");
    texturaPiso = LoadTexture("assets/images/Game/Piso.png");
    texturaPuerta = LoadTexture("assets/images/Game/Puerta.png");
    texturaDiario = LoadTexture("assets/images/Game/Diario.png");
    texturaFlechaBlanca = LoadTexture("assets/images/Game/flechaBlanca.png");
    texturaFlechaRoja = LoadTexture("assets/images/Game/flechaRoja.png");
    texturaFlechaDiario = LoadTexture("assets/images/Game/flechaIZ.jpg");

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
//   MAPA, ENIGMAS Y JUGADOR
//-----------------------
const float velocidadJugador = 200.0f;
const float velocidadJugadorCorriendo = 400.0f;

struct Tamano {
    int filas;
    int columnas;
};

struct Pos {
    int x, y;
};

struct Puerta {
    Pos pos;            // puerta
    int mapaDestino;    // mapa al que lleva
    Pos llegada;        // donde aparece
};

// NUEVO: Estructura para los enigmas de cada sala
struct Enigma {
    bool existe = false;
    bool resuelto = false;
    Pos pos;
    string pregunta;
    string opciones[3];
    int respuestaCorrecta; // 0, 1 o 2
};

// ACTUALIZADO: Cada mapa ahora controla su propia puerta y su enigma
struct Mapa {
    vector<vector<int>> celdas; // 0=libre, 1=pared, 2=puerta, 6=enigma
    vector<Puerta> puertas;
    bool puertaAbierta = true;
    Enigma enigma;
};

bool mismaPosicion(Pos a, Pos b) {
    return (a.x == b.x && a.y == b.y);
}

Tamano obtenerTamano(const Mapa& mapa) {
    Tamano tamano;
    tamano.filas = (int)mapa.celdas.size();
    tamano.columnas = (int)mapa.celdas[0].size();
    return tamano;
}

Vector2 celdaAPixeles(Pos celda) {
    Vector2 pixeles;
    pixeles.x = (float)(celda.x * tamanoCelda);
    pixeles.y = (float)(celda.y * tamanoCelda);
    return pixeles;
}

//---------------------
// VARIABLES DE ESTADO DEL MAPA Y ENIGMAS
//---------------------
vector<Mapa> listaMapas;
int mapaActual = 0;
Pos jugadorPos = {1, 1};
Vector2 jugadorPixeles = {50, 50};
bool jugadorMoviendose = false;

// NUEVO: Variables de interfaz para el enigma
bool mostrandoEnigma = false;
string mensajeFeedback = "";
float tiempoFeedback = 0.0f;

//---------------------
// MOVIMIENTO Y COMPROBACION
//---------------------
bool moverHaciaObjetivo(Vector2& posicionActual, Vector2 objetivo, float velocidad) {
    float distanciaPorMover = velocidad * GetFrameTime();

    if (posicionActual.x < objetivo.x) {
        posicionActual.x += distanciaPorMover;
        if (posicionActual.x > objetivo.x) posicionActual.x = objetivo.x;
    } else if (posicionActual.x > objetivo.x) {
        posicionActual.x -= distanciaPorMover;
        if (posicionActual.x < objetivo.x) posicionActual.x = objetivo.x;
    }

    if (posicionActual.y < objetivo.y) {
        posicionActual.y += distanciaPorMover;
        if (posicionActual.y > objetivo.y) posicionActual.y = objetivo.y;
    } else if (posicionActual.y > objetivo.y) {
        posicionActual.y -= distanciaPorMover;
        if (posicionActual.y < objetivo.y) posicionActual.y = objetivo.y;
    }

    return (posicionActual.x == objetivo.x && posicionActual.y == objetivo.y);
}

void agregarPuerta(int numeroMapa, Pos posicion, int mapaDestino, Pos llegada) {
    Puerta puerta;
    puerta.pos = posicion;
    puerta.mapaDestino = mapaDestino;
    puerta.llegada = llegada;
    listaMapas[numeroMapa].puertas.push_back(puerta);
}

// Mapas
void MapasJuego() {
    listaMapas.resize(3);

    // MAPA 0: 10 filas x 10 columnas
    listaMapas[0].celdas = {
        {5,1,1,3,1,1,3,1,1,4},
        {5,0,0,0,0,0,0,0,0,4},
        {5,0,1,1,0,0,1,0,0,4},
        {5,0,0,0,6,0,1,0,0,4}, // <-- El '6' en (4, 3) es el pedestal del enigma
        {5,0,1,0,0,0,0,0,0,2}, // puerta en columna 9, fila 4
        {5,0,1,0,1,1,0,1,0,4},
        {5,0,0,0,0,0,0,1,0,4},
        {5,0,1,1,0,0,0,0,0,4},
        {5,0,0,0,0,0,0,0,0,4},
        {5,1,1,1,1,1,1,1,1,4}
    };

    // CONEXION ENIGMA MAPA 0: Bloqueamos la puerta hasta resolverlo
    listaMapas[0].puertaAbierta = false;
    listaMapas[0].enigma = {
        true, false, {4, 3},
        "Tengo agujas pero no coso, tengo numeros pero no cuento. ¿Que soy?",
        {"1) Un reloj", "2) Un cactus", "3) Una brujula"},
        0 // Respuesta correcta: 0 ("1) Un reloj")
    };

    // MAPA 1: 5 filas x 20 columnas
    listaMapas[1].celdas = {
        {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
        {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
        {2,0,0,0,1,0,0,0,0,6,0,1,0,0,0,0,0,0,0,2}, // <-- El '6' en (9, 2) es el enigma
        {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
        {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1}
    };

    // CONEXION ENIGMA MAPA 1: Bloqueamos sus puertas hasta resolverlo
    listaMapas[1].puertaAbierta = false;
    listaMapas[1].enigma = {
        true, false, {9, 2},
        "Cuanto mas quitas, mas grande me vuelvo. ¿Que soy?",
        {"1) Una deuda", "2) Un agujero", "3) El silencio"},
        1 // Respuesta correcta: 1 ("2) Un agujero")
    };

    // MAPA 2: 40 filas x 40 columnas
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

    // Conexiones de puertas entre mapas
    Pos puertaMapa0 = {9, 4};
    Pos llegadaEnMapa1 = {1, 2};
    agregarPuerta(0, puertaMapa0, 1, llegadaEnMapa1);

    Pos puertaMapa1 = {0, 2};
    Pos llegadaEnMapa0 = {8, 4};
    agregarPuerta(1, puertaMapa1, 0, llegadaEnMapa0);

    Pos puertaMapa1_1 = {19, 2};
    Pos llegadaEnMapa2 = {1, 1};
    agregarPuerta(1, puertaMapa1_1, 2, llegadaEnMapa2);

    Pos puertaMapa2 = {0, 1};
    Pos llegadaEnMapa1_1 = {18, 2};
    agregarPuerta(2, puertaMapa2, 1, llegadaEnMapa1_1);
}

// Dice si se puede pisar una celda
bool esTransitable(const Mapa& mapa, Pos posicion, bool puertaAbierta) {
    Tamano tamano = obtenerTamano(mapa);

    if (posicion.x < 0 || posicion.y < 0 ||
        posicion.x >= tamano.columnas || posicion.y >= tamano.filas) {
        return false;
    }

    int valorCelda = mapa.celdas[posicion.y][posicion.x];

    if (valorCelda == 1 || valorCelda == 3 ||
        valorCelda == 4 || valorCelda == 5) {
        return false;
    }
    if (valorCelda == 2 && puertaAbierta == false) { // 2 = puerta cerrada
        return false;
    }
    return true;
}

// Si el jugador esta sobre una puerta, cambia de mapa
void revisarPuerta() {
    Mapa& mapaDondeEstoy = listaMapas[mapaActual];

    for (int indicePuerta = 0; indicePuerta < (int)mapaDondeEstoy.puertas.size(); indicePuerta++) {
        Puerta puertaRevisada = mapaDondeEstoy.puertas[indicePuerta];

        if (mismaPosicion(jugadorPos, puertaRevisada.pos)) {
            mapaActual = puertaRevisada.mapaDestino;
            jugadorPos = puertaRevisada.llegada;

            jugadorPixeles = celdaAPixeles(jugadorPos);
            jugadorMoviendose = false;
            return;
        }
    }
}

void moverJugador() {
    Mapa& mapaDondeEstoy = listaMapas[mapaActual];

    if (jugadorMoviendose == false) {
        Pos posicionNueva = jugadorPos;
        bool seMovioConTeclado = false;

        if (IsKeyDown(KEY_W)) {
            posicionNueva.y -= 1;
            direccionJugador = ARRIBA;
            seMovioConTeclado = true;
        } else if (IsKeyDown(KEY_S)) {
            posicionNueva.y += 1;
            direccionJugador = ABAJO;
            seMovioConTeclado = true;
        } else if (IsKeyDown(KEY_A)) {
            posicionNueva.x -= 1;
            direccionJugador = IZQUIERDA;
            seMovioConTeclado = true;
        } else if (IsKeyDown(KEY_D)) {
            posicionNueva.x += 1;
            direccionJugador = DERECHA;
            seMovioConTeclado = true;
        }

        if (seMovioConTeclado) {
            // CONEXION: Ahora consulta si la puerta de ESTE mapa está abierta
            if (esTransitable(mapaDondeEstoy, posicionNueva, mapaDondeEstoy.puertaAbierta)) {
                jugadorPos = posicionNueva;
                jugadorMoviendose = true;
            }
        }
    }

    if (jugadorMoviendose) {
        Vector2 objetivo = celdaAPixeles(jugadorPos);

        float velocidadActual = velocidadJugador;
        if (IsKeyDown(KEY_LEFT_SHIFT)) {
            velocidadActual = velocidadJugadorCorriendo;
        }

        bool llego = moverHaciaObjetivo(jugadorPixeles, objetivo, velocidadActual);

        if (llego) {
            jugadorMoviendose = false;
            revisarPuerta();
        }

        tiempoFrame += GetFrameTime();
        if (tiempoFrame >= 0.12f) {
            tiempoFrame = 0.0f;
            frameJugador++;
            if (frameJugador > 4) {
                frameJugador = 0;
            }
        }
    }
}

// ---------------------
// FUNCIONES NUEVAS DE ENIGMAS
// ---------------------
bool jugadorCercaDeEnigma() {
    Enigma& e = listaMapas[mapaActual].enigma;
    if (!e.existe || e.resuelto) return false;
    int dx = abs(jugadorPos.x - e.pos.x);
    int dy = abs(jugadorPos.y - e.pos.y);
    return (dx + dy) <= 1; // Encima o a 1 casilla de distancia
}

void manejarEnigma() {
    Enigma& e = listaMapas[mapaActual].enigma;

    if (!mostrandoEnigma && jugadorCercaDeEnigma() && IsKeyPressed(KEY_E)) {
        mostrandoEnigma = true;
        mensajeFeedback = "";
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
                listaMapas[mapaActual].puertaAbierta = true; // ¡Abre la puerta!
                mostrandoEnigma = false;
                mensajeFeedback = "¡Enigma resuelto! La puerta se ha abierto.";
                tiempoFeedback = 3.0f;
            } else {
                mensajeFeedback = "Respuesta incorrecta. Intenta de nuevo.";
                tiempoFeedback = 2.0f;
            }
        }
    }
}

void dibujarUIEnigma() {
    if (!mostrandoEnigma && jugadorCercaDeEnigma()) {
        DrawRectangle(GetScreenWidth() / 2 - 180, GetScreenHeight() - 100, 360, 40, Fade(BLACK, 0.8f));
        DrawText("Presiona [E] para examinar el enigma", GetScreenWidth() / 2 - 165, GetScreenHeight() - 90, 18, YELLOW);
    }

    if (tiempoFeedback > 0.0f) {
        tiempoFeedback -= GetFrameTime();
        Color colorTexto = listaMapas[mapaActual].enigma.resuelto ? GREEN : RED;
        DrawRectangle(GetScreenWidth() / 2 - 220, 40, 440, 45, Fade(BLACK, 0.85f));
        DrawText(mensajeFeedback.c_str(), GetScreenWidth() / 2 - 200, 52, 20, colorTexto);
    }

    if (mostrandoEnigma) {
        Enigma& e = listaMapas[mapaActual].enigma;
        int anchoCaja = 760, altoCaja = 300;
        int x = (GetScreenWidth() - anchoCaja) / 2;
        int y = (GetScreenHeight() - altoCaja) / 2;

        DrawRectangle(x, y, anchoCaja, altoCaja, Fade(DARKBLUE, 0.95f));
        DrawRectangleLinesEx({(float)x, (float)y, (float)anchoCaja, (float)altoCaja}, 3, GOLD);

        DrawText("ENIGMA DE LA SALA", x + 20, y + 20, 24, GOLD);
        DrawText(e.pregunta.c_str(), x + 20, y + 65, 20, WHITE);

        for (int i = 0; i < 3; i++) {
            DrawText(e.opciones[i].c_str(), x + 40, y + 125 + (i * 35), 22, LIGHTGRAY);
        }
        DrawText("Presiona [1], [2] o [3] para responder  |  [Q] para salir", x + 20, y + 255, 16, GRAY);
    }
}

void dibujarMapa() {
    Mapa& mapaDondeEstoy = listaMapas[mapaActual];
    Tamano tamano = obtenerTamano(mapaDondeEstoy);

    for (int fila = 0; fila < tamano.filas; fila++) {
        for (int columna = 0; columna < tamano.columnas; columna++) {
            int valorCelda = mapaDondeEstoy.celdas[fila][columna];

            Texture2D textura = texturaPiso;
            if (valorCelda == 1) {
                textura = texturaPared;
            } else if (valorCelda == 3) {
                textura = texturaPared2;
            } else if (valorCelda == 2) {
                textura = texturaPuerta;
            } else if (valorCelda == 4) {
                textura = texturaz;
            } else if (valorCelda == 5) {
                textura = texturad;
            }

            Rectangle origen = {0, 0, (float)textura.width, (float)textura.height};
            Rectangle destino = {
                (float)(columna * tamanoCelda),
                (float)(fila * tamanoCelda),
                (float)tamanoCelda,
                (float)tamanoCelda
            };

            // Si la puerta esta cerrada, la tintamos ligeramente de rojo para que se note bloqueada
            Color tinte = WHITE;
            if (valorCelda == 2 && !mapaDondeEstoy.puertaAbierta) {
                tinte = RED;
            }

            DrawTexturePro(textura, origen, destino, {0, 0}, 0.0f, tinte);

            // CONEXION: Dibujar el pedestal del enigma si la celda es 6
            if (valorCelda == 6) {
                Color colorPedestal = mapaDondeEstoy.enigma.resuelto ? DARKGREEN : GOLD;
                DrawRectangle(columna * tamanoCelda + 20, fila * tamanoCelda + 20, 40, 40, colorPedestal);
                DrawText("?", columna * tamanoCelda + 34, fila * tamanoCelda + 26, 28, BLACK);
            }
        }
    }
}

void dibujarJugador() {
    Vector2 posicionDibujo = jugadorPixeles;
    Texture2D textura = DOWN6;
    bool voltear = false;

    if (direccionJugador == ABAJO) {
        textura = DOWN6;
        if (jugadorMoviendose) {
            if (frameJugador == 0) textura = DOWN1;
            if (frameJugador == 1) textura = DOWN2;
            if (frameJugador == 2) textura = DOWN3;
            if (frameJugador == 3) textura = DOWN4;
            if (frameJugador == 4) textura = DOWN5;
        }
    }
    if (direccionJugador == ARRIBA) {
        textura = UP6;
        if (jugadorMoviendose) {
            if (frameJugador == 0) textura = UP1;
            if (frameJugador == 1) textura = UP2;
            if (frameJugador == 2) textura = UP3;
            if (frameJugador == 3) textura = UP4;
            if (frameJugador == 4) textura = UP5;
        }
    }
    if (direccionJugador == DERECHA || direccionJugador == IZQUIERDA) {
        textura = LF6;
        if (jugadorMoviendose) {
            if (frameJugador == 0) textura = LF1;
            if (frameJugador == 1) textura = LF2;
            if (frameJugador == 2) textura = LF3;
            if (frameJugador == 3) textura = LF4;
            if (frameJugador == 4) textura = LF5;
        }
        if (direccionJugador == IZQUIERDA) {
            voltear = true;
        }
    }

    float ancho = (float)textura.width;
    float alto  = (float)textura.height;

    Rectangle origen = {0, 0, ancho, alto};
    if (voltear) {
        origen.width = -ancho;
    }

    Rectangle destino = {
        posicionDibujo.x,
        posicionDibujo.y,
        ancho * 2.5f,
        alto * 2.5f
    };

    DrawTexturePro(textura, origen, destino, {0, 0}, 0.0f, WHITE);
}

void dibujarEscena() {
    ClearBackground(BLACK);

    camara.target.x = jugadorPixeles.x + tamanoCelda / 2.0f;
    camara.target.y = jugadorPixeles.y + tamanoCelda / 2.0f;
    camara.offset.x = GetScreenWidth() / 2.0f;
    camara.offset.y = GetScreenHeight() / 2.0f;

    BeginMode2D(camara);
        dibujarMapa();
        dibujarJugador();
    EndMode2D();
}

void mapa() {
    ClearBackground(BLACK);
    manejarEnigma();
    if (!mostrandoEnigma && !diarioAbierto){
        moverJugador();
    }

    dibujarEscena();
    dibujarUIEnigma();
}

int main() {
    int ancho = GetMonitorWidth(0);
    int alto = GetMonitorHeight(0);

    InitWindow(ancho, alto, "MANSION DE LOS ENIGMAS");
    CargarTexturas();
    SetTargetFPS(60);
    SetExitKey(KEY_NULL);

    Pantalla PantallaActual = JUEGO;

    MapasJuego();
    jugadorPixeles = celdaAPixeles(jugadorPos);

    camara.zoom = 1.0f;
    camara.rotation = 0.0f;

    while (!WindowShouldClose()) {

        codex[0].desbloqueado = true;
        codex[1].desbloqueado = true;
    
        if (IsKeyPressed(KEY_F11)) {
            ToggleFullscreen();
        }
        if (IsKeyPressed(KEY_F4)) {
            CloseWindow();
        }
        BeginDrawing();
        switch (PantallaActual) {
            case CARGA:
                progreso++;
                if (progreso >= 100) {
                    PantallaActual = MENU;
                }
                pantallaCarga(progreso);
                break;

            case MENU:
                PantallaActual = pantallaMenu();
                break;

            case JUEGO:

                if (IsKeyPressed(KEY_ESCAPE)) {
                    pausado = !pausado;
                }

                if (!pausado) {
                    mapa();
                    validarDiario();

                } else {
                    dibujarEscena();
                    DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Fade(BLACK, 0.5f));
                    DrawText("PAUSA", GetScreenWidth() / 2 - 80, GetScreenHeight() / 2 - 100, 40, WHITE);
                    DrawText("ESC - Continuar", GetScreenWidth() / 2 - 120, GetScreenHeight() / 2, 30, WHITE);
                }
                break;
        }
        EndDrawing();
    }
    CloseWindow();
    return 0;
}