#include <iostream>
#include <raylib.h>
#include <vector>
//#include <queue>
//#include <cmath>

using namespace std;



const int tamanoCelda = 50; //50x50pix
//barra de carga
int progreso = 0;
//pausa
bool pausado = false;
//Player
Texture2D texturaJugador;

Texture2D texturaFondo;

Texture2D texturaPared;
Texture2D texturaPared2;
Texture2D texturaPiso;
Texture2D texturaPuerta;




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

void CargarTexturas(){
    texturaJugador = LoadTexture("assets/images/Game/Jugador.png");
    texturaPared = LoadTexture("assets/images/Game/Pared.png");
    texturaPared2 = LoadTexture("assets/images/Game/Pared2.png");
    texturaPiso = LoadTexture("assets/images/Game/Piso.png");
    texturaPuerta = LoadTexture("assets/images/Game/Puerta.png");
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
            {1,1,1,3,1,1,3,1,1,1},
            {1,0,0,0,0,0,0,0,0,1},
            {1,0,1,1,0,0,1,0,0,1},
            {1,0,0,0,0,0,1,0,0,1},
            {1,0,1,0,0,0,0,0,0,2},   // puerta en columna 9, fila 4
            {1,0,1,0,1,1,0,1,0,1},
            {1,0,0,0,0,0,0,1,0,1},
            {1,0,1,1,0,0,0,0,0,1},
            {1,0,0,0,0,0,0,0,0,1,},
            {1,1,1,1,1,1,1,1,1,1}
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
            {1,1,1,3,1,1,3,1,1,1},
            {1,0,0,1,0,0,0,0,0,1},
            {2,0,1,1,0,0,1,0,0,1},
            {1,0,0,0,1,0,1,0,0,1},
            {1,0,1,0,0,0,1,0,0,2},
            {1,1,1,1,1,1,1,1,1,1},
        };

        Pos puertaMapa0 = {9, 4};//Puerta
        Pos llegadaEnMapa1 = {1, 2};//Llegada
        agregarPuerta(0, puertaMapa0, 1, llegadaEnMapa1);

        Pos puertaMapa1 = {0, 2};//Puerta
        Pos llegadaEnMapa0 = {8, 4};//Llegada
        agregarPuerta(1, puertaMapa1, 0, llegadaEnMapa0);
        Pos puertaMapa1_1 = {19, 2};//Puerta
        Pos llegadaEnMapa2 = {1, 2};//Llegada
        agregarPuerta(1, puertaMapa1_1, 2, llegadaEnMapa2);

        Pos puertaMapa2 = {0, 2};//Puerta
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

    if(valorCelda == 1 || valorCelda == 3){   // 1 = pared, 3 = celda especial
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

    // 1) Si NO esta caminando, revisamos si hay una tecla sostenida
    if(jugadorMoviendose == false){
        Pos posicionNueva = jugadorPos;
        bool seMovioConTeclado = false;

        if(IsKeyDown(KEY_W)){
            posicionNueva.y = posicionNueva.y - 1;
            seMovioConTeclado = true;
        }else if(IsKeyDown(KEY_S)){
            posicionNueva.y = posicionNueva.y + 1;
            seMovioConTeclado = true;
        }else if(IsKeyDown(KEY_A)){
            posicionNueva.x = posicionNueva.x - 1;
            seMovioConTeclado = true;
        }else if(IsKeyDown(KEY_D)){
            posicionNueva.x = posicionNueva.x + 1;
            seMovioConTeclado = true;
        }

        if(seMovioConTeclado == true){
            if(esTransitable(mapaDondeEstoy, posicionNueva, puertaAbierta) == true){
                jugadorPos = posicionNueva;     // celda a la que va
                jugadorMoviendose = true;       // empieza a caminar hacia ella
            }
        }
    }
    // 2) Si esta caminando, avanza un poco hacia su celda
    if(jugadorMoviendose == true){
        Vector2 objetivo = celdaAPixeles(jugadorPos);

        //shift corre
        float velocidadActual = velocidadJugador;
        if(IsKeyDown(KEY_LEFT_SHIFT)){
            velocidadActual = velocidadJugadorCorriendo;
        }

        bool llego = moverHaciaObjetivo(jugadorPixeles, objetivo, velocidadActual);

        // 3) Al llegar a la celda, revisamos si era una puerta
        if(llego == true){
            jugadorMoviendose = false;
            revisarPuerta();
        }
    }
}
//Se usa centrar el mapa y el jugador en la pantalla
Vector2 ObtnerCentrar() {
    Tamano tamano = obtenerTamano(listaMapas[mapaActual]);
    return {
        GetScreenWidth()  / 2.0f - (tamano.columnas * tamanoCelda) / 2.0f,
        GetScreenHeight() / 2.0f - (tamano.filas   * tamanoCelda) / 2.0f
    };
}
void dibujarMapa() {
    Mapa& mapaDondeEstoy = listaMapas[mapaActual];
    Tamano tamano = obtenerTamano(mapaDondeEstoy);
    Vector2 offset = ObtnerCentrar();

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
            }

            Rectangle origen = {0, 0, (float)textura.width, (float)textura.height};
            Rectangle destino = {
                offset.x + columna * tamanoCelda,
                offset.y + fila * tamanoCelda,
                (float)tamanoCelda,
                (float)tamanoCelda
            };
            Vector2 pivote = {0, 0};

            DrawTexturePro(textura, origen, destino, pivote, 0.0f, WHITE);
        }
    }
}
void dibujarJugador() {
    Vector2 offset = ObtnerCentrar();

    //Posicion jugador + con mapa centrado
    Vector2 posicionDibujo = {
        jugadorPixeles.x + offset.x,
        jugadorPixeles.y + offset.y
    };

    DrawTextureEx(
        texturaJugador, //textura
        posicionDibujo, //posicion
        0.0f, //rotacion
        2.5f, //escala
        WHITE
    );
}
void dibujarFondo(){
    texturaFondo = LoadTexture("assets/images/Game/FondoGame1.png");

    Rectangle origen  = {0, 0, (float)texturaFondo.width, (float)texturaFondo.height};
    Rectangle destino = {0, 0, (float)GetScreenWidth(), (float)GetScreenHeight()};
    DrawTexturePro(texturaFondo, origen, destino, {0, 0}, 0.0f, WHITE);
}
void mapa() {
    ClearBackground(BLACK);

    moverJugador();
    dibujarFondo();
    dibujarMapa();
    dibujarJugador();
}


int main(){
    int ancho = GetMonitorWidth(0);
    int alto = GetMonitorHeight(0);
    
    InitWindow(ancho, alto, "MANSION DE LOS ENIGMAS");
    CargarTexturas();
    SetTargetFPS(120);
    SetExitKey(KEY_NULL);

    Pantalla PantallaActual = CARGA;

    MapasJuego();
    jugadorPixeles = celdaAPixeles(jugadorPos);
    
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
                    //mapa();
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