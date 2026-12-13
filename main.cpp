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

#include <cstdlib>      //EJECUTABLE AppImage
#ifdef __linux__        
#include <sys/stat.h>
#endif                  //FIN EJECUTABLE

using namespace std;

//========= CONSTANTES ==========
const int tamanoCelda = 80; // 80x80 pix
    //   MAPA, ENIGMAS Y JUGADOR
const float velocidadJugador = 200.0f;
const float velocidadJugadorCorriendo = 400.0f;
string archivoGuardado = "guardado.txt";
const int numSalas = 10;
const int versionGuardado = 5;

//========= ENUMS ==========
    // OPCIONES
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
    // DIRECCIONES DE MOVIMIENTO
enum Direccion {
    NINGUNA, // INICIO
    ARRIBA,
    ABAJO,
    IZQUIERDA,
    DERECHA
};



//========= STRUCTS ==========
    // Movimiento y vida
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
    Pos pos;            // puerta
    int mapaDestino;    // mapa al que lleva
    Pos llegada;        // donde aparece
};
    // Estructura para los enigmas de cada sala
struct Enigma {
    bool existe = false;
    bool resuelto = false;
    Pos pos;
    string pregunta;
    string opciones[3];
    int respuestaCorrecta; // 0, 1 o 2
    int salaPuerta = -1;   // sala de la puerta que abre
    Pos puertaAbre = {-1, -1};   // celda de la puerta que abre
};
    // Cada mapa controla su propia puerta, su enigma y su control de daño
struct Mapa {
    string nombre;
    vector<vector<int>> celdas; // 0=libre, 1=pared, 2=puerta, 6=enigma, 14,15=trampa
    vector<vector<int>> capa2;
    Enigma enigma;
    int danoEnSala = 0;      // veces que el jugador se lastimo en esta visita
    bool visitada = false;   // ya entro alguna vez a esta sala
};
//codex
struct CodexNotas{
    string tituloC;
    string texto;
    bool desbloqueado;
};
// Inventario
struct items{
    string nombre;
    string descripcion;
    Texture2D icono;
    int prioridad;
};

struct objetoMapa{
    items objeto;
    int mapa;
    Pos posicion;
    bool recogido;
};

struct NodoDialogos{
    string hablante;
    string texto;
    string OpcionIZ;
    string OpcionDE;
    NodoDialogos* izquierdo;
    NodoDialogos* derech;
};

struct NPC{
    int id;
    string nombre;
    Texture2D sprite;
    Texture2D retrato;
    int mapa;
    Pos posicion;
    vector<string> dialogos;
    NodoDialogos* raizDialogo = nullptr;
};
//Estado de una puerta concreta (sala + celda)
struct EstadoPuerta{
    int sala;
    Pos pos;
    bool bloqueada;
};

struct PuertaLlave{
    int mapa;
    Pos posicion;
    string llaveN;
    Texture2D simbolo;
};

bool habitacionesAbiertas[4] = {
    false,
    false,
    false,
    false
};

bool ValidarFinalBueno();

bool finalBueno = false;

vector<PuertaLlave> puertasllaves;

void dibujarMisiones();

NodoDialogos* crearNodo(string hablante, string texto, string OpcionIZ = "", string OpcionDE = ""){
    NodoDialogos* nuevo = new NodoDialogos;
    nuevo->hablante = hablante;
    nuevo-> texto = texto;
    nuevo->OpcionIZ = OpcionIZ;
    nuevo->OpcionDE = OpcionDE;
    nuevo->izquierdo = nullptr;
    nuevo->derech = nullptr;

    return nuevo;
}

struct TablaPuertas{
    vector<EstadoPuerta> cubetas[10];
};

struct NotasTxt{
    string titulo;
    string texto;
    bool desbloqueado;
};

struct notaMapa{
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

//========= CLASES ==========
    // Trampas (clase base)
class Trampas{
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
        void SetSonido(Sound s){ sonido_T = s; tieneSonido_T = true; }
        bool SeActivoAhora() const { return seActivo_T; }
        void ReproducirSonido() const { if(tieneSonido_T) PlaySound(sonido_T); }
};

    // Pinchos (hereda de Trampas): hacen dano solo cuando salen (frame 3)
class Pinchos : public Trampas{
    public:
        Pinchos(vector<Texture2D> fr)
            : Trampas(Pos{0, 0}, 1.0f, 0, 0.0f, 0.4f, fr){}

        bool Activado() const override{
            return frameactual_T >= 3;
        }
};

class Acido : public Trampas{
    public:
        Acido(vector<Texture2D> fr)
            : Trampas(Pos{0, 0}, 0.5f, 0, 0.0f, 0.4f, fr){}

    bool Activado() const override{
        return frameactual_T >= 0;
    }
};

class Mimic : public Trampas{
    private:
        bool despierto_m = false;
    public:
        Mimic(vector<Texture2D> fr)
            : Trampas(Pos{0, 0}, 3.0f, 0, 0.0f, 1.0f, fr){}

        void Despertar_m(){ despierto_m = true; }
        bool Despierto_m() const { return despierto_m; }
        void Reiniciar_m(){
            despierto_m = false;
            frameactual_T = 0;
            tiempoframe_T = 0.0f;
        }

        // Avanza frame a frame solo si ya lo despertaron, y se queda en el ultimo
        void Actualizaranimacion(){
            if(!despierto_m || frames_T.empty()) return;
            tiempoframe_T += GetFrameTime();
            if(tiempoframe_T >= duracionframe_T && frameactual_T < (int)frames_T.size() - 1){
                tiempoframe_T = 0.0f;
                frameactual_T++;
            }
        }

        // Ataca cuando ya llego al ultimo frame
        bool Activado() const override{
            return despierto_m && !frames_T.empty() && frameactual_T >= (int)frames_T.size() - 1;
        }
};



class Panel{
    private:
        int sala;
        Pos pos;
        string codigo;
        int salaPuerta; //Sala Abre
        Pos puertaAbre; //Puerta Abre
        string pin = "";
        bool abierto = false;
    public:
        //Panel(0, {1,4}, "1234", 0, {0,4})
        //SalaC CeldaC Codigo SalaA PuertaA
        Panel(int s, Pos p, string c, int sp, Pos pa)
            : sala(s), pos(p), codigo(c), salaPuerta(sp), puertaAbre(pa){}
        bool Abierto() const {return abierto;}
        bool Cerca() const;
        void Actualizar();
        void Dibujar();

        int GetSala() const { return sala; }
        Pos GetPos() const { return pos; }
        int GetSalaPuerta() const { return salaPuerta; }
        Pos GetPuertaAbre() const { return puertaAbre; }
};


//========= VARIABLES GLOBALES ==========
    //NPC
int npcActual=0;
    // Camara
Camera2D camara = { 0 };
    // Flujo e interfaz
int personajeSeleccionado = 0;
int progreso = 0;     
float progresoReal = 0.0f;            
bool pausado = false;
bool diarioAbierto = false;
bool cerrando = false;
float animDiario = 0.0f;
float animentrada = 0.0f;
float tiempoNombre = 0.0f;        
    // Jugador
string prota = " ";
JUGADOR jugador = {1, 1, 3.0f, 3.0f};
Pos jugadorPos = {1, 1};          
Vector2 jugadorPixeles = {50, 50};
bool jugadorMoviendose = false;
Direccion direccionJugador = NINGUNA;
float invulnerable = 0.0f;        
int frameJugador = 0;            
float tiempoFrame = 0.0f;
    // Mundo
vector<Mapa> listaMapas;
vector<vector<Puerta>> grafo;        // antes: vector<vector<Puerta>>
int mapaActual = 0;
int salaAnterior = -1;
TablaPuertas tablaPuertas;
    // Trampas (se inicializan con sus texturas en main)
Pinchos trampaPinchos(vector<Texture2D>{});
Acido trampaAcido(vector<Texture2D>{});
Mimic trampaMimic(vector<Texture2D>{});
vector<Trampas*> trampas = { &trampaPinchos, &trampaAcido, &trampaMimic };
    // Enigmas
bool mostrandoEnigma = false;
bool conversacionActiva = false;
string mensajeFeedback = "";
float tiempoFeedback = 0.0f;
string mensajellave = "";
float tiempoMensajeLlave = 0.0f;
Color colorMensaje = RAYWHITE;
void MensajeLlave(const string& texto, Color color);
void dibujarMensajeLlave();
    //Diario
int seccionA = 0;
float animFlecha[4] = {1.0f, 0.0f, 0.0f, 0.0f};
float animCerrar = 0.0f;
int paginaCodex = 0;
int paginaNotas = 0;
void InicializarNPCs(int personajeSeleccionado);
void dibujarNPCs();
void detectarNPC();
void Dialogos(Texture2D retrato, const string& nombre, const string&texto);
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

//========= PROTOTIPOS ==========
    // Utilidades
bool mismaPosicion(Pos a, Pos b);
Tamano obtenerTamano(const Mapa& mapa);
Vector2 celdaAPixeles(Pos celda);
    // Recursos
void CargarTexturas();
void CargarSonidos();
void LiberarSonidos();
    // Mapas y grafo
void MapasJuego();
void Capasjuego();
void puerta(int origen, Pos celda, int destino, Pos llegada);
bool esTransitable(const Mapa& mapa, Pos posicion);
void revisarPuerta();
int buscarPuerta(int sala, Pos pos);
void revisarTrampas();
                    //hash
int hashPuerta(int sala, Pos p);
void bloquearPuerta(int sala, Pos pos);
void desbloquearPuerta(int sala, Pos pos);
bool puertaBloqueada(int sala, Pos pos);
void inicializarPuertasLlaves();
    // Jugador
bool moverHaciaObjetivo(Vector2& posicionActual, Vector2 objetivo, float velocidad);
void moverJugador();
void QuitarVida(float cantidad);
void Curar(float cantidad);
    // Enigmas
bool jugadorCercaDeEnigma();
void manejarEnigma();
void dibujarUIEnigma();
    // Dibujo
void dibujarSimbolos();
bool validarLlave(const string& nombreLlave);
void dibujarMapa(const vector<vector<int>>& matriz);
void dibujarJugador();
void dibujarObjetos();
void InicializarObjetos();
void dibujarOscuridad();
void dibujarEscena();
    // HUD
void Vida();
void actualizarNombreSala();
void dibujarNombreSala();
    // Diario
bool validarLlave(const string& nombreLlave);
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
void manejarArbolDialogos();
void actualizarDialogos();
void conversacion();
    // Pantallas y flujo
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

//========== RECURSOS ========
Sound CAIDAVID;
    //Carga
Texture2D framesCarga[6];
    //SONIDOs
Sound sonidoPuerta;
Sound sonidoCorrer;
Sound sonidoCaminar;
Music musicaFondo;
Sound sonidoSpikes;
Sound sonidorobloc;
Sound sonidoPagina;
    //TEXTURA
    //Jugador
Texture2D texturaJugador1;
Texture2D texturaJugador2;

//NPC
Texture2D NPCsprite;
Texture2D texturaRetrato;
Texture2D retratoProta;

Texture2D texturaPlay;
    //Mapa
Texture2D texturaPared;
Texture2D texturaPared2;
Texture2D texturaz;
Texture2D texturad;
Texture2D texturaPiso;
Texture2D texturaPuerta;
Texture2D texturaDiario;
Texture2D texturaSlot;
Texture2D texturaFlechaBlanca;
Texture2D texturaFlechaRoja;
Texture2D texturaFlechaDiario;
Texture2D texturaCursor;
Texture2D texturaNota;
    //Interiores
Texture2D CamaA;
Texture2D CamaA_A;
Texture2D CamaA_R;
Texture2D CamaB;
Texture2D CamaB_A;
Texture2D CamaB_R;
Texture2D V;

Texture2D Pdr;
Texture2D Piz;
Texture2D D1;
Texture2D D2;
Texture2D D3;
Texture2D Col;
    //Vida
Texture2D Hrt_empty;
Texture2D Hrt_full;
Texture2D Hrt_half;
    //Animacion Jugador
Texture2D DOWN1, DOWN2, DOWN3, DOWN4, DOWN5, DOWN6;// Abajo
Texture2D LF1, LF2, LF3, LF4, LF5, LF6;// Derecha e Izquierda
Texture2D UP1, UP2, UP3, UP4, UP5, UP6;// Arriba
    //Trampa
Texture2D spikes_0;
Texture2D spikes_1;
Texture2D spikes_2;
Texture2D spikes_3;

Texture2D acid1;
Texture2D acid2;
Texture2D acid3;
Texture2D acid4;

Texture2D mimic1;
Texture2D mimic2;
Texture2D mimic3;

Texture2D menu_Tx;;
Texture2D menu_Ty;
Texture2D menu_Tz;
Font fuenteDiario;
Font fuenteNotas;
Font fuenteDialogos;

Texture2D simboloCorazon;
Texture2D simboloDiamante;
Texture2D simboloTrebol;
Texture2D simboloPica;

items llaveC;
items llaveD;
items llaveT;
items llaveP;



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
    SetWindowIcon(icono);
    UnloadImage(icono);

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
    /*inicializarNotas();
    for(size_t i = 1; i<notas.size(); i++){
        notas[i].desbloqueado = false;
    }*/

