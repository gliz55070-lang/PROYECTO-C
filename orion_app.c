/*
 * orion_app.c - "¿Llega Orion a la Luna?" como aplicacion de Windows en C
 *
 * Situacion-Problema 3: Inyeccion Translunar - TLI e Inercia en
 * Trayectoria Libre (1.a Ley de Newton y Energia)
 *
 * Integrantes: Lopez Tomas, Roa Pertile, Hernandez Kairuz,
 *              Gonzales Liz, Santillan Paula
 *
 * Es la version de escritorio de la pagina web, escrita en C con la API
 * de Windows (Win32) y GDI para dibujar. Cada seccion de la pagina es un
 * boton de la barra lateral.
 *
 * Compilar (MinGW / GCC):
 *   gcc -std=c99 -Wall -O2 -mwindows -municode -o orion.exe orion_app.c -lcomctl32 -lgdi32 -lm
 */

#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif

#include <windows.h>
#include <commctrl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include <math.h>

/* ================================================================== */
/* Constantes fisicas (SI)                                             */
/* ================================================================== */
#define G       6.67430e-11
#define MT      5.9722e24
#define RT      6.3710e6
#define ML      7.342e22
#define RL      1.7374e6
#define G0      9.80665
#define J_TNT   4.184e9
#define J_KWH   3.6e6
#define DT      60.0
#define UMBRAL  5000.0
#define DV_VUELTA_MIN 850.0

/* ================================================================== */
/* Medidas de la ventana (en pixeles "base", se escalan con ESC)        */
/* ================================================================== */
#define WIN_W   1230
#define WIN_H   820
#define NAV_W   230
#define X0      252          /* comienzo del contenido */
#define CW      950          /* ancho del contenido     */

/* Paleta natural (igual que la pagina) */
#define C_FONDO    RGB(244, 238, 226)
#define C_CARD     RGB(255, 251, 243)
#define C_INSET    RGB(245, 238, 223)
#define C_BORDE    RGB(224, 212, 188)
#define C_PETROLEO RGB(47, 111, 115)
#define C_PETRO_OS RGB(31, 77, 80)
#define C_PETRO_SU RGB(226, 236, 233)
#define C_TERRA    RGB(180, 87, 47)
#define C_TERRA_SU RGB(246, 230, 218)
#define C_TEXTO    RGB(46, 43, 36)
#define C_GRIS     RGB(107, 99, 84)
#define C_PIEDRA   RGB(140, 130, 112)
#define C_VERDE    RGB(79, 125, 53)
#define C_VERDE_SU RGB(232, 239, 224)
#define C_ROJO     RGB(166, 58, 44)
#define C_ROJO_SU  RGB(244, 226, 220)
#define C_MOSTAZA  RGB(176, 130, 22)
#define C_MOST_SU  RGB(244, 236, 214)
#define C_OLIVA    RGB(138, 154, 91)
#define C_BLANCO   RGB(255, 255, 255)

/* ================================================================== */
/* Identificadores de controles                                        */
/* ================================================================== */
enum {
    ID_NAV = 100,                                   /* 100..107 */
    ID_TB_V = 200, ID_TB_M, ID_TB_H, ID_TB_D, ID_TB_ISP,
    ID_A_PLAY = 300, ID_A_RESET, ID_A_ESCALA,
    ID_B_SUB = 400,                                 /* 400..403 */
    ID_B_EDIT = 410, ID_B_COMPROBAR, ID_B_PASOS,
    ID_B_P1 = 420,                                  /* 420..423 */
    ID_B_P2 = 430,                                  /* 430..432 */
    ID_B_TBFM = 440, ID_B_TBFV, ID_B_M2, ID_B_V2, ID_B_LABRESET,
    ID_B_MAS = 450,                                 /* 450..453 */
    ID_B_MENOS = 460,                               /* 460..463 */
    ID_C_PLAY = 500, ID_C_RESET,
    ID_D_PRED = 600,                                /* 600..603 */
    ID_D_TBIDA = 610, ID_D_TBVUELTA, ID_D_FIRE, ID_D_NEXT, ID_D_RESTART,
    ID_DES_GUARDAR = 700
};

#define N_SECCIONES 8
enum { S_PORTADA, S_SIMULADOR, S_A, S_B, S_C, S_D, S_BARRIDO, S_DESARROLLO };

static const wchar_t *NOMBRE_SECCION[N_SECCIONES] = {
    L"Portada y consigna", L"Simulador", L"Inciso a) Newton", L"Inciso b) Energía cinética",
    L"Inciso c) Conservación", L"Inciso d) Combustible", L"Barrido de velocidades", L"Desarrollo e informe"
};

static const wchar_t *INTEGRANTES[5] = {
    L"Lopez Tomas", L"Roa Pertile", L"Hernandez Kairuz", L"Gonzales Liz", L"Santillan Paula"
};

/* ================================================================== */
/* Estado del programa                                                 */
/* ================================================================== */
typedef struct { double v, m, h, D, isp; } Datos;

typedef struct {
    double vcirc, dvI, dvV, ce, k, fI, fV, fI3, pozo, maxIda, maxV;
} Propulsion;

static HINSTANCE hInst;
static HWND hMain;
static double ESC = 1.0;               /* escala de la ventana */
static int seccion = S_PORTADA;
static Datos d;

static HFONT fTitulo, fH1, fH2, fTexto, fTextoB, fChico, fChicoB, fMono, fMonoChico, fBoton, fGrande;
static HBRUSH brCard, brFondo;

/* Inciso a */
static struct { int playing; double t, r_mru, r_g, v_g; int escala; } A;
/* Inciso b */
static struct {
    int sub, p1, p2, pasos, fb_clase, cmp[4];
    double fm, fv;
    wchar_t fb_tit[128], fb_txt[512];
} B;
/* Inciso c */
static struct { int playing, fin; double r, v; } Cc;
/* Inciso d */
static struct {
    int nivel, max, pred, fired, fb_clase;
    double ida1, vuelta2, ida3, vuelta3;
    wchar_t fb_tit[160], fb_txt[700];
} Dj;

/* Lista de controles creados */
typedef struct { int id; HWND h; } Control;
static Control ctrl[80];
static int n_ctrl = 0;

/* ================================================================== */
/* Fisica (igual que en la pagina y en tli.c)                          */
/* ================================================================== */
static double accel_neta(double r, double D)
{
    if (r <= RT || r >= D - RL) return 0.0;
    return -(G * MT) / (r * r) + (G * ML) / ((D - r) * (D - r));
}

static double pot_esp(double r, double D)
{
    double dl = D - r;
    if (dl < 1.0) dl = 1.0;
    return -(G * MT / r) - (G * ML / dl);
}

static double x_equilibrio(double D) { return D / (1.0 + sqrt(ML / MT)); }

static void paso_rk4(double *r, double *v, double D, double dt)
{
    double k1r = *v, k1v = accel_neta(*r, D);
    double k2r = *v + 0.5 * dt * k1v, k2v = accel_neta(*r + 0.5 * dt * k1r, D);
    double k3r = *v + 0.5 * dt * k2v, k3v = accel_neta(*r + 0.5 * dt * k2r, D);
    double k4r = *v + dt * k3v, k4v = accel_neta(*r + dt * k3r, D);
    *r += (dt / 6.0) * (k1r + 2.0 * k2r + 2.0 * k3r + k4r);
    *v += (dt / 6.0) * (k1v + 2.0 * k2v + 2.0 * k3v + k4v);
}

static double r0_de(void) { return RT + d.h; }
static double trabajo_minimo(void)
{
    return pot_esp(x_equilibrio(d.D), d.D) - (0.5 * d.v * d.v + pot_esp(r0_de(), d.D));
}
static double energia_cinetica(void) { return 0.5 * d.m * d.v * d.v; }

static Propulsion propulsion(void)
{
    Propulsion p;
    double r0 = r0_de(), rL = RL + 100000.0;
    p.vcirc = sqrt(G * MT / r0);
    p.dvI = d.v - p.vcirc;
    p.dvV = sqrt(2.0 * ((G * ML / rL) - (G * ML / (d.D - r0)))) - sqrt(G * ML / rL);
    if (p.dvV < DV_VUELTA_MIN) p.dvV = DV_VUELTA_MIN;
    p.ce = d.isp * G0;
    p.k = exp(p.dvI / p.ce) - 1.0;
    p.fI = d.m * p.k;
    p.fV = d.m * (exp(p.dvV / p.ce) - 1.0);
    p.fI3 = (d.m + p.fV) * p.k;
    p.pozo = (G * MT / RT) / (G * ML / RL);
    p.maxIda = ceil(p.fI3 * 1.8 / 100.0) * 100.0;
    p.maxV = ceil(p.fV * 3.0 / 100.0) * 100.0;
    return p;
}

static double dv_logrado(double fuel, double mf, double ce) { return ce * log((mf + fuel) / mf); }

/* ================================================================== */
/* Formato de numeros al estilo argentino                              */
/* ================================================================== */
static void fmt(double v, int dec, wchar_t *out)
{
    char buf[64], ent[64];
    int i, j, n, neg = v < 0.0;
    char *punto;
    wchar_t *o = out;

    snprintf(buf, sizeof buf, "%.*f", dec, fabs(v));
    punto = strchr(buf, '.');
    n = punto ? (int)(punto - buf) : (int)strlen(buf);
    memcpy(ent, buf, n);
    ent[n] = '\0';
    if (neg && atof(buf) != 0.0) *o++ = L'-';
    for (i = 0; i < n; i++) {
        *o++ = (wchar_t)ent[i];
        j = n - 1 - i;
        if (j > 0 && j % 3 == 0) *o++ = L'.';
    }
    if (punto) {
        *o++ = L',';
        for (i = 1; punto[i]; i++) *o++ = (wchar_t)punto[i];
    }
    *o = 0;
}

static void fmt_cient(double v, int dec, wchar_t *out)
{
    static const wchar_t *sup = L"⁰¹²³⁴⁵⁶⁷⁸⁹";
    wchar_t m[48], e[16];
    int ex, i, n = 0;
    char eb[16];

    if (v == 0.0) { wcscpy(out, L"0"); return; }
    ex = (int)floor(log10(fabs(v)));
    fmt(v / pow(10.0, ex), dec, m);
    snprintf(eb, sizeof eb, "%d", ex);
    for (i = 0; eb[i]; i++) e[n++] = eb[i] == '-' ? L'⁻' : sup[eb[i] - '0'];
    e[n] = 0;
    swprintf(out, 96, L"%ls × 10%ls", m, e);
}

/* ================================================================== */
/* Utilidades de dibujo (coordenadas base; el DC tiene la escala)       */
/* ================================================================== */
static int S(double v) { return (int)(v * ESC + 0.5); }

static void rect(HDC dc, int x, int y, int w, int h, COLORREF c)
{
    RECT r = { x, y, x + w, y + h };
    HBRUSH b = CreateSolidBrush(c);
    FillRect(dc, &r, b);
    DeleteObject(b);
}

static void caja(HDC dc, int x, int y, int w, int h, COLORREF fondo, COLORREF borde, int radio)
{
    HBRUSH b = CreateSolidBrush(fondo);
    HPEN p = CreatePen(PS_SOLID, 1, borde);
    HGDIOBJ ob = SelectObject(dc, b), op = SelectObject(dc, p);
    RoundRect(dc, x, y, x + w, y + h, radio, radio);
    SelectObject(dc, ob); SelectObject(dc, op);
    DeleteObject(b); DeleteObject(p);
}

static void tarjeta(HDC dc, int x, int y, int w, int h) { caja(dc, x, y, w, h, C_CARD, C_BORDE, 14); }

static void linea(HDC dc, int x1, int y1, int x2, int y2, COLORREF c, int ancho, int estilo)
{
    LOGBRUSH lb = { BS_SOLID, c, 0 };
    HPEN p = ExtCreatePen(PS_GEOMETRIC | estilo | PS_ENDCAP_FLAT, ancho, &lb, 0, NULL);
    HGDIOBJ op = SelectObject(dc, p);
    MoveToEx(dc, x1, y1, NULL);
    LineTo(dc, x2, y2);
    SelectObject(dc, op);
    DeleteObject(p);
}

static void circulo(HDC dc, int cx, int cy, int r, COLORREF fondo, COLORREF borde, int ancho)
{
    HBRUSH b = CreateSolidBrush(fondo);
    HPEN p = CreatePen(PS_SOLID, ancho, borde);
    HGDIOBJ ob = SelectObject(dc, b), op = SelectObject(dc, p);
    Ellipse(dc, cx - r, cy - r, cx + r, cy + r);
    SelectObject(dc, ob); SelectObject(dc, op);
    DeleteObject(b); DeleteObject(p);
}

/* Escribe texto con salto de linea automatico. Devuelve el alto usado. */
static int texto(HDC dc, const wchar_t *t, int x, int y, int w, HFONT f, COLORREF c, UINT extra)
{
    RECT r = { x, y, x + w, y };
    SelectObject(dc, f);
    SetTextColor(dc, c);
    SetBkMode(dc, TRANSPARENT);
    DrawTextW(dc, t, -1, &r, DT_WORDBREAK | DT_NOPREFIX | DT_CALCRECT | extra);
    r.right = x + w;
    DrawTextW(dc, t, -1, &r, DT_WORDBREAK | DT_NOPREFIX | extra);
    return r.bottom - y;
}

/* Texto en una sola linea */
static void texto1(HDC dc, const wchar_t *t, int x, int y, HFONT f, COLORREF c)
{
    SelectObject(dc, f);
    SetTextColor(dc, c);
    SetBkMode(dc, TRANSPARENT);
    TextOutW(dc, x, y, t, (int)wcslen(t));
}

static int ancho_texto(HDC dc, const wchar_t *t, HFONT f)
{
    SIZE s;
    SelectObject(dc, f);
    GetTextExtentPoint32W(dc, t, (int)wcslen(t), &s);
    return s.cx;
}

static void titulo_seccion(HDC dc, const wchar_t *etiqueta, const wchar_t *t)
{
    int w = ancho_texto(dc, etiqueta, fChicoB) + 20;
    caja(dc, X0, 18, w, 26, C_PETRO_SU, C_BORDE, 8);
    texto1(dc, etiqueta, X0 + 10, 22, fChicoB, C_PETROLEO);
    texto1(dc, t, X0, 52, fH1, C_PETROLEO);
}

/* Recuadro de explicacion con color segun la clase: 1 ok, 2 mal, 3 aviso, 4 info */
static int recuadro(HDC dc, int x, int y, int w, int clase, const wchar_t *tit, const wchar_t *txt)
{
    COLORREF fondo = C_PETRO_SU, borde = C_PETROLEO, h;
    int alto, ht;
    if (clase == 1) { fondo = C_VERDE_SU; borde = C_VERDE; }
    if (clase == 2) { fondo = C_ROJO_SU; borde = C_ROJO; }
    if (clase == 3) { fondo = C_MOST_SU; borde = C_MOSTAZA; }
    h = borde;
    /* medir */
    {
        RECT r = { 0, 0, w - 30, 0 };
        SelectObject(dc, fTextoB);
        DrawTextW(dc, tit, -1, &r, DT_WORDBREAK | DT_CALCRECT);
        ht = r.bottom;
        r.right = w - 30; r.bottom = 0;
        SelectObject(dc, fChico);
        DrawTextW(dc, txt, -1, &r, DT_WORDBREAK | DT_CALCRECT);
        alto = ht + r.bottom + 22;
    }
    caja(dc, x, y, w, alto, fondo, borde, 10);
    rect(dc, x, y + 4, 5, alto - 8, h);
    texto(dc, tit, x + 16, y + 8, w - 30, fTextoB, h, 0);
    texto(dc, txt, x + 16, y + 10 + ht, w - 30, fChico, C_TEXTO, 0);
    return alto;
}

