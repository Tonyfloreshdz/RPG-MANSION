//========= INCLUDE ==========
#include <iostream>
#include <raylib.h>
#include <vector>
#include <string>
#include <cmath>        //Diario Animacion
#include <fstream>      //Guardado.txt
#include <sstream>      //Diario Leer Notas
#include <cstdio>       //Remover Archivo Guardado.txt
#include <algorithm>
#include <queue>

#include <cstdlib>      //EJECUTABLE AppImage
#ifdef __linux__        
#include <sys/stat.h>
#endif                  //FIN EJECUTABLE

using namespace std;

//========= CONSTANTES ==========
const int tamanoCelda = 80; // 80x80 pix
const float velocidadJugador = 200.0f;
const float velocidadJugadorCorriendo = 400.0f;
string archivoGuardado = "guardado.txt";
// [PARTE DE ISAI]: Se amplía numSalas a 11 para incluir la nueva sala tras el Laberinto Oscuro
const int numSalas = 11; 
const int versionGuardado = 5;

//========= ENUMS ==========
enum Pantalla {
    CARGA,
    MENU,
    ELEGIRPERSONAJE,
    JUEGO,
    SALIR,
    PAUSA,
    GAMEOVER,
    NEWGAME,
    CONTINUE,
    FINALBUENO
};

enum Direccion {
    NINGUNA,
    ARRIBA,
    ABAJO,
    IZQUIERDA,
    DERECHA
};

//========= STRUCTS ==========
struct JUGADOR {
    int x;
    int y;
    float vida;
    float vidaMax;
};

struct Tamano {
    int filas;
    int columnas;
};

struct Pos {
    int x, y;
};

struct Puerta {
    Pos pos;
    int mapaDestino;
    Pos llegada;
};

struct Enigma {
    bool existe = false;
    bool resuelto = false;
    Pos pos;
    string pregunta;
    string opciones[4];
    int respuestaCorrecta;
    int salaPuerta = -1;
    Pos puertaAbre = {-1, -1};
};

struct Mapa {
    string nombre;
    vector<vector<int>> celdas;
    vector<vector<int>> capa2;
    Enigma enigma;
    int danoEnSala = 0;
    bool visitada = false;
};

struct CodexNotas {
    string tituloC;
    string texto;
    bool desbloqueado;
};

struct items {
    string nombre;
    string descripcion;
    Texture2D icono;
    int prioridad;
};

struct compararPrioridad {
    bool operator()(const items& a, const items& b) const {
        return a.prioridad < b.prioridad;
    }
};

struct objetoMapa {
    items objeto;
    int mapa;
    Pos posicion;
    bool recogido;
};

struct NodoDialogos {
    string hablante;
    string texto;
    string OpcionIZ;
    string OpcionDE;
    NodoDialogos* izquierdo;
    NodoDialogos* derech;
};

struct NPC {
    int id;
    string nombre;
    Texture2D sprite;
    Texture2D retrato;
    int mapa;
    Pos posicion;
    vector<string> dialogos;
    NodoDialogos* raizDialogo = nullptr;
};

struct EstadoPuerta {
    int sala;
    Pos pos;
    bool bloqueada;
};

struct PuertaLlave {
    int mapa;
    Pos posicion;
    string llaveN;
    Texture2D simbolo;
};

bool habitacionesAbiertas[4] = { false, false, false, false };
bool ValidarFinalBueno();
bool finalBueno = false;
vector<PuertaLlave> puertasllaves;

NodoDialogos* crearNodo(string hablante, string texto, string OpcionIZ = "", string OpcionDE = "") {
    NodoDialogos* nuevo = new NodoDialogos;
    nuevo->hablante = hablante;
    nuevo->texto = texto;
    nuevo->OpcionIZ = OpcionIZ;
    nuevo->OpcionDE = OpcionDE;
    nuevo->izquierdo = nullptr;
    nuevo->derech = nullptr;
    return nuevo;
}

struct TablaPuertas {
    vector<EstadoPuerta> cubetas[10];
};

struct NotasTxt {
    string titulo;
    string texto;
    bool desbloqueado;
};

struct notaMapa {
    int idNota;
    int mapa;
    Pos posicion;
    bool recogido = false;
};

struct DatosGuardado {
    int version;
    float vida;
    int mapa;
    int x, y;
    int direccion;
    int enigmaResuelto[numSalas];
    int visitada[numSalas];
    int personaje;
    int llaves[4];
};

// =========================================================================
// [PARTE DE ISAI]: ESTRUCTURA PARA NOTAS CON PISTAS EN EL MUNDO
// =========================================================================
struct NotaPistaMundo {
    int sala;
    Pos pos;
    string titulo;
    string contenido;
};

//========= CLASES ==========
class Trampas {
protected:
    Pos pos_T;
    float dano_T;
    int frameactual_T;
    float tiempoframe_T;
    float duracionframe_T;
    vector<Texture2D> frames_T;
    Sound sonido_T;
    bool tieneSonido_T = false;
    bool activadoAntes_T = false;
    bool seActivo_T = false;
public:
    Trampas(Pos, float, int, float, float, vector<Texture2D>);
    virtual ~Trampas() {};
    virtual void ActualizarAnimacion();
    virtual bool Activado() const;
    float Getdano() const { return dano_T; }
    Texture2D GetTextura() const { return frames_T[frameactual_T]; }
    Pos GetPos() const { return pos_T; }
    void SetSonido(Sound s) { sonido_T = s; tieneSonido_T = true; }
    bool SeActivoAhora() const { return seActivo_T; }
    void ReproducirSonido() const { if (tieneSonido_T) PlaySound(sonido_T); }
};

class Pinchos : public Trampas {
public:
    Pinchos(vector<Texture2D> fr)
        : Trampas(Pos{0, 0}, 1.0f, 0, 0.0f, 0.4f, fr) {}
    bool Activado() const override { return frameactual_T >= 3; }
};

class Acido : public Trampas {
public:
    Acido(vector<Texture2D> fr)
        : Trampas(Pos{0, 0}, 0.5f, 0, 0.0f, 0.4f, fr) {}
    bool Activado() const override { return frameactual_T >= 0; }
};

class Mimic : public Trampas {
private:
    bool despierto_m = false;
public:
    Mimic(vector<Texture2D> fr)
        : Trampas(Pos{0, 0}, 3.0f, 0, 0.0f, 1.0f, fr) {}

    void Despertar_m() { despierto_m = true; }
    bool Despierto_m() const { return despierto_m; }
    void Reiniciar_m() {
        despierto_m = false;
        frameactual_T = 0;
        tiempoframe_T = 0.0f;
    }

    void ActualizarAnimacion() override {
        if (!despierto_m || frames_T.empty()) return;
        tiempoframe_T += GetFrameTime();
        if (tiempoframe_T >= duracionframe_T && frameactual_T < (int)frames_T.size() - 1) {
            tiempoframe_T = 0.0f;
            frameactual_T++;
        }
    }

    bool Activado() const override {
        return despierto_m && !frames_T.empty() && frameactual_T >= (int)frames_T.size() - 1;
    }
};

class Panel {
private:
    int sala;
    Pos pos;
    string codigo;
    int salaPuerta;
    Pos puertaAbre;
    string pin = "";
    bool abierto = false;
public:
    Panel(int s, Pos p, string c, int sp, Pos pa)
        : sala(s), pos(p), codigo(c), salaPuerta(sp), puertaAbre(pa) {}
    bool Abierto() const { return abierto; }
    bool Cerca() const;
    void Actualizar();
    void Dibujar();

    int GetSala() const { return sala; }
    Pos GetPos() const { return pos; }
    int GetSalaPuerta() const { return salaPuerta; }
    Pos GetPuertaAbre() const { return puertaAbre; }
};

// =========================================================================
// [PARTE DE ISAI]: CLASE PALANCAS IZQ/DER SIN REINICIO AUTOMATICO
// =========================================================================
struct PalancaUnidad {
    Pos pos;
    bool haciaDerecha;      // false = IZQ, true = DER
    bool solucionDerecha;   // Posicion correcta requerida
};

class PalancasEnigma {
private:
    int sala;
    int salaPuerta;
    Pos puertaAbre;
    vector<PalancaUnidad> palancas;
    bool resuelto = false;
public:
    PalancasEnigma(int s, int sp, Pos pa, vector<PalancaUnidad> lista)
        : sala(s), salaPuerta(sp), puertaAbre(pa), palancas(lista) {}

    int GetSala() const { return sala; }
    bool Resuelto() const { return resuelto; }
    void Actualizar();
    void DibujarMundo(Texture2D texPalanca);
    void DibujarUI();
};

// =========================================================================
// [PARTE DE ISAI]: CLASE 4 ALTARES DE COLORES CON SUS LLAVES
// =========================================================================
struct AltarColorUnidad {
    string nombreColor;
    Color color;
    Pos posLlave;
    Pos posAltar;
    bool llaveRecogida = false;
    bool colocada = false;
};

class AltaresColores {
private:
    int sala;
    int salaPuerta;
    Pos puertaAbre;
    vector<AltarColorUnidad> altares;
    bool resuelto = false;
public:
    AltaresColores(int s, int sp, Pos pa, vector<AltarColorUnidad> lista)
        : sala(s), salaPuerta(sp), puertaAbre(pa), altares(lista) {}

    int GetSala() const { return sala; }
    bool Resuelto() const { return resuelto; }
    void Actualizar();
    void DibujarMundo();
    void DibujarUI();
};

//========= VARIABLES GLOBALES ==========
int npcActual = 0;
Camera2D camara = { 0 };
int personajeSeleccionado = 0;
int progreso = 0;
float progresoReal = 0.0f;
bool pausado = false;
bool diarioAbierto = false;
bool cerrando = false;
float animDiario = 0.0f;
float animentrada = 0.0f;
float tiempoNombre = 0.0f;

string prota = " ";
JUGADOR jugador = {1, 1, 3.0f, 3.0f};
Pos jugadorPos = {1, 1};
Vector2 jugadorPixeles = {50, 50};
bool jugadorMoviendose = false;
Direccion direccionJugador = NINGUNA;
float invulnerable = 0.0f;
int frameJugador = 0;
float tiempoFrame = 0.0f;

vector<Mapa> listaMapas;
vector<vector<Puerta>> grafo;
int mapaActual = 0;
int salaAnterior = -1;
TablaPuertas tablaPuertas;

Pinchos trampaPinchos(vector<Texture2D>{});
Acido trampaAcido(vector<Texture2D>{});
Mimic trampaMimic(vector<Texture2D>{});

bool mostrandoEnigma = false;
bool conversacionActiva = false;
string mensajeFeedback = "";
float tiempoFeedback = 0.0f;
string mensajellave = "";
float tiempoMensajeLlave = 0.0f;
Color colorMensaje = RAYWHITE;
void MensajeLlave(const string& texto, Color color);
void dibujarMensajeLlave();

int seccionA = 0;
float animFlecha[4] = {1.0f, 0.0f, 0.0f, 0.0f};
float animCerrar = 0.0f;
int paginaCodex = 0;
int paginaNotas = 0;

void InicializarNPCs(int personajeSeleccionado);
void dibujarNPCs();
void detectarNPC();
void Dialogos(Texture2D retrato, const string& nombre, const string& texto);
vector<objetoMapa> objetosMapa;
vector<NPC> npcs;
NPC* npcCercano = nullptr;
int lineaDialogo = 0;

vector<CodexNotas> codex = {
    {"INTRODUCCIÓN", "assets/codex/prueba.txt", true},
    {"MECANICAS 1/3", "assets/codex/nota1.txt", true},
    {"MECANICAS 2/3", "assets/codex/nota2.txt", true},
    {"MECANICAS 3/3", "assets/codex/nota3.txt", true}
};

vector<NotasTxt> notas = {
    {"NOTAS DE HENRY", "assets/notas/henry.txt", true},
    {"NOTAS DE FATIMA", "assets/notas/fatima.txt", true},
    {"NOTAS DE MARK", "assets/notas/mark.txt", true},
    {"NOTAS DE DUSHYA", "assets/notas/dushya.txt", true}
};

vector<notaMapa> notasmapa;
vector<Texture2D> FondosMenu {};
float opacidadFondo = 0.0f;
bool cambiandoFondo = false;
bool oscureciendoFondo = true;
int fondoMenuActual = 0;
float tiempoFondoMenu = 0.0f;
const float duracionFondoMenu = 3.0f;

NodoDialogos* nodoActual = nullptr;
int opcionDialogo = 0;
bool eligiendoRespuesta = false;

vector<Panel> paneles;

// =========================================================================
// [PARTE DE ISAI]: CONTENEDORES GLOBALES DE ENIGMAS Y NOTAS CON PISTAS
// =========================================================================
vector<PalancasEnigma> enigmasPalancas;
vector<AltaresColores> enigmasAltares;
vector<NotaPistaMundo> notasPistasMundo;
int notaPistaAbierta = -1;

//========= PROTOTIPOS ==========
bool mismaPosicion(Pos a, Pos b);
Tamano obtenerTamano(const Mapa& mapa);
Vector2 celdaAPixeles(Pos celda);
void CargarTexturas();
void CargarSonidos();
void LiberarSonidos();
void MapasJuego();
void Capasjuego();
void puerta(int origen, Pos celda, int destino, Pos llegada);
bool esTransitable(const Mapa& mapa, Pos posicion);
void revisarPuerta();
int buscarPuerta(int sala, Pos pos);
void revisarTrampas();
int hashPuerta(int sala, Pos p);
void bloquearPuerta(int sala, Pos pos);
void desbloquearPuerta(int sala, Pos pos);
bool puertaBloqueada(int sala, Pos pos);
void inicializarPuertasLlaves();
bool moverHaciaObjetivo(Vector2& posicionActual, Vector2 objetivo, float velocidad);
void moverJugador();
void QuitarVida(float cantidad);
void Curar(float cantidad);
bool jugadorCercaDeEnigma();
void manejarEnigma();
void dibujarUIEnigma();
void dibujarSimbolos();
bool validarLlave(const string& nombreLlave);
void dibujarMapa(const vector<vector<int>>& matriz);
void dibujarJugador();
void dibujarObjetos();
void InicializarObjetos();
void dibujarOscuridad();
void dibujarEscena();
void Vida();
void actualizarNombreSala();
void dibujarNombreSala();
string LeerNota(const string& ruta);
void Codex(Rectangle dstDiario);
void Inventario(Rectangle dstDiario);
void Notas(Rectangle dstDiario);
void inicializarNotas();
Rectangle DistDiario(float& animentrada, float& fo);
void animacionDiario(Texture2D texturaDiario, float& animentrada);
void Diario(float& animentrada);
void validarDiario();
void iniciarConversacion(NPC& npc);
void manejarArbolDialogos();
void Opciones();
void liberarArbol(NodoDialogos* nodo);
void actualizarDialogos();
void conversacion();
void pantallaCarga(int progreso);
Pantalla pantallaMenu();
Pantalla SeleccionPersonaje();
void TexturasJugadores(int personajeSeleccionado);
void mapa();
void GameOver();
bool jugadorCercaDeMimic_m();
void manejarMimic();
void dibujarUIMimic();
void guardarPartida();
bool cargarPartida();
void ReproducirVideo(const char* carpeta, int total, float fps);
bool panelAbierto();
void manejarPaneles();
void dibujarPanelesMundo();
void dibujarUIPaneles();

// [PARTE DE ISAI]: Prototipos del gestor de palancas, altares y notas
void manejarEnigmasIsai();
void dibujarEnigmasIsaiMundo();
void dibujarEnigmasIsaiUI();