    listaMapas[0].visitada = true;   // primera sala marcada como visitada
    jugadorPixeles = celdaAPixeles(jugadorPos);

    camara.zoom = 1.0f;
    camara.rotation = 0.0f;

    trampaPinchos = Pinchos(vector<Texture2D>{spikes_0, spikes_1, spikes_2, spikes_3});
    trampaPinchos.SetSonido(sonidoSpikes);
    trampaAcido = Acido(vector<Texture2D>{acid1, acid2, acid3, acid4});
    trampaMimic = Mimic(vector<Texture2D>{mimic1, mimic2, mimic3, mimic3});

    //Audio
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
        if (IsKeyPressed(KEY_F11)) {
            ToggleFullscreen();
        }
        if (IsKeyPressed(KEY_F4)) {
            CloseWindow();
        }
        if (PantallaActual == SALIR) break;
        BeginDrawing();
        switch (PantallaActual) {
            case CARGA:
                progresoReal += GetFrameTime() * 10.0f;   // 100 / 20 = 5 segundos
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
                    if(pausado) guardarPartida();
                }
                if (!pausado) {
                    mapa();
                    if (jugador.vida <= 0) {
                        remove(archivoGuardado.c_str());   // muerto: se borra el guardado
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
                DrawText("GAME OVER", GetScreenWidth()/2 - 150, GetScreenHeight()/2 - 80, 60, RED);
                DrawText("Presiona [Enter] para reintentar", GetScreenWidth()/2 - 230, GetScreenHeight()/2 + 10, 30, WHITE);
                if (IsKeyPressed(KEY_ENTER)) {
                    GameOver();
                    PantallaActual = JUEGO;
                }
                break;
        }

        DrawTexture(texturaCursor, (int)mouse.x, (int)mouse.y, WHITE);

        EndDrawing();
    }

    guardarPartida();

    for(auto& npc : npcs){
        liberarArbol(npc.raizDialogo);
        UnloadTexture(npc.sprite);
        UnloadTexture(npc.retrato);
    }
    npcs.clear();
    LiberarSonidos();
    UnloadTexture(texturaPlay);
    for (Texture2D& t : FondosMenu) UnloadTexture(t);
    UnloadMusicStream(musicaFondo);
    for (int i = 0; i < 6; i++) UnloadTexture(framesCarga[i]);
    CloseAudioDevice();
    CloseWindow();
    return 0;
}



    //UTILIDAD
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