/* Barra horizontal de fondo claro con una parte llena */
static void barra(HDC dc, int x, int y, int w, int h, double frac, COLORREF c)
{
    if (frac < 0) frac = 0;
    if (frac > 1) frac = 1;
    caja(dc, x, y, w, h, C_INSET, C_BORDE, 6);
    if (frac > 0) {
        HBRUSH b = CreateSolidBrush(c);
        HPEN p = CreatePen(PS_SOLID, 1, c);
        HGDIOBJ ob = SelectObject(dc, b), op = SelectObject(dc, p);
        RoundRect(dc, x + 1, y + 1, x + 1 + (int)((w - 2) * frac), y + h - 1, 6, 6);
        SelectObject(dc, ob); SelectObject(dc, op);
        DeleteObject(b); DeleteObject(p);
    }
}

/* ================================================================== */
/* Controles                                                           */
/* ================================================================== */
static HWND control(int id)
{
    int i;
    for (i = 0; i < n_ctrl; i++) if (ctrl[i].id == id) return ctrl[i].h;
    return NULL;
}

static HWND boton(int id, const wchar_t *t, int x, int y, int w, int h)
{
    HWND b = CreateWindowW(L"BUTTON", t, WS_CHILD | BS_OWNERDRAW, S(x), S(y), S(w), S(h),
                           hMain, (HMENU)(INT_PTR)id, hInst, NULL);
    ctrl[n_ctrl].id = id; ctrl[n_ctrl].h = b; n_ctrl++;
    return b;
}

static HWND deslizador(int id, int x, int y, int w, int min, int max, int pos)
{
    HWND t = CreateWindowW(TRACKBAR_CLASSW, L"", WS_CHILD | TBS_HORZ | TBS_NOTICKS,
                           S(x), S(y), S(w), S(30), hMain, (HMENU)(INT_PTR)id, hInst, NULL);
    SendMessageW(t, TBM_SETRANGE, TRUE, MAKELPARAM(min, max));
    SendMessageW(t, TBM_SETPOS, TRUE, pos);
    ctrl[n_ctrl].id = id; ctrl[n_ctrl].h = t; n_ctrl++;
    return t;
}

static int pos_de(int id) { return (int)SendMessageW(control(id), TBM_GETPOS, 0, 0); }
static void poner_pos(int id, int pos) { SendMessageW(control(id), TBM_SETPOS, TRUE, pos); }

static void crear_controles(void)
{
    int i;
    HWND e;
    static const wchar_t *subs[4] = { L"Teoría", L"Resolvelo vos", L"Laboratorio", L"¿Cuánto es? y comparaciones" };
    static const wchar_t *p1[4] = { L"El doble (×2)", L"El cuádruple (×4)", L"Ocho veces (×8)", L"Igual" };
    static const wchar_t *p2[3] = { L"La mitad (×½)", L"El doble (×2)", L"El cuádruple (×4)" };

    for (i = 0; i < N_SECCIONES; i++)
        boton(ID_NAV + i, NOMBRE_SECCION[i], 16, 150 + i * 52, NAV_W - 32, 44);

    /* Simulador: datos de entrada */
    deslizador(ID_TB_V, X0 + 24, 150, 520, 0, 150, 90);      /* 10000 + 10*pos */
    deslizador(ID_TB_M, X0 + 24, 222, 520, 0, 400, 160);     /* 10000 + 100*pos */
    deslizador(ID_TB_H, X0 + 24, 294, 520, 100, 500, 192);   /* km */
    deslizador(ID_TB_D, X0 + 24, 366, 520, 0, 50, 34);       /* 350000 + 1000*pos km */
    deslizador(ID_TB_ISP, X0 + 24, 438, 520, 200, 500, 316); /* s */

    /* Inciso a */
    boton(ID_A_PLAY, L"▶ Iniciar", X0, 150, 130, 36);
    boton(ID_A_RESET, L"↺ Reiniciar", X0 + 142, 150, 130, 36);
    boton(ID_A_ESCALA, L"Escala didáctica", X0 + 284, 150, 220, 36);

    /* Inciso b */
    for (i = 0; i < 4; i++)
        boton(ID_B_SUB + i, subs[i], X0 + i * 200 + (i == 3 ? 0 : 0), 150, i == 3 ? 340 : 188, 36);
    e = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_CHILD | ES_AUTOHSCROLL,
                        S(X0 + 20), S(282), S(170), S(32), hMain, (HMENU)(INT_PTR)ID_B_EDIT, hInst, NULL);
    ctrl[n_ctrl].id = ID_B_EDIT; ctrl[n_ctrl].h = e; n_ctrl++;
    boton(ID_B_COMPROBAR, L"Comprobar", X0 + 240, 280, 140, 36);
    boton(ID_B_PASOS, L"Ver la resolución", X0 + 392, 280, 200, 36);
    for (i = 0; i < 4; i++) boton(ID_B_P1 + i, p1[i], X0 + 20 + i * 228, 232, 216, 36);
    for (i = 0; i < 3; i++) boton(ID_B_P2 + i, p2[i], X0 + 20 + i * 228, 362, 216, 36);
    deslizador(ID_B_TBFM, X0 + 20, 538, 380, 5, 30, 10);
    deslizador(ID_B_TBFV, X0 + 20, 606, 380, 5, 30, 10);
    boton(ID_B_M2, L"Masa ×2", X0 + 20, 646, 120, 34);
    boton(ID_B_V2, L"Velocidad ×2", X0 + 150, 646, 140, 34);
    boton(ID_B_LABRESET, L"↺ Orion", X0 + 300, 646, 100, 34);
    for (i = 0; i < 4; i++) {
        boton(ID_B_MAS + i, L"Más", X0 + 650, 412 + i * 82, 100, 32);
        boton(ID_B_MENOS + i, L"Menos", X0 + 760, 412 + i * 82, 100, 32);
    }

    /* Inciso c */
    boton(ID_C_PLAY, L"▶ Animar bolita", X0, 150, 170, 36);
    boton(ID_C_RESET, L"↺ Reiniciar", X0 + 182, 150, 130, 36);

    /* Inciso d */
    for (i = 0; i < 4; i++) boton(ID_D_PRED + i, L"", X0 + 470, 300 + i * 46, 470, 40);
    deslizador(ID_D_TBIDA, X0 + 470, 330, 470, 0, 400, 0);
    deslizador(ID_D_TBVUELTA, X0 + 470, 400, 470, 0, 400, 0);
    boton(ID_D_FIRE, L"🔥 Encender motor", X0 + 470, 450, 200, 40);
    boton(ID_D_NEXT, L"Siguiente nivel →", X0 + 690, 450, 200, 40);
    boton(ID_D_RESTART, L"↺ Jugar de nuevo", X0, 720, 200, 40);

    /* Desarrollo */
    boton(ID_DES_GUARDAR, L"⬇ Guardar informe .txt", X0 + CW - 260, 16, 260, 38);

    for (i = 0; i < n_ctrl; i++) SendMessageW(ctrl[i].h, WM_SETFONT, (WPARAM)fBoton, TRUE);
}

/* Muestra solo los controles de la seccion actual */
static void actualizar_controles(void)
{
    int i, id, vis;
    for (i = 0; i < n_ctrl; i++) {
        id = ctrl[i].id;
        vis = 0;
        if (id >= ID_NAV && id < ID_NAV + N_SECCIONES) vis = 1;
        else if (id >= ID_TB_V && id <= ID_TB_ISP) vis = seccion == S_SIMULADOR;
        else if (id >= ID_A_PLAY && id <= ID_A_ESCALA) vis = seccion == S_A;
        else if (id >= ID_B_SUB && id < ID_B_SUB + 4) vis = seccion == S_B;
        else if (id == ID_B_EDIT || id == ID_B_COMPROBAR || id == ID_B_PASOS) vis = seccion == S_B && B.sub == 1;
        else if (id >= ID_B_P1 && id < ID_B_P1 + 4) vis = seccion == S_B && B.sub == 2;
        else if (id >= ID_B_P2 && id < ID_B_P2 + 3) vis = seccion == S_B && B.sub == 2 && B.p1 >= 0;
        else if (id >= ID_B_TBFM && id <= ID_B_LABRESET) vis = seccion == S_B && B.sub == 2 && B.p1 >= 0;
        else if (id >= ID_B_MAS && id < ID_B_MENOS + 4) vis = seccion == S_B && B.sub == 3;
        else if (id == ID_C_PLAY || id == ID_C_RESET) vis = seccion == S_C;
        else if (id >= ID_D_PRED && id < ID_D_PRED + 4) vis = seccion == S_D && Dj.nivel == 2 && Dj.pred < 0;
        else if (id == ID_D_TBIDA) vis = seccion == S_D && (Dj.nivel == 1 || Dj.nivel == 3);
        else if (id == ID_D_TBVUELTA) vis = seccion == S_D && ((Dj.nivel == 2 && Dj.pred >= 0) || Dj.nivel == 3);
        else if (id == ID_D_FIRE) vis = seccion == S_D && Dj.nivel < 4 && !(Dj.nivel == 2 && Dj.pred < 0);
        else if (id == ID_D_NEXT) vis = seccion == S_D && Dj.nivel < 4 && Dj.max > Dj.nivel;
        else if (id == ID_D_RESTART) vis = seccion == S_D && Dj.nivel == 4;
        else if (id == ID_DES_GUARDAR) vis = seccion == S_DESARROLLO;
        ShowWindow(ctrl[i].h, vis ? SW_SHOW : SW_HIDE);
    }
    /* Botones que se desactivan despues de responder */
    for (i = 0; i < 4; i++) EnableWindow(control(ID_B_P1 + i), B.p1 < 0);
    for (i = 0; i < 3; i++) EnableWindow(control(ID_B_P2 + i), B.p2 < 0);
    for (i = 0; i < 4; i++) {
        EnableWindow(control(ID_B_MAS + i), B.cmp[i] < 0);
        EnableWindow(control(ID_B_MENOS + i), B.cmp[i] < 0);
    }
    SetWindowTextW(control(ID_A_PLAY), A.playing ? L"⏸ Pausar" : (A.t > 0 ? L"▶ Continuar" : L"▶ Iniciar"));
    SetWindowTextW(control(ID_C_PLAY), Cc.playing ? L"⏸ Pausar" : L"▶ Animar bolita");
    SetWindowTextW(control(ID_B_PASOS), B.pasos ? L"Ocultar la resolución" : L"Ver la resolución");
    SetWindowTextW(control(ID_D_NEXT), Dj.nivel == 3 ? L"Ver el resumen →" : L"Siguiente nivel →");
    for (i = 0; i < n_ctrl; i++) InvalidateRect(ctrl[i].h, NULL, TRUE);
}

/* ================================================================== */
/* Datos de entrada                                                    */
/* ================================================================== */
static void leer_deslizadores(void)
{
    d.v = 10000.0 + 10.0 * pos_de(ID_TB_V);
    d.m = 10000.0 + 100.0 * pos_de(ID_TB_M);
    d.h = 1000.0 * pos_de(ID_TB_H);
    d.D = 1000.0 * (350000.0 + 1000.0 * pos_de(ID_TB_D));
    d.isp = pos_de(ID_TB_ISP);
}

static void reiniciar_a(void)
{
    A.playing = 0; A.t = 0; A.r_mru = A.r_g = r0_de(); A.v_g = d.v;
}

static void reiniciar_c(void)
{
    Cc.playing = 0; Cc.fin = 0; Cc.r = r0_de(); Cc.v = d.v;
}

static void reiniciar_d(void)
{
    memset(&Dj, 0, sizeof Dj);
    Dj.nivel = 1; Dj.max = 1; Dj.pred = -1;
    Dj.ida3 = -1;
}

static void cambio_de_datos(void)
{
    reiniciar_a();
    reiniciar_c();
    B.fb_clase = 0;
    { int i; for (i = 0; i < 4; i++) B.cmp[i] = -1; }
    Dj.fired = 0; Dj.fb_clase = 0;
}

/* ================================================================== */
/* Seccion: portada                                                    */
/* ================================================================== */
static void pintar_portada(HDC dc)
{
    int y, i, w;
    static const wchar_t *items[4] = {
        L"a.  De acuerdo con la 1.ª Ley de Newton (Ley de Inercia), explique el comportamiento del estado de movimiento de la nave Orion una vez apagados los propulsores y describa cómo la fuerza gravitatoria terrestre actúa desacelerándose progresivamente.",
        L"b.  Calcule la energía cinética inicial kᵢ que posee Orion al iniciar su viaje translunar a v = 10.900,0 m/s.",
        L"c.  Mediante el principio de conservación de la energía mecánica (Em = K + U), determine el trabajo adicional mínimo Wext por unidad de masa requerido para desplazar la nave desde la órbita baja (h = 192.000,0 m) hasta el punto de equilibrio gravitatorio Tierra-Luna.",
        L"d.  Justifique desde la perspectiva energética por qué se requiere una masa significativamente mayor de combustible para viajar de la Tierra a la Luna que para el viaje de regreso Luna-Tierra."
    };

    tarjeta(dc, X0, 14, CW, 790);
    rect(dc, X0 + 1, 14, CW - 2, 6, C_PETROLEO);
    texto(dc, L"TRABAJO PRÁCTICO", X0, 34, CW, fChicoB, C_TERRA, DT_CENTER);
    texto(dc, L"¿Llega Orion a la Luna?", X0, 54, CW, fTitulo, C_PETROLEO, DT_CENTER);
    texto(dc, L"Inyección translunar (TLI) de la misión Artemis: un simulador para entender, paso a paso, qué hace falta para ir de la Tierra a la Luna.",
          X0 + 140, 112, CW - 280, fTexto, C_GRIS, DT_CENTER);

    texto1(dc, L"CONSIGNA", X0 + 28, 166, fChicoB, C_TERRA);
    linea(dc, X0 + 28, 188, X0 + CW - 28, 188, C_BORDE, 2, PS_SOLID);
    caja(dc, X0 + 28, 198, CW - 56, 486, C_INSET, C_INSET, 10);
    rect(dc, X0 + 28, 198, 5, 486, C_PETROLEO);
    y = 208;
    y += texto(dc, L"Situación - Problema 3: Inyección Translunar — TLI e Inercia en Trayectoria Libre (1.ª Ley de Newton y Energía)",
               X0 + 48, y, CW - 96, fTextoB, C_PETROLEO, DT_CENTER) + 8;
    y += texto(dc, L"      Estando en órbita baja (LEO), la etapa superior ICPS ejecuta la maniobra de Inyección Translunar (TLI), impulsando a la nave Orion hasta una velocidad de escape/inyección v_TLI = 10,9 km/s (10.900,0 m/s). Inmediatamente después del encendido, la etapa ICPS se desacopla y los motores principales se apagan por completo. La nave Orion (m = 26.000,0 kg) entra en una trayectoria de retorno libre (Free Return Trajectory) hacia la Luna, ubicada a una distancia media Tierra-Luna de D = 384.000,0 km (384.000.000,0 m).",
               X0 + 48, y, CW - 96, fChico, C_TEXTO, 0) + 8;
    y += texto(dc, L"      Ejemplos de preguntas de análisis y cálculo analítico que el programa debería responder, a partir de distintos valores de entrada ingresados por el usuario",
               X0 + 48, y, CW - 96, fChico, C_GRIS, 0) + 8;
    for (i = 0; i < 4; i++) y += texto(dc, items[i], X0 + 60, y, CW - 120, fChico, C_TEXTO, 0) + 6;

    texto1(dc, L"INTEGRANTES", X0 + 28, 700, fChicoB, C_TERRA);
    linea(dc, X0 + 28, 722, X0 + CW - 28, 722, C_BORDE, 2, PS_SOLID);
    w = (CW - 56 - 4 * 12) / 5;
    for (i = 0; i < 5; i++) {
        int x = X0 + 28 + i * (w + 12);
        caja(dc, x, 734, w, 44, C_INSET, C_BORDE, 8);
        rect(dc, x, 736, 4, 40, C_PETROLEO);
        texto(dc, INTEGRANTES[i], x + 8, 746, w - 12, fTextoB, C_TEXTO, DT_CENTER);
    }
}

