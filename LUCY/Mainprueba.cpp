#include <iostream>
#include <raylib.h>
#include <vector>
#include <algorithm>

using namespace std;

enum Direccion{
    DEF,
    UP,
    DOWN,
    LEFT,
    RIGHT
};

struct ObjetoInventario{
    Texture2D Pootis;
};

Texture2D* ObtenerSpriteFerber(
    Direccion dir,
    Texture2D& arriba,
    Texture2D& abajo,
    Texture2D& izquierda,
    Texture2D& derecha)
{
    switch(dir)
    {
        case UP: return &arriba;
        case LEFT: return &izquierda;
        case RIGHT: return &derecha;
        default: return &abajo;
    }
}

void DibujarNPC(
    Texture2D textura,
    Rectangle origen,
    Rectangle destino)
{
    if(IsTextureValid(textura))
    {
        DrawTexturePro(textura, origen, destino, {0,0}, 0, WHITE);
    }
    else
    {
        DrawRectangleRec(destino, BLUE);
    }
}

Color LIMATURQUESA = {85, 235, 185, 255};
Color LILA = {200, 162, 255, 255};

void DibujarSlotInventario(
    Rectangle rectSlot,
    const Texture2D* textura,
    const char* etiquetaVacia
) {
    if (textura != nullptr && IsTextureValid(*textura)) {
        const float escala = 2.0f;
        float anchoObj = rectSlot.width * escala;
        float altoObj = rectSlot.height * escala;

        Rectangle dstObjeto = {
            rectSlot.x + (rectSlot.width - anchoObj) / 2.0f,
            rectSlot.y + (rectSlot.height - altoObj) / 2.0f,
            anchoObj,
            altoObj
        };

        Rectangle src = { 0.0f, 0.0f, (float)textura->width, (float)textura->height };
        DrawTexturePro(*textura, src, dstObjeto, { 0.0f, 0.0f }, 0.0f, WHITE);
    } else if (etiquetaVacia != nullptr) {
        int tamFuente = 22;
        int anchoTexto = MeasureText(etiquetaVacia, tamFuente);
        int xTexto = (int)(rectSlot.x + (rectSlot.width - anchoTexto) / 2.0f);
        int yTexto = (int)(rectSlot.y + (rectSlot.height - tamFuente) / 2.0f);
        DrawText(etiquetaVacia, xTexto, yTexto, tamFuente, DARKPURPLE);
    }
}

void DibujarAvisoObjetoRecibido(
    const char* mensaje,
    float& tiempoRestante,
    float dt,
    int anchoPantalla
) {
    if (tiempoRestante <= 0.0f) {
        return;
    }

    tiempoRestante -= dt;
    if (tiempoRestante < 0.0f) {
        tiempoRestante = 0.0f;
    }

    float alfa = (tiempoRestante < 0.6f) ? (tiempoRestante / 0.6f) : 1.0f;
    int tamFuente = 20;
    int anchoTexto = MeasureText(mensaje, tamFuente);
    float anchoCaja = (float)anchoTexto + 36.0f;
    float altoCaja = 44.0f;

    Rectangle caja = {
        ((float)anchoPantalla - anchoCaja) / 2.0f,
        20.0f,
        anchoCaja,
        altoCaja
    };

    DrawRectangleRec(caja, Fade(Color{25, 30, 45, 255}, 0.90f * alfa));
    DrawRectangleLinesEx(caja, 2.5f, Fade(LILA, alfa));
    DrawText(
        mensaje,
        (int)(caja.x + 18.0f),
        (int)(caja.y + 12.0f),
        tamFuente,
        Fade(DARKPURPLE, alfa)
    );
}