void TexturasJugadores(int personajeSeleccionado){
    if(personajeSeleccionado == 1){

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

    if(personajeSeleccionado == 2){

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
    //RECURSOS
void CargarTexturas() {
    texturaJugador1 = LoadTexture("assets/images/Game/Jugador/Run3.png");
    texturaJugador2 = LoadTexture("assets/images/Game/Jugador2/n3.png");
    texturaPared = LoadTexture("assets/images/Game/Pared.png");
    texturaPared2 = LoadTexture("assets/images/Game/Pared2.png");
    texturaPiso = LoadTexture("assets/images/Game/Piso.png");
    texturaPuerta = LoadTexture("assets/images/Game/Puerta.png");
    texturaDiario = LoadTexture("assets/images/Game/Diario.png");
    texturaFlechaBlanca = LoadTexture("assets/images/Game/flechaBlanca.png");
    texturaFlechaRoja = LoadTexture("assets/images/Game/flechaRoja.png");
    texturaFlechaDiario = LoadTexture("assets/images/Game/flechaIZ.png");
    texturaSlot = LoadTexture("assets/images/Game/slot.png");
    texturaCursor = LoadTexture("assets/images/Game/cursor.png");
    CamaA = LoadTexture("assets/images/Game/Interiores/CamA.png");
    CamaA_A = LoadTexture("assets/images/Game/Interiores/CamA_A.png");
    CamaA_R  = LoadTexture("assets/images/Game/Interiores/CamA_R.png");
    CamaB = LoadTexture("assets/images/Game/Interiores/CamB.png");
    CamaB_A = LoadTexture("assets/images/Game/Interiores/CamB_A.png");
    CamaB_R  = LoadTexture("assets/images/Game/Interiores/CamB_R.png");
    V  = LoadTexture("assets/images/Game/Interiores/Ventana.png");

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
    llaveD = {"Llave de diamante", "Una llave en forma de diamante", LoadTexture("assets/images/Game/llave2.png"), 100};
    llaveT = {"llave de trevol", "Una llave en forma de trevol", LoadTexture("assets/images/Game/llave3.png"), 100};
    llaveP = {"llave de pico", "Una llave en forma de pico", LoadTexture("assets/images/Game/llave4.png"), 100};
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
    listaMapas.clear();   // reinicia para el game over
    grafo.clear();        // reinicia las puertas para el game over
    for (int i = 0; i < 10; i++) tablaPuertas.cubetas[i].clear();
    listaMapas.resize(10);
    grafo.resize(10);      // nodo por sala
    paneles.clear();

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

    // ====== NUMERO TRAMPA ===========
        //  6 ENIGMA
        // 16 MIMIC
        // 15 ACIDO
        // 14 PINCHOS

    // ========= MAPAS =========
    listaMapas[0].celdas = {
        { 5, 1, 1, 3, 1, 3, 1, 1, 4},
        { 5, 0, 0, 0, 0, 0, 0, 0, 4},
        { 5, 0,12, 0, 0, 0,12, 0, 4},
        { 5, 0, 0, 0, 0, 0, 0, 0, 4}, // <-- El '6' en (3, 3) es el pedestal del enigma
        {11, 0, 0, 0, 0, 0, 0, 0,13},
        { 5, 0, 0, 0, 0, 0, 0, 0, 4},
        { 5, 0,12, 0, 0, 0,12, 0, 4},
        { 5, 0, 0, 0, 0, 0, 0, 0, 4}, // <-- El '14' en (4, 7) es la trampa de pinchos
        { 5, 1, 1, 1, 1, 1, 1, 1, 4},
    };

    listaMapas[1].celdas = {
        {5,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,4},
        {5,0,12,0,12,0,12,0,12,0,12,0,12,0,12,0,12,0,12,4},
        {11,0,0,0,0,0,0,0,0,6,0,0,0,0,0,0,0,0,0,13}, // <-- El '6' en (9, 2) es el enigma
        {5,0,12,0,12,0,12,0,12,0,12,0,12,0,12,0,12,0,12,4},
        {5,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,4},
        {5,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,4}
    };

    listaMapas[2].celdas = {
        {5,1,1,1,1,1,1,1,1,1,4},
        {5,0,0,0,0,0,0,0,0,0,4},
        {5,0,0,0,0,0,0,0,0,0,4},
        {5,0,0,0,0,0,0,0,0,0,4},
        {11,0,0,0,0,0,0,0,0,0,13},
        {5,0,0,0,0,0,0,0,0,0,4},
        {5,0,0,0,0,0,0,0,0,0,4},
        {5,0,0,0,0,0,0,0,0,0,4},
        {5,1,1,1,1,1,1,1,1,1,4},
        {5,1,1,1,1,1,1,1,1,1,4},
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

    // ========= ENIGMAS ==========
    //Mapa 0 - Enigma
    //listaMapas[0].puertaAbierta = false;
    /*     listaMapas[0].enigma = {
        true, false, {4, 3},
        "Tengo agujas pero no coso, tengo numeros pero no cuento. ¿Que soy?",
        {"1) Un reloj", "2) Un cactus", "3) Una brujula"},
        0, // Respuesta correcta: 0 ("1) Un reloj")
        0, {0,4}
    };
    //Mapa 1 - Enigma
    listaMapas[1].enigma = {
        true, false, {9, 2},
        "Cuanto mas quitas, mas grande me vuelvo. ¿Que soy?",
        {"1) Una deuda", "2) Un agujero", "3) El silencio"},
        1, // Respuesta correcta: 1 ("2) Un agujero")
        1, {19,2}
    }; */


    

    // ========= PUERTAS ============
    puerta(0, {8, 4},  1, {1, 2});    // sala 0 -> sala 1
    puerta(1, {0, 2},  0, {7, 4});    // sala 1 -> sala 0

    puerta(1, {19, 2}, 2, {1, 4});    // sala 1 -> sala 2
    puerta(2, {0, 4},  1, {18, 2});   // sala 2 -> sala 1
    //izq
    puerta(0, {0, 4},  3, {15, 3});
    puerta(3, {16, 3},  0, {1, 4});
    //habitaciones
    puerta(3, {4,0}, 4, {3,3});
    puerta(4, {3,4}, 3, {4,1});

    //Mark
    puerta(3, {12,0}, 5, {3,3});
    puerta(5, {3,4}, 3, {12,1});

    //Fatima
    puerta(3, {4,6}, 6, {3,1});
    puerta(6, {3,0}, 3, {4,5});

    //Dushya
    puerta(3, {12,6}, 9, {3,1});
    puerta(9, {3,0}, 3, {12,5});
    //laberinto
    puerta(3, {0, 3},   7, {38, 19});   // sala 3 (puerta izquierda) -> entras al laberinto
    puerta(7, {39, 19}, 3, {1, 3});     // laberinto -> vuelves a la sala 3, junto a su puerta izquierda
    //camara del dolor
    puerta(2, {10, 4}, 8, {1, 1});     // Biblioteca -> Camara
    puerta(8, {0, 1},  2, {9, 4});     // Camara -> Biblioteca
    puerta(8, {0, 11}, 3, {1, 3});     // Salida -> Salon Principal


    // ========= PUERTAS BLOQUEADAS ==============
    bloquearPuerta(0, {0,4});
        bloquearPuerta(8, {0, 11});

    // ========== PANELES ===============
    paneles.push_back(Panel(0, {0,4}, "1234", 0, {0,4}));
}

void Capasjuego(){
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
}

void puerta(int origen, Pos celda, int destino, Pos llegada){
    Puerta p;
    p.pos = celda;
    p.mapaDestino = destino;
    p.llegada = llegada;
    grafo[origen].push_back(p);   // agrega la arista al nodo origen
}
// Dice si se puede pisar una celda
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
        valorCelda == 13 || valorCelda == 11) && puertaBloqueada(mapaActual,posicion)) { // 2 = puerta cerrada
        return false;
    }
    for(auto& npc : npcs){
        if(npc.mapa != mapaActual)
            continue;

        if(npc.posicion.x == posicion.x && npc.posicion.y == posicion.y){
            return false;
        }
    }
    for(const auto& puerta : puertasllaves){
        if(puerta.mapa != mapaActual) continue;
        if(mismaPosicion(puerta.posicion, posicion)){
            if(!validarLlave(puerta.llaveN)){
                if(tiempoMensajeLlave<= 0.0f){
                    MensajeLlave("Necesitas " + puerta.llaveN + " para abrir esta puerta", RED);
                }
                return false;
            }
        }
    }
    return true;
}

void QuitarVida(float cantidad){
    if(invulnerable > 0.0f) return; // esta protegido
    jugador.vida -= cantidad;
    invulnerable = 1.5f;            // segundos de invulnerabilidad
    PlaySound(sonidorobloc);

    if(jugador.vida < 0.0) jugador.vida = 0.0;
    listaMapas[mapaActual].danoEnSala++;
}

void Curar(float cantidad){
    jugador.vida += cantidad;
    if(jugador.vida > jugador.vidaMax) jugador.vida = jugador.vidaMax;
}
// Si el jugador esta sobre una puerta, cambia de mapa
void revisarPuerta() {
    int num = buscarPuerta(mapaActual, jugadorPos);
    if (num == -1) return;
    Puerta p = grafo[mapaActual][num];

    // Curacion: sales sin dano y la sala a la que vas es nueva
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

    if(mapaActual == 4){
        habitacionesAbiertas[0] = true;
    } else if(mapaActual == 5){
        habitacionesAbiertas[1] = true;
    }else if(mapaActual == 6){
        habitacionesAbiertas[2] = true;
    }else if(mapaActual == 9){
        habitacionesAbiertas[3] = true;
    }

    if(ValidarFinalBueno){
        finalBueno = true;
        ClearBackground(BLACK);
    }
    return;
}
// Recorre las aristas de la sala y busca la que sale de esa celda
int buscarPuerta(int sala, Pos pos) {
    for (int i = 0; i < (int)grafo[sala].size(); i++) {
        if (mismaPosicion(grafo[sala][i].pos, pos)) {
            return i;
        }
    }
    return -1;
}


// Numero de cubeta (0 a 9)
int hashPuerta(int sala, Pos p) {
    return (sala + p.x + p.y) % 10; //formula
}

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
    return false;   // si no esta en la tabla, esta abierta
}



    //TRAMPAS
Trampas::Trampas(Pos pos_T, float dano_T, int frm_act_T, float tmp_frm_T, float duracion_T, vector<Texture2D> fr_T){
    this -> pos_T = pos_T, this -> dano_T = dano_T, this -> frameactual_T = frm_act_T, this -> tiempoframe_T = tmp_frm_T,
    this -> duracionframe_T = duracion_T, this -> frames_T = fr_T;
}

void Trampas::ActualizarAnimacion(){
    tiempoframe_T += GetFrameTime();
    if(tiempoframe_T >= duracionframe_T){
        tiempoframe_T = 0.0f;
        frameactual_T = (frameactual_T + 1) % int(frames_T.size()); //se usa para volver a 0 al final
    }
    bool ahora = Activado();
    seActivo_T = (ahora && !activadoAntes_T);
    activadoAntes_T = ahora;
};

bool Trampas::Activado() const{
    return true;
};

bool salaTieneCelda(int valor){
    for(const auto& fila : listaMapas[mapaActual].celdas){
        for(int c : fila){
            if(c == valor) return true;
        }
    }
    return false;
}