//========== RECURSOS ========
Sound CAIDAVID;
Texture2D framesCarga[6];
Sound sonidoPuerta, sonidoCorrer, sonidoCaminar, sonidoSpikes, sonidorobloc, sonidoPagina;
Music musicaFondo;
Texture2D texturaJugador1, texturaJugador2;
Texture2D NPCsprite, texturaRetrato, retratoProta, texturaPlay;
Texture2D texturaPared, texturaPared2, texturaz, texturad, texturaPiso, texturaPuerta;
Texture2D texturaPalanca; // [PARTE DE ISAI]: Textura opcional para sprite de palanca
Texture2D texturaDiario, texturaSlot, texturaFlechaBlanca, texturaFlechaRoja, texturaFlechaDiario, texturaCursor, texturaNota;
Texture2D CamaA, CamaA_A, CamaA_R, CamaB, CamaB_A, CamaB_R, V;
Texture2D Pdr, Piz, D1, D2, D3, Col;
Texture2D Hrt_empty, Hrt_full, Hrt_half;
Texture2D DOWN1, DOWN2, DOWN3, DOWN4, DOWN5, DOWN6;
Texture2D LF1, LF2, LF3, LF4, LF5, LF6;
Texture2D UP1, UP2, UP3, UP4, UP5, UP6;
Texture2D spikes_0, spikes_1, spikes_2, spikes_3;
Texture2D acid1, acid2, acid3, acid4;
Texture2D mimic1, mimic2, mimic3;
Font fuenteDiario, fuenteNotas, fuenteDialogos;
Texture2D simboloCorazon, simboloDiamante, simboloTrebol, simboloPica;
items llaveC, llaveD, llaveT, llaveP;

int main() {
    int ancho = GetMonitorWidth(0);
    int alto = GetMonitorHeight(0);

    ChangeDirectory(GetApplicationDirectory());

#ifdef __linux__
    const char* home = getenv("HOME");
    if (home) {
        string carpetaGuardado = string(home) + "/.local/share/MansionEnigmas";
        mkdir(carpetaGuardado.c_str(), 0755);
        archivoGuardado = carpetaGuardado + "/guardado.txt";
    }
#endif

    InitWindow(ancho, alto, "ENIGMAS MANOR");

    Image icono = LoadImage("assets/images/icono.png");
    if (icono.data != nullptr) {
        SetWindowIcon(icono);
        UnloadImage(icono);
    }

    InitAudioDevice();
    CargarSonidos();
    CargarTexturas();
    for (int i = 0; i < 6; i++) {
        framesCarga[i] = LoadTexture(TextFormat("assets/images/Game/Jugador/Run%d.png", 13 + i));
    }
    SetTargetFPS(60);
    SetExitKey(KEY_NULL);

    Pantalla PantallaActual = MENU;

    MapasJuego();
    Capasjuego();
    inicializarPuertasLlaves();
    InicializarObjetos();

    listaMapas[0].visitada = true;
    jugadorPixeles = celdaAPixeles(jugadorPos);

    camara.zoom = 1.0f;
    camara.rotation = 0.0f;

    trampaPinchos = Pinchos(vector<Texture2D>{spikes_0, spikes_1, spikes_2, spikes_3});
    trampaPinchos.SetSonido(sonidoSpikes);
    trampaAcido = Acido(vector<Texture2D>{acid1, acid2, acid3, acid4});
    trampaMimic = Mimic(vector<Texture2D>{mimic1, mimic2, mimic3, mimic3});

    musicaFondo = LoadMusicStream("assets/sounds/ajio.mp3");
    musicaFondo.looping = true;
    SetMusicVolume(musicaFondo, 0.5f);
    PlayMusicStream(musicaFondo);

    while (!WindowShouldClose()) {
        HideCursor();
        Vector2 mouse = GetMousePosition();
        codex[0].desbloqueado = true;
        codex[1].desbloqueado = true;
        UpdateMusicStream(musicaFondo);
        if (IsKeyPressed(KEY_F11)) ToggleFullscreen();
        if (IsKeyPressed(KEY_F4)) CloseWindow();
        if (PantallaActual == SALIR) break;

        BeginDrawing();
        switch (PantallaActual) {
            case CARGA:
                progresoReal += GetFrameTime() * 10.0f;
                progreso = (int)progresoReal;
                if (progreso >= 100) {
                    progreso = 100;
                    PantallaActual = MENU;
                }
                pantallaCarga(progreso);
                break;

            case MENU:
                PantallaActual = pantallaMenu();
                DrawTexture(texturaCursor, (int)mouse.x, (int)mouse.y, WHITE);
                break;

            case ELEGIRPERSONAJE:
                PantallaActual = SeleccionPersonaje();
                DrawTexture(texturaCursor, (int)mouse.x, (int)mouse.y, WHITE);
                break;

            case JUEGO:
                if (IsKeyPressed(KEY_ESCAPE)) {
                    pausado = !pausado;
                    if (pausado) guardarPartida();
                }
                if (!pausado) {
                    mapa();
                    if (jugador.vida <= 0) {
                        remove(archivoGuardado.c_str());
                        EndDrawing();
                        PlaySound(CAIDAVID);
                        ReproducirVideo("assets/Media/caida", 121, 24);
                        BeginDrawing();
                        PantallaActual = GAMEOVER;
                    }
                } else {
                    dibujarEscena();
                    dibujarOscuridad();
                    DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Fade(BLACK, 0.5f));
                    DrawText("PAUSA", GetScreenWidth() / 2 - 80, GetScreenHeight() / 2 - 100, 40, WHITE);
                    DrawText("ESC - Continuar", GetScreenWidth() / 2 - 120, GetScreenHeight() / 2, 30, WHITE);
                }
                break;

            case GAMEOVER:
                ClearBackground(BLACK);
                DrawText("GAME OVER", GetScreenWidth() / 2 - 150, GetScreenHeight() / 2 - 80, 60, RED);
                DrawText("Presiona [Enter] para reintentar", GetScreenWidth() / 2 - 230, GetScreenHeight() / 2 + 10, 30, WHITE);
                if (IsKeyPressed(KEY_ENTER)) {
                    GameOver();
                    PantallaActual = JUEGO;
                }
                break;

            default:
                break;
        }

        DrawTexture(texturaCursor, (int)mouse.x, (int)mouse.y, WHITE);
        EndDrawing();
    }

    guardarPartida();

    for (auto& npc : npcs) {
        liberarArbol(npc.raizDialogo);
        UnloadTexture(npc.sprite);
        UnloadTexture(npc.retrato);
    }
    npcs.clear();
    LiberarSonidos();
    UnloadTexture(texturaPlay);
    if (texturaPalanca.id > 0) UnloadTexture(texturaPalanca); // [PARTE DE ISAI]: Liberacion textura palanca
    for (Texture2D& t : FondosMenu) UnloadTexture(t);
    UnloadMusicStream(musicaFondo);
    for (int i = 0; i < 6; i++) UnloadTexture(framesCarga[i]);
    CloseAudioDevice();
    CloseWindow();
    return 0;
}

//UTILIDAD
bool mismaPosicion(Pos a, Pos b) { return (a.x == b.x && a.y == b.y); }
Tamano obtenerTamano(const Mapa& mapa) { return {(int)mapa.celdas.size(), (int)mapa.celdas[0].size()}; }
Vector2 celdaAPixeles(Pos celda) { return {(float)(celda.x * tamanoCelda), (float)(celda.y * tamanoCelda)}; }

void TexturasJugadores(int personajeSeleccionado) {
    if (personajeSeleccionado == 1) {
        prota = "MADISON";
        retratoProta = LoadTexture("assets/images/Game/Jugador/Run3.png");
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
    if (personajeSeleccionado == 2) {
        prota = "LUCIO";
        retratoProta = LoadTexture("assets/images/Game/Jugador2/n3.png");
        DOWN1 = LoadTexture("assets/images/Game/Jugador2/n1.png");
        DOWN2 = LoadTexture("assets/images/Game/Jugador2/n2.png");
        DOWN3 = LoadTexture("assets/images/Game/Jugador2/n3.png");
        DOWN4 = LoadTexture("assets/images/Game/Jugador2/n4.png");
        DOWN5 = LoadTexture("assets/images/Game/Jugador2/n5.png");
        DOWN6 = LoadTexture("assets/images/Game/Jugador2/n6.png");
        LF1 = LoadTexture("assets/images/Game/Jugador2/n7.png");
        LF2 = LoadTexture("assets/images/Game/Jugador2/n8.png");
        LF3 = LoadTexture("assets/images/Game/Jugador2/n9.png");
        LF4 = LoadTexture("assets/images/Game/Jugador2/n10.png");
        LF5 = LoadTexture("assets/images/Game/Jugador2/n11.png");
        LF6 = LoadTexture("assets/images/Game/Jugador2/n12.png");
        UP1 = LoadTexture("assets/images/Game/Jugador2/n13.png");
        UP2 = LoadTexture("assets/images/Game/Jugador2/n14.png");
        UP3 = LoadTexture("assets/images/Game/Jugador2/n15.png");
        UP4 = LoadTexture("assets/images/Game/Jugador2/n16.png");
        UP5 = LoadTexture("assets/images/Game/Jugador2/n17.png");
        UP6 = LoadTexture("assets/images/Game/Jugador2/n18.png");
    }
}

void CargarTexturas() {
    texturaJugador1 = LoadTexture("assets/images/Game/Jugador/Run3.png");
    texturaJugador2 = LoadTexture("assets/images/Game/Jugador2/n3.png");
    texturaPared = LoadTexture("assets/images/Game/Pared.png");
    texturaPared2 = LoadTexture("assets/images/Game/Pared2.png");
    texturaPiso = LoadTexture("assets/images/Game/Piso.png");
    texturaPuerta = LoadTexture("assets/images/Game/Puerta.png");
    // [PARTE DE ISAI]: Carga segura de sprite de palanca si existe en assets
    if (FileExists("assets/images/Game/Palanca.png")) {
        texturaPalanca = LoadTexture("assets/images/Game/Palanca.png");
    }
    texturaDiario = LoadTexture("assets/images/Game/Diario.png");
    texturaFlechaBlanca = LoadTexture("assets/images/Game/flechaBlanca.png");
    texturaFlechaRoja = LoadTexture("assets/images/Game/flechaRoja.png");
    texturaFlechaDiario = LoadTexture("assets/images/Game/flechaIZ.png");
    texturaSlot = LoadTexture("assets/images/Game/slot.png");
    texturaCursor = LoadTexture("assets/images/Game/cursor.png");
    CamaA = LoadTexture("assets/images/Game/Interiores/CamA.png");
    CamaA_A = LoadTexture("assets/images/Game/Interiores/CamA_A.png");
    CamaA_R = LoadTexture("assets/images/Game/Interiores/CamA_R.png");
    CamaB = LoadTexture("assets/images/Game/Interiores/CamB.png");
    CamaB_A = LoadTexture("assets/images/Game/Interiores/CamB_A.png");
    CamaB_R = LoadTexture("assets/images/Game/Interiores/CamB_R.png");
    V = LoadTexture("assets/images/Game/Interiores/Ventana.png");

    Piz = LoadTexture("assets/images/Game/PI.png");
    Pdr = LoadTexture("assets/images/Game/PD.png");

    texturaz = LoadTexture("assets/images/Game/Izq.png");
    texturad = LoadTexture("assets/images/Game/Der.png");
    texturaPlay = LoadTexture("assets/images/Menu/play.png");

    D1 = LoadTexture("assets/images/Game/D1.png");
    D2 = LoadTexture("assets/images/Game/D2.png");
    D3 = LoadTexture("assets/images/Game/D3.png");
    Col = LoadTexture("assets/images/Game/Col.png");

    Hrt_empty = LoadTexture("assets/images/Game/hrt_empty.png");
    Hrt_full = LoadTexture("assets/images/Game/hrt_full.png");
    Hrt_half = LoadTexture("assets/images/Game/hrt_half.png");

    spikes_0 = LoadTexture("assets/images/Game/spikes_0.png");
    spikes_1 = LoadTexture("assets/images/Game/spikes_1.png");
    spikes_2 = LoadTexture("assets/images/Game/spikes_2.png");
    spikes_3 = LoadTexture("assets/images/Game/spikes_3.png");

    acid1 = LoadTexture("assets/images/Game/acid1.png");
    acid2 = LoadTexture("assets/images/Game/acid2.png");
    acid3 = LoadTexture("assets/images/Game/acid3.png");
    acid4 = LoadTexture("assets/images/Game/acid4.png");

    mimic1 = LoadTexture("assets/images/Game/mimic1.png");
    mimic2 = LoadTexture("assets/images/Game/mimic2.png");
    mimic3 = LoadTexture("assets/images/Game/mimic3.png");

    fuenteDiario = LoadFontEx("assets/Media/TELETYPE1945-1985.ttf", 48, 0, 0);
    fuenteNotas = LoadFontEx("assets/Media/DK Crayon Crumble.ttf", 20, 0, 0);
    fuenteDialogos = LoadFontEx("assets/Media/ELEGANT TYPEWRITER Regular.ttf", 20, 0, 0);
    llaveC = {"Llave de corazon", "Una llave en forma de corazon", LoadTexture("assets/images/Game/llave1.png"), 100};
    llaveD = {"Llave de diamante", "Una llave en forma de diamante", LoadTexture("assets/images/Game/llave2.png"), 80};
    llaveT = {"llave de trevol", "Una llave en forma de trevol", LoadTexture("assets/images/Game/llave3.png"), 60};
    llaveP = {"llave de pico", "Una llave en forma de pico", LoadTexture("assets/images/Game/llave4.png"), 40};
    simboloCorazon = LoadTexture("assets/images/Game/simboloCorazon.png");
    simboloDiamante = LoadTexture("assets/images/Game/simboloDiamante.png");
    simboloTrebol = LoadTexture("assets/images/Game/simboloTrebol.png");
    simboloPica = LoadTexture("assets/images/Game/simboloPica.png");

    FondosMenu.push_back(LoadTexture("assets/images/Game/menu_Ty.png"));
    FondosMenu.push_back(LoadTexture("assets/images/Game/menu_Tz.png"));
    FondosMenu.push_back(LoadTexture("assets/images/Game/menu_Tx.png"));
}

void CargarSonidos() {
    sonidoPuerta = LoadSound("assets/sounds/Door.mp3");
    sonidoCorrer = LoadSound("assets/sounds/run.mp3");
    sonidoCaminar = LoadSound("assets/sounds/Walk.mp3");
    sonidoSpikes = LoadSound("assets/sounds/spikes.mp3");
    sonidorobloc = LoadSound("assets/sounds/damage.mp3");
    sonidoPagina = LoadSound("assets/sounds/pagina.mp3");
    CAIDAVID = LoadSound("assets/sounds/CAIDA.mp3");

    SetSoundVolume(sonidoPuerta, 0.5f);
    SetSoundVolume(sonidoCorrer, 0.5f);
    SetSoundVolume(sonidoCaminar, 0.4f);
    SetSoundVolume(sonidoSpikes, 0.8f);
    SetSoundVolume(sonidorobloc, 1.0f);
    SetSoundVolume(CAIDAVID, 1.0f);
}

void LiberarSonidos() {
    UnloadSound(sonidoPagina);
    UnloadSound(sonidoPuerta);
    UnloadSound(sonidoCorrer);
    UnloadSound(sonidoCaminar);
    UnloadSound(sonidoSpikes);
    UnloadSound(sonidorobloc);
}

//MAPAS
void MapasJuego() {
    listaMapas.clear();
    grafo.clear();
    for (int i = 0; i < 10; i++) tablaPuertas.cubetas[i].clear();
    listaMapas.resize(numSalas);
    grafo.resize(numSalas);
    paneles.clear();
    // [PARTE DE ISAI]: Limpieza y reinicio de enigmas modulares y notas
    enigmasPalancas.clear();
    enigmasAltares.clear();
    notasPistasMundo.clear();
    notaPistaAbierta = -1;

    // ======== NOMBRES MAPAS ==========
    listaMapas[0].nombre = "Entrada Principal";
    listaMapas[1].nombre = "Pasillo Largo";
    listaMapas[2].nombre = "Biblioteca";
    listaMapas[3].nombre = "Salon Principal";
    listaMapas[4].nombre = "Habitacion de Henry";
    listaMapas[5].nombre = "Habitacion de Mark";
    listaMapas[6].nombre = "Habitacion de Fatima";
    listaMapas[7].nombre = "El Laberinto";
    listaMapas[8].nombre = "Camara del dolor";
    listaMapas[9].nombre = "Habitacion de Dushya";
    listaMapas[10].nombre = "Santuario del Reloj"; // [PARTE DE ISAI]: Nueva sala tras el Laberinto Oscuro

    // ========= MAPAS DEL EQUIPO (0..9) =========
    listaMapas[0].celdas = {
        { 5, 1, 1, 3, 1, 3, 1, 1, 4},
        { 5, 0, 0, 0, 0, 0, 0, 0, 4},
        { 5, 0,12, 0, 0, 0,12, 0, 4},
        { 5, 0, 0, 0, 0, 0, 0, 0, 4},
        {11, 0, 0, 0, 0, 0, 0, 0,13},
        { 5, 0, 0, 0, 0, 0, 0, 0, 4},
        { 5, 0,12, 0, 0, 0,12, 0, 4},
        { 5, 0, 0, 0, 0, 0, 0, 0, 4},
        { 5, 1, 1, 1, 1, 1, 1, 1, 4},
    };

    listaMapas[1].celdas = {
        {5,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,4},
        {5,0,12,0,12,0,12,0,12,0,12,0,12,0,12,0,12,0,12,4},
        {11,0,0,0,0,0,0,0,0,6,0,0,0,0,0,0,0,0,0,13},
        {5,0,12,0,12,0,12,0,12,0,12,0,12,0,12,0,12,0,12,4},
        {5,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,4},
        {5,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,4}
    };

    listaMapas[2].celdas = {
        { 5, 1, 1, 1, 1, 1, 1, 1, 1, 1, 4},
        { 5,15,15,15,15,15, 0, 0,15,15, 4},
        { 5, 0,15,16,15,15,15, 0,15,15, 4},
        { 5, 0,15, 0, 0, 0, 0, 0,15,15, 4},
        {11, 0,15,15,15, 0,15, 0,15, 0,13},
        { 5, 0,15,15, 0, 0,15, 0,15, 0, 4},
        { 5, 0,15,15, 0,15,15, 0,15, 0, 4},
        { 5, 0, 0, 0, 0, 0,15, 0, 0, 0, 4},
        { 5, 1, 1, 1, 1, 1, 1, 1, 1, 1, 4},
        { 5, 1, 1, 1, 1, 1, 1, 1, 1, 1, 4},
    };

    listaMapas[3].celdas = {
        {5,1,1,1,8,1,1,1,1,1,1,1,8,1,1,1,4},
        {5,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,4},
        {5,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,4},
        {11,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,13},
        {5,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,4},
        {5,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,4},
        {5,1,1,1,8,1,1,1,1,1,1,1,8,1,1,1,4},
        {5,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,4}
    };

    listaMapas[4].celdas = {
        {5,1,1,1,1,1,4},
        {5,0,12,0,0,0,4},
        {5,0,12,0,0,0,4},
        {5,0,0,0,0,0,4},
        {5,1,1,8,1,1,4}
    };

    listaMapas[5].celdas = {
        {5,1,1,1,1,1,4},
        {5,0,0,0,0,12,4},
        {5,0,0,0,0,12,4},
        {5,0,0,0,0,0,4},
        {5,1,1,8,1,1,4}
    };

    listaMapas[6].celdas = {
        {5,1,1,8,1,1,4},
        {5,12,0,0,0,0,4},
        {5,12,0,0,0,0,4},
        {5,0,0,0,16,0,4},
        {5,1,1,1,1,1,4}
    };

    listaMapas[7].celdas = {
        {5,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,2,1,4},
        {5,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,1,0,1,4},
        {5,1,1,1,1,0,1,0,1,0,1,1,1,1,1,0,1,0,1,1,1,1,1,0,1,1,1,1,1,1,1,0,1,1,1,0,1,0,1,4},
        {5,0,0,0,0,0,1,0,1,0,0,0,1,0,0,0,1,0,1,0,0,0,1,0,0,0,1,0,0,0,1,0,1,0,0,0,0,0,1,4},
        {5,0,1,1,1,1,1,0,1,1,1,0,1,0,1,1,1,1,1,0,1,0,1,1,1,0,1,0,1,0,1,0,1,1,1,1,1,1,1,4},
        {5,0,1,0,0,0,1,0,1,0,0,0,1,0,0,0,0,0,0,0,1,0,1,0,1,0,1,0,1,0,1,0,0,0,0,0,0,0,1,4},
        {5,0,1,1,1,0,1,0,1,1,1,1,1,1,1,1,1,1,1,1,1,0,1,0,1,0,1,0,1,0,1,0,1,1,1,1,1,0,1,4},
        {5,0,0,0,1,0,1,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,1,0,0,0,1,0,1,0,1,0,0,0,1,0,0,0,1,4},
        {5,1,1,0,1,0,1,0,1,1,1,1,1,1,1,1,1,0,1,0,1,1,1,0,1,1,1,0,1,0,1,1,1,0,1,0,1,1,1,4},
        {5,0,0,0,1,0,0,0,1,0,0,0,1,0,0,0,0,0,1,0,0,0,1,0,0,0,0,0,1,0,0,0,1,0,1,0,0,0,1,4},
        {5,0,1,1,1,0,1,1,1,0,1,0,1,0,1,1,1,1,1,1,1,0,1,0,1,1,1,1,1,1,1,0,1,0,1,1,1,0,1,4},
        {5,0,1,0,0,0,1,0,0,0,1,0,1,0,0,0,0,0,0,0,0,0,1,0,1,0,0,0,1,0,0,0,1,0,1,0,0,0,1,4},
        {5,0,1,1,1,1,1,0,1,1,1,0,1,1,1,1,1,1,1,1,1,1,1,0,1,0,1,0,1,0,1,1,1,1,1,0,1,0,1,4},
        {5,0,1,0,0,0,0,0,1,0,0,0,1,0,0,0,1,0,0,0,0,0,1,0,1,0,1,0,1,0,1,0,0,0,1,0,1,0,1,4},
        {5,0,1,0,1,1,1,1,1,0,1,1,1,0,1,0,1,0,1,1,1,0,1,1,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,4},
        {5,0,1,0,1,0,0,0,1,0,1,0,0,0,1,0,0,0,1,0,0,0,1,0,0,0,1,0,1,0,0,0,1,0,0,0,1,0,1,4},
        {5,0,1,0,1,0,1,1,1,0,1,0,1,1,1,1,1,1,1,0,1,0,1,0,1,1,1,0,1,1,1,1,1,1,1,1,1,1,1,4},
        {5,0,1,0,0,0,1,0,0,0,1,0,1,0,0,0,0,0,1,0,1,0,1,0,0,0,1,0,1,0,0,0,0,0,1,0,0,0,1,4},
        {5,0,1,1,1,0,1,0,1,0,1,0,1,0,1,1,1,0,1,0,1,1,1,1,1,0,1,0,1,0,1,1,1,0,1,0,1,0,1,4},
        {5,0,0,0,1,0,1,0,1,0,1,0,1,0,0,0,1,0,1,0,1,0,0,0,0,0,1,0,0,0,0,0,1,0,1,0,1,0,0,2},
        {5,0,1,1,1,0,1,0,1,1,1,0,1,1,1,0,1,0,1,0,1,0,1,1,1,1,1,1,1,1,1,1,1,0,1,0,1,1,1,4},
        {5,0,0,0,0,0,1,0,1,0,0,0,1,0,1,0,1,0,1,0,0,0,1,0,0,0,0,0,1,0,0,0,0,0,1,0,1,0,1,4},
        {5,0,1,1,1,1,1,0,1,0,1,1,1,0,1,0,1,0,1,1,1,1,1,0,1,1,1,1,1,0,1,1,1,1,1,0,1,0,1,4},
        {5,0,1,0,0,0,0,0,1,0,1,0,0,0,0,0,1,0,0,0,0,0,0,0,1,0,0,0,0,0,1,0,0,0,0,0,1,0,1,4},
        {5,1,1,0,1,1,1,0,1,0,1,0,1,1,1,1,1,1,1,1,1,1,1,0,1,0,1,1,1,0,1,0,1,1,1,1,1,0,1,4},
        {5,0,0,0,1,0,1,0,1,0,1,0,1,0,0,0,0,0,1,0,0,0,1,0,1,0,1,0,0,0,1,0,0,0,1,0,0,0,1,4},
        {5,0,1,1,1,0,1,0,1,0,1,1,1,0,1,1,1,0,1,0,1,0,1,0,1,0,1,0,1,1,1,1,1,0,1,0,1,0,1,4},
        {5,0,0,0,1,0,0,0,1,0,0,0,1,0,1,0,1,0,0,0,1,0,0,0,1,0,1,0,0,0,0,0,1,0,1,0,1,0,1,4},
        {5,1,1,0,1,0,1,1,1,1,1,0,1,0,1,0,1,1,1,1,1,1,1,0,1,0,1,1,1,1,1,0,1,0,1,1,1,0,1,4},
        {5,0,0,0,1,0,1,0,0,0,1,0,1,0,1,0,0,0,0,0,1,0,0,0,1,0,1,0,0,0,0,0,1,0,1,0,0,0,1,4},
        {5,0,1,1,1,1,1,0,1,0,1,0,1,0,1,1,1,0,1,1,1,0,1,1,1,0,1,0,1,1,1,1,1,0,1,0,1,0,1,4},
        {5,0,1,0,0,0,0,0,1,0,0,0,1,0,0,0,1,0,1,0,0,0,1,0,0,0,1,0,0,0,1,0,0,0,1,0,1,0,1,4},
        {5,0,1,0,1,1,1,1,1,1,1,1,1,1,1,0,1,0,1,0,1,1,1,0,1,1,1,1,1,1,1,0,1,1,1,0,1,0,1,4},
        {5,0,1,0,1,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,1,0,1,0,0,0,0,0,0,0,1,0,1,0,0,0,1,0,1,4},
        {5,0,1,0,1,1,1,0,1,1,1,1,1,1,1,1,1,0,1,1,1,0,1,1,1,1,1,1,1,0,1,0,1,0,1,1,1,0,1,4},
        {5,0,1,0,0,0,0,0,1,0,1,0,0,0,0,0,0,0,1,0,0,0,0,0,1,0,0,0,1,0,1,0,0,0,1,0,1,0,1,4},
        {5,0,1,1,1,1,1,1,1,0,1,0,1,1,1,1,1,1,1,0,1,1,1,0,1,0,1,0,1,0,1,1,1,1,1,0,1,0,1,4},
        {5,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,1,0,1,0,0,0,0,0,0,0,0,0,1,4},
        {5,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,4},
        {5,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,4}
    };

    listaMapas[8].celdas = {
        {5,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,4},
        {11,0,14,14,0,14,0,14,0,14,0,0,0,0,0,14,0,0,0,0,0,0,0,14,4},
        {5,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,1,1,4},
        {5,0,15,0,0,0,14,14,0,0,0,0,14,0,0,14,14,0,14,0,0,0,0,0,4},
        {5,1,1,1,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,4},
        {5,0,14,0,0,14,14,0,14,0,14,0,14,0,0,0,15,0,0,0,0,0,14,0,4},
        {5,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,1,1,1,1,4},
        {5,0,14,0,14,0,14,0,0,14,14,0,14,14,0,0,14,0,0,0,0,0,15,0,4},
        {5,1,1,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,4},
        {5,0,0,0,0,14,0,14,14,0,14,0,14,0,14,0,0,14,0,0,14,0,0,15,4},
        {5,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,1,1,4},
        {11,0,14,0,14,0,14,14,0,14,0,0,0,0,15,0,0,14,0,0,0,0,0,14,4},
        {5,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,4},
        {5,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,4}
    };

    listaMapas[9].celdas = {
        {5,1,1,8,1,1,4},
        {5,0,0,0,0,12,4},
        {5,0,0,0,0,12,4},
        {5,0,0,0,0,0,4},
        {5,1,1,1,1,1,4}
    };

    // =========================================================================
    // [PARTE DE ISAI]: NUEVA HABITACION DESPUES DEL LABERINTO OSCURO (SALA 10)
    // =========================================================================
    listaMapas[10].celdas = {
        { 5, 1, 1, 3, 1, 3, 1, 1, 4},
        { 5, 0, 0, 0, 0, 0, 0, 0, 4},
        { 5, 0,12, 0, 6, 0,12, 0, 4}, // Enigma final del Santuario en (4, 2)
        {11, 0, 0, 0, 0, 0, 0, 0,13},
        { 5, 0,12, 0, 0, 0,12, 0, 4},
        { 5, 0, 0, 0, 0, 0, 0, 0, 4},
        { 5, 1, 1, 1, 1, 1, 1, 1, 4}
    };

    // ========= ENIGMAS ==========
    listaMapas[1].enigma = {
        true, false, {9, 2},
        "En un comedor abandonado hay cuatro personas \n"
        "alrededor de la mesa. Una de ellas enveneno al dueño \n"
        "de la mansion.\n"
        "<<DE LOS CUATRO, SOLO UNO DICE LA VERDAD>>\n"
        "Quien asesino al dueño?\n",
        {"1) Persona A", "2) Persona B", "3) Persona C", "4) Persona D"},
        1,
        1, {19, 2}
    };

    // [PARTE DE ISAI]: Enigma de seleccion en la nueva Sala 10 (Santuario del Reloj)
    listaMapas[10].enigma = {
        true, false, {4, 2},
        "Sobreviviste a la oscuridad del laberinto.\n"
        "Tengo agujas pero no coso, tengo numeros pero no cuento. ¿Que soy?",
        {"1) Un reloj", "2) Un cactus", "3) Una brujula", "4) Un espejo"},
        0,
        10, {8, 3} // Abre la salida hacia el Salon Principal
    };

    // ========= PUERTAS ============
    puerta(0, {8, 4},  1, {1, 2});    // sala 0 -> sala 1
    puerta(1, {0, 2},  0, {7, 4});    // sala 1 -> sala 0

    puerta(1, {19, 2}, 2, {1, 4});    // sala 1 -> sala 2
    puerta(2, {0, 4},  1, {18, 2});   // sala 2 -> sala 1

    puerta(0, {0, 4},  3, {15, 3});
    puerta(3, {16, 3}, 0, {1, 4});

    puerta(3, {4, 0}, 4, {3, 3});
    puerta(4, {3, 4}, 3, {4, 1});

    puerta(3, {12, 0}, 5, {3, 3});
    puerta(5, {3, 4},  3, {12, 1});

    puerta(3, {4, 6}, 6, {3, 1});
    puerta(6, {3, 0}, 3, {4, 5});

    puerta(3, {12, 6}, 9, {3, 1});
    puerta(9, {3, 0},  3, {12, 5});

    // [PARTE DE ISAI]: Conexion Laberinto Oscuro (Sala 7) -> Sala 10 -> Salon Principal (Sala 3)
    puerta(3, {0, 3},    7, {38, 19}); // sala 3 -> entras al Laberinto Oscuro
    puerta(7, {39, 19}, 10, {1, 3});   // salida del Laberinto Oscuro -> Santuario del Reloj (Sala 10)
    puerta(10, {0, 3},   7, {38, 19}); // regresar al Laberinto Oscuro
    puerta(10, {8, 3},   3, {1, 3});   // salida final del Santuario -> Salon Principal

    // Camara del dolor (Sala 8 - intacta)
    puerta(2, {10, 4}, 8, {1, 1});
    puerta(8, {0, 1},  2, {9, 4});
    puerta(8, {0, 11}, 3, {1, 3});

    // ========= PUERTAS BLOQUEADAS ==============
    bloquearPuerta(0, {0, 4});
    bloquearPuerta(1, {19, 2});
    // [PARTE DE ISAI]: Bloqueo de salida del Laberinto Oscuro y salida de Sala 10
    bloquearPuerta(7, {39, 19}); // Bloqueada hasta resolver los altares en el Laberinto Oscuro
    bloquearPuerta(10, {8, 3});  // Bloqueada hasta resolver el enigma de la Sala 10
    bloquearPuerta(8, {0, 11});

    // ========== PANELES ===============
    paneles.push_back(Panel(0, {0, 4}, "7685", 0, {0, 4}));

    // =========================================================================
    // [PARTE DE ISAI]: CONFIGURACION DE ENIGMAS EN EL LABERINTO OSCURO (SALA 7)
    // =========================================================================
    // 1. 4 Palancas Izq/Der sin reinicio automatico dentro del Laberinto Oscuro (Sala 7)
    enigmasPalancas.push_back(PalancasEnigma(
        7, 7, {37, 0},
        {
            { {36, 19}, false, false }, // Palanca 1: IZQ
            { {34, 19}, false, true  }, // Palanca 2: DER
            { {32, 19}, false, true  }, // Palanca 3: DER
            { {30, 19}, false, false }  // Palanca 4: IZQ
        }
    ));

    // 2. 4 Altares de Colores con sus llaves en el Laberinto Oscuro (Sala 7)
    //    Al colocar las 4 llaves en sus altares, abren la salida {39, 19} hacia la Sala 10
    enigmasAltares.push_back(AltaresColores(
        7, 7, {39, 19},
        {
            { "Roja",     RED,     {35, 17}, {37, 17}, false, false },
            { "Azul",     SKYBLUE, {33, 17}, {37, 18}, false, false },
            { "Verde",    LIME,    {35, 21}, {37, 20}, false, false },
            { "Amarilla", GOLD,    {33, 21}, {37, 21}, false, false }
        }
    ));

    // 3. Notas con pistas (Entrada + Laberinto Oscuro)
    notasPistasMundo.push_back({
        0, {2, 1},
        "NOTA DE LA ENTRADA",
        "La contrasena del panel de la puerta izquierda es: 7685"
    });
    notasPistasMundo.push_back({
        7, {37, 19},
        "INSCRIPCION EN LA OSCURIDAD",
        "1) Alinea las 4 palancas: IZQ - DER - DER - IZQ.\n"
        "2) Recoge las 4 llaves de color cercanas y ponlas en sus altares."
    });
}

void Capasjuego() {
    listaMapas[0].capa2 = {
        {-1,-1,-1,-1, 9,-1,-1,-1,-1},
        {-1,-1,-1,-1,-1,-1,-1,-1,-1},
        {-1,-1,10,-1,-1,-1,10,-1,-1},
        {-1,-1,-1,-1,-1,-1,-1,-1,-1},
        {-1,-1,-1,-1,-1,-1,-1,-1,-1},
        {-1,-1,-1,-1,-1,-1,-1,-1,-1},
        {-1,-1,10,-1,-1,-1,10,-1,-1},
        {-1,-1,-1,-1,-1,-1,-1,-1,-1},
        {-1,-1,-1,-1, 7,-1,-1,-1,-1},
    };
    listaMapas[1].capa2 = {
        {-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1},
        {-1,-1,10,-1,10,-1,10,-1,10,-1,10,-1,10,-1,10,-1,10,-1,10,-1},
        {-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1},
        {-1,-1,10,-1,10,-1,10,-1,10,-1,10,-1,10,-1,10,-1,10,-1,10,-1},
        {-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1},
        {-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1}
    };
    listaMapas[6].capa2 = {
        {-1,-1,-1,23,-1,-1,-1},
        {-1,17,-1,-1,-1,-1,-1},
        {-1,18,-1,-1,-1,-1,-1},
        {-1,-1,-1,-1,-1,-1,-1},
        {-1,-1,-1,-1,-1,-1,-1}
    };
    listaMapas[5].capa2 = {
        {-1,-1,-1,23,-1,-1,-1},
        {-1,-1,-1,-1,-1,19,-1},
        {-1,-1,-1,-1,-1,20,-1},
        {-1,-1,-1,-1,-1,-1,-1},
        {-1,-1,-1,-1,-1,-1,-1}
    };
    listaMapas[4].capa2 = {
        {-1,-1,-1,23,-1,-1,-1},
        {-1,-1,21,-1,-1,-1,-1},
        {-1,-1,22,-1,-1,-1,-1},
        {-1,-1,-1,-1,-1,-1,-1},
        {-1,-1,-1,-1,-1,-1,-1}
    };
    // [PARTE DE ISAI]: Capa decorativa (columnas y detalles) para la nueva Sala 10
    listaMapas[10].capa2 = {
        {-1,-1,-1,-1, 9,-1,-1,-1,-1},
        {-1,-1,-1,-1,-1,-1,-1,-1,-1},
        {-1,-1,10,-1,-1,-1,10,-1,-1},
        {-1,-1,-1,-1,-1,-1,-1,-1,-1},
        {-1,-1,10,-1,-1,-1,10,-1,-1},
        {-1,-1,-1,-1,-1,-1,-1,-1,-1},
        {-1,-1,-1,-1, 7,-1,-1,-1,-1}
    };
}

void puerta(int origen, Pos celda, int destino, Pos llegada) {
    Puerta p;
    p.pos = celda;
    p.mapaDestino = destino;
    p.llegada = llegada;
    grafo[origen].push_back(p);
}

bool esTransitable(const Mapa& mapa, Pos posicion) {
    Tamano tamano = obtenerTamano(mapa);
    if (posicion.x < 0 || posicion.y < 0 ||
        posicion.x >= tamano.columnas || posicion.y >= tamano.filas) {
        return false;
    }
    int valorCelda = mapa.celdas[posicion.y][posicion.x];
    if (valorCelda == 1  || valorCelda == 3  || valorCelda == 4  || valorCelda == 5  ||
        valorCelda == 12 || valorCelda == 16) {
        return false;
    }
    if ((valorCelda == 2 || valorCelda == 8 ||
        valorCelda == 13 || valorCelda == 11) && puertaBloqueada(mapaActual, posicion)) {
        return false;
    }
    for (auto& npc : npcs) {
        if (npc.mapa != mapaActual) continue;
        if (npc.posicion.x == posicion.x && npc.posicion.y == posicion.y) return false;
    }
    for (const auto& puerta : puertasllaves) {
        if (puerta.mapa != mapaActual) continue;
        if (mismaPosicion(puerta.posicion, posicion)) {
            if (!validarLlave(puerta.llaveN)) {
                if (tiempoMensajeLlave <= 0.0f) {
                    MensajeLlave("Necesitas " + puerta.llaveN + " para abrir esta puerta", RED);
                }
                return false;
            }
        }
    }
    return true;
}

void QuitarVida(float cantidad) {
    if (invulnerable > 0.0f) return;
    jugador.vida -= cantidad;
    invulnerable = 1.5f;
    PlaySound(sonidorobloc);
    if (jugador.vida < 0.0) jugador.vida = 0.0;
    listaMapas[mapaActual].danoEnSala++;
}

void Curar(float cantidad) {
    jugador.vida += cantidad;
    if (jugador.vida > jugador.vidaMax) jugador.vida = jugador.vidaMax;
}

void revisarPuerta() {
    int num = buscarPuerta(mapaActual, jugadorPos);
    if (num == -1) return;
    Puerta p = grafo[mapaActual][num];

    Mapa& salaQueDejo = listaMapas[mapaActual];
    Mapa& salaDestino = listaMapas[p.mapaDestino];
    if (salaQueDejo.danoEnSala == 0 && !salaDestino.visitada) {
        Curar(1);
    }
    salaDestino.visitada = true;
    salaDestino.danoEnSala = 0;

    PlaySound(sonidoPuerta);
    mapaActual = p.mapaDestino;
    jugadorPos = p.llegada;
    jugadorPixeles = celdaAPixeles(jugadorPos);
    jugadorMoviendose = false;

    if (mapaActual == 4) habitacionesAbiertas[0] = true;
    else if (mapaActual == 5) habitacionesAbiertas[1] = true;
    else if (mapaActual == 6) habitacionesAbiertas[2] = true;
    else if (mapaActual == 9) habitacionesAbiertas[3] = true;

    if (ValidarFinalBueno()) {
        finalBueno = true;
    }
}

int buscarPuerta(int sala, Pos pos) {
    for (int i = 0; i < (int)grafo[sala].size(); i++) {
        if (mismaPosicion(grafo[sala][i].pos, pos)) return i;
    }
    return -1;
}

int hashPuerta(int sala, Pos p) { return (sala + p.x + p.y) % 10; }

void bloquearPuerta(int sala, Pos pos) {
    EstadoPuerta e = {sala, pos, true};
    tablaPuertas.cubetas[hashPuerta(sala, pos)].push_back(e);
}

void desbloquearPuerta(int sala, Pos pos) {
    int c = hashPuerta(sala, pos);
    for (int i = 0; i < (int)tablaPuertas.cubetas[c].size(); i++) {
        EstadoPuerta& e = tablaPuertas.cubetas[c][i];
        if (e.sala == sala && mismaPosicion(e.pos, pos)) {
            e.bloqueada = false;
        }
    }
}

bool puertaBloqueada(int sala, Pos pos) {
    int c = hashPuerta(sala, pos);
    for (int i = 0; i < (int)tablaPuertas.cubetas[c].size(); i++) {
        EstadoPuerta& e = tablaPuertas.cubetas[c][i];
        if (e.sala == sala && mismaPosicion(e.pos, pos)) {
            return e.bloqueada;
        }
    }
    return false;
}

//TRAMPAS
Trampas::Trampas(Pos pos_T, float dano_T, int frm_act_T, float tmp_frm_T, float duracion_T, vector<Texture2D> fr_T) {
    this->pos_T = pos_T; this->dano_T = dano_T; this->frameactual_T = frm_act_T;
    this->tiempoframe_T = tmp_frm_T; this->duracionframe_T = duracion_T; this->frames_T = fr_T;
}

void Trampas::ActualizarAnimacion() {
    tiempoframe_T += GetFrameTime();
    if (tiempoframe_T >= duracionframe_T) {
        tiempoframe_T = 0.0f;
        frameactual_T = (frameactual_T + 1) % int(frames_T.size());
    }
    bool ahora = Activado();
    seActivo_T = (ahora && !activadoAntes_T);
    activadoAntes_T = ahora;
}

bool Trampas::Activado() const { return true; }

bool salaTieneCelda(int valor) {
    for (const auto& fila : listaMapas[mapaActual].celdas) {
        for (int c : fila) {
            if (c == valor) return true;
        }
    }
    return false;
}

void revisarTrampas() {
    trampaPinchos.ActualizarAnimacion();
    if (trampaPinchos.SeActivoAhora() && salaTieneCelda(14)) {
        trampaPinchos.ReproducirSonido();
    }
    if (!jugadorMoviendose && listaMapas[mapaActual].celdas[jugadorPos.y][jugadorPos.x] == 14
        && trampaPinchos.Activado()) {
        QuitarVida(trampaPinchos.Getdano());
    }
    if (!jugadorMoviendose && listaMapas[mapaActual].celdas[jugadorPos.y][jugadorPos.x] == 15
        && trampaAcido.Activado()) {
        QuitarVida(trampaAcido.Getdano());
    }
    trampaMimic.ActualizarAnimacion();
    if (trampaMimic.Activado() && jugadorCercaDeMimic_m()) {
        invulnerable = 0.0f;
        QuitarVida(trampaMimic.Getdano());
    }
}

//JUGADOR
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

void moverJugador() {
    Mapa& mapaDondeEstoy = listaMapas[mapaActual];

    if (jugadorMoviendose == false) {
        Pos posicionNueva = jugadorPos;
        bool MovAnimacion = false;

        float palancaX = GetGamepadAxisMovement(0, GAMEPAD_AXIS_LEFT_X);
        float palancaY = GetGamepadAxisMovement(0, GAMEPAD_AXIS_LEFT_Y);

        if (IsKeyDown(KEY_W) || IsGamepadButtonDown(0, GAMEPAD_BUTTON_LEFT_FACE_UP) || palancaY < -0.5f) {
            posicionNueva.y -= 1; direccionJugador = ARRIBA; MovAnimacion = true;
        } else if (IsKeyDown(KEY_S) || IsGamepadButtonDown(0, GAMEPAD_BUTTON_LEFT_FACE_DOWN) || palancaY > 0.5f) {
            posicionNueva.y += 1; direccionJugador = ABAJO; MovAnimacion = true;
        } else if (IsKeyDown(KEY_A) || IsGamepadButtonDown(0, GAMEPAD_BUTTON_LEFT_FACE_LEFT) || palancaX < -0.5f) {
            posicionNueva.x -= 1; direccionJugador = IZQUIERDA; MovAnimacion = true;
        } else if (IsKeyDown(KEY_D) || IsGamepadButtonDown(0, GAMEPAD_BUTTON_LEFT_FACE_RIGHT) || palancaX > 0.5f) {
            posicionNueva.x += 1; direccionJugador = DERECHA; MovAnimacion = true;
        }

        if (MovAnimacion) {
            if (esTransitable(mapaDondeEstoy, posicionNueva)) {
                jugadorPos = posicionNueva;
                jugadorMoviendose = true;
            }
            if (jugadorMoviendose) {
                bool corriendo = IsKeyDown(KEY_LEFT_SHIFT) || GetGamepadAxisMovement(0, GAMEPAD_AXIS_LEFT_TRIGGER) > 0.0f;
                if (corriendo) PlaySound(sonidoCorrer);
                else PlaySound(sonidoCaminar);
            }
        }
    }

    if (jugadorMoviendose) {
        Vector2 objetivo = celdaAPixeles(jugadorPos);
        float velocidadActual = velocidadJugador;
        if (IsKeyDown(KEY_LEFT_SHIFT) || GetGamepadAxisMovement(0, GAMEPAD_AXIS_LEFT_TRIGGER) > 0.0f) {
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
            if (frameJugador > 4) frameJugador = 0;
        }
    }
}

//ENIGMAS Y MIMIC
bool jugadorCercaDeEnigma() {
    Enigma& e = listaMapas[mapaActual].enigma;
    if (!e.existe || e.resuelto) return false;
    return (abs(jugadorPos.x - e.pos.x) + abs(jugadorPos.y - e.pos.y)) <= 1;
}

bool jugadorCercaDeMimic_m() {
    Mapa& mapa = listaMapas[mapaActual];
    for (int fila = 0; fila < (int)mapa.celdas.size(); fila++) {
        for (int columna = 0; columna < (int)mapa.celdas[fila].size(); columna++) {
            if (mapa.celdas[fila][columna] == 16) {
                if (abs(jugadorPos.x - columna) + abs(jugadorPos.y - fila) <= 1) return true;
            }
        }
    }
    return false;
}

void manejarMimic() {
    if (!trampaMimic.Despierto_m() && jugadorCercaDeMimic_m() && IsKeyPressed(KEY_E)) {
        trampaMimic.Despertar_m();
    }
}

void dibujarUIMimic() {
    if (!trampaMimic.Despierto_m() && jugadorCercaDeMimic_m()) {
        DrawRectangle(GetScreenWidth() / 2 - 180, GetScreenHeight() - 100, 360, 40, Fade(BLACK, 0.8f));
        DrawText("¿Quieres abrir el cofre? [E]", GetScreenWidth() / 2 - 150, GetScreenHeight() - 90, 20, YELLOW);
    }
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
        if (IsKeyPressed(KEY_FOUR) || IsKeyPressed(KEY_KP_4)) eleccion = 3;
        if (IsKeyPressed(KEY_Q)) mostrandoEnigma = false;

        if (eleccion != -1) {
            if (eleccion == e.respuestaCorrecta) {
                e.resuelto = true;
                desbloquearPuerta(e.salaPuerta, e.puertaAbre);
                mostrandoEnigma = false;
                mensajeFeedback = "¡Enigma resuelto! La puerta se ha abierto.";
                tiempoFeedback = 3.0f;
            } else {
                mensajeFeedback = "Respuesta incorrecta. Pierdes 1 vida.";
                tiempoFeedback = 2.0f;
                invulnerable = 0.0f;
                QuitarVida(1);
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
        Color colorTexto = GREEN;
        int anchoMsg = MeasureText(mensajeFeedback.c_str(), 20) + 40;
        DrawRectangle((GetScreenWidth() - anchoMsg) / 2, 40, anchoMsg, 45, Fade(BLACK, 0.85f));
        DrawText(mensajeFeedback.c_str(), (GetScreenWidth() - anchoMsg) / 2 + 20, 52, 20, colorTexto);
    }

    if (mostrandoEnigma) {
        Enigma& e = listaMapas[mapaActual].enigma;
        int anchoCaja = 760, altoCaja = 400;
        int x = (GetScreenWidth() - anchoCaja) / 2;
        int y = (GetScreenHeight() - altoCaja) / 2;

        DrawRectangle(x, y, anchoCaja, altoCaja, Fade(BLACK, 0.95f));
        DrawRectangleLinesEx({(float)x, (float)y, (float)anchoCaja, (float)altoCaja}, 3, GOLD);
        DrawText("ENIGMA DE LA SALA", x + 20, y + 20, 24, GOLD);
        DrawText(e.pregunta.c_str(), x + 20, y + 65, 20, WHITE);
        for (int i = 0; i < 4; i++) {
            DrawText(e.opciones[i].c_str(), x + 40, y + 190 + (i * 35), 22, LIGHTGRAY);
        }
        DrawText("Presiona [1], [2], [3] o [4] para responder  |  [Q] para salir", x + 20, y + 370, 16, GRAY);
    }
}

// =========================================================================
// [PARTE DE ISAI]: IMPLEMENTACION DE PALANCAS, ALTARES DE COLORES Y NOTAS
// =========================================================================
void PalancasEnigma::Actualizar() {
    if (mapaActual != sala) return;
    for (int i = 0; i < (int)palancas.size(); i++) {
        int dist = abs(jugadorPos.x - palancas[i].pos.x) + abs(jugadorPos.y - palancas[i].pos.y);
        if (dist <= 1 && IsKeyPressed(KEY_E)) {
            palancas[i].haciaDerecha = !palancas[i].haciaDerecha;
            string lado = palancas[i].haciaDerecha ? "DERECHA" : "IZQUIERDA";
            mensajeFeedback = TextFormat("Palanca %d movida a la %s", i + 1, lado.c_str());
            tiempoFeedback = 2.0f;

            // Evalua combinacion sin reiniciar estados si falla
            if (!resuelto) {
                bool todasBien = true;
                for (int k = 0; k < (int)palancas.size(); k++) {
                    if (palancas[k].haciaDerecha != palancas[k].solucionDerecha) {
                        todasBien = false;
                        break;
                    }
                }
                if (todasBien) {
                    resuelto = true;
                    desbloquearPuerta(salaPuerta, puertaAbre);
                    mensajeFeedback = "¡Palancas alineadas! Se escucho un mecanismo abrirse.";
                    tiempoFeedback = 3.5f;
                }
            }
            return;
        }
    }
}

void PalancasEnigma::DibujarMundo(Texture2D texPalanca) {
    if (mapaActual != sala) return;
    for (int i = 0; i < (int)palancas.size(); i++) {
        int px = palancas[i].pos.x * tamanoCelda;
        int py = palancas[i].pos.y * tamanoCelda;
        if (texPalanca.id > 0) {
            float w = (float)texPalanca.width, h = (float)texPalanca.height;
            Rectangle src = {0, 0, palancas[i].haciaDerecha ? -w : w, h};
            DrawTexturePro(texPalanca, src, {(float)px + 10, (float)py + 10, 60, 60}, {0, 0}, 0.0f, WHITE);
        } else {
            DrawRectangle(px + 20, py + 24, 40, 32, DARKGRAY);
            DrawRectangleLines(px + 20, py + 24, 40, 32, WHITE);
            Vector2 base = {(float)(px + 40), (float)(py + 46)};
            Vector2 punta = palancas[i].haciaDerecha ? Vector2{(float)(px + 58), (float)(py + 18)} : Vector2{(float)(px + 22), (float)(py + 18)};
            DrawLineEx(base, punta, 6.0f, ORANGE);
            DrawCircleV(punta, 5.0f, RED);
        }
        DrawText(palancas[i].haciaDerecha ? "DER" : "IZQ", px + 26, py + 60, 12, WHITE);
    }
}

void PalancasEnigma::DibujarUI() {
    if (mapaActual != sala) return;
    for (int i = 0; i < (int)palancas.size(); i++) {
        int dist = abs(jugadorPos.x - palancas[i].pos.x) + abs(jugadorPos.y - palancas[i].pos.y);
        if (dist <= 1) {
            DrawRectangle(GetScreenWidth() / 2 - 190, GetScreenHeight() - 100, 380, 40, Fade(BLACK, 0.8f));
            DrawText("Presiona [E] para mover palanca (Izq/Der)", GetScreenWidth() / 2 - 175, GetScreenHeight() - 90, 18, YELLOW);
            return;
        }
    }
}

void AltaresColores::Actualizar() {
    if (mapaActual != sala || resuelto) return;
    for (int i = 0; i < (int)altares.size(); i++) {
        if (!altares[i].llaveRecogida) {
            int distL = abs(jugadorPos.x - altares[i].posLlave.x) + abs(jugadorPos.y - altares[i].posLlave.y);
            if (distL <= 1 && IsKeyPressed(KEY_E)) {
                altares[i].llaveRecogida = true;
                mensajeFeedback = "Recogiste la Llave " + altares[i].nombreColor;
                tiempoFeedback = 2.5f;
                return;
            }
        }
        if (!altares[i].colocada) {
            int distA = abs(jugadorPos.x - altares[i].posAltar.x) + abs(jugadorPos.y - altares[i].posAltar.y);
            if (distA <= 1 && IsKeyPressed(KEY_E)) {
                if (altares[i].llaveRecogida) {
                    altares[i].colocada = true;
                    mensajeFeedback = "Colocaste la Llave " + altares[i].nombreColor + " en su altar.";
                    tiempoFeedback = 2.5f;

                    bool todosListos = true;
                    for (int k = 0; k < (int)altares.size(); k++) {
                        if (!altares[k].colocada) todosListos = false;
                    }
                    if (todosListos) {
                        resuelto = true;
                        desbloquearPuerta(salaPuerta, puertaAbre);
                        mensajeFeedback = "¡Los 4 altares brillan! Salida del Laberinto abierta.";
                        tiempoFeedback = 3.5f;
                    }
                } else {
                    mensajeFeedback = "Este altar requiere la Llave " + altares[i].nombreColor;
                    tiempoFeedback = 2.5f;
                }
                return;
            }
        }
    }
}

void AltaresColores::DibujarMundo() {
    if (mapaActual != sala) return;
    for (int i = 0; i < (int)altares.size(); i++) {
        if (!altares[i].llaveRecogida) {
            int lx = altares[i].posLlave.x * tamanoCelda;
            int ly = altares[i].posLlave.y * tamanoCelda;
            DrawCircle(lx + 40, ly + 40, 13, altares[i].color);
            DrawCircleLines(lx + 40, ly + 40, 13, WHITE);
            DrawText("K", lx + 35, ly + 32, 16, BLACK);
        }
        int bx = altares[i].posAltar.x * tamanoCelda;
        int by = altares[i].posAltar.y * tamanoCelda;
        DrawRectangle(bx + 18, by + 18, 44, 44, Fade(altares[i].color, altares[i].colocada ? 0.95f : 0.35f));
        DrawRectangleLinesEx({(float)(bx + 18), (float)(by + 18), 44, 44}, 3, altares[i].color);
        if (altares[i].colocada) DrawCircle(bx + 40, by + 40, 10, WHITE);
    }
}

void AltaresColores::DibujarUI() {
    if (mapaActual != sala || resuelto) return;
    int hx = 20;
    for (int i = 0; i < (int)altares.size(); i++) {
        if (altares[i].llaveRecogida && !altares[i].colocada) {
            DrawRectangle(hx, 95, 130, 32, Fade(BLACK, 0.8f));
            DrawCircle(hx + 16, 111, 7, altares[i].color);
            DrawText(("Llave " + altares[i].nombreColor).c_str(), hx + 28, 104, 14, WHITE);
            hx += 138;
        }
    }

    for (int i = 0; i < (int)altares.size(); i++) {
        if (!altares[i].llaveRecogida && (abs(jugadorPos.x - altares[i].posLlave.x) + abs(jugadorPos.y - altares[i].posLlave.y)) <= 1) {
            DrawRectangle(GetScreenWidth() / 2 - 180, GetScreenHeight() - 100, 360, 40, Fade(BLACK, 0.8f));
            DrawText(("Presiona [E] para recoger Llave " + altares[i].nombreColor).c_str(), GetScreenWidth() / 2 - 165, GetScreenHeight() - 90, 18, YELLOW);
            return;
        }
        if (!altares[i].colocada && (abs(jugadorPos.x - altares[i].posAltar.x) + abs(jugadorPos.y - altares[i].posAltar.y)) <= 1) {
            DrawRectangle(GetScreenWidth() / 2 - 190, GetScreenHeight() - 100, 380, 40, Fade(BLACK, 0.8f));
            DrawText(("Presiona [E] para Altar " + altares[i].nombreColor).c_str(), GetScreenWidth() / 2 - 170, GetScreenHeight() - 90, 18, YELLOW);
            return;
        }
    }
}

void manejarEnigmasIsai() {
    if (notaPistaAbierta != -1) {
        if (IsKeyPressed(KEY_Q) || IsKeyPressed(KEY_E) || IsKeyPressed(KEY_SPACE)) notaPistaAbierta = -1;
        return;
    }

    if (IsKeyPressed(KEY_E)) {
        for (int i = 0; i < (int)notasPistasMundo.size(); i++) {
            if (notasPistasMundo[i].sala == mapaActual &&
                (abs(jugadorPos.x - notasPistasMundo[i].pos.x) + abs(jugadorPos.y - notasPistasMundo[i].pos.y)) <= 1) {
                notaPistaAbierta = i;
                return;
            }
        }
    }

    for (auto& ep : enigmasPalancas) ep.Actualizar();
    for (auto& al : enigmasAltares) al.Actualizar();
}

void dibujarEnigmasIsaiMundo() {
    for (int i = 0; i < (int)notasPistasMundo.size(); i++) {
        if (notasPistasMundo[i].sala != mapaActual) continue;
        int nx = notasPistasMundo[i].pos.x * tamanoCelda;
        int ny = notasPistasMundo[i].pos.y * tamanoCelda;
        DrawRectangle(nx + 24, ny + 22, 32, 36, RAYWHITE);
        DrawRectangleLines(nx + 24, ny + 22, 32, 36, DARKBROWN);
        DrawLine(nx + 29, ny + 30, nx + 50, ny + 30, GRAY);
        DrawLine(nx + 29, ny + 38, nx + 50, ny + 38, GRAY);
    }
    for (auto& ep : enigmasPalancas) ep.DibujarMundo(texturaPalanca);
    for (auto& al : enigmasAltares) al.DibujarMundo();
}

void dibujarEnigmasIsaiUI() {
    for (auto& ep : enigmasPalancas) ep.DibujarUI();
    for (auto& al : enigmasAltares) al.DibujarUI();

    if (notaPistaAbierta == -1) {
        for (int i = 0; i < (int)notasPistasMundo.size(); i++) {
            if (notasPistasMundo[i].sala == mapaActual &&
                (abs(jugadorPos.x - notasPistasMundo[i].pos.x) + abs(jugadorPos.y - notasPistasMundo[i].pos.y)) <= 1) {
                DrawRectangle(GetScreenWidth() / 2 - 160, GetScreenHeight() - 100, 320, 40, Fade(BLACK, 0.8f));
                DrawText("Presiona [E] para leer nota", GetScreenWidth() / 2 - 135, GetScreenHeight() - 90, 18, YELLOW);
                break;
            }
        }
    } else {
        NotaPistaMundo& n = notasPistasMundo[notaPistaAbierta];
        int w = 720, h = 250;
        int x = (GetScreenWidth() - w) / 2, y = (GetScreenHeight() - h) / 2;
        DrawRectangle(x, y, w, h, Fade(BEIGE, 0.96f));
        DrawRectangleLinesEx({(float)x, (float)y, (float)w, (float)h}, 4, DARKBROWN);
        DrawText(n.titulo.c_str(), x + 25, y + 20, 22, DARKBROWN);
        DrawText(n.contenido.c_str(), x + 25, y + 70, 20, BLACK);
        DrawText("Presiona [E] o [Q] para guardar la nota", x + 25, y + 210, 16, DARKGRAY);
    }
}

//DIBUJO
void dibujarMapa(const vector<vector<int>>& matriz) {
    if (matriz.empty()) return;
    Mapa& mapaDondeEstoy = listaMapas[mapaActual];

    for (int fila = 0; fila < (int)matriz.size(); fila++) {
        for (int columna = 0; columna < (int)matriz[fila].size(); columna++) {
            int valorCelda = matriz[fila][columna];
            if (valorCelda == -1) continue;

            Texture2D textura = texturaPiso;
            if (valorCelda == 1) textura = texturaPared;
            else if (valorCelda == 3) textura = texturaPared2;
            else if (valorCelda == 2) textura = texturaPuerta;
            else if (valorCelda == 4) textura = texturaz;
            else if (valorCelda == 5) textura = texturad;
            else if (valorCelda == 7) textura = D1;
            else if (valorCelda == 8) textura = D2;
            else if (valorCelda == 9) textura = D3;
            else if (valorCelda == 10) textura = Col;
            else if (valorCelda == 11) textura = Pdr;
            else if (valorCelda == 12) textura = texturaPiso;
            else if (valorCelda == 13) textura = Piz;
            else if (valorCelda == 14) textura = trampaPinchos.GetTextura();
            else if (valorCelda == 15) textura = trampaAcido.GetTextura();
            else if (valorCelda == 16) textura = trampaMimic.GetTextura();
            else if (valorCelda == 17) textura = CamaA;
            else if (valorCelda == 18) textura = CamaB;
            else if (valorCelda == 19) textura = CamaA_A;
            else if (valorCelda == 20) textura = CamaB_A;
            else if (valorCelda == 21) textura = CamaA_R;
            else if (valorCelda == 22) textura = CamaB_R;
            else if (valorCelda == 23) textura = V;

            Rectangle origen = {0, 0, (float)textura.width, (float)textura.height};
            Rectangle destino = {
                (float)(columna * tamanoCelda),
                (float)(fila * tamanoCelda),
                (float)tamanoCelda,
                (float)tamanoCelda
            };

            Color tinte = WHITE;
            if ((valorCelda == 2 || valorCelda == 8 || valorCelda == 11 || valorCelda == 13)
                && puertaBloqueada(mapaActual, {columna, fila})) {
                tinte = RED;
            }

            DrawTexturePro(textura, origen, destino, {0, 0}, 0.0f, tinte);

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
        if (direccionJugador == IZQUIERDA) voltear = true;
    }

    float ancho = (float)textura.width;
    float alto = (float)textura.height;
    Rectangle origen = {0, 0, voltear ? -ancho : ancho, alto};

    Rectangle destino = {
        posicionDibujo.x + (tamanoCelda - ancho * 2.5f) / 2.0f,
        posicionDibujo.y + (tamanoCelda - alto * 2.5f) / 2.0f - 25.0f,
        ancho * 2.5f,
        alto * 2.5f
    };

    DrawTexturePro(textura, origen, destino, {0, 0}, 0.0f, (invulnerable > 0.5f) ? RED : WHITE);
}

void dibujarOscuridad() {
    if (mapaActual != 7) return;
    Vector2 centro = { GetScreenWidth() / 2.0f, GetScreenHeight() / 2.0f };
    float radioLibre = 120.0f, radioDegradado = 200.0f, oscuridadMax = 0.95f;
    int pasos = 10;
    float grosor = radioDegradado / pasos;

    for (int i = 0; i < pasos; i++) {
        float interior = radioLibre + i * grosor;
        float exterior = interior + grosor + 1;
        float alfa = (i + 1) / (float)pasos * oscuridadMax;
        DrawRing(centro, interior, exterior, 0, 360, 64, Fade(BLACK, alfa));
    }
    float enorme = (float)(GetScreenWidth() + GetScreenHeight());
    DrawRing(centro, radioLibre + radioDegradado, enorme, 0, 360, 64, Fade(BLACK, oscuridadMax));
}

void dibujarEscena() {
    ClearBackground(BLACK);
    camara.target.x = jugadorPixeles.x + tamanoCelda / 2.0f;
    camara.target.y = jugadorPixeles.y + tamanoCelda / 2.0f;
    camara.offset.x = GetScreenWidth() / 2.0f;
    camara.offset.y = GetScreenHeight() / 2.0f;

    BeginMode2D(camara);
        dibujarMapa(listaMapas[mapaActual].celdas);
        dibujarPanelesMundo();
        dibujarEnigmasIsaiMundo(); // [PARTE DE ISAI]: Renderizado en mundo de notas, palancas y altares
        dibujarObjetos();
        dibujarMapa(listaMapas[mapaActual].capa2);
        dibujarSimbolos();
        dibujarNPCs();
        dibujarJugador();
    EndMode2D();
}

void dibujarNPCs() {
    for (auto& npc : npcs) {
        if (npc.mapa != mapaActual) continue;
        float escala = 1.2f;
        float ancho = tamanoCelda * escala, alto = tamanoCelda * escala;
        Rectangle src = {0, 0, (float)npc.sprite.width, (float)npc.sprite.height};
        Rectangle dst = {npc.posicion.x * tamanoCelda + (tamanoCelda - ancho) / 2.0f, npc.posicion.y * tamanoCelda + tamanoCelda - alto, ancho, alto};
        DrawTexturePro(npc.sprite, src, dst, {0, 0}, 0, WHITE);
    }
}

void detectarNPC() {
    if (conversacionActiva) return;
    npcCercano = nullptr;
    for (auto& npc : npcs) {
        if (npc.mapa != mapaActual) continue;
        if (abs(jugadorPos.x - npc.posicion.x) + abs(jugadorPos.y - npc.posicion.y) <= 1) {
            npcCercano = &npc;
            break;
        }
    }
    if (npcCercano != nullptr && !conversacionActiva) {
        DrawText("Hablar [Q]", GetScreenWidth() / 2 - 70, GetScreenHeight() - 100, 25, RED);
        if (IsKeyPressed(KEY_Q)) iniciarConversacion(*npcCercano);
    }
}

void Vida() {
    float escala = 5.0f;
    for (int i = 0; i < jugador.vidaMax; i++) {
        float restante = jugador.vida - i;
        Texture2D tex = Hrt_empty;
        if (restante >= 1.0f) tex = Hrt_full;
        else if (restante >= 0.5f) tex = Hrt_half;
        DrawTextureEx(tex, {20 + i * tex.width * escala, 20}, 0.0f, escala, WHITE);
    }
}

void actualizarNombreSala() {
    if (mapaActual != salaAnterior) {
        salaAnterior = mapaActual;
        tiempoNombre = 1.0f;
    }
}

void dibujarNombreSala() {
    if (tiempoNombre <= 0.0f) return;
    string nombre = listaMapas[mapaActual].nombre;
    if (nombre == "") return;

    tiempoNombre -= GetFrameTime();
    float alfa = (tiempoNombre > 0.5f) ? 1.0f : (tiempoNombre / 0.5f);
    int tamanio = 40;
    int ancho = MeasureText(nombre.c_str(), tamanio);
    int x = (GetScreenWidth() - ancho) / 2, y = 80;

    DrawRectangle(x - 30, y - 15, ancho + 60, tamanio + 30, Fade(BLACK, 0.6f * alfa));
    DrawText(nombre.c_str(), x, y, tamanio, Fade(WHITE, alfa));
}

string LeerNota(const string& ruta) {
    ifstream archivo(ruta);
    if (!archivo) return "Error";
    stringstream buff;
    buff << archivo.rdbuf();
    return buff.str();
}

void Codex(Rectangle dstDiario) {
    DrawTextEx(fuenteDiario, "CODEX", {dstDiario.x + 320.0f, dstDiario.y + 70.0f}, 100.0f, 1.0f, Color{65, 54, 39, 255});
    DrawTextEx(fuenteNotas, codex[paginaCodex].tituloC.c_str(), {dstDiario.x + 100, dstDiario.y + 200}, 40, 1.0f, BROWN);
    string textoC = LeerNota(codex[paginaCodex].texto);
    Rectangle FlechaIzq = {0.0f, 0.0f, (float)texturaFlechaDiario.width, (float)texturaFlechaDiario.height};
    Rectangle BIzq = {dstDiario.x + 10, dstDiario.y + dstDiario.height * 0.5f - 40, 80, 80};
    Rectangle FlechaDer = {0.0f, 0.0f, -(float)texturaFlechaDiario.width, (float)texturaFlechaDiario.height};
    Rectangle BDer = {dstDiario.x + dstDiario.width - 90, dstDiario.y + dstDiario.height * 0.5f - 40, 80, 80};
    DrawTexturePro(texturaFlechaDiario, FlechaIzq, BIzq, {0.0f, 0.0f}, 0.0f, WHITE);
    DrawTexturePro(texturaFlechaDiario, FlechaDer, BDer, {0.0f, 0.0f}, 0.0f, WHITE);
    DrawTextEx(fuenteNotas, textoC.c_str(), {(float)(dstDiario.x + 120), (float)(dstDiario.y + 250)}, 30, 1, BLACK);

    if (CheckCollisionPointRec(GetMousePosition(), BIzq) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        if (paginaCodex > 0) { PlaySound(sonidoPagina); paginaCodex--; }
    }
    if (CheckCollisionPointRec(GetMousePosition(), BDer) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        if (paginaCodex < (int)codex.size() - 1 && codex[paginaCodex + 1].desbloqueado) {
            PlaySound(sonidoPagina); paginaCodex++;
        }
    }
    string paginaTexto = to_string(paginaCodex + 1) + "/" + to_string(codex.size());
    DrawText(paginaTexto.c_str(), (int)dstDiario.x + dstDiario.width - 150, (int)dstDiario.y + dstDiario.height - 50, 25, BLACK);
}

void InicializarNPCs(int personajeSeleccionado) {
    for (auto& npc : npcs) {
        liberarArbol(npc.raizDialogo);
        if (IsTextureValid(npc.sprite)) UnloadTexture(npc.sprite);
        if (IsTextureValid(npc.retrato)) UnloadTexture(npc.retrato);
    }
    npcs.clear();
    npcCercano = nullptr;
    nodoActual = nullptr;
    conversacionActiva = false;

    NPC npc1;
    npc1.nombre = "Henry";
    npc1.sprite = LoadTexture("assets/images/Game/npc/npc1.png");
    npc1.retrato = LoadTexture("assets/images/Game/npc/retratoPrueba.png");
    npc1.posicion = {1, 3};
    npc1.mapa = 4;
    npc1.raizDialogo = crearNodo("NPC", "¿Como llegaste hasta aca?. Es peligroso, deberias irte", "[1] Vine a sacarlos", "[2] ¿Y los demas?");
    npc1.raizDialogo->izquierdo = crearNodo("NPC", "Entonces ve con cuidado");
    npc1.raizDialogo->derech = crearNodo("NPC", "Deben estar en las otras habitaciones. A veces escucho sus murmullos");
    npc1.raizDialogo->izquierdo->izquierdo = crearNodo("PROTA: ", "Volvere");
    npc1.raizDialogo->derech->derech = crearNodo("PROTA: ", "Ire a buscarlos");
    npcs.push_back(npc1);

    NPC npc2;
    npc2.nombre = "Mark";
    npc2.sprite = LoadTexture("assets/images/Game/npc/npc3.png");
    npc2.retrato = LoadTexture("assets/images/Game/npc/retratoPrueba.png");
    npc2.posicion = {4, 3};
    npc2.mapa = 5;
    npc2.raizDialogo = crearNodo("NPC", "¿Como es que no te han atrapado?. Bueno, no importa. Debemos irnos", "[1] Primero reunire a los demas", "[2] (seguir)");
    npc2.raizDialogo->izquierdo = crearNodo("NPC", "Ten cuidado. Es facil perderse aqui", "[1] Entiendo", "[2] No es problema para mi Bv");
    npc2.raizDialogo->derech = crearNodo("NPC", "Ve con cuidado");
    npc2.raizDialogo->izquierdo->izquierdo = crearNodo("NPC", "Ve con cuidado");
    npc2.raizDialogo->izquierdo->derech = crearNodo("NPC", "Admiro tu seguridad");
    npcs.push_back(npc2);

    NPC npc3;
    npc3.nombre = "Fatima";
    npc3.sprite = LoadTexture("assets/images/Game/npc/npc2.png");
    npc3.retrato = LoadTexture("assets/images/Game/npc/retratoPrueba.png");
    npc3.posicion = {1, 3};
    npc3.mapa = 6;
    npc3.raizDialogo = crearNodo("NPC", "En serio eres tu!", "[1] Si, lo soy Bv", "[2] Hay que salir de aqui");
    npc3.raizDialogo->izquierdo = crearNodo("NPC", "No hay duda de ello");
    npc3.raizDialogo->izquierdo->izquierdo = crearNodo("NPC", "Me alegra que estes bien");
    npc3.raizDialogo->derech = crearNodo("NPC", "Andando. ¿Ya liberaste al resto?");
    npcs.push_back(npc3);

    NPC npc4;
    npc4.nombre = "Dushya";
    npc4.sprite = LoadTexture("assets/images/Game/npc/npc2.png");
    npc4.retrato = LoadTexture("assets/images/Game/npc/retrato.png");
    npc4.posicion = {4, 2};
    npc4.mapa = 9;
    npc4.raizDialogo = crearNodo("NPC", "...", "[1]...", "[2]...?");
    npc4.raizDialogo->izquierdo = crearNodo("PROTA: ", "(Supongo que me seguira en silencio)");
    npc4.raizDialogo->derech = crearNodo("PROTA: ", ":/");
    npcs.push_back(npc4);
}

vector<items> InventarioDentro;
priority_queue<items, vector<items>, compararPrioridad> colaInventario;

void dibujarObjetos() {
    for (auto& obj : objetosMapa) {
        if (obj.recogido || obj.mapa != mapaActual) continue;
        float escala = 0.10f;
        float ancho = obj.objeto.icono.width * escala, alto = obj.objeto.icono.height * escala;
        Rectangle src = {0, 0, (float)obj.objeto.icono.width, (float)obj.objeto.icono.height};
        Rectangle dst = {obj.posicion.x * tamanoCelda + (tamanoCelda - ancho) / 2, obj.posicion.y * tamanoCelda + (tamanoCelda - alto) / 2, ancho, alto};
        DrawTexturePro(obj.objeto.icono, src, dst, {0, 0}, 0, WHITE);
    }
}

void recogerObjetos() {
    if (conversacionActiva || diarioAbierto || panelAbierto() || mostrandoEnigma || notaPistaAbierta != -1) return;
    for (auto& obj : objetosMapa) {
        if (obj.recogido || obj.mapa != mapaActual) continue;
        if (abs(jugadorPos.x - obj.posicion.x) + abs(jugadorPos.y - obj.posicion.y) <= 1) {
            DrawText("Presiona E para recoger", GetScreenWidth() / 2 - 120, GetScreenHeight() - 100, 20, RED);
            if (IsKeyPressed(KEY_E)) {
                obj.recogido = true;
                InventarioDentro.push_back(obj.objeto);
                colaInventario.push(obj.objeto);
                MensajeLlave("Has encontrado: " + obj.objeto.nombre, GOLD);
            }
        }
    }
}

void InicializarObjetos() {
    objetosMapa.clear();
    objetosMapa.push_back({llaveC, 7, {5, 5}, false});
    objetosMapa.push_back({llaveD, 8, {23, 5}, false});
    objetosMapa.push_back({llaveT, 8, {1, 7}, false});
    objetosMapa.push_back({llaveP, 7, {35, 11}, false});
}

void inicializarPuertasLlaves() {
    puertasllaves.clear();
    puertasllaves.push_back({3, {4, 0}, llaveC.nombre, simboloCorazon});
    puertasllaves.push_back({3, {12, 0}, llaveD.nombre, simboloDiamante});
    puertasllaves.push_back({3, {4, 6}, llaveT.nombre, simboloTrebol});
    puertasllaves.push_back({3, {12, 6}, llaveP.nombre, simboloPica});
}

void MensajeLlave(const string& texto, Color color) {
    mensajellave = texto;
    tiempoMensajeLlave = 3.0f;
    colorMensaje = color;
}

void dibujarMensajeLlave() {
    if (tiempoMensajeLlave <= 0.0f) return;
    tiempoMensajeLlave -= GetFrameTime();
    if (tiempoMensajeLlave < 0.0f) tiempoMensajeLlave = 0.0f;

    float ancho = 650.0f, alto = 65.0f;
    float x = (GetScreenWidth() - ancho) / 2.0f, y = (GetScreenHeight() - alto) / 2.0f;
    DrawRectangle((int)x, (int)y, (int)ancho, (int)alto, Fade(BLACK, 0.85f));
    DrawRectangleLinesEx({x, y, ancho, alto}, 3, colorMensaje);
    int tamTexto = 24;
    DrawText(mensajellave.c_str(), (int)(x + (ancho - MeasureText(mensajellave.c_str(), tamTexto)) / 2), (int)(y + 20), tamTexto, colorMensaje);
}

void dibujarSimbolos() {
    for (const auto& puerta : puertasllaves) {
        if (puerta.mapa != mapaActual || !IsTextureValid(puerta.simbolo)) continue;
        float tam = 45.0f;
        Rectangle src = {0, 0, (float)puerta.simbolo.width, (float)puerta.simbolo.height};
        Rectangle dst = {puerta.posicion.x * tamanoCelda + (tamanoCelda - tam) / 2.0f, puerta.posicion.y * tamanoCelda - 20.0f, tam, tam};
        DrawTexturePro(puerta.simbolo, src, dst, {0, 0}, 0, WHITE);
    }
}

bool validarLlave(const string& nombreLlave) {
    for (const auto& item : InventarioDentro) {
        if (item.nombre == nombreLlave) return true;
    }
    return false;
}

void Inventario(Rectangle dstDiario) {
    priority_queue<items, vector<items>, compararPrioridad> colaTemporal = colaInventario;
    vector<items> objetosOrdenados;
    while (!colaTemporal.empty()) {
        objetosOrdenados.push_back(colaTemporal.top());
        colaTemporal.pop();
    }

    float iniciox = dstDiario.x + dstDiario.width * 0.13f;
    float inicioy = dstDiario.y + dstDiario.height * 0.180f;
    float espacio = dstDiario.width * 0.012f;
    int indice = 0;
    const int columnas = 4, filas = 5;
    items* itemHover = nullptr;
    Color ocupado = {93, 59, 47, 255};

    DrawTextEx(fuenteDiario, "ITEMS", {dstDiario.x + 350.0f, dstDiario.y + 70.0f}, 100.0f, 1.0f, Color{65, 54, 39, 255});
    float slotx = (float)texturaSlot.width, sloty = (float)texturaSlot.height;
    Vector2 mouse = GetMousePosition();

    for (int fila = 0; fila < filas; fila++) {
        for (int columna = 0; columna < columnas; columna++) {
            bool ocupados = indice < (int)objetosOrdenados.size();
            float x = iniciox + columna * (slotx + espacio);
            float y = inicioy + fila * (sloty + espacio);
            Rectangle slot = {x, y, (float)texturaSlot.width, (float)texturaSlot.height};
            DrawTexturePro(texturaSlot, {0, 0, (float)texturaSlot.width, (float)texturaSlot.height}, slot, {0, 0}, 0, ocupados ? ocupado : WHITE);

            if (ocupados) {
                Texture2D icono = objetosOrdenados[indice].icono;
                float escala = 0.20f;
                float iconw = icono.width * escala, iconoH = icono.height * escala;
                Rectangle src = {0, 0, (float)icono.width, (float)icono.height};
                Rectangle dst = {x + (slotx - iconw) / 2, y + (sloty - iconoH) / 2, iconw, iconoH};
                DrawTexturePro(icono, src, dst, {0, 0}, 0, WHITE);
                if (CheckCollisionPointRec(mouse, slot)) itemHover = &objetosOrdenados[indice];
            }
            indice++;
        }
    }

    if (itemHover != nullptr) {
        float tamTitulo = 28.0f, tamDesc = 20.0f, padding = 15.0f;
        Vector2 tamNombre = MeasureTextEx(fuenteDiario, itemHover->nombre.c_str(), tamTitulo, 1.0f);
        Vector2 tamDescripcion = MeasureTextEx(fuenteDiario, itemHover->descripcion.c_str(), tamDesc, 1.0f);
        float anchoInfo = max(tamNombre.x, tamDescripcion.x) + padding * 2;
        float altoInfo = tamNombre.y + tamDescripcion.y + padding * 3;
        float infox = mouse.x + 20, infoy = mouse.y;
        DrawRectangle(infox, infoy, anchoInfo, altoInfo, Color{65, 54, 39, 240});
        DrawRectangleLinesEx({infox, infoy, anchoInfo, altoInfo}, 2, Color{197, 187, 174, 255});
        DrawTextEx(fuenteDiario, itemHover->nombre.c_str(), {infox + padding, infoy + padding}, tamTitulo, 1.0f, WHITE);
        DrawTextEx(fuenteDiario, itemHover->descripcion.c_str(), {infox + padding, infoy + tamNombre.y + padding * 2}, tamDesc, 1.0f, WHITE);
    }
}

void Notas(Rectangle dstDiario) {
    DrawTextEx(fuenteDiario, "NOTAS", {dstDiario.x + 350.0f, dstDiario.y + 70.0f}, 100.0f, 1.0f, Color{65, 54, 39, 255});
    DrawTextEx(fuenteNotas, notas[paginaNotas].titulo.c_str(), {dstDiario.x + 100, dstDiario.y + 200}, 40, 1.0f, BROWN);
    string textoN = LeerNota(notas[paginaNotas].texto);
    Rectangle FlechaIzq = {0.0f, 0.0f, (float)texturaFlechaDiario.width, (float)texturaFlechaDiario.height};
    Rectangle BIzq = {dstDiario.x + 10, dstDiario.y + dstDiario.height * 0.5f - 40, 80, 80};
    Rectangle FlechaDer = {0.0f, 0.0f, -(float)texturaFlechaDiario.width, (float)texturaFlechaDiario.height};
    Rectangle BDer = {dstDiario.x + dstDiario.width - 90, dstDiario.y + dstDiario.height * 0.5f - 40, 80, 80};
    DrawTexturePro(texturaFlechaDiario, FlechaIzq, BIzq, {0.0f, 0.0f}, 0.0f, WHITE);
    DrawTexturePro(texturaFlechaDiario, FlechaDer, BDer, {0.0f, 0.0f}, 0.0f, WHITE);
    DrawTextEx(fuenteNotas, textoN.c_str(), {(float)(dstDiario.x + 120), (float)(dstDiario.y + 250)}, 30, 1, BLACK);

    if (CheckCollisionPointRec(GetMousePosition(), BIzq) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        if (paginaNotas > 0) { PlaySound(sonidoPagina); paginaNotas--; }
    }
    if (CheckCollisionPointRec(GetMousePosition(), BDer) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        if (paginaNotas < (int)notas.size() - 1 && notas[paginaNotas + 1].desbloqueado) {
            PlaySound(sonidoPagina); paginaNotas++;
        }
    }
    string paginaTexto = to_string(paginaNotas + 1) + "/" + to_string(notas.size());
    DrawText(paginaTexto.c_str(), (int)dstDiario.x + dstDiario.width - 150, (int)dstDiario.y + dstDiario.height - 50, 25, BLACK);
}

Rectangle DistDiario(float& animentrada, float& fo) {
    float velEntrada = 2.0f, x = GetFrameTime();
    if (!cerrando) {
        animentrada += x * velEntrada;
        if (animentrada > 1.0f) animentrada = 1.0f;
    } else {
        animentrada -= x * velEntrada;
        if (animentrada < 0.0f) { animentrada = 0.0f; diarioAbierto = false; cerrando = false; }
    }
    float f = 1.0f - powf(1.0f - animentrada, 3.0f);
    fo = f;
    float anchoPantalla = (float)GetScreenWidth(), altoPantalla = (float)GetScreenHeight();
    float tamy = altoPantalla * 0.93f;
    float Relaspecto = (texturaDiario.height > 0) ? ((float)texturaDiario.width / (float)texturaDiario.height) : (960.0f / 1080.0f);
    float tamx = tamy * Relaspecto;
    float posy = (altoPantalla - tamy) * 0.5f;
    float inicio = anchoPantalla + tamx + 40.0f, fin = anchoPantalla - tamx;
    return {inicio + (fin - inicio) * f, posy, tamx, tamy};
}

void animacionDiario(Texture2D texturaDiario, float& animentrada) {
    float tf = GetFrameTime(), f = 0.0f;
    Rectangle dstDiario = DistDiario(animentrada, f);
    float anchoPantalla = (float)GetScreenWidth();
    Vector2 mousepos = GetMousePosition();
    const char* etiquetas[3] = {"Codex", "Inventario", "Notas"};
    float altoFlecha = 160.0f;
    float anchoFlecha = altoFlecha * ((float)texturaFlechaBlanca.width / (float)texturaFlechaBlanca.height);
    float separacion = 15.0f, baseY = 45.0f;

    for (int i = 0; i < 3; i++) {
        float inicio = dstDiario.x - (anchoFlecha * 0.5f), fin = dstDiario.x - anchoFlecha + 25.0f;
        float sua = 1.0f - powf(1.0f - animFlecha[i], 3.0f);
        float posx = inicio + (fin - inicio) * sua;
        float posy = baseY + i * (altoFlecha + separacion);
        Rectangle rectFlecha = {posx, posy, anchoFlecha, altoFlecha};
        bool hoverFlecha = CheckCollisionPointRec(mousepos, rectFlecha) && !CheckCollisionPointRec(mousepos, dstDiario);

        float obj = (hoverFlecha || i == seccionA) ? 1.0f : 0.0f;
        if (animFlecha[i] < obj) animFlecha[i] = min(obj, animFlecha[i] + tf * 8.0f);
        else if (animFlecha[i] > obj) animFlecha[i] = max(obj, animFlecha[i] - tf * 8.0f);

        if (IsTextureValid(texturaFlechaBlanca)) {
            DrawTexturePro(texturaFlechaBlanca, {0, 0, (float)texturaFlechaBlanca.width, (float)texturaFlechaBlanca.height}, rectFlecha, {0, 0}, 0, WHITE);
        } else {
            DrawRectangleRec(rectFlecha, (i == seccionA) ? BLACK : RED);
        }

        int postexto = MeasureText(etiquetas[i], 30);
        DrawText(etiquetas[i], (int)(rectFlecha.x + (rectFlecha.width - postexto) * 0.15f), (int)(rectFlecha.y + (rectFlecha.height - 30) * 0.5f), 30, BLACK);

        if (hoverFlecha && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            PlaySound(sonidoPagina);
            seccionA = i;
        }
    }

    float altoRoja = 150.0f;
    float anchoRoja = altoRoja * ((float)texturaFlechaRoja.width / (float)texturaFlechaRoja.height);
    float inicioRoja = dstDiario.x - (anchoRoja * 0.5f), finRoja = dstDiario.x - anchoRoja + 25.0f;
    float mFueraR = anchoPantalla + anchoRoja + 40.0f;
    float suaCerrar = 1.0f - pow(1.0f - animCerrar, 3.0f);
    float DestR = inicioRoja + (finRoja - inicioRoja) * suaCerrar;
    float posYR = dstDiario.y + dstDiario.height - altoRoja - 45.0f;
    Rectangle rectRoja = {mFueraR + (DestR - mFueraR) * f, posYR, anchoRoja, altoRoja};
    bool hoverRoja = CheckCollisionPointRec(mousepos, rectRoja) && !CheckCollisionPointRec(mousepos, dstDiario);

    if (IsTextureValid(texturaFlechaRoja)) {
        DrawTexturePro(texturaFlechaRoja, {0, 0, (float)texturaFlechaRoja.width, (float)texturaFlechaRoja.height}, rectRoja, {0, 0}, 0, WHITE);
    } else {
        DrawRectangleRec(rectRoja, RED);
    }
    DrawText("Cerrar", (int)(rectRoja.x + (rectRoja.width - MeasureText("Cerrar", 30)) * 0.15f), (int)(rectRoja.y + (rectRoja.height - 30) * 0.5f), 30, BLACK);

    if (hoverRoja && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        PlaySound(sonidoPagina);
        cerrando = true;
    }

    if (IsTextureValid(texturaDiario)) {
        DrawTexturePro(texturaDiario, {0, 0, (float)texturaDiario.width, (float)texturaDiario.height}, dstDiario, {0, 0}, 0, WHITE);
    }

    if (seccionA == 0) Codex(dstDiario);
    else if (seccionA == 1) Inventario(dstDiario);
    else if (seccionA == 2) Notas(dstDiario);
}

void Diario(float& animentrada) { animacionDiario(texturaDiario, animentrada); }

void validarDiario() {
    float tf = GetFrameTime(), anchoPantalla = (float)GetScreenWidth();
    Vector2 mousepos = GetMousePosition();
    float altoB = 150.0f, anchoB = altoB * ((float)texturaFlechaBlanca.width / (float)texturaFlechaBlanca.height);
    float InicioB = anchoPantalla - (anchoB * 0.5f), finB = anchoPantalla - anchoB + 25.0f;
    float posBx = InicioB + (finB - InicioB) * animDiario;
    if (animFlecha[0] == 0.0f) posBx = InicioB;

    Rectangle rectB = {posBx, 50.0f, anchoB, altoB};
    bool hoverB = CheckCollisionPointRec(mousepos, rectB);

    if (!conversacionActiva) {
        if (IsTextureValid(texturaFlechaBlanca)) {
            DrawTexturePro(texturaFlechaBlanca, {0, 0, (float)texturaFlechaBlanca.width, (float)texturaFlechaBlanca.height}, rectB, {0, 0}, 0, WHITE);
        } else {
            DrawRectangleRec(rectB, WHITE);
        }
        DrawText("Diario", (int)(rectB.x + (rectB.width - MeasureText("Diario", 30)) * 0.15f), (int)(rectB.y + (rectB.height - 30) * 0.5f), 30, hoverB ? RED : BLACK);
    }

    if (!diarioAbierto) {
        float objB = hoverB ? 1.0f : 0.0f;
        if (animDiario < objB) animDiario = min(objB, animDiario + tf * 5.0f);
        else if (animDiario > objB) animDiario = max(objB, animDiario - tf * 5.0f);

        if (hoverB && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            PlaySound(sonidoPagina);
            diarioAbierto = true; cerrando = false; animentrada = 0.0f; animDiario = 0.0f; seccionA = 0;
            animFlecha[0] = 1.0f; animFlecha[1] = 0.0f; animFlecha[2] = 0.0f; animFlecha[3] = 0.0f;
        }
    } else {
        Diario(animentrada);
    }
}

void Dialogos(Texture2D texturaRetrato, const string& nombre, const string& texto) {
    string nombreMostrar = nombre, textoMostrar = texto;
    if (texto.find("PROTA: ") == 0) {
        nombreMostrar = prota; textoMostrar = texto.substr(7);
    }

    float cajaX = 20, cajaY = GetScreenHeight() - 250, cajaW = GetScreenWidth() - 40, cajaH = 220;
    DrawRectangle(cajaX, cajaY, cajaW, cajaH, BLACK);
    DrawRectangleLinesEx({cajaX, cajaY, cajaW, cajaH}, 4, RAYWHITE);

    Rectangle nombreBox = {cajaX + 10, cajaY - 75, 220, 60};
    DrawRectangleRec(nombreBox, BLACK);
    DrawRectangleLinesEx(nombreBox, 3, RAYWHITE);
    DrawText(nombreMostrar.c_str(), nombreBox.x + 20, nombreBox.y + 15, 30, RAYWHITE);
    DrawTextEx(fuenteDialogos, textoMostrar.c_str(), {cajaX + 30, cajaY + 40}, 35, 1, WHITE);
    DrawText(">", cajaX + cajaW - 50, cajaY + cajaH - 50, 40, RAYWHITE);
    Opciones();
}

void conversacion() {
    if (!conversacionActiva || npcCercano == nullptr) return;
    if (nodoActual != nullptr) {
        string textoMostrar = nodoActual->texto;
        if (nodoActual->hablante == "PROTA" || nodoActual->hablante == "PROTA: ") textoMostrar = "PROTA: " + textoMostrar;
        Dialogos(npcCercano->retrato, npcCercano->nombre, textoMostrar);
    } else if (!npcCercano->dialogos.empty() && lineaDialogo >= 0 && lineaDialogo < (int)npcCercano->dialogos.size()) {
        Dialogos(npcCercano->retrato, npcCercano->nombre, npcCercano->dialogos[lineaDialogo]);
    }
}

void iniciarConversacion(NPC& npc) {
    if (npc.raizDialogo == nullptr && npc.dialogos.empty()) return;
    npcCercano = &npc; conversacionActiva = true; nodoActual = npc.raizDialogo; lineaDialogo = 0; opcionDialogo = 0;
}

void manejarArbolDialogos() {
    if (!conversacionActiva || nodoActual == nullptr) return;
    bool dialogoIz = nodoActual->izquierdo != nullptr, dialogoDE = nodoActual->derech != nullptr;
    if (dialogoIz && dialogoDE) {
        if (IsKeyPressed(KEY_KP_1) || IsKeyPressed(KEY_ONE)) nodoActual = nodoActual->izquierdo;
        else if (IsKeyPressed(KEY_KP_2) || IsKeyPressed(KEY_TWO)) nodoActual = nodoActual->derech;
    } else if (dialogoIz || dialogoDE) {
        if (IsKeyPressed(KEY_SPACE)) nodoActual = dialogoIz ? nodoActual->izquierdo : nodoActual->derech;
    } else if (IsKeyPressed(KEY_SPACE)) {
        conversacionActiva = false; nodoActual = nullptr; npcCercano = nullptr;
    }
}

void Opciones() {
    if (!conversacionActiva || nodoActual == nullptr || nodoActual->izquierdo == nullptr || nodoActual->derech == nullptr) return;
    float x = 70.0f, y = GetScreenHeight() - 140.0f;
    DrawTextEx(fuenteDialogos, nodoActual->OpcionIZ.c_str(), {x, y}, 28, 1, YELLOW);
    DrawTextEx(fuenteDialogos, nodoActual->OpcionDE.c_str(), {x, y + 45}, 28, 1, YELLOW);
}

void liberarArbol(NodoDialogos* nodo) {
    if (nodo == nullptr) return;
    liberarArbol(nodo->izquierdo); liberarArbol(nodo->derech); delete nodo;
}

void actualizarDialogos() {
    if (!conversacionActiva || npcCercano == nullptr) return;
    if (nodoActual != nullptr) manejarArbolDialogos();
    else if (!npcCercano->dialogos.empty() && IsKeyPressed(KEY_SPACE)) {
        lineaDialogo++;
        if (lineaDialogo >= (int)npcCercano->dialogos.size()) {
            conversacionActiva = false; lineaDialogo = 0; npcCercano = nullptr;
        }
    }
}

bool ValidarFinalBueno() {
    for (int i = 0; i < 4; i++) {
        if (!habitacionesAbiertas[i]) return false;
    }
    return true;
}

void pantallaCarga(int progreso) {
    ClearBackground(BLACK);
    if (progreso > 100) progreso = 100;
    int anchoPantalla = GetScreenWidth(), altoPantalla = GetScreenHeight();
    int anchoBarra = (int)(anchoPantalla * 0.6f), altoBarra = 50;
    int xBarra = (anchoPantalla - anchoBarra) / 2, yBarra = (altoPantalla - altoBarra) / 2;

    const char *texto = "CARGANDO...";
    DrawText(texto, (anchoPantalla - MeasureText(texto, 60)) / 2, yBarra - 230, 60, WHITE);

    float avance = progreso / 100.0f;
    DrawRectangle(xBarra, yBarra, anchoBarra, altoBarra, DARKGRAY);
    DrawRectangle(xBarra, yBarra, (int)(anchoBarra * avance), altoBarra, GREEN);
    DrawRectangleLines(xBarra, yBarra, anchoBarra, altoBarra, WHITE);

    int frame = (int)(GetTime() * 10) % 6;
    Texture2D t = framesCarga[frame];
    float escala = 5.0f, w = t.width * escala, h = t.height * escala;
    DrawTexturePro(t, {0, 0, (float)t.width, (float)t.height}, {xBarra + anchoBarra * avance - w / 2.0f, yBarra - h + 20.0f, w, h}, {0, 0}, 0, WHITE);

    const char *porcentaje = TextFormat("%d%%", progreso);
    DrawText(porcentaje, (anchoPantalla - MeasureText(porcentaje, 30)) / 2, yBarra + altoBarra + 20, 30, WHITE);
}

Pantalla SeleccionPersonaje() {
    ClearBackground(BLACK);
    DrawText("Elige quién explorará el interior de la mansión", GetScreenWidth() / 2 - 260, 150, 30, WHITE);
    DrawText("El otro explorará el exterior", GetScreenWidth() / 2 - 260, 200, 30, WHITE);

    Rectangle P1 = {(float)GetScreenWidth() / 2.0f - 570, (float)GetScreenHeight() / 2.0f - 250, 420, 520};
    Rectangle P2 = {(float)GetScreenWidth() / 2.0f + 150, (float)GetScreenHeight() / 2.0f - 250, 420, 520};
    Vector2 mouse = GetMousePosition();
    bool hover1 = CheckCollisionPointRec(mouse, P1), hover2 = CheckCollisionPointRec(mouse, P2);

    DrawRectangleRec(P1, hover1 ? Color{255, 182, 193, 255} : Color{40, 40, 40, 255});
    DrawRectangleRec(P2, hover2 ? Color{0, 191, 255, 255} : Color{40, 40, 40, 255});
    DrawRectangleLinesEx(P1, 4, hover1 ? RED : DARKGRAY);
    DrawRectangleLinesEx(P2, 4, hover2 ? BLUE : DARKGRAY);

    DrawTexturePro(texturaJugador1, {0, 0, (float)texturaJugador1.width, (float)texturaJugador1.height}, {P1.x + 40, P1.y + 40, P1.width - 80, P1.height - 140}, {0, 0}, 0, hover1 ? WHITE : Color{80, 80, 80, 255});
    DrawTexturePro(texturaJugador2, {0, 0, (float)texturaJugador2.width, (float)texturaJugador2.height}, {P2.x + 40, P2.y + 40, P2.width - 80, P2.height - 140}, {0, 0}, 0, hover2 ? WHITE : Color{80, 80, 80, 255});
    DrawText("Madison", P1.x + 55, P1.y + P1.height - 50, 28, hover1 ? WHITE : GRAY);
    DrawText("Lucio", P2.x + 65, P2.y + P2.height - 50, 28, hover2 ? WHITE : GRAY);

    if (hover1 && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        personajeSeleccionado = 1; TexturasJugadores(1); InicializarNPCs(1); return JUEGO;
    }
    if (hover2 && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        personajeSeleccionado = 2; TexturasJugadores(2); InicializarNPCs(2); return JUEGO;
    }
    return ELEGIRPERSONAJE;
}

bool BotonMenu(Rectangle r, const char* texto) {
    bool hover = CheckCollisionPointRec(GetMousePosition(), r);
    DrawRectangleRounded(r, 0.5f, 12, Fade(BLACK, hover ? 0.80f : 0.55f));
    DrawRectangleRoundedLinesEx(r, 0.5f, 12, hover ? 4.0f : 2.5f, hover ? WHITE : LIGHTGRAY);
    int tam = 30;
    DrawText(texto, (int)(r.x + (r.width - MeasureText(texto, tam)) / 2), (int)(r.y + (r.height - tam) / 2), tam, hover ? WHITE : LIGHTGRAY);
    if (hover) {
        float cy = r.y + r.height / 2;
        DrawTriangle({r.x - 35, cy - 14}, {r.x - 35, cy + 14}, {r.x - 12, cy}, WHITE);
        DrawTriangle({r.x + r.width + 35, cy - 14}, {r.x + r.width + 12, cy}, {r.x + r.width + 35, cy + 14}, WHITE);
    }
    return hover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

Pantalla pantallaMenu() {
    if (!cambiandoFondo) {
        tiempoFondoMenu += GetFrameTime();
        if (tiempoFondoMenu >= duracionFondoMenu) {
            tiempoFondoMenu = 0.0f; cambiandoFondo = true; oscureciendoFondo = true;
        }
    }
    if (cambiandoFondo) {
        if (oscureciendoFondo) {
            opacidadFondo += GetFrameTime() * 2.0f;
            if (opacidadFondo >= 1.0f) {
                opacidadFondo = 1.0f; fondoMenuActual = (fondoMenuActual + 1) % (int)FondosMenu.size(); oscureciendoFondo = false;
            }
        } else {
            opacidadFondo -= GetFrameTime() * 2.0f;
            if (opacidadFondo <= 0.0f) { opacidadFondo = 0.0f; cambiandoFondo = false; }
        }
    }
    Texture2D fondo = FondosMenu[fondoMenuActual];
    DrawTexturePro(fondo, {0, 0, (float)fondo.width, (float)fondo.height}, {0, 0, (float)GetScreenWidth(), (float)GetScreenHeight()}, {0, 0}, 0, WHITE);
    DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Fade(BLACK, opacidadFondo));

    const char *texto = "ENIGMA MANOR";
    int x = (GetScreenWidth() - MeasureText(texto, 90)) / 6;
    DrawText(texto, x, 300, 90, WHITE);

    if (BotonMenu({350, 450, 400, 70}, "NEW GAME")) {
        GameOver(); remove(archivoGuardado.c_str()); personajeSeleccionado = 0; return ELEGIRPERSONAJE;
    }
    if (BotonMenu({350, 550, 400, 70}, "CONTINUE")) {
        if (cargarPartida()) return JUEGO;
    }
    if (BotonMenu({350, 650, 400, 70}, "SALIR")) return SALIR;
    return MENU;
}

void mapa() {
    ClearBackground(BLACK);
    if (invulnerable > 0.0f) invulnerable -= GetFrameTime();

    manejarEnigma();
    manejarEnigmasIsai(); // [PARTE DE ISAI]: Actualiza palancas, altares de colores y notas con pistas
    manejarMimic();
    manejarPaneles();

    // [PARTE DE ISAI]: Bloquea movimiento del jugador mientras lee una nota de pista
    if (!mostrandoEnigma && notaPistaAbierta == -1 && !trampaMimic.Despierto_m() && !conversacionActiva && !panelAbierto()) {
        moverJugador();
    }
    if (conversacionActiva) actualizarDialogos();

    actualizarNombreSala();
    revisarTrampas();

    dibujarEscena();
    dibujarOscuridad();

    Vida();
    dibujarNombreSala();
    validarDiario();
    detectarNPC();
    recogerObjetos();
    dibujarUIEnigma();
    dibujarEnigmasIsaiUI(); // [PARTE DE ISAI]: Dibuja prompts, inventario rapido de llaves de color y pergaminos
    dibujarUIMimic();
    dibujarUIPaneles();
    dibujarMensajeLlave();
    conversacion();
}

void GameOver() {
    jugador.vida = jugador.vidaMax;
    invulnerable = 0.0f;
    mensajellave = "";
    tiempoMensajeLlave = 0.0f;

    MapasJuego();
    Capasjuego();
    inicializarPuertasLlaves();
    InventarioDentro.clear();
    InicializarObjetos();
    colaInventario = priority_queue<items, vector<items>, compararPrioridad>();
    mapaActual = 0;
    listaMapas[0].visitada = true;
    salaAnterior = -1;

    jugadorPos = {1, 1};
    jugadorPixeles = celdaAPixeles(jugadorPos);
    jugadorMoviendose = false;

    direccionJugador = NINGUNA;
    frameJugador = 0;
    tiempoFrame = 0.0f;

    mostrandoEnigma = false;
    notaPistaAbierta = -1; // [PARTE DE ISAI]: Reinicio del visor de notas al morir
    mensajeFeedback = "";
    tiempoFeedback = 0.0f;
    pausado = false;
    trampaMimic.Reiniciar_m();
    finalBueno = false;
}

void guardarPartida() {
    if (jugador.vida <= 0) return;
    ofstream archivo(archivoGuardado);
    if (!archivo) return;

    archivo << versionGuardado << " "
            << personajeSeleccionado << " "
            << jugador.vida << " "
            << mapaActual << " "
            << jugadorPos.x << " "
            << jugadorPos.y << " "
            << (int)direccionJugador << endl;

    for (int i = 0; i < numSalas; i++) {
        archivo << listaMapas[i].visitada << " "
                << listaMapas[i].enigma.resuelto << " ";
    }
    archivo << endl;

    for (int i = 0; i < 4; i++) {
        archivo << objetosMapa[i].recogido << " ";
    }
    archivo << endl;
    archivo.close();
}

bool cargarPartida() {
    ifstream archivo(archivoGuardado);
    if (!archivo) return false;

    int version, personaje, mapa, x, y, direccion;
    float vida;
    int visitada[numSalas];
    int resuelto[numSalas];
    int llaves[4];

    archivo >> version >> personaje >> vida >> mapa >> x >> y >> direccion;
    if (archivo.fail() || version != versionGuardado) return false;

    for (int i = 0; i < numSalas; i++) {
        archivo >> visitada[i] >> resuelto[i];
    }
    for (int i = 0; i < 4; i++) {
        archivo >> llaves[i];
    }

    jugador.vida = vida;
    mapaActual = mapa;
    jugadorPos = {x, y};
    jugadorPixeles = celdaAPixeles(jugadorPos);
    direccionJugador = (Direccion)direccion;
    personajeSeleccionado = personaje;
    TexturasJugadores(personaje);
    InicializarNPCs(personaje);
    jugadorMoviendose = false;
    mostrandoEnigma = false;
    invulnerable = 0.0f;
    salaAnterior = -1;

    for (int i = 0; i < numSalas; i++) {
        listaMapas[i].visitada = (visitada[i] == 1);
        listaMapas[i].enigma.resuelto = (resuelto[i] == 1);

        if (listaMapas[i].enigma.existe && listaMapas[i].enigma.resuelto) {
            Enigma& en = listaMapas[i].enigma;
            desbloquearPuerta(en.salaPuerta, en.puertaAbre);
        }
    }
    listaMapas[mapaActual].visitada = true;

    InventarioDentro.clear();
    InicializarObjetos();
    colaInventario = priority_queue<items, vector<items>, compararPrioridad>();
    for (int i = 0; i < 4; i++) {
        if (llaves[i] == 1) {
            objetosMapa[i].recogido = true;
            InventarioDentro.push_back(objetosMapa[i].objeto);
            colaInventario.push(objetosMapa[i].objeto);
        }
    }
    return true;
}

void ReproducirVideo(const char* carpeta, int total, float fps) {
    Texture2D tex = {0};
    int cargado = -1;
    float t = 0;
    while (!WindowShouldClose() && !IsKeyPressed(KEY_ENTER)) {
        t += GetFrameTime();
        int frame = (int)(t * fps);
        if (frame >= total) break;
        if (frame != cargado) {
            UnloadTexture(tex);
            tex = LoadTexture(TextFormat("%s/f%04d.png", carpeta, frame + 1));
            cargado = frame;
        }
        BeginDrawing();
        ClearBackground(BLACK);
        DrawTexturePro(tex, {0, 0, (float)tex.width, (float)tex.height}, {0, 0, (float)GetScreenWidth(), (float)GetScreenHeight()}, {0, 0}, 0, WHITE);
        EndDrawing();
    }
    UnloadTexture(tex);
}

//CLASS PANEL
bool Panel::Cerca() const {
    return mapaActual == sala && puertaBloqueada(salaPuerta, puertaAbre) && abs(jugadorPos.x - pos.x) + abs(jugadorPos.y - pos.y) <= 1;
}

void Panel::Actualizar() {
    if (!abierto) {
        if (Cerca() && !jugadorMoviendose && IsKeyPressed(KEY_E)) { abierto = true; pin = ""; }
        return;
    }
    for (int k = 0; k <= 9; k++) {
        if ((IsKeyPressed(KEY_ZERO + k) || IsKeyPressed(KEY_KP_0 + k)) && pin.size() < 4) pin.push_back('0' + k);
    }
    if (IsKeyPressed(KEY_BACKSPACE) && !pin.empty()) pin.pop_back();
    if (IsKeyPressed(KEY_Q)) abierto = false;
    if ((IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER)) && pin.size() == 4) {
        if (pin == codigo) { desbloquearPuerta(salaPuerta, puertaAbre); abierto = false; }
        pin = "";
    }
}

void Panel::Dibujar() {
    if (!abierto) {
        if (Cerca() && !jugadorMoviendose) {
            DrawRectangle(GetScreenWidth() / 2 - 180, GetScreenHeight() - 100, 360, 40, Fade(BLACK, 0.8f));
            DrawText("Presiona [E] para usar el panel", GetScreenWidth() / 2 - 140, GetScreenHeight() - 90, 20, YELLOW);
        }
        return;
    }
    DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Fade(BLACK, 0.7f));
    float px = GetScreenWidth() / 2.0f - 170, py = GetScreenHeight() / 2.0f - 270;
    DrawText(string(pin.size(), '*').c_str(), px + 100, py, 60, WHITE);

    for (int i = 0; i < 12; i++) {
        Rectangle r = {px + (i % 3) * 120, py + 100 + (i / 3) * 100, 100, 80};
        Color c = DARKGRAY;
        const char* texto = TextFormat("%d", i + 1);
        if (i == 9) { c = RED; texto = "<-"; }
        if (i == 10) { texto = "0"; }
        if (i == 11) { c = GREEN; texto = "OK"; }
        DrawRectangleRec(r, c);
        DrawText(texto, r.x + 30, r.y + 20, 40, WHITE);

        if (CheckCollisionPointRec(GetMousePosition(), r) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            if (i < 9 && pin.size() < 4) pin.push_back('1' + i);
            else if (i == 9 && !pin.empty()) pin.pop_back();
            else if (i == 10 && pin.size() < 4) pin.push_back('0');
            else if (i == 11 && pin.size() == 4) {
                if (pin == codigo) { desbloquearPuerta(salaPuerta, puertaAbre); abierto = false; }
                pin = "";
            }
        }
    }
}

bool panelAbierto() {
    for (auto& p : paneles) if (p.Abierto()) return true;
    return false;
}
void manejarPaneles() { for (auto& p : paneles) p.Actualizar(); }
void dibujarUIPaneles() { for (auto& p : paneles) p.Dibujar(); }
void dibujarPanelesMundo() {
    for (auto& p : paneles) {
        if (p.GetSala() != mapaActual) continue;
        Pos c = p.GetPos();
        bool bloqueada = puertaBloqueada(p.GetSalaPuerta(), p.GetPuertaAbre());
        Rectangle r = {(float)(c.x * tamanoCelda + 20), (float)(c.y * tamanoCelda + 15), 40, 50};
        DrawRectangleRec(r, DARKGRAY);
        DrawRectangle((int)r.x + 8, (int)r.y + 8, 24, 12, bloqueada ? RED : GREEN);
        DrawRectangleLinesEx(r, 2, BLACK);
    }
}