void MostrarInventario(const vector<ObjetoInventario>& inventario, Sound sonidoPootis) {
    const float tamSlot = 100.0f;
    const float escalaObjeto = 2.0f;
    const float altoFila = (tamSlot * escalaObjeto) + 5.0f;
    const size_t cantidadSlots = max<size_t>(1, inventario.size());
    const float altoPanel = 70.0f + cantidadSlots * altoFila;

    Rectangle panel = { 20.0f, 75.0f, 320.0f, altoPanel };
    DrawRectangleRec(panel, LILA);
    DrawRectangleLinesEx(panel, 3.0f, DARKPURPLE);
    //DrawText("INVENTARIO", (int)panel.x + 15, (int)panel.y + 12, 20, DARKPURPLE);

    float xCentrado = panel.x + (panel.width - tamSlot) / 2.0f;
    Vector2 mousePos = GetMousePosition();
    bool clicIzquierdo = IsMouseButtonPressed(MOUSE_LEFT_BUTTON);

    if (inventario.empty()) {
        Rectangle slotVacio = { xCentrado, panel.y - 30.0f, tamSlot, tamSlot };
        DibujarSlotInventario(slotVacio, nullptr, "Vacio");
        return;
    }

    for (size_t i = 0; i < inventario.size(); ++i) {
        Rectangle slot = { xCentrado, panel.y + 70.0f + i * altoFila, tamSlot, tamSlot };
        bool hover = CheckCollisionPointRec(mousePos, slot);

        if (hover && clicIzquierdo) {
            PlaySound(sonidoPootis);
        }

        DibujarSlotInventario(slot, &inventario[i].Pootis, nullptr);
    }
}

void DibujarCajaDialogo(const char* texto, int ancho, int alto, int npcActual){

    switch(npcActual){
        case 1: //colores de Soul :3
            DrawRectangle(
                40,
                alto - 170,
                ancho - 80,
                130,
                Fade(BEIGE, 0.90f)
            );

            DrawRectangleLines(
                40,
                alto - 170,
                ancho - 80,
                130,
                BROWN
            );

            DrawText(
                texto,
                65,
                alto - 130,
                22,
                BROWN
            );

            DrawText(
                "[F] Continuar",
                ancho - 220,
                alto - 70,
                20,
                BROWN
            );

            break;
        
        case 2:
            DrawRectangle(
                40,
                alto - 170,
                ancho - 80,
                130,
                Fade(LIMATURQUESA, 0.90f)
            );

            DrawRectangleLines(
                40,
                alto - 170,
                ancho - 80,
                130,
                DARKGREEN
            );

            DrawText(
                texto,
                65,
                alto - 130,
                22,
                DARKGREEN
            );

            DrawText(
                "[F] Continuar",
                ancho - 220,
                alto - 70,
                20,
                DARKGREEN
            );

            break;

        default:
            DrawRectangle(
                40,
                alto - 170,
                ancho - 80,
                130,
                Fade(LILA, 0.90f)
            );

            DrawRectangleLines(
                40,
                alto - 170,
                ancho - 80,
                130,
                DARKPURPLE
            );

            DrawText(
                texto,
                65,
                alto - 130,
                22,
                DARKPURPLE
            );

            DrawText(
                "[F] Continuar",
                ancho - 220,
                alto - 70,
                20,
                DARKPURPLE
            );

            break;
    }
}

void conversacionChida(
    Texture2D Ferberguapo,
    Texture2D spriteNPC,
    float& progresoEntrada,
    float dt,
    int anchoPantalla,
    int altoPantalla,
    float velEntrada = 12.0f
) {
    progresoEntrada += dt * velEntrada;
    if (progresoEntrada > 1.0f) {
        progresoEntrada = 1.0f;
    }

    float t = 1.0f - (1.0f - progresoEntrada) * (1.0f - progresoEntrada);

    float estamrd = altoPantalla * 1.05f;
    float posY = (float)altoPantalla - estamrd - 0.0f;

    if (IsTextureValid(Ferberguapo)) {
        float aspectF = (Ferberguapo.height > 0) ? ((float)Ferberguapo.width / (float)Ferberguapo.height) : 0.5f;        
        float hF = estamrd;
        float wF = hF * aspectF;

        float xInicioF = -wF - 40.0f;
        float xFinF = 20.0f;
        float xActualF = xInicioF + (xFinF - xInicioF) * t;

        Rectangle srcFerber = { 0.0f, 0.0f, (float)Ferberguapo.width, (float)Ferberguapo.height };
        Rectangle dstFerber = { xActualF, posY, wF, hF };
        DrawTexturePro(Ferberguapo, srcFerber, dstFerber, { 0.0f, 0.0f }, 0.0f, WHITE);
    }

    if (IsTextureValid(spriteNPC)) {
        float aspectN = (float)spriteNPC.width / (float)spriteNPC.height;
        float hN = estamrd;
        float wN = hN * aspectN;

        float xInicioN = (float)anchoPantalla + 40.0f;
        float xFinN = (float)anchoPantalla - wN - 20.0f;
        float xActualN = xInicioN + (xFinN - xInicioN) * t;

        Rectangle srcNpc = { 0.0f, 0.0f, (float)spriteNPC.width, (float)spriteNPC.height };
        Rectangle dstNpc = { xActualN, posY, wN, hN };
        DrawTexturePro(spriteNPC, srcNpc, dstNpc, { 0.0f, 0.0f }, 0.0f, WHITE);
    }
}

int main(){

    InitAudioDevice();
    Music fondo = LoadMusicStream("assets/fondo.ogg");
    Sound intsoul = LoadSound("assets/soul.wav");
    Sound sonidopootis = LoadSound("assets/pootis.wav");
    PlayMusicStream(fondo);

    const int ancho = 1280;
    const int alto = 720;
    const float pantalla = 2000.0f;
    const float tamVisual = 192.0f;
    const float tamChoque = 120.0f;
    float tamFerber = tamChoque;
    bool bloquearF = false;

    InitWindow(ancho, alto, "Entorno Gráfico oosi :v");
    SetTargetFPS(60);

    Vector2 posFerber = {pantalla/2.0f, pantalla/2.0f};
    float velocidad = 260.0f;

    Camera2D camara = {0};
    camara.target = posFerber;
    camara.offset = {ancho/2.0f, alto/2.0f};
    camara.zoom = 1.0f;

    Texture2D imgFondo = LoadTexture("assets/fondo.png");

    Texture2D FerberArriba = LoadTexture("assets/ferber_back.png");
    Texture2D FerberAbajo = LoadTexture("assets/ferber_front.png");
    Texture2D FerberIzquierda = LoadTexture("assets/ferber_left.png");
    Texture2D FerberDerecha = LoadTexture("assets/ferber_right.png");

    Direccion dirFerber = DOWN;
    
    Texture2D Soul = LoadTexture("assets/soulecito.png");
    Texture2D Avaron = LoadTexture("assets/avaronhdp.png");
    Texture2D Pootis = LoadTexture("assets/pootis.png");
    Texture2D SpriteSoul = LoadTexture("assets/sprite_soul.png");
    Texture2D SpriteAvaron = LoadTexture("assets/sprite_avaron.png");
    Texture2D Ferberguapo = LoadTexture("assets/sprite_ferber.png");

    Rectangle soulVisualRect = {
        pantalla - tamVisual - 80.0f,
        60.0f,
        tamVisual,
        tamVisual
    };

    Rectangle soulChoqueRect = {
        soulVisualRect.x + (tamVisual - tamChoque) / 2.0f,
        soulVisualRect.y + (tamVisual - tamChoque) / 2.0f,
        tamChoque,
        tamChoque
    };

    Rectangle zonaInteraccionSoul = {
        soulVisualRect.x - 50.0f,
        soulVisualRect.y - 50.0f,
        soulVisualRect.width + 100.0f,
        soulVisualRect.height + 100.0f
    };

    Rectangle origensoul = {
        0.0f,
        0.0f,
        (float)Soul.width, (float)Soul.height
    };

    Rectangle avaronVisualRect = {
        80.0f,
        pantalla - tamVisual - 80.0f,
        tamVisual,
        tamVisual
    };

    Rectangle avaronChoqueRect = {
        avaronVisualRect.x + (tamVisual - tamChoque) / 2.0f,
        avaronVisualRect.y + (tamVisual - tamChoque) / 2.0f,
        tamChoque,
        tamChoque
    };

    Rectangle zonaInteraccionAvaron = {
        avaronVisualRect.x - 50.0f,
        avaronVisualRect.y - 50.0f,
        avaronVisualRect.width + 100.0f,
        avaronVisualRect.height + 100.0f
    };

    Rectangle origenavaron = {
        0.0f,
        0.0f,
        (float)Avaron.width, (float)Avaron.height
    };

    vector<Rectangle> choque = {
        {-50.0f, -50.0f, pantalla + 100.0f, 50.0f },//Borde arriba
        {-50.0f, pantalla, pantalla + 100.0f, 50.0f },//Borde abajo
        {-50.0f, 0.0f, 50.0f, pantalla },//Borde izquierda
        {pantalla, 0.0f, 50.0f, pantalla },//Borde derecha
        soulChoqueRect,
        avaronChoqueRect
    };

    bool objSoul = false;
    bool inventarioabierto = false;
    bool salirjuego = false;
    bool dialogoActivo = false;
    int npcActual = 0;
    vector<ObjetoInventario> inventario;
    Rectangle idleInventario = {20.0f, 20.0f, 250.0f, 42.0f};
    Rectangle idleSalir = {285.0f, 20.0f, 165.0f, 42.0f};
    float animConversacionSoul = 0.0f;
    float animConversacionAvaron = 0.0f;

    while (!WindowShouldClose() && !salirjuego) {
        float dt = GetFrameTime();
        UpdateMusicStream(fondo);
        Vector2 mousePos = GetMousePosition();
        bool hoverInventario = CheckCollisionPointRec(mousePos, idleInventario);
        bool hoverSalir = CheckCollisionPointRec(mousePos, idleSalir);
    
        if (hoverInventario && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)){
            inventarioabierto = !inventarioabierto;
        }

        if (hoverSalir && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)){
            salirjuego = true;
        }

        Vector2 dir = { 0.0f, 0.0f };
        
        if (!dialogoActivo){
            if (IsKeyDown(KEY_RIGHT)){
                dir.x += 1.0f;
                dirFerber = RIGHT;
            }

            if (IsKeyDown(KEY_LEFT)){
                dir.x -= 1.0f;
                dirFerber = LEFT;
            }

            if (IsKeyDown(KEY_DOWN)){
                dir.y += 1.0f;
                dirFerber = DOWN;
            }

            if (IsKeyDown(KEY_UP)){
                dir.y -= 1.0f;
                dirFerber = UP;
            }
        }

        if (dir.x != 0.0f && dir.y != 0.0f){
            dir.x *= 0.7071f;
            dir.y *= 0.7071f;
        }

        posFerber.x += dir.x * velocidad * dt;
        posFerber.x = max(tamFerber / 2.0f, min(posFerber.x, pantalla - tamFerber / 2.0f));
        Rectangle rectFerber = {
            posFerber.x - tamFerber / 2.0f,
            posFerber.y - tamFerber / 2.0f,
            tamFerber,
            tamFerber
        };
        for (const auto& muro : choque){
            if (CheckCollisionRecs(rectFerber, muro)){
                posFerber.x -= dir.x * velocidad * dt;
                break;
            }
        }

        posFerber.y += dir.y * velocidad * dt;
        posFerber.y = max(tamFerber / 2.0f, min(posFerber.y, pantalla - tamFerber / 2.0f));
        rectFerber.x = posFerber.x - tamFerber / 2.0f;
        rectFerber.y = posFerber.y - tamFerber / 2.0f;
        for (const auto& muro : choque){
            if (CheckCollisionRecs(rectFerber, muro)) {
                posFerber.y -= dir.y * velocidad * dt;
                break;
            }
        }

        camara.target = posFerber;
        BeginDrawing();
        ClearBackground(BLACK);
        BeginMode2D(camara);

            if (IsTextureValid(imgFondo)){
                Rectangle inFondo = { 0.0f, 0.0f, (float)imgFondo.width, (float)imgFondo.height };
                Rectangle finFondo = { 0.0f, 0.0f, pantalla, pantalla };
                DrawTexturePro(imgFondo, inFondo, finFondo, { 0.0f, 0.0f }, 0.0f, WHITE);
            }

            DibujarNPC(Soul, origensoul, soulVisualRect);

            DibujarNPC(Avaron, origenavaron, avaronVisualRect);

            Texture2D* imgActual = ObtenerSpriteFerber(
                dirFerber,
                FerberArriba,
                FerberAbajo,
                FerberIzquierda,
                FerberDerecha
            );

            if (IsTextureValid(*imgActual)){

                Rectangle srcFerber = {
                    0.0f,
                    0.0f,
                    (float)imgActual->width,
                    (float)imgActual->height
                };

                Rectangle dstFerber = {
                    posFerber.x - tamVisual / 2.0f,
                    posFerber.y - tamVisual / 2.0f,
                    tamVisual,
                    tamVisual
                };

                DrawTexturePro(
                    *imgActual,
                    srcFerber,
                    dstFerber,
                    {0.0f,0.0f},
                    0.0f,
                    WHITE
                );
            }
        EndMode2D();

        DrawRectangleRec(idleInventario, LILA);
        DrawRectangleLinesEx(idleInventario, 2.0f, DARKPURPLE);
        const char* textoinv = inventarioabierto ? "Cerrar Inventario" : "Abrir Inventario";
        DrawText(textoinv, (int)idleInventario.x + 16, (int)idleInventario.y + 11, 20, hoverInventario ? WHITE : DARKPURPLE);

        DrawRectangleRec(idleSalir, LILA);
        DrawRectangleLinesEx(idleSalir, 2.0f, DARKPURPLE);
        DrawText("Cerrar Juego", (int)idleSalir.x + 16, (int)idleSalir.y + 11, 20, hoverSalir ? WHITE : DARKPURPLE);
        
        bool cercaSoul = CheckCollisionRecs(rectFerber, zonaInteraccionSoul);
        bool cercaAvaron = CheckCollisionRecs(rectFerber, zonaInteraccionAvaron);
        
        if((cercaSoul || cercaAvaron) && !dialogoActivo)
        {
            const char* avisoF = "Presiona [F] para interactuar";
            int tamAviso = 22;
            int anchoAviso = MeasureText(avisoF, tamAviso) + 24;
            Rectangle cajaAviso = { (ancho - anchoAviso) / 2.0f, alto - 220.0f, (float)anchoAviso, 38.0f };
            DrawRectangleRec(cajaAviso, Fade(LILA, 0.80f));
            DrawRectangleLinesEx(cajaAviso, 2.0f, DARKPURPLE);
            DrawText(avisoF, (int)cajaAviso.x + 12, (int)cajaAviso.y + 8, tamAviso, DARKPURPLE);
        }

        if (cercaSoul && IsKeyPressed(KEY_F) && !dialogoActivo) {
            dialogoActivo = true;
            npcActual = 1;
            bloquearF = true;
            animConversacionSoul = 0.0f;

            if (!objSoul) {
                objSoul = true;
                inventario.push_back({ Pootis });
                PlaySound(intsoul);
            }
        }

        if(cercaAvaron && IsKeyPressed(KEY_F) && !dialogoActivo){
            dialogoActivo = true;
            npcActual = 2;
            bloquearF = true;
            animConversacionAvaron = 0.0f;
        }

        if(dialogoActivo && !bloquearF && IsKeyPressed(KEY_F)){
            dialogoActivo = false;
            npcActual = 0;
        }

        if(!IsKeyDown(KEY_F))
        {
            bloquearF = false;
        }

        if (inventarioabierto){
            MostrarInventario(inventario, sonidopootis);
        }

        if(dialogoActivo){
            if(npcActual == 1){
                conversacionChida(
                    Ferberguapo,
                    SpriteSoul,
                    animConversacionSoul,
                    dt,
                    ancho,
                    alto,
                    12.0f
                );

                DibujarCajaDialogo(
                    "Soul: HAY MORRONES AJO PEREJIL ZANAHORIA TOMATE LIMON Y LECHUGA",
                    ancho,
                    alto,
                    npcActual
                );
            }

            if(npcActual == 2){
                conversacionChida(
                    Ferberguapo,
                    SpriteAvaron,
                    animConversacionAvaron,
                    dt,
                    ancho,
                    alto,
                    12.0f
                );

                DibujarCajaDialogo(
                    "Avaron: Bitch",
                    ancho,
                    alto,
                    npcActual
                );
            }
        }
        EndDrawing();
    }

    if (IsTextureValid(imgFondo)) UnloadTexture(imgFondo);
    if (IsTextureValid(FerberArriba))    UnloadTexture(FerberArriba);
    if (IsTextureValid(FerberAbajo))     UnloadTexture(FerberAbajo);
    if (IsTextureValid(FerberIzquierda)) UnloadTexture(FerberIzquierda);
    if (IsTextureValid(FerberDerecha))   UnloadTexture(FerberDerecha);
    if (IsTextureValid(Soul)) UnloadTexture(Soul);
    if (IsTextureValid(Avaron)) UnloadTexture(Avaron);

    UnloadMusicStream(fondo);
    UnloadSound(intsoul);
    UnloadSound(sonidopootis);
    CloseAudioDevice();

    CloseWindow();
    return 0;
}