// Anima los pinchos y lastima al jugador si esta quieto sobre una celda 14 con los pinchos fuera
void revisarTrampas(){
    trampaPinchos.ActualizarAnimacion();
    if(trampaPinchos.SeActivoAhora() && salaTieneCelda(14)){
        trampaPinchos.ReproducirSonido();
    }
    if(!jugadorMoviendose && listaMapas[mapaActual].celdas[jugadorPos.y][jugadorPos.x] == 14
    && trampaPinchos.Activado()){
        QuitarVida(trampaPinchos.Getdano());
    }
    if(!jugadorMoviendose && listaMapas[mapaActual].celdas[jugadorPos.y][jugadorPos.x] == 15
    && trampaAcido.Activado()){
        QuitarVida(trampaAcido.Getdano());
    }
    trampaMimic.ActualizarAnimacion();
    if(trampaMimic.Activado() && jugadorCercaDeMimic_m()){
        invulnerable = 0.0f;   // para que el golpe no se bloquee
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

        // 0.5 = debe empujar la palanca la mitad para que cuente
        if(IsKeyDown(KEY_W) || IsGamepadButtonDown(0, GAMEPAD_BUTTON_LEFT_FACE_UP) || palancaY < -0.5f){
            posicionNueva.y = posicionNueva.y - 1;
            direccionJugador = ARRIBA;
            MovAnimacion = true;
        }
        else if(IsKeyDown(KEY_S) || IsGamepadButtonDown(0, GAMEPAD_BUTTON_LEFT_FACE_DOWN) || palancaY > 0.5f){
            posicionNueva.y = posicionNueva.y + 1;
            direccionJugador = ABAJO;
            MovAnimacion = true;
        }
        else if(IsKeyDown(KEY_A) || IsGamepadButtonDown(0, GAMEPAD_BUTTON_LEFT_FACE_LEFT) || palancaX < -0.5f){
            posicionNueva.x = posicionNueva.x - 1;
            direccionJugador = IZQUIERDA;
            MovAnimacion = true;
        }
        else if(IsKeyDown(KEY_D) || IsGamepadButtonDown(0, GAMEPAD_BUTTON_LEFT_FACE_RIGHT) || palancaX > 0.5f){
            posicionNueva.x = posicionNueva.x + 1;
            direccionJugador = DERECHA;
            MovAnimacion = true;
        }
        if(MovAnimacion == true){
            if (esTransitable(mapaDondeEstoy, posicionNueva)) {
                jugadorPos = posicionNueva;
                jugadorMoviendose = true;
            }
            if(jugadorMoviendose == true){
            // Sonido de pasos: correr o caminar
                bool corriendo = IsKeyDown(KEY_LEFT_SHIFT) || GetGamepadAxisMovement(0, GAMEPAD_AXIS_LEFT_TRIGGER) > 0.0f;
                if (corriendo) {
                    PlaySound(sonidoCorrer);
                } else {
                    PlaySound(sonidoCaminar);
                }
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
            if (frameJugador > 4) {
                frameJugador = 0;
            }
        }
    }
}



    //ENIGMA
bool jugadorCercaDeEnigma() {
    Enigma& e = listaMapas[mapaActual].enigma;
    if (!e.existe || e.resuelto) return false;
    int dx = abs(jugadorPos.x - e.pos.x);
    int dy = abs(jugadorPos.y - e.pos.y);
    return (dx + dy) <= 1; // Encima o a 1 casilla de distancia
}

bool jugadorCercaDeMimic_m(){

    Mapa& mapa = listaMapas[mapaActual];

    for(int fila = 0; fila < (int)mapa.celdas.size(); fila++){
        for(int columna = 0; columna < (int)mapa.celdas[fila].size(); columna++){

            if(mapa.celdas[fila][columna] == 16){

                int dx = abs(jugadorPos.x - columna);
                int dy = abs(jugadorPos.y - fila);

                if(dx + dy <= 1){
                    return true;
                }
            }
        }
    }

    return false;
}

void manejarMimic(){
    if(!trampaMimic.Despierto_m() && jugadorCercaDeMimic_m() && IsKeyPressed(KEY_E)){
        trampaMimic.Despertar_m();
    }
}

void dibujarUIMimic(){
    if(!trampaMimic.Despierto_m() && jugadorCercaDeMimic_m()){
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

    //DIBUJO
void dibujarMapa(const vector<vector<int>>& matriz) {      // recibe la matriz (capa)
    if (matriz.empty()) return;                             // si la capa no existe, no hace nada

    Mapa& mapaDondeEstoy = listaMapas[mapaActual];

    for(int fila = 0; fila < (int)matriz.size(); fila++){
        for (int columna = 0; columna < (int)matriz[fila].size(); columna++) {
            int valorCelda = matriz[fila][columna];
            if (valorCelda == -1) continue;                 // -1 = nada

            Texture2D textura = texturaPiso;
            if (valorCelda == 1) {
                textura = texturaPared;     //Pared
            } else if (valorCelda == 3) {
                textura = texturaPared2;    //Pared2
            } else if (valorCelda == 2) {
                textura = texturaPuerta;    //Tunel
            } else if (valorCelda == 4) {
                textura = texturaz;         //Izq
            } else if (valorCelda == 5) {
                textura = texturad;         //Der
            } else if (valorCelda == 7) {
                textura = D1;   //Bloque extra
            } else if (valorCelda == 8) {
                textura = D2;   //Bloque extra
            } else if (valorCelda == 9) {
                textura = D3;
            } else if (valorCelda == 10) {
                textura = Col;
            } else if (valorCelda == 11) { //Puerta der
                textura = Pdr;
            } else if (valorCelda == 12) {
                textura = texturaPiso;
            } else if (valorCelda == 13) { //Puerta iz
                textura = Piz;
            } else if (valorCelda == 14) {
                textura = trampaPinchos.GetTextura();   //Pinchos animados
            } else if (valorCelda == 15) {
                textura = trampaAcido.GetTextura();
            } else if (valorCelda == 16) {
                textura = trampaMimic.GetTextura();
            } else if (valorCelda == 17) {
                textura = CamaA;
            } else if (valorCelda == 18) {
                textura = CamaB;
            } else if (valorCelda == 19) {
                textura = CamaA_A;
            } else if (valorCelda == 20) {
                textura = CamaB_A;
            } else if (valorCelda == 21) {
                textura = CamaA_R;
            } else if (valorCelda == 22) {
                textura = CamaB_R;
            } else if (valorCelda == 23) {
                textura = V;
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
            if ((valorCelda == 2 || valorCelda == 8 || valorCelda == 11 || valorCelda == 13)
                && puertaBloqueada(mapaActual, {columna, fila})) {
                tinte = RED;
            }

            DrawTexturePro(textura, origen, destino, {0, 0}, 0.0f, tinte);

            // Dibujar el pedestal del enigma si la celda es 6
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

    float ajusteX = 0.0f;    // positivo = mueve a la derecha, negativo = a la izquierda
    float ajusteY = -25.0f;    // positivo = mueve hacia abajo, negativo = hacia arriba

    Rectangle destino = {
        posicionDibujo.x + (tamanoCelda - ancho * 2.5f) / 2.0f + ajusteX,
        posicionDibujo.y + (tamanoCelda - alto * 2.5f) / 2.0f + ajusteY,
        ancho * 2.5f,
        alto * 2.5f
    };

    DrawTexturePro(textura, origen, destino, {0, 0}, 0.0f, (invulnerable > 0.5f) ? RED : WHITE);
}

void dibujarOscuridad() {
    if (mapaActual != 7) return;   // a cual mapa se le quiere aplicar

    // El personaje siempre esta en el centro de la pantalla (por la camara)
    Vector2 centro = { GetScreenWidth() / 2.0f, GetScreenHeight() / 2.0f };

    float radioLibre = 120.0f;       // zona totalmente clara alrededor del jugador
    float radioDegradado = 200.0f;   // zona donde se va oscureciendo poco a poco
    int pasos = 10;                  // degradado mas suave
    float grosor = radioDegradado / pasos;
    float oscuridadMax = 0.95f;      // 1.0 = negro total

    //oscureciendo hacia afuera como circulos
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
        dibujarMapa(listaMapas[mapaActual].celdas);   // capa de abajo
        dibujarPanelesMundo();
        dibujarObjetos();
        dibujarMapa(listaMapas[mapaActual].capa2);    // capa de encima
        dibujarSimbolos();
        dibujarNPCs();
        dibujarJugador();
    EndMode2D();
}

void dibujarNPCs(){
    for(auto& npc : npcs){
        if(npc.mapa != mapaActual) continue;
        float escala = 1.2f;
        float ancho = tamanoCelda*escala;
        float alto = tamanoCelda*escala;
        Rectangle src = {0, 0, (float)npc.sprite.width, (float)npc.sprite.height};
        Rectangle dst ={npc.posicion.x * tamanoCelda + (tamanoCelda - ancho)/ 2.0f, npc.posicion.y * tamanoCelda + tamanoCelda - alto,ancho,alto};

        DrawTexturePro(npc.sprite,src,dst,{0,0},0,WHITE);
    }
}

void detectarNPC(){
    if(conversacionActiva)return;
    
    npcCercano = nullptr;

    for(auto& npc : npcs){
        if(npc.mapa != mapaActual) continue;

        int dx = abs(jugadorPos.x - npc.posicion.x);
        int dy = abs(jugadorPos.y - npc.posicion.y);
        if(dx + dy <= 1){
            npcCercano = &npc;
            break;
        }
    }

    if(npcCercano != nullptr && !conversacionActiva){
        DrawText("Hablar [Q]", GetScreenWidth()/2 - 70, GetScreenHeight() - 100, 25, RED);
        if(IsKeyPressed(KEY_Q)){
            iniciarConversacion(*npcCercano);
        }
    }
}

    //HUD
void Vida(){
    float escala = 5.0f;
    for(int i = 0; i < jugador.vidaMax; i++){
        float restante = jugador.vida -i;
        Texture2D tex = Hrt_empty;
        if(restante >= 1.0f) tex = Hrt_full;
        else if(restante >= 0.5f) tex = Hrt_half;

        DrawTextureEx(tex, {20 + i * tex.width * escala, 20}, 0.0f, escala, WHITE);
    }
}

void actualizarNombreSala() {
    if (mapaActual != salaAnterior) {
        salaAnterior = mapaActual;
        tiempoNombre = 1.0f;     // segundos que se muestra
    }
}

void dibujarNombreSala() {
    if (tiempoNombre <= 0.0f) return;
    string nombre = listaMapas[mapaActual].nombre;
    if (nombre == "") return;

    tiempoNombre -= GetFrameTime();

    // Se ve completo y en el ultimo segundo se desvanece
    float alfa;
    if (tiempoNombre > 0.5f) {
        alfa = 1.0f;
    } else {
        alfa = tiempoNombre / 0.5f;
    }

    int tamanio = 40;
    int ancho = MeasureText(nombre.c_str(), tamanio);
    int x = (GetScreenWidth() - ancho) / 2;
    int y = 80;

    DrawRectangle(x - 30, y - 15, ancho + 60, tamanio + 30, Fade(BLACK, 0.6f * alfa));
    DrawText(nombre.c_str(), x, y, tamanio, Fade(WHITE, alfa));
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
    
    DrawTextEx(fuenteDiario, "CODEX", {dstDiario.x + 320.0f, dstDiario.y + 70.0f}, 100.0f, 1.0f, Color{65, 54, 39, 255});
    DrawTextEx(fuenteNotas, codex[paginaCodex].tituloC.c_str(), {dstDiario.x + 100, dstDiario.y + 200}, 40, 1.0f, BROWN);
    string textoC = LeerNota(codex[paginaCodex].texto);
    Rectangle FlechaIzq = {0.0f, 0.0f, (float)texturaFlechaDiario.width, (float)texturaFlechaDiario.height};
    Rectangle BIzq = {dstDiario.x + 10, dstDiario.y + dstDiario.height * 0.5f - 40, 80, 80};
    Rectangle FlechaDer = {0.0f, 0.0f, -(float)texturaFlechaDiario.width, (float)texturaFlechaDiario.height};
    Rectangle BDer = {dstDiario.x + dstDiario.width - 90, dstDiario.y + dstDiario.height * 0.5f - 40, 80, 80};
    DrawTexturePro(texturaFlechaDiario, FlechaIzq, BIzq, {0.0f,0.0f}, 0.0f, WHITE);
    DrawTexturePro(texturaFlechaDiario, FlechaDer, BDer, {0.0f,0.0f}, 0.0f, WHITE);
    //DrawRectangleRec(BIzq, RED);
    //DrawRectangleRec(BDer, RED);
    DrawTextEx(fuenteNotas, textoC.c_str(), {(float)(dstDiario.x + 120), (float)(dstDiario.y + 250)}, 30, 1, BLACK);

    if(CheckCollisionPointRec(GetMousePosition(), BIzq)){

        if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT)){
            if(paginaCodex > 0){
                PlaySound(sonidoPagina);
                paginaCodex--;
            }
        }
    }

    if(CheckCollisionPointRec(GetMousePosition(), BDer)){

        if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT)){
            if(paginaCodex < codex.size() - 1){
                if(codex[paginaCodex + 1].desbloqueado){
                    PlaySound(sonidoPagina);
                    paginaCodex++;
                }
            }
        }
    }

    string paginaTexto = to_string(paginaCodex + 1) + "/" + to_string(codex.size());
    DrawText(paginaTexto.c_str(), (int)dstDiario.x + dstDiario.width - 150, (int)dstDiario.y + dstDiario.height - 50, 25, BLACK);
} 

void InicializarNPCs(int personajeSeleccionado){

    for(auto& npc : npcs){
        liberarArbol(npc.raizDialogo);
        if(IsTextureValid(npc.sprite))UnloadTexture(npc.sprite);
        if(IsTextureValid(npc.retrato))UnloadTexture(npc.retrato);
    }

    npcs.clear();
    npcCercano = nullptr;
    nodoActual = nullptr;
    conversacionActiva = false;
    
    NPC npc1;
    npc1.nombre = "Henry";
    npc1.sprite = LoadTexture("assets/images/Game/npc/npc1.png");
    npc1.retrato = LoadTexture("assets/images/Game/npc/retratoPrueba.png");
    npc1.posicion = {1,3};
    npc1.mapa = 4;
    npc1.raizDialogo = crearNodo(
        "NPC",
        "¿Cemo llegaste hasta ace?. Es peligroso, deberias irte",
        "[1] Vine a sacarlos",
        "[2] ¿Y los demes?"
    );
    npc1.raizDialogo->izquierdo = crearNodo(
        "NPC",
        "Entonces ve con cuidado"
    );
    npc1.raizDialogo->derech = crearNodo(
        "NPC",
        "Deben estar en las otras habitaciones. A veces escucho sus murmullos"
    );
    npc1.raizDialogo->izquierdo->izquierdo = crearNodo(
        "PROTA: ",
        "Volvere"
    );
    npc1.raizDialogo->derech->derech = crearNodo(
        "PROTA: ",
        "Ire a buscarlos"
    );
    npcs.push_back(npc1);

    NPC npc2;
    npc2.nombre = "Mark";
    npc2.sprite = LoadTexture("assets/images/Game/npc/npc3.png");
    npc2.retrato = LoadTexture("assets/images/Game/npc/retratoPrueba.png");
    npc2.posicion = {4,3};
    npc2.mapa = 5;
    npc2.raizDialogo = crearNodo(
        "NPC",
        "¿Como es que no te han atrapado?. Bueno, no importa. Debemos irnos",
        "[1] Primero reunire a los demas",
        "[2] (seguir)"
    );
    npc2.raizDialogo->izquierdo = crearNodo(
        "NPC",
        "Ten cuidado. Es facil perderse aqui",
        "[1] Entiendo",
        "[2] No es problema para mi Bv"
    );
    npc2.raizDialogo->derech = crearNodo(
        "NPC",
        "Ve con cuidado"
    );
    npc2.raizDialogo->izquierdo->izquierdo = crearNodo(
        "NPC",
        "Ve con cuidado"
    );
    npc2.raizDialogo->izquierdo->derech = crearNodo(
        "NPC",
        "Admiro tu seguridad"
    );
    npcs.push_back(npc2);

    NPC npc3;
    npc3.nombre = "Fatima";
    npc3.sprite = LoadTexture("assets/images/Game/npc/npc2.png");
    npc3.retrato = LoadTexture("assets/images/Game/npc/retratoPrueba.png");
    npc3.posicion = {1,3};
    npc3.mapa = 6;
    npc3.raizDialogo = crearNodo(
        "NPC",
        "En serio eres tu!",
        "[1] Si, lo soy Bv",
        "[2] Hay que salir de aqui"
    );
    npc3.raizDialogo->izquierdo = crearNodo(
        "NPC",
        "No hay duda de ello"
    );
    npc3.raizDialogo->izquierdo->izquierdo = crearNodo(
        "NPC",
        "Me alegra que estes bien"
    );
    npc3.raizDialogo->derech = crearNodo(
        "NPC",
        "Andando. ¿Ya liberaste al resto?"
    );
    npcs.push_back(npc3);

    NPC npc4;
    npc4.nombre = "Dushya";
    npc4.sprite = LoadTexture("assets/images/Game/npc/npc2.png");
    npc4.retrato = LoadTexture("assets/images/Game/npc/retrato.png");
    npc4.posicion ={4,2};
    npc4.mapa = 9;
    npc4.raizDialogo = crearNodo(
        "NPC",
        "...",
        "[1]...",
        "[2]...?"
    );
    npc4.raizDialogo->izquierdo = crearNodo(
        "PROTA: ",
        "(Supongo que me seguirá en silencio)"
    );
    npc4.raizDialogo->derech = crearNodo(
        "PROTA: ",
        ":/"
    );
    npcs.push_back(npc4);
}

vector<items>InventarioFuera;
vector<items>InventarioDentro;

void dibujarObjetos(){

    for(auto& obj : objetosMapa){
        if(obj.recogido) continue;
        if(obj.mapa != mapaActual) continue;
        
        float escala = 0.10f;
        float ancho = obj.objeto.icono.width * escala;
        float alto = obj.objeto.icono.height * escala;

        Rectangle src = {0,0, (float)obj.objeto.icono.width, (float)obj.objeto.icono.height};
        Rectangle dst = {obj.posicion.x * tamanoCelda + (tamanoCelda - ancho)/2, obj.posicion.y * tamanoCelda + (tamanoCelda - alto) / 2, ancho, alto};
        DrawTexturePro(obj.objeto.icono, src, dst, {0,0}, 0, WHITE);
    }
}

void recogerObjetos(){
    
    if(conversacionActiva || diarioAbierto || panelAbierto() || mostrandoEnigma){
        return;
    }

    for(auto& obj : objetosMapa){
        if(obj.recogido) continue;
        if(obj.mapa != mapaActual)continue;
        int rec = abs(jugadorPos.x - obj.posicion.x);
        int recy = abs(jugadorPos.y - obj.posicion.y);

        if(rec + recy <= 1){
            DrawText("Presiona E para recoger", GetScreenWidth()/2 -120, GetScreenHeight()-100, 20, RED);
            
            if(IsKeyPressed(KEY_E)){
                obj.recogido = true;
                InventarioDentro.push_back(obj.objeto);
                MensajeLlave("Has encontrado: " + obj.objeto.nombre, RED);
            }

            if(IsKeyPressed(KEY_E)){
                obj.recogido =true;
                InventarioDentro.push_back(obj.objeto);
                MensajeLlave("Has encontrado: " + obj.objeto.nombre, RAYWHITE);
                break;
            }
        }
    }
}

void InicializarObjetos(){
    objetosMapa.clear();
    /*objetosMapa.push_back({llaveC, 7, {5,5}, false});
    objetosMapa.push_back({llaveD, 8, {6,3}, false});
    objetosMapa.push_back({llaveT, 8, {10,3}, false});
    objetosMapa.push_back({llaveP, 7, {35,11}, false});*/
    objetosMapa.push_back({llaveC, 3, {4,2}, false});
    objetosMapa.push_back({llaveD, 3, {12,2}, false});
    objetosMapa.push_back({llaveT, 3, {4,4}, false});
    objetosMapa.push_back({llaveP, 3, {12,4}, false});
}

void inicializarPuertasLlaves(){
    puertasllaves.clear();
    puertasllaves.push_back({3, {4,0}, llaveC.nombre, simboloCorazon});
    puertasllaves.push_back({3, {12,0}, llaveD.nombre, simboloDiamante});
    puertasllaves.push_back({3, {4,6}, llaveT.nombre, simboloTrebol});
    puertasllaves.push_back({3, {12,6}, llaveP.nombre, simboloPica});

}

void MensajeLlave(const string& texto, Color color){
    mensajellave = texto;
    tiempoMensajeLlave = 3.0f;
    colorMensaje = color;
}

void dibujarMensajeLlave(){
    if(tiempoMensajeLlave <= 0.0f) return;
    tiempoMensajeLlave -= GetFrameTime();
    if(tiempoMensajeLlave < 0.0f){
        tiempoMensajeLlave = 0.0f;
    }

    float ancho = 650.0f;
    float alto = 65.0f;
    float x = (GetScreenWidth() - ancho) / 2.0f;
    float y = (GetScreenHeight() - alto)/2.0f;
    DrawRectangle((int)x, (int)y, (int)ancho, (int)alto, Fade(BLACK, 0.85f));
    DrawRectangleLinesEx({x,y,ancho,alto}, 3, colorMensaje);
    int tamTexto = 24;
    int anchoTexto = MeasureText(mensajellave.c_str(),tamTexto);
    DrawText(mensajellave.c_str(),(int)(x+(ancho-anchoTexto)/2), (int)(y + 20), tamTexto, colorMensaje);
}

void dibujarSimbolos(){
    for(const auto& puerta : puertasllaves){
        if(puerta.mapa != mapaActual) continue;
        if(!IsTextureValid(puerta.simbolo))continue;
        float tam = 45.0f;

        Rectangle src = {0,0,(float)puerta.simbolo.width, (float)puerta.simbolo.height};
        Rectangle dst = {puerta.posicion.x * tamanoCelda + (tamanoCelda - tam)/2.0f, puerta.posicion.y * tamanoCelda - 20.0f, tam, tam};
        DrawTexturePro(puerta.simbolo, src, dst, {0,0}, 0, WHITE);
    }
}

bool validarLlave(const string& nombreLlave){
    for(const auto& item: InventarioDentro){
        if(item.nombre == nombreLlave) return true;
    }
    return false;
}
    
void Inventario(Rectangle dstDiario){

    float iniciox = dstDiario.x + dstDiario.width * 0.13f;
    float inicioy = dstDiario.y + dstDiario.height * 0.180f;
    float areaAncho = 156.0f;
    float areaAlto = 156.0f;
    float espacio = dstDiario.width * 0.012f;
    int indice = 0;
    
    const int  columnas = 4;
    const int filas = 5;
    items* itemHover = nullptr;
    Color ocupado = {93, 59, 47, 255};

    DrawTextEx(fuenteDiario, "ITEMS", {dstDiario.x + 350.0f, dstDiario.y + 70.0f}, 100.0f, 1.0f, Color{65, 54, 39, 255});
    sort(InventarioDentro.begin(), InventarioDentro.end(),[](const items& a, const items& b){return a.prioridad > b.prioridad;});

    float slotx = (float)texturaSlot.width;
    float sloty = (float)texturaSlot.height;
    Vector2 mouse = GetMousePosition();

    for(int fila = 0; fila < filas; fila++){
        for(int columna= 0; columna < columnas; columna++){

            bool ocupados = indice < (int)InventarioDentro.size();
            float x = iniciox + columna * (slotx + espacio);
            float y = inicioy + fila * (sloty + espacio);
            Rectangle slot = {x, y, (float)texturaSlot.width, (float)texturaSlot.height};
            DrawTexturePro(texturaSlot, {0,0,(float)texturaSlot.width,(float)texturaSlot.height}, slot, {0,0}, 0, ocupados ? ocupado : WHITE);

            if(ocupados){
                Texture2D icono = InventarioDentro[indice].icono;
                float escala = 0.20;
                float iconw = icono.width * escala;
                float iconoH = icono.height * escala;
                Rectangle src = {0, 0, (float)icono.width, (float)icono.height};
                Rectangle dst = {x + (slotx - iconw)/2, y + (sloty - iconoH)/2, iconw, iconoH};
                DrawTexturePro(icono, src, dst, {0,0}, 0, WHITE);

                if(CheckCollisionPointRec(mouse, slot)){
                    itemHover = &InventarioDentro[indice];

                }
                
            }

            indice ++;
        }
    }

    if(itemHover != nullptr){
    
        float tamTitulo = 28.0f;
        float tamDesc = 20.0f;
        float padding = 15.0f;
        Vector2 tamNombre = MeasureTextEx(fuenteDiario,itemHover->nombre.c_str(),tamTitulo,1.0f);
        Vector2 tamDescripcion = MeasureTextEx(fuenteDiario,itemHover->descripcion.c_str(),tamDesc, 1.0f);
        float anchoTexto = max(tamNombre.x, tamDescripcion.x);
        float anchoInfo = anchoTexto + padding * 2;
        float altoInfo = tamNombre.y + tamDescripcion.y + padding * 3;
        float infox = mouse.x + 20;
        float infoy = mouse. y;
        DrawRectangle(infox, infoy,anchoInfo, altoInfo, Color{65, 54,39,240});
        DrawRectangleLinesEx({infox, infoy, anchoInfo, altoInfo}, 2, Color{197, 187, 174,255});
        DrawTextEx(fuenteDiario,itemHover->nombre.c_str(), {infox + padding, infoy + padding}, tamTitulo, 1.0f, WHITE);
        DrawTextEx(fuenteDiario, itemHover->descripcion.c_str(), {infox + padding, infoy + tamNombre.y + padding * 2}, tamDesc, 1.0f, WHITE);
    }
} 

/*void inicializarNotas(){
    notasmapa.clear();
    notasmapa.push_back({1,4,{4,1}, false});
    notasmapa.push_back({2,5,{3,1}, false});
    notasmapa.push_back({3,6,{4,1}, false});
}*/

void Notas(Rectangle dstDiario){

    DrawTextEx(fuenteDiario, "NOTAS", {dstDiario.x + 350.0f, dstDiario.y + 70.0f}, 100.0f, 1.0f, Color{65, 54, 39, 255});
    DrawTextEx(fuenteNotas, notas[paginaNotas].titulo.c_str(), {dstDiario.x + 100, dstDiario.y + 200}, 40, 1.0f, BROWN);
    string textoN = LeerNota(notas[paginaNotas].texto);
    Rectangle FlechaIzq = {0.0f, 0.0f, (float)texturaFlechaDiario.width, (float)texturaFlechaDiario.height};
    Rectangle BIzq = {dstDiario.x + 10, dstDiario.y + dstDiario.height * 0.5f - 40, 80, 80};
    Rectangle FlechaDer = {0.0f, 0.0f, -(float)texturaFlechaDiario.width, (float)texturaFlechaDiario.height};
    Rectangle BDer = {dstDiario.x + dstDiario.width - 90, dstDiario.y + dstDiario.height * 0.5f - 40, 80, 80};
    DrawTexturePro(texturaFlechaDiario, FlechaIzq, BIzq, {0.0f,0.0f}, 0.0f, WHITE);
    DrawTexturePro(texturaFlechaDiario, FlechaDer, BDer, {0.0f,0.0f}, 0.0f, WHITE);
    //DrawRectangleRec(BIzq, RED);
    //DrawRectangleRec(BDer, RED);
    DrawTextEx(fuenteNotas, textoN.c_str(), {(float)(dstDiario.x + 120), (float)(dstDiario.y + 250)}, 30, 1, BLACK);

    if(CheckCollisionPointRec(GetMousePosition(), BIzq)){

        if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT)){
            if(paginaNotas > 0){
                PlaySound(sonidoPagina);
                paginaNotas--;
            }
        }
    }

    if(CheckCollisionPointRec(GetMousePosition(), BDer)){

        if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT)){
            if(paginaNotas < notas.size() - 1){
                if(notas[paginaNotas + 1].desbloqueado){
                    PlaySound(sonidoPagina);
                    paginaNotas++;
                }
            }
        }
    }

    string paginaTexto = to_string(paginaNotas + 1) + "/" + to_string(notas.size());
    DrawText(paginaTexto.c_str(), (int)dstDiario.x + dstDiario.width - 150, (int)dstDiario.y + dstDiario.height - 50, 25, BLACK);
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