/* ================================================================== */
/* Seccion: simulador (semaforo, apogeo, auditor)                      */
/* ================================================================== */
static void pintar_simulador(HDC dc)
{
    wchar_t s[512], a[64], b[64];
    double wext = trabajo_minimo(), r0 = r0_de(), vesc = sqrt(2.0 * G * MT / r0);
    double denom = 1.0 / r0 - d.v * d.v / (2.0 * G * MT), rapo = denom > 0 ? 1.0 / denom : -1.0;
    int estado = wext > UMBRAL ? 0 : (wext > -UMBRAL ? 1 : 2), y, i;
    const wchar_t *etiq[5] = { L"Velocidad TLI", L"Masa de Orion", L"Altura de la órbita baja (LEO)", L"Distancia Tierra-Luna", L"Impulso específico del motor (Isp)" };
    COLORREF luces[3] = { C_ROJO, C_MOSTAZA, C_VERDE };

    titulo_seccion(dc, L"SIMULADOR", L"¿Llega Orion a la Luna?");

    tarjeta(dc, X0, 100, 580, 390);
    for (i = 0; i < 5; i++) {
        switch (i) {
        case 0: fmt(d.v, 0, a); swprintf(s, 64, L"%ls m/s", a); break;
        case 1: fmt(d.m, 0, a); swprintf(s, 64, L"%ls kg", a); break;
        case 2: fmt(d.h / 1000.0, 0, a); swprintf(s, 64, L"%ls km", a); break;
        case 3: fmt(d.D / 1000.0, 0, a); swprintf(s, 64, L"%ls km", a); break;
        default: fmt(d.isp, 0, a); swprintf(s, 64, L"%ls s", a);
        }
        texto1(dc, etiq[i], X0 + 30, 124 + i * 72, fTextoB, C_GRIS);
        caja(dc, X0 + 420, 120 + i * 72, 130, 26, C_CARD, C_BORDE, 6);
        texto(dc, s, X0 + 420, 123 + i * 72, 130, fMono, C_PETROLEO, DT_CENTER);
    }

    /* Semaforo */
    tarjeta(dc, X0 + 600, 100, CW - 600, 390);
    caja(dc, X0 + 600 + (CW - 600) / 2 - 50, 120, 100, 250, RGB(233, 224, 204), C_PIEDRA, 20);
    for (i = 0; i < 3; i++) {
        int on = (i == 0 && estado == 0) || (i == 1 && estado == 1) || (i == 2 && estado == 2);
        circulo(dc, X0 + 600 + (CW - 600) / 2, 165 + i * 78, 32, on ? luces[i] : RGB(233, 224, 204), on ? C_TEXTO : RGB(201, 187, 156), 2);
    }
    texto(dc, estado == 0 ? L"NO LLEGA" : (estado == 1 ? L"LÍMITE" : L"LLEGA"), X0 + 600, 384, CW - 600, fH2, luces[estado], DT_CENTER);
    if (rapo > 0) { fmt(rapo / 1000.0, 0, a); swprintf(s, 128, L"Apogeo (solo la Tierra): %ls km", a); }
    else wcscpy(s, L"Apogeo (solo la Tierra): ∞ (escapa)");
    texto(dc, s, X0 + 600, 420, CW - 600, fChico, C_GRIS, DT_CENTER);
    fmt(wext / 1000.0, 2, a);
    swprintf(s, 128, L"W_ext/m = %ls kJ/kg", a);
    texto(dc, s, X0 + 600, 444, CW - 600, fMonoChico, C_GRIS, DT_CENTER);

    /* Auditor */
    tarjeta(dc, X0, 504, CW, 300);
    texto1(dc, L"Auditor de consistencia", X0 + 24, 518, fH2, C_TERRA);
    y = 554;
    fmt(d.v, 1, a); fmt(vesc, 1, b);
    if (d.v < vesc) {
        swprintf(s, 512, L"v_TLI (%ls m/s) es menor que la velocidad de escape local (%ls m/s): la trayectoria es sub-parabólica y depende de la gravedad lunar.", a, b);
        circulo(dc, X0 + 34, y + 9, 6, C_MOSTAZA, C_MOSTAZA, 1);
    } else {
        swprintf(s, 512, L"v_TLI supera la velocidad de escape local (%ls m/s): trayectoria hiperbólica.", b);
        circulo(dc, X0 + 34, y + 9, 6, C_VERDE, C_VERDE, 1);
    }
    y += texto(dc, s, X0 + 50, y, CW - 80, fChico, C_TEXTO, 0) + 10;
    if (rapo > 0 && rapo < d.D) {
        fmt(rapo / 1000.0, 0, a); fmt(d.D / 1000.0, 0, b);
        swprintf(s, 512, L"Apogeo radial considerando solo la Tierra: %ls km, insuficiente para alcanzar la Luna (%ls km). Se requiere la asistencia gravitatoria lunar.", a, b);
        circulo(dc, X0 + 34, y + 9, 6, C_ROJO, C_ROJO, 1);
        y += texto(dc, s, X0 + 50, y, CW - 80, fChico, C_TEXTO, 0) + 10;
    } else if (rapo > 0) {
        fmt(rapo / 1000.0, 0, a);
        swprintf(s, 512, L"El apogeo radial (%ls km) supera la distancia lunar.", a);
        circulo(dc, X0 + 34, y + 9, 6, C_VERDE, C_VERDE, 1);
        y += texto(dc, s, X0 + 50, y, CW - 80, fChico, C_TEXTO, 0) + 10;
    }
    y += 6;
    texto1(dc, L"Cómo usarlo", X0 + 24, y, fTextoB, C_PETROLEO);
    y += 26;
    texto(dc, L"Con 10.900 m/s, si solo actuara la Tierra la nave subiría hasta ~299.744 km y volvería a caer, a unos 84.000 km de la Luna. Pero alcanza con llegar al punto neutral L₁ (x_eq ≈ 345.673 km): desde ahí la Luna atrae más que la Tierra. Mové la velocidad a 10.910 m/s y el semáforo pasa a verde. Si cambiás la masa, el semáforo no cambia: la trayectoria no depende de la masa (Galileo).",
          X0 + 24, y, CW - 48, fChico, C_TEXTO, 0);
}

/* ================================================================== */
/* Seccion: inciso a                                                   */
/* ================================================================== */
static int r_a_x(double r, int x_ini, int x_fin)
{
    double r0 = r0_de(), frac = (r - r0) / (d.D - r0);
    if (frac < 0) frac = 0;
    if (frac > 1) frac = 1;
    if (A.escala) frac = pow(frac, 0.45);
    return x_ini + (int)(frac * (x_fin - x_ini));
}

static void pintar_a(HDC dc)
{
    wchar_t s[256], a[64], b[64];
    int cx = X0, cy = 200, ch = 280, yM, yG, xE = X0 + 70, xL = X0 + CW - 60, x1, x2, i, bw;
    double ag;

    titulo_seccion(dc, L"INCISO A", L"1.ª Ley de Newton: sin gravedad vs. con gravedad");
    texto(dc, L"Al apagarse los motores, la nave conserva su velocidad por inercia (1.ª Ley). Pero la fuerza neta NO es cero: la gravedad terrestre F = −G·M·m/r² la frena, cada vez menos porque r crece.",
          X0, 96, CW, fTexto, C_GRIS, 0);

    tarjeta(dc, cx, cy, CW, ch);
    yM = cy + ch / 2 - 30; yG = cy + ch / 2 + 30;
    /* Tierra y Luna */
    circulo(dc, xE, cy + ch / 2, 34, C_PETROLEO, C_PETRO_OS, 2);
    circulo(dc, xE - 10, cy + ch / 2 - 10, 10, RGB(143, 191, 178), RGB(143, 191, 178), 1);
    texto(dc, L"Tierra", xE - 50, cy + ch / 2 + 40, 100, fTextoB, C_TEXTO, DT_CENTER);
    circulo(dc, xL, cy + ch / 2, 13, RGB(184, 173, 150), C_GRIS, 2);
    texto(dc, L"Luna", xL - 50, cy + ch / 2 + 20, 100, fTextoB, C_TEXTO, DT_CENTER);
    x1 = xE + 44; x2 = xL - 20;
    linea(dc, x1, yM, x2, yM, C_PIEDRA, 1, PS_DOT);
    linea(dc, x1, yG, x2, yG, C_PIEDRA, 1, PS_DOT);
    /* Naves: circulo = sin gravedad, cuadrado = con gravedad */
    i = r_a_x(A.r_mru, x1, x2);
    linea(dc, x1, yM, i, yM, C_PETROLEO, 5, PS_SOLID);
    circulo(dc, i, yM, 10, C_PETROLEO, C_TEXTO, 2);
    i = r_a_x(A.r_g, x1, x2);
    linea(dc, x1, yG, i, yG, C_TERRA, 5, PS_SOLID);
    caja(dc, i - 9, yG - 9, 18, 18, C_TERRA, C_TEXTO, 0);
    /* Tiempo, escala y leyenda */
    fmt(A.t / 3600.0, 1, a);
    swprintf(s, 64, L"t = %ls h", a);
    texto1(dc, s, cx + 16, cy + 12, fMono, C_TEXTO);
    texto(dc, A.escala ? L"Escala didáctica (comprimida)" : L"Escala real 1:1", cx, cy + 14, CW - 16, fChicoB, A.escala ? C_TERRA : C_GRIS, DT_RIGHT);
    circulo(dc, cx + 24, cy + ch - 46, 7, C_PETROLEO, C_TEXTO, 1);
    texto1(dc, L"Sin gravedad (MRU, 1.ª Ley)", cx + 38, cy + ch - 55, fChico, C_TEXTO);
    caja(dc, cx + 17, cy + ch - 28, 14, 14, C_TERRA, C_TEXTO, 0);
    texto1(dc, L"Con gravedad (a = GM/r²)", cx + 38, cy + ch - 30, fChico, C_TEXTO);

    /* Tarjetas de valores */
    bw = (CW - 3 * 12) / 4;
    for (i = 0; i < 4; i++) {
        int x = X0 + i * (bw + 12), y = 494;
        caja(dc, x, y, bw, 92, C_INSET, C_BORDE, 10);
        rect(dc, x + 1, y, bw - 2, 4, i == 1 ? C_TERRA : C_PETROLEO);
        if (i == 0) {
            texto(dc, L"Sin gravedad", x, y + 12, bw, fTextoB, C_PETROLEO, DT_CENTER);
            fmt(d.v, 1, a); swprintf(s, 64, L"%ls m/s", a);
            texto(dc, s, x, y + 38, bw, fMono, C_TEXTO, DT_CENTER);
            fmt(A.r_mru / 1000.0, 0, b); swprintf(s, 64, L"%ls km", b);
            texto(dc, s, x, y + 62, bw, fMonoChico, C_GRIS, DT_CENTER);
        } else if (i == 1) {
            texto(dc, L"Con gravedad", x, y + 12, bw, fTextoB, C_TERRA, DT_CENTER);
            fmt(A.v_g > 0 ? A.v_g : 0, 1, a); swprintf(s, 64, L"%ls m/s", a);
            texto(dc, s, x, y + 38, bw, fMono, C_TEXTO, DT_CENTER);
            fmt(A.r_g / 1000.0, 0, b); swprintf(s, 64, L"%ls km", b);
            texto(dc, s, x, y + 62, bw, fMonoChico, C_GRIS, DT_CENTER);
        } else if (i == 2) {
            texto(dc, L"Δr (diferencia)", x, y + 12, bw, fTextoB, C_GRIS, DT_CENTER);
            fmt((A.r_mru - A.r_g) / 1000.0, 0, a); swprintf(s, 64, L"%ls km", a);
            texto(dc, s, x, y + 44, bw, fMono, C_TEXTO, DT_CENTER);
        } else {
            ag = G * MT / (A.r_g * A.r_g);
            texto(dc, L"a(r) gravitatoria", x, y + 12, bw, fTextoB, C_GRIS, DT_CENTER);
            fmt(ag, 4, a); swprintf(s, 64, L"%ls m/s²", a);
            texto(dc, s, x, y + 44, bw, fMono, C_TEXTO, DT_CENTER);
        }
    }
    recuadro(dc, X0, 602, CW, 4, L"¿Qué muestra?",
             L"El círculo es una nave imaginaria sin gravedad: por inercia sigue siempre a la misma velocidad (MRU). El cuadrado es Orion real: la gravedad terrestre la desacelera todo el tiempo, pero cada vez menos, porque la fuerza depende de 1/r². Como la aceleración cambia con la distancia, el movimiento se calcula con el método de Runge-Kutta de orden 4, en pasos de 60 segundos (20 pasos por cuadro de la animación).");
}

/* ================================================================== */
/* Seccion: inciso b                                                   */
/* ================================================================== */
static void pintar_b(HDC dc)
{
    wchar_t s[700], a[96], b[96], c[96];
    double K = energia_cinetica();
    int y, i;

    titulo_seccion(dc, L"INCISO B", L"Energía cinética: ¿cuánta energía lleva Orion?");
    fmt(d.m, 0, a); fmt(d.v, 0, b);
    swprintf(s, 400, L"Al terminar el encendido, Orion (%ls kg) sale a %ls m/s, unas %d veces más rápido que un avión de línea. ¿Cuánta energía cinética tiene?",
             a, b, (int)(d.v / 250.0 + 0.5));
    texto(dc, s, X0, 96, CW, fTexto, C_GRIS, 0);

    if (B.sub == 0) {
        static const wchar_t *tit[4] = { L"¿Qué es la energía cinética?", L"¿De dónde sale ½·m·v²?", L"¿Por qué la velocidad va al cuadrado?", L"¿Para qué sirve en este problema?" };
        static const wchar_t *cuerpo[4] = {
            L"Es la energía que tiene un cuerpo por estar en movimiento: el trabajo que hubo que hacer para llevarlo del reposo a esa velocidad.\n\nK = ½ · m · v²     (m en kg, v en m/s, K en J)",
            L"Trabajo: W = F · d.  2.ª ley de Newton: F = m · a.  MRUV desde el reposo: v² = 2 · a · d, o sea d = v² / (2a).\n\nJuntando: W = m · a · v² / (2a) = ½ · m · v². Ese trabajo queda guardado como energía cinética.",
            L"Para llegar al doble de velocidad, mientras empujás el cuerpo recorre cada vez más distancia, y el trabajo es fuerza × distancia.\n\nResultado: el doble de velocidad es el CUÁDRUPLE de energía.",
            L"Es el presupuesto de energía: con los motores apagados se conserva K + U, y la nave gasta su K para subir el pozo gravitatorio (inciso c). K es un escalar: no importa hacia dónde vaya.\n\nOjo con las unidades: kg y m/s. Con km/s da un millón de veces menos."
        };
        for (i = 0; i < 4; i++) {
            int x = X0 + (i % 2) * (CW / 2 + 6), yy = 206 + (i / 2) * 270, w = CW / 2 - 6;
            tarjeta(dc, x, yy, w, 256);
            rect(dc, x + 1, yy, w - 2, 4, i % 2 ? C_TERRA : C_PETROLEO);
            texto(dc, tit[i], x + 20, yy + 18, w - 40, fH2, C_PETROLEO, 0);
            texto(dc, cuerpo[i], x + 20, yy + 58, w - 40, fTexto, C_TEXTO, 0);
        }
    } else if (B.sub == 1) {
        tarjeta(dc, X0, 206, CW, 598);
        fmt(d.m, 0, a); fmt(d.v, 0, b);
        swprintf(s, 300, L"Datos: m = %ls kg y v = %ls m/s. Calculá K y escribila en gigajoules (1 GJ = 10⁹ J). Podés escribir \"1544,5\" o \"1.544,5\".", a, b);
        texto(dc, s, X0 + 20, 224, CW - 40, fTexto, C_TEXTO, 0);
        texto1(dc, L"GJ", X0 + 200, 288, fTextoB, C_TEXTO);
        y = 336;
        if (B.fb_clase) y += recuadro(dc, X0 + 20, y, CW - 40, B.fb_clase, B.fb_tit, B.fb_txt) + 14;
        if (B.pasos) {
            double v2 = d.v * d.v;
            caja(dc, X0 + 20, y, CW - 40, 190, C_INSET, C_BORDE, 10);
            rect(dc, X0 + 20, y, 4, 190, C_PETROLEO);
            fmt(d.v, 0, a); fmt_cient(v2, 4, b);
            swprintf(s, 300, L"1) Elevar v al cuadrado:   v² = (%ls m/s)² = %ls m²/s²", a, b);
            texto(dc, s, X0 + 40, y + 16, CW - 80, fMonoChico, C_TEXTO, 0);
            fmt(d.m, 0, a); fmt_cient(d.m * v2, 4, c);
            swprintf(s, 300, L"2) Multiplicar por la masa:   m · v² = %ls kg · %ls = %ls", a, b, c);
            texto(dc, s, X0 + 40, y + 56, CW - 80, fMonoChico, C_TEXTO, 0);
            fmt_cient(K, 4, a);
            swprintf(s, 300, L"3) Multiplicar por ½:   K = ½ · %ls = %ls J", c, a);
            texto(dc, s, X0 + 40, y + 96, CW - 80, fMonoChico, C_TEXTO, 0);
            fmt(K / 1e9, 2, b);
            swprintf(s, 300, L"4) Pasar a GJ:   %ls J ÷ 10⁹ = %ls GJ", a, b);
            texto(dc, s, X0 + 40, y + 136, CW - 80, fMonoChico, C_TERRA, 0);
        }
    } else if (B.sub == 2) {
        tarjeta(dc, X0, 206, CW, 598);
        texto(dc, L"Predicción 1.  Si Orion fuera el doble de rápida (misma masa), su energía cinética sería…", X0 + 20, 214, CW - 40, fTextoB, C_TEXTO, 0);
        y = 276;
        if (B.p1 >= 0) {
            static const wchar_t *e1[4] = {
                L"Sería así si K dependiera de v en forma lineal. Pero la velocidad va al cuadrado: (2v)² = 4·v². K se multiplica por 4.",
                L"(2v)² = 4·v²: el doble de velocidad es el cuádruple de energía.",
                L"Te pasaste: eso pasaría si fuera v³. Con v² queda (2)² = 4.",
                L"La velocidad importa, y mucho: K = ½·m·v². Al duplicar v, K se multiplica por 4." };
            texto(dc, B.p1 == 1 ? L"✓ ¡Bien!  " : L"✗ No exactamente.  ", X0 + 20, y, 170, fTextoB, B.p1 == 1 ? C_VERDE : C_ROJO, 0);
            texto(dc, e1[B.p1], X0 + 190, y, CW - 210, fChico, C_TEXTO, 0);
            texto(dc, L"Predicción 2.  ¿Y si fuera el doble de pesada (misma velocidad)?", X0 + 20, 334, CW - 40, fTextoB, C_TEXTO, 0);
        }
        if (B.p2 >= 0) {
            static const wchar_t *e2[3] = {
                L"Más masa es más energía, no menos: K es proporcional a m.",
                L"La masa tiene exponente 1: duplicarla duplica K. La velocidad, en cambio, cuadruplica.",
                L"Solo la velocidad va al cuadrado. La masa tiene exponente 1: ×2." };
            texto(dc, B.p2 == 1 ? L"✓ ¡Bien!  " : L"✗ No exactamente.  ", X0 + 20, 406, 170, fTextoB, B.p2 == 1 ? C_VERDE : C_ROJO, 0);
            texto(dc, e2[B.p2], X0 + 190, 406, CW - 210, fChico, C_TEXTO, 0);
        }
        if (B.p1 >= 0) {
            double f = B.fm * B.fv * B.fv, K1 = K * f, mx = K > K1 ? K : K1;
            int gx = X0 + 440, gy = 470, gw = CW - 460, gh = 320, px, py, j;
            double vmax = d.v * 3.2, kmax = mx * 1.15 / 1e9;
            linea(dc, X0 + 20, 448, X0 + CW - 20, 448, C_BORDE, 1, PS_SOLID);
            texto1(dc, L"Laboratorio: multiplicá la masa y la velocidad", X0 + 20, 456, fTextoB, C_PETROLEO);
            swprintf(s, 64, L"Masa × %.1f", B.fm); texto1(dc, s, X0 + 24, 516, fChicoB, C_GRIS);
            swprintf(s, 64, L"Velocidad × %.1f", B.fv); texto1(dc, s, X0 + 24, 584, fChicoB, C_GRIS);
            texto1(dc, L"K de Orion", X0 + 20, 694, fChicoB, C_TEXTO);
            barra(dc, X0 + 110, 692, 300, 20, K / mx, C_PIEDRA);
            texto1(dc, L"K nueva", X0 + 20, 722, fChicoB, C_TEXTO);
            barra(dc, X0 + 110, 720, 300, 20, K1 / mx, C_TERRA);
            fmt(f, 2, a); fmt(K1 / 1e9, 1, b);
            swprintf(s, 200, L"K nueva = K · %.1f · %.1f² = K · %ls = %ls GJ", B.fm, B.fv, a, b);
            texto(dc, s, X0 + 20, 752, 410, fMonoChico, C_TEXTO, 0);
            /* grafico K(v) */
            caja(dc, gx, gy, gw, gh, C_INSET, C_BORDE, 10);
            linea(dc, gx + 50, gy + 14, gx + 50, gy + gh - 34, C_PIEDRA, 2, PS_SOLID);
            linea(dc, gx + 50, gy + gh - 34, gx + gw - 12, gy + gh - 34, C_PIEDRA, 2, PS_SOLID);
            texto1(dc, L"K [GJ]", gx + 8, gy + 8, fChico, C_GRIS);
            texto(dc, L"velocidad v [km/s]", gx, gy + gh - 26, gw, fChico, C_GRIS, DT_CENTER);
            for (j = 0; j <= 4; j++) {
                fmt(kmax * j / 4, 0, a);
                texto(dc, a, gx, gy + gh - 34 - (gh - 48) * j / 4 - 8, 46, fChico, C_GRIS, DT_RIGHT);
            }
            {   /* dos curvas: masa original (gris) y masa del laboratorio (petroleo) */
                int pasada;
                for (pasada = 0; pasada < 2; pasada++) {
                    double mm = pasada == 0 ? d.m : d.m * B.fm;
                    int lx = -1, ly = -1;
                    for (j = 0; j <= 80; j++) {
                        double v = vmax * j / 80.0, kk = 0.5 * mm * v * v / 1e9;
                        px = gx + 50 + (int)((gw - 62) * v / vmax);
                        py = gy + gh - 34 - (int)((gh - 48) * kk / kmax);
                        if (py < gy + 14) break;
                        if (lx >= 0) linea(dc, lx, ly, px, py, pasada == 0 ? C_PIEDRA : C_PETROLEO, pasada == 0 ? 2 : 3, pasada == 0 ? PS_DASH : PS_SOLID);
                        lx = px; ly = py;
                    }
                }
            }
            px = gx + 50 + (int)((gw - 62) * d.v / vmax);
            py = gy + gh - 34 - (int)((gh - 48) * (K / 1e9) / kmax);
            circulo(dc, px, py, 7, C_PIEDRA, C_TEXTO, 2);
            texto1(dc, L"Orion real", px + 10, py - 20, fChicoB, C_TEXTO);
            px = gx + 50 + (int)((gw - 62) * d.v * B.fv / vmax);
            py = gy + gh - 34 - (int)((gh - 48) * (K1 / 1e9) / kmax);
            caja(dc, px - 7, py - 7, 14, 14, C_TERRA, C_TEXTO, 0);
            if (B.fm != 1.0 || B.fv != 1.0) texto(dc, L"Laboratorio", px - 110, py + 10, 100, fChicoB, C_TERRA, DT_RIGHT);
        }
    } else {
        static const wchar_t *nombre[6] = { L"Joules (J)", L"Gigajoules (GJ)", L"Megajoules (MJ)", L"Kilovatios-hora", L"Toneladas de TNT", L"Hogares durante un año" };
        static const wchar_t *como[6] = { L"1 J = 1 kg·m²/s²", L"K ÷ 10⁹", L"K ÷ 10⁶", L"K ÷ 3,6 × 10⁶ (boleta de luz)", L"K ÷ 4,184 × 10⁹", L"≈ 3.000 kWh por hogar por año" };
        static const wchar_t *cmp[4] = {
            L"Un auto de 1.500 kg a 100 km/h", L"Un rayo típico (≈ 1 GJ)",
            L"La Estación Espacial (420.000 kg a 7.660 m/s)", L"La bomba de Hiroshima (≈ 15.000 t de TNT)" };
        double E[4], vA = 100.0 / 3.6;
        int w = (CW - 24) / 3;
        E[0] = 0.5 * 1500.0 * vA * vA; E[1] = 1e9; E[2] = 0.5 * 420000.0 * 7660.0 * 7660.0; E[3] = 15000.0 * J_TNT;
        for (i = 0; i < 6; i++) {
            int x = X0 + (i % 3) * (w + 12), yy = 202 + (i / 3) * 92;
            caja(dc, x, yy, w, 82, C_CARD, C_BORDE, 10);
            switch (i) {
            case 0: fmt_cient(K, 3, a); break;
            case 1: fmt(K / 1e9, 2, a); break;
            case 2: fmt(K / 1e6, 0, a); break;
            case 3: fmt(K / J_KWH, 0, a); break;
            case 4: fmt(K / J_TNT, 1, a); break;
            default: fmt(K / J_KWH / 3000.0, 0, a);
            }
            texto(dc, a, x, yy + 8, w, fH2, C_PETROLEO, DT_CENTER);
            texto(dc, nombre[i], x, yy + 36, w, fChicoB, C_GRIS, DT_CENTER);
            texto(dc, como[i], x, yy + 56, w, fChico, C_GRIS, DT_CENTER);
        }
        texto1(dc, L"¿Más o menos energía que Orion? Decidí antes de ver la respuesta:", X0, 390, fTextoB, C_TEXTO);
        for (i = 0; i < 4; i++) {
            int yy = 412 + i * 82;
            caja(dc, X0, yy - 6, CW, 76, C_CARD, C_BORDE, 10);
            texto(dc, cmp[i], X0 + 16, yy + 4, 620, fTextoB, C_TEXTO, 0);
            if (B.cmp[i] >= 0) {
                int mas = E[i] > K, ok = B.cmp[i] == mas;
                double fac = mas ? E[i] / K : K / E[i];
                fmt(fac, fac < 10 ? 1 : 0, a);
                if (i == 0) swprintf(b, 96, L"Pesa %d veces menos y va %d veces más lento.", (int)(d.m / 1500.0 + 0.5), (int)(d.v / vA + 0.5));
                else if (i == 1) wcscpy(b, L"Potente pero dura microsegundos.");
                else if (i == 2) swprintf(b, 96, L"¡Trampa! Va más lento, pero pesa %.1f veces más.", 420000.0 / d.m);
                else wcscpy(b, L"Libera muchísima energía de golpe.");
                swprintf(s, 300, L"%ls  Tiene %ls veces %ls energía que Orion. %ls", ok ? L"✓ Correcto." : L"✗ No.", a, mas ? L"más" : L"menos", b);
                texto(dc, s, X0 + 16, yy + 30, 620, fChico, ok ? C_VERDE : C_ROJO, 0);
            }
        }
        recuadro(dc, X0, 744, CW, 4, L"Idea clave",
                 L"K crece con la masa (×2 → ×2) pero con el cuadrado de la velocidad (×2 → ×4).");
    }
}

/* El usuario escribe su resultado de K en GJ y se diagnostica el error */
static int convertir_numero(const wchar_t *t, double *x)
{
    char limpio[64], *fin;
    int i, j = 0, comas = 0, puntos = 0, antes = 0, despues = 0, en_desp = 0;
    for (i = 0; t[i]; i++) {
        if (t[i] == L',') comas++;
        if (t[i] == L'.') { puntos++; en_desp = 1; }
        else if (en_desp) despues++;
        else antes++;
    }
    for (i = 0; t[i] && j < 62; i++) {
        if (t[i] == L' ') continue;
        if (t[i] == L'.' && (comas > 0 || puntos > 1 || (puntos == 1 && despues == 3 && antes <= 3))) continue;
        limpio[j++] = t[i] == L',' ? '.' : (char)t[i];
    }
    limpio[j] = 0;
    *x = strtod(limpio, &fin);
    return fin != limpio && *fin == 0;
}

static void comprobar_b(void)
{
    wchar_t t[64], a[96];
    double ans, K = energia_cinetica(), Gj = K / 1e9;
    GetWindowTextW(control(ID_B_EDIT), t, 64);
#define CERCA(x) (fabs(ans - (x)) <= fabs(x) * 0.01)
    B.fb_clase = 2;
    if (!convertir_numero(t, &ans)) {
        B.fb_clase = 4; wcscpy(B.fb_tit, L"Escribí un número");
        wcscpy(B.fb_txt, L"Por ejemplo 1544,5 o 1.5e3.");
    } else if (CERCA(Gj)) {
        B.fb_clase = 1; wcscpy(B.fb_tit, L"✓ ¡Correcto!");
        fmt(Gj, 2, a);
        swprintf(B.fb_txt, 512, L"K = %ls GJ. Es un número enorme porque la velocidad va al cuadrado.", a);
    } else if (CERCA(2 * Gj)) {
        wcscpy(B.fb_tit, L"✗ Te dio el doble");
        wcscpy(B.fb_txt, L"¿Te olvidaste del ½? K = ½ · m · v². Ese ½ sale de la cinemática: d = v²/(2a).");
    } else if (CERCA(0.5 * d.m * d.v / 1e9) || CERCA(d.m * d.v / 1e9)) {
        wcscpy(B.fb_tit, L"✗ Falta elevar al cuadrado");
        wcscpy(B.fb_txt, L"Multiplicaste por v, pero la fórmula pide v². Calculá primero (10.900)².");
    } else if (CERCA(Gj / 1e6) || CERCA(2 * Gj / 1e6)) {
        wcscpy(B.fb_tit, L"✗ Te dio un millón de veces menos");
        wcscpy(B.fb_txt, L"Seguramente usaste la velocidad en km/s. En el SI va en m/s: (10,9)² y (10.900)² difieren en 10⁶.");
    } else if (CERCA(K)) {
        wcscpy(B.fb_tit, L"✗ Ese es el resultado en joules");
        wcscpy(B.fb_txt, L"Está bien calculado, pero pedimos gigajoules: dividí por 10⁹.");
    } else if (CERCA(Gj * 1e3) || CERCA(Gj / 1e3)) {
        wcscpy(B.fb_tit, L"✗ Te corriste un factor 1.000");
        wcscpy(B.fb_txt, L"Revisá el prefijo: mega (M) = 10⁶ y giga (G) = 10⁹.");
    } else {
        wcscpy(B.fb_tit, L"✗ No da");
        fmt(ans / Gj, 3, a);
        swprintf(B.fb_txt, 512, L"Tu resultado es %ls veces el correcto. Hacelo en orden: primero v², después × m, después × ½ y por último ÷ 10⁹.", a);
    }
#undef CERCA
}

/* ================================================================== */
/* Seccion: inciso c                                                   */
/* ================================================================== */
static void pintar_c(HDC dc)
{
    wchar_t s[300], a[96];
    double r0 = r0_de(), rMax = d.D - RL, xeq = x_equilibrio(d.D);
    double u0 = pot_esp(r0, d.D), ueq = pot_esp(xeq, d.D), eps = 0.5 * d.v * d.v + u0;
    double wext = ueq - eps, vmin = sqrt(2.0 * (ueq - u0));
    double uMin = 1e30, uMax = -1e30, u, cr, cv, k, e;
    int gx = X0, gy = 200, gw = CW, gh = 330, pl = 76, pr = 24, pt = 20, pb = 40, i, lx = -1, ly = -1, x, y, bw;

    titulo_seccion(dc, L"INCISO C", L"Pozo de potencial y conservación de la energía");
    texto(dc, L"U(r) = −G·M_T/r − G·M_L/(D − r). Con los motores apagados se conserva E = K + U: la bolita (Orion) sube por el pozo perdiendo velocidad.",
          X0, 96, CW, fTexto, C_GRIS, 0);

    for (i = 0; i <= 200; i++) {
        u = pot_esp(r0 + (rMax - r0) * i / 200.0, d.D) / 1e6;
        if (u < uMin) uMin = u;
        if (u > uMax) uMax = u;
    }
    uMax *= 0.85;
#define GXr(r) (gx + pl + (int)((gw - pl - pr) * ((r) - r0) / (rMax - r0)))
#define GYu(u) (gy + pt + (int)((gh - pt - pb) * (uMax - (u)) / (uMax - uMin)))
    caja(dc, gx, gy, gw, gh, C_INSET, C_BORDE, 10);
    for (i = 0; i <= 4; i++) {
        double uu = uMin + (uMax - uMin) * i / 4;
        y = GYu(uu);
        linea(dc, gx + pl, y, gx + gw - pr, y, RGB(226, 216, 196), 1, PS_SOLID);
        fmt(uu, 1, a);
        texto(dc, a, gx, y - 9, pl - 8, fMonoChico, C_GRIS, DT_RIGHT);
    }
    texto1(dc, L"U [MJ/kg]", gx + 8, gy + 4, fChicoB, C_GRIS);
    for (i = 0; i <= 300; i++) {
        double r = r0 + (rMax - r0) * i / 300.0;
        x = GXr(r); y = GYu(pot_esp(r, d.D) / 1e6);
        if (y < gy + pt) y = gy + pt;
        if (lx >= 0) linea(dc, lx, ly, x, y, C_PETROLEO, 3, PS_SOLID);
        lx = x; ly = y;
    }
    linea(dc, GXr(r0), gy + pt, GXr(r0), gy + gh - pb, C_PETROLEO, 2, PS_DOT);
    texto1(dc, L"LEO", GXr(r0) + 4, gy + gh - pb + 8, fChicoB, C_PETROLEO);
    linea(dc, GXr(xeq), gy + pt, GXr(xeq), gy + gh - pb, C_TERRA, 2, PS_DASH);
    texto(dc, L"L₁ (equilibrio)", GXr(xeq) - 80, gy + gh - pb + 8, 160, fChicoB, C_TERRA, DT_CENTER);
    linea(dc, GXr(rMax), gy + pt, GXr(rMax), gy + gh - pb, C_TEXTO, 2, PS_DASHDOT);
    texto(dc, L"Luna", GXr(rMax) - 60, gy + gh - pb + 8, 56, fChicoB, C_TEXTO, DT_RIGHT);
    if (eps / 1e6 >= uMin && eps / 1e6 <= uMax) {
        y = GYu(eps / 1e6);
        linea(dc, gx + pl, y, gx + gw - pr, y, C_VERDE, 3, PS_DASH);
        fmt(eps / 1e6, 2, a);
        swprintf(s, 100, L"E total = %ls MJ/kg", a);
        caja(dc, gx + pl + 10, y + (y < gy + 60 ? 6 : -26), ancho_texto(dc, s, fChicoB) + 12, 20, C_CARD, C_CARD, 4);
        texto1(dc, s, gx + pl + 16, y + (y < gy + 60 ? 8 : -24), fChicoB, C_VERDE);
    }
    cr = Cc.r < r0 ? r0 : (Cc.r > rMax ? rMax : Cc.r);
    x = GXr(cr); y = GYu(pot_esp(cr, d.D) / 1e6);
    if (y < gy + pt) y = gy + pt;
    circulo(dc, x, y, 10, C_TERRA, C_TEXTO, 2);
    texto1(dc, L"Orion", x + 14, y - 22, fChicoB, C_TEXTO);
#undef GXr
#undef GYu

    /* Barras de energia de la bolita */
    cv = Cc.v < 0 ? 0 : Cc.v;
    k = 0.5 * cv * cv / 1e6; u = pot_esp(cr, d.D) / 1e6; e = k + u;
    texto1(dc, L"Energías de la bolita (MJ/kg):", X0, 546, fTextoB, C_TEXTO);
    texto1(dc, L"K (cinética)", X0, 576, fChicoB, C_VERDE);
    barra(dc, X0 + 120, 574, 300, 20, k / 65.0, C_VERDE);
    fmt(k, 1, a); texto1(dc, a, X0 + 430, 576, fMonoChico, C_VERDE);
    texto1(dc, L"|U| (potencial)", X0, 604, fChicoB, C_ROJO);
    barra(dc, X0 + 120, 602, 300, 20, fabs(u) / 65.0, C_ROJO);
    fmt(fabs(u), 1, a); texto1(dc, a, X0 + 430, 604, fMonoChico, C_ROJO);
    texto1(dc, L"E total", X0, 632, fChicoB, C_PETROLEO);
    barra(dc, X0 + 120, 630, 300, 20, fabs(e) / 65.0, C_PETROLEO);
    fmt(e, 2, a); texto1(dc, a, X0 + 430, 632, fMonoChico, C_PETROLEO);
    if (Cc.fin == 1) texto1(dc, L"La bolita se frenó (v = 0) y vuelve a caer.", X0, 660, fChicoB, C_ROJO);
    if (Cc.fin == 2) texto1(dc, L"¡Llegó a la Luna!", X0, 660, fChicoB, C_VERDE);

    bw = (CW - 500 - 12) / 2;
    for (i = 0; i < 4; i++) {
        x = X0 + 500 + (i % 2) * (bw + 12); y = 546 + (i / 2) * 64;
        caja(dc, x, y, bw, 56, C_INSET, C_BORDE, 10);
        switch (i) {
        case 0: texto(dc, L"Punto neutral x_eq", x, y + 6, bw, fChicoB, C_GRIS, DT_CENTER);
                fmt(xeq / 1000.0, 1, a); swprintf(s, 100, L"%ls km", a); break;
        case 1: texto(dc, L"W_ext/m", x, y + 6, bw, fChicoB, C_GRIS, DT_CENTER);
                fmt(wext / 1000.0, 2, a); swprintf(s, 100, L"%ls kJ/kg", a); break;
        case 2: texto(dc, L"v mínima", x, y + 6, bw, fChicoB, C_GRIS, DT_CENTER);
                fmt(vmin, 1, a); swprintf(s, 100, L"%ls m/s", a); break;
        default: texto(dc, L"Estado", x, y + 6, bw, fChicoB, C_GRIS, DT_CENTER);
                wcscpy(s, wext <= 0 ? L"Energía suficiente ✓" : L"Déficit energético ✗");
        }
        texto(dc, s, x, y + 28, bw, fMonoChico, i == 3 ? (wext <= 0 ? C_VERDE : C_ROJO) : C_TEXTO, DT_CENTER);
    }
    fmt(eps, 0, a);
    {
        wchar_t b2[96], c2[96];
        fmt(ueq, 0, b2); fmt(wext, 0, c2);
        swprintf(s, 300, L"ε_i = ½v² + U(r₀) = %ls J/kg.  ε_f = U(x_eq) = %ls J/kg.  W_ext/m = ε_f − ε_i = %ls J/kg. %ls",
                 a, b2, c2, wext > 0 ? L"Es positivo: a la nave le falta energía." : L"Es negativo: le sobra energía.");
    }
    recuadro(dc, X0, 690, CW, 4, L"Trabajo mínimo por unidad de masa", s);
}

/* ================================================================== */
/* Seccion: inciso d (juego)                                           */
/* ================================================================== */
typedef struct { double need, fuel, mf, dv, fuelNeed; int activo, estado; } Encendido;

static void encendidos(Encendido *ida, Encendido *vue)
{
    Propulsion p = propulsion();
    memset(ida, 0, sizeof *ida); memset(vue, 0, sizeof *vue);
    ida->need = p.dvI; vue->need = p.dvV;
    if (Dj.nivel == 1) { ida->activo = 1; ida->fuel = Dj.ida1; ida->mf = d.m; }
    if (Dj.nivel == 2) { vue->activo = 1; vue->fuel = Dj.vuelta2; vue->mf = d.m; }
    if (Dj.nivel == 3) {
        ida->activo = vue->activo = 1;
        vue->fuel = Dj.vuelta3; vue->mf = d.m;
        ida->fuel = Dj.ida3; ida->mf = d.m + Dj.vuelta3;
    }
    if (ida->activo) {
        ida->dv = dv_logrado(ida->fuel, ida->mf, p.ce);
        ida->fuelNeed = ida->mf * (exp(ida->need / p.ce) - 1.0);
        ida->estado = ida->dv < ida->need * 0.999 ? 0 : (ida->fuel > ida->fuelNeed * 1.10 ? 2 : 1);
    }
    if (vue->activo) {
        vue->dv = dv_logrado(vue->fuel, vue->mf, p.ce);
        vue->fuelNeed = vue->mf * (exp(vue->need / p.ce) - 1.0);
        vue->estado = vue->dv < vue->need * 0.999 ? 0 : (vue->fuel > vue->fuelNeed * 1.10 ? 2 : 1);
    }
}

static void medidor(HDC dc, int x, int y, int w, const wchar_t *nombre, Encendido *e)
{
    wchar_t s[128], a[64], b[64];
    double max = e->need * 1.5;
    COLORREF c = C_BORDE;
    int marca = x + (int)(w * e->need / max);
    fmt(e->need, 0, b);
    if (!e->activo) swprintf(s, 128, L"necesita %ls m/s", b);
    else if (!Dj.fired) swprintf(s, 128, L"Δv ? / %ls m/s", b);
    else {
        fmt(e->dv, 0, a); swprintf(s, 128, L"Δv %ls / %ls m/s", a, b);
        c = e->estado == 1 ? C_VERDE : (e->estado == 0 ? C_ROJO : C_MOSTAZA);
    }
    texto1(dc, nombre, x, y, fChicoB, e->activo ? C_TEXTO : C_PIEDRA);
    texto(dc, s, x, y, w, fMonoChico, e->activo ? C_TEXTO : C_PIEDRA, DT_RIGHT);
    barra(dc, x, y + 22, w, 20, (e->activo && Dj.fired) ? e->dv / max : 0, c);
    rect(dc, marca - 1, y + 20, 3, 24, C_TEXTO);
}

static void pintar_d(HDC dc)
{
    wchar_t s[700], a[96], b[96];
    Propulsion p = propulsion();
    Encendido ida, vue;
    int i, x, y, escala_px = 230;
    static const wchar_t *pasos[4] = { L"Ida", L"Vuelta", L"Misión completa", L"Resumen" };
    double esc, total;

    titulo_seccion(dc, L"INCISO D", L"¿Por qué cuesta más ir a la Luna que volver?");
    fmt(d.m, 0, a); fmt(p.ce, 0, b);
    swprintf(s, 700, L"El caso: Orion pesa %ls kg sin combustible y enciende el motor dos veces: en LEO para IR a la Luna y en órbita lunar para VOLVER. Vos planificás cuánto combustible cargar: si cargás de menos no llegás, y si cargás de más, ese peso extra también hay que acelerarlo. Motor: c_e = Isp·g₀ = %ls m/s (el Isp se cambia en Simulador).", a, b);
    caja(dc, X0, 94, CW, 76, C_TERRA_SU, C_TERRA_SU, 10);
    rect(dc, X0, 94, 5, 76, C_TERRA);
    texto(dc, s, X0 + 16, 100, CW - 30, fChico, C_TEXTO, 0);

    for (i = 0; i < 4; i++) {
        COLORREF c = (i + 1 == Dj.nivel) ? C_TERRA : (i + 1 < Dj.max ? C_VERDE : C_PIEDRA);
        x = X0 + i * 180;
        caja(dc, x, 180, 168, 32, C_CARD, c, 30);
        circulo(dc, x + 18, 196, 11, c, c, 1);
        swprintf(s, 8, L"%d", i + 1);
        texto(dc, (i + 1 < Dj.max && i + 1 != Dj.nivel) ? L"✓" : s, x + 7, 187, 22, fChicoB, C_BLANCO, DT_CENTER);
        texto1(dc, pasos[i], x + 36, 186, fChicoB, c);
    }

    if (Dj.nivel == 4) {
        static const wchar_t *tt[3] = { L"1. El pozo", L"2. La exponencial", L"3. La carga" };
        int w = (CW - 24) / 3;
        for (i = 0; i < 3; i++) {
            x = X0 + i * (w + 12);
            tarjeta(dc, x, 230, w, 300);
            texto(dc, tt[i], x + 18, 246, w - 36, fChicoB, C_PETROLEO, 0);
            if (i == 0) { fmt(p.dvI / p.dvV, 1, a); wcscat(a, L"×"); }
            else if (i == 1) { fmt(p.fI / p.fV, 1, a); wcscat(a, L"×"); }
            else { fmt(p.k, 2, a); wcscat(a, L" kg"); }
            texto(dc, a, x + 18, 272, w - 36, fTitulo, C_TERRA, 0);
            if (i == 0) {
                wchar_t c1[64], c2[64]; fmt(p.dvI, 0, c1); fmt(p.dvV, 0, c2);
                swprintf(s, 400, L"El Δv de ida (%ls m/s) es %ls el de vuelta (%ls m/s), porque el pozo de la Tierra es %d veces más profundo que el de la Luna. La distancia no importa.", c1, a, c2, (int)(p.pozo + 0.5));
            } else if (i == 1) {
                wchar_t c1[64], c2[64]; fmt(p.fI, 0, c1); fmt(p.fV, 0, c2);
                swprintf(s, 400, L"Pero el combustible de ida (%ls kg) es %ls el de vuelta (%ls kg). Tsiolkovsky: m₀/m_f = e^(Δv/c_e). El combustible crece más rápido que el Δv.", c1, a, c2);
            } else {
                wchar_t c1[64]; fmt(p.fI3 + p.fV, 0, c1);
                swprintf(s, 400, L"Es lo que cuesta en la ida cada kg de combustible de vuelta, porque viaja como carga desde LEO. Misión completa: %ls kg de combustible.", c1);
            }
            texto(dc, s, x + 18, 330, w - 36, fChico, C_TEXTO, 0);
        }
        recuadro(dc, X0, 548, CW, 4, L"Idea clave",
                 L"Ir a la Luna cuesta mucho más que volver no por la distancia, sino porque hay que salir del pozo gravitatorio de la Tierra, que es mucho más profundo. Y como el combustible crece exponencialmente con el Δv, esa diferencia se agranda todavía más. Probá subir el Isp a 450 s en Simulador: la asimetría se achica, pero no desaparece.");
        return;
    }

    encendidos(&ida, &vue);

    /* Columna izquierda: la nave con sus tanques y los medidores */
    tarjeta(dc, X0, 226, 450, 580);
    esc = escala_px / (d.m + p.maxIda + p.maxV);
    {
        double partes[3]; COLORREF col[3] = { C_PIEDRA, C_TERRA, C_PETROLEO };
        const wchar_t *nom[3] = { L"Orion (nave vacía)", L"Combustible de vuelta", L"Combustible de ida" };
        int ytop, h;
        partes[0] = d.m;
        partes[1] = Dj.nivel == 2 ? Dj.vuelta2 : (Dj.nivel == 3 ? Dj.vuelta3 : -1);
        partes[2] = Dj.nivel == 1 ? Dj.ida1 : (Dj.nivel == 3 ? Dj.ida3 : -1);
        total = 0;
        for (i = 0; i < 3; i++) if (partes[i] > 0) total += partes[i];
        ytop = 246 + escala_px + 10 - (int)(total * esc);
        y = ytop;
        for (i = 0; i < 3; i++) {
            if (partes[i] <= 0) continue;
            h = (int)(partes[i] * esc); if (h < 3) h = 3;
            caja(dc, X0 + 24, y, 70, h, col[i], C_TEXTO, i == 0 ? 30 : 4);
            y += h;
        }
        y = 270;
        for (i = 0; i < 3; i++) {
            if (partes[i] < 0) continue;
            rect(dc, X0 + 116, y + 3, 14, 14, col[i]);
            fmt(partes[i], 0, a);
            swprintf(s, 200, L"%ls: %ls kg", nom[i], a);
            texto1(dc, s, X0 + 138, y, fChico, C_TEXTO);
            y += 26;
        }
        fmt(total, 0, a); fmt(total / d.m, 2, b);
        swprintf(s, 200, L"Masa al encender: %ls kg = %ls × la nave vacía", a, b);
        texto(dc, s, X0 + 116, y + 8, 320, fChicoB, C_GRIS, 0);
    }
    medidor(dc, X0 + 24, 506, 400, L"Ida: salir del pozo de la Tierra", &ida);
    medidor(dc, X0 + 24, 566, 400, L"Vuelta: salir del pozo de la Luna", &vue);
    y = 630;
    for (i = 0; i < 2; i++) {
        Encendido *e = i == 0 ? &ida : &vue;
        double R;
        if (!e->activo) continue;
        R = (e->mf + e->fuel) / e->mf;
        fmt(e->mf + e->fuel, 0, a); fmt(e->mf, 0, b);
        swprintf(s, 300, L"%ls: m₀/m_f = %ls / %ls", i == 0 ? L"Ida" : L"Vuelta", a, b);
        texto1(dc, s, X0 + 24, y, fMonoChico, C_TEXTO);
        fmt(R, 3, a); fmt(log(R), 3, b);
        if (Dj.fired) { wchar_t c1[64]; fmt(e->dv, 0, c1); swprintf(s, 300, L"Δv = c_e · ln(%ls) = %ls m/s", a, c1); }
        else swprintf(s, 300, L"Δv = c_e · ln(%ls) = ?  (encendé el motor)", a);
        texto1(dc, s, X0 + 24, y + 22, fMonoChico, C_TEXTO);
        y += 56;
    }

    /* Columna derecha: consigna del nivel, tanques y explicacion */
    tarjeta(dc, X0 + 462, 226, CW - 462, 580);
    x = X0 + 470;
    if (Dj.nivel == 1) {
        wchar_t c1[64], c2[64]; fmt(p.vcirc, 0, a); fmt(d.v, 0, c1); fmt(p.dvI, 0, c2);
        swprintf(s, 600, L"NIVEL 1 · LA IDA\nOrion da vueltas a la Tierra a %ls m/s. Para ir a la Luna tiene que llegar a %ls m/s: necesita un Δv de %ls m/s. Mové el tanque, encendé el motor y fijate si llega. Objetivo: llegar sin cargar más de un 10%% de sobra.", a, c1, c2);
    } else if (Dj.nivel == 2) {
        fmt(p.dvV, 0, a);
        swprintf(s, 600, L"NIVEL 2 · LA VUELTA\nOrion está en órbita lunar. Para volver tiene que escapar del pozo de la Luna: necesita un Δv de %ls m/s. %ls", a,
                 Dj.pred < 0 ? L"Antes de cargar, predecí: comparado con la ida, la vuelta necesita…" : L"Ahora cargá el tanque y comprobalo.");
    } else {
        swprintf(s, 600, L"NIVEL 3 · LA MISIÓN COMPLETA\nLa trampa: el combustible de la vuelta NO se carga en la Luna. Sale de la Tierra adentro de la nave, así que el encendido de ida también tiene que acelerarlo. Cargá los dos tanques. El de ida arranca con lo que cargaste en el nivel 1.");
    }
    y = 240 + texto(dc, s, x + 8, 240, CW - 490, fChico, C_TEXTO, 0);
    if (Dj.nivel == 1 || Dj.nivel == 3) {
        fmt(Dj.nivel == 1 ? Dj.ida1 : Dj.ida3, 0, a);
        swprintf(s, 100, L"Tanque de ida: %ls kg", a);
        texto1(dc, s, x + 8, 308, fChicoB, C_PETROLEO);
    }
    if ((Dj.nivel == 2 && Dj.pred >= 0) || Dj.nivel == 3) {
        fmt(Dj.nivel == 2 ? Dj.vuelta2 : Dj.vuelta3, 0, a);
        swprintf(s, 100, L"Tanque de vuelta: %ls kg", a);
        texto1(dc, s, x + 8, 378, fChicoB, C_TERRA);
    }
    if (Dj.nivel == 2 && Dj.pred >= 0) {
        static const wchar_t *ex[4] = {
            L"En el espacio no hay rozamiento: la distancia casi no gasta combustible. Lo que cuesta es salir de un pozo gravitatorio, y el de la Luna es mucho menos profundo.",
            L"Es menos, pero mucho menos que eso: el Δv de vuelta es casi 4 veces menor y, por Tsiolkovsky, el combustible baja todavía más.",
            L"El pozo de la Luna es unas 22 veces menos profundo: el Δv de vuelta es 3,7 veces menor y, como el combustible depende exponencialmente del Δv, baja unas 5,5 veces.",
            L"Al volver, la Tierra te acelera; el frenado lo hace la atmósfera (escudo térmico), no el motor. El gasto es salir del pozo lunar, que es chico." };
        recuadro(dc, x + 8, 270, CW - 490, Dj.pred == 2 ? 1 : 4, Dj.pred == 2 ? L"✓ ¡Bien predicho!" : L"✗ No exactamente", ex[Dj.pred]);
    }
    if (Dj.fb_clase) recuadro(dc, x + 8, 500, CW - 490, Dj.fb_clase, Dj.fb_tit, Dj.fb_txt);
}

static void encender_d(void)
{
    Propulsion p = propulsion();
    Encendido ida, vue;
    wchar_t a[64], b[64], c[64];
    Dj.fired = 1;
    encendidos(&ida, &vue);
    Dj.fb_clase = 2;
    if (Dj.nivel == 1 || Dj.nivel == 2) {
        Encendido *e = Dj.nivel == 1 ? &ida : &vue;
        if (e->estado == 0) {
            fmt(e->need - e->dv, 0, a);
            swprintf(Dj.fb_tit, 160, L"✗ No alcanza: faltan %ls m/s", a);
            wcscpy(Dj.fb_txt, Dj.nivel == 1
                ? L"Sin esa velocidad Orion no llega al punto neutral L₁ y la gravedad de la Tierra la hace volver a caer (inciso c). Cargá más combustible."
                : L"Orion se queda atrapada en órbita lunar: no le alcanza para salir del pozo de la Luna. Cargá un poco más.");
        } else if (e->estado == 2) {
            Dj.fb_clase = 3;
            wcscpy(Dj.fb_tit, L"⚠ Llega, pero sobra combustible");
            fmt((e->fuel / e->fuelNeed - 1) * 100, 0, a); fmt(e->fuel - e->fuelNeed, 0, b); fmt(e->dv - e->need, 0, c);
            swprintf(Dj.fb_txt, 700, L"Cargaste un %ls%% de más (%ls kg), y ese exceso rinde poco: solo +%ls m/s. El Δv crece con el logaritmo de la masa, porque cada kg extra también hay que empujarlo.", a, b, c);
        } else {
            Dj.fb_clase = 1;
            if (Dj.nivel == 1) {
                wcscpy(Dj.fb_tit, L"✓ ¡Justo! Orion va camino a la Luna");
                fmt(p.fI, 0, a); fmt(p.fI / d.m, 2, b); fmt(p.k + 1, 2, c);
                swprintf(Dj.fb_txt, 700, L"Necesitabas ≈ %ls kg de combustible: %ls veces lo que pesa la nave. Tsiolkovsky: m₀/m_f = e^(Δv/c_e) = %ls; la nave tiene que arrancar pesando %ls veces lo que pesa vacía.", a, b, c, c);
            } else {
                wcscpy(Dj.fb_tit, L"✓ ¡Justo! Orion vuelve a casa");
                fmt(p.fV, 0, a); fmt(p.fI / p.fV, 1, b); fmt(p.dvI / p.dvV, 1, c);
                swprintf(Dj.fb_txt, 700, L"Solo ≈ %ls kg: %ls veces menos que la ida. El Δv de vuelta es %ls veces menor, pero el combustible %ls veces: la exponencial agranda la diferencia.", a, b, c, b);
            }
            if (Dj.max < Dj.nivel + 1) Dj.max = Dj.nivel + 1;
        }
    } else {
        if (vue.estado == 0) {
            fmt(vue.need - vue.dv, 0, a);
            swprintf(Dj.fb_tit, 160, L"✗ La vuelta no alcanza: faltan %ls m/s", a);
            wcscpy(Dj.fb_txt, L"Te quedarías varado en la Luna. Primero asegurá el tanque de vuelta (lo que encontraste en el nivel 2).");
        } else if (ida.estado == 0) {
            fmt(ida.need - ida.dv, 0, a);
            swprintf(Dj.fb_tit, 160, L"✗ La ida no alcanza: faltan %ls m/s", a);
            fmt(d.m, 0, b); fmt(d.m + Dj.vuelta3, 0, c);
            if (Dj.ida3 >= p.fI * 0.97)
                swprintf(Dj.fb_txt, 700, L"Cargaste lo que alcanzaba en el nivel 1, pero ahora no alcanza. ¿Por qué? En la ida ya no empujás una nave de %ls kg: empujás %ls kg, porque lleva el tanque de vuelta. Cargá más en el tanque de ida.", b, c);
            else
                swprintf(Dj.fb_txt, 700, L"Con el tanque de vuelta a bordo, la nave que hay que acelerar en la ida pesa %ls kg. Cargá más en el tanque de ida.", c);
        } else if (ida.estado == 2 || vue.estado == 2) {
            Dj.fb_clase = 3;
            wcscpy(Dj.fb_tit, L"⚠ La misión funciona, pero sobra combustible");
            Dj.fb_txt[0] = 0;
            if (vue.estado == 2) { fmt(Dj.vuelta3 - vue.fuelNeed, 0, a); swprintf(Dj.fb_txt, 300, L"El tanque de vuelta tiene %ls kg de más, y lo pagás doble: ese peso también hubo que subirlo en la ida. ", a); }
            if (ida.estado == 2) { fmt(Dj.ida3 - ida.fuelNeed, 0, a); swprintf(b, 64, L"%ls", a); wcscat(Dj.fb_txt, L"El tanque de ida tiene "); wcscat(Dj.fb_txt, b); wcscat(Dj.fb_txt, L" kg de más. "); }
            wcscat(Dj.fb_txt, L"Ajustá hasta quedar cerca de las marcas.");
        } else {
            Dj.fb_clase = 1;
            wcscpy(Dj.fb_tit, L"✓ ¡Misión posible! Ida y vuelta");
            fmt(Dj.vuelta3, 0, a); fmt(ida.fuelNeed - p.fI, 0, b); fmt(p.k, 2, c);
            swprintf(Dj.fb_txt, 700, L"Para llevar %ls kg de combustible de vuelta, la ida necesitó ≈ %ls kg más que la ida sola: cada kg de combustible de vuelta cuesta %ls kg extra al salir de LEO.", a, b, c);
            if (Dj.max < 4) Dj.max = 4;
        }
    }
}

/* Lee los deslizadores del juego segun el nivel */
static void leer_tanques(void)
{
    Propulsion p = propulsion();
    double ida = p.maxIda * pos_de(ID_D_TBIDA) / 400.0, vue = p.maxV * pos_de(ID_D_TBVUELTA) / 400.0;
    if (Dj.nivel == 1) Dj.ida1 = ida;
    if (Dj.nivel == 2) Dj.vuelta2 = vue;
    if (Dj.nivel == 3) { Dj.ida3 = ida; Dj.vuelta3 = vue; }
    Dj.fired = 0; Dj.fb_clase = 0;
}

static void ir_nivel_d(int n)
{
    Propulsion p = propulsion();
    Dj.nivel = n; Dj.fired = 0; Dj.fb_clase = 0;
    if (n == 3) {
        if (Dj.ida3 < 0) { Dj.ida3 = Dj.ida1; Dj.vuelta3 = 0; }
        poner_pos(ID_D_TBIDA, (int)(Dj.ida3 / p.maxIda * 400 + 0.5));
        poner_pos(ID_D_TBVUELTA, (int)(Dj.vuelta3 / p.maxV * 400 + 0.5));
    } else if (n == 1) poner_pos(ID_D_TBIDA, (int)(Dj.ida1 / p.maxIda * 400 + 0.5));
    else if (n == 2) poner_pos(ID_D_TBVUELTA, (int)(Dj.vuelta2 / p.maxV * 400 + 0.5));
    /* posicion del deslizador de vuelta segun el nivel */
    SetWindowPos(control(ID_D_TBVUELTA), NULL, S(X0 + 470), S(n == 2 ? 400 : 400), S(470), S(30), SWP_NOZORDER);
}

/* ================================================================== */
/* Seccion: barrido                                                    */
/* ================================================================== */
static void pintar_barrido(HDC dc)
{
    wchar_t s[400], a[64], b[64];
    double r0 = r0_de(), u0 = pot_esp(r0, d.D), ueq = pot_esp(x_equilibrio(d.D), d.D);
    double vesc = sqrt(2.0 * G * MT / r0), vmin = sqrt(2.0 * (ueq - u0)), v, w;
    int n = 0, i, x, cw;

    titulo_seccion(dc, L"BARRIDO", L"Barrido paramétrico de la velocidad TLI");
    texto(dc, L"Cada franja es una velocidad entre 10.500 y 11.300 m/s, de a 25 m/s. El color dice qué pasa con la nave. La barra negra es la velocidad elegida en el Simulador.",
          X0, 96, CW, fTexto, C_GRIS, 0);
    tarjeta(dc, X0, 160, CW, 260);
    for (v = 10500; v <= 11300; v += 25) n++;
    cw = (CW - 48) / n;
    for (i = 0, v = 10500; v <= 11300; v += 25, i++) {
        COLORREF c;
        w = ueq - (0.5 * v * v + u0);
        c = w > 0 ? C_ROJO : (v < vesc ? C_VERDE : C_MOSTAZA);
        rect(dc, X0 + 24 + i * cw, 230, cw, 70, c);
    }
    x = X0 + 24 + (int)((d.v - 10500) / 800.0 * cw * n);
    if (x >= X0 + 24 && x <= X0 + 24 + cw * n) {
        rect(dc, x - 4, 222, 8, 86, C_CARD);
        rect(dc, x - 2, 222, 4, 86, C_TEXTO);
    }
    texto1(dc, L"10.500 m/s", X0 + 24, 200, fMonoChico, C_GRIS);
    texto(dc, L"11.300 m/s", X0, 200, CW - 24, fMonoChico, C_GRIS, DT_RIGHT);
    rect(dc, X0 + 24, 330, 16, 16, C_ROJO); texto1(dc, L"No llega", X0 + 48, 328, fChicoB, C_ROJO);
    rect(dc, X0 + 200, 330, 16, 16, C_VERDE); texto1(dc, L"Llega a la Luna", X0 + 224, 328, fChicoB, C_VERDE);
    rect(dc, X0 + 420, 330, 16, 16, C_MOSTAZA); texto1(dc, L"Escapa del sistema", X0 + 444, 328, fChicoB, C_MOSTAZA);
    fmt(d.v, 0, a);
    swprintf(s, 100, L"Velocidad elegida: %ls m/s", a);
    texto1(dc, s, X0 + 24, 372, fTextoB, C_TEXTO);

    fmt(vmin, 1, a); fmt(vesc, 1, b);
    swprintf(s, 400, L"Por debajo de %ls m/s la nave no tiene energía para llegar al punto de equilibrio L₁: no llega. Entre %ls y %ls m/s (la velocidad de escape) llega y la Luna la atrapa. Por encima de la velocidad de escape, se escapa del sistema Tierra-Luna.", a, a, b);
    recuadro(dc, X0, 440, CW, 4, L"¿Cómo se lee?", s);
}

/* ================================================================== */
/* Seccion: desarrollo e informe                                       */
/* ================================================================== */
static void lineas_desarrollo(wchar_t out[][200], int *n)
{
    double r0 = r0_de(), xeq = x_equilibrio(d.D), u0 = pot_esp(r0, d.D), ueq = pot_esp(xeq, d.D);
    double eps = 0.5 * d.v * d.v + u0, wext = ueq - eps, K = energia_cinetica();
    Propulsion p = propulsion();
    wchar_t a[96], b[96], c[96];
    int i = 0;

    wcscpy(out[i++], L"Inciso a) 1.ª Ley de Newton");
    fmt(G * MT / (r0 * r0), 4, a);
    swprintf(out[i++], 200, L"   a(r₀) = G·M_T / r₀² = %ls m/s²  (la fuerza neta NO es cero)", a);
    wcscpy(out[i++], L"Inciso b) Energía cinética");
    fmt(d.m, 0, a); fmt(d.v, 1, b); fmt_cient(K, 4, c);
    swprintf(out[i++], 200, L"   K = ½ · m · v² = ½ · %ls · (%ls)² = %ls J", a, b, c);
    fmt(K / 1e9, 2, a); fmt(K / J_TNT, 2, b);
    swprintf(out[i++], 200, L"   = %ls GJ = %ls toneladas de TNT", a, b);
    wcscpy(out[i++], L"Inciso c) Conservación de la energía");
    fmt(xeq / 1000.0, 1, a);
    swprintf(out[i++], 200, L"   x_eq = D / (1 + √(M_L/M_T)) = %ls km", a);
    fmt(eps, 2, a); fmt(ueq, 2, b);
    swprintf(out[i++], 200, L"   ε_i = ½v² + U(r₀) = %ls J/kg     ε_f = U(x_eq) = %ls J/kg", a, b);
    fmt(wext, 2, a); fmt(wext / 1000.0, 2, b);
    swprintf(out[i++], 200, L"   W_ext/m = ε_f − ε_i = %ls J/kg = %ls kJ/kg", a, b);
    wcscpy(out[i++], L"Inciso d) Ecuación de Tsiolkovsky");
    fmt(p.dvI, 1, a); fmt(p.fI, 1, b);
    swprintf(out[i++], 200, L"   Δv_ida = v_TLI − v_circ = %ls m/s  →  m_prop_ida = %ls kg", a, b);
    fmt(p.dvV, 0, a); fmt(p.fV, 1, b); fmt(p.fI / p.fV, 2, c);
    swprintf(out[i++], 200, L"   Δv_vuelta = %ls m/s  →  m_prop_vuelta = %ls kg   (razón ida/vuelta = %ls×)", a, b, c);
    *n = i;
}

static void pintar_desarrollo(HDC dc)
{
    wchar_t l[16][200];
    int n, i, y = 110;
    static const wchar_t *cons[8][4] = {
        { L"Nombre", L"Valor", L"Unidad", L"Fuente" },
        { L"Constante gravitacional G", L"6,67430 × 10⁻¹¹", L"m³ kg⁻¹ s⁻²", L"CODATA 2018" },
        { L"Masa de la Tierra M_T", L"5,9722 × 10²⁴", L"kg", L"IAU 2015 / JPL DE440" },
        { L"Radio terrestre R_T", L"6,3710 × 10⁶", L"m", L"IUGG / Moritz 2000" },
        { L"Masa de la Luna M_L", L"7,342 × 10²²", L"kg", L"NASA Lunar Fact Sheet" },
        { L"Radio lunar R_L", L"1,7374 × 10⁶", L"m", L"NASA Lunar Fact Sheet" },
        { L"Gravedad estándar g₀", L"9,80665", L"m/s²", L"ISO 80000-3" },
        { L"Isp Orion OMS", L"316", L"s", L"AJ10-190 / NASA Artemis" } };
    static const int cx[4] = { 0, 290, 470, 620 };

    titulo_seccion(dc, L"DESARROLLO", L"Desarrollo completo y fuentes");
    tarjeta(dc, X0, 100, CW, 390);
    lineas_desarrollo(l, &n);
    for (i = 0; i < n; i++) {
        int titulo = l[i][0] != L' ';
        texto1(dc, l[i], X0 + 24, y, titulo ? fTextoB : fMonoChico, titulo ? C_PETROLEO : C_TEXTO);
        y += titulo ? 28 : 24;
    }
    tarjeta(dc, X0, 506, CW, 300);
    texto1(dc, L"Tabla de constantes físicas", X0 + 24, 520, fH2, C_TERRA);
    for (i = 0; i < 8; i++) {
        int j, yy = 560 + i * 30;
        if (i == 0) rect(dc, X0 + 20, yy - 4, CW - 40, 28, C_PETRO_SU);
        else linea(dc, X0 + 20, yy + 24, X0 + CW - 20, yy + 24, C_BORDE, 1, PS_SOLID);
        for (j = 0; j < 4; j++) texto1(dc, cons[i][j], X0 + 30 + cx[j], yy, i == 0 ? fChicoB : (j == 1 ? fMonoChico : fChico), i == 0 ? C_PETROLEO : C_TEXTO);
    }
}

static void guardar_informe(void)
{
    wchar_t ruta[MAX_PATH], l[16][200], *barra_inv;
    FILE *fp;
    int n, i;

    GetModuleFileNameW(NULL, ruta, MAX_PATH);
    barra_inv = wcsrchr(ruta, L'\\');
    if (barra_inv) barra_inv[1] = 0;
    wcscat(ruta, L"informe_TLI.txt");
    fp = _wfopen(ruta, L"w, ccs=UTF-8");
    if (!fp) { MessageBoxW(hMain, L"No se pudo crear el archivo informe_TLI.txt", L"Error", MB_ICONERROR); return; }
    fwprintf(fp, L"INFORME DE MISIÓN: INYECCIÓN TRANSLUNAR (TLI) — NAVE ORION\n\n");
    lineas_desarrollo(l, &n);
    for (i = 0; i < n; i++) fwprintf(fp, L"%ls\n", l[i]);
    fwprintf(fp, L"\nConstantes: G = 6,67430e-11 [CODATA 2018], M_T = 5,9722e24 kg [IAU 2015], R_T = 6,3710e6 m [IUGG],\n");
    fwprintf(fp, L"M_L = 7,342e22 kg [NASA], R_L = 1,7374e6 m [NASA], g0 = 9,80665 m/s² [ISO 80000-3]\n");
    fclose(fp);
#ifndef CAPTURAS
    {
        wchar_t msg[MAX_PATH + 64];
        swprintf(msg, MAX_PATH + 64, L"Informe guardado en:\n%ls", ruta);
        MessageBoxW(hMain, msg, L"Informe", MB_ICONINFORMATION);
    }
#endif
}

/* ================================================================== */
/* Barra lateral y pintado general                                     */
/* ================================================================== */
static void pintar_lateral(HDC dc)
{
    wchar_t s[128], a[64];
    rect(dc, 0, 0, NAV_W, WIN_H, C_PETRO_OS);
    texto(dc, L"¿Llega Orion\na la Luna?", 16, 22, NAV_W - 32, fH1, C_BLANCO, 0);
    texto(dc, L"Simulador TLI · Misión Artemis", 16, 98, NAV_W - 32, fChico, RGB(190, 214, 208), 0);
    texto1(dc, L"DATOS ACTUALES", 16, 584, fChicoB, RGB(190, 214, 208));
    fmt(d.v, 0, a); swprintf(s, 128, L"v = %ls m/s", a); texto1(dc, s, 16, 608, fMonoChico, C_BLANCO);
    fmt(d.m, 0, a); swprintf(s, 128, L"m = %ls kg", a); texto1(dc, s, 16, 630, fMonoChico, C_BLANCO);
    fmt(d.h / 1000, 0, a); swprintf(s, 128, L"h = %ls km", a); texto1(dc, s, 16, 652, fMonoChico, C_BLANCO);
    fmt(d.D / 1000, 0, a); swprintf(s, 128, L"D = %ls km", a); texto1(dc, s, 16, 674, fMonoChico, C_BLANCO);
    fmt(d.isp, 0, a); swprintf(s, 128, L"Isp = %ls s", a); texto1(dc, s, 16, 696, fMonoChico, C_BLANCO);
    texto(dc, L"Se cambian en «Simulador».", 16, 728, NAV_W - 32, fChico, RGB(190, 214, 208), 0);
}

static void pintar(HDC dc)
{
    rect(dc, 0, 0, WIN_W, WIN_H, C_FONDO);
    pintar_lateral(dc);
    switch (seccion) {
    case S_PORTADA: pintar_portada(dc); break;
    case S_SIMULADOR: pintar_simulador(dc); break;
    case S_A: pintar_a(dc); break;
    case S_B: pintar_b(dc); break;
    case S_C: pintar_c(dc); break;
    case S_D: pintar_d(dc); break;
    case S_BARRIDO: pintar_barrido(dc); break;
    case S_DESARROLLO: pintar_desarrollo(dc); break;
    }
}

/* Dibuja los botones con la paleta de la aplicacion */
static void dibujar_boton(DRAWITEMSTRUCT *di)
{
    HDC dc = di->hDC;
    int id = (int)di->CtlID, w, h, sel = 0, apretado = di->itemState & ODS_SELECTED, off = di->itemState & ODS_DISABLED;
    COLORREF fondo = C_CARD, borde = C_PETROLEO, letra = C_PETROLEO;
    wchar_t t[128];
    XFORM xf = { (FLOAT)ESC, 0, 0, (FLOAT)ESC, 0, 0 };
    RECT r;

    SetGraphicsMode(dc, GM_ADVANCED);
    SetWorldTransform(dc, &xf);
    w = (int)((di->rcItem.right - di->rcItem.left) / ESC + 0.5);
    h = (int)((di->rcItem.bottom - di->rcItem.top) / ESC + 0.5);
    GetWindowTextW(di->hwndItem, t, 128);

    if (id >= ID_NAV && id < ID_NAV + N_SECCIONES) {
        sel = id - ID_NAV == seccion;
        rect(dc, 0, 0, w, h, C_PETRO_OS);
        if (sel) caja(dc, 0, 0, w, h, C_CARD, C_CARD, 10);
        else if (apretado) caja(dc, 0, 0, w, h, C_PETROLEO, C_PETROLEO, 10);
        r.left = 14; r.top = 0; r.right = w - 8; r.bottom = h;
        SelectObject(dc, sel ? fTextoB : fTexto);
        SetTextColor(dc, sel ? C_PETROLEO : C_BLANCO);
        SetBkMode(dc, TRANSPARENT);
        DrawTextW(dc, t, -1, &r, DT_SINGLELINE | DT_VCENTER | DT_LEFT);
    } else {
        if (id >= ID_B_SUB && id < ID_B_SUB + 4) {
            sel = id - ID_B_SUB == B.sub;
            if (sel) { fondo = C_PETROLEO; letra = C_BLANCO; }
        } else if ((id >= ID_B_P1 && id < ID_B_P1 + 4) || (id >= ID_B_P2 && id < ID_B_P2 + 3)) {
            int elegido = id < ID_B_P2 ? B.p1 : B.p2, correcto = 1, idx = id < ID_B_P2 ? id - ID_B_P1 : id - ID_B_P2;
            letra = C_TEXTO; borde = C_BORDE;
            if (elegido >= 0 && idx == correcto) { fondo = C_VERDE_SU; borde = C_VERDE; letra = C_VERDE; }
            else if (elegido >= 0 && idx == elegido) { fondo = C_ROJO_SU; borde = C_ROJO; letra = C_ROJO; }
            off = 0;
        } else if (id >= ID_D_PRED && id < ID_D_PRED + 4) {
            letra = C_TEXTO; borde = C_BORDE;
        } else if (id == ID_A_RESET || id == ID_C_RESET || id == ID_B_LABRESET || id == ID_D_RESTART || (id >= ID_B_MENOS && id < ID_B_MENOS + 4)) {
            fondo = C_TERRA_SU; borde = C_TERRA; letra = C_TERRA;
        } else if (id == ID_D_FIRE) {
            fondo = C_TERRA; borde = C_TERRA; letra = C_BLANCO;
        } else if (id == ID_D_NEXT || id == ID_DES_GUARDAR || id == ID_B_COMPROBAR) {
            fondo = C_PETROLEO; borde = C_PETROLEO; letra = C_BLANCO;
        } else if (id == ID_A_ESCALA) {
            if (A.escala) { fondo = C_PETRO_SU; }
            swprintf(t, 128, L"%ls Escala didáctica", A.escala ? L"☑" : L"☐");
        } else {
            fondo = C_PETRO_SU;
        }
        if (apretado) fondo = borde, letra = C_BLANCO;
        if (off) { fondo = C_INSET; borde = C_BORDE; letra = C_PIEDRA; }
        rect(dc, 0, 0, w, h, seccion == S_D || seccion == S_B ? C_CARD : C_FONDO);
        if (id >= ID_B_SUB && id < ID_B_SUB + 4) rect(dc, 0, 0, w, h, C_FONDO);
        if (id == ID_DES_GUARDAR) rect(dc, 0, 0, w, h, C_FONDO);
        caja(dc, 0, 0, w, h, fondo, borde, 10);
        r.left = 8; r.top = 0; r.right = w - 8; r.bottom = h;
        SelectObject(dc, fChicoB);
        SetTextColor(dc, letra);
        SetBkMode(dc, TRANSPARENT);
        if (id >= ID_D_PRED && id < ID_D_PRED + 4) {
            r.left = 14;
            DrawTextW(dc, t, -1, &r, DT_SINGLELINE | DT_VCENTER | DT_LEFT);
        } else DrawTextW(dc, t, -1, &r, DT_SINGLELINE | DT_VCENTER | DT_CENTER);
    }
    ModifyWorldTransform(dc, NULL, MWT_IDENTITY);
}

/* ================================================================== */
/* Animaciones                                                         */
/* ================================================================== */
static void paso_animacion(void)
{
    int i;
    if (A.playing) {
        for (i = 0; i < 20; i++) {
            A.t += DT;
            A.r_mru += d.v * DT;
            if (A.v_g > 0 && A.r_g < d.D - RL) paso_rk4(&A.r_g, &A.v_g, d.D, DT);
        }
    }
    if (Cc.playing) {
        for (i = 0; i < 20; i++) {
            if (Cc.r < d.D - RL) {
                paso_rk4(&Cc.r, &Cc.v, d.D, DT);
                if (Cc.v <= 0) { Cc.v = 0; Cc.playing = 0; Cc.fin = 1; break; }
            } else { Cc.playing = 0; Cc.fin = 2; break; }
        }
    }
    if (!A.playing && !Cc.playing) KillTimer(hMain, 1);
}

static void preparar_d_pred_textos(void)
{
    Propulsion p = propulsion();
    wchar_t s[128];
    SetWindowTextW(control(ID_D_PRED + 0), L"Lo mismo: la distancia es la misma");
    SetWindowTextW(control(ID_D_PRED + 1), L"Un poco menos (alrededor de ¾ de la ida)");
    swprintf(s, 128, L"Mucho menos (alrededor de 1/%d de la ida)", (int)(p.fI / p.fV + 0.5));
    SetWindowTextW(control(ID_D_PRED + 2), s);
    SetWindowTextW(control(ID_D_PRED + 3), L"Más: hay que frenar para no estrellarse");
}

/* ================================================================== */
/* Procedimiento de la ventana                                         */
/* ================================================================== */
static void refrescar(void)
{
    actualizar_controles();
    InvalidateRect(hMain, NULL, FALSE);
}

static LRESULT CALLBACK WndProc(HWND hw, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg) {
    case WM_CREATE:
        hMain = hw;
        crear_controles();
        leer_deslizadores();
        reiniciar_a(); reiniciar_c(); reiniciar_d();
        { int i; for (i = 0; i < 4; i++) B.cmp[i] = -1; }
        B.p1 = B.p2 = -1; B.fm = B.fv = 1.0;
        preparar_d_pred_textos();
        refrescar();
        return 0;

    case WM_ERASEBKGND:
        return 1;

    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(hw, &ps), mem;
        RECT rc;
        HBITMAP bmp;
        HGDIOBJ old;
        XFORM xf = { (FLOAT)ESC, 0, 0, (FLOAT)ESC, 0, 0 };
        GetClientRect(hw, &rc);
        mem = CreateCompatibleDC(dc);
        bmp = CreateCompatibleBitmap(dc, rc.right, rc.bottom);
        old = SelectObject(mem, bmp);
        SetGraphicsMode(mem, GM_ADVANCED);
        SetWorldTransform(mem, &xf);
        pintar(mem);
        ModifyWorldTransform(mem, NULL, MWT_IDENTITY);
        BitBlt(dc, 0, 0, rc.right, rc.bottom, mem, 0, 0, SRCCOPY);
        SelectObject(mem, old);
        DeleteObject(bmp);
        DeleteDC(mem);
        EndPaint(hw, &ps);
        return 0;
    }

    case WM_DRAWITEM:
        dibujar_boton((DRAWITEMSTRUCT *)lp);
        return TRUE;

    case WM_CTLCOLORSTATIC:
        SetBkColor((HDC)wp, C_CARD);
        return (LRESULT)brCard;

    case WM_TIMER:
        paso_animacion();
        if (!A.playing && !Cc.playing) actualizar_controles();
        InvalidateRect(hw, NULL, FALSE);
        return 0;

    case WM_HSCROLL: {
        int id = GetDlgCtrlID((HWND)lp);
        if (id >= ID_TB_V && id <= ID_TB_ISP) {
            leer_deslizadores();
            cambio_de_datos();
            preparar_d_pred_textos();
        } else if (id == ID_B_TBFM || id == ID_B_TBFV) {
            B.fm = pos_de(ID_B_TBFM) / 10.0;
            B.fv = pos_de(ID_B_TBFV) / 10.0;
        } else if (id == ID_D_TBIDA || id == ID_D_TBVUELTA) {
            leer_tanques();
        }
        refrescar();
        return 0;
    }

    case WM_COMMAND: {
        int id = LOWORD(wp);
        if (id >= ID_NAV && id < ID_NAV + N_SECCIONES) {
            seccion = id - ID_NAV;
            if (seccion == S_D) ir_nivel_d(Dj.nivel);
        } else if (id == ID_A_PLAY) {
            A.playing = !A.playing;
            if (A.playing) SetTimer(hw, 1, 30, NULL);
        } else if (id == ID_A_RESET) reiniciar_a();
        else if (id == ID_A_ESCALA) A.escala = !A.escala;
        else if (id >= ID_B_SUB && id < ID_B_SUB + 4) B.sub = id - ID_B_SUB;
        else if (id == ID_B_COMPROBAR) comprobar_b();
        else if (id == ID_B_PASOS) B.pasos = !B.pasos;
        else if (id >= ID_B_P1 && id < ID_B_P1 + 4) { if (B.p1 < 0) B.p1 = id - ID_B_P1; }
        else if (id >= ID_B_P2 && id < ID_B_P2 + 3) { if (B.p2 < 0) B.p2 = id - ID_B_P2; }
        else if (id == ID_B_M2 || id == ID_B_V2 || id == ID_B_LABRESET) {
            B.fm = id == ID_B_M2 ? 2.0 : 1.0;
            B.fv = id == ID_B_V2 ? 2.0 : 1.0;
            poner_pos(ID_B_TBFM, (int)(B.fm * 10)); poner_pos(ID_B_TBFV, (int)(B.fv * 10));
        } else if (id >= ID_B_MAS && id < ID_B_MAS + 4) B.cmp[id - ID_B_MAS] = 1;
        else if (id >= ID_B_MENOS && id < ID_B_MENOS + 4) B.cmp[id - ID_B_MENOS] = 0;
        else if (id == ID_C_PLAY) {
            if (!Cc.playing && Cc.fin) reiniciar_c();
            Cc.playing = !Cc.playing;
            if (Cc.playing) SetTimer(hw, 1, 30, NULL);
        } else if (id == ID_C_RESET) reiniciar_c();
        else if (id >= ID_D_PRED && id < ID_D_PRED + 4) Dj.pred = id - ID_D_PRED;
        else if (id == ID_D_FIRE) encender_d();
        else if (id == ID_D_NEXT) { if (Dj.max > Dj.nivel) ir_nivel_d(Dj.nivel + 1); }
        else if (id == ID_D_RESTART) { reiniciar_d(); ir_nivel_d(1); }
        else if (id == ID_DES_GUARDAR) guardar_informe();
        else return DefWindowProcW(hw, msg, wp, lp);
        refrescar();
        return 0;
    }

    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hw, msg, wp, lp);
}

/* ================================================================== */
/* Fuentes y arranque                                                  */
/* ================================================================== */
static HFONT fuente(int alto, int peso, const wchar_t *nombre)
{
    return CreateFontW(-alto, 0, 0, 0, peso, 0, 0, 0, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                       CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, nombre);
}

#ifdef CAPTURAS
/* Modo de prueba: guarda una imagen BMP de cada pantalla */
static void guardar_bmp(const char *nombre)
{
    RECT rc;
    HDC dc, mem;
    HBITMAP bmp;
    BITMAPINFOHEADER bi;
    BITMAPFILEHEADER bf;
    FILE *f;
    int w, h, tam;
    void *px;
    GetClientRect(hMain, &rc);
    w = rc.right; h = rc.bottom;
    dc = GetDC(hMain);
    mem = CreateCompatibleDC(dc);
    bmp = CreateCompatibleBitmap(dc, w, h);
    SelectObject(mem, bmp);
    PrintWindow(hMain, mem, PW_CLIENTONLY | 2);
    memset(&bi, 0, sizeof bi);
    bi.biSize = sizeof bi; bi.biWidth = w; bi.biHeight = h; bi.biPlanes = 1; bi.biBitCount = 24;
    tam = ((w * 3 + 3) & ~3) * h;
    px = malloc(tam);
    GetDIBits(mem, bmp, 0, h, px, (BITMAPINFO *)&bi, DIB_RGB_COLORS);
    memset(&bf, 0, sizeof bf);
    bf.bfType = 0x4D42; bf.bfOffBits = sizeof bf + sizeof bi; bf.bfSize = bf.bfOffBits + tam;
    f = fopen(nombre, "wb");
    fwrite(&bf, sizeof bf, 1, f); fwrite(&bi, sizeof bi, 1, f); fwrite(px, tam, 1, f);
    fclose(f);
    free(px); DeleteObject(bmp); DeleteDC(mem); ReleaseDC(hMain, dc);
}

static void capturar(const char *nombre)
{
    MSG m;
    refrescar();
    UpdateWindow(hMain);
    while (PeekMessageW(&m, NULL, 0, 0, PM_REMOVE)) { TranslateMessage(&m); DispatchMessageW(&m); }
    UpdateWindow(hMain);
    guardar_bmp(nombre);
}

static void modo_capturas(void)
{
    int i;
    char n[64];
    for (i = 0; i < N_SECCIONES; i++) {
        seccion = i;
        if (i == S_D) ir_nivel_d(1);
        sprintf(n, "cap_%d.bmp", i);
        capturar(n);
    }
    /* estados interactivos */
    seccion = S_A; for (i = 0; i < 25; i++) { A.playing = 1; paso_animacion(); } A.playing = 0; capturar("cap_a_anim.bmp");
    seccion = S_B; B.sub = 1; SetWindowTextW(control(ID_B_EDIT), L"3089"); comprobar_b(); B.pasos = 1; capturar("cap_b1.bmp");
    B.sub = 2; B.p1 = 1; B.p2 = 0; B.fm = 1; B.fv = 2; poner_pos(ID_B_TBFV, 20); capturar("cap_b2.bmp");
    B.sub = 3; B.cmp[0] = 1; B.cmp[2] = 0; capturar("cap_b3.bmp");
    seccion = S_C; reiniciar_c(); Cc.playing = 1; for (i = 0; i < 60 && Cc.playing; i++) paso_animacion(); capturar("cap_c_anim.bmp");
    seccion = S_D; reiniciar_d(); ir_nivel_d(1); poner_pos(ID_D_TBIDA, 100); leer_tanques(); encender_d(); capturar("cap_d1_poco.bmp");
    { Propulsion p = propulsion(); poner_pos(ID_D_TBIDA, (int)ceil(p.fI / p.maxIda * 400)); }
    leer_tanques(); encender_d(); capturar("cap_d1_ok.bmp");
    ir_nivel_d(2); capturar("cap_d2_pred.bmp");
    Dj.pred = 2; { Propulsion p = propulsion(); poner_pos(ID_D_TBVUELTA, (int)ceil(p.fV / p.maxV * 400)); }
    leer_tanques(); encender_d(); capturar("cap_d2_ok.bmp");
    ir_nivel_d(3); leer_tanques(); encender_d(); capturar("cap_d3_trampa.bmp");
    { Propulsion p = propulsion(); poner_pos(ID_D_TBIDA, (int)ceil((d.m + Dj.vuelta3) * p.k / p.maxIda * 400)); }
    leer_tanques(); encender_d(); capturar("cap_d3_ok.bmp");
    ir_nivel_d(4); capturar("cap_d4.bmp");
    seccion = S_SIMULADOR; poner_pos(ID_TB_V, 91); leer_deslizadores(); cambio_de_datos(); capturar("cap_sim_verde.bmp");
    seccion = S_DESARROLLO; guardar_informe();
}
#endif

int WINAPI wWinMain(HINSTANCE hI, HINSTANCE hP, PWSTR cmd, int show)
{
    WNDCLASSW wc;
    MSG m;
    RECT area, rc = { 0, 0, 0, 0 };
    INITCOMMONCONTROLSEX icc = { sizeof icc, ICC_BAR_CLASSES };
    double ex, ey;
    DWORD estilo = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_CLIPCHILDREN;
    (void)hP; (void)cmd;

    hInst = hI;
    InitCommonControlsEx(&icc);
    d.v = 10900; d.m = 26000; d.h = 192000; d.D = 384000000; d.isp = 316;

    /* Escala para que entre en pantallas chicas (por ejemplo 1366x768) */
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &area, 0);
    rc.right = WIN_W; rc.bottom = WIN_H;
    AdjustWindowRect(&rc, estilo, FALSE);
    ex = (double)(area.right - area.left - 10) / (rc.right - rc.left);
    ey = (double)(area.bottom - area.top - 10) / (rc.bottom - rc.top);
    ESC = ex < ey ? ex : ey;
    if (ESC > 1.0) ESC = 1.0;

    fTitulo = fuente(40, FW_BOLD, L"Segoe UI");
    fGrande = fuente(28, FW_BOLD, L"Segoe UI");
    fH1 = fuente(28, FW_BOLD, L"Segoe UI");
    fH2 = fuente(20, FW_BOLD, L"Segoe UI");
    fTexto = fuente(17, FW_NORMAL, L"Segoe UI");
    fTextoB = fuente(17, FW_BOLD, L"Segoe UI");
    fChico = fuente(15, FW_NORMAL, L"Segoe UI");
    fChicoB = fuente(15, FW_BOLD, L"Segoe UI");
    fMono = fuente(17, FW_BOLD, L"Consolas");
    fMonoChico = fuente(15, FW_NORMAL, L"Consolas");
    fBoton = fuente(S(15), FW_BOLD, L"Segoe UI");
    brCard = CreateSolidBrush(C_CARD);
    brFondo = CreateSolidBrush(C_FONDO);

    memset(&wc, 0, sizeof wc);
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hI;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hIcon = LoadIcon(NULL, IDI_APPLICATION);
    wc.hbrBackground = brFondo;
    wc.lpszClassName = L"OrionTLI";
    RegisterClassW(&wc);

    rc.left = rc.top = 0; rc.right = S(WIN_W); rc.bottom = S(WIN_H);
    AdjustWindowRect(&rc, estilo, FALSE);
    CreateWindowW(L"OrionTLI", L"¿Llega Orion a la Luna? — Simulador TLI", estilo,
                  CW_USEDEFAULT, CW_USEDEFAULT, rc.right - rc.left, rc.bottom - rc.top, NULL, NULL, hI, NULL);
#ifdef CAPTURAS
    (void)m; (void)show;
    ShowWindow(hMain, SW_SHOWNOACTIVATE);
    modo_capturas();
    DestroyWindow(hMain);
    return 0;
#else
    ShowWindow(hMain, show);
    UpdateWindow(hMain);
    while (GetMessageW(&m, NULL, 0, 0)) {
        TranslateMessage(&m);
        DispatchMessageW(&m);
    }
    return (int)m.wParam;
#endif
}