void animacionDiario(
    Texture2D texturaDiario,
    float& animentrada
){
    float tf = GetFrameTime();
    float f = 0.0f;
    Rectangle dstDiario = DistDiario(animentrada, f);

    float anchoPantalla = (float)GetScreenWidth();
    Vector2 mousepos = GetMousePosition();
    const char* etiquetas[3] = {"Codex", "Inventario", "Notas"};
    float altoFlecha = 160.0f;
    float anchoFlecha = altoFlecha * ((float)texturaFlechaBlanca.width / (float)texturaFlechaBlanca.height);
    float separacion= 15.0f;
    float baseY = 45.0f;

    //flechaBlanca

    for(int i = 0; i<3; i++){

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
            PlaySound(sonidoPagina);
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
        PlaySound(sonidoPagina);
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
            Inventario(dstDiario);
            break;

        case 2:
            Notas(dstDiario);
            break;

    }
}

/*void dibujarMisiones(){
    int encontrados= 0;
    for(int i = 0; i<4; i++){
        if(habitacionesAbiertas[i]){
            encontrados++;
        }
    }

    float x = 20.0f;
    float y = 150.0f;
    float ancho = 420.0f;
    float alto = 145.0f;
}*/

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

    if(!conversacionActiva){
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
    }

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
            PlaySound(sonidoPagina);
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

void Dialogos(Texture2D texturaRetrato, const string& nombre, const string& texto){
    
    string nombreMostrar = nombre;
    Texture2D retratoMostrar = texturaRetrato;
    string textoMostrar = texto;
    
    if(texto.find("PROTA: ") == 0){
        nombreMostrar = prota;
        retratoMostrar = retratoProta;
        textoMostrar = texto.substr(7);
    }else{

        nombreMostrar = nombre;
        retratoMostrar = texturaRetrato;
    }

    float cajaX = 20;
    float cajaY = GetScreenHeight() - 250;
    float cajaW = GetScreenWidth() - 40;
    float cajaH = 220;
    float retratoTam = 180;

    DrawRectangle(cajaX, cajaY, cajaW, cajaH, BLACK);
    DrawRectangleLinesEx({cajaX, cajaY, cajaW, cajaH}, 4, RAYWHITE);

    /*Rectangle src = {0, 0, (float)retratoMostrar.width, (float)retratoMostrar.height};
    Rectangle dst = {cajaX + cajaW - retratoTam - 10, cajaY - retratoTam - 10, retratoTam, retratoTam};
    DrawRectangle(dst.x - 5, dst.y -5, dst.width + 10, dst.height + 10, BLACK);
    DrawRectangleLinesEx({dst.x - 5, dst.y - 5, dst.width + 10, dst.height +10}, 3, RAYWHITE);
    DrawTexturePro(retratoMostrar, src, dst, {0,0}, 0, WHITE);*/

    Rectangle nombreBox= {cajaX +10, cajaY -75, 220, 60};
    DrawRectangleRec(nombreBox, BLACK);
    DrawRectangleLinesEx(nombreBox, 3, RAYWHITE);
    DrawText(nombreMostrar.c_str(), nombreBox.x + 20, nombreBox.y +15, 30, RAYWHITE);
    DrawTextEx(fuenteDialogos, textoMostrar.c_str(),{cajaX + 30, cajaY + 40}, 35, 1, WHITE);
    DrawText(">", cajaX + cajaW - 50, cajaY + cajaH - 50, 40, RAYWHITE);

    Opciones();
}

void conversacion(){
    if(!conversacionActiva || npcCercano == nullptr)return;
    if(nodoActual != nullptr){
        string textoMostrar = nodoActual->texto;
        if(nodoActual->hablante == "PROTA" || nodoActual->hablante == "PROTA: "){
            textoMostrar = "PROTA: " + textoMostrar;
        }
        Dialogos(npcCercano->retrato, npcCercano->nombre, textoMostrar);
    }else if(!npcCercano->dialogos.empty()){
        if(lineaDialogo>=0 && lineaDialogo < (int)npcCercano->dialogos.size()){
            Dialogos(npcCercano->retrato, npcCercano->nombre, npcCercano->dialogos[lineaDialogo]);
        }
    }
}

void iniciarConversacion(NPC& npc){
    if(npc.raizDialogo == nullptr && npc.dialogos.empty()) return;

    npcCercano = &npc;
    conversacionActiva = true;
    nodoActual = npc.raizDialogo;
    lineaDialogo = 0;
    opcionDialogo = 0;
}

void manejarArbolDialogos(){
    if(!conversacionActiva || nodoActual == nullptr) return;
    bool dialogoIz = nodoActual->izquierdo != nullptr;
    bool dialogoDE = nodoActual->derech != nullptr;

    if(dialogoIz && dialogoDE){
        if(IsKeyPressed(KEY_KP_1) || IsKeyPressed(KEY_ONE)){
            nodoActual = nodoActual->izquierdo;
        }else if(IsKeyPressed(KEY_KP_2) || IsKeyPressed(KEY_TWO)){
            nodoActual = nodoActual->derech;
        }
    }else if(dialogoIz || dialogoDE){
        if(IsKeyPressed(KEY_SPACE)){
            if(dialogoIz){
                nodoActual = nodoActual->izquierdo;
            }else{
                nodoActual = nodoActual->derech;
            }
        }
    }else{
        if(IsKeyPressed(KEY_SPACE)){
            conversacionActiva = false;
            nodoActual = nullptr;
            npcCercano = nullptr;
        }
    }
}

void Opciones(){
    if(!conversacionActiva || nodoActual == nullptr) return;
    if(nodoActual->izquierdo == nullptr || nodoActual->derech == nullptr) return;
    string textoMostrar = nodoActual->texto;
    float x = 70.0f;
    float y = GetScreenHeight() - 140.0f;

    DrawTextEx(fuenteDialogos, nodoActual->OpcionIZ.c_str(),{x,y}, 28, 1, YELLOW);
    DrawTextEx(fuenteDialogos, nodoActual->OpcionDE.c_str(), {x,y+45}, 28, 1, YELLOW);
}

void liberarArbol(NodoDialogos* nodo){
    if(nodo == nullptr) return;
    liberarArbol(nodo->izquierdo);
    liberarArbol(nodo->derech);
    delete nodo;
}

void actualizarDialogos(){
    if(!conversacionActiva || npcCercano == nullptr) return;
    if(nodoActual != nullptr){
        manejarArbolDialogos();
    }else if(!npcCercano->dialogos.empty()){
        if(IsKeyPressed(KEY_SPACE)){
            lineaDialogo++;

            if(lineaDialogo >= (int)npcCercano->dialogos.size()){
                conversacionActiva = false;
                lineaDialogo = 0;
                npcCercano = nullptr;
            }
        }
    }
}

bool ValidarFinalBueno(){
    for(int i=0; i<4; i++){
        if(!habitacionesAbiertas[i]){
            return false;
        }
    }
    return true;
}

    //PANTALLA
void pantallaCarga(int progreso) {
    ClearBackground(BLACK);
    if (progreso > 100) progreso = 100;

    int anchoPantalla = GetScreenWidth();
    int altoPantalla = GetScreenHeight();

    // Barra grande y centrada
    int anchoBarra = (int)(anchoPantalla * 0.6f);   // 60% del ancho de la pantalla
    int altoBarra = 50;
    int xBarra = (anchoPantalla - anchoBarra) / 2;
    int yBarra = (altoPantalla - altoBarra) / 2;

    // Texto centrado, arriba de la barra
    const char *texto = "CARGANDO...";
    int tamanio = 60;
    int xTexto = (anchoPantalla - MeasureText(texto, tamanio)) / 2;
    DrawText(texto, xTexto, yBarra - 230, tamanio, WHITE);

    // Barra de carga
    float avance = progreso / 100.0f;
    DrawRectangle(xBarra, yBarra, anchoBarra, altoBarra, DARKGRAY);
    DrawRectangle(xBarra, yBarra, (int)(anchoBarra * avance), altoBarra, GREEN);
    DrawRectangleLines(xBarra, yBarra, anchoBarra, altoBarra, WHITE);

    // Personaje corriendo sobre la barra
    int frame = (int)(GetTime() * 10) % 6;
    Texture2D t = framesCarga[frame];
    float escala = 5.0f;                              // personaje más grande
    float w = t.width * escala;
    float h = t.height * escala;

    float posX = xBarra + anchoBarra * avance - w / 2.0f;
    float posY = yBarra - h + 20.0f;                  // ajusta este valor si flota o se hunde

    DrawTexturePro(t,
        {0, 0, (float)t.width, (float)t.height},
        {posX, posY, w, h},
        {0, 0}, 0.0f, WHITE);

    // Porcentaje debajo de la barra
    const char *porcentaje = TextFormat("%d%%", progreso);
    int xPorc = (anchoPantalla - MeasureText(porcentaje, 30)) / 2;
    DrawText(porcentaje, xPorc, yBarra + altoBarra + 20, 30, WHITE);
}

Pantalla SeleccionPersonaje(){

    ClearBackground(BLACK);

    DrawText("Elige quién explorará el interior de la mansión",
        GetScreenWidth()/2 - 260, 150, 30, WHITE);
    
    DrawText("El otro explorará el exterior",
        GetScreenWidth()/2 - 260, 200, 30, WHITE);

    Rectangle P1 = {(float)GetScreenWidth()/2.0f - 570, (float)GetScreenHeight()/2.0f - 250, 420, 520};
    Rectangle P2 = {(float)GetScreenWidth()/2.0f + 150, (float)GetScreenHeight()/2.0f - 250, 420, 520};
    Vector2 mouse = GetMousePosition();
    bool hover1 = CheckCollisionPointRec(mouse, P1);
    bool hover2 = CheckCollisionPointRec(mouse, P2);
    
    DrawRectangleRec(P1, hover1 ? Color{255, 182, 193, 255} : Color{40,40,40,255});
    DrawRectangleRec(P2, hover2 ? Color{0, 191, 255, 255} : Color{40,40,40,255});
    DrawRectangleLinesEx(P1, 4, hover1 ? RED : DARKGRAY);
    DrawRectangleLinesEx(P2, 4, hover2 ? BLUE : DARKGRAY);
    Rectangle src1 = {0, 0, (float)texturaJugador1.width, (float)texturaJugador1.height};
    Rectangle src2 = {0, 0, (float)texturaJugador2.width, (float)texturaJugador2.height};
    Rectangle es1 = {P1.x + 40, P1.y + 40, P1.width - 80, P1.height - 140};
    Rectangle es2 = {P2.x + 40, P2.y + 40, P2.width - 80, P2.height - 140};
    Color cp1 = hover1 ? WHITE : Color{80, 80,80,255};
    Color cp2 = hover2 ? WHITE : Color{80, 80,80,255};
    DrawTexturePro(texturaJugador1, src1, es1, {0,0}, 0, cp1);
    DrawTexturePro(texturaJugador2, src2, es2, {0,0}, 0, cp2);
    DrawText("Madison", P1.x + 55, P1.y + P1.height - 50, 28, hover1 ? WHITE : GRAY);  
    DrawText("Lucio", P2.x + 65, P2.y + P2.height - 50, 28, hover2 ? WHITE : GRAY);  

    if(hover1 && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)){
        personajeSeleccionado = 1;
        TexturasJugadores(1);
        InicializarNPCs(1);
        return JUEGO;
    }

    if(hover2 && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)){
        personajeSeleccionado = 2;
        TexturasJugadores(2);
        InicializarNPCs(2);
        return JUEGO;
    }

    return ELEGIRPERSONAJE;
}
bool BotonMenu(Rectangle r, const char* texto) {
    bool hover = CheckCollisionPointRec(GetMousePosition(), r);

    // Fondo oscuro redondeado + borde blanco
    DrawRectangleRounded(r, 0.5f, 12, Fade(BLACK, hover ? 0.80f : 0.55f));
    DrawRectangleRoundedLinesEx(r, 0.5f, 12, hover ? 4.0f : 2.5f, hover ? WHITE : LIGHTGRAY);

    // Texto centrado
    int tam = 30;
    int tx = (int)(r.x + (r.width - MeasureText(texto, tam)) / 2);
    int ty = (int)(r.y + (r.height - tam) / 2);
    DrawText(texto, tx, ty, tam, hover ? WHITE : LIGHTGRAY);

    // Triángulos a los lados cuando el mouse está encima
    if (hover) {
        float cy = r.y + r.height / 2;
        DrawTriangle({r.x - 35, cy - 14}, {r.x - 35, cy + 14}, {r.x - 12, cy}, WHITE);
        DrawTriangle({r.x + r.width + 35, cy - 14}, {r.x + r.width + 12, cy}, {r.x + r.width + 35, cy + 14}, WHITE);
    }

    return hover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}


Pantalla pantallaMenu() {
    // Control del tiempo para cambiar el fondo
    if (!cambiandoFondo) {
        tiempoFondoMenu += GetFrameTime();
        if (tiempoFondoMenu >= duracionFondoMenu) {
            tiempoFondoMenu = 0.0f;
            cambiandoFondo = true;
            oscureciendoFondo = true;
        }
    }
    // Transicion entre fondos
    if (cambiandoFondo) {
        if (oscureciendoFondo) {
            opacidadFondo += GetFrameTime() * 2.0f;
            if (opacidadFondo >= 1.0f) {
                opacidadFondo = 1.0f;
                fondoMenuActual =
                    (fondoMenuActual + 1) % (int)FondosMenu.size();
                oscureciendoFondo = false;
            }
        }else{
            opacidadFondo -= GetFrameTime() * 2.0f;
            if (opacidadFondo <= 0.0f) {
                opacidadFondo = 0.0f;
                cambiandoFondo = false;
            }
        }
    }
    // Dibujar fondo
    Texture2D fondo = FondosMenu[fondoMenuActual];
    DrawTexturePro(
        fondo,
        {0, 0, (float)fondo.width, (float)fondo.height},
        {0, 0, (float)GetScreenWidth(), (float)GetScreenHeight()},
        {0, 0}, 0.0f, WHITE
    );
    // Oscurecer solamente el fondo
    DrawRectangle(
        0, 0,
        GetScreenWidth(),
        GetScreenHeight(),
        Fade(BLACK, opacidadFondo)
    );

    // Titulo
    const char *texto = "ENIGMA MANOR";
    int tamanio = 90;
    int x = (GetScreenWidth() - MeasureText(texto, tamanio)) / 6;
    DrawText(texto, x, 300, tamanio, WHITE);
    // Botones
        // Botones
    Rectangle botonNEWGAME  = {350, 450, 400, 70};
    Rectangle botonCONTINUE = {350, 550, 400, 70};
    Rectangle botonSALIR    = {350, 650, 400, 70};

    if (BotonMenu(botonNEWGAME, "NEW GAME")) {
        GameOver();                           // reinicia mapas, vida y posición
        remove(archivoGuardado.c_str());      // borra el guardado viejo
        personajeSeleccionado = 0;
        return ELEGIRPERSONAJE;
    }

    if (BotonMenu(botonCONTINUE, "CONTINUE")) {
        if (cargarPartida()) return JUEGO;    // si cargó bien, entra directo al juego
    }

    if (BotonMenu(botonSALIR, "SALIR")) return SALIR;

    return MENU;
}

void mapa() {
    ClearBackground(BLACK);
    if (invulnerable > 0.0f) invulnerable -= GetFrameTime();
    
    manejarEnigma();
    manejarMimic();
    manejarPaneles();
    if (!mostrandoEnigma && !trampaMimic.Despierto_m() 
        && !conversacionActiva && !panelAbierto()) {
        moverJugador();
    }
    if(conversacionActiva){
        actualizarDialogos();
    }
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
    dibujarUIMimic();
    dibujarUIPaneles();
    dibujarMensajeLlave();
    conversacion();
}

void GameOver(){
    jugador.vida = jugador.vidaMax;
    invulnerable = 0.0f;
    mensajellave = "";
    tiempoMensajeLlave = 0.0f;

    MapasJuego();           
    Capasjuego();           // recrea las capas (si no, se pierden)
    inicializarPuertasLlaves();
    InventarioDentro.clear();
    InicializarObjetos();
    mapaActual = 0;
    listaMapas[0].visitada = true;
    salaAnterior = -1;      // para que vuelva a mostrar el nombre de la sala

    jugadorPos = {1, 1};
    jugadorPixeles = celdaAPixeles(jugadorPos);
    jugadorMoviendose = false;

    direccionJugador = NINGUNA;
    frameJugador = 0;
    tiempoFrame = 0.0f;

    mostrandoEnigma = false;
    mensajeFeedback = "";
    tiempoFeedback = 0.0f;
    pausado = false;
    trampaMimic.Reiniciar_m();

    finalBueno = false;
}

void guardarPartida() {
    if (jugador.vida <= 0) return;   // no guardar si estas muerto
    if (personajeSeleccionado == 0) return; 

    DatosGuardado d;
    d.version = versionGuardado;
    d.personaje = personajeSeleccionado;
    d.vida = jugador.vida;
    d.mapa = mapaActual;
    d.x = jugadorPos.x;
    d.y = jugadorPos.y;
    d.direccion = (int)direccionJugador;

    for (int i = 0; i < numSalas; i++) {
        d.enigmaResuelto[i] = 0;
        d.visitada[i] = 0;
        if (i < (int)listaMapas.size()) {
            if (listaMapas[i].enigma.resuelto) d.enigmaResuelto[i] = 1;
            if (listaMapas[i].visitada) d.visitada[i] = 1;
        }
    }

    for(int i = 0; i < 4; i++){
        if(i < (int)objetosMapa.size()){
            d.llaves[i] = objetosMapa[i].recogido ? 1 : 0;
        }
    }

    ofstream archivo(archivoGuardado, ios::binary);
    if (!archivo) return;
    archivo.write((char*)&d, sizeof(d));
}

bool cargarPartida() {
    ifstream archivo(archivoGuardado, ios::binary);
    if (!archivo) return false;
    
    DatosGuardado d{};
    archivo.read((char*)&d, sizeof(d));
    if (archivo.gcount() != (streamsize)sizeof(d)) return false;   // archivo incompleto
    if (d.version != versionGuardado) return false;
    if (d.personaje < 1 || d.personaje > 2) return false;

    // Validar antes de aplicar nada
    if (d.mapa < 0 || d.mapa >= (int)listaMapas.size()) return false;
    Tamano t = obtenerTamano(listaMapas[d.mapa]);
    if (d.x < 0 || d.x >= t.columnas || d.y < 0 || d.y >= t.filas) return false;
    if (d.vida <= 0 || d.vida > jugador.vidaMax) return false;
    if (d.direccion < 0 || d.direccion > 4) return false;
    for(int i = 0; i< 4; i++){
        d.llaves[i]=0;
        if(i < (int)objetosMapa.size()){
            d.llaves[i]=objetosMapa[i].recogido ? 1 : 0;
        }
    }

    // Aplicar
    jugador.vida = d.vida;
    mapaActual = d.mapa;
    jugadorPos = {d.x, d.y};
    jugadorPixeles = celdaAPixeles(jugadorPos);
    direccionJugador = (Direccion)d.direccion;
    personajeSeleccionado = d.personaje;
    TexturasJugadores(d.personaje);
    InicializarNPCs(d.personaje);
    jugadorMoviendose = false;
    mostrandoEnigma = false;
    invulnerable = 0.0f;
    salaAnterior = -1;   // para que muestre el nombre de la sala
    listaMapas[mapaActual].visitada = true;

    for(int i = 0; i < numSalas; i++){
        listaMapas[i].visitada =
            d.visitada[i] == 1;

        listaMapas[i].enigma.resuelto =
            d.enigmaResuelto[i] == 1;

        if(listaMapas[i].enigma.existe && listaMapas[i].enigma.resuelto){
            Enigma& en = listaMapas[i].enigma;
            desbloquearPuerta(en.salaPuerta, en.puertaAbre);
        }
    }

    listaMapas[mapaActual].visitada = true;
    InventarioDentro.clear();
    InicializarObjetos();

    for(int i = 0; i < 4; i++)
    {
        if(d.llaves[i] == 1){
            objetosMapa[i].recogido = true;

            InventarioDentro.push_back(
                objetosMapa[i].objeto
            );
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
            if (tex.id == 0) TraceLog(LOG_ERROR, "No se pudo cargar frame %d", frame + 1);
            cargado = frame;
        }

        BeginDrawing();
        ClearBackground(BLACK);
        DrawTexturePro(tex, {0, 0, (float)tex.width, (float)tex.height},
                    {0, 0, (float)GetScreenWidth(), (float)GetScreenHeight()}, {0, 0}, 0, WHITE);
        EndDrawing();
    }
    UnloadTexture(tex);
}


//CLASS PANEL
//Cerca de Puerta con PIN
bool Panel::Cerca() const {
    return mapaActual == sala && puertaBloqueada(salaPuerta, puertaAbre) && abs(jugadorPos.x - pos.x) + abs(jugadorPos.y - pos.y) <= 1;
}
//TECLADO PIN
void Panel::Actualizar() {
    // Si esta cerrado se puede interactuar
    if (!abierto) {
        if (Cerca() && !jugadorMoviendose && IsKeyPressed(KEY_E)) {
            abierto = true;
            pin = "";
        }
        return;
    }
    // Si esta abierto: lee numeros
    for (int k = 0; k <= 9; k++) {
        if ((IsKeyPressed(KEY_ZERO + k) || IsKeyPressed(KEY_KP_0 + k)) && pin.size() < 4)
            pin.push_back('0' + k);                 // push: agrega
    }
    if (IsKeyPressed(KEY_BACKSPACE) && !pin.empty())
        pin.pop_back();                             // pop: borra el ultimo
    if (IsKeyPressed(KEY_Q))
        abierto = false;                            // salir

    // Enter: revisar el codigo
    if ((IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER)) && pin.size() == 4) {
        if (pin == codigo) {
            desbloquearPuerta(salaPuerta, puertaAbre);
            abierto = false;
        }
        pin = "";                                   // vaciar si fallo
    }
}
//DIBUJA TECLADO
void Panel::Dibujar() {
    if (!abierto) {
        if (Cerca() && !jugadorMoviendose) {
            DrawRectangle(GetScreenWidth() / 2 - 180, GetScreenHeight() - 100, 360, 40, Fade(BLACK, 0.8f));
            DrawText("Presiona [E] para usar el panel", GetScreenWidth() / 2 - 140, GetScreenHeight() - 90, 20, YELLOW);
        }
        return;
    }

    DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Fade(BLACK, 0.7f));
    float px = GetScreenWidth() / 2.0f - 170;
    float py = GetScreenHeight() / 2.0f - 270;
    DrawText(string(pin.size(), '*').c_str(), px + 100, py, 60, WHITE);

    for (int i = 0; i < 12; i++) {
        Rectangle r = {px + (i % 3) * 120, py + 100 + (i / 3) * 100, 100, 80};
        Color c = DARKGRAY;
        const char* texto = TextFormat("%d", i + 1);
        if (i == 9)  { c = RED;   texto = "<-"; }
        if (i == 10) { texto = "0"; }
        if (i == 11) { c = GREEN; texto = "OK"; }
        DrawRectangleRec(r, c);
        DrawText(texto, r.x + 30, r.y + 20, 40, WHITE);

        // Clic con mouse
        if (CheckCollisionPointRec(GetMousePosition(), r) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            if (i < 9 && pin.size() < 4) pin.push_back('1' + i);
            else if (i == 9 && !pin.empty()) pin.pop_back();
            else if (i == 10 && pin.size() < 4) pin.push_back('0');
            else if (i == 11 && pin.size() == 4) {
                if (pin == codigo) {
                    desbloquearPuerta(salaPuerta, puertaAbre);
                    abierto = false;
                }
                pin = "";
            }
        }
    }
}

bool panelAbierto() {
    for (auto& p : paneles) if (p.Abierto()) return true;
    return false;
}

void manejarPaneles() {
    for (auto& p : paneles) p.Actualizar();
}

void dibujarUIPaneles() {
    for (auto& p : paneles) p.Dibujar();
}
// Dibuja el aparato en la pared (dentro de BeginMode2D)
void dibujarPanelesMundo() {
    for (auto& p : paneles) {
        if (p.GetSala() != mapaActual) continue;
        Pos c = p.GetPos();
        bool bloqueada = puertaBloqueada(p.GetSalaPuerta(), p.GetPuertaAbre());
        Rectangle r = { (float)(c.x * tamanoCelda + 20), (float)(c.y * tamanoCelda + 15), 40, 50 };
        DrawRectangleRec(r, DARKGRAY);
        DrawRectangle((int)r.x + 8, (int)r.y + 8, 24, 12, bloqueada ? RED : GREEN);
        DrawRectangleLinesEx(r, 2, BLACK);
    }
}