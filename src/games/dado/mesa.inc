// ===========================================================================
// Desenho da mesa: o lance, as faixas dos jogadores, as filas, os
// ataques e o pote
// ===========================================================================
// O lance de aposta de j (passou, apostou 10...): uma etiqueta presa na beira
// de dentro do placar dele, sempre no mesmo lugar - o fundo escuro tingido e
// o filete na cor do jogador, o desenho do botao que ele apertou (o visto, as
// fichas, as fichas com a seta) e o texto. Cai da beira do placar com a mola
// ao entrar, fica enquanto a aposta durar (passo.inc) e pisca ao sair.
// Alinhada pela beira direita do placar (todas sao mais largas que ele): a
// comprida ("apostou 25") cresce para o lado dos dados e nao entra na coluna
// do pote (o rotulo "pote" do pote alto, o "+?" da previa).
#define LANCE_H 16
static void icone_aposta(int op, int x, int cy);
static int icone_aposta_w(int op);
static void lance_caixa(int j, int *x, int *y, int *w)
{
    *w = 7 + icone_aposta_w(lance_op[j]) + 5 + gfx_largura(lance_txt[j], fonte_de(true)) + 7;
    *x = PLACAR_X + 32 - *w;
    *y = j != baixo ? zona(j) + 24 - 2 : zona(j) - 26 - LANCE_H + 2;
}
// Um numero que sobe do placar (ou de um dado) passa por ali agora: a
// etiqueta da a vez a ele.
static bool lance_sob_numero(int x, int y, int w)
{
    for (int i = 0; i < n_flut; i++) {
        const flutua_t *f = &flut[i];
        if (f->atraso > 0) continue;
        int meia = gfx_largura(f->s, 2) / 2 + 2;
        int y0 = f->dir < 0 ? f->y - 2 * FONTE_BASE - FLUT_SOBE - 2 : f->y - 12, y1 = y0 + FLUT_SOBE + FLUT_ALT + 4;
        if (f->x + meia >= x && f->x - meia <= x + w && y1 >= y && y0 <= y + LANCE_H) return true;
    }
    return false;
}
static void desenha_lances(void)
{
    for (int j = 0; j < 2; j++) {
        if (t_lance[j] <= 0 || !lance_txt[j][0]) continue;
        float e = LANCE_T - t_lance[j], q = e < 0.22f ? sai_mola(e / 0.22f) : 1;
        if (t_lance[j] < 0.12f && (int)(t_lance[j] * 40) % 2) continue;      // pisca ao sair
        int x, y, w;
        lance_caixa(j, &x, &y, &w);
        if (lance_sob_numero(x, y, w)) continue;
        y += (j != baixo ? -1 : 1) * (int)lroundf((1 - q) * 10);              // vem da beira do placar
        ui_sombra(x, y, w, LANCE_H);
        ui_etiqueta(x, y, w, LANCE_H, J[j].cor);
        icone_aposta(lance_op[j], x + 7, y + LANCE_H / 2 - 1);
        gfx_texto(x + 7 + icone_aposta_w(lance_op[j]) + 5, y - 2, lance_txt[j], J[j].cor, fonte_de(true), false);
    }
}

// A cor de um numero que conta: no pulinho de cada passo, acende dourado
// subindo e vinho descendo (o que ja e dourado acende para o branco).
static uint16_t conta_cor(const contador_t *c, uint16_t base)
{
    if (c->pulo <= 0) return base;
    uint16_t acende = c->sinal > 0 ? (base == C_OURO ? C_BRANCO : C_OURO) : C_VINHO_CLR;
    return gfx_mistura(base, acende, (int)(c->pulo * 75));
}

// O nome do jogador na faixa. Com dois na mesma mesa, o nome de quem esta na
// vez vira uma plaquinha na cor dele (a letra escura gravada), e o do outro
// fica so escrito: da para ver de longe de quem e a vez.
static int txt_nome(int x, int y, int j, bool vez_dele)
{
    if (!(vez_dele && modo == M_DOIS)) return gfx_texto(x, y, J[j].nome, J[j].cor, 1, true);
    int w = gfx_largura(J[j].nome, 1);
    uint16_t r[4];
    rampa_de(J[j].cor, r);
    int px = x - 5, py = y + 2, pw = w + 10, ph = TXT_H + 1;
    ui_sombra(px, py, pw, ph);
    gfx_rect(px + 1, py + 1, pw - 2, ph - 2, r[2]);
    gfx_rect(px + 2, py + 1, pw - 4, 1, r[3]);                       // a luz na beira de cima
    gfx_rect(px + 1, py + ph - 2, pw - 2, 1, r[1]);                  // e a sombra na de baixo
    ui_contorno(px, py, pw, ph, C_BARRA);
    gfx_texto(x, y, J[j].nome, C_BARRA, 1, false);
    return w;
}

// O laco do Presente, com o no em (x, y): marca o dado que saiu de um.
static void lacinho(int x, int y)
{
    gfx_rect(x - 6, y - 3, 5, 5, C_LATAO_ESC);                // as alcas, com a borda escura
    gfx_rect(x + 2, y - 3, 5, 5, C_LATAO_ESC);
    gfx_rect(x - 5, y - 2, 3, 3, C_OURO);
    gfx_rect(x + 3, y - 2, 3, 3, C_OURO);
    gfx_rect(x - 3, y + 2, 2, 3, C_OURO);                     // as pontas
    gfx_rect(x + 2, y + 2, 2, 3, C_OURO);
    gfx_rect(x - 1, y - 2, 3, 4, C_AMARELO);                  // o no
}
// O Presente abrindo no lance (q de 0 a 1): no comeco ainda e a caixa;
// depois o papel rasga em pedacos que voam e caem, e o laco sobe.
#define PRESENTE_ABRE 0.62f
#define PRESENTE_RASGA 0.24f                 // ate aqui, a caixa fechada
static void presente_abre(float x, float y, float q)
{
    if (q < PRESENTE_RASGA || q >= 1) return;
    float s = (q - PRESENTE_RASGA) / (1 - PRESENTE_RASGA);
    if (s < 0.25f)                                           // o estalo da caixa abrindo
        for (int a = 0; a < 24; a++) {
            float an = a * 0.2618f, rr = R_DADO + 2 + s * 40;
            gfx_rect((int)(x + cosf(an) * rr), (int)(y + sinf(an) * rr), 2, 2, gfx_mistura(C_AMARELO, C_FELTRO, (int)(s * 280)));
        }
    for (int i = 0; i < 16; i++) {
        float an = i * 0.3927f + 0.2f, vel = 34 + (i * 37) % 30, d = R_DADO * 0.8f + vel * s * 1.2f;
        int px = (int)(x + cosf(an) * d), py = (int)(y + sinf(an) * d * 0.85f - 8 * s + 40 * s * s);
        uint16_t c = i % 5 == 4 ? C_OURO : (i % 2 ? C_VERMELHO : C_VINHO_CLR);
        int w = 3 + i % 2, h = 2 + (i + 1) % 2;
        if ((int)(s * 20 + i) % 4 == 0) { int t = w; w = h; h = t; }        // o papel girando
        gfx_rect(px, py, w, h, gfx_mistura(c, C_FELTRO, (int)(s * 75)));
    }
    if (s < 0.8f) lacinho((int)x, (int)(y - R_DADO - 4 - s * 34));
}
// ---- O pouso -------------------------------------------------------------
// Quando o dado deita, o feltro levanta poeira: um anel que clareia o feltro
// um tom (pontilhado), abre em volta de onde ele bateu e some. Fica no lugar
// mesmo quando o dado ja foi para a fila.
#define POEIRA_T 0.42f
#define NEVOA_T  0.85f               // a nevoa do Vampiro fica mais
#define POEIRA_N 8
// tipo: o toque do acabamento por cima do anel (PO_*); cor: o tom
// claro do corpo (fiapos, migalhas); anel: a forca do anel de sempre (0: sem
// anel, as faiscas); (dx, dy): para onde ele rolava (o rastro do gelo).
static struct { float x, y, t; uint8_t tipo; uint16_t cor; float anel, dx, dy; } poeira[POEIRA_N];
static int feltro_idx(uint16_t c);           // catalogo.inc
static void poeira_solta_ac(float x, float y, int tipo, uint16_t cor, float anel, float dx, float dy)
{
    int k = 0;
    for (int i = 1; i < POEIRA_N; i++) if (poeira[i].t <= 0 || poeira[i].t > poeira[k].t) k = i;   // a mais velha
    poeira[k].x = x; poeira[k].y = y; poeira[k].t = 0.001f; poeira[k].tipo = (uint8_t)tipo; poeira[k].cor = cor;
    poeira[k].anel = anel; poeira[k].dx = dx; poeira[k].dy = dy;
}
static void poeira_solta(float x, float y) { poeira_solta_ac(x, y, PO_POEIRA, 0, 1, 0, 0); }
// O estouro do Papel Bomba: um clarao, o anel de fogo que abre, a fumaca
// subindo e os pedacos do papel queimado, onde o dado estava quando o papel
// explodiu (ele sai voando dali). A mesa treme e o feltro levanta poeira.
#define ESTOURO_T 0.6f
static struct { float x, y, t; } estouro_fx;
static void treme(float px, float dur);      // hora.inc
static void estoura(float x, float y)
{
    estouro_fx.x = x; estouro_fx.y = y; estouro_fx.t = 0.001f;
    poeira_solta(x, y);
    treme(3, 0.25f);
}
// Um disco pontilhado (fumaca, brilho): so os pixels onde o Bayer passa da
// densidade, e so dentro do feltro (nao sobe na borda de madeira).
static void disco_pontilhado(int cx, int cy, int r, uint16_t c, float dens)
{
    for (int y = cy - r; y <= cy + r; y++)
        for (int x = cx - r; x <= cx + r; x++)
            if ((x - cx) * (x - cx) + (y - cy) * (y - cy) <= r * r && bayer(x, y) < dens
                && x >= MESA_X0 && x < MESA_X1 && y >= MESA_Y0 && y < MESA_Y1) gfx_pixel(x, y, c);
}
// A explosao em (cx, cy), q de 0 a 1: o clarao, a fumaca subindo e as brasas
// e os pedacos de papel voando (o estouro do dado e a Dinamite).
static void explosao_em(int cx, int cy, float q)
{
    if (q < 0.3f) {                                        // o clarao: abre e apaga de fora para dentro
        float s = q / 0.3f;
        disco_pontilhado(cx, cy, (int)(R_DADO + 14 + s * 6), C_BRASA, 0.9f - s * 0.8f);
        disco_pontilhado(cx, cy, (int)(R_DADO + 8 + s * 4), C_FOGO, 1 - s * 0.7f);
        disco_pontilhado(cx, cy, (int)(R_DADO - s * 10), C_AMARELO, 1 - s * 0.6f);
        if (s < 0.5f) disco_pontilhado(cx, cy, (int)(R_DADO - 8 - s * 12), C_BRANCO, 1);
    }
    for (int i = 0; i < 6 && q > 0.12f; i++) {             // a fumaca: bolas que sobem, abrem e somem
        float s = (q - 0.12f) / 0.88f;
        int px = cx - 18 + i * 7 + (int)(sinf(s * 5 + i * 1.7f) * 4), py = cy - 6 - (int)(s * 34) - (i % 3) * 4;
        disco_pontilhado(px, py, 5 + (int)(s * 6), i % 2 ? C_EBANO_B : RGB(96, 88, 80), (1 - s) * 0.85f);
    }
    for (int i = 0; i < 26; i++) {                         // as brasas e os pedacos do papel, voando e caindo
        float an = i * 0.2417f + 0.17f, vel = 38 + (i * 37) % 26;
        float d = R_DADO * 0.5f + q * vel;
        int px = cx + (int)(cosf(an) * d), py = cy + (int)(sinf(an) * d * 0.8f) + (int)(q * q * 30);
        if ((q > 0.65f && i % 2) || px < MESA_X0 || px > MESA_X1 - 3 || py < MESA_Y0 || py > MESA_Y1 - 3) continue;
        if (i % 3 == 2) {                                  // papel queimando: claro, depois cinza
            gfx_rect(px, py, 3, 2, C_BARRA);
            gfx_rect(px, py, 2, 1, q < 0.45f ? C_MARFIM_S : C_CINZA);
        } else {
            int b = q < 0.4f ? 3 : 2;
            gfx_rect(px, py, b, b, q < 0.25f ? C_AMARELO : q < 0.55f ? C_FOGO : C_BRASA);
        }
    }
}
static void desenha_estouro(void)
{
    if (estouro_fx.t <= 0) return;
    explosao_em((int)estouro_fx.x, (int)estouro_fx.y, estouro_fx.t / ESTOURO_T);
}
static void poeira_passo(float dt)
{
    for (int i = 0; i < POEIRA_N; i++)
        if (poeira[i].t > 0 && (poeira[i].t += dt) > (poeira[i].tipo == PO_NEVOA ? NEVOA_T : POEIRA_T)) poeira[i].t = 0;
    if (estouro_fx.t > 0 && (estouro_fx.t += dt) > ESTOURO_T) estouro_fx.t = 0;
    for (int i = 0; i < SULCO_N; i++) if (sulco[i].t > 0 && (sulco[i].t += dt) > SULCO_T) sulco[i].t = 0;
    for (int i = 0; i < FIAPO_N; i++) if (fiapo_r[i].t > 0 && (fiapo_r[i].t += dt) > FIAPO_T) fiapo_r[i].t = 0;
    for (int i = 0; i < n_voo; i++) if (voo[i].t_assenta > 0 && voo[i].t_assenta < 9) voo[i].t_assenta += dt;
}
// O toque do pouso de cada acabamento, por cima do anel de
// sempre: o vidro cintila, o gelo deixa o rastro e solta graos, o macio uns
// fiapos, o seco umas migalhas, a louca um brilho, a noite estrelas; o metal
// solta faiscas nas batidas fortes (sem anel); o papel e os graos, nada.
static uint32_t pouso_sorte(int i, int k) { return hash2((int)poeira[i].x * 7 + k * 131, (int)poeira[i].y * 13 + k * 71); }
#define NO_FELTRO(x, y) ((x) > MESA_X0 && (x) < MESA_X1 - 1 && (y) > MESA_Y0 && (y) < MESA_Y1 - 1)
// O rastro no feltro atras do dado (o feltro dois tons acima, pontilhado),
// da beira de fora do dado ate comp px, apagando para tras, com a forca
// dada: o gelo deixa uma faixa molhada; o Treno, os dois trilhos dos patins.
static void rastro(float x, float y, float dx, float dy, float comp, float forca, bool patins)
{
    uint16_t *fb = display_fb();
    if (dx == 0 && dy == 0) return;
    float nx = -dy, ny = dx;                            // de lado
    for (int d = 0; d < (int)comp; d++) {
        float dist = R_DADO + 2 + d, dens0 = forca * 0.9f * (1 - d / comp);
        float cx = x - dx * dist, cy = y - dy * dist;
        for (int w = -8; w <= 8; w++) {
            float dens = dens0;
            if (patins) { if (abs(w) != 8) continue; }        // os patins: dois trilhos, 16 px um do outro
            else if (abs(w) > 6) continue;
            else dens *= 0.75f * (1 - fabsf((float)w) / 7);   // a faixa, mais fraca nas beiras
            int qx = (int)lroundf(cx + nx * w), qy = (int)lroundf(cy + ny * w);
            if (!NO_FELTRO(qx, qy) || bayer(qx, qy) >= dens) continue;
            uint16_t *p = &fb[qy * GFX_W + qx];
            int k = feltro_idx(*p);
            if (k >= 0 && k < 5) *p = feltro_tons[k + 2 > 5 ? 5 : k + 2];
        }
    }
}
static void toque_pouso(int i)
{
    uint16_t *fb = display_fb();
    float t = poeira[i].t;
    float px = poeira[i].x, py = poeira[i].y;
    int tp = poeira[i].tipo;
    switch (tp) {
    case PO_CINTILA:                                   // quatro cintilas em volta, uma depois da outra
        for (int k = 0; k < 4; k++) {
            float t0 = k * 0.05f;
            if (t < t0 || t > t0 + 0.10f) continue;
            uint32_t h = pouso_sorte(i, k);
            float an = (h % 628) / 100.0f, d = 22 + h % 7;
            int x = (int)(px + cosf(an) * d), y = (int)(py + sinf(an) * d * 0.8f);
            if (NO_FELTRO(x, y)) estrela4(x, y, t - t0 < 0.05f ? 2 : 1, C_BRANCO, C_CELESTE, C_PRATA);
        }
        break;
    case PO_GELO: {                                    // o rastro que fica e apaga, e os graos de gelo que espirram
        rastro(px, py, poeira[i].dx, poeira[i].dy, 40, 1 - t / POEIRA_T, false);
        if (t > 0.42f) break;
        float q2 = t / 0.42f, e = 1 - (1 - q2) * (1 - q2);
        float ba = atan2f(-poeira[i].dy, -poeira[i].dx);          // a maioria espirra para tras
        bool rumo = poeira[i].dx != 0 || poeira[i].dy != 0;
        for (int k = 0; k < 24; k++) {
            uint32_t h = pouso_sorte(i, k);
            if (q2 > 0.75f && k % 2) continue;                    // no fim, so a metade (vai sumindo)
            float an = rumo && k < 16 ? ba + ((int)(h % 140) - 70) / 57.3f : (h % 628) / 100.0f;
            float d = R_DADO + 4 + e * (12 + h % 18);
            int x = (int)(px + cosf(an) * d), y = (int)(py + R_DADO * 0.2f + sinf(an) * d * 0.8f - sinf(q2 * 3.1416f) * (2 + h % 4));
            uint16_t c = k % 3 == 0 ? C_BRANCO : k % 3 == 1 ? C_CELESTE : C_PRATA;
            int g = k % 2 == 0 && q2 < 0.7f ? 2 : 1;               // os maiores, 2x2, no comeco
            for (int yy = 0; yy < g; yy++)
                for (int xx = 0; xx < g; xx++)
                    if (NO_FELTRO(x + xx, y + yy)) fb[(y + yy) * GFX_W + x + xx] = c;
        }
        break;
    }
    case PO_BIGORNA:                                   // o Ferreiro: faiscas a cada martelada
        for (int h = 0; h < 3; h++) {
            float th = t - h * 0.14f;
            if (th < 0 || th > 0.07f) continue;
            for (int k = 0; k < 7 - 2 * h; k++) {
                uint32_t s = pouso_sorte(i, k + h * 7);
                float an = -0.25f - (s % 265) / 100.0f, d = R_DADO * 0.55f + th * 300;   // um leque para cima
                int x = (int)(px + cosf(an) * d), y = (int)(py + R_DADO * 0.45f + sinf(an) * d * 0.7f);
                if (NO_FELTRO(x, y)) fb[y * GFX_W + x] = k % 2 ? C_AMARELO : C_BRANCO;
                if (th < 0.035f && NO_FELTRO(x + 1, y)) fb[y * GFX_W + x + 1] = C_FOGO;
            }
        }
        break;
    case PO_TERRA: {                                   // o Coveiro: a marca escura onde afundou, que apaga, e uns poucos torroes, baixos e perto
        int cy = (int)(py + R_DADO * 0.55f), rx = (int)(R_DADO + 2);
        float some = 1 - t / POEIRA_T;
        for (int yy = -4; yy <= 4; yy++)
            for (int xx = -rx; xx <= rx; xx++) {
                float e = (float)(xx * xx) / (rx * rx) + yy * yy / 16.0f;
                int x = (int)px + xx, y = cy + yy;
                if (e > 1 || !NO_FELTRO(x, y) || bayer(x, y) >= 0.45f * (1 - e * 0.5f) * some) continue;
                fb[y * GFX_W + x] = C_SOMBRA;
            }
        float q2 = fminf(1, t / 0.24f);
        for (int k = 0; k < 5; k++) {
            uint32_t h = pouso_sorte(i, k);
            if (t > 0.20f + (h % 5) * 0.02f) continue;
            float an = (h % 628) / 100.0f, d = R_DADO * 0.7f + (1 - (1 - q2) * (1 - q2)) * (4 + h % 6);
            float pulo = sinf(fminf(1, q2 * 1.4f) * 3.1416f) * (2 + h % 2);
            int x = (int)(px + cosf(an) * d), y = (int)(py + R_DADO * 0.3f + sinf(an) * d * 0.55f - pulo);
            uint16_t c = k % 3 ? C_TERRA : C_MADEIRA_CLR;
            for (int yy = 0; yy < 2; yy++)
                for (int xx = 0; xx < 2; xx++)
                    if (NO_FELTRO(x + xx, y + yy)) fb[(y + yy) * GFX_W + x + xx] = xx && yy ? C_MADEIRA_ESC : c;
        }
        break;
    }
    case PO_NEVOA: {                                   // o Vampiro: a nevoa roxa baixa, que abre larga, sobe um pouco e some devagar
        float q2 = t / NEVOA_T, some = 1 - q2 * q2;
        for (int k = 0; k < 9; k++) {
            uint32_t h = pouso_sorte(i, k);
            float an = k * 0.6981f + (h % 60) / 100.0f, abre = 1 - (1 - q2) * (1 - q2);
            float d = R_DADO * 0.5f + abre * (26 + h % 14) * (k % 3 ? 1 : 0.6f);
            int x = (int)(px + cosf(an) * d), y = (int)(py + R_DADO * 0.45f + sinf(an) * d * 0.45f - q2 * (4 + h % 5));
            disco_pontilhado(x, y, 6 + (int)(abre * 9), k % 2 ? C_VIOLETA : C_EBANO_B, 0.8f * some);
        }
        break;
    }
    case PO_ATRAI: {                                   // o Buraco Negro: um anel escuro que se fecha nele
        if (t > 0.32f) break;
        float q2 = t / 0.32f, rr = R_DADO + 22 * (1 - q2);
        for (int k = 0; k < 64; k++) {
            float an = k * 0.0982f + q2 * 3;
            int x = (int)(px + cosf(an) * rr), y = (int)(py + R_DADO * 0.2f + sinf(an) * rr * 0.6f);
            if (NO_FELTRO(x, y) && bayer(x, y) < 0.9f - q2 * 0.5f) fb[y * GFX_W + x] = k % 4 ? C_SOMBRA : C_VIOLETA;
        }
        break;
    }
    case PO_TRILHO:                                    // o Treno: os dois trilhos dos patins ficam e apagam
        rastro(px, py, poeira[i].dx, poeira[i].dy, 40, 1 - t / POEIRA_T, true);
        break;
    case PO_FIAPO:                                     // dez fiapos (3 px tortos), no tom mais claro (o Ourico: quase pretos), que caem devagar
    case PO_MIGALHA:                                   // dez migalhas de 2x2, no tom mais claro
        if (t > 0.36f) break;
        for (int k = 0; k < 10; k++) {
            uint32_t h = pouso_sorte(i, k);
            if (t > 0.22f + (h % 8) * 0.018f) continue;                 // somem um a um
            float q2 = fminf(1, t / 0.2f), an = (h % 628) / 100.0f;
            float d = R_DADO + 4 + (1 - (1 - q2) * (1 - q2)) * (10 + h % 12);   // saem da beira do dado e caem fora dele e da sombra
            int x = (int)(px + cosf(an) * d), y = (int)(py + R_DADO * 0.3f + sinf(an) * d * 0.6f + (tp == PO_FIAPO ? t * 10 : 0));
            uint16_t c = poeira[i].cor;
            if (tp == PO_FIAPO) {                      // o fio: dois pixels e um terceiro descendo
                int sx = h & 1 ? 1 : -1;
                if (NO_FELTRO(x, y)) fb[y * GFX_W + x] = c;
                if (NO_FELTRO(x + sx, y)) fb[y * GFX_W + x + sx] = c;
                if (NO_FELTRO(x + 2 * sx, y + 1)) fb[(y + 1) * GFX_W + x + 2 * sx] = c;
            } else {
                for (int yy = 0; yy < 2; yy++)
                    for (int xx = 0; xx < 2; xx++)
                        if (NO_FELTRO(x + xx, y + yy)) fb[(y + yy) * GFX_W + x + xx] = c;
            }
        }
        break;
    case PO_BRILHO:                                    // a louca: um brilho de um instante
        if (t < 0.08f) estrela4((int)(px - R_DADO * 0.45f), (int)(py - R_DADO * 0.5f), t < 0.04f ? 2 : 1, C_BRANCO, C_BRANCO, C_MARFIM);
        break;
    case PO_ESTRELAS:                                  // quatro estrelinhas, uma a cada dois quadros; a ultima maior
        for (int k = 0; k < 4; k++) {
            float t0 = k * 0.034f;
            if (t < t0 || t > t0 + 0.1f) continue;
            uint32_t h = pouso_sorte(i, k);
            float an = (h % 628) / 100.0f, d = 28 + h % 7;
            int x = (int)(px + cosf(an) * d), y = (int)(py + sinf(an) * d * 0.8f);
            if (!NO_FELTRO(x, y)) continue;
            if (k == 3) estrela4(x, y, 2, C_BRANCO, C_AMARELO, C_OURO);
            else fb[y * GFX_W + x] = k % 2 ? C_BRANCO : C_AMARELO;
        }
        break;
    case PO_FAISCA:                                    // o metal batendo forte: tres faiscas que saltam do ponto, por 3 quadros
        if (t > 0.05f) break;
        for (int k = 0; k < 3; k++) {
            uint32_t h = pouso_sorte(i, k);
            float an = (h % 628) / 100.0f, d = 2 + t * 90;
            int x = (int)(px + cosf(an) * d), y = (int)(py + sinf(an) * d);
            if (NO_FELTRO(x, y)) fb[y * GFX_W + x] = k ? C_AMARELO : C_BRANCO;
        }
        break;
    default:
        break;
    }
}
// O anel de poeira de sempre (forca 1: o de hoje): clareia o feltro um tom
// (pontilhado), abre em volta de onde o dado bateu e some; q vai de 0 a 1.
// raio0 e abre: onde comeca e quanto abre (a pedra: menor e mais rapido).
static void anel_poeira(float px, float py, float q, float forca, float raio0, float abre, int graos)
{
    uint16_t *fb = display_fb();
    float e = 1 - (1 - q) * (1 - q) * (1 - q);              // abre rapido e devagara
    float rx = raio0 + e * abre, ry = rx * 0.55f, larg = 7 - 5 * q;   // o anel, achatado como o chao
    float forte = (1 - q) * 1.5f * forca;
    int cx = (int)px, cy = (int)(py + R_DADO * 0.45f);
    for (int y = (int)(cy - ry - larg); y <= (int)(cy + ry + larg); y++) {
        if (y < MESA_Y0 || y >= MESA_Y1) continue;
        float dy = (y - cy) / ry;
        for (int x = (int)(cx - rx - larg); x <= (int)(cx + rx + larg); x++) {
            if (x < MESA_X0 || x >= MESA_X1) continue;
            float dx = (x - cx) / rx, d = sqrtf(dx * dx + dy * dy) * rx;   // ~ a distancia, em px no eixo x
            float fora = fabsf(d - rx) / larg;                             // 0 no meio do anel
            if (fora >= 1) continue;
            float dens = (1 - fora) * forte;
            if (bayer(x, y) >= dens) continue;
            uint16_t *p = &fb[y * GFX_W + x];
            int k = feltro_idx(*p);
            int k2 = k + (dens > 0.6f ? 2 : 1);              // forte: dois tons acima
            if (k >= 0 && k < 5) *p = feltro_tons[k2 > 5 ? 5 : k2];
        }
    }
    for (int g = 0; g < graos; g++) {                       // uns graos que espirram para fora
        float a = g * 0.898f + px * 0.03f, d = rx + 4 + e * 10;
        int gx = (int)(cx + cosf(a) * d), gy = (int)(cy + sinf(a) * d * 0.55f - sinf(q * 3.1416f) * 5);
        if (q < 0.7f && gx > MESA_X0 && gx < MESA_X1 - 2 && gy > MESA_Y0 && gy < MESA_Y1 - 2)
            gfx_rect(gx, gy, q < 0.35f ? 2 : 1, q < 0.35f ? 2 : 1, feltro_tons[5]);
    }
}
// O sulco da Ancora: o feltro afundado -- o fundo dois tons abaixo, a parede
// do lado da luz (em cima, a esquerda) na sombra, a do outro lado pegando
// luz -- inteiro por um tempo e depois apagando aos poucos; e os fiapos do
// Ourico, caindo e sumindo.
static void sulco_desenha(void)
{
    uint16_t *fb = display_fb();
    for (int i = 0; i < SULCO_N; i++) {
        if (sulco[i].t <= 0) continue;
        float f = fminf(1, (1 - sulco[i].t / SULCO_T) * 2.2f);
        float nx = -sulco[i].dy, ny = sulco[i].dx;                   // atravessando o sulco
        float lado_luz = nx + ny > 0 ? -1 : 1;                       // o lado (de n) que fica em cima, a esquerda
        int cx = (int)sulco[i].x, cy = (int)sulco[i].y;
        for (int yy = -4; yy <= 4; yy++)
            for (int xx = -4; xx <= 4; xx++) {
                float ao = xx * sulco[i].dx + yy * sulco[i].dy, at = (xx * nx + yy * ny) * lado_luz;
                if (fabsf(ao) > 1.4f || fabsf(at) > 3.4f) continue;
                int x = cx + xx, y = cy + yy;
                if (!NO_FELTRO(x, y) || bayer(x, y) >= f) continue;
                uint16_t *p = &fb[y * GFX_W + x];
                int k = feltro_idx(*p);
                if (k < 0) continue;
                int d = fabsf(at) <= 1.2f ? -2 : at > 0 ? -1 : +1;     // o fundo; a parede na sombra; a parede na luz
                *p = feltro_tons[k + d < 0 ? 0 : k + d > 5 ? 5 : k + d];
            }
    }
    for (int i = 0; i < FIAPO_N; i++) {
        if (fiapo_r[i].t <= 0) continue;
        float q = fiapo_r[i].t / FIAPO_T;
        int x = (int)fiapo_r[i].x, y = (int)(fiapo_r[i].y + q * 3);
        if (bayer(x, y) >= 1 - q * q) continue;
        static const int8_t FX[3][5][2] = {                          // um fiapo enrolado de 5 pixels, de tres jeitos
            { { 0, 0 }, { 1, 0 }, { 2, 1 }, { 2, 2 }, { 3, 2 } },
            { { 0, 0 }, { 0, 1 }, { 1, 2 }, { 2, 2 }, { 3, 1 } },
            { { 0, 2 }, { 1, 1 }, { 2, 1 }, { 3, 0 }, { 4, 0 } } };
        for (int k = 0; k < 5; k++)                                  // com 2 px de grossura, para aparecer no feltro escuro
            for (int e = 0; e < 2; e++) {
                int px = x + FX[fiapo_r[i].forma % 3][k][0], py = y + FX[fiapo_r[i].forma % 3][k][1] + e;
                if (NO_FELTRO(px, py)) gfx_pixel(px, py, fiapo_r[i].cor);
            }
    }
}
static void desenha_poeira(void)
{
    sulco_desenha();
    for (int i = 0; i < POEIRA_N; i++) {
        if (poeira[i].t <= 0) continue;
        int tp = poeira[i].tipo;
        float t = poeira[i].t, a = poeira[i].anel, px = poeira[i].x, py = poeira[i].y;
        if (a > 0) {
            if (tp == PO_AFUNDA) {                             // a pedra e os pesados: o anel cheio, menor e mais rapido
                if (t < 0.2f) anel_poeira(px, py, t / 0.2f, a, R_DADO, 20, 2);
            } else if (tp == PO_FIAPO || tp == PO_MIGALHA || tp == PO_LEVE) {   // o macio, o seco, o papel e os graos: menor e mais curto
                if (t < 0.25f) anel_poeira(px, py, t / 0.25f, a, R_DADO, 22, 2);
            } else if (tp == PO_ECO) {                           // o Eco: o anel e mais dois, cada vez mais fracos
                for (int e = 0; e < 3; e++) {
                    float te = t - e * 0.12f;
                    if (te > 0 && te < 0.18f) anel_poeira(px, py, te / 0.18f, fmaxf(a, 0.8f) * (1 - e * 0.18f), R_DADO + 2 + e * 7, 24 + e * 6, e ? 0 : 3);
                }
            } else if (t < POEIRA_T) {
                anel_poeira(px, py, t / POEIRA_T, a, R_DADO + 2, 28, a >= 0.9f ? 7 : a >= 0.5f ? 3 : 2);
                if (tp == PO_TREMOR && t > 0.08f) anel_poeira(px, py, fminf(1, (t - 0.08f) / POEIRA_T), 0.8f, R_DADO + 8, 28, 0);
            }
        }
        if (tp != PO_POEIRA) toque_pouso(i);
    }
    // O gelo e o Treno, rolando, deixam o rastro atras de si.
    for (int i = 0; i < n_voo; i++) {
            const voo_t *v = &voo[i];
            if (v->parado || v->fantasma || TIPO[v->tipo].lados == 2) continue;
            if (acab_de(v->tipo, v->dono) != AC_GELO && assina_lance(v->tipo, v->dono, v->slot) != AS_DESLIZA) continue;
            float vel = sqrtf(v->vx * v->vx + v->vy * v->vy);
            if (vel > 30) rastro(v->x, v->y, v->dir_x, v->dir_y, 40 * fminf(1, vel / 250), 1, assina_lance(v->tipo, v->dono, v->slot) == AS_DESLIZA);
        }
}
#undef NO_FELTRO
// O que os adesivos do pouso desenham em volta do dado parado: a Nota Dez
// virando, com estrelinhas de ouro em volta; o Papel Bomba, o pavio chiando
// antes de estourar; o Papel Carbono, a folha azul que passa por cima com o
// numero copiado escrito nela e deixa o dado com ele.
static void ad_pouso_efeito(const voo_t *v, float x, float y, float r)
{
    if (!v->etapa || !v->parado) return;
    float te = v->t_etapa;
    if (v->etapa == 1 && v->ad_vira == AD_NOTA_DEZ && te > AD_MOSTRA) {
        float q = fminf(1, (te - AD_MOSTRA) / AD_VIRA);
        for (int i = 0; i < 8; i++) {
            float an = i * 0.785f + q * 2.4f, d = r + 4 + q * 9;
            int px = (int)(x + cosf(an) * d), py = (int)(y + sinf(an) * d);
            int b = (int)(t_relogio * 14 + i) % 3 ? 1 : 2;         // a estrelinha pisca maior
            uint16_t c = i % 2 ? C_AMARELO : C_OURO;
            gfx_rect(px - b, py, 2 * b + 1, 1, c);
            gfx_rect(px, py - b, 1, 2 * b + 1, c);
        }
    }
    if (v->etapa == 2 && v->ad_rola == AD_BOMBA && te < AD_MOSTRA) {    // o pavio chiando
        for (int i = 0; i < 9; i++) {
            float an = te * 9 + i * 0.7f, d = r + 1 + (int)(t_relogio * 30 + i * 3) % 6;
            int px = (int)(x + cosf(an) * d), py = (int)(y + sinf(an) * d), b = i % 3 ? 1 : 2;
            gfx_rect(px, py, b, b, i % 2 ? C_AMARELO : C_FOGO);
        }
    }
    if (v->etapa == 3 && te > AD_MOSTRA) {                 // a folha de carbono passa por cima
        float q = fminf(1, (te - AD_MOSTRA) / AD_COPIA), s = q * q * (3 - 2 * q);
        int w = (int)(r * 1.6f), h = (int)(r * 2.3f);
        int fx = (int)(x - 2.4f * r + s * 4.8f * r) - w / 2, fy = (int)y - h / 2 - 2;
        uint16_t folha = ADESIVO[AD_CARBONO].fundo, beira = ADESIVO[AD_CARBONO].luz;
        disco_pontilhado(fx + w / 2 + 3, fy + h / 2 + 4, w / 2 + 2, C_SOMBRA, 0.5f);
        gfx_rect(fx - 1, fy - 1, w + 2, h + 2, C_BARRA);
        gfx_rect(fx, fy, w, h, folha);
        gfx_rect(fx, fy, w, 1, beira);
        gfx_rect(fx, fy, 1, h, beira);
        for (int l = 0; l < 4; l++) gfx_rect(fx + 3, fy + 4 + l * 5, w - 7 - (l % 2) * 4, 1, C_AZUL);   // as linhas da letra
        for (int c = 0; c < 5; c++) gfx_rect(fx + w - 1 - c, fy + h - 5 + c, c + 1, 1, beira);       // a ponta dobrada
        char n[8];
        snprintf(n, sizeof n, "%d", v->valor_c);
        txt_c(fx + w / 2, fy + h / 2 - 7, n, C_VENTO, true);                                   // o numero que ela copia
    }
}

// O Balao estourando (p: 0..1 do evento), no dado em (x, y): o latex
// esticando ate o limite (os risquinhos tremendo em volta), o estalo (o
// clarao em estrela e o anel) e os pedacos de borracha voando e caindo.
#define BALAO_ESTALO 0.16f
static void balao_estouro(int x, int y, float p)
{
    if (p < BALAO_ESTALO) {
        float q = p / BALAO_ESTALO;
        int rr = R_DADO + 3 + (int)(q * 4), f = (int)(p * 50) % 2;
        for (int i = 0; i < 12; i++) {
            if (i % 2 != f) continue;
            float an = i * 0.5236f + 0.26f;
            gfx_linha(x + (int)lroundf(cosf(an) * rr), y + (int)lroundf(sinf(an) * rr),
                      x + (int)lroundf(cosf(an) * (rr + 3)), y + (int)lroundf(sinf(an) * (rr + 3)), C_MARFIM);
        }
        return;
    }
    float q = (p - BALAO_ESTALO) / (1 - BALAO_ESTALO);
    if (q < 0.14f) {                                      // o clarao: a estrela de raios
        float b = q / 0.14f;
        for (int i = 0; i < 8; i++) {
            float an = i * 0.7854f + 0.39f;
            int d0 = R_DADO + 1 + (int)(b * 6), d1 = R_DADO + 8 + (int)(b * 14);
            gfx_linha_grossa(x + (int)(cosf(an) * d0), y + (int)(sinf(an) * d0), x + (int)(cosf(an) * d1),
                             y + (int)(sinf(an) * d1), i % 2 ? 1 : 2, b < 0.5f ? C_BRANCO : C_AMARELO);
        }
    }
    if (q < 0.40f) anel(x, y, R_DADO + 3 + (int)(q / 0.40f * 26), 1, q < 0.16f ? C_BRANCO : C_MARFIM_S);   // o anel do estalo
    for (int i = 0; i < 11; i++) {                        // os pedacos de borracha, girando e caindo
        float an = i * 0.5712f + 0.35f * sinf(i * 2.1f), vel = 64 + 22 * (i % 3), tt = q * 1.1f;
        float px = x + cosf(an) * (R_DADO * 0.8f + vel * tt);
        float py = y + sinf(an) * R_DADO * 0.8f + (sinf(an) * vel - 46) * tt + 170 * tt * tt;
        if (bayer((int)px, (int)py) < q * q * 1.3f) continue;   // e somem, pontilhados
        bool deitado = ((int)(tt * 14) + i) % 2;         // a tira de latex, ora deitada, ora em pe
        int w = deitado ? 4 : 2, h = deitado ? 2 : 4, X = (int)px - w / 2, Y = (int)py - h / 2;
        gfx_rect(X, Y, w, h, RGB(190, 56, 60));
        gfx_rect(deitado ? X : X + 1, deitado ? Y + 1 : Y, deitado ? w : 1, deitado ? 1 : h, RGB(118, 30, 38));
    }
}

// A pedra do Estilingue: sai dele (o lugar de antes na fila) e vem em arco
// ate o dado que esta rolando (x, y); q de 0 a 1 no voo, e o baque depois.
static void estilingue_pedra(int x0, int y0, float x, float y, float q)
{
    if (q < 1) {
        float s = q * (2 - q);
        int px = x0 + (int)((x - x0) * s), py = y0 + (int)((y - y0) * s) - (int)(sinf(q * 3.1416f) * 22);
        for (int i = 1; i <= 4; i++) {                    // o rastro
            float qa = q - i * 0.06f;
            if (qa < 0) break;
            float sa = qa * (2 - qa);
            int tx = x0 + (int)((x - x0) * sa), ty = y0 + (int)((y - y0) * sa) - (int)(sinf(qa * 3.1416f) * 22);
            if (bayer(tx, ty) < 0.85f - i * 0.15f) gfx_rect(tx - 1, ty - 1, 3, 3, i < 2 ? C_MARFIM : C_MARFIM_S);
        }
        gfx_rect(px - 3, py - 3, 7, 7, C_BARRA);
        gfx_rect(px - 2, py - 2, 5, 5, C_CINZA);
        gfx_rect(px - 2, py - 2, 2, 2, C_BRANCO);
    } else if (q < 1.5f) {                                // o baque: o anel e as lascas
        float b = (q - 1) / 0.5f;
        anel((int)x, (int)y, (int)(R_DADO + 2 + b * 12), 1, b < 0.4f ? C_BRANCO : C_MARFIM_S);
        for (int i = 0; i < 6; i++) {
            float an = i * 1.047f + 0.5f, d = R_DADO + 3 + b * 14;
            gfx_rect((int)(x + cosf(an) * d), (int)(y + sinf(an) * d), 2, 2, i % 2 ? C_OURO : C_AMARELO);
        }
    }
}

// As assinaturas rolando. O Laser: o raio verde atras dele, reto, do tamanho
// do caminho (ate comp px): o miolo claro e o halo pontilhado, apagando para tras.
static void laser_rastro(float x, float y, float dx, float dy, float comp)
{
    if (dx == 0 && dy == 0) return;
    uint16_t *fb = display_fb();
    float nx = -dy, ny = dx;
    for (int d = 0; d < (int)comp; d++) {
        float dist = R_DADO * 0.6f + d, f = 1 - d / comp;
        for (int w = -1; w <= 1; w++) {
            int px = (int)lroundf(x - dx * dist + nx * w), py = (int)lroundf(y - dy * dist + ny * w);
            if (px <= MESA_X0 || px >= MESA_X1 - 1 || py <= MESA_Y0 || py >= MESA_Y1 - 1) continue;
            if (w) { if (bayer(px, py) < f * 0.6f) fb[py * GFX_W + px] = C_VERDE; }
            else if (bayer(px, py) < f + 0.2f) fb[py * GFX_W + px] = f > 0.5f ? C_LASER : C_VERDE;
        }
    }
}
// O Buraco Negro rolando: dois bracos de espiral escura girando em volta dele.
static void espiral_escura(float x, float y, float t, float forca)
{
    uint16_t *fb = display_fb();
    for (int b = 0; b < 2; b++)
        for (int k = 0; k < 40; k++) {
            float q = k / 40.0f, an = b * 3.1416f + q * 5.5f - t * 7, rr = R_DADO + 2 + q * 22;
            int px = (int)(x + cosf(an) * rr), py = (int)(y + R_DADO * 0.2f + sinf(an) * rr * 0.62f);
            if (px <= MESA_X0 || px >= MESA_X1 - 1 || py <= MESA_Y0 || py >= MESA_Y1 - 1) continue;
            for (int w = 0; w < 2; w++)
                if (bayer(px + w, py) < (1.1f - q) * forca) fb[py * GFX_W + px + w] = q < 0.5f ? C_SOMBRA : feltro_tons[1];
        }
}

// A rajada da Ventania (q de 0 a 1): quatro riscos de vento que vem de tras
// do dado e passam por ele, no rumo do vento - a ponta no tom claro do
// feltro, o corpo um tom abaixo e a cauda pontilhada -, acendendo rapido e
// apagando no fim. O dado, desenhado depois, fica por cima.
static void rajada_riscos(float x, float y, float wx, float wy, float q)
{
    if (wx == 0 && wy == 0) return;
    uint16_t *fb = display_fb();
    float nx = -wy, ny = wx, forte = q < 0.12f ? q / 0.12f : q > 0.7f ? (1 - q) / 0.3f : 1;
    static const float LADO[4] = { -13, -4, 6, 15 }, COMP[4] = { 16, 24, 20, 12 }, ATRAS[4] = { 6, 0, 10, 3 };
    for (int k = 0; k < 4; k++) {
        float ponta = -R_DADO - 24 + q * 70 - ATRAS[k];          // a ponta da frente, correndo com o vento
        for (int d = 0; d < (int)COMP[k]; d++) {
            float a = ponta - d, cauda = (float)d / COMP[k];
            int px = (int)lroundf(x + wx * a + nx * LADO[k]), py = (int)lroundf(y + wy * a + ny * LADO[k]);
            if (px <= MESA_X0 || px >= MESA_X1 - 1 || py <= MESA_Y0 || py >= MESA_Y1 - 1) continue;
            if (d > 2 && bayer(px, py) >= forte * (1.1f - cauda)) continue;
            if (d <= 2 && forte < 0.3f) continue;
            fb[py * GFX_W + px] = d <= 2 ? feltro_tons[6] : feltro_tons[5];
        }
    }
}

// O rastro do Piao rodando no lugar (q: 0 quando deita, 1 quando para): os
// arcos de velocidade girando em volta dele - a cabeca clara e a cauda
// apagando -, que somem conforme ele perde forca.
static void piao_rastro(float x, float y, float r, float q, int giros)
{
    float forca = (1 - q) * (1 - q);
    static const uint16_t COR[4] = { C_BRANCO, C_MARFIM, C_MARFIM_S, C_EBANO_B };
    int n = 2 + (giros > 1);
    float d = r + 4 + 3 * q;
    for (int b = 0; b < n; b++) {
        float base = -t_relogio * 15 + b * 6.2832f / n;
        for (int i = 0; i < 14; i++) {
            float an = base + i * 0.075f;
            int px = (int)(x + cosf(an) * d), py = (int)(y + sinf(an) * d * 0.92f);
            int c = (i < 3 ? 0 : i < 7 ? 1 : i < 11 ? 2 : 3) + (forca < 0.45f) + (forca < 0.15f);
            if (c > 3 || (i > 7 && bayer(px, py) > forca * 2.5f)) continue;
            gfx_rect(px, py, 2, 2, COR[c]);
        }
    }
}

// As bonecas da Matrioska saindo, uma a uma e cada uma menor (o d6, o d4 e a
// moeda de dentro): cada uma sai de dentro da anterior (a primeira, do
// dado), rola um instante trocando de numero e pousa em fila ao lado com o
// que tirou; depois de uma pausa, a de onde sai a proxima treme e abre.
// Quando o dado vai para a fila, elas voltam para dentro dele.
static void matrioska_bonecas(const voo_t *v, float x, float y, float r)
{
    int nb = BONECAS_N(v->bonecas);
    if (!nb || v->t_assenta <= 0) return;
    static const uint8_t LADOS[3] = { 6, 4, 2 };
    static const float TAM[3] = { 0.74f, 0.58f, 0.46f };
    int lado = x < GFX_W / 2 ? 1 : -1;
    float volta = fase == F_ARRUMA ? fminf(1, t_fase / 0.24f) : 0;   // voltando para dentro
    if (volta >= 1) return;
    float pos = r + 2, ox = x, oy = y, orr = r;      // de onde sai a proxima: o dado, depois cada boneca
    for (int i = 0; i < nb; i++) {
        float ri = r * TAM[i], fim = x + lado * (pos + ri);
        pos += 2 * ri + 2;
        float t = v->t_assenta - MAT_T0 - i * MAT_CADA;
        float q = t / MAT_POP;
        if (q <= 0) break;                          // as de dentro ainda nao sairam
        float e = fminf(1, q), s = e * e * (3 - 2 * e);
        float bx = ox + (fim - ox) * s, by = oy - sinf(e * 3.1416f) * (12 + 3 * i);
        float rr = ri * (0.6f + 0.4f * s), ang = 0;
        int face = BONECA_V(v->bonecas, i);
        float rola = (t - MAT_POP) / MAT_ROLA;      // rolando no lugar, trocando de numero, ate pousar
        if (q <= 1 || rola < 1) {
            float w = q <= 1 ? 1 : 1 - rola;
            ang = sinf(t * 19) * 0.45f * w;
            int passo = (int)(t * (8 + 22 * w));    // a face troca cada vez mais devagar
            face = 1 + (int)((uint32_t)(passo * 2654435761u + i * 97u) >> 7) % LADOS[i];
            bx += sinf(t * 31) * 1.5f * w;
        } else {
            float p = rola - 1;                      // o pulinho de quem pousa
            rr *= 1 + 0.14f * expf(-p * 4) * sinf(p * 9);
        }
        // A de onde sai a proxima treme antes de abrir (a do dado, em mesa.inc).
        float ate = v->t_assenta - MAT_T0 - (i + 1) * MAT_CADA;
        if (i + 1 < nb && ate > -MAT_TREME && ate <= 0) bx += ((int)(v->t_assenta * 40) % 2 ? 1.5f : -1.5f);
        if (volta > 0) {                            // entrando de novo, por baixo dela
            float k = volta * (2 - volta);
            bx += (x - bx) * k;
            by += (y - by) * k;
            rr *= 1 - 0.6f * k;
        }
        if (q < 0.35f) anel((int)ox, (int)(oy - orr * 0.2f), (int)(orr * (0.5f + q * 1.6f)), 1, q < 0.18f ? C_BRANCO : C_MARFIM_S);
        boneca_lados = LADOS[i];
        desenha_dado(bx, by, rr, D_MATRIOSKA, v->dono, ang, face, 2, false);
        boneca_lados = 0;
        ox = fim; oy = y; orr = ri;
    }
}

static void casca_no_lance(bool cima);
static void desenha_lance(void)
{
    desenha_poeira();
    desenha_estouro();
    casca_no_lance(false);                   // a Casca do oponente no feltro, embaixo do dado que escorrega
    for (int i = n_voo - 1; i >= 0; i--) {
        voo_t *v = &voo[i];
        float r = R_DADO + (v->pouso > 0 ? v->pouso * 16 : 0);
        if (hora && !v->fantasma) {              // a hora da verdade: a camera chega perto
            float z = t_hora;
            if (fase == F_ARRUMA) z *= 1 - fminf(1, fmaxf(0, t_fase - junta_t()) / 0.45f);
            r *= 1 + 0.22f * z;
        }
        bool descartado = false;
        float ex = v->x, ey = v->y;              // onde ele e desenhado
        int mostra = v->parado ? v->valor : v->face;
        face_escondida = v->tipo == D_OCULTO;     // o Oculto rola e pousa virado
        // O lance menor do Viciado: riscado e encolhendo enquanto o maior
        // vai para a fila. O Reves do Sorte/Reves desliza para baixo da
        // Sorte e os dois viram um dado so, com o valor final.
        if (v->tipo == D_SORTE_REVES) sr_lado = v->fantasma ? 2 : 1;
        if (!v->fantasma && v->tipo == D_SORTE_REVES && n_voo > 1 && fase == F_ARRUMA && t_fase >= SR_JUNTA) {
            sr_lado = 0;
            mostra = v->valor - voo[1].valor;
            float pop = 1 - (t_fase - SR_JUNTA) / 0.15f;
            if (pop > 0) r *= 1 + 0.15f * pop;
        }
        if (v->fantasma && fase == F_ARRUMA) {
            float q = t_fase / (v->tipo == D_SORTE_REVES ? SR_JUNTA : 0.45f);
            q = q > 1 ? 1 : q;
            if (v->tipo == D_SORTE_REVES) {
                float s = q * q * (3 - 2 * q);
                ex = v->ox + (voo[0].x - v->ox) * s;
                ey = v->oy + (voo[0].y - v->oy) * s;
                r = R_DADO * (1 - q * 0.3f);
                if (q >= 1) { sr_lado = 0; continue; }
            } else {
                r = R_DADO * (1 - q * 0.4f);
                descartado = true;
            }
        }
        // Rolando: quica, e a sombra se afasta quando ele esta no alto.
        sombra_alt = 0;
        int as = TIPO[v->tipo].lados == 2 ? AS_NADA : assina_lance(v->tipo, v->dono, v->slot);
        if (!v->parado) {
            float vel = sqrtf(v->vx * v->vx + v->vy * v->vy);
            float pulo = 1, freq = 0.9f;                 // o pulinho do acabamento e da assinatura
            if (TIPO[v->tipo].lados != 2) {
                pulo = ACAB[acab_de(v->tipo, v->dono)].pulo;
                if (as == AS_PESADO) pulo *= 0.4f;
                else if (as == AS_DESLIZA) pulo = 0;
                else if (as == AS_FLUTUA) { pulo *= 0.6f; freq *= 0.5f; }
                else if (as == AS_FURIA) pulo *= 1.5f;
                else if (as == AS_GALOPE || as == AS_RETA) pulo *= 0.3f;
                else if (as == AS_ANDA) pulo = 0;
            }
            float h = fabsf(sinf(v->giro * freq)) * fminf(1, vel / 420);
            r *= 1 + 0.16f * h * pulo;
            sombra_alt = h * 7 * pulo;
            if (as == AS_FLUTUA) {                      // flutua: bem no alto, balancando devagar, e a sombra longe (desce quando perde a forca)
                float b = sinf(t_fase * 5.5f + i), sobe = fminf(1, t_fase / 0.22f) * fminf(1, vel / 150);
                ey -= (10 + 3 * b) * sobe;
                r *= 1 + 0.05f * sobe;                  // mais perto de quem olha
                sombra_alt += (17 + 3 * b) * sobe;
            }
            if (as == AS_FURIA && t_fase < 0.3f)        // a Furia: segura tremendo e sai no tranco
                ex += (t_fase < 0.12f ? 2.5f : 2 * (1 - t_fase / 0.3f)) * sinf(t_fase * 95);
            if (as == AS_RAJADA && !v->fantasma && v->t_voa >= RAJADA_T0 && v->t_voa < RAJADA_T1)
                rajada_riscos(ex, ey, v->vento_x, v->vento_y, (v->t_voa - RAJADA_T0) / (RAJADA_T1 - RAJADA_T0));
            // As outras assinaturas, rolando.
            if (as == AS_GALOPE && v->andou < 3 * GALOPE_L) {         // a Rena: ate tres saltos longos, cada vez mais baixos quando perde a forca (pousa no chao, sem cair do alto)
                float sl = fabsf(sinf(3.1416f * v->andou / GALOPE_L)) * fminf(1, vel / 110);
                ey -= sl * 11; r *= 1 + 0.08f * sl; sombra_alt = sl * 12;
            }
            if (as == AS_SEM_SOMBRA) ey += sinf(t_fase * 55) * 1.2f * fminf(1, vel / 150);   // o Vampiro: bate as asas, baixo
            if (as == AS_ANDA) {                                         // a Viuva Negra: anda, um passinho de cada vez
                float p = v->andou * 0.42f;
                ey -= fabsf(sinf(p)) * 1.4f * fminf(1, vel / 80);
                ex += sinf(p * 0.5f) * 0.8f * fminf(1, vel / 80);
            }
            if (as == AS_RETA && !v->fantasma) laser_rastro(ex, ey, v->dir_x, v->dir_y, fminf(v->andou, 90));
            if (as == AS_ATRAI && !v->fantasma) espiral_escura(ex, ey, t_fase, fminf(1, vel / 120));
        }
        // O Presente no comeco do lance: ainda a caixa embrulhada, que rasga.
        bool abre = !v->fantasma && fase == F_ROLANDO && v->slot < N_FILA && F[v->dono].presente[v->slot]
                    && t_fase < PRESENTE_ABRE;
        bool caixa = abre && t_fase < PRESENTE_ABRE * PRESENTE_RASGA;
        if (TIPO[v->tipo].lados == 2 && !v->parado && !descartado && !caixa) {
            float c = cosf(v->giro * 1.6f);            // moeda gira no ar
            int lado = c >= 0 ? v->face : 3 - v->face;
            if (!v->fantasma) {                        // o adesivo do lado que esta a vista, aceso, como nos dados
                int a = ad_no_lado(peca_fila(v->dono, v->slot), lado);
                if (a) { ad_face = a; ad_face_aceso = true; }
            }
            face_curinga = v->tipo == D_FICHA_CORINGA;   // a Ficha Coringa gira com o curinga dos dois lados
            moeda_girando_arte(v->x, v->y, r, v->tipo, v->dono, c, lado);
            face_curinga = false;
            if (v->t_lampejo >= 0 && acab_d2(v->tipo) == AC_METAL) {   // a moeda de metal girando: o lampejo quando a face passa pela luz
                float dt_l = t_fase - v->t_lampejo;
                if (dt_l >= 0 && dt_l < 0.09f)
                    estrela4((int)(v->x - r * 0.2f * fabsf(c)), (int)(v->y - r * 0.6f), dt_l < 0.045f ? 3 : 2, C_BRANCO, C_BRANCO, C_PRATA);
            }
            if (abre) presente_abre(v->x, v->y, t_fase / PRESENTE_ABRE);
            sombra_alt = 0;
            continue;
        }
        // Na tela inicial, depois de assentar, os dados flutuam de leve (o
        // balanco entra devagar, sem pulo), e a sombra acompanha.
        // Quando o cursor do menu anda, chacoalham: pulinhos, um tremor de
        // lado e um giro curto, que se acalmam em menos de um segundo.
        float bob = 0, dx = 0, ang = v->giro;
        if (fase == F_ABERTURA && abertura_pronta && v->parado) {
            float entra = fminf(1, t_fase / 0.8f);
            float alto = (1 + sinf(t_fase * 2.2f + i * 1.9f)) * 3 * entra;   // 0..6 px
            float s = sacode * sacode;
            alto += s * 11 * fabsf(sinf(t_fase * 15 + i * 1.3f));
            dx = s * 3 * sinf(t_fase * 29 + i * 2.1f);
            ang += s * 0.32f * sinf(t_fase * 18 + i * 1.7f);
            bob = -alto;
            sombra_alt = alto * 0.6f;
        }
        // O pouso dos dados da quarta leva (pouso_pronto): o Piao que girou de
        // novo roda no lugar, com o rastro em espiral, e deita; a Gelatina
        // balanca, achatando e esticando (a que quicou da um pulinho e balanca
        // de novo).
        float estx = 1, esty = 1;
        if (as == AS_GELEIA && !v->parado && !descartado && v->t_bate > 0 && v->t_bate < 0.35f) {   // a Gelatina batendo: achata contra a borda e treme
            float w = 0.30f * expf(-v->t_bate * 11) * cosf(v->t_bate * 42);
            if (v->eixo_bate == 0) { estx = 1 - w; esty = 1 + w * 0.8f; }
            else { estx = 1 + w * 0.8f; esty = 1 - w; }
        }
        bool pouso_novo = !v->fantasma && !descartado && v->parado && v->t_assenta > 0 && fase != F_ABERTURA;
        if (pouso_novo && as == AS_TAMBOR && v->t_assenta < 0.09f)    // o Revolver trava: o tambor encaixa no lugar
            ang -= (1 - v->t_assenta / 0.09f) * 0.5236f;
        if (pouso_novo && acab_de(v->tipo, v->dono) == AC_BORRACHA && v->tipo != D_GELATINA
            && TIPO[v->tipo].lados != 4 && v->t_assenta < 0.085f) {   // a borracha achata e estica
            if (v->t_assenta < 0.05f) { estx = 1.08f; esty = 0.92f; }
            else { estx = 0.96f; esty = 1.04f; }
        }
        if (pouso_novo && as == AS_TOMBA && v->t_assenta < 0.28f) {     // o Viciado balanca e tomba para o lado pesado
            float q = v->t_assenta / 0.28f;
            ang += 0.22f * sinf(q * 12.566f) * (1 - q);
            dx += 3 * sinf(q * 3.1416f);
        }
        // As assinaturas com pouso proprio.
        if (pouso_novo && as == AS_OCO && v->t_assenta > 0.30f && v->t_assenta < 0.52f) {   // o Cavalo: batem por dentro, duas vezes
            float t = v->t_assenta;
            if (t < 0.37f || t > 0.45f) { dx += ((int)(t * 120) & 1) ? 2 : -2; bob -= 1.5f; }
        }
        if (pouso_novo && as == AS_BIGORNA && v->t_assenta < 0.42f) {   // o Ferreiro: tres marteladas, cada uma mais baixa
            static const float ALT[3] = { 7, 4.5f, 2.5f };
            int k = (int)(v->t_assenta / 0.14f);
            float q = v->t_assenta / 0.14f - k, a = sinf(q * 3.1416f) * ALT[k > 2 ? 2 : k];
            bob -= a; sombra_alt = a;
        }
        if (pouso_novo && as == AS_ENTERRA) {                      // o Coveiro: afunda um pouco no feltro
            float e = fminf(1, v->t_assenta / 0.15f);
            e = 1 - (1 - e) * (1 - e);
            bob += 2.5f * e; r *= 1 - 0.07f * e;
        }
        if (v->estilingue && !v->fantasma && !descartado && v->slot > 0 && fase == F_ROLANDO && t_fase < 0.45f)
            estilingue_pedra(SLOT_X(v->slot - 1), zona(v->dono), ex, ey, t_fase / 0.30f);
        if (pouso_novo && v->tipo == D_PIAO && v->giros && v->t_assenta < PIAO_RODA) {
            float q = v->t_assenta / PIAO_RODA, s = (1 - q) * (1 - q);
            piao_rastro(ex, ey, r, q, v->giros);
            ang += s * s * (6 + 3 * v->giros);
            dx += sinf(v->t_assenta * 42) * 1.6f * s;       // a ponta tremendo
            if (q < 0.82f) mostra = 1 + (int)(v->t_assenta * 24 + v->slot * 3) % TIPO[v->tipo].lados;
        }
        // A Matrioska aberta mostra o que ela mesma tirou (as bonecas, o
        // delas); quando elas voltam para dentro, a soma.
        if (pouso_novo && v->tipo == D_MATRIOSKA && BONECAS_N(v->bonecas) && !(fase == F_ARRUMA && t_fase > 0.14f)) {
            int dentro = 0;
            for (int b = 0; b < BONECAS_N(v->bonecas); b++) dentro += BONECA_V(v->bonecas, b);
            if (v->valor - dentro >= 1) mostra = v->valor - dentro;
            float ate = v->t_assenta - MAT_T0;          // treme antes de abrir
            if (ate > -MAT_TREME && ate <= 0) dx += (int)(v->t_assenta * 40) % 2 ? 1.5f : -1.5f;
        }
        if (pouso_novo && v->tipo == D_GELATINA && v->t_assenta < 1.3f) {
            float t = v->t_assenta, a = 0.13f;
            if (v->quicou) {
                a = 0.2f;
                if (t >= GEL_PULO_0 && t < GEL_PULO_1) {
                    float q = sinf((t - GEL_PULO_0) / (GEL_PULO_1 - GEL_PULO_0) * 3.1416f);
                    bob -= q * 13;                       // o pulinho: esticada no ar
                    sombra_alt = q * 7;
                    estx = 1 - 0.08f * q;
                    esty = 1 + 0.12f * q;
                    a = 0;
                } else if (t >= GEL_PULO_1) {
                    t -= GEL_PULO_1;                     // e balanca de novo
                    a = 0.16f;
                }
            }
            if (a > 0) {
                float w = a * expf(-t * 5.0f) * sinf(t * 30);
                estx = 1 + w;
                esty = 1 - w;
            }
        }
        // O Piao girando de novo no lugar, com o rastro, e a Gelatina quicando
        // no lugar: a re-rolagem de verdade (ad_etapa_passo, etapa 5), com a
        // face trocando ate deitar no lance seguinte.
        bool rerolando = !v->fantasma && !descartado && v->parado && v->etapa == 5 && v->t_etapa >= RE_MOSTRA;
        if (rerolando) {
            int lados = TIPO[v->tipo].lados;
            if (v->tipo == D_PIAO) {
                float q = fminf(1, (v->t_etapa - RE_MOSTRA) / RE_GIRO), s = 1 - q;
                piao_rastro(ex, ey, r, q, 2);
                ang += s * s * s * 14;
                dx += sinf(v->t_etapa * 42) * 1.6f * s;
                if (q < 0.85f) mostra = 1 + (int)(v->t_etapa * (10 + 20 * s) + v->slot * 3) % lados;
            } else {
                float q = fminf(1, (v->t_etapa - RE_MOSTRA) / RE_QUIQUE), h = sinf(q * 3.1416f);
                bob -= h * 16;
                sombra_alt = h * 8;
                estx = 1 - 0.08f * h;
                esty = 1 + 0.12f * h;
                ang += h * 0.6f;
                if (q < 0.8f) mostra = 1 + (int)(v->t_etapa * 22 + v->slot * 3) % lados;
            }
        }
        // Os adesivos: rolando, a etiqueta aparece (acesa) cada vez que passa
        // pelo lado dela; parado, a do lado de cima, acesa enquanto age (o
        // Avesso pula e vira; o Reflexivo pisca e sai rolando).
        if (!v->fantasma && !descartado) {
            const peca_t *pc = peca_fila(v->dono, v->slot);
            bool fixo_l = v->parado && !rerolando;
            int t = v->tipo, lv = fixo_l ? v->lado : (mostra >= ad_lado_min(t) && mostra <= ad_lado_max(t) ? mostra : 0);
            int a = ad_no_lado(pc, lv);
            if (a) {
                ad_face = a;
                ad_face_aceso = !fixo_l || (v->etapa && (int)(v->t_etapa * 12) % 2 == 0);
            }
            // O Remendo (e o vizinho da Moldura); com a Prensa do dono, o lado 1 mostra o 3.
            if (!fixo_l && lv) mostra += remenda_de(v->dono, t, pc, lv) - lv;
            if (v->etapa == 1 && v->t_etapa > AD_MOSTRA) {    // o Avesso: pula girando meia volta
                float q = fminf(1, (v->t_etapa - AD_MOSTRA) / AD_VIRA), s = sinf(q * 3.1416f);
                bob -= s * 14;
                ang += q * 3.1416f;
                r *= 1 + 0.15f * s;
                sombra_alt = s * 8;
            }
        }
        int tv = caixa ? D_PRESENTE : v->tipo;
        if (caixa && mostra > 6) mostra = (mostra - 1) % 6 + 1;   // a caixa e um d6
        // No ar, o dado mostra o que guarda (a carga, os patinhos, as balas -
        // a do Revolver ja com a bala deste lance), como na mao e na mesa.
        marca_nivel = v->slot < N_FILA ? F[v->dono].fixo[v->slot] : -1;
        bala_lancada = v->tipo == D_REVOLVER;
        // No pouso, o numero aparece com um pulo.
        num_cresce = !v->fantasma && v->t_assenta > 0.03f && v->t_assenta < 0.11f && mostra < 10
                     && TIPO[tv].lados != 4;                   // no triangulo o numero grande nao cabe
        face_curinga = tv == D_FICHA_CORINGA;                  // o curinga ate o fim da rodada
        if (tv == D_DIGITAL) digital_q = -1;                   // o visor so acende na sequencia
        bool bonecas = !v->fantasma && !descartado && BONECAS_N(v->bonecas);
        if (bonecas && fase == F_ARRUMA) matrioska_bonecas(v, ex + dx, ey + bob, r);   // voltando: por baixo
        if (!v->parado && !descartado) {                              // rolando, o reflexo vai e volta pela face, no passo do caminho
            acab_varre = fminf(1, sqrtf(v->vx * v->vx + v->vy * v->vy) / 250);
            acab_fase = tri(v->andou / 40);
        }
        sem_sombra = !descartado && (as == AS_SEM_SOMBRA || as == AS_ATRAI);
        if (estx != 1 || esty != 1) dado_esticado(ex + dx, ey + bob, r, tv, v->dono, ang, mostra, estx, esty);
        else desenha_dado(ex + dx, ey + bob, r, tv, v->dono, ang, mostra, 2, descartado);
        sem_sombra = false;
        acab_varre = acab_fase = 0;
        if (!v->parado && v->t_lampejo >= 0) {                       // o lampejo enquanto gira: por 4 ou 5 quadros
            int lp = ACAB[acab_de(v->tipo, v->dono)].lampejo;
            float dt_l = t_fase - v->t_lampejo;
            int lx = (int)(ex + dx - r * 0.2f), ly = (int)(ey + bob - r * 0.75f);
            if (lp == LP_BRILHO && dt_l >= 0 && dt_l < 0.07f)
                estrela4(lx, ly, dt_l < 0.035f ? 2 : 1, C_BRANCO, C_BRANCO, C_MARFIM);
            else if (lp == LP_ESTRELA && dt_l >= 0 && dt_l < 0.09f) {
                bool noite = acab_de(v->tipo, v->dono) == AC_NOITE;
                estrela4(lx, ly, dt_l < 0.045f ? 3 : 2, C_BRANCO, noite ? C_AMARELO : C_BRANCO, noite ? C_OURO : C_PRATA);
            }
        }
        if (bonecas && fase != F_ARRUMA) matrioska_bonecas(v, ex + dx, ey + bob, r);
        if (v->estilingue && pouso_novo && v->t_assenta < 0.55f) {   // saiu no maximo: o ouro acende no pouso
            float b = v->t_assenta / 0.55f;
            anel((int)(ex + dx), (int)(ey + bob), (int)(r + 3 + b * 6), 1, b < 0.5f ? C_AMARELO : C_OURO);
            estrela4((int)(ex + dx + r * 0.8f), (int)(ey + bob - r * 0.8f), b < 0.5f ? 3 : 2, C_BRANCO, C_AMARELO, C_OURO);
        }
        if (!v->fantasma && !descartado) {
            ad_pouso_efeito(v, ex + dx, ey + bob, r);
            const peca_t *pv = peca_fila(v->dono, v->slot);   // com a capa de antes: a bolha vai junto
            if (pv && pv->capa) capa_aura((int)(ex + dx), (int)(ey + bob), r, 1, 0, 0);
        }
        face_curinga = false;
        digital_q = 1;
        num_cresce = 0;
        marca_nivel = -1;
        bala_lancada = false;
        if (abre) presente_abre(ex + dx, ey + bob, t_fase / PRESENTE_ABRE);
        face_escondida = false;
        sr_lado = 0;
        sombra_alt = 0;
    }
    sombra_alt = 0;
    casca_no_lance(true);                    // e a casca voando ate ele, por cima
}

static void peca_parada(float x, float y, float r, peca_t p, int dono)
{
    if (p.tipo == D_DIGITAL) {                   // o visor na mao: "BUG" com pane; com o Remendo, "+3"
        digital_bug = digital_com_bug(&p);
        digital_mais = ad_no_lado(&p, 1) == AD_REMENDO ? 3 : 1;
    }
    marca_nivel = p.fixo;
    desenha_dado(x, y, r, p.tipo, dono, 0, p.fixo, 0, false);
    marca_nivel = -1;
    ad_selos(x, y, r, &p, 0);                    // os adesivos: um selinho por lado, na beira de baixo
    if (p.selo) lacre_cera((int)(x + r * 0.72f), (int)(y - r * 0.72f), r >= 16 ? 4 : 3, 0);   // lacrado pelo Selo
    if (p.capa) capa_aura((int)x, (int)y, r, 1, 0, 0);       // com a capa do Impermeavel: a bolha em volta
    marca_protecao(x, y, r, nao_anulavel_t(p.tipo), nao_roubavel_t(p.tipo));
}

// O clarao do golpe (hora.inc): enquanto a mesa esta parada, o dado que
// acertou vira uma silhueta branca (o desenho dele, feito no rascunho, so
// para saber quais pixels sao dele), com um halo de um pixel; o placar
// acende a moldura e os numeros. Tudo apaga conforme o golpe solta.
static void clareia_dado(int j, int k, int pct)
{
    int cx = SLOT_X(k), cy = zona(j), caixa = R_DADO + 6;
    int x0 = cx - caixa, y0 = cy - caixa, lado = 2 * caixa + 1;
    for (int y = y0; y < y0 + lado; y++)
        for (int x = x0; x < x0 + lado; x++)
            if (x >= 0 && y >= 0 && x < GFX_W && y < GFX_H) rascunho[y * GFX_W + x] = CHAVE;
    gfx_desvia(rascunho);
    desenha_dado((float)cx, (float)cy, R_DADO, F[j].tipo[k], j, 0, F[j].valor[k], 2, false);
    gfx_desvia(NULL);
    for (int y = y0; y < y0 + lado; y++)                // a sombra no feltro nao acende
        for (int x = x0; x < x0 + lado; x++)
            if (x >= 0 && y >= 0 && x < GFX_W && y < GFX_H && rascunho[y * GFX_W + x] == C_SOMBRA)
                rascunho[y * GFX_W + x] = CHAVE;
    uint16_t *fb = display_fb();
    for (int y = y0 + 1; y < y0 + lado - 1; y++) {
        if (y < 1 || y >= GFX_H - 1) continue;
        for (int x = x0 + 1; x < x0 + lado - 1; x++) {
            if (x < 1 || x >= GFX_W - 1) continue;
            const uint16_t *r = &rascunho[y * GFX_W + x];
            if (*r != CHAVE) fb[y * GFX_W + x] = gfx_mistura(fb[y * GFX_W + x], C_BRANCO, pct);
            else if (r[-1] != CHAVE || r[1] != CHAVE || r[-GFX_W] != CHAVE || r[GFX_W] != CHAVE)
                fb[y * GFX_W + x] = gfx_mistura(fb[y * GFX_W + x], C_BRANCO, pct * 3 / 5);   // o halo
        }
    }
}

static void desenha_clarao(void)
{
    if (t_congela <= 0 || congela_j < 0) return;
    float q = t_congela / congela_dur;                 // 1 no golpe, 0 quando solta
    int pct = q > 0.5f ? 92 : 40 + (int)(104 * q), j = congela_j, y = zona(j);
    for (int k = 0; k < N_FILA; k++)
        if (congela_masc >> k & 1) clareia_dado(j, k, pct);
    if (congela_masc >> N_FILA & 1) {
        uint16_t c = gfx_mistura(C_OURO, C_BRANCO, pct);
        gfx_moldura(PLACAR_X - 36, y - 28, 72, 54, 2, c);
        char s[16];
        snprintf(s, sizeof s, "%d", placar_c[j].mostra);
        txt_c2(PLACAR_X, y - 20, s, c);
    }
}

// O lugar de um dado que ainda vai sair (ou que foi levado): o feltro escuro
// pontilhado, a meio tom (cheio, parecia um buraco na mesa).
static void lugar_marcado(int cx, int cy, int R)
{
    for (int y = -R; y <= R; y++)
        for (int x = -R; x <= R; x++)
            if (x * x + y * y <= R * R + R && bayer(cx + x, cy + y) < 0.5f) gfx_pixel(cx + x, cy + y, C_FELTRO_ESC);
}

// Destaque em volta de um dado da fila: as cantoneiras da selecao, na cor.
static void aro(int x, int y, uint16_t c)
{
    int m = R_DADO + 6;
    ui_cantos_em(x - m, y - m, 2 * m, 2 * m, c, ui_respira());
}

// ---------------------------------------------------------------------------
// As marcas de um dado na fila, cada tipo no seu lugar, sem caixa: o texto
// miudo com o contorno escuro em volta, como os numeros que sobem da mesa.
//  - em cima, a esquerda: o que fez o numero (=5, =?, 4+5, 12-5, 3>4, 5/9);
//  - em cima, a direita: os pontos a mais (+6, -1, +4); havendo dois - o do
//    proprio dado e o que vem de outros no fim -, um em cima do outro;
//  - embaixo: o multiplicador (x2, x3...).
// O que so vem no fim da rodada (a previa) sai no tom apagado da mesma cor.
// ---------------------------------------------------------------------------
#define C_MARCA_VALOR    C_MARFIM
#define C_MARCA_MULT     RGB(238, 162, 74)       // o fogo claro: o multiplicador
#define C_MARCA_MULT_FIM C_FOGO
#define C_MARCA_SOMA_FIM RGB(150, 122, 62)       // o latao do meio
#define C_MARCA_MENOS_FIM C_VINHO

// As linhas da cifra na fonte das marcas: da 9 a 14 na fina; na letra maior
// (a Jersey, 1 px acima), da 4 a 13.
static int marca_topo(void) { return gfx_letra_e_maior() ? 4 : 9; }
static int marca_base(void) { return gfx_letra_e_maior() ? 13 : 14; }

// O texto de uma marca com o contorno escuro; (x, y) e o canto de cima a
// esquerda das cifras (nao da linha).
static void marca_texto(int x, int y, const char *s, uint16_t c)
{
    static const int8_t D[8][2] = { {-1,0}, {1,0}, {0,-1}, {0,1}, {-1,-1}, {1,-1}, {-1,1}, {1,1} };
    y -= marca_topo();
    for (int i = 0; i < 8; i++) gfx_texto(x + D[i][0], y + D[i][1], s, C_BARRA, GFX_FINO, false);
    gfx_texto(x, y, s, c, GFX_FINO, false);
}

// As marcas de um dado em (x, y). valor, soma[0..1], mult: "" quando nao ha;
// fim_*: ainda vem no fim da rodada (apagado). alto: o canto de cima a
// esquerda tem a protecao (o escudo, o cadeado) ou a carta do Coringa: o
// "=5" sobe acima dela. pe: os medalhoes dos amuletos no pe: o "x2" desce.
static void marcas_dado(int x, int y, const char *valor, const char soma[2][12], const bool fim_soma[2],
                        const char *mult, bool fim_mult, bool alto, bool pe)
{
    const int R = R_DADO, h = marca_base() - marca_topo() + 1;
    if (valor[0]) {
        int w = gfx_largura(valor, GFX_FINO) - 1, vx = x - R + 5 - w;   // o espelho dos pontos, do outro lado
        if (vx < x - R - 8) vx = x - R - 8;              // comprido ("(8+8+3)"): nao invade o vizinho
        marca_texto(vx, y - R - 1 - h - (alto ? 4 : 0), valor, C_MARCA_VALOR);
    }
    int sy = y - R - 1 - h;
    for (int i = 0; i < 2; i++) {
        if (!soma[i][0]) continue;
        bool menos = soma[i][0] == '-';
        uint16_t c = fim_soma[i] ? (menos ? C_MARCA_MENOS_FIM : C_MARCA_SOMA_FIM) : (menos ? C_VINHO_CLR : C_OURO);
        marca_texto(x + R - 5, sy, soma[i], c);
        sy -= h + 3;
    }
    if (mult[0]) {
        int w = gfx_largura(mult, GFX_FINO) - 1;
        marca_texto(x - w / 2, y + R + 4 + (pe ? 3 : 0), mult, fim_mult ? C_MARCA_MULT_FIM : C_MARCA_MULT);
    }
}

// Painel escuro e translucido atras de um bloco de texto no meio da mesa.
static void painel(int y, int h, int w)
{
    ui_painel(GFX_W / 2 - w / 2, y, w, h);
}

// Largura de um painel: o que ele mostra, com folga dos lados.
static int larg_painel(int conteudo, int minimo)
{
    int w = conteudo + 36;
    return w < minimo ? minimo : w;
}

// Alto-falante miudo na faixa de ERIC quando o som esta ligado.
static void icone_som(int x, int y)
{
    gfx_rect(x, y + 4, 4, 6, C_OURO);
    for (int i = 0; i < 4; i++) gfx_rect(x + 4 + i, y + 4 - i, 1, 6 + 2 * i, C_OURO);
    for (int k = 0; k < 2; k++) {
        int d = 11 + 4 * k;
        gfx_rect(x + d, y + 3 - 2 * k, 1, 8 + 4 * k, C_OURO);
    }
}

static void icone_bolsa(int cx, int cy);
static void icone_da_run(int cx, int cy);         // desafio/bolsas.inc
static void amuletos_faixa(int j, int x, int y);   // Modo Desafiante (desafio.inc)
static void trunfo_faixa(int x, int y, int x_max);
static bool trunfo_ativo(int p);              // desafio/mapa.inc
static void desenha_amuleto(int x, int y, int r, int a, bool apagado);
static int  retrato_faixa(int j, int x, int y0);
static int  retrato_faixa_x[2];          // onde fica o porta-retrato de cada faixa
static bool retrato_faixa_mede;
static int  fichas_vis(int j);   // devolve onde o nome comeca

static void acinzenta(int x0, int y0, int w, int h, int pct);

// Onde fica a bolsa de j, na faixa dele.
static int bolsa_x(void) { return GFX_W - 118 + 8; }
static int bolsa_y(int j) { return (j == baixo ? GFX_H - FAIXA_H : 0) + FAIXA_H / 2; }

// Os dados nao lancados saindo da mesa: escorregam para o lado de quem
// jogou, diminuindo e apagando (nao voltam para a bolsa: ficam fora, como a
// mao).
static void desenha_devolvidos(void)
{
    for (int i = 0; t_devolve >= 0 && i < n_devolvidos; i++) {
        float q = (t_devolve - 0.07f * i) / DEVOLVE_T;
        if (q >= 1) continue;
        if (q < 0) q = 0;                              // ainda esperando a vez de sair
        float s = q * q * (3 - 2 * q);
        const devolvido_t *v = &devolvidos[i];
        float lado = v->dono == baixo ? 1.0f : -1.0f;
        float x = v->x, y = v->y + lado * 22 * s;
        float r = (R_DADO - 6) * (1 - 0.8f * s);
        marca_nivel = v->fixo;
        desenha_dado(x, y, r, v->tipo, v->dono, s * 1.2f, 0, 0, false);
        marca_nivel = -1;
        int R = (int)r + 4;                            // cinza como estava, enquanto sobre o feltro
        if (y - R > MESA_Y0 && y + R + 6 < MESA_Y1) acinzenta((int)x - R, (int)y - R, 2 * R + 6, 2 * R + 6, 80);
    }
}

static void faixa_jogador(int j)
{
    jogador_t *p = &J[j];
    bool cima = j != baixo;
    int y0 = cima ? 0 : GFX_H - FAIXA_H;
    faixa_madeira(y0);
    int ty = y0 + (FAIXA_H - TXT_H) / 2 - 2;
    // O oponente do Desafiante: o trunfo dele fica numa linha fina embaixo
    // do nome, sempre a vista; o resto da faixa sobe um pouco.
    bool com_trunfo = cima && modo == M_DESAFIO && j == 1 && fala_perso >= 0 && trunfo_ativo(fala_perso);
    if (com_trunfo) ty -= 5;

    bool da_vez = fase != F_RESULTADO && fase != F_EFEITOS && fase != F_FIM
                  && fase != F_ROLANDO && fase != F_ARRUMA && vez == j;
    if (da_vez) gfx_rect(0, y0 + 2, 5, FAIXA_H - 4, p->cor);
    // Na faixa de cima, o "<" sai da partida (pede confirmacao, como o ESC):
    // no celular nao ha tecla.
    int x0 = cima ? botao_voltar(KEY_ESC) - 4 : 6;
    retrato_faixa_mede = modo == M_DOIS;    // com dois na mesa o porta-retrato e desenhado no fim, por cima da luz da vez
    int xn = modo == M_DESAFIO || modo == M_DOIS ? retrato_faixa(j, x0, y0) : (cima ? x0 + 4 : 18);
    retrato_faixa_mede = false;
    retrato_faixa_x[j] = x0;
    int x = xn + txt_nome(xn, ty, j, da_vez);
    ficha(x + 22, y0 + FAIXA_H / 2, p->cor);
    ficha_px[j] = x + 22; ficha_py[j] = y0 + FAIXA_H / 2;
    char s[48];
    snprintf(s, sizeof s, "%d", faixa_c[j].mostra);        // contando: dourado subindo, vinho descendo
    txt(x + 36, ty - (faixa_c[j].pulo > 0.4f ? 1 : 0), s, conta_cor(&faixa_c[j], C_MARFIM), true);
    int fim_fichas = x + 36 + gfx_largura(s, 1);
    // A virada do chefe esta valendo: a etiqueta fica ao lado das fichas dele
    // ate o fim da partida (o mouse em cima mostra a regra, como no retrato).
    if (cima && modo == M_DESAFIO && j == 1 && fala_perso >= 0 && fala_perso == perso_virado && virada_a_vista()) {
        float nasce = t_virada > 0 ? VIRADA_DUR - t_virada - VIRADA_TV : 9;
        int ex = fim_fichas + 12, ey = ty - 1 - (nasce < 0.15f ? 2 : 0);
        int ew = ui_selo(ex, ey, "VIRADA", (fmodf(t_relogio, 2.4f) < 0.25f) ? C_ROSA : C_VINHO_CLR, GFX_MIUDO);
        dica_zona(ex, ey, ew, 14, DICA_TRUNFO, fala_perso);
        fim_fichas = ex + ew;
    }

    // A rodada mora na faixa de cima; o som, na de baixo. A rodada em marfim
    // e a entrada um tom abaixo, as duas na letra encorpada (a ultima rodada
    // e a entrada que acabou de subir, em ouro).
    if (cima && rodada > 0 && fase != F_LOJA) {
        char r[32], en[32];
        // (acabadas as rodadas, a conta ja passou da ultima: a faixa fica nela)
        int rd = fase == F_FIM && fim_motivo == FM_RODADAS && rodada > 1 ? rodada - 1 : rodada;
        bool ult = rodada_e_ultima(rd), ext = rodada_e_extra(rd);
        if (ext) snprintf(r, sizeof r, "rodada extra");
        else if (ult) snprintf(r, sizeof r, "última rodada");
        else snprintf(r, sizeof r, "rodada %d de %d", rd, rodadas_da_partida());
        int n = snprintf(en, sizeof en, "entrada %d", ante_da(rd));
        if (juros_rodada > 0) snprintf(en + n, sizeof en - (size_t)n, " (+%d juros)", juros_rodada);   // a Banqueira cobrou juros da sua entrada
        int wr = gfx_largura(r, 1), wp = gfx_largura("  ·  ", 1), we = gfx_largura(en, 1);
        int cx = GFX_W / 2, meio = (wr + wp + we) / 2;
        if (cx - meio < fim_fichas + 20) cx = fim_fichas + 20 + meio;   // nome comprido: anda para a direita
        int rx = cx - meio;
        gfx_texto(rx, ty, r, ult || ext ? C_OURO : C_MARFIM, 1, true);
        gfx_texto(rx + wr, ty, "  ·  ", C_TEXTO_M, 1, false);
        gfx_texto(rx + wr + wp, ty, en, t_aviso_entrada > 0 ? C_OURO : C_MARFIM_S, 1, true);
    }
    if (!cima && som_ligado()) icone_som(GFX_W / 2 - 8, y0 + FAIXA_H / 2 - 7);
    if (!cima && modo != M_ONLINE) {        // o "Menu": abre o painel de opcoes (a velocidade mora la), com a tecla ao lado
        int bw = gfx_largura("Menu", 1) + 18, bh = TXT_H + 4, vx = GFX_W / 2 + 20, vy = y0 + (FAIXA_H - bh) / 2 - 1;
        int tw = tecla(0, 0, "M", 1, false);
        bool em = !som_aberto && mouse_em(vx - 2, y0 + 4, bw + tw + 10, FAIXA_H - 8);
        ui_botao(vx, vy, bw, bh, "Menu", 0, em ? UI_FOCO : 0);
        tecla(vx + bw + 5, y0 + (FAIXA_H - TECLA_H) / 2, "M", 1, true);
        zona_clique(vx - 2, y0 + 4, bw + tw + 10, FAIXA_H - 8, NULL, 0, 'm');
    }
    if (modo == M_DESAFIO)                  // os do oponente, junto da bolsa (o meio e da rodada)
        amuletos_faixa(j, j == 0 ? x + 60 + gfx_largura(s, 1) : GFX_W - 142, y0 + FAIXA_H / 2);

    // A bolsa: quantos ainda estao nela, de quantos o jogador tem. Clicar
    // abre o pop-up com os dados dela (bolsa.inc), a sua ou a do oponente.
    int bx = GFX_W - 118, by = y0 + FAIXA_H / 2;
    if (com_trunfo) trunfo_faixa(xn, y0 + FAIXA_H - 22, bx - 12);
    bool em = bolsa_pop < 0 && mouse_em(bx - 2, y0 + 4, GFX_W - bx, FAIXA_H - 8);
    if (modo == M_DESAFIO && p == &J[0]) icone_da_run(bx + 8, by - em);   // a bolsa que voce escolheu
    else icone_bolsa(bx + 8, by - em);
    snprintf(s, sizeof s, "bolsa %d/%d", na_bolsa(p), em_jogo(p));
    txt(bx + 22, ty, s, em ? C_OURO : C_MARFIM_S, false);
    zona_clique(bx - 2, y0 + 4, GFX_W - bx, FAIXA_H - 8, NULL, j, TECLA_BOLSA);
    bolsas_vistas |= (uint8_t)(1 << j);
}

// Saquinho de couro fechado por um cordao dourado; (cx, cy) e o meio dele.
// Como os outros icones: o contorno escuro e o couro em tons da paleta.
static void icone_bolsa(int cx, int cy)
{
    const uint16_t borda = C_BARRA, couro = C_TERRA, claro = RGB(200, 142, 104), escuro = C_MADEIRA_CLR;
    gfx_disco(cx, cy + 3, 7, borda);                        // o bojo
    gfx_disco(cx, cy + 3, 6, couro);
    gfx_disco(cx + 1, cy + 5, 4, escuro);                   // sombra embaixo, a direita
    gfx_disco(cx, cy + 4, 4, couro);
    gfx_rect(cx - 3, cy, 2, 2, claro);                      // brilho do couro
    gfx_rect(cx - 4, cy + 2, 1, 2, claro);
    gfx_rect(cx - 3, cy - 6, 7, 3, borda);                  // o pescoco franzido
    gfx_rect(cx - 2, cy - 5, 5, 2, escuro);
    gfx_rect(cx - 5, cy - 9, 11, 3, borda);                 // a boca, abrindo em leque
    gfx_rect(cx - 4, cy - 8, 9, 1, claro);
    gfx_rect(cx - 2, cy - 8, 1, 1, escuro);
    gfx_rect(cx + 1, cy - 8, 1, 1, escuro);
    gfx_rect(cx - 4, cy - 4, 9, 2, C_LATAO_ESC);            // o cordao
    gfx_rect(cx - 3, cy - 4, 7, 1, C_OURO);
    gfx_pixel(cx + 4, cy - 2, C_OURO);                      // a ponta solta
    gfx_pixel(cx + 5, cy - 1, C_OURO);
    gfx_pixel(cx + 5, cy, C_LATAO);
}

// Estilhacos do Quebrado: o dado se abre em lascas que se afastam e somem.
static void estilhaca(int x, int y, float t, int dono, int tipo)
{
    static const int8_t DIR[9][2] = { {-3,-4},{3,-4},{5,0},{3,4},{-3,4},{-5,0},{0,-5},{2,5},{-4,2} };
    uint16_t c = t < 0.5f ? (dono == 0 ? C_MARFIM : C_EBANO_B) : C_TERRA;
    if (tipo == D_VIDRO) c = t < 0.5f ? C_VIDRO : C_ACO;
    for (int i = 0; i < 9; i++) {
        int px = x + (int)(DIR[i][0] * t * 16), py = y + (int)(DIR[i][1] * t * 16);
        int tam = t < 0.6f ? 6 : 4;
        gfx_rect(px - tam / 2, py - tam / 2, tam, tam, c);
    }
}

// Projetil em arco de (ax, ay) a (bx, by); q vai de 0 (sai) a 1 (chega) e
// segue ate 1.5 com o anel do impacto se abrindo no alvo.
// O golpe que bate na bolha da capa do Impermeavel para na borda dela: o
// ponto (bx, by), o meio do dado, recua ate la, vindo de (ax, ay).
static void ate_a_bolha(int ax, int ay, int *bx, int *by)
{
    float dx = (float)(*bx - ax), dy = (float)(*by - ay), l = sqrtf(dx * dx + dy * dy), rb = capa_raio(R_DADO);
    if (l <= rb) return;
    *bx -= (int)lroundf(dx / l * rb);
    *by -= (int)lroundf(dy / l * rb);
}
static void projetil(int ax, int ay, int bx, int by, float q, uint16_t c)
{
    if (q < 0) return;
    float arco = -fminf(90, fabsf((float)(by - ay)) * 0.25f + 40);
    for (int i = 5; i >= 0; i--) {                     // rastro
        float t = q - i * 0.05f;
        if (t < 0 || t > 1) continue;
        float x = ax + (bx - ax) * t, y = ay + (by - ay) * t + arco * 4 * t * (1 - t);
        int rr = i == 0 ? 5 : 4 - i / 2;
        gfx_disco((int)x, (int)y, rr, i == 0 ? C_BRANCO : gfx_mistura(c, C_FELTRO, i * 15));
        if (i == 0) gfx_disco((int)x, (int)y, 3, c);
    }
    if (q > 1 && q < 1.5f) {                           // impacto
        float t = (q - 1) / 0.5f;
        int rr = (int)(R_DADO * (0.6f + t * 1.2f));
        for (int a = 0; a < 32; a++) {
            float an = a * 0.19635f;
            gfx_rect(bx + (int)(cosf(an) * rr) - 1, by + (int)(sinf(an) * rr) - 1, 3, 3,
                     gfx_mistura(c, C_FELTRO, (int)(t * 80)));
        }
    }
}

// Faiscas douradas subindo de um dado que ganhou alguma coisa.
static void faiscas(int x, int y, float t, uint16_t c)
{
    for (int i = 0; i < 6; i++) {
        float f = fmodf(t * 1.3f + i * 0.17f, 1.0f);
        int px = x - R_DADO + (i * 37) % (2 * R_DADO) + (int)(sinf(t * 5 + i) * 3);
        int py = y + R_DADO - (int)(f * (2 * R_DADO + 16));
        int tam = f < 0.7f ? 2 : 1;
        gfx_rect(px - tam, py, 2 * tam + 1, 1, c);
        gfx_rect(px, py - tam, 1, 2 * tam + 1, c);
    }
}

// Um presente do Treno: caixa na cor c, fita de ouro em cruz e o laco em cima.
static void presente(int x, int y, uint16_t c)
{
    gfx_rect(x - 4, y - 3, 9, 8, C_BARRA);
    gfx_rect(x - 3, y - 2, 7, 6, c);
    gfx_rect(x, y - 2, 1, 6, C_OURO);
    gfx_rect(x - 3, y, 7, 1, C_OURO);
    gfx_rect(x - 2, y - 5, 2, 2, C_OURO);
    gfx_rect(x + 1, y - 5, 2, 2, C_OURO);
}
// Os presentes do Treno saem um atras do outro: quando o do n-esimo dado sai
// (p do evento), e o tempo do voo.
#define TRENO_VOO 0.30f
static float treno_sai(int n) { return 0.06f + n * 0.16f; }
static bool treno_agora(const evento_t *e)
{
    return e && e->tipo == EV_BONUS && e->de_k < N_FILA && F[e->de_j].tipo[e->de_k] == D_TRENO;
}
// Quando o presente chega ao dado k (a ordem dele entre os que recebem).
static float treno_chega(const evento_t *e, int k)
{
    int n = 0;
    for (int i = 0; i < k; i++) n += e->mascara >> i & 1;
    return treno_sai(n) + TRENO_VOO;
}

// Um patinho de perfil, olhando para a direita: (x, y) e o meio do corpo.
static void patinho(int x, int y)
{
    gfx_rect(x - 4, y - 1, 9, 4, C_AMARELO);         // o corpo
    gfx_rect(x - 6, y - 2, 3, 2, C_AMARELO);         // o rabinho
    gfx_rect(x + 1, y - 5, 4, 4, C_AMARELO);         // a cabeca
    gfx_rect(x + 5, y - 3, 2, 1, C_FOGO);            // o bico
    gfx_pixel(x + 3, y - 4, C_BARRA);                // o olho
    gfx_rect(x - 3, y + 3, 7, 1, C_LATAO);           // a sombra do corpo
}

// Uma moedinha de ouro (a Meia na Lareira pagando).
static void moedinha(int x, int y)
{
    gfx_disco(x, y, 4, C_LATAO_ESC);
    gfx_disco(x, y - 1, 3, C_OURO);
    gfx_rect(x - 1, y - 3, 2, 1, C_AMARELO);
}
// Uma estrelinha de quatro pontas em (x, y), de raio r.
static void estrelinha(int x, int y, int r, uint16_t c)
{
    gfx_rect(x - r, y, 2 * r + 1, 1, c);
    gfx_rect(x, y - r, 1, 2 * r + 1, c);
    if (r >= 3) { gfx_rect(x - 1, y - 1, 3, 3, c); gfx_pixel(x, y, C_BRANCO); }
}

// O seu dado que ajudou a abrir uma conquista (o aviso descendo e o fim da
// rodada): um aro de ouro tracejado girando em volta e uma estrelinha em cada
// canto, piscando uma de cada vez.
static void cq_dado_brilha(int cx, int cy, int r, int k)
{
    int rr = r + 6;
    float gira = t_relogio * 1.2f + k * 0.5f;
    for (int a = 0; a < 28; a += 2) {
        float an = a * (6.2832f / 28) + gira;
        gfx_rect((int)lroundf(cx + cosf(an) * rr) - 1, (int)lroundf(cy + sinf(an) * rr) - 1, 2, 2, a % 4 ? C_OURO : C_AMARELO);
    }
    for (int i = 0; i < 4; i++) {
        float f = sinf(t_relogio * 6 + k * 0.9f + i * 1.5708f);
        int sx = cx + (i & 1 ? rr : -rr), sy = cy + (i & 2 ? rr : -rr);
        estrelinha(sx, sy, f > 0.2f ? 3 : 2, f > 0.6f ? C_AMARELO : C_OURO);
    }
}

// O gelo do Boneco de Neve sobre o dado em (x, y), q de 0 a 1: a camada
// palida que se espalha do meio, os cristais e os pingentes embaixo.
static void gelo_sobre(int x, int y, float q)
{
    if (q <= 0) return;
    if (q > 1) q = 1;
    uint16_t *fb = display_fb();
    int rr = (int)((R_DADO + 4) * (0.35f + 0.65f * q));
    for (int yy = y - rr; yy <= y + rr; yy++)
        for (int xx = x - rr; xx <= x + rr; xx++) {
            if (xx < 0 || yy < 0 || xx >= GFX_W || yy >= GFX_H) continue;
            if ((xx - x) * (xx - x) + (yy - y) * (yy - y) > rr * rr) continue;
            fb[yy * GFX_W + xx] = gfx_mistura(fb[yy * GFX_W + xx], C_VENTO, 42);
        }
    for (int i = 0; i < 6; i++) {                    // os cristais, com dois ramos cada
        float an = i * 1.0472f + 0.26f, L = R_DADO * 0.95f * q;
        float cs = cosf(an), sn = sinf(an);
        gfx_linha(x, y, x + (int)(cs * L), y + (int)(sn * L), C_BRANCO);
        int mx = x + (int)(cs * L * 0.6f), my = y + (int)(sn * L * 0.6f);
        for (int k = -1; k <= 1; k += 2)
            gfx_linha(mx, my, mx + (int)(cosf(an + k * 0.8f) * L * 0.28f), my + (int)(sinf(an + k * 0.8f) * L * 0.28f), C_BRANCO);
    }
    if (q > 0.5f)                                    // os pingentes, crescendo embaixo
        for (int i = -1; i <= 1; i++) {
            int h = (int)((q - 0.5f) * 2 * (i ? 5 : 8));
            gfx_rect(x + i * 8, y + R_DADO - 2, 2, h, C_BRANCO);
            gfx_rect(x + i * 8, y + R_DADO - 2, 1, h + 1, C_VENTO);
        }
}

// Os Jingle Bells tocando (o bonus deles no fim): os sinos sobem um pouco da
// fila, para o lado do meio da mesa (assim passam por cima dos outros dados),
// se juntam no ar e batem tres vezes um no outro, e voltam.
static bool sinos_agora(const evento_t *e)
{
    return e && e->tipo == EV_EXTRA && e->mascara && e->de_k < N_FILA && F[e->de_j].tipo[e->de_k] == D_JINGLE;
}
static float suave(float a, float b, float p)    // 0 ate a, 1 depois de b, suave no meio
{
    float q = (p - a) / (b - a);
    q = q < 0 ? 0 : q > 1 ? 1 : q;
    return q * q * (3 - 2 * q);
}
static float sinos_no_ar(float p) { return suave(0.0f, 0.10f, p) * (1 - suave(0.84f, 0.94f, p)); }   // sobem e descem
static float sinos_perto(float p) { return suave(0.08f, 0.18f, p) * (1 - suave(0.76f, 0.86f, p)); }  // e chegam perto la em cima
static float sinos_juntos(float p)               // la em cima: 0 afastados, 1 encostados
{
    if (p < 0.16f || p > 0.78f) return 0;
    return 1 - fabsf(cosf((p - 0.16f) / 0.62f * 3 * 3.1416f));
}
// Onde o sino k esta agora: todos em volta do meio deles, cada vez mais perto.
static void sino_pos(const evento_t *e, float p, int k, int *x, int *y)
{
    int n = 0, ik = 0;
    float soma = 0;
    for (int i = 0; i < N_FILA; i++)
        if (e->mascara >> i & 1) { if (i == k) ik = n; soma += (float)SLOT_X(i); n++; }
    float vao = 2 * R_DADO + 14 - 12 * sinos_juntos(p);
    float alvo = soma / (float)n + (ik - (n - 1) / 2.0f) * vao;
    *x = SLOT_X(k) + (int)((alvo - SLOT_X(k)) * sinos_perto(p));
    *y = zona(e->de_j) + (int)((e->de_j == baixo ? -40 : 40) * sinos_no_ar(p));
}

// Uma notinha musical subindo (cabeca, haste e bandeira).
static void notinha(int x, int y, uint16_t c)
{
    gfx_rect(x - 2, y, 3, 2, c);
    gfx_rect(x, y - 6, 1, 7, c);
    gfx_rect(x + 1, y - 6, 2, 1, c);
    gfx_rect(x + 2, y - 5, 1, 1, c);
}

// A crista de uma onda andando para a frente (dir: +1 descendo, -1 subindo
// na tela), larga e curva, com espuma na beira.
static void crista(int x, int y, int dir, int larg)
{
    for (int i = -larg; i <= larg; i++) {
        float t = i / (float)larg;
        int yy = y - dir * (int)(t * t * 7);
        gfx_disco(x + i * 3, yy - dir * 3, 4, C_AZUL);
        gfx_disco(x + i * 3, yy, 3, RGB(96, 182, 198));
        if ((i + larg) % 2 == 0) gfx_rect(x + i * 3 - 1, yy + dir * 3, 3, 2, C_BRANCO);
    }
}

// O Ventania de j acabou de cair e esta rolando o primeiro dado?
static bool ventania_agora(int j)
{
    const fila_t *f = &F[j];
    return fase == F_VEREDITO && j == vez && f->lancados > 1
        && f->tipo[f->lancados - 1] == D_VENTANIA && t_fase < 0.7f;
}

// Tira a cor do que foi desenhado por cima da mesa numa caixa: fica cinza e
// com menos contraste. O feltro, a sombra e o lugar marcado nao mudam.
static void acinzenta(int x0, int y0, int w, int h, int pct)
{
    uint16_t *fb = display_fb();
    for (int y = y0 < 0 ? 0 : y0; y < y0 + h && y < GFX_H; y++)
        for (int x = x0 < 0 ? 0 : x0; x < x0 + w && x < GFX_W; x++) {
            int i = y * GFX_W + x;
            uint16_t c = fb[i];
            if (c == mesa_acesa[i] || c == C_FELTRO_ESC || c == C_SOMBRA || c == C_BARRA) continue;   // o feltro (com a luz) e o contorno ficam
            int r = (c >> 11) << 3, g = ((c >> 5) & 63) << 2, b = (c & 31) << 3;
            int l = 70 + ((r * 77 + g * 150 + b * 29) >> 8) * 45 / 100;   // cinza, puxado para o meio
            r += (l - r) * pct / 100;
            g += (l - g) * pct / 100;
            b += (l - b) * pct / 100;
            fb[i] = RGB(r, g, b);
        }
}

// Capitao: um galao dourado sai dele e pousa em cada dado seu que vale, um
// depois do outro (ele mesmo incluido). Quando, no evento (p de 0 a 1), o
// galao do dado k sai; ele chega CAPITAO_VOO depois.
#define CAPITAO_VOO 0.26f
static float capitao_sai(const evento_t *e, int k)
{
    int n = 0;
    for (int i = 0; i < k; i++) n += e->mascara >> i & 1;
    return 0.08f + n * 0.12f;
}
static bool capitao_agora(const evento_t *e)
{
    return e && e->tipo == EV_EXTRA && e->mascara && F[e->de_j].tipo[e->de_k] == D_CAPITAO;
}

// Poder armado: uma borda de luz em volta do dado, rente a forma dele,
// pulsando devagar, com um ponto claro correndo por ela. bom: dourada;
// senao (o poder age contra quem o jogou), vinho.
static void brilho_poder(float cx, float cy, float r, int tipo, float ang, bool bom)
{
    float pulso = 0.5f + 0.5f * sinf(t_relogio * 4.5f);
    uint16_t c = bom ? C_OURO : C_VINHO_CLR, claro = bom ? C_AMARELO : C_ROSA;
    uint16_t forte = gfx_mistura(c, C_FELTRO, (int)(45 - 40 * pulso));
    uint16_t fraca = gfx_mistura(c, C_FELTRO, (int)(85 - 30 * pulso));   // o halo de fora
    int lados = TIPO[tipo].lados;
    float fase_luz = fmodf(t_relogio * 0.55f, 1.0f);
    float ea = r < 12 ? 1 : r / 10;                    // a borda de fora do aro do dado (desenho_dado.inc)
    if (lados == 2 || tipo == D_FOGO || tipo == D_TUDO_NADA) {   // moeda e fichas: anel
        for (int o = 1; o >= 0; o--) {
            float rr = r + ea + 3 + o * 2;
            for (int a = 0; a < 96; a++) {
                float an = a * 0.06545f;
                gfx_rect((int)lroundf(cx + cosf(an) * rr) - !o / 2, (int)lroundf(cy + sinf(an) * rr) - !o / 2, 1 + !o, 1 + !o,
                         o ? fraca : forte);
            }
        }
        float an = fase_luz * 6.2832f;
        gfx_rect((int)lroundf(cx + cosf(an) * (r + ea + 3)) - 1, (int)lroundf(cy + sinf(an) * (r + ea + 3)) - 1, 3, 3, claro);
        return;
    }
    // A mesma forma do dado, com as bordas afastadas por igual (forma_d): a luz
    // corre paralela ao aro, no mesmo centro.
    float vx[12], vy[12];
    int n = 0;
    for (int o = 1; o >= 0; o--) {
        n = forma_d(lados, cx, cy, r, ang, ea * 0.85f + 2.5f + o * 2, vx, vy);
        for (int i = 0; i < n; i++) {
            int k = (i + 1) % n;
            gfx_linha_grossa((int)lroundf(vx[i]), (int)lroundf(vy[i]), (int)lroundf(vx[k]), (int)lroundf(vy[k]),
                             o ? 1 : 2, o ? fraca : forte);
        }
    }
    if (n < 2) return;
    float q = fase_luz * n;                            // o ponto claro, de lado em lado
    int i = (int)q % n, k = (i + 1) % n;
    float u = q - (int)q;
    int px = (int)lroundf(vx[i] + (vx[k] - vx[i]) * u), py = (int)lroundf(vy[i] + (vy[k] - vy[i]) * u);
    gfx_rect(px - 1, py - 1, 3, 3, claro);
}

// Um galao: a tira dourada com a borda escura.
static void galao(int cx, int cy)
{
    gfx_rect(cx - 7, cy - 2, 14, 5, C_LATAO_ESC);
    gfx_rect(cx - 6, cy - 1, 12, 3, C_OURO);
    gfx_rect(cx - 6, cy - 1, 12, 1, C_AMARELO);
}

// A carta do Coringa: so um "?" no lugar do dado. Na fila, esperando a vez,
// e menor e parado, como os dados que ainda nao foram lancados; posta, em
// suspensao ate o seu turno acabar, fica do tamanho de um dado, flutuando.
static void desenha_carta(int x, int y, bool posta)
{
    if (!posta) {
        lugar_marcado(x, y, R_DADO - 2);
        txt_sombra_c(x, y - 20, "?", C_OURO, 2);                  // o glifo: 10 a 30 da linha
        return;
    }
    int b = (int)lroundf(sinf(t_relogio * 3.0f) * 3);
    txt_sombra_c(x, y - 30 + b, "?", C_OURO, 3);                  // 30 px de altura, centrado no lugar
}

// O placar esquenta com os pontos da rodada: de PLACAR_MORNO para cima o
// filete, depois uma luz em volta da placa e por fim os numeros sobem pela
// rampa de dourados (em degraus da paleta), e pulsam - mais forte e mais
// depressa quanto mais pontos; passando de PLACAR_QUENTE, soltam faiscas
// douradas, mais quanto mais alto.
#define PLACAR_MORNO  12
#define PLACAR_QUENTE 30
static const uint16_t RAMPA_OURO[5] = { C_LATAO_ESC, C_LATAO, C_OURO, C_AMARELO, C_BRANCO };
static uint16_t rampa_ouro(float v) { int i = (int)v; return RAMPA_OURO[i < 0 ? 0 : i > 4 ? 4 : i]; }

static float placar_calor(int pts)       // 0 frio, 1 em PLACAR_QUENTE; passa de 1 acima
{
    return pts <= PLACAR_MORNO ? 0 : (float)(pts - PLACAR_MORNO) / (PLACAR_QUENTE - PLACAR_MORNO);
}

static float placar_pulso(float calor)   // 0..1, no tempo real
{
    float q = calor > 1 ? 1 : calor, alem = calor > 1 ? fminf(calor - 1, 1) : 0;
    float hz = 0.7f + 1.5f * q + 1.3f * alem;
    return 0.5f + 0.5f * sinf(t_relogio * hz * 6.2832f);
}

// A luz em volta da placa (x, y, w, h): aneis de um pixel, cada um um degrau
// abaixo do de dentro; mais aneis quanto mais quente.
static void placar_halo(int x, int y, int w, int h, float calor, float pulso)
{
    float q = calor > 1 ? 1 : calor;
    int aneis = q < 0.3f ? 0 : q < 0.65f ? 1 : calor <= 1.3f ? 2 : 3;
    float topo = q * 2 + pulso * q;                       // o degrau do anel de dentro
    for (int i = 1; i <= aneis; i++) {
        uint16_t c = rampa_ouro(topo - (i - 1));
        gfx_rect(x - i, y - i, w + 2 * i, 1, c);
        gfx_rect(x - i, y + h - 1 + i, w + 2 * i, 1, c);
        gfx_rect(x - i, y - i + 1, 1, h + 2 * i - 2, c);
        gfx_rect(x + w - 1 + i, y - i + 1, 1, h + 2 * i - 2, c);
    }
}

// As faiscas de cima de PLACAR_QUENTE: cruzinhas douradas de miolo branco
// saindo da beira da placa e subindo, cada uma no seu tempo.
static void placar_faiscas(int x, int y, int w, int h, float alem)
{
    int n = 3 + (int)(fminf(alem, 1.5f) * 8);
    for (int i = 0; i < n; i++) {
        float f = fmodf(t_relogio * (0.8f + 0.12f * (i % 5)) + i * 0.37f, 1.0f);
        int lado = i % 3;                                   // de cima, ou dos lados
        int sx = lado == 0 ? x + 4 + (i * 23) % (w - 8) : lado == 1 ? x - 2 : x + w + 1;
        int sy = lado == 0 ? y - 1 : y + 6 + (i * 17) % (h - 12);
        int px = sx + (int)(sinf(f * 6 + i) * 3) + (lado == 1 ? -(int)(f * 10) : lado == 2 ? (int)(f * 10) : 0);
        int py = sy - (int)(f * 30);
        uint16_t c = i % 2 ? C_AMARELO : C_OURO;
        if (f < 0.45f) {
            gfx_rect(px - 2, py, 5, 1, c);
            gfx_rect(px, py - 2, 1, 5, c);
            gfx_rect(px, py, 1, 1, C_BRANCO);
        } else if (f < 0.8f) {
            gfx_rect(px - 1, py, 3, 1, c);
            gfx_rect(px, py - 1, 1, 3, c);
        } else gfx_rect(px, py, 1, 1, C_OURO);
    }
}

// A caixa escura do placar no tranco (hora.inc: tranco_passo): acende num tom
// quente e pisca de volta ao escuro, cada vez menos ate apagar. Quanto maior o
// tranco (tranco_nv), mais claro o tom, mais rapidas as piscadas e mais fundo
// o apagar entre elas; do salto enorme, o tom vai ao vinho. O numero continua
// lendo: o tom mais claro fica so na luz de cima.
static void placar_caixa(int j, int x, int y, int w, int h)
{
    if (tranco_t[j] >= TRANCO_DURA) return;
    static const uint16_t QUENTE[4][2] = {
        { C_PLACA, C_PLACA_LUZ }, { C_MADEIRA_ESC, C_MADEIRA }, { C_MADEIRA, C_MADEIRA_CLR }, { C_MADEIRA_CLR, C_TERRA },
    };
    static const uint16_t VINHO[4][2] = {
        { C_PLACA, C_PLACA_LUZ }, { RGB(66, 18, 24), RGB(118, 30, 38) }, { RGB(118, 30, 38), C_VERMELHO }, { RGB(118, 30, 38), C_VINHO_CLR },
    };
    float nv = tranco_nv[j], q = 1 - tranco_t[j] / TRANCO_DURA;
    float a = (0.7f + 2.3f * nv) * q;                 // ate onde acende agora: 0..3
    float hz = 6 + 6 * nv;                            // piscadas por segundo
    bool aceso = (int)(tranco_t[j] * hz * 2) % 2 == 0;
    int k = aceso ? (int)ceilf(a) : (int)(a * (0.15f + 0.3f * nv));
    if (k > 3) k = 3;
    if (k <= 0) return;
    const uint16_t (*R)[2] = tranco_n[j] >= TRANCO_ENORME ? VINHO : QUENTE;
    ui_fundo(x + 2, y + 2, w - 4, h - 4, R[k][0], R[k][1]);
}

// O tranco do placar (hora.inc: tranco_passo), na placa (x, y, w, h) de j:
// as faiscas que espirram do salto forte e o "+N" pulando do lado de fora.
static void placar_tranco(int j, int x, int y, int w, int h)
{
    float t = tranco_t[j];
    int n = tranco_n[j];
    bool forte = n >= TRANCO_FORTE, enorme = n >= TRANCO_ENORME;
    if (t >= TRANCO_DURA) return;
    // As faiscas: do meio da placa para fora, caindo de leve; do salto forte,
    // mais e mais longe; do enorme, no fogo.
    if (forte) {
        int nf = enorme ? 16 : 9;
        float q = t / TRANCO_DURA;
        for (int i = 0; i < nf; i++) {
            uint32_t hh = hash2(tranco_seq * 31 + i, j);
            float an = (hh % 628) / 100.0f, v = (enorme ? 46 : 32) * (0.6f + (hh / 628 % 40) / 100.0f);
            int px = x + w / 2 + (int)(cosf(an) * (w / 2 + v * q)), py = y + h / 2 + (int)(sinf(an) * (h / 2 + v * q * 0.7f) + q * q * 14);
            uint16_t c = q < 0.25f ? C_BRANCO : q < 0.5f ? C_AMARELO : enorme ? (q < 0.75f ? C_FOGO : C_VERMELHO) : C_OURO;
            if (q < 0.5f) { gfx_rect(px - 1, py, 3, 1, c); gfx_rect(px, py - 1, 1, 3, c); }
            else gfx_rect(px, py, 1 + (q < 0.75f), 1 + (q < 0.75f), c);
        }
    }
    // O "+N": salta do lado de fora da placa (do lado sem o rotulo), cresce e some.
    if (forte && t < 0.6f) {
        char s[12];
        snprintf(s, sizeof s, "+%d", n);
        float q = t / 0.6f;
        int sy = (j == baixo ? y - 32 : y + h + 6) - (int)(sinf(fminf(1, q / 0.25f) * 1.5708f) * 6);
        uint16_t c = q < 0.15f ? C_BRANCO : enorme ? ((int)(t * 16) % 2 ? C_AMARELO : C_FOGO) : C_OURO;
        if (q < 0.85f || (int)(t * 30) % 2) txt_sombra_c(x + w / 2, sy, s, c, 2);
    }
}

// A Sanguessuga que acabou de pousar sugando o dado de antes (em xa): gotas
// saem dele, uma atras da outra, e correm em arco ate ela (em xs). Devolve
// quanto ela incha agora (cada gota que chega e um gole).
#define SANGUE_GOTAS 5
static float sangue_parte(int i) { return 0.10f + i * 0.08f; }
#define SANGUE_VOO 0.28f
static float sanguessuga_gole(float t)
{
    float g = 0;
    for (int i = 0; i < SANGUE_GOTAS; i++) {
        float d = t - sangue_parte(i) - SANGUE_VOO;
        if (d > 0 && d < 0.3f) g += 2.2f * expf(-d / 0.07f);
    }
    return g > 3 ? 3 : g;
}
static void sanguessuga_gotas(int xa, int xs, int y, float t)
{
    for (int i = 0; i < SANGUE_GOTAS; i++) {
        float q = (t - sangue_parte(i)) / SANGUE_VOO;
        if (q < 0 || q >= 1) continue;
        float sq = q * q * (3 - 2 * q);
        int gx = xa + (int)((xs - xa) * sq), gy = y - 6 - (int)(sinf(sq * 3.1416f) * 20);
        gfx_disco(gx, gy, 4, C_VINHO);                       // a gota: borda vinho, miolo vermelho, brilho
        gfx_disco(gx, gy, 3, C_VERMELHO);
        gfx_rect(gx - 2, gy - 2, 2, 1, C_ROSA);
        if (q > 0.15f) gfx_rect(gx - (xs > xa ? 7 : -6), gy + 1, 2, 2, C_VINHO);   // um respingo atras
    }
}

// O fim da rodada: de cada Jingle Bell que terminou valendo sai a copia, que voa em arco
// para a bolsa de quem o jogou; a bolsa acende quando ela chega.
static void desenha_jingle_copias(void)
{
    if (fase != F_RESULTADO) return;
    for (int j = 0; j < 2; j++) {
        int n = 0, bx = bolsa_x(), by = bolsa_y(j);
        for (int k = 0; k < N_FILA; k++) {
            if (!(jingle_copias[j] >> k & 1)) continue;
            float q = (t_fase - 0.25f - n++ * 0.12f) / 0.6f;
            if (q < 0 || q > 1.4f) continue;
            if (q < 1) {
                float sq = q * q * (3 - 2 * q);
                int sx = SLOT_X(k), sy = zona(j), arco = j == baixo ? 40 : -30;
                int x = sx + (int)((bx - sx) * sq), y = sy + (int)((by - sy) * sq) - (int)(sinf(sq * 3.1416f) * arco);
                marca_nivel = 1;                     // e copia: o laco verde
                desenha_dado((float)x, (float)y, 14 - sq * 2, D_JINGLE, j, sinf(q * 12) * 0.3f, 6, 0, false);
                marca_nivel = -1;
            } else {
                float r2 = (q - 1) / 0.4f;
                int rr = 9 + (int)(r2 * 10);
                for (int a = 0; a < 28; a++) {
                    float an = a * 0.2244f;
                    gfx_rect(bx + (int)(cosf(an) * rr), by + (int)(sinf(an) * rr), 1, 1, gfx_mistura(C_OURO, C_BARRA, (int)(r2 * 85)));
                }
                int ty = j == baixo ? by - 26 - (int)(r2 * 6) : by + 16 + (int)(r2 * 6);
                txt_sombra_c(bx, ty, "+1 Jingle Bell", C_OURO, 1);
            }
        }
    }
}

// O Agnus ressuscitando (EV_RESSUSCITA): quando, em segundos do evento, a
// luz sai da gloria para o dado k de j (o i-esimo da mascara); -1: nao e dele.
static float agnus_sai(const evento_t *e, int j, int k)
{
    if (!e || e->tipo != EV_RESSUSCITA || e->de_j != j || k >= N_FILA || !(e->mascara >> k & 1)) return -1;
    int i = 0;
    for (int q = 0; q < k; q++) i += e->mascara >> q & 1;
    return AGNUS_LUZ_0 + AGNUS_LUZ_PASSO * i;
}
// O quanto o dado k de j ja se levantou: -1, ainda caido (ou nao e dele);
// de 0 a 1, levantando; mais, de pe.
static float agnus_levanta(const evento_t *e, int j, int k)
{
    float t0 = agnus_sai(e, j, k);
    if (t0 < 0) return -1;
    float q = (t_fase - t0 - AGNUS_LEVANTA) / 0.42f;
    return q < 0 ? -1 : q;
}
// Um ponto de luz em (x, y), forca de 0 a 1: o miolo branco e a beira dourada,
// pontilhados conforme a forca.
static void luz_ponto(int x, int y, float f)
{
    if (f <= 0) return;
    for (int dy = -1; dy <= 1; dy++)
        for (int dx = -1; dx <= 1; dx++) {
            bool miolo = !dx && !dy;
            float q = miolo ? f * 1.4f : f * 0.8f;
            if (bayer(x + dx, y + dy) >= q) continue;
            gfx_pixel(x + dx, y + dy, miolo && f > 0.45f ? C_BRANCO : C_AMARELO);
        }
}
// A aureola miuda sobre um dado anulado que o Agnus armado vai levantar.
static void aureola_miuda(int x, int y, float fase)
{
    int cy = y + (int)lroundf(sinf(t_relogio * 1.9f + fase) * 1.0f);
    for (int i = 0; i < 24; i++) {
        float an = i * 0.2618f;
        int px = x + (int)lroundf(cosf(an) * 3.6f), py = cy + (int)lroundf(sinf(an) * 1.1f);
        gfx_pixel(px, py + 1, C_BARRA);
    }
    for (int i = 0; i < 24; i++) {
        float an = i * 0.2618f;
        int px = x + (int)lroundf(cosf(an) * 3.6f), py = cy + (int)lroundf(sinf(an) * 1.1f);
        gfx_pixel(px, py, an < 3.1416f ? C_AMARELO : C_LATAO);
    }
}

static void rachadura(int x, int y, int r, float q);
static void rachadura_em(int x, int y, int r, float q, uint16_t clara, uint16_t escura);
static void chiclete_goma(int x, int y, int r, float q);   // a goma do Chiclete (mais abaixo)
// O Carrossel na mesa. Enquanto gira, mostra quantos dados valem agora, dos
// dois lados, ele incluido (no desfecho, como a mesa mostra ate o evento
// dele). Cada vez que o numero muda, a cobertura anda um gomo por dado: para
// a frente (no sentido do relogio) quando um dado entra valendo, para tras
// quando um cai. No evento dele, a roda perde o embalo e para.
#define CARROSSEL_GOMO (6.2832f / 6)             // um passo: um gomo vermelho e um marfim
#define CARROSSEL_RODA 0.55f                     // quanto leva cada passo (s)
#define CARROSSEL_FREIO (6.2832f * 1.25f)        // no fim, ainda da uma volta e um quarto ate parar
static int carrossel_vivo(bool no_desfecho)
{
    if (!no_desfecho) return carrossel_conta();
    int n = 0;
    for (int j = 0; j < 2; j++)
        for (int k = 0; k < F[j].lancados && k < N_FILA; k++)
            n += vis_carrossel[j][k] || vis_est[j][k] == V_VALIDO;
    return n < 1 ? 1 : n > CARROSSEL_MAX ? CARROSSEL_MAX : n;
}
// O angulo da cobertura do Carrossel k de j, com n o numero de agora (0: ja
// parou, nao muda mais) e freio de 0 (girando) a 1 (parado). Em *passo, o
// quanto do ultimo passo ja andou (0 a 1).
static float carrossel_roda(int j, int k, int n, float freio, float *passo)
{
    float q = fminf(1, fmaxf(0, (t_relogio - vis_car_t[j][k]) / CARROSSEL_RODA));
    float de = vis_car_de[j][k], ate = vis_car_ate[j][k];
    float agora = de + (ate - de) * (1 - (1 - q) * (1 - q) * (1 - q));
    if (n > 0 && n != vis_car_n[j][k]) {
        if (vis_car_n[j][k]) {                   // mudou: a roda anda um gomo por dado
            vis_car_de[j][k] = agora;
            vis_car_ate[j][k] += (n - vis_car_n[j][k]) * CARROSSEL_GOMO;
            vis_car_t[j][k] = t_relogio;
            q = 0;
        } else {                                 // acabou de pousar: comeca onde esta
            vis_car_de[j][k] = vis_car_ate[j][k];
            vis_car_t[j][k] = t_relogio - CARROSSEL_RODA;
            q = 1;
        }
        vis_car_n[j][k] = (uint8_t)n;
    }
    if (passo) *passo = q;
    float fr_ = 1 - (1 - freio) * (1 - freio);   // perde o embalo devagar
    return agora + CARROSSEL_FREIO * fr_;
}

static void desenha_fila(int j)
{
    fila_t *f = &F[j];
    int y = zona(j);
    bool no_desfecho = fase == F_EFEITOS || fase == F_RESULTADO;
    const evento_t *e = (fase == F_EFEITOS && ev_i < n_ev && t_respiro < 0) ? &ev[ev_i] : NULL;
    float p = e ? t_fase / duracao_evento(ev_i) : 0;
    const int R = R_DADO;

    if (f->n == 0 && j != vez) return;                   // fila alheia ainda vazia

    // Previa do fim da rodada, calculada pelas regras de verdade: o que cada
    // dado ja ganhou de outro (Moeda da sorte, Copiador, multiplicadores) e
    // o total com isso e com o que o rival ja tirou. So durante o jogo; no
    // desfecho sao os eventos que mostram.
    bool previa = !no_desfecho && fase != F_FIM && (F[0].lancados || F[1].lancados);
    desfecho_t pv;
    if (previa) calcula_desfecho(&pv, false);
    uint8_t mira[2] = { 0, 0 };                          // os dados que um poder armado vai pegar
    if (previa) miras_agora(mira);
    // Anulados que o fim ainda pode levantar (depois de um Oculto, de uma
    // Ficha Coringa ou de um Carrossel esperando): sem o X, com um "?" em
    // cima - no fim da rodada tambem, ate o evento dele refazer a sequencia.
    uint8_t incerto = previa ? anulados_incertos(j) : no_desfecho ? vis_incerto[j] : 0;

    for (int k = 0; k < f->n; k++) {
        int x = SLOT_X(k);
        bool voando = n_voo && (fase == F_ROLANDO || fase == F_ARRUMA)
                      && voo[0].dono == j && voo[0].slot == k;
        if (voando) continue;
        int t = tipo_de(j, k), t_poder = t;
        if (f->tipo[k] == D_CAMALEAO && !(j == calado_j && k == calado_k)) t = D_CAMALEAO;   // ele mesmo, com o poder do de antes
        if (f->carta && k == 3) {                // a carta do Coringa: na fila ou posta
            if (fala_perso >= 0) dica_zona(x - R, y - R, 2 * R, 2 * R, DICA_TRUNFO, fala_perso);
            desenha_carta(x, y, k < f->lancados);
            if (k >= f->lancados && (fase == F_JOGA || fase == F_ROLANDO || fase == F_ARRUMA || fase == F_VEREDITO))
                acinzenta(x - R, y - R, 2 * R + 6, 2 * R + 6, 80);       // como os dados que ainda nao foram
            if (k < f->lancados && fase == F_VEREDITO && j == vez && t_fase < 0.6f) aro(x, y, C_OURO);
            continue;
        }
        if (j == 0 && k >= f->lancados && f->idx[k] == embrulho) dica_zona(x - R, y - R, 2 * R, 2 * R, DICA_DADO, DICA_EMBRULHO);
        else if (peca_fila(j, k)) dica_peca(x - R, y - R, 2 * R, 2 * R, peca_fila(j, k));
        else dica_zona(x - R, y - R, 2 * R, 2 * R, DICA_DADO, t);
        if (k >= f->lancados) {                  // ainda vai sair: o dado menor, sem nada atras
            // O proximo a sair, na vez de jogar: quase do tamanho cheio, na
            // cor dele, respirando devagar.
            bool prox = fase == F_JOGA && j == vez && k == f->lancados;
            float rp = prox ? R - 3 + sinf(t_relogio * 4.2f) * 1.2f : R - 6;
            marca_nivel = f->fixo[k];
            caixa_fechada = j == 0 && f->idx[k] == embrulho;
            desenha_dado((float)x, (float)y, rp, t, j, 0, f->fixo[k], 0, false);
            marca_nivel = -1;
            const peca_t *pc = peca_fila(j, k);
            if (pc) ad_selos((float)x, (float)y, rp, pc, 0);
            // Na hora de lancar, o que ainda nao foi jogado fica cinza;
            // montando a sequencia, cada dado na sua cor.
            if (!prox && (fase == F_JOGA || fase == F_ROLANDO || fase == F_ARRUMA || fase == F_VEREDITO))
                acinzenta(x - R, y - R, 2 * R + 6, 2 * R + 6, 80);
            continue;
        }
        uint8_t est = no_desfecho ? vis_est[j][k] : f->est[k];
        float levanta = agnus_levanta(e, j, k);  // o Agnus: a luz chegou, ele se levanta
        if (levanta >= 0) est = V_VALIDO;

        // Dado sendo roubado agora: sai do lugar e atravessa a mesa.
        if (e && e->tipo == EV_ROUBA && e->alvo_j == j && e->alvo_k == k && p > 0.25f) {
            float q = (p - 0.25f) / 0.6f;
            if (q > 1) q = 1;
            float s = q * q * (3 - 2 * q);
            int tx = ROUBO_X(vis_nroubo[e->de_j]), ty = zona(e->de_j);
            marca_nivel = t == D_JINGLE ? f->fixo[k] : -1;   // a copia do Jingle leva o laco verde
            desenha_dado(x + (tx - x) * s, y + (ty - y) * s, R + (R_ROUBO - R) * s, t, j, s * 6.28f,
                         f->valor[k], 2, false);
            marca_nivel = -1;
            continue;
        }
        if (est == V_ROUBADO) {                           // lugar vazio: foi levado
            lugar_marcado(x, y, R - 2);
            continue;
        }
        if (fase == F_RESULTADO && f->quebra[k] && t_fase > 0.35f) {
            if (t_fase < 1.3f) estilhaca(x, y, (t_fase - 0.35f) / 0.95f, j, t);
            continue;
        }
        // Queimado pela Ficha de Fogo: se desfaz de cima para baixo em cinza.
        if (fase == F_RESULTADO && f->cinza[k] && t_fase > 0.35f) {
            float q = (t_fase - 0.35f) / 1.25f;
            if (q < 1) {
                marca_nivel = t == D_JINGLE ? f->fixo[k] : -1;   // a copia do Jingle leva o laco verde
                desenha_dado((float)x, (float)y, R, t, j, 0, f->valor[k], 2, false);
                marca_nivel = -1;
                int topo = y - R - 6, corte = topo + (int)(q * (2 * R + 12));
                for (int yy = topo; yy < corte; yy++)            // o feltro volta
                    memcpy(display_fb() + yy * GFX_W + x - R - 6,
                           mesa_acesa + yy * GFX_W + x - R - 6, (size_t)(2 * R + 12) * 2);
                for (int i = 0; i < 9; i++) {
                    int ex = x - R + (i * 11) % (2 * R);
                    int ey = corte - ((int)(t_fase * 90) + i * 13) % 40;
                    gfx_rect(ex, ey, 4, 4, i % 2 ? C_FOGO : C_CINZA);
                }
            }
            continue;
        }
        bool espera_fim = est == V_ANULADO && (incerto >> k & 1);
        bool anul = est == V_ANULADO && !espera_fim;
        bool recente = fase == F_VEREDITO && j == vez && !espera_fim
                       && (k == anulou_a || k == anulou_b || (anulou_masc >> k & 1));
        // O que segurou a queda treme no lugar, como quem balanca a cabeca.
        if (fase == F_VEREDITO && j == vez && k == resistiu && t_fase < 0.7f)
            x += ((int)(t_fase * 28) % 2) ? 4 : -4;
        if (recente && t_fase < 0.5f) x += (int)(sinf(t_fase * 60) * 3);   // treme enquanto o X entra
        if (e && e->tipo == EV_CAVALO && e->de_j == j && e->de_k == k && p < 0.3f)
            x += (int)(sinf(t_fase * 70) * 3);                      // o Cavalo treme e se abre
        // Anulado: pela sequencia, apaga e o X vinho entra em dois tracos; por
        // um ataque no fim da rodada, sem o X: racha na cor de quem atacou.
        uint16_t golpe = anul && no_desfecho ? vis_golpe_cor[j][k] : 0;
        // Alvo de anulacao agora: pisca antes de cair (com a capa, nao: a
        // bolha segura o golpe e ele fica onde esta).
        bool alvo = e && (e->tipo == EV_ANULA || (e->tipo == EV_ADESIVO && (e->ad == AD_MIRA || (e->ad == AD_RATOEIRA && e->alvo_j != e->de_j))))
                    && e->alvo_j == j && e->alvo_k == k
                    && !(e->bloqueado >> k & 1);
        bool congela = alvo && e->tipo == EV_ANULA && F[e->de_j].tipo[e->de_k] == D_BONECO;   // o gelo prende: nao pisca
        bool engolido = alvo && e->tipo == EV_ANULA && F[e->de_j].tipo[e->de_k] == D_BURACO;  // o Buraco Negro puxa: gira
        if (alvo && !congela && !engolido && p > 0.4f && ((int)(t_fase * 8) % 2 == 0)) continue;
        bool cavalo = e && e->tipo == EV_CAVALO && e->alvo_j == j && (e->mascara >> k & 1);
        if (cavalo && p > 0.6f && ((int)(t_fase * 8) % 2 == 0)) continue;
        // O dado que acabou de valer da um pulinho.
        float pulo = 0;
        if (fase == F_VEREDITO && j == vez && k == f->lancados - 1 && ver_tipo == 0 && t_fase < 0.25f)
            pulo = sinf(t_fase / 0.25f * 3.1416f) * 8;
        if (!anul) pulo += onda_pulo(j, k);
        if (levanta >= 0 && levanta < 1) {      // levantando: sobe, brilha e assenta
            pulo += sinf(levanta * 3.1416f) * 7;
            brilho_passa = levanta;
        }
        if (e && e->tipo == EV_RESSUSCITA && e->de_j == j && e->de_k == k && t_fase < 0.45f)
            pulo += sinf(t_fase / 0.45f * 3.1416f) * 3;   // o Agnus: um pulinho quando a gloria acende
        // Os Jingle Bells tocando: sobem, batem um no outro e voltam.
        if (sinos_agora(e) && e->de_j == j && (e->mascara >> k & 1)) {
            int sx, sy;
            sino_pos(e, p, k, &sx, &sy);
            x += sx - SLOT_X(k);
            pulo += (float)(y - sy);
        }
        // Espelho que so vira no fim: mostra o que tirou ate o evento dele
        // chegar na metade, e entao o numero do rival.
        bool ainda = no_desfecho && vis_espelho[j][k]
                     && !(e && e->tipo == EV_ESPELHO && e->de_j == j && e->de_k == k && p > 0.5f);
        // Ventania: o primeiro dado rodopia mostrando faces ao acaso e
        // assenta no numero novo.
        int face = ainda ? f->cru[k] : f->valor[k];
        float giro = 0;
        // O dado que o Terremoto sacode: o numero de antes ate pousar de novo;
        // no evento, treme, salta rodopiando e cai no numero novo.
        // A Casca de Banana: o dado pisa na casca, desliza de lado, sai voando
        // girando e cai de novo no lugar (com a bolha do Impermeavel, nada).
        bool tremendo = e && e->tipo == EV_TREMOR && e->alvo_j == j && e->alvo_k == k && !e->bloqueado;
        bool escorrega = tremendo && e->ad == AD_CASCA;
        if (no_desfecho && vis_tremor[j][k] && !(tremendo && p >= TREMOR_POUSA)) face = vis_tremor_de[j][k];
        if (escorrega && p < TREMOR_SALTA) {
            float q = fmaxf(0, (p - CASCA_PISA) / (TREMOR_SALTA - CASCA_PISA));
            x += (int)(q * q * CASCA_DESLIZA);
            giro = q * 0.45f;
        } else if (tremendo && p < TREMOR_SALTA) x += (int)(sinf(t_fase * 70) * 3 * p / TREMOR_SALTA);
        else if (tremendo && p < TREMOR_POUSA) {
            float q = (p - TREMOR_SALTA) / (TREMOR_POUSA - TREMOR_SALTA);
            pulo += sinf(q * 3.1416f) * (escorrega ? 32 : 26);
            giro = (1 - q) * 11 + 0.6f;
            if (escorrega) x += (int)((1 - q) * CASCA_DESLIZA);   // no ar, volta para o lugar dele
            if (q < 0.85f) face = face_v(t, f->valor[k]);
        }
        // O Terremoto que age: treme no lugar enquanto a falha corre.
        if (e && e->tipo == EV_TREMOR && e->ad != AD_CASCA && e->de_j == j && e->de_k == k && p < TREMOR_SALTA)
            x += (int)(sinf(t_fase * 90) * 3);
        // A Ficha Coringa: o curinga ate o evento dela; no evento, sobe girando
        // e cai com o numero novo para cima.
        bool virando = e && e->tipo == EV_CORINGA && e->de_j == j && e->de_k == k;
        bool vira_vazia = virando && e->alvo_k >= N_FILA;   // sem nada valido para copiar: treme e e anulada
        face_curinga = f->curinga[k] || f->curinga_nada[k] || (no_desfecho && vis_curinga[j][k] && !(virando && p > CORINGA_VIRA));
        if (vira_vazia && p > 0.2f) x += (int)(sinf(t_fase * 60) * 2 * (1 - p));
        float giro_ficha = -1;                   // a largura aparente da ficha girando (-1: deitada)
        if (virando && !vira_vazia && p > CORINGA_SOBE && p < CORINGA_POUSA) {
            float q = (p - CORINGA_SOBE) / (CORINGA_POUSA - CORINGA_SOBE);
            pulo += sinf(q * 3.1416f) * 22;
            giro_ficha = cosf(q * 5 * 3.1416f);   // duas voltas e meia: cai do outro lado
        }
        // O Carrossel: girando, o numero da mesa agora; no evento dele, para.
        bool parando = e && e->tipo == EV_CARROSSEL && e->de_j == j && e->de_k == k;
        float tq_car = parando ? p * duracao_evento(ev_i) : 0;
        if (f->tipo[k] == D_CARROSSEL) {
            bool girando = f->gira[k] || (no_desfecho && vis_carrossel[j][k] && !(parando && tq_car >= CARROSSEL_PARA));
            float freio = parando ? fminf(1, tq_car / CARROSSEL_PARA) : !girando && vis_car_n[j][k] ? 1 : 0;
            float passo = 1;
            carrossel_giro = carrossel_roda(j, k, girando ? carrossel_vivo(no_desfecho) : 0, freio, &passo);
            if (girando && vis_car_n[j][k]) face = vis_car_n[j][k];
            if (passo < 1) pulo += sinf(passo * 3.1416f) * 2;          // o numero mudou: um pulinho
            if (parando && tq_car >= CARROSSEL_PARA && tq_car < CARROSSEL_PARA + 0.3f)
                pulo += sinf((tq_car - CARROSSEL_PARA) / 0.3f * 3.1416f) * 3;   // parou: assenta no numero
        }
        // O Digital que acabou de entrar: o visor acende.
        if (t == D_DIGITAL && fase == F_VEREDITO && j == vez && k == f->lancados - 1 && t_fase < DIGITAL_ACENDE)
            digital_q = t_fase / DIGITAL_ACENDE;
        if (t == D_DIGITAL && k < f->lancados) digital_bug = digital_bugado(j, k);   // a pane: "BUG" no visor
        if (engolido) {                          // puxado pelo Buraco Negro: gira e chega mais perto
            giro = p * p * 9;
            x += (int)((SLOT_X(e->de_k) - x) * 0.25f * (p < 0.75f ? p / 0.75f : 1));
        }
        if (ventania_agora(j) && k == 0) {
            float q = t_fase / 0.7f;
            giro = (1 - q) * (1 - q) * 9;
            x += (int)(sinf(t_fase * 40 + k) * (1 - q) * 3);
            if (q < 0.7f) face = face_v(t, f->valor[k]);
        }
        marca_nivel = f->fixo[k];
        // O Oculto: "?" ate o evento dele chegar na metade.
        face_escondida = f->escondido[k] || (no_desfecho && vis_oculto[j][k]
                         && !(e && e->tipo == EV_REVELA && e->de_j == j && e->de_k == k && p > 0.5f));
        // Acabou de pousar valendo: com o pulinho, um brilho atravessa o dado.
        if (fase == F_VEREDITO && j == vez && k == f->lancados - 1 && ver_tipo == 0 && t_fase >= 0.05f && t_fase < 0.45f)
            brilho_passa = (t_fase - 0.05f) / 0.4f;
        // A Sanguessuga sugando o de antes incha a cada gole.
        bool suga = fase == F_VEREDITO && j == vez && k == f->lancados - 1 && t == D_SANGUESSUGA
                    && anulou_a >= 0 && t_fase < 0.9f;
        float r_suga = (suga ? R + sanguessuga_gole(t_fase) : R) * (1 + vinheta_pop(j, k));   // (o dado muito bom cresce)
        // A Ficha Velha pagando o seu +4 no fim: a cor volta enquanto ela paga.
        bool paga = e && e->tipo == EV_EXTRA && e->de_j == j && e->de_k == k && t == D_FICHA_VELHA && p > 0.12f && p < 0.92f;
        // O adesivo do lado de cima: a etiqueta, acesa enquanto ele age no fim.
        if (!ainda && giro < 0.5f) {
            ad_face = ad_fila(j, k);
            ad_face_aceso = e && e->tipo == EV_ADESIVO && e->de_j == j && e->de_k == k && (p > 0.3f || (int)(t_fase * 12) % 2 == 0);
            // O Post-it aceso enquanto o dado seguinte rola as duas vezes.
            if (ad_face == AD_POSTIT && (fase == F_ROLANDO || fase == F_ARRUMA) && n_voo && voo[0].dono == j && voo[0].slot == k + 1)
                ad_face_aceso = true;
            // O adesivo que agiu no pouso, aceso enquanto a mesa mostra.
            if (n_pouso && pouso_q[0].j == j && pouso_q[0].k == k && pouso_q[0].ad != AD_DINAMITE   // (a Dinamite nao esta em cima)
                && (t_pouso > 0.25f || (int)(t_fase * 12) % 2 == 0))
                ad_face_aceso = true;
            // A Casca acesa enquanto o lance do oponente escorrega nela.
            if ((fase == F_ROLANDO || fase == F_ARRUMA) && n_voo && voo[0].casca && voo[0].dono == outro(j)
                && k == casca_dado(j, casca_no_dado(outro(j), voo[0].slot)))
                ad_face_aceso = true;
            // O adesivo novo agindo (no fim e no pouso): a ponta descola do dado, o
            // brilho passa no material dele, fica erguido e no fim volta e assenta.
            if (ad_estilo == ADE_NOVO && e && e->tipo == EV_ADESIVO && e->de_j == j && e->de_k == k
                && !(e->modo & (EVM_PAPAGAIO | EVM_RETRATO))) {
                float in = ev_intro(e), q0 = in > 0 ? in / (in + duracao_de(e)) : 0;   // o Carimbo (a Dupla) vem antes
                float pa = p < q0 ? 0 : (p - q0) / (1 - q0);
                ad_face_aceso = p >= q0 && pa < 0.9f;
                if (p >= q0) an_fx_agindo(pa, e->ad == AD_RASPADINHA && !e->copia);
            } else if (ad_estilo == ADE_NOVO && n_pouso && pouso_q[0].j == j && pouso_q[0].k == k && pouso_q[0].ad != AD_DINAMITE) {
                float pa = fminf(1, t_pouso / pouso_dura(&pouso_q[0]));
                ad_face_aceso = pa < 0.9f;
                an_fx_agindo(pa, false);
            }
        }
        // A Dupla Face agindo: o dado vira (achata na horizontal ate mostrar o
        // lado de baixo, com o adesivo dele), fica assim enquanto o de baixo
        // age, e no fim desvira.
        float vira = 1;
        if (e && e->tipo == EV_ADESIVO && e->modo == EVM_DUPLA && e->de_j == j && e->de_k == k && !ainda && giro < 0.5f) {
            const peca_t *pv = peca_fila(j, k);
            float tot = duracao_de(e) + ev_intro(e), tq = p * tot;   // os segundos desde o comeco do evento
            float ang = tq < 0.42f ? tq / 0.42f * 3.1416f : tq > tot - 0.32f ? 3.1416f * (1 + (tq - (tot - 0.32f)) / 0.32f) : 3.1416f;
            vira = cosf(ang);
            if (vira < 0 && pv) {
                int lo = ad_oposto(pv->tipo, f->lado[k]);
                ad_face = ad_no_lado(pv, lo);
                face = remenda_de(j, pv->tipo, pv, lo);
            }
        }
        // A Onda que juntou 9 vira Tsunami no meio do evento dela (e fica).
        int td = t;
        if (t == D_ONDA && no_desfecho && (vis_tsunami[j][k] || (e && e->tipo == EV_ONDA && e->de_j == j && e->de_k == k && p > 0.48f)))
            td = D_TSUNAMI;
        patos_pousou = t == D_PATINHOS;            // na mesa, valendo ou nao: esta vez ja conta
        bala_lancada = t == D_REVOLVER;            // na mesa, valendo ou nao: a bala desta vez ja entrou
        frutas_desta = t == D_PANETONE ? f->fruta[k] : -1;
        if (recente) risca_anima(t_fase);
        sem_risca = golpe != 0;                              // a trinca ja diz
        face_capa = impermeavel(j, k);
        if (giro_ficha > -1) moeda_girando_arte((float)x, y - pulo, r_suga, td, j, giro_ficha, face);
        else if (fabsf(vira) < 0.995f) moeda_girando_arte((float)x, y - pulo, r_suga, td, j, vira, face);   // a Dupla Face virando
        else {
            camaleao_de = t == D_CAMALEAO && t_poder != D_CAMALEAO && k < f->lancados ? t_poder : 0;
            dc_pousado = true;                              // parado, vem do cache (desenho_dado.inc)
            desenha_dado((float)x, y - pulo, r_suga, td, j, giro, face, 2, anul && giro < 0.5f && !paga);
            camaleao_de = 0;
        }
        if (face_capa && giro < 0.5f) {                     // a bolha da capa em volta
            const peca_t *pc = peca_fila(j, k);
            float cresce = 1, forte = 0, onda = 0;
            bool nova = pc && !pc->capa && fase == F_VEREDITO && j == vez && k == F[j].lancados - 1;
            if (nova) cresce = fminf(1, t_fase / 0.35f);    // acabou de tirar o Impermeavel: a bolha se forma
            float tc = t_relogio - vis_capa_t[j][k];        // acabou de segurar um golpe: a luz dele apaga devagar
            if (no_desfecho && vis_capa_t[j][k] > 0 && tc >= 0 && tc < 0.5f) forte = 0.75f * (1 - tc / 0.5f);
            if (fase == F_VEREDITO && j == vez && k == resistiu && t_fase < 0.6f) { forte = 1 - t_fase / 0.6f; onda = t_fase / 0.6f; }
            capa_aura(x, (int)(y - pulo), R, cresce, forte, onda);
        }
        // Grudado pelo Chiclete: o que abriu a sequencia, e o que grudou nesta
        // rodada para abrir a proxima (depois que a bola estoura: desenha_pouso).
        bool goma_pousando = n_pouso && pouso_q[0].ad == AD_CHICLETE && pouso_q[0].j == j && pouso_q[0].k == k;
        if (((k == 0 && f->grudado) || (f->chiclete == k + 1 && !goma_pousando)) && giro < 0.5f)
            chiclete_goma(x, (int)(y - pulo), R, 1);
        bool escondida = face_escondida || face_curinga;     // o "?" ou o curinga para cima: as marcas esperam
        face_capa = false;
        sem_risca = false;
        face_curinga = false;
        carrossel_giro = 0;
        digital_q = 1;
        digital_bug = 0;
        risca_anima(9);
        if (golpe && giro < 0.5f) {                           // as trincas crescem do meio
            float qg = (t_relogio - vis_golpe_t[j][k]) / 0.22f;
            rachadura_em(x, (int)(y - pulo), R, qg < 0 || qg > 1 ? 1 : qg, golpe, C_BARRA);
        }
        patos_pousou = bala_lancada = false;
        frutas_desta = -1;
        if (f->presente[k] && giro < 0.5f) lacinho(x + R - 3, (int)(y - pulo) - R + 2);   // saiu de um Presente
        const peca_t *pl = peca_fila(j, k);                // lacrado pelo Selo: ate o lacre romper (ou desde que fechou)
        bool lacrado = pl && pl->selo;
        if (no_desfecho) lacrado = (lacrado && !(vis_selo[j][0] >> k & 1)) || (vis_selo[j][1] >> k & 1);
        if (lacrado && giro < 0.5f && !f->presente[k]) lacre_cera(x + R - 4, (int)(y - pulo) - R + 4, 4, 0);
        if (suga) sanguessuga_gotas(SLOT_X(anulou_a), x, y, t_fase);
        if (anul && no_desfecho && vis_gelo[j][k]) gelo_sobre(x, (int)(y - pulo), 0.8f);   // congelado pelo Boneco
        if (no_desfecho && (vis_fragil[j] >> k & 1) && giro < 0.5f) rachadura(x, (int)(y - pulo), R, 1);   // o Fragil rachou
        face_escondida = false;
        marca_nivel = -1;
        // A copia do Coringa: uma carta de baralho no canto - o dado e seu, nao dele.
        if (coringa_joga(j) && k == 3 && f->idx[k] == -1) {
            int cx2 = x - R - 2, cy2 = (int)(y - pulo) - R - 4;
            gfx_rect(cx2 - 1, cy2 - 1, 9, 12, C_BARRA);
            gfx_rect(cx2, cy2, 7, 10, C_BRANCO);
            gfx_rect(cx2 + 3, cy2 + 2, 1, 6, C_REAL); gfx_rect(cx2 + 2, cy2 + 3, 3, 4, C_REAL); gfx_rect(cx2 + 1, cy2 + 4, 5, 2, C_REAL);
        }
        if (!anul && t_onda >= 0 && j == onda_j && k < onda_n && onda_nivel >= 2 && t_onda < 0.9f)
            faiscas(x, (int)(y - pulo), t_onda + k * 0.3f, C_AMARELO);
        // Durante a sequencia: o dado que tirou o que o poder dele pede brilha.
        if (!no_desfecho && fase != F_FIM && giro < 0.5f) {
            int arm = poder_armado(j, k);
            if (arm) {
                brilho_poder((float)x, y - pulo, R, t, giro, arm == 1);
                anima_fixo = f->fixo[k];
                anima_poder(x, (int)(y - pulo), R, t_poder, k * 0.37f + j * 0.19f);   // e o desenho do que ele vai fazer
                anima_fixo = -1;
            }
        }
        // O ciclo cosmico valendo: uma estrelinha gira em volta dele (terminando
        // a rodada assim, evolui; se cair, ela some).
        if (cosmico(t) && t != D_UNIVERSO && !anul && est != V_ROUBADO && f->idx[k] >= 0 && k < f->lancados
            && fase != F_FIM && giro < 0.5f)
            cosmo_orbita(x, (int)(y - pulo), R, t);
        if ((mira[j] >> k & 1) && !anul && giro < 0.5f) mira_sobre(x, (int)(y - pulo), R);
        // O Agnus armado: cada anulado do dono ganha a aureola miuda (vai voltar no fim).
        if (anul && !no_desfecho && fase != F_FIM && giro < 0.5f && !poder_armado(j, k) && agnus_armado(j) >= 0)
            aureola_miuda(x, (int)(y - pulo) - R - 4, k * 0.9f);
        // A conquista que este dado ajudou a abrir: o aro de ouro e as estrelinhas.
        if (j == 0 && k < f->lancados && (cq_brilho_agora() >> k & 1) && giro < 0.5f) cq_dado_brilha(x, (int)(y - pulo), R, k);
        // As protecoes de agora: lancado, conta a Ancora.
        if (!anul && giro < 0.5f && vis_est[j][k] != V_ROUBADO) {
            bool la = k < f->lancados;
            marca_protecao((float)x, y - pulo, R, la ? firme(j, k) : nao_anulavel_t(t), la ? nao_roubavel(j, k) : nao_roubavel_t(t));
        }
        // Preso pela Ancora: dois elos de corrente ligam o dado a ela.
        if (f->ancora[k] && !anul && vis_est[j][k] != V_ROUBADO) {
            int mx = (SLOT_X(k - 1) + x) / 2, my = (int)(y - pulo);
            for (int i = -1; i <= 1; i++) {      // tres elos, deitado, em pe, deitado
                int ex = mx + i * 7;
                if (i == 0) { gfx_rect(ex - 2, my - 4, 5, 9, C_PRATA); gfx_rect(ex - 1, my - 2, 3, 5, C_FELTRO_ESC); }
                else        { gfx_rect(ex - 4, my - 2, 9, 5, C_PRATA); gfx_rect(ex - 2, my - 1, 5, 3, C_FELTRO_ESC); }
            }
        }
        // Petrificado pela Medusa (ou alcancado agora pela onda dela): a borda
        // de pedra e duas rachaduras.
        bool pedra = no_desfecho && (vis_pedra[j][k] || (e && e->tipo == EV_MEDUSA && e->de_j == j
                     && (e->mascara >> k & 1) && t_fase / duracao_evento(ev_i) > 0.1f + 0.45f * abs(k - e->de_k) / 3.0f));
        if (pedra) {
            int yy = (int)(y - pulo);
            aro(x, yy, C_CINZA);
            gfx_linha_grossa(x - R / 2, yy - R / 2, x - 2, yy + 1, 1, C_EBANO);
            gfx_linha_grossa(x - 2, yy + 1, x + 1, yy + R / 2, 1, C_EBANO);
            gfx_linha_grossa(x + R / 3, yy - R / 2, x + R / 5, yy - 2, 1, C_EBANO);
        }
        // Cortado pelo Sabotador: uma linha tracejada na diagonal; vale metade.
        if (no_desfecho && vis_corte[j][k] && !anul)
            for (int i = 0; i < 2 * R; i += 5)
                gfx_linha_grossa(x - R + i, (int)(y - pulo) - R + i, x - R + i + 3, (int)(y - pulo) - R + i + 3, 2, C_VINHO_CLR);
        // Acabou de pousar: o Eco faz ondas do primeiro dado ate ele; o Calibre
        // mostra a mira sobre o dado que ele subiu.
        if (fase == F_VEREDITO && j == vez && k == f->lancados - 1 && t_fase < 0.7f) {
            if (t == D_ECO && f->tag_num[k][0] == '=') {
                int p0 = 0;
                while (p0 < k && f->est[p0] != V_VALIDO) p0++;
                for (int o = 0; o < 3; o++) {
                    float q = t_fase / 0.5f - o * 0.15f;
                    if (q < 0 || q > 1) continue;
                    int cx2 = SLOT_X(p0) + (int)((x - SLOT_X(p0)) * q);
                    for (int a = -4; a <= 4; a++) {
                        float an = a * 0.15f;
                        gfx_rect(cx2 + (int)(cosf(an) * 10), (int)(y - pulo) + (int)(sinf(an) * 10), 2, 2,
                                 gfx_mistura(C_AZUL, C_FELTRO, (int)(q * 60)));
                    }
                }
            }
            // Depois de uma Ponte (ou de um Corretivo, ou de um Transparente): o
            // arco tracejado sai do dado com que este se compara e passa por cima dela.
            if (k > 0 && t != D_PONTE) {
                int a = anulou_a >= 0 && anulou_a < k ? anulou_a : ultimo_da_regra(j, f->est, k);
                bool ponte = false, corretivo = false, transp = false, bug = false;
                for (int i = a + 1; a >= 0 && i < k; i++) {
                    ponte |= f->tipo[i] == D_PONTE;
                    corretivo |= f->est[i] == V_VALIDO && ad_fila(j, i) == AD_CORRETIVO;
                    bug |= f->est[i] == V_VALIDO && digital_bugado(j, i);
                    transp |= f->est[i] == V_VALIDO && sequencia_nao_ve(j, i) && !digital_bugado(j, i);
                }
                if (ponte || corretivo || transp || bug) {
                    uint16_t c_arco = ponte ? cor_dado(D_PONTE) : corretivo ? ADESIVO[AD_CORRETIVO].fundo
                                    : transp ? ADESIVO[AD_TRANSPARENTE].fundo : RGB(255, 74, 58);   // (o Digital com pane: o vermelho do BUG)
                    int x0 = SLOT_X(a), yy = (int)(y - pulo) - R - 4;
                    float q = t_fase / 0.35f;
                    for (int d = 0; d <= 24; d++) {
                        float s = d / 24.0f;
                        if (s > q || d % 3 == 2) continue;            // tracejado, nascendo de a para k
                        int px = x0 + (int)((x - x0) * s), py = yy - (int)(sinf(s * 3.1416f) * 18);
                        gfx_rect(px - 1, py - 1, 2, 2, gfx_mistura(c_arco, C_FELTRO, (int)(t_fase / 0.7f * 60)));
                    }
                }
            }
            // A Furia: tirou 4 a 6, as chamas sobem dela; tirou 1 ou 2, solta fumaca.
            if (t == D_FURIA && (f->valor[k] >= FURIA_DE || f->valor[k] <= FURIA_ATE)) {
                bool brava = f->valor[k] >= FURIA_DE;
                for (int i = 0; i < 14; i++) {
                    float q = fmodf(t_fase * 1.8f + i * 0.09f, 1.0f);
                    int px = x - R + 2 + (i * 29) % (2 * R - 4) + (int)(sinf(t_fase * 9 + i) * 2);
                    int py = (int)(y - pulo) + R / 3 - (int)(q * (2 * R + 14));
                    int tam = q < 0.4f ? 4 : q < 0.75f ? 3 : 2;
                    uint16_t c = brava ? (i % 3 ? C_FOGO : C_AMARELO) : (i % 2 ? C_CINZA : C_MARFIM_S);
                    gfx_rect(px, py, tam, tam, gfx_mistura(c, C_FELTRO, (int)(q * 40)));
                }
            }
            if (f->calibre[k]) {
                int rr = R + 6 - (int)(t_fase * 8), yy = (int)(y - pulo);
                for (int a = 0; a < 32; a++) {
                    float an = a * 0.19635f;
                    gfx_rect(x + (int)(cosf(an) * rr), yy + (int)(sinf(an) * rr), 1, 1, C_VERMELHO);
                }
                gfx_rect(x - rr - 4, yy, 6, 1, C_VERMELHO); gfx_rect(x + rr - 1, yy, 6, 1, C_VERMELHO);
                gfx_rect(x, yy - rr - 4, 1, 6, C_VERMELHO); gfx_rect(x, yy + rr - 1, 1, 6, C_VERMELHO);
            }
        }
        // Protegido contra ataques pelo dono (Couraca: nao e anulado; Ima: nao
        // e roubado): o medalhao do amuleto no pe do dado.
        if (!anul && modo == M_DESAFIO) {
            int n = 0;
            if (tem_am(j, A_COURACA)) desenha_amuleto(x + R - 1 - 13 * n++, (int)(y - pulo) + R - 2, 6, A_COURACA, false);
            if (tem_am(j, A_IMA))     desenha_amuleto(x + R - 1 - 13 * n++, (int)(y - pulo) + R - 2, 6, A_IMA, false);
        }
        // As marcas (marcas_dado). Do proprio dado, as etiquetas dele, cada
        // tipo no seu lugar (fila.inc: tag_num e tag_mais); o multiplicador
        // dele (o x2 do Dobro, o x3 dos Patinhos) e o +2 do Copiador e o +6
        // do Ferreiro so valem no fim e vem com o que os outros dao. Esse
        // vem da previa (apagado: o que ja esta na mesa promete, como o +1 da
        // Rena e o x2 do Eletronico; valendo agora mas caindo no fim, por um
        // ataque do rival, o que ele perde) ou, no desfecho, de quando
        // acontece (aceso, e assim fica ate o fim da partida).
        bool propria = td == t && !escondida;    // a Onda que virou Tsunami ja nao guarda; o Oculto virado nao conta nada
        char m_valor[16] = "", m_soma[2][12] = { "", "" }, m_mult[8] = "";
        bool m_soma_fim[2] = { false, false }, m_mult_fim = false;
        if (ainda) snprintf(m_valor, sizeof m_valor, "=?");
        else if (propria) snprintf(m_valor, sizeof m_valor, "%s", f->tag_num[k]);
        if (propria) snprintf(m_soma[0], sizeof m_soma[0], "%s", f->tag_mais[k]);
        int b_fim = 0, m_fim = 0;
        if (previa && f->est[k] == V_VALIDO && !escondida) {
            if (pv.est[j][k] == V_VALIDO) { b_fim = pv.bonus[j][k]; m_fim = pv.mult[j][k]; }
            else b_fim = -(valor_pontos(j, k) + f->bonus[k]);
        } else if (no_desfecho || fase == F_FIM) { b_fim = vis_bonus[j][k]; m_fim = vis_mult[j][k]; }
        if (b_fim) {
            int i = m_soma[0][0] ? 1 : 0;
            snprintf(m_soma[i], sizeof m_soma[i], "%+d", b_fim);
            m_soma_fim[i] = previa;
        }
        if (m_fim > 1) { snprintf(m_mult, sizeof m_mult, "x%d", m_fim); m_mult_fim = previa; }
        // Egoista chegando: uma onda purpura se abre dele e derruba os outros.
        if (fase == F_VEREDITO && j == vez && k == f->lancados - 1 && t == D_EGOISTA
            && anulou_masc && t_fase < 0.9f) {
            for (int o = 0; o < 2; o++) {
                int rr = (int)(t_fase * 260) - o * 26;
                if (rr <= R_DADO) continue;
                for (int a = 0; a < 48; a++) {
                    float an = a * 0.1309f;
                    gfx_rect(x + (int)(cosf(an) * rr), y + (int)(sinf(an) * rr * 0.45f), 3, 3, C_EGO);
                }
            }
        }
        if (fase == F_VEREDITO && j == vez && k == f->lancados - 1 && ver_tipo == 0) {
            aro(x, y, C_OURO);
            // Trevo com 4: SORTE em dourado, com faiscas em volta.
            if (t == D_TREVO && f->valor[k] == 4) {
                int ty = j == baixo ? y - R - 34 : y + R + 12;
                gfx_rect(x - 28, ty - 2, 56, TXT_H + 4, C_BARRA);
                txt_c(x, ty, "SORTE", C_OURO, true);
                for (int i = 0; i < 6; i++) {
                    float a = t_fase * 5 + i * 1.0472f;
                    int sx = x + (int)(cosf(a) * 36), sy = y + (int)(sinf(a) * 32);
                    gfx_rect(sx - 3, sy, 7, 1, C_OURO);
                    gfx_rect(sx, sy - 3, 1, 7, C_OURO);
                }
            }
        }
        bool sino = sinos_agora(e) && e->de_j == j;    // os sinos voando: o aro de quem age nao segue
        if (e && e->de_j == j && e->de_k == k && !sino) aro(x, y, C_VINHO_CLR);   // quem age
        if (e && e->tipo == EV_VAMPIRO && e->alvo_j == j && (e->mascara >> k & 1) && p > 0.15f + k * 0.08f)
            aro(x, y, C_VINHO_CLR);              // o Vampiro bebe deste
        if (alvo || (cavalo && p > 0.3f)) aro(x, y, C_VINHO_CLR);
        // Capitao: o galao pousou neste dado.
        if (capitao_agora(e) && e->de_j == j && (e->mascara >> k & 1)
            && p > capitao_sai(e, k) + CAPITAO_VOO) {
            aro(x, y, C_OURO);
            galao(x, y - R - 7);
        }
        // Checkpoint: depois que a bandeira sobe, os dados depois dele acendem.
        if (e && e->tipo == EV_EXTRA && e->de_j == j && (e->mascara >> k & 1)
            && F[j].tipo[e->de_k] == D_CHECKPOINT && p > 0.3f + 0.08f * (k - e->de_k)) {
            aro(x, y, C_OURO);
            faiscas(x, y, t_fase + k * 0.3f, C_AMARELO);
        }
        // Martir, Hexa e Domino: os dados que recebem acendem quando a luz chega.
        if (e && e->tipo == EV_EXTRA && e->de_j == j && (e->mascara >> k & 1)) {
            int td = F[j].tipo[e->de_k];
            float chega = td == D_MARTIR ? 0.6f + k * 0.06f : td == D_DOMINO ? 0.45f : td == D_HEXA ? 0.38f
                        : td == D_LEQUE ? LEQUE_ABRE + 0.06f + 0.05f * abs(k - e->de_k) : 2;
            if (p > chega) { aro(x, y, C_OURO); faiscas(x, y, t_fase + k * 0.3f, C_AMARELO); }
        }
        if (e && e->tipo == EV_EXTRA && e->de_j == j && F[j].tipo[e->de_k] == D_PUXA_FILA
            && p > 0.1f + 0.12f * k && p < 0.95f)
            aro(x, y, C_OURO);
        // Bonus e multiplicadores: aro dourado nos dados que recebem.
        if (e && (e->tipo == EV_BONUS || e->tipo == EV_MULT || e->tipo == EV_JACKPOT) && e->de_j == j
            && (e->mascara >> k & 1) && p > (treno_agora(e) ? treno_chega(e, k) : 0.2f)) {
            bool perde = e->tipo == EV_BONUS && e->por_dado[k] < 0;     // Tudo ou Nada com 1
            aro(x, y, perde ? C_VINHO_CLR : C_OURO);
            if (!perde) faiscas(x, y, t_fase + k * 0.3f, C_AMARELO);
        }
        if (e && e->tipo == EV_BONUS && e->de_j == j && e->de_k == k) aro(x, y, C_OURO);
        // Esperanca dobrando: um leque de luz se abre por tras dela, de baixo.
        if (e && e->tipo == EV_MULT && e->de_j == j && (e->mascara >> k & 1) && t == D_ESPERANCA && p < 0.95f) {
            float q = p < 0.3f ? p / 0.3f : 1, some = p > 0.75f ? (0.95f - p) / 0.2f : 1;
            for (int i = 0; i < 9; i++) {
                float an = 3.1416f + (i + 0.5f) * 3.1416f / 9;
                int r0 = R + 4, r1 = R + 4 + (int)(q * (i % 2 ? 14 : 22));
                gfx_linha_grossa(x + (int)(cosf(an) * r0), y + 6 + (int)(sinf(an) * r0),
                                 x + (int)(cosf(an) * r1), y + 6 + (int)(sinf(an) * r1), 1,
                                 gfx_mistura(i % 2 ? C_VENTO : C_AMARELO, C_FELTRO, (int)((1 - some) * 90)));
            }
        }
        // Marcado pelo fogo: aro em brasa ate o fim da rodada.
        if (no_desfecho && (vis_queima[j][k] ||
            (e && e->tipo == EV_FOGO && e->alvo_j == j && e->alvo_k == k && p > 0.35f && !(e->bloqueado >> k & 1))))
            aro(x, y, ((int)(t_fase * 10) % 2) ? C_FOGO : C_BRASA);
        if (e && (e->tipo == EV_FOGO || e->tipo == EV_SEMENTE) && e->de_j == j && e->de_k == k)
            aro(x, y, e->tipo == EV_FOGO ? C_FOGO : C_VERDE);
        if (e && e->tipo == EV_EXTRA && e->de_j == j && e->de_k == k && !sino) aro(x, y, cor_dado(t));
        if (espera_fim) {                                  // o fim decide: um "?" balancando em cima
            int qy = (int)(y - pulo) - R - 28 + (int)(sinf(t_relogio * 3.2f + k) * 2);
            txt_sombra_c(x, qy, "?", C_OURO, 2);
        }
        if (!anul) {                                       // por cima dos aros
            bool alto = (giro < 0.5f && vis_est[j][k] != V_ROUBADO && (firme(j, k) || nao_roubavel(j, k)))
                        || (coringa_joga(j) && k == 3 && f->idx[k] == -1);
            bool pe = modo == M_DESAFIO && (tem_am(j, A_COURACA) || tem_am(j, A_IMA));
            marcas_dado(x, (int)(y - pulo), m_valor, m_soma, m_soma_fim, m_mult, m_mult_fim, alto, pe);
        }
    }
    // Rajadas da Ventania saindo dela e passando ate o primeiro dado.
    if (ventania_agora(j))
        for (int i = 0; i < 7; i++) {
            float q = t_fase / 0.7f;
            float alcance = (float)(SLOT_X(f->lancados - 1) - SLOT_X(0) + 90);
            int xs = SLOT_X(f->lancados - 1) + 10 - (int)fmodf(t_fase * 500 + i * 61, alcance);
            int ys = y - 24 + i * 8;
            gfx_rect(xs, ys, 30 + (i % 3) * 10, 1, gfx_mistura(C_VENTO, C_FELTRO, 30 + (int)(q * 60)));
        }
    // O par que se anulou fica unido por um traco.
    if (fase == F_VEREDITO && j == vez && anulou_a >= 0 && anulou_b >= 0)
        gfx_rect(SLOT_X(anulou_a) + R + 4, y - 2, SLOT_X(anulou_b) - SLOT_X(anulou_a) - 2 * R - 8, 5,
                 C_VINHO_CLR);

    // Dados roubados por este jogador, a esquerda da fila.
    if (no_desfecho)
        for (int i = 0; i < vis_nroubo[j]; i++) {
            roubado_t *r = &vis_roubo[j][i];
            int rx = ROUBO_X(i);
            if (e && e->tipo == EV_CAVALO && e->alvo_j == j && r->tipo == D_CAVALO && p < 0.3f)
                rx += (int)(sinf(t_fase * 70) * 3);               // o Cavalo roubado treme e se abre
            marca_nivel = r->tipo == D_JINGLE ? r->fixo : -1;   // a copia do Jingle leva o laco verde
            dc_pousado = true;
            desenha_dado((float)rx, (float)y, R_ROUBO, r->tipo, r->de_j, 0, r->valor, 2, r->anulado);
            marca_nivel = -1;
        }

    if (f->lancados || vis_nroubo[j] || (previa && pv.bruto[j] != 0)) {
        char s[16];
        // O numero conta ate o valor de verdade (hora.inc); a cada passo da
        // um pulinho e acende: dourado subindo, vinho descendo.
        const contador_t *pc = &placar_c[j];
        snprintf(s, sizeof s, "%d", pc->mostra);
        // No resultado o placar fala sozinho: o de quem levou fecha as
        // cantoneiras e ganha a plaquinha; o zero treme e pisca em vinho; no
        // empate os dois acendem iguais.
        bool res = fase == F_RESULTADO, zero = res && zerou == j, empate = res && venc_mao == 2;
        int sx = zero && t_fase < 0.7f ? (int)(sinf(t_fase * 48) * 3 * (1 - t_fase / 0.7f)) : 0;
        // O tranco de um salto (hora.inc): treme, mais forte quanto maior.
        float tranco = tranco_forca(j);
        int ty = 0;
        if (tranco > 0) {
            float amp = 1.2f + 3.8f * tranco_nv[j];
            sx += (int)lroundf(sinf(tranco_t[j] * 70) * amp * tranco);
            ty = (int)lroundf(cosf(tranco_t[j] * 53) * amp * 0.6f * tranco);
        }
        uint16_t c = (res && venc_mao == j) ? J[j].cor
                   : (j == vez && !no_desfecho ? C_MARFIM : C_TEXTO_M);
        if (zero) c = t_fase < 1.2f && (int)(t_fase * 6) % 2 ? C_BRANCO : C_VINHO_CLR;
        if (empate) c = C_MARFIM;
        float calor = placar_calor(pc->mostra), pulso = calor > 0 ? placar_pulso(calor) : 0;
        float q = calor > 1 ? 1 : calor;
        if (q >= 0.45f) c = rampa_ouro(3 + pulso * (q - 0.45f) * 2.2f);   // os numeros: amarelo, pulsando ao branco
        if (pc->pulo > 0) c = gfx_mistura(c, pc->sinal > 0 ? C_OURO : C_VINHO_CLR, (int)(pc->pulo * 80));
        if (tranco > 0)                           // o clarao do salto: o numero vai ao branco e volta
            c = gfx_mistura(c, tranco_n[j] >= TRANCO_ENORME && tranco_t[j] > 0.12f ? C_FOGO : C_BRANCO, (int)(tranco * 100));
        ui_painel(PLACAR_X - 34 + sx, y - 26 + ty, 68, 50);
        placar_caixa(j, PLACAR_X - 34 + sx, y - 26 + ty, 68, 50);
        if (tranco > 0.25f)                       // e a moldura acende junto
            ui_contorno(PLACAR_X - 32 + sx, y - 24 + ty, 64, 46,
                        tranco_n[j] >= TRANCO_ENORME ? ((int)(tranco_t[j] * 20) % 2 ? C_FOGO : C_AMARELO) : C_BRANCO);
        if (zero) ui_contorno(PLACAR_X - 32 + sx, y - 24, 64, 46, t_fase < 1.2f && (int)(t_fase * 6) % 2 ? C_VINHO : C_VINHO_CLR);
        if (empate) ui_cantos(PLACAR_X - 34, y - 26, 68, 50, C_MARFIM_S);
        if (calor > 0) {                          // esquentando: o filete e a luz em volta
            ui_contorno(PLACAR_X - 32, y - 24, 64, 46, rampa_ouro(1 + q * 2 + pulso * q));
            placar_halo(PLACAR_X - 34, y - 26, 68, 50, calor, pulso);
        }
        bool vence = res ? venc_mao == j : vence_j == j;   // passou do alvo (ou levou): a rodada e dele
        if (vence) {                              // as cantoneiras chegam de longe, fecham e respiram
            float tv = res ? t_fase : t_vence;
            int a = tv < 0.45f ? (int)((1 - tv / 0.45f) * 14) : 0;
            ui_cantos_em(PLACAR_X - 34, y - 26, 68, 50, C_OURO, 3 + a + ui_respira());
            c = C_OURO;
        }
        if (vence)                                // a plaquinha de latao, presa na beira do placar
            ui_plaqueta(PLACAR_X, (j == baixo ? y + 24 : y - 26) - UI_PLAQUETA_H / 2, "VENCE", C_OURO);
        // ("pontos": acima do placar de cima; no de baixo, entre a caixa e o filete dourado do feltro, sem encostar nele)
        else txt_c(PLACAR_X, y - 42 + (j == baixo ? (gfx_letra_e_maior() ? 62 : 61) : 0), "pontos", C_TEXTO_M, false);
        int salta = tranco > 0 ? (int)lroundf(tranco * (tranco_n[j] >= TRANCO_ENORME ? 5 : 3)) : 0;   // o numero pula com o salto
        txt_c2(PLACAR_X + sx, y - 20 + ty - (pc->pulo > 0.4f ? 2 : 0) - salta, s, c);
        if (calor > 1) placar_faiscas(PLACAR_X - 34, y - 26, 68, 50, calor - 1);
        placar_tranco(j, PLACAR_X - 34 + sx, y - 26 + ty, 68, 50);
        // Ao lado, apagado: quanto fica depois dos bonus e dos ataques que ja
        // estao na mesa. Pode ser negativo (Espinhoso, Pirata, Maldito do rival).
        // Com um Oculto (uma Ficha Coringa, um Carrossel) ainda por mostrar, o
        // numero vem com "?": o fim ainda pode muda-lo.
        bool falta = false;
        for (int k = 0; k < f->lancados && k < N_FILA; k++) if (corta_sequencia(j, f->est, k)) falta = true;
        if (previa && (falta || pv.bruto[j] != placar_real(j))) {
            snprintf(s, sizeof s, falta ? "(%d?)" : "(%d)", pv.bruto[j]);
            txt(PLACAR_X + 38, y - 10, s, gfx_mistura(C_TEXTO_M, C_FELTRO, 25), false);
        }
        if (carta_posta(j) || tem_escondido(j))   // a carta do Coringa ou um Oculto ainda vai virar
            txt(PLACAR_X + 38, y - 26, "+?", C_OURO, false);
    }
}

// O Infectado e o Barro pegam num dado da bolsa: ele pula dela para a beira
// da mesa (a esquerda do placar, sem cobrir nada), com o lado que pegou para
// cima, e volta para dentro no fim. vida 0..1 (sobe com a mola, fica e
// afunda); cola: o adesivo novo (ad) ja esta no lado, piscando; pulo: o tapa
// (o barro chegando), em pixels; capa: a bolha do Impermeavel em volta dele
// (< 0: sem bolha; 0..1: o quanto ela acende segurando o golpe, com a onda).
// (*ox, *oy): onde ele fica, mesmo antes de aparecer.
#define PEGA_DX   40                         // a esquerda da bolsa
#define PEGA_SOBE 48                         // e o quanto ele sobe dela
static int pega_lado(uint32_t m) { int l = 0; while (l < 31 && !(m >> l & 1)) l++; return l; }
static void pega_mostra(int q, int i, int l, int ad, float vida, bool cola, float pulo, float capa, float onda, int *ox, int *oy)
{
    int dir = q == baixo ? -1 : 1, bx = bolsa_x() - PEGA_DX, by = bolsa_y(q);
    float s = vida < 0.18f ? sai_mola(vida / 0.18f) : vida > 0.86f ? fmaxf(0, 1 - (vida - 0.86f) / 0.14f) : 1;
    *ox = bx;
    *oy = by + dir * PEGA_SOBE;
    if (vida <= 0 || s <= 0.04f || i < 0 || i >= J[q].n_col) return;
    const peca_t *pc = &J[q].col[i];
    int y = by + dir * (int)(14 + (PEGA_SOBE - 14) * s) + (int)pulo;
    float r = 4 + 10 * s;
    if (vida < 0.22f) {                                       // a boca da bolsa solta um sopro de poeira
        float q2 = vida / 0.22f;
        for (int k = 0; k < 8; k++) {
            float an = k * 0.785f + 0.4f, d = 6 + q2 * 14;
            if ((k + (int)(q2 * 6)) % 3 == 0) continue;
            gfx_rect(bx + (int)(cosf(an) * d), by + dir * 10 + (int)(sinf(an) * d * 0.5f), 2, 2,
                     q2 < 0.6f ? C_TEXTO_M : C_SOMBRA);
        }
    }
    gfx_disco(bx + 2, y + (int)r - 1, (int)(r * 0.8f), C_SOMBRA);
    ad_face = cola ? ad : ad_no_lado(pc, l) == ad ? AD_NADA : ad_no_lado(pc, l);   // (o Infectado do pouso ja esta colado)
    ad_face_aceso = cola && (int)(t_fase * 8) % 2 == 0;
    marca_nivel = pc->tipo == D_JINGLE ? pc->fixo : -1;      // a copia do Jingle leva o laco verde
    desenha_dado((float)bx, (float)y, r, pc->tipo, q, 0, pc->tipo == D_QUEBRADO ? (int8_t)pc->fixo : l, 2, false);
    marca_nivel = -1;
    if (capa >= 0) capa_aura(bx, y, r, s, capa, onda);
}
// O que aconteceu com o dado da bolsa, a esquerda dele, na letra dos
// numeros (q: 0..1, sobe um nadinha e some no fim).
static void pega_rotulo(int ox, int oy, float q, const char *t, uint16_t c)
{
    if (q <= 0 || q >= 1) return;
    int x = ox - 20 - gfx_largura(t, 1), y = oy - 11 - (int)(q * 4);
    gfx_texto(x + 1, y + 1, t, C_SOMBRA, 1, true);
    gfx_texto(x, y, t, c, 1, true);
}

// O Chiclete: a goma que prende o dado (em x, y, de raio r) na mesa - a poca
// rosa em volta da base (so fora do dado) e os fios esticados dos lados ate
// ela, balancando. q (0..1): a goma escorrendo ate grudar.
static void chiclete_goma(int x, int y, int r, float q)
{
    if (q <= 0) return;
    int cy = y + r - 2, ax = (int)((r + 7) * q), ay = 2 + (int)(4 * q);
    for (int yy = -ay; yy <= ay; yy++)
        for (int xx = -ax; xx <= ax; xx++) {
            float e = (float)(xx * xx) / (float)(ax * ax + 1) + (float)(yy * yy) / (float)(ay * ay + 1);
            if (e > 1) continue;
            int px = x + xx, py = cy + yy, dx = px - x, dy = py - y;
            if (dx * dx + dy * dy < (r - 1) * (r - 1)) continue;           // o dado por cima
            uint16_t c = e > 0.62f ? C_VINHO_CLR : C_ROSA;
            if (yy == -ay / 2 && (px + (int)(t_relogio * 3)) % 5 == 0) c = C_BRANCO;   // o brilho da goma
            gfx_pixel(px, py, c);
        }
    if (q < 0.4f) return;
    float ba = sinf(t_relogio * 2.2f) * 1.5f;
    for (int s = -1; s <= 1; s += 2) {                                     // os fios, um de cada lado
        int x0 = x + s * (r - 3), y0 = y + r / 3, x1 = x + s * (r + 4), y1 = cy + 1;
        for (int i = 0; i <= 8; i++) {
            float u = i / 8.0f;
            int px = x0 + (int)((x1 - x0) * u + sinf(u * 3.1416f) * (s * 2 + ba)), py = y0 + (int)((y1 - y0) * u);
            gfx_pixel(px, py + 1, C_VINHO);
            gfx_pixel(px, py, C_ROSA);
        }
    }
    gfx_disco(x + r - 4, y + r - 4, 2, C_ROSA);                           // e um pingo de goma na quina
    gfx_pixel(x + r - 5, y + r - 5, C_BRANCO);
}

// A Casca de Banana caida no feltro, com o pe (x, y) no meio de baixo: o
// cabinho marrom, o miolo da casca e as tres tiras abertas no chao -
// amarelas por fora, a beira de baixo no tom escuro, o branco de dentro e as
// pontas marrons -, com a sombra pontilhada. esmagada (0..1): pisada,
// achatando; espelho: virada para o outro lado.
static void casca_desenha(int x, int y, float esmagada, bool espelho)
{
    static const uint16_t AM[3] = { RGB(246, 222, 132), RGB(228, 194, 106), RGB(190, 156, 86) };
    int s = espelho ? -1 : 1;
    float h = 1 - 0.45f * esmagada;
    for (int dy = -2; dy <= 3; dy++)                                       // a sombra pontilhada no feltro
        for (int dx = -17; dx <= 18; dx++)
            if (((x + dx + y + dy) & 1) == 0 && abs(dx) < 17 - dy * 3) gfx_pixel(x + dx + 2, y + dy + 2, C_SOMBRA);
    // as tiras (do miolo ate a ponta): a de tras, as dos lados e a do meio, mais curta
    static const int8_t TIRA[4][5] = { { 0, -9, 3, -14, 1 }, { -2, -8, -16, 1, 0 }, { 2, -8, 16, 1, 0 }, { 0, -7, 4, 3, 2 } };
    for (int t = 0; t < 4; t++) {
        int x0 = x + s * TIRA[t][0], y0 = y + (int)(TIRA[t][1] * h), x1 = x + s * TIRA[t][2], y1 = y + (int)(TIRA[t][3] * h);
        uint16_t c = AM[TIRA[t][4] == 1 ? 2 : TIRA[t][4] == 2 ? 1 : 0];
        gfx_linha_grossa(x0, y0 + 1, x1, y1 + 1, 5, C_BARRA);              // o contorno
        gfx_linha_grossa(x0, y0, x1, y1, 4, c);
        gfx_linha_grossa(x0, y0 + 1, x1, y1 + 1, 1, AM[2]);                // a beira de baixo, na sombra
        if (t) gfx_linha(x0 + (x1 - x0) / 4, y0 - 1 + (y1 - y0) / 4, x0 + (x1 - x0) * 2 / 3, y0 - 1 + (y1 - y0) * 2 / 3, C_MARFIM);   // o branco de dentro
        gfx_rect(x1 - 1, y1 - 1, 3, 3, C_BARRA);                           // a ponta marrom
        gfx_rect(x1 - 1, y1 - 1, 2, 2, RGB(106, 86, 44));
    }
    int cy = y - (int)(10 * h);                                            // o miolo e o cabinho
    gfx_disco(x, cy, 5, C_BARRA);
    gfx_disco(x, cy, 4, AM[0]);
    gfx_disco(x + s, cy + 1, 2, AM[1]);
    gfx_rect(x - 2 * s - (s < 0 ? 1 : 0), cy - 2, 2, 2, C_BRANCO);         // o brilho
    gfx_rect(x - 1, cy - 9, 4, 5, C_BARRA);
    gfx_rect(x, cy - 8, 2, 4, RGB(106, 86, 44));
    gfx_pixel(x, cy - 8, RGB(150, 122, 62));
}
// O escorregao do fim da rodada: a casca sai do dado dela (de) num arco e
// cai no feltro junto do dado do oponente (alvo); ele pisa, desliza (os
// riscos do deslize atras), voa girando e cai de novo no lugar (desenha_fila).
// Com a bolha do Impermeavel, a casca bate nela e espirra para longe.
static void capa_segura(int x, int y, float q, uint16_t c);
static void casca_no_evento(const evento_t *e, float p)
{
    if (e->alvo_k >= N_FILA) return;
    int ox = SLOT_X(e->de_k), oy = zona(e->de_j), bx = SLOT_X(e->alvo_k), by = zona(e->alvo_j);
    int dir = e->de_j == baixo ? -1 : 1;
    int cx = bx - R_DADO + 2, cy = by + R_DADO + 1;                       // onde a casca cai: no pe do dado
    float sobe = fminf(1, p / 0.12f);
    if (p < 0.5f) ad_solto_d(ox + R_DADO - 2, oy + dir * (R_DADO + (int)((2 - sobe) * sobe * 9)), AD_CASCA, 1, 0);
    if (p < CASCA_PISA) {                                                  // voando ate la, girando
        float q = p / CASCA_PISA;
        int x = ox + (int)((cx - ox) * q), y = oy + (int)((cy - oy) * q) - (int)(sinf(q * 3.1416f) * 34);
        casca_desenha(x, y, 0, (int)(q * 8) % 2);
        return;
    }
    if (e->bloqueado) {                                                    // a bolha segura: a casca espirra para fora
        float q = (p - CASCA_PISA) / (1 - CASCA_PISA);
        capa_segura(bx, by, q, RGB(246, 222, 132));
        int x = cx - (int)(q * 46), y = cy + (int)(q * 8) - (int)(sinf(fminf(1, q * 2) * 3.1416f) * 12);
        if (q < 0.7f) casca_desenha(x, y, 0, (int)(q * 10) % 2);
        return;
    }
    float esm = p < TREMOR_SALTA ? fminf(1, (p - CASCA_PISA) / 0.06f) : 1;
    if (p < 0.92f) casca_desenha(cx + (p < TREMOR_SALTA ? (int)(fmaxf(0, p - CASCA_PISA) * 10) : 3), cy, esm, false);
    if (p > CASCA_PISA && p < TREMOR_SALTA + 0.05f) {                      // os riscos do deslize, atras do dado
        float q = (p - CASCA_PISA) / (TREMOR_SALTA - CASCA_PISA);
        int dx = (int)(fminf(1, q) * fminf(1, q) * CASCA_DESLIZA);
        for (int i = 0; i < 4; i++) {
            int y = by - R_DADO / 2 + i * R_DADO / 3, l = 5 + (i * 7) % 6, x = bx + dx - R_DADO - 3 - (i % 2) * 3;
            gfx_rect(x - l, y, l, 1, i % 2 ? C_MARFIM_S : C_BRANCO);
        }
    }
    if (p > TREMOR_SALTA && p < TREMOR_SALTA + 0.2f) {                     // o susto: pinguinhos saltando do dado
        float q = (p - TREMOR_SALTA) / 0.2f;
        for (int i = 0; i < 3; i++) {
            float an = -2.3f + i * 0.8f;
            int x = bx + (int)(cosf(an) * (R_DADO + 4 + q * 8)), y = by - 18 + (int)(sinf(an) * (R_DADO + 4 + q * 8));
            gfx_rect(x, y, 2, 3, C_CELESTE);
            gfx_pixel(x, y - 1, C_BRANCO);
        }
    }
}

// O aviso curto junto do dado que rola (s: desde que apareceu), por cima de
// tudo, com o contorno escuro: "escorrega!", "protegido".
static void aviso_no_dado(const voo_t *v, const char *m, uint16_t cor, float s)
{
    if (s > 0.75f) return;
    int y = (int)v->y - R_DADO - 15 - (int)(fminf(1, s * 5) * 5), x = (int)v->x - gfx_largura(m, 1) / 2;
    static const int8_t CONT[8][2] = { {-1,0}, {1,0}, {0,-1}, {0,1}, {-1,-1}, {1,-1}, {-1,1}, {1,1} };
    for (int d = 0; d < 8; d++) gfx_texto(x + CONT[d][0], y + CONT[d][1], m, C_BARRA, 1, true);
    gfx_texto(x, y, m, s < 0.6f ? cor : gfx_mistura(cor, C_FELTRO, 45), 1, true);
}
// A Casca de Banana do oponente no lance que escorrega nela: sai do dado
// dela num arco ate o dado rolando; ele pisa, escorrega (a guinada vem de
// casca_pisa), e ela sai deslizando para tras dele, girando, deixando o
// rastro no feltro, e fica la ate o dado ir para a fila. Com a bolha do
// Impermeavel, bate nela e espirra para tras; com o Post-it, as duas se
// anulam num puf. cima: o que passa por cima dos dados (o voo, a bolha, o
// puf, o aviso); senao, o que fica no feltro, embaixo deles.
static void casca_no_lance(bool cima)
{
    if (!n_voo || !voo[0].casca || (fase != F_ROLANDO && fase != F_ARRUMA)) return;
    const voo_t *v = &voo[0];
    int r = outro(v->dono), kc = casca_dado(r, casca_no_dado(v->dono, v->slot));
    if (kc < 0) return;
    float t = fase == F_ROLANDO ? t_fase : 9;                              // arrumando, a casca ja fez tudo
    int ox = SLOT_X(kc), oy = zona(r), tx = (int)v->x, ty = (int)v->y + CASCA_PE;
    if (!v->casca_caiu) {                                                  // voando ate o dado, girando
        if (!cima) return;
        float q = fminf(1, t / CASCA_VOA);
        int x = ox + (int)((tx - ox) * q), y = oy + (int)((ty - oy) * q) - (int)(sinf(q * 3.1416f) * 40);
        casca_desenha(x, y, 0, (int)(q * 8) % 2);
        return;
    }
    float s = t - CASCA_VOA;                                               // desde que chegou nele
    int bx = (int)v->casca_x, by = (int)v->casca_y;                        // onde ela bateu
    if (v->casca == 2) {                                                   // a bolha (ou o Universo) segura: espirra
        if (!cima) return;
        const peca_t *pc = peca_fila(v->dono, v->slot);
        float q = s / 0.5f;
        if (pc && pc->capa && q < 1) capa_segura(tx, (int)v->y, q, C_AMARELO);
        if (q < 0.8f) {                                                    // quica para tras, girando, e some
            float e = 1 - (1 - q) * (1 - q);
            casca_desenha(bx + (int)(v->casca_vx * 40 * e), by + (int)(v->casca_vy * 40 * e) - (int)(sinf(fminf(1, q * 1.4f) * 3.1416f) * 16),
                          0, (int)(q * 12) % 2);
        }
        aviso_no_dado(v, "protegido", C_VENTO, s);
        return;
    }
    if (v->casca == 3) {                                                   // o Post-it e a casca se anulam: puf
        if (!cima) return;
        float a = s / 0.4f;
        if (a < 1) {
            int w = a < 0.5f ? 3 : 2;
            for (int i = 0; i < 10; i++) {
                float an = i * 0.628f + 0.2f, d = 5 + a * 18;
                gfx_rect(bx + (int)(cosf(an) * d), by - 8 + (int)(sinf(an) * d * 0.7f), w, w, i % 2 ? C_MARFIM : C_AMARELO);
            }
            if (a < 0.35f) casca_desenha(bx, by, a / 0.35f, false);
        }
        aviso_no_dado(v, "se anulam", C_MARFIM, s);
        return;
    }
    if (cima) { aviso_no_dado(v, "escorrega!", C_AMARELO, s); return; }
    // ate onde ela desliza: 46 pixels para tras, sem entrar nas filas
    float e = 1 - expf(-s * 4.5f);
    int ya = zona(0) < zona(1) ? zona(0) : zona(1), yb = zona(0) < zona(1) ? zona(1) : zona(0);
    float fx = fminf(GFX_W - 40, fmaxf(40, v->casca_x + v->casca_vx * 46));
    float fy = fminf(yb - R_DADO - 6, fmaxf(ya + R_DADO + 26, v->casca_y + v->casca_vy * 46));
    float dx = (fx - v->casca_x) * e, dy = (fy - v->casca_y) * e;
    if (s < 0.9f)                                                          // o rastro dela no feltro
        for (int i = 1; i < 7; i++) {
            float f = (float)i / 7;
            gfx_rect((int)(v->casca_x + dx * f), (int)(v->casca_y - 2 + dy * f), 2, 1, i % 2 ? C_MARFIM_S : C_AMARELO);
        }
    if (s < 0.3f && !v->parado) {                                          // os riscos do escorregao, atras do dado
        float vel = sqrtf(v->vx * v->vx + v->vy * v->vy);
        if (vel > 20) {
            float ux = -v->vx / vel, uy = -v->vy / vel;
            for (int i = -1; i <= 1; i++) {
                float qx = v->x + ux * (R_DADO + 2) - uy * i * 7, qy = v->y + uy * (R_DADO + 2) + ux * i * 7;
                int l = i ? 10 : 15;
                gfx_linha((int)qx, (int)qy, (int)(qx + ux * l), (int)(qy + uy * l), i ? C_MARFIM_S : C_BRANCO);
            }
        }
    }
    casca_desenha((int)(v->casca_x + dx), (int)(v->casca_y + dy), 0.3f, e < 0.85f && (int)(s * 14) % 2);
}

// A Massinha: uma bolota de massinha de modelar de tres cores torcidas (o
// vermelho, o amarelo e o azul), em (x, y), com os raios rx e ry (achatada:
// rx maior), girando a torcida em 'gira'. A luz vem de cima a esquerda: o
// brilho la, e cada cor no tom escuro dela embaixo a direita; a sombra
// pontilhada na mesa, por baixo. (As cores: MASSA, em adesivos.inc.)
static void massinha_bola(int x, int y, float rx, float ry, float gira)
{
    if (rx < 0.6f || ry < 0.6f) return;
    int X0 = (int)ceilf(rx) + 1, Y0 = (int)ceilf(ry) + 1;
    for (int dy = -Y0; dy <= Y0 + 2; dy++)                       // a sombra, um pouco abaixo e a direita
        for (int dx = -X0; dx <= X0 + 1; dx++) {
            float ux = (dx - 1) / rx, uy = (dy - 2) / ry;
            if (ux * ux + uy * uy <= 1 && ((x + dx + y + dy) & 1) == 0) gfx_pixel(x + dx, y + dy, C_SOMBRA);
        }
    for (int dy = -Y0; dy <= Y0; dy++)
        for (int dx = -X0; dx <= X0; dx++) {
            float ux = dx / rx, uy = dy / ry, e2 = ux * ux + uy * uy;
            if (e2 > 1) continue;
            float an = atan2f(uy, ux) + sqrtf(e2) * 2.4f + gira;   // a torcida: as faixas giram para dentro
            int b = (int)floorf(an / 2.0944f) % 3;
            if (b < 0) b += 3;
            uint16_t c = MASSA[b][ux + uy > 0.5f || e2 > 0.82f];
            if (ux < -0.12f && uy < -0.12f && e2 > 0.1f && e2 < 0.36f && rx >= 2.5f) c = C_BRANCO;   // o brilho
            gfx_pixel(x + dx, y + dy, c);
        }
}

// O Carimbo: o carimbo de borracha visto de lado, com a base em (x, y) -
// a bola do cabo e o pescoco de madeira (luz a esquerda), o bloco e a
// borracha vermelha embaixo, molhada de tinta. aperta (0..1): a borracha
// achatando na batida.
static void carimbo_desenha(int x, int y, float aperta)
{
    static const uint16_t MAD[3] = { RGB(156, 106, 64), RGB(120, 78, 50), RGB(78, 46, 30) };
    int ab = (int)(aperta * 2 + 0.5f);
    for (int dy = 0; dy < 26; dy++)                                        // a sombra na mesa, pontilhada
        for (int dx = -12; dx <= 13; dx++)
            if (((x + dx + y + dy) & 1) == 0 && dy > 20) gfx_pixel(x + dx + 2, y + dy - 20, C_SOMBRA);
    gfx_rect(x - 12, y - 4 + ab, 25, 5 - ab, C_BARRA);                     // a borracha, com a beira escura
    gfx_rect(x - 11, y - 3 + ab, 23, 3 - ab > 1 ? 3 - ab : 1, RGB(118, 30, 38));
    gfx_rect(x - 11, y - 3 + ab, 23, 1, RGB(190, 56, 60));                 // a tinta fresca brilhando
    gfx_rect(x - 11, y - 12, 23, 9 + ab, C_BARRA);                         // o bloco de madeira
    gfx_rect(x - 10, y - 11, 21, 7 + ab, MAD[1]);
    gfx_rect(x - 10, y - 11, 21, 2, MAD[0]);
    gfx_rect(x + 6, y - 9, 4, 5 + ab, MAD[2]);
    for (int k = 0; k < 3; k++) gfx_rect(x - 7 + k * 6, y - 8, 3, 1, MAD[2]);   // os veios da madeira
    gfx_rect(x - 3, y - 20, 7, 9, C_BARRA);                                // o pescoco
    gfx_rect(x - 2, y - 19, 5, 8, MAD[1]);
    gfx_rect(x - 2, y - 19, 2, 8, MAD[0]);
    gfx_disco(x, y - 25, 6, C_BARRA);                                      // e a bola do cabo
    gfx_disco(x, y - 25, 5, MAD[1]);
    gfx_disco(x + 1, y - 24, 3, MAD[2]);
    gfx_disco(x - 1, y - 26, 3, MAD[1]);
    gfx_rect(x - 3, y - 28, 2, 2, MAD[0]);
    gfx_pixel(x - 2, y - 29, C_BRANCO);
}
// A marca de tinta que o Carimbo deixa no dado (x, y) de raio r: um anel
// vermelho falhado em volta da face, como de cartorio, e o selinho "2x" no
// canto de baixo. forca (0..1): a tinta, fresca ou ja secando.
static void carimbo_marca(int x, int y, int r, float forca)
{
    if (forca <= 0) return;
    uint16_t c = forca > 0.55f ? RGB(190, 56, 60) : RGB(150, 62, 80);
    int n = 8 * r;
    for (int i = 0; i < n; i++) {                                          // o anel, com as falhas da tinta
        float an = i * 6.2832f / n;
        if (hash2(i, 5) % 6 == 0 || (forca < 0.6f && hash2(i, 9) % 3 == 0)) continue;
        gfx_pixel(x + (int)lroundf(cosf(an) * r), y + (int)lroundf(sinf(an) * r), c);
        if (hash2(i, 7) % 3) gfx_pixel(x + (int)lroundf(cosf(an) * (r - 1)), y + (int)lroundf(sinf(an) * (r - 1)), c);
    }
    int bx = x - r - 3, by = y + r - 7;                                    // o selinho 2x
    gfx_rect(bx - 1, by - 1, 15, 10, C_BARRA);
    gfx_rect(bx, by, 13, 8, c);
    gfx_texto(bx + 2, by - 3, "2x", C_BRANCO, GFX_MIUDO, false);
}
// O que vem antes do adesivo agir de novo (q: 0..1 da introducao do evento):
// o Carimbo do dado de antes (o lugar de - 1) solta o carimbo, que vem num
// arco e bate no dado (ax, ay), e a tinta fica; na Dupla Face o dado vira e
// mostra o lado de baixo (desenha_fila), com a seta de virar em volta.
// O Papagaio (q: 0..1 da introducao): a cabeca dele sobe do dado e grita (o
// bico abre e fecha), e o balao com o adesivo que ele repete sai do bico.
static void papagaio_intro(const evento_t *e, float q, int ax, int ay, int dir)
{
    float sobe = fminf(1, q / 0.2f);
    int hx = ax - 6, hy = ay + dir * (R_DADO + 6 + (int)(sobe * 6));
    bool grita = q > 0.2f && fmodf(q * 7, 1.0f) < 0.5f;
    sprite_esc(hx, hy, grita ? SP_PAPAGAIO_B : SP_PAPAGAIO, 6, 2, C_VERDE, C_AMARELO, C_EBANO);
    if (q > 0.2f && q < 0.8f && grita)                    // os gritos: dois arcos na frente do bico
        for (int i = 0; i < 2; i++) {
            int gx = hx + 9 + i * 4;
            gfx_rect(gx, hy - 3 - i, 1, 2, C_BRANCO); gfx_rect(gx + 1, hy - 1, 1, 3 + i, C_BRANCO); gfx_rect(gx, hy + 2 + i, 1, 2, C_BRANCO);
        }
    if (q > 0.32f) {
        float b = fminf(1, (q - 0.32f) / 0.14f);          // o balao crescendo
        int bx = hx + 30, by = hy - 6, w = (int)(26 * b), h = (int)(24 * b);
        if (q < 0.92f && w > 4) {
            gfx_rect(bx - w / 2 - 1, by - h / 2 - 1, w + 2, h + 2, C_BARRA);
            gfx_rect(bx - w / 2, by - h / 2, w, h, C_BRANCO);
            for (int i = 0; i < 4; i++) gfx_rect(bx - w / 2 - 2 - i * 2, by + h / 2 - 3 + i, 3, 1, i < 3 ? C_BRANCO : C_BARRA);   // o rabinho
            if (b >= 1) ad_solto_d(bx, by, e->ad, 1, 0);
        } else if (q >= 0.92f) anel(bx, by, 10 + (int)((q - 0.92f) / 0.08f * 8), 1, C_BRANCO);   // e estoura
    }
}
// O Porta-Retrato: o flash nele (o lugar seguinte na fila), a foto do
// adesivo saindo e voando ate o dado de antes (ax, ay), e as cantoneiras de
// foto em volta dele quando ela chega.
static void retrato_intro(const evento_t *e, float q, int ax, int ay, int dir)
{
    int rk = e->de_k + 1 < N_FILA ? e->de_k + 1 : e->de_k, rx = SLOT_X(rk), ry = ay;
    if (q < 0.24f) {
        float f = q / 0.24f;
        ui_clareia(rx - R_DADO - 8, ry - R_DADO - 8, 2 * R_DADO + 16, 2 * R_DADO + 16, 1.4f * (1 - f));
        anel(rx, ry, R_DADO + 2 + (int)(f * 14), 2, f < 0.4f ? C_BRANCO : C_MARFIM_S);
        estrela4(rx + 4, ry - R_DADO - 3, f < 0.5f ? 4 : 2, C_BRANCO, C_AMARELO, C_AMARELO);
    }
    if (q > 0.18f && q < 0.84f) {                         // a foto voando, em arco
        float v = fminf(1, (q - 0.18f) / 0.56f), s = v * v * (3 - 2 * v);
        int fx = rx + (int)((ax - rx) * s), fy = ry + dir * (R_DADO + 14) - (int)(sinf(s * 3.1416f) * 20);
        gfx_rect(fx - 11, fy - 12, 22, 26, C_BARRA);
        gfx_rect(fx - 10, fy - 11, 20, 24, C_BRANCO);
        gfx_rect(fx - 8, fy - 9, 16, 16, C_EBANO_B);
        ad_solto_d(fx, fy - 1, e->ad, 1, 0);
    }
    if (q >= 0.76f) {                                     // as cantoneiras, chegando
        float c = fminf(1, (q - 0.76f) / 0.2f);
        int d = R_DADO + 4 + (int)((1 - c) * 6);
        for (int sx = -1; sx <= 1; sx += 2)
            for (int sy = -1; sy <= 1; sy += 2) {
                int cx = ax + sx * d, cy = ay + sy * d;
                gfx_rect(cx - (sx > 0 ? 4 : 0), cy - (sy > 0 ? 1 : 0), 5, 2, C_OURO);
                gfx_rect(cx - (sx > 0 ? 1 : 0), cy - (sy > 0 ? 4 : 0), 2, 5, C_OURO);
            }
    }
}

static void intro_adesivo(const evento_t *e, float q, int ax, int ay)
{
    int dir = e->de_j == baixo ? -1 : 1;
    if (e->modo & EVM_PAPAGAIO) { papagaio_intro(e, q, ax, ay, dir); return; }
    if (e->modo & EVM_RETRATO) { retrato_intro(e, q, ax, ay, dir); return; }
    if (e->modo & EVM_CARIMBO) {
        int k0 = e->de_k > 0 ? e->de_k - 1 : 0, ox = SLOT_X(k0), oy = ay;
        float sobe = fminf(1, q / 0.18f);
        if (q < 0.5f) ad_solto_d(ox + R_DADO - 2, oy + dir * (R_DADO + (int)((2 - sobe) * sobe * 9)), AD_CARIMBO, 1, 0);
        if (q >= 0.4f) carimbo_marca(ax, ay, R_DADO - 3, 1);              // a tinta que fica, por baixo do carimbo
        if (q > 0.08f && q < 0.74f) {
            float v = fminf(1, (q - 0.08f) / 0.28f);                       // o voo do carimbo ate o dado, em arco
            int bx = ox + (int)((ax - ox) * v), by = ay - R_DADO - 6 - (int)(sinf(v * 3.1416f) * 24) - (int)((1 - v) * 8);
            float aperta = 0;
            if (q >= 0.36f && q < 0.39f) by = ay - R_DADO + 2 + (int)((q - 0.36f) / 0.03f * (R_DADO - 2));   // desce
            else if (q >= 0.39f && q < 0.5f) { by = ay + 2; aperta = 1 - (q - 0.39f) / 0.11f; }   // TUM: a borracha no dado
            else if (q >= 0.5f) by = ay + 2 - (int)((q - 0.5f) / 0.24f * 34);                     // e sobe
            carimbo_desenha(bx, by, aperta);
            if (q >= 0.39f && q < 0.5f) {                                  // o baque: o anel de ar e os pingos de tinta
                float b = (q - 0.39f) / 0.11f;
                anel(ax, ay + 2, (int)(R_DADO + 2 + b * 10), 1, b < 0.5f ? C_BRANCO : C_MARFIM_S);
                for (int i = 0; i < 10; i++) {
                    float an = i * 0.628f + 0.3f, d2 = R_DADO + 2 + b * 10;
                    gfx_rect(ax + (int)(cosf(an) * d2), ay + 2 + (int)(sinf(an) * d2 * 0.55f), 2, 1, RGB(190, 56, 60));
                }
            }
        }
        return;
    }
    // A Dupla Face: o dado vira na fila (desenha_fila); aqui, a seta de virar
    // que corre em volta dele, e o lado de baixo chegando com um brilho.
    for (int i = 0; i < 12 && q < 0.95f; i++) {
        float an = -1.5708f + q * 7.5f - i * 0.2f;
        int px = ax + (int)(cosf(an) * (R_DADO + 6)), py = ay + (int)(sinf(an) * (R_DADO + 5));
        gfx_rect(px, py, 2, 2, i == 0 ? C_BRANCO : i < 4 ? C_MARFIM : i < 8 ? C_MARFIM_S : C_EBANO_B);
    }
    if (q > 0.55f && q < 0.95f) anel(ax, ay, (int)(R_DADO + 2 + (q - 0.55f) / 0.4f * 8), 1, q < 0.75f ? C_BRANCO : C_MARFIM_S);
}

// Um adesivo agindo no fim da rodada: o adesivo sai do dado e faz o gesto
// dele. p vai de 0 a 1 no tempo do evento; (ax, ay) e o dado.
// A rachadura do Fragil anulado, crescendo do meio do dado (q: 0..1). Com
// as cores: a do dado que levou um ataque (a clara, a de quem atacou).
static void rachadura(int x, int y, int r, float q) { rachadura_em(x, y, r, q, C_BRANCO, C_SOMBRA); }
static void rachadura_em(int x, int y, int r, float q, uint16_t clara, uint16_t escura)
{
    static const int8_t R[4][4][2] = {        // quatro trincas em zigue-zague, do meio para a beira
        { { -2, -3 }, { -5, -4 }, { -7, -8 }, { -11, -10 } }, { { 3, -1 }, { 6, -4 }, { 9, -3 }, { 12, -6 } },
        { { 1, 3 }, { 0, 7 }, { 3, 9 }, { 2, 13 } },          { { -3, 2 }, { -7, 1 }, { -9, 5 }, { -13, 6 } },
    };
    float esc = r / 13.0f;
    for (int t = 0; t < 4; t++) {
        int x0 = x, y0 = y, n = (int)(q * 4 + 0.999f);
        for (int s = 0; s < n && s < 4; s++) {
            int x1 = x + (int)(R[t][s][0] * esc), y1 = y + (int)(R[t][s][1] * esc);
            gfx_linha(x0 + 1, y0 + 1, x1 + 1, y1 + 1, clara);
            gfx_linha(x0, y0, x1, y1, escura);
            x0 = x1; y0 = y1;
        }
    }
}

// O golpe que bate na bolha da capa (no dado em x, y; q: 0 quando o golpe
// chega, 1 no fim do evento): um clarao com a onda, o golpe espirrando para
// fora na cor de quem atacou (c), e a bolha segura acesa ate o fim - quando
// o "protegido" sobe, ela apaga devagar (desenha_fila, vis_capa_t).
static void capa_segura(int x, int y, float q, uint16_t c)
{
    float forte = q < 0.2f ? 1 : 1 - 0.25f * fminf(1, (q - 0.2f) / 0.3f);
    capa_aura(x, y, R_DADO, 1, forte, fminf(1, q / 0.6f));
    for (int i = 0; i < 10 && q < 0.6f; i++) {
        float an = i * 0.628f + 0.3f, d = capa_raio(R_DADO) + q / 0.6f * 14;
        int px = x + (int)(cosf(an) * d), py = y + (int)(sinf(an) * d);
        gfx_rect(px, py, 2, 2, i % 3 ? c : C_BRANCO);
    }
}

static int copia_de;                     // o Papagaio (ou o Porta-Retrato) copiando: o enfeite e dele
static void desenha_adesivo_agindo(const evento_t *e, float p, int ax, int ay)
{
    float in = ev_intro(e);
    if (in > 0) {                                              // o Carimbo (ou a Dupla Face) antes, e depois o adesivo
        float q = in / (in + duracao_de(e));
        if (p < q) { intro_adesivo(e, p / q, ax, ay); return; }
        evento_t e2 = *e;
        e2.modo = 0;
        if (e->modo & EVM_CARIMBO) carimbo_marca(ax, ay, R_DADO - 3, 1 - 0.6f * (p - q) / (1 - q));   // a tinta secando
        copia_de = e->modo & (EVM_PAPAGAIO | EVM_RETRATO);
        desenha_adesivo_agindo(&e2, (p - q) / (1 - q), ax, ay);
        copia_de = 0;
        return;
    }
    int a = e->ad, j = e->de_j, dir = j == baixo ? -1 : 1;     // para o meio da mesa
    const adesivo_t *d = &ADESIVO[a];
    int salta = e->copia ? AD_HOLOGRAFICO : a;                 // o Holografico copiando: e ele que pula
    uint16_t fundo = d->fundo == AD_SEM_FUNDO ? d->luz : d->fundo;
    // O adesivo pula do dado e fica no ar, girando um nada, enquanto age
    // (a Raspadinha se solta e vai embora).
    float sobe = fminf(1, p / 0.15f);
    int sx = ax + R_DADO - 2, sy = ay + dir * (R_DADO + (int)((2 - sobe) * sobe * 10));
    if (a == AD_RASPADINHA && p > 0.55f) {                     // descola e voa para fora
        float q = (p - 0.55f) / 0.4f;
        sx += (int)(q * 60);
        sy += dir * (int)(q * 30) - (int)(sinf(q * 3.1416f) * 20);
    }
    bool rompe = a == AD_SELO && e->valor;                     // o lacre de antes: so ele age, sem o adesivo
    bool novo = ad_estilo == ADE_NOVO;
    if (novo) {
        // O adesivo novo age no proprio dado (an_fx_agindo, em desenha_fila):
        // daqui so sai a Raspadinha, que descola inteira e vai embora, e o
        // adesivo que o Holografico copia, saltando de dentro dele.
        if (a == AD_RASPADINHA && !e->copia && p > 0.55f && p < 0.95f) {
            float q = (p - 0.55f) / 0.4f;
            int fx = ax + (int)(q * 70), fy = ay + dir * (int)(q * 26) - (int)(sinf(q * 3.1416f) * 26);
            ad_novo_solto_r((float)fx, (float)fy, a, R_DADO * AD_NOVO[a].tam / 100.0f, 0.7f - 0.4f * q, 2, 3);
        }
        if (e->copia && p < 0.9f) ad_solto_d(sx, sy, a, 2, 0);
        sx = e->copia ? sx : ax;                                // a Massinha sai do recorte no dado
        sy = e->copia ? sy : ay;
    } else if (p < 0.9f && !rompe) ad_solto_d(sx, sy, salta, 1, a == AD_RASPADINHA && !e->copia ? fminf(1, p * 2) : 0);
    if (e->copia && p < 0.85f && (copia_de & EVM_PAPAGAIO)) {   // o Papagaio: as penas voando em volta
        static const uint16_t PENA[3] = { C_VERDE, C_AMARELO, C_VERMELHO };
        for (int i = 0; i < 9; i++) {
            float an = i * 0.698f + t_fase * 2.2f, rr = 14 + fminf(1, p / 0.2f) * 4 + (i % 3) * 2;
            int px = sx + (int)(cosf(an) * rr), py = sy + (int)(sinf(an) * rr * 0.8f) + (int)(p * 10);
            gfx_rect(px - 1, py, 3, 1, PENA[i % 3]);
            gfx_pixel(px + (i % 2 ? 1 : -1), py - 1, PENA[i % 3]);
        }
    } else if (e->copia && p < 0.85f && (copia_de & EVM_RETRATO)) {   // o Porta-Retrato: a moldura de foto em volta
        int w = 26;
        gfx_rect(sx - w / 2 - 1, sy - w / 2 - 1, w + 2, 2, C_BARRA);
        gfx_rect(sx - w / 2 - 1, sy + w / 2 - 1, w + 2, 2, C_BARRA);
        gfx_rect(sx - w / 2 - 1, sy - w / 2, 2, w, C_BARRA);
        gfx_rect(sx + w / 2 - 1, sy - w / 2, 2, w, C_BARRA);
        for (int i = 0; i < 4; i++) {
            int cx = sx + (i % 2 ? w / 2 - 3 : -w / 2), cy = sy + (i / 2 ? w / 2 - 3 : -w / 2);
            gfx_rect(cx, cy, 4, 4, C_OURO);
        }
    } else if (e->copia && p < 0.85f) {                         // o brilho que muda de cor em volta dele
        static const uint16_t ARCO[6] = { RGB(208, 98, 108), RGB(246, 222, 132), RGB(88, 152, 84),
                                          RGB(96, 182, 198), RGB(96, 134, 196), RGB(150, 112, 160) };
        for (int i = 0; i < (novo ? 14 : 10); i++) {
            float an = i * (novo ? 0.4488f : 0.628f) + t_fase * 3;
            int rr = (novo ? 16 : 9) + (int)(fminf(1, p / 0.2f) * 4);
            gfx_rect(sx + (int)(cosf(an) * rr), sy + (int)(sinf(an) * rr), 2, 2, ARCO[(i + (int)(t_fase * 10)) % 6]);
        }
    }
    switch (a) {
    case AD_FRAGIL:
        if (e->valor) {                                         // valendo: um brilho de vidro atravessa o dado
            float q = fminf(1, p / 0.5f);
            for (int i = -2; i <= 2 && p < 0.6f; i++) {
                int bx = ax - R_DADO + (int)(q * 2 * R_DADO) + i;
                gfx_linha(bx - 6, ay + 8, bx + 6, ay - 8, i ? gfx_mistura(C_BRANCO, fundo, 50) : C_BRANCO);
            }
        } else if (!e->bloqueado) {                             // anulado: racha e solta lascas (com a capa, nao)
            rachadura(ax, ay, R_DADO, fminf(1, p / 0.45f));
            for (int i = 0; i < 7 && p > 0.4f && p < 0.95f; i++) {
                float q = (p - 0.4f) / 0.55f;
                int x = ax - 9 + (i * 13) % 19 + (int)((i - 3) * q * 6), y = ay + (int)(q * q * 40) - (int)(sinf(q * 3.1416f) * 8);
                gfx_rect(x, y, i % 2 ? 2 : 3, 2, i % 3 ? C_BRANCO : fundo);
            }
        }
        break;
    case AD_LENTICULAR: {                                       // o cromo 3D vira de um lado e do outro e para no x2 (ou no -4)
        int cx = ax - R_DADO - 18, cy = ay + dir * 4;
        float q = fminf(1, p / 0.55f);
        float vira = cosf(q * 3.1416f * 5);                     // vira cinco vezes, cada vez mais devagar ate parar
        int w = (int)(fabsf(vira) * 9) + 1, h = 12;
        bool frente = q >= 1 ? e->valor > 0 : (vira > 0) == (e->valor > 0);
        if (p < 0.92f) {
            gfx_rect(cx - w + 1, cy - h + 2, 2 * w, 2 * h, C_SOMBRA);
            gfx_rect(cx - w - 1, cy - h - 1, 2 * w + 2, 2 * h + 2, C_BARRA);
            gfx_rect(cx - w, cy - h, 2 * w, 2 * h, frente ? d->fundo : C_VINHO);
            for (int x = cx - w + 1; x < cx + w; x += 3) gfx_rect(x, cy - h, 1, 2 * h, frente ? RGB(102, 74, 138) : C_BRASA);   // as lentes
            if (w >= 6) txt_c(cx, cy - 8, frente ? "x2" : "-4", frente ? C_AMARELO : C_ROSA, true);
        }
        if (q >= 1 && p < 0.92f) {                              // parou: brilha (x2) ou pinga (-4)
            for (int i = 0; i < 6; i++) {
                float an = i * 1.047f + p * 5;
                if (e->valor > 0 && (int)(t_fase * 12 + i) % 2) gfx_rect(cx + (int)(cosf(an) * 15), cy + (int)(sinf(an) * 17), 2, 2, C_AMARELO);
            }
            if (e->valor < 0) {
                float g = fmodf(p * 2.5f, 1.0f);
                gfx_rect(cx - 1, cy + h + 2 + (int)(g * 14), 2, 3, C_ROSA);
            }
        }
        break;
    }
    case AD_NEON: {                                             // o luminoso acende em volta do dado, um pedaco por adesivo,
        int n = e->valor / NEON_CADA;                           // piscando como luminoso; aceso, pulsa e uma luz corre nele
        if (n < 1) n = 1;
        if (n > 20) n = 20;
        int rr = R_DADO + 7;
        float pulso = 0.5f + 0.5f * sinf(t_fase * 13), corre = t_fase * 7;
        for (int i = 0; i < n && p < 0.95f; i++) {
            float liga = p - 0.06f - i * (0.4f / n);
            if (liga < 0) continue;
            bool pisca = liga < 0.12f && (int)(liga * 60) % 3 == 0;   // o luminoso pisca ao ligar
            if (pisca) continue;
            float a0 = -1.5708f + i * 6.2832f / n, a1 = a0 + 6.2832f / n - 0.18f;
            int g = pulso > 0.5f ? 2 : 1;                       // o brilho respira
            for (float an = a0; an < a1; an += 0.05f) {
                int px = ax + (int)(cosf(an) * rr), py = ay + (int)(sinf(an) * rr);
                gfx_rect(px - g, py - g, 2 * g + 1, 2 * g + 1, pulso > 0.75f ? C_VINHO_CLR : C_VINHO);
            }
            if (pulso > 0.6f)                                   // no pico, um anel de brilho mais largo, pontilhado
                for (float an = a0; an < a1; an += 0.09f) {
                    int px = ax + (int)(cosf(an) * (rr + 5)), py = ay + (int)(sinf(an) * (rr + 5));
                    if (((px + py) & 1) == 0) gfx_pixel(px, py, C_VINHO);
                }
            for (float an = a0; an < a1; an += 0.04f) {
                int px = ax + (int)(cosf(an) * rr), py = ay + (int)(sinf(an) * rr);
                float d = fabsf(fmodf(an - corre + 62.832f, 6.2832f) - 3.1416f);   // a luz que corre
                gfx_pixel(px, py, d > 2.9f ? C_BRANCO : pulso > 0.7f && (int)(an * 20) % 3 == 0 ? C_BRANCO : C_ROSA);
                if (d > 2.9f) gfx_rect(px - 1, py - 1, 2, 2, C_BRANCO);
            }
        }
        break;
    }
    case AD_IMPERMEAVEL: {                                      // a capa: a bolha de protecao se fecha em volta do dado
        float q = fminf(1, p / 0.3f), s = q * q * (3 - 2 * q);    // a bolha se fecha em volta do dado e brilha
        if (p < 0.95f) capa_aura(ax, ay, R_DADO, s, q >= 1 ? fmaxf(0, 1 - (p - 0.3f) / 0.4f) : 0, q >= 1 ? fminf(1, (p - 0.3f) / 0.5f) : 0);
        for (int i = 0; i < 4 && p > 0.3f && p < 0.9f; i++) {   // e quatro brilhinhos piscam nela
            float an = i * 1.5708f + 0.785f;
            float rb = capa_raio(R_DADO) + 1;
            int px = ax + (int)(cosf(an) * rb), py = ay + (int)(sinf(an) * rb);
            int b = (int)(t_fase * 10 + i) % 3 ? 1 : 2;
            gfx_rect(px - b, py, 2 * b + 1, 1, C_BRANCO);
            gfx_rect(px, py - b, 1, 2 * b + 1, C_BRANCO);
        }
        break;
    }
    case AD_INFECTADO: {                                        // o germe: o dado tosse uma nuvem de esporos, que voa
        static const uint16_t VERDE[3] = { RGB(130, 204, 112), RGB(206, 180, 218), RGB(150, 112, 160) };   // ate a bolsa
        int bi = e->bolsa_i, l = pega_lado(e->bolsa_lados), tx, ty;                                       // e pega num dado de la
        float vida = (p - 0.42f) / 0.58f;
        bool pegou = bi != 0xFF, colou = pegou && p > 0.6f;
        // No fim da rodada (sem bolsa_i) ele so paga: o verde pulsa e o +2
        // sobe; o germe ja tinha voado ate a bolsa quando o dado caiu.
        if (pegou) pega_mostra(j, bi, l, AD_INFECTADO, vida, colou, 0, -1, 0, &tx, &ty);
        if (p < 0.3f || (!pegou && p < 0.6f)) {                 // o dado adoece: o verde pulsa em volta dele
            if (!pegou) p *= 0.5f;
            float g = sinf(p / 0.3f * 3.1416f);
            for (int i = 0; i < 24; i++) {
                float an = i * 0.2618f + t_fase * 2;
                int rr = R_DADO + 2 + (int)(g * 4 + sinf(an * 3 + t_fase * 9) * 1.5f);
                if ((i + (int)(t_fase * 14)) % 3) gfx_rect(ax + (int)(cosf(an) * rr), ay + (int)(sinf(an) * rr), 2, 2, VERDE[i % 3 ? 0 : 2]);
            }
        }
        if (!pegou) break;
        for (int s = 0; s < 20 && p < 0.97f; s++) {             // a tosse espalha os esporos; depois eles voam juntos
            float a0 = s * 0.3142f + 0.2f;
            float q1 = fminf(1, fmaxf(0, (p - 0.06f) / 0.2f)), q2 = (p - 0.26f - (s % 8) * 0.018f) / 0.3f;
            if (q1 <= 0 || q2 >= 1) continue;
            float ex = ax + cosf(a0) * (R_DADO + 5 + (12 + s % 3 * 4) * q1), ey = ay + sinf(a0) * (R_DADO + 3 + (8 + s % 4 * 3) * q1);
            float x = ex, y = ey;
            if (q2 > 0) {
                float s2 = q2 * q2 * (3 - 2 * q2);
                x = ex + (tx - ex) * s2 + sinf(q2 * 11 + s) * 4 * (1 - s2);
                y = ey + (ty - ey) * s2 - sinf(s2 * 3.1416f) * (26 + (s % 3) * 9);
            } else {
                x += sinf(t_fase * 7 + s) * 1.5f;               // boiando no ar, antes de ir
                y += cosf(t_fase * 6 + s * 2) * 1.5f;
            }
            int px = (int)x, py = (int)y;
            if (s % 5 == 0) {                                   // os germes grandes: bolinha com olhos e cilios mexendo
                int m = (int)(t_fase * 10 + s) % 2;
                gfx_disco(px + 1, py + 1, 4, C_SOMBRA);
                gfx_disco(px, py, 3, VERDE[0]);
                gfx_pixel(px - 3 - m, py - 3, VERDE[2]); gfx_pixel(px + 3 + m, py - 3, VERDE[2]);
                gfx_pixel(px - 4, py + 2 + m, VERDE[2]); gfx_pixel(px + 4, py + 2 - m, VERDE[2]);
                gfx_pixel(px - 1, py - 1, C_BRANCO); gfx_pixel(px + 1, py - 1, C_BRANCO);
                gfx_pixel(px - 1, py, C_SOMBRA); gfx_pixel(px + 1, py, C_SOMBRA);
            } else {
                int rr = s % 2 ? 2 : 1;
                gfx_disco(px, py + 1, rr + 1, C_SOMBRA);
                gfx_disco(px, py - 1, rr, VERDE[s % 3]);
                if (rr > 1) gfx_pixel(px - 1, py - 2, C_BRANCO);
            }
        }
        if (p > 0.56f && p < 0.95f) {                           // pegou: os aneis do contagio abrem e o rotulo sobe
            float q = (p - 0.56f) / 0.39f;
            for (int a = 0; a < 2; a++) {
                float qa = q * 1.6f - a * 0.25f;
                if (qa <= 0 || qa >= 1) continue;
                int rr = 8 + (int)(qa * 22);
                for (int i = 0; i < 18; i++) {
                    float an = i * 0.349f + a * 0.17f;
                    gfx_rect(tx + (int)(cosf(an) * rr), ty + (int)(sinf(an) * rr * 0.8f), 2, 2, a ? VERDE[1] : VERDE[0]);
                }
            }
            char t[32];
            snprintf(t, sizeof t, "pegou no lado %s", lado_txt(bi < J[e->de_j].n_col ? J[e->de_j].col[bi].tipo : -1, l));
            pega_rotulo(tx, ty, q, t, VERDE[0]);
        }
        break;
    }
    case AD_XEROX: {                                            // a copiadora: a luz passa pelo dado, sai a folha com o
        int q = e->alvo_j, bi = e->bolsa_i, l = pega_lado(e->bolsa_lados), tx, ty;   // adesivo copiado, que voa ate o dado
        bool pegou = bi != 0xFF && q >= 0 && q < 2 && bi < J[q].n_col;              // da bolsa que ganha a copia
        int b = pegou ? ad_no_lado(&J[q].col[bi], l) : AD_NADA;
        float vida = (p - 0.40f) / 0.60f;
        bool colou = pegou && p > 0.64f;
        if (pegou) pega_mostra(q, bi, l, b, vida, colou, 0, -1, 0, &tx, &ty);
        else { tx = bolsa_x(); ty = bolsa_y(q); }
        static const uint16_t LUZ = RGB(196, 255, 206);
        if (p < 0.34f) {                                        // a luz verde da copiadora: desce e sobe pelo dado
            float s = p / 0.34f, v = s < 0.5f ? s * 2 : 2 - s * 2;
            int y = ay - R_DADO + (int)(v * 2 * R_DADO);
            gfx_rect_alfa(ax - R_DADO - 3, y - 2, 2 * R_DADO + 7, 5, LUZ, 110);
            gfx_rect(ax - R_DADO - 3, y, 2 * R_DADO + 7, 1, C_BRANCO);
        }
        if (pegou && b && p > 0.22f && p < 0.70f) {             // a folha: sai do dado e voa num arco ate a bolsa
            float q2 = (p - 0.22f) / 0.42f, s2 = q2 > 1 ? 1 : q2 * q2 * (3 - 2 * q2);
            int fx = ax + (int)((tx - ax) * s2), fy = ay + (int)((ty - ay) * s2 - sinf(s2 * 3.1416f) * 34);
            int w = 19, h = 23;                                   // a folha: papel com a borda e o adesivo impresso no meio
            gfx_rect(fx - w / 2 + 2, fy - h / 2 + 2, w, h, C_SOMBRA);
            gfx_rect(fx - w / 2 - 1, fy - h / 2 - 1, w + 2, h + 2, RGB(170, 160, 140));
            gfx_rect(fx - w / 2, fy - h / 2, w, h, RGB(244, 240, 228));
            gfx_rect(fx + w / 2 - 4, fy - h / 2, 4, 4, RGB(206, 198, 180));   // a dobrinha do canto
            ad_solto_d(fx, fy, b, 1, 0);
        }
        if (colou && p < 0.95f) {                               // colou: o brilho da copia e o rotulo sobe
            float q3 = (p - 0.64f) / 0.31f;
            for (int i = 0; i < 8; i++) {
                float an = i * 0.785f + q3 * 2;
                int rr = 10 + (int)(q3 * 14);
                if ((i + (int)(t_fase * 12)) % 2) gfx_rect(tx + (int)(cosf(an) * rr), ty + (int)(sinf(an) * rr * 0.8f), 2, 2, LUZ);
            }
            char t[48];
            snprintf(t, sizeof t, "copiou no lado %s", lado_txt(J[q].col[bi].tipo, l));
            pega_rotulo(tx, ty, q3, t, LUZ);
        }
        break;
    }
    case AD_BARRO: {                                            // a bola de barro: junta no dado, voa num arco e espirra
        static const uint16_t LAMA[4] = { RGB(78, 46, 30), RGB(120, 78, 50), RGB(156, 106, 64), RGB(190, 156, 86) };
        int r = e->alvo_j, bi = e->bolsa_i, l = pega_lado(e->bolsa_lados), tx, ty, dr = r == baixo ? -1 : 1;
        bool pegou = bi != 0xFF, capa = pegou && e->bolsa_capa;    // capa: a bolha do Impermeavel segura o barro
        float bate = 0.56f, vida = (p - 0.36f) / 0.64f;
        float tapa = !capa && p > bate && p < bate + 0.08f ? sinf((p - bate) / 0.08f * 3.1416f) * 4 * -dr : 0;
        float golpe = capa && p >= bate ? (p - bate) / 0.3f : -1;  // o barro batendo na bolha: acende e a onda abre
        pega_mostra(r, pegou ? bi : -1, l, AD_SUJEIRA, vida, pegou && !capa && p > bate, tapa,
                    !capa ? -1 : golpe < 0 ? 0 : fmaxf(0, 1 - golpe * 1.4f), golpe > 0 && golpe < 1 ? golpe : 0, &tx, &ty);
        if (!pegou) { tx = bolsa_x(); ty = bolsa_y(r); }
        if (p > 0.05f && p < bate) {                            // a bola: junta em cima do dado e voa
            float q1 = fminf(1, (p - 0.05f) / 0.18f), q2 = (p - 0.25f) / (bate - 0.25f);
            int rr = (int)(2 + 6 * q1);
            float x = ax, y = ay + dir * (R_DADO + 7) - (int)(sinf(t_fase * 12) * (1 - q1) * 2);
            if (q2 > 0) {
                float s2 = q2;
                x = ax + (tx - ax) * s2;
                y = (ay + dir * (R_DADO + 7)) + (ty - ay - dir * (R_DADO + 7)) * s2 - sinf(s2 * 3.1416f) * 70;
                for (int g = 1; g <= 5; g++) {                  // os pingos que ficam no caminho, caindo
                    float sg = s2 - g * 0.05f;
                    if (sg < 0) continue;
                    int gx = ax + (int)((tx - ax) * sg), gy = (ay + dir * (R_DADO + 7)) + (int)((ty - ay - dir * (R_DADO + 7)) * sg - sinf(sg * 3.1416f) * 70) + g * g;
                    int gt = g < 3 ? 3 : 2;
                    gfx_rect(gx + 1, gy + 1, gt, gt, C_SOMBRA);
                    gfx_rect(gx, gy, gt, gt, LAMA[g % 3]);
                }
            }
            int bx = (int)x, by = (int)y;
            float gi = t_fase * 14;                             // girando: os calombos e o brilho molhado dao a volta
            gfx_disco(bx + 2, by + 3, rr, C_SOMBRA);
            gfx_disco(bx, by, rr + 1, LAMA[0]);
            for (int c = 0; c < 3 && rr > 3; c++) {
                float an = gi * 0.5f + c * 2.094f;
                gfx_disco(bx + (int)(cosf(an) * (rr - 1)), by + (int)(sinf(an) * (rr - 1)), 2, LAMA[0]);
            }
            gfx_disco(bx, by, rr, LAMA[1]);
            gfx_disco(bx - 1, by - 1, rr - 2 > 0 ? rr - 2 : 1, LAMA[2]);
            gfx_pixel(bx + (int)(cosf(gi) * (rr - 2)), by + (int)(sinf(gi) * (rr - 2)), LAMA[3]);
            gfx_rect(bx - rr / 2, by - rr / 2, 2, 2, LAMA[3]);
            gfx_pixel(bx + (int)(cosf(gi + 2.5f) * (rr - 1)), by + (int)(sinf(gi + 2.5f) * (rr - 1)), LAMA[0]);
        }
        if (capa && p >= bate && p < 0.96f) {                   // a bolha segura: o barro espirra para fora dela
            float q = (p - bate) / (0.96f - bate), qq = fminf(1, q * 2.0f);
            for (int i = 0; i < 18; i++) {
                float an = i * 0.349f + 0.2f, v = 14 + (i * 37) % 18;
                int x = tx + (int)(cosf(an) * (capa_raio(14) + v * qq)), y = ty + (int)(sinf(an) * (capa_raio(14) + v * qq * 0.7f) + 34 * qq * qq);
                if (q > 0.7f && i % 2) continue;
                int sz = i % 4 == 0 ? 3 : 2;
                gfx_rect(x + 1, y + 1, sz, sz, C_SOMBRA);
                gfx_rect(x, y, sz, sz, LAMA[i % 3]);
            }
            pega_rotulo(tx, ty, q < 0.9f ? q : 0, "protegido", C_VENTO);
        }
        if (!capa && p >= bate && p < 0.96f) {                  // SPLAT: o barro achata, os respingos voam e escorrem
            float q = (p - bate) / (0.96f - bate);
            if (q < 0.22f) {                                    // a panqueca de lama no instante do tapa
                float qs = q / 0.22f;
                int w = 10 + (int)(qs * 14), h = 4 + (int)(qs * 3);
                for (int yy = -h; yy <= h; yy++) {
                    int ww = (int)(w * sqrtf(1 - (float)(yy * yy) / (float)((h + 1) * (h + 1))));
                    gfx_rect(tx - ww, ty + yy, 2 * ww + 1, 1, yy < -h / 2 ? LAMA[2] : LAMA[1]);
                }
            }
            for (int i = 0; i < 24; i++) {
                float an = i * 0.2618f + 0.2f, v = 18 + (i * 37) % 24;
                float qq = fminf(1, q * 2.2f);
                int x = tx + (int)(cosf(an) * v * qq), y = ty + (int)(sinf(an) * v * qq * 0.75f + 32 * qq * qq);
                if (q > 0.7f && i % 2) continue;
                int sz = i % 4 == 0 ? 4 : i % 3 ? 2 : 3;
                gfx_rect(x + 1, y + 1, sz, sz, C_SOMBRA);
                gfx_rect(x, y, sz, sz, LAMA[i % 3]);
                if (sz == 4) gfx_pixel(x, y, LAMA[3]);
            }
            for (int g = 0; g < 3 && pegou; g++) {              // os pingos escorrendo do dado
                float c = fmodf(q * 1.8f + g * 0.31f, 1.0f);
                int x = tx - 8 + g * 8, y = ty + 11 + (int)(c * 14);
                gfx_rect(x, y - 3, 2, 3 + (int)(c * 3), LAMA[0]);
                gfx_rect(x, y, 2, 2, LAMA[1]);
            }
            char t[32];
            if (pegou && e->valor == 1) snprintf(t, sizeof t, "sujou o lado %s", lado_txt(bi < J[r].n_col ? J[r].col[bi].tipo : -1, l));
            else if (pegou) snprintf(t, sizeof t, "sujou %d lados", e->valor);
            else snprintf(t, sizeof t, "não grudou");
            pega_rotulo(tx, ty, q < 0.9f ? q : 0, t, pegou ? LAMA[3] : C_TEXTO_M);
        }
        break;
    }
    case AD_DINAMITE: {                                         // o pavio queima ate o dado e BUM; anulada, apaga numa fumacinha
        int fx = ax + 2, fy = ay - R_DADO + 5;                  // o pavio sai do alto do dado e sobe torto
        float pb = 0.36f / duracao_de(e);                       // o BUM: junto com o grave do som
        float queima = e->valor > 0 ? fminf(1, p / pb) : fminf(1, p / 0.5f) * 0.45f;   // anulada: queima um pouco e morre
        int n = 18, ate = (int)lroundf((1 - queima) * n);
        int tx = fx, ty = fy;
        for (int pass = 0; pass < 2; pass++)                    // o cordao, do dado ate a ponta: o contorno, depois a corda
            for (int i = 0; i <= ate; i++) {                    // (o que ja queimou nao se desenha)
                float s2 = (float)i / n;
                int px = fx + (int)lroundf(s2 * 14 + sinf(s2 * 6.0f) * 4), py = fy - (int)lroundf(s2 * (R_DADO + 16));
                if (!pass) { gfx_rect(px - 1, py - 1, 5, 5, C_BARRA); continue; }
                if (i == ate) { tx = px + 1; ty = py + 1; }
                gfx_rect(px, py, 3, 3, (i & 1) ? RGB(66, 40, 24) : RGB(120, 78, 50));
                gfx_pixel(px, py, RGB(156, 106, 64));           // o brilho da corda torcida
            }
        bool vivo = e->valor > 0 ? p < pb : p < 0.5f;
        if (vivo) {                                             // a faisca na ponta, chiando, e as fagulhas pulando
            int b = (int)(t_fase * 20) % 3 ? 3 : 4;
            uint16_t c = (int)(t_fase * 26) % 2 ? C_AMARELO : C_BRANCO;
            disco_pontilhado(tx, ty, 6, C_FOGO, 0.45f + 0.2f * sinf(t_fase * 40));   // o clarao da chama
            gfx_rect(tx - b, ty, 2 * b + 1, 1, c);
            gfx_rect(tx, ty - b, 1, 2 * b + 1, c);
            gfx_rect(tx - 1, ty - 1, 3, 3, C_BRANCO);
            for (int i = 0; i < 6; i++) {
                float f = fmodf(t_fase * 3.1f + i * 0.17f, 1.0f), an = i * 1.05f + t_fase * 4;
                int px = tx + (int)(cosf(an) * f * 9), py = ty - (int)(sinf(an) * f * 7) + (int)(f * f * 8);
                gfx_rect(px, py, 1 + (f < 0.4f), 1 + (f < 0.4f), i % 2 ? C_FOGO : C_AMARELO);
            }
        }
        if (e->valor > 0 && p >= pb) {                          // BUM: o clarao, a fumaca e os pedacos do papel
            float q = (p - pb) / (1 - pb);
            explosao_em(ax, ay, q);
            if (q < 0.55f) {                                    // e a placa do estrondo, pulando
                const char *bum = "BUM!";
                int w = gfx_largura(bum, 1) + 12, by = (zona(j) < CENTRO ? ay + R_DADO + 12 : ay - R_DADO - 34)
                                                     - (int)(sinf(fminf(1, q / 0.2f) * 3.1416f) * 4);
                gfx_rect(ax - w / 2, by - 2, w, TXT_H + 4, C_BARRA);
                txt_c(ax, by, bum, (int)(t_fase * 16) % 2 ? C_AMARELO : C_FOGO, true);
            }
        } else if (e->valor == 0 && p >= 0.45f && p < 0.98f) {  // anulada: um fio de fumaca sobe de onde a faisca morreu
            float q = (p - 0.45f) / 0.53f;
            for (int i = 0; i < 4; i++) {
                float f = q - i * 0.12f;
                if (f < 0) continue;
                int px = tx + (int)(sinf(f * 7 + i) * 3), py = ty - (int)(f * 22);
                disco_pontilhado(px, py, 2 + (int)(f * 3), i % 2 ? RGB(96, 88, 80) : C_CINZA, (1 - f) * 0.7f);
            }
        }
        break;
    }
    case AD_CHICLETE: {                                         // a bola de chiclete enche, estoura, e a goma gruda o dado na mesa
        int bx = ax + 5, by = ay - R_DADO + 3;                  // a bola sai da quina de cima do dado
        if (p < 0.52f) {
            float q = p / 0.52f, rb = 3 + q * q * 13;           // enchendo, e no fim treme de tao cheia
            int rr = (int)rb + (q > 0.8f ? (int)(t_fase * 40) % 2 : 0), cyb = by - rr + 2;
            gfx_disco(bx + 2, cyb + 2, rr, C_SOMBRA);
            gfx_disco(bx, cyb, rr, C_VINHO_CLR);
            gfx_disco(bx, cyb, rr - 1 > 0 ? rr - 1 : 1, C_ROSA);
            gfx_disco(bx + rr / 3, cyb + rr / 3, rr / 3 > 0 ? rr / 3 : 1, C_VINHO_CLR);   // a sombra dentro, embaixo
            gfx_disco(bx + rr / 3, cyb + rr / 3 - 1, rr / 3 > 0 ? rr / 3 : 1, C_ROSA);
            gfx_rect(bx - rr / 2, cyb - rr / 2, 2, 2, C_BRANCO);                // o brilho
            if (rr > 8) gfx_pixel(bx - rr / 2 + 3, cyb - rr / 2 + 1, C_BRANCO);
        } else if (p < 0.66f) {                                 // PLOC: os pedacos de goma voam
            float q = (p - 0.52f) / 0.14f;
            for (int i = 0; i < 14; i++) {
                float an = i * 0.449f + 0.2f, v = 8 + (i * 29) % 9 + q * 14;
                int px = bx + (int)(cosf(an) * v), py = by - 12 + (int)(sinf(an) * v * 0.8f + q * q * 10);
                gfx_rect(px + 1, py + 1, 3, 2, C_SOMBRA);
                gfx_rect(px, py, 3, 2, i % 3 ? C_ROSA : C_VINHO_CLR);
            }
        }
        if (p > 0.55f) chiclete_goma(ax, ay, R_DADO, fminf(1, (p - 0.55f) / 0.3f));   // a goma escorre e gruda
        break;
    }
    case AD_MASSINHA: {                                         // a bolota sai do adesivo, cai na beira do dado, o
        int tx = ax - R_DADO / 2 + 2, ty = ay + R_DADO;         // dedo amassa e ela vira o Remendo do lado mais baixo
        if (p > 0.06f && p < 0.42f) {                           // sai do adesivo crescendo e vai num pulo ate a beira
            float q = (p - 0.06f) / 0.36f, s = q < 0.3f ? q / 0.3f : 1, k = q < 0.3f ? 0 : (q - 0.3f) / 0.7f;
            int bx = sx + (int)((tx - sx) * k), by = sy + (int)((ty - 3 - sy) * k) - (int)(sinf(k * 3.1416f) * 22);
            float r0 = 2 + 5 * s, bate = 0.12f * sinf(q * 21);
            massinha_bola(bx, by, r0 * (1 - bate), r0 * (1 + bate), q * 8);
        } else if (p >= 0.42f && p < 0.82f) {                   // SPLAT: achata na beira; o dedo aperta (a digital) e
            float q = (p - 0.42f) / 0.4f;                       // ela amassa e desamassa, encolhendo para o remendo
            float am = q < 0.12f ? q / 0.12f : 1 - 0.5f * fabsf(sinf((q - 0.12f) * 12)) * (1 - q);
            float enc = q > 0.62f ? 1 - (q - 0.62f) / 0.38f : 1;
            float rx = (6 + 6 * am) * enc, ry = (6 - 3 * am) * (0.35f + 0.65f * enc);
            massinha_bola(tx, ty - 2, rx, ry, 4.2f + q * 1.5f);
            if (q > 0.2f && q < 0.7f && rx > 5)                 // a digital do dedo que apertou: arcos escuros
                for (int a2 = 0; a2 < 3; a2++)
                    for (int s2 = -4; s2 <= 4; s2++) {
                        float an = 3.6f + s2 * 0.16f;
                        int px = tx + 1 + (int)(cosf(an) * (2 + a2 * 2) * rx / 8), py = ty - 1 + (int)(sinf(an) * (1 + a2) * ry / 5);
                        if ((s2 + a2) % 3) gfx_pixel(px, py, C_EBANO_B);
                    }
            for (int i = 0; i < 9 && q < 0.3f; i++) {           // os respingos de massinha da batida
                float an = 3.4f + i * 0.33f, v = 7 + q / 0.3f * 12 + (i % 3) * 3;
                int px = tx + (int)(cosf(an) * v), py = ty - 2 + (int)(sinf(an) * v * 0.55f) + (int)(q * q * 50);
                gfx_rect(px + 1, py + 1, 2, 2, C_SOMBRA);
                gfx_rect(px, py, 2 + (i % 2), 2, MASSA[i % 3][0]);
            }
        }
        if (p > 0.74f) {                                        // o Remendo no lado: a pilula verde com o numero,
            ad_pilula(tx, ty + 1, AD_REMENDO, e->valor, p < 0.8f);   // acesa ao chegar, e o pesponto correndo em volta
            int w = ad_pilula_w(e->valor), n = (int)(fminf(1, (p - 0.76f) / 0.18f) * 16);
            int x0 = tx - w / 2 - 3, y0 = ty + 1 - 7, ww = w + 6, hh = 14;
            for (int i = 0; i < n; i++) {                       // os pontos de costura, de dois em dois pixels
                int per = 2 * (ww + hh), d2 = i * per / 16, px, py;
                if (d2 < ww) { px = x0 + d2; py = y0; }
                else if (d2 < ww + hh) { px = x0 + ww; py = y0 + d2 - ww; }
                else if (d2 < 2 * ww + hh) { px = x0 + ww - (d2 - ww - hh); py = y0 + hh; }
                else { px = x0; py = y0 + hh - (d2 - 2 * ww - hh); }
                gfx_rect(px, py, 2, 1, C_BRANCO);
            }
        }
        break;
    }
    case AD_SUJEIRA: {                                          // a lama borbulha, respinga e pinga; sobe o cheiro e chega a mosca
        static const uint16_t LAMA[4] = { RGB(78, 46, 30), RGB(120, 78, 50), RGB(156, 106, 64), RGB(190, 156, 86) };
        static const uint16_t FEDOR[2] = { RGB(130, 204, 112), RGB(88, 152, 84) };
        if (p < 0.3f) {                                         // ploc: duas bolhas de lama crescem na face e estouram
            for (int b = 0; b < 2; b++) {
                float qb = (p - b * 0.09f) / 0.18f;
                if (qb <= 0 || qb >= 1) continue;
                int bx = ax - 5 + b * 9, by = ay - 3 + b * 5, rb = 1 + (int)(qb * 4);
                if (qb < 0.8f) {
                    gfx_disco(bx, by, rb, LAMA[1]);
                    gfx_disco(bx - 1, by - 1, rb - 1 > 0 ? rb - 1 : 1, LAMA[2]);
                    gfx_pixel(bx - rb / 2, by - rb / 2, LAMA[3]);
                } else
                    for (int k = 0; k < 6; k++) {               // estourou: os pingos da bolha
                        float an = k * 1.047f + b;
                        gfx_rect(bx + (int)(cosf(an) * 7), by + (int)(sinf(an) * 6), 2, 2, LAMA[k % 2 + 1]);
                    }
            }
        }
        float q = fminf(1, p / 0.25f);
        for (int i = 0; i < 12 && p < 0.95f; i++) {             // a lama respinga na volta do dado
            float an = i * 0.5236f + 0.26f, v = R_DADO + 1 + q * (3 + (i * 5) % 4);
            int bx = ax + (int)(cosf(an) * v), by = ay + (int)(sinf(an) * v * 0.9f);
            int b = (int)(q * (1 + (i * 7) % 3));
            if (b > 0) { gfx_disco(bx + 1, by + 1, b, C_SOMBRA); gfx_disco(bx, by, b, LAMA[i % 2]); gfx_pixel(bx - 1, by - 1, LAMA[2]); }
        }
        for (int g = 0; g < 4 && p > 0.15f && p < 0.95f; g++) { // os pingos caindo da beira de baixo
            float c = fmodf((p - 0.15f) * 2.2f + g * 0.27f, 1.0f);
            int x = ax - 9 + g * 6, y = ay + R_DADO - 1 + (int)(c * c * 18);
            gfx_rect(x + 1, y + 1, 2, 2 + (int)(c * 2), C_SOMBRA);
            gfx_rect(x, y, 2, 2 + (int)(c * 2), LAMA[g % 2]);
        }
        for (int w = 0; w < 3 && p > 0.25f && p < 0.95f; w++) { // o cheiro: tres fumacinhas tortas subindo
            float c = fmodf((p - 0.25f) * 1.4f + w * 0.33f, 1.0f);
            int x0 = ax - 9 + w * 9, y0 = ay - R_DADO - 3 - (int)(c * 24);
            for (int s = 0; s < 8; s++) {
                int x = x0 + (int)(sinf(c * 9 + s * 0.8f + w * 2) * 3), y = y0 - s * 2;
                if ((s + w) % 3 == 2) continue;
                gfx_rect(x, y, 2, 2, c < 0.6f ? FEDOR[0] : FEDOR[1]);
            }
        }
        if (p > 0.2f && p < 0.97f) {                            // a mosca: chega rodando o dado num oito, as asas batendo
            float t = (p - 0.2f) * 9, chega = fminf(1, (p - 0.2f) / 0.15f);
            int fx = ax + (int)((sinf(t) * (R_DADO + 9)) * chega + (1 - chega) * 50);
            int fy = ay - R_DADO / 2 + (int)(sinf(t * 2) * 8 * chega - (1 - chega) * 30);
            bool asa = (int)(t_fase * 30) % 2, frente = cosf(t) > 0;
            gfx_rect(fx + 1, fy + 3, 4, 2, C_SOMBRA);
            gfx_rect(fx, fy, 4, 3, C_EBANO);
            gfx_rect(fx + (frente ? 3 : 0), fy, 1, 2, C_VERMELHO);        // os olhos vermelhos, na frente
            gfx_rect(fx - 1, fy - (asa ? 3 : 1), 2, asa ? 3 : 2, C_PRATA);   // as asas batendo
            gfx_rect(fx + 3, fy - (asa ? 3 : 1), 2, asa ? 3 : 2, C_PRATA);
        }
        break;
    }
    case AD_ESTRELINHA:                                         // uma estrelinha pula em cima de cada dado valendo
        for (int k = 0; k < N_FILA && p < 0.95f; k++) {
            if (!(e->mascara >> k & 1)) continue;
            float q = (p - 0.1f - k * 0.1f) / 0.35f;
            if (q <= 0) continue;
            if (q > 1) q = 1;
            int x = SLOT_X(k), y = zona(j) + dir * (R_DADO + 6) - (int)(sinf(q * 3.1416f) * 10) * (dir < 0 ? 1 : -1);
            ad_icone(x - 3, y - 3, AD_ESTRELINHA, 1, d->tinta);
            if (q >= 1 && (int)(t_fase * 12 + k) % 3) gfx_pixel(x + 4, y - 4, C_BRANCO);
        }
        break;
    case AD_IMANTADO: {                                         // as linhas do ima entre os dois dados
        int bx = SLOT_X(e->alvo_k);
        for (int l = 0; l < 3 && p < 0.9f; l++) {
            int alto = 8 + l * 7;
            for (int i = 0; i <= 16; i++) {
                float s2 = i / 16.0f;
                if ((i + (int)(t_fase * 20)) % 4 == 0) continue;   // a corrente andando
                int x = ax + (int)((bx - ax) * s2), y = ay + dir * (R_DADO - 4 + (int)(sinf(s2 * 3.1416f) * alto));
                gfx_rect(x, y, 2, 2, l == 1 ? d->tinta : d->luz);
            }
        }
        break;
    }
    case AD_PURPURINA:                                          // um punhado de brilho sobe do dado e cai piscando
        for (int i = 0; i < 40 && p < 0.95f; i++) {
            static const uint16_t K[3] = { RGB(246, 222, 132), C_BRANCO, RGB(226, 164, 168) };
            float q = fminf(1, p / 0.9f);
            float vx = ((i * 37) % 21 - 10) * 3.2f, vy = 60 + (i * 53) % 40;
            int x = ax + (int)(vx * q), y = ay - (int)(vy * q) + (int)(150 * q * q) * (dir < 0 ? 1 : 1);
            if ((i + (int)(t_fase * 15)) % 4 == 0) continue;     // piscando
            uint16_t k = K[i % 3];
            if (i % 4 == 0) {                                   // os maiores: uma cruzinha
                gfx_pixel(x - 1, y, k); gfx_pixel(x + 1, y, k); gfx_pixel(x, y - 1, k); gfx_pixel(x, y + 1, k);
            }
            gfx_rect(x, y, i % 3 ? 1 : 2, i % 3 ? 1 : 2, k);
        }
        break;
    case AD_VELCRO: {                                           // as duas fitas se soltam e grudam de volta
        float q = p < 0.35f ? p / 0.35f : p < 0.6f ? 1 : fmaxf(0, 1 - (p - 0.6f) / 0.15f);
        int abre = (int)(q * 8), y0 = ay + dir * (R_DADO + 6);
        for (int f = 0; f < 2 && p < 0.92f; f++) {
            int y = y0 + (f ? abre : -abre) / 2 + (f ? 2 : -3);
            gfx_rect(ax - 13, y + 1, 26, 4, C_SOMBRA);
            gfx_rect(ax - 14, y, 26, 4, f ? d->tinta : gfx_mistura(d->tinta, C_BRANCO, 40));
            for (int i = 0; i < 7; i++) gfx_pixel(ax - 13 + i * 4, f ? y - 1 : y + 4, f ? d->tinta : C_BRANCO);   // os ganchinhos
        }
        break;
    }
    case AD_FIGURINHA: {                                        // as figurinhas juntadas abrem em leque
        int n = e->valor > 0 ? e->valor : 1;
        if (n > 9) n = 9;
        for (int c = 0; c < n && p < 0.95f; c++) {
            float q = (p - 0.1f - c * 0.06f) / 0.25f;
            if (q <= 0) continue;
            if (q > 1) q = 1;
            float an = (c - (n - 1) / 2.0f) * 0.42f;              // o leque, de um lado ao outro
            int rr = (int)(q * (R_DADO + 26));
            int x = ax + (int)(sinf(an) * rr), y = ay + dir * (int)(cosf(an) * rr);
            bool nova = c == n - 1;                             // a ultima (a deste lance) pisca
            gfx_rect(x - 3, y - 4 + 1, 7, 9, C_SOMBRA);
            gfx_rect(x - 4, y - 5, 8, 10, nova && (int)(t_fase * 12) % 2 ? C_OURO : d->tinta);
            gfx_rect(x - 3, y - 4, 6, 8, C_BRANCO);
            gfx_rect(x - 1, y - 2, 2, 2, RGB(190, 56, 60));      // o jogador do cromo
            gfx_rect(x - 2, y, 4, 2, RGB(190, 56, 60));
        }
        break;
    }
    case AD_PATINHO: {                                          // o patinho pula do dado: feliz (+2) ou com a nuvem (-2)
        float q = fminf(1, p / 0.5f);
        int x = ax - R_DADO - 14, y = ay + dir * (R_DADO + 6) - (int)(sinf(q * 3.1416f * 2) * 6) * (dir < 0 ? 1 : -1);
        if (p < 0.92f) {
            gfx_disco(x, y, 14, C_SOMBRA);
            gfx_disco(x, y - 1, 13, d->fundo);
            ad_icone(x - 10, y - 11, AD_PATINHO, 3, d->tinta);
        }
        if (e->valor < 0) {                                     // a nuvem de chuva em cima dele
            if (p > 0.15f && p < 0.92f) {
                gfx_disco(x - 4, y - 20, 5, C_ACO); gfx_disco(x + 4, y - 21, 6, C_ACO);
                for (int i = 0; i < 3; i++) {
                    float g = fmodf(p * 3 + i * 0.33f, 1.0f);
                    gfx_rect(x - 5 + i * 5, y - 14 + (int)(g * 12), 1, 3, RGB(96, 134, 196));
                }
            }
        } else if (p > 0.3f && p < 0.92f)                       // brilhinhos
            for (int i = 0; i < 4; i++) {
                float an = i * 1.57f + p * 6;
                if ((int)(t_fase * 12 + i) % 2) gfx_rect(x + (int)(cosf(an) * 17), y + (int)(sinf(an) * 15), 2, 2, C_BRANCO);
            }
        break;
    }
    case AD_ETIQUETA: {                                         // as etiquetas da bolsa caem uma sobre a outra
        int n = e->valor > 0 ? e->valor : 1;
        if (n > 9) n = 9;
        for (int c = 0; c < n && p < 0.95f; c++) {
            float q = (p - 0.08f - c * 0.07f) / 0.22f;
            if (q <= 0) continue;
            if (q > 1) q = 1;
            int x = ax - 16 + (c % 3) * 16, y0 = ay + dir * (R_DADO + 10 + (c / 3) * 9);
            int y = y0 - (int)((1 - q) * 30) * (dir < 0 ? 1 : -1);
            gfx_rect(x - 5, y - 2, 11, 6, C_SOMBRA);
            gfx_rect(x - 6, y - 3, 11, 6, d->tinta);
            gfx_rect(x - 5, y - 1, 1, 2, d->fundo);              // o furo
            gfx_linha(x - 5, y, x - 9, y - 4, d->luz);           // o barbante
        }
        break;
    }
    case AD_BILHETE: {                                          // o dourado passa por cada dado com bonus e pelo placar
        for (int k = 0; k < N_FILA; k++) {
            if (!(e->mascara >> k & 1)) continue;
            float q = (p - 0.2f - k * 0.08f) / 0.3f;
            if (q <= 0 || q >= 1) continue;
            int rr = R_DADO + 2 + (int)(q * 10);
            for (int i = 0; i < 16; i++) {
                float an = i * 0.3927f + q * 2;
                gfx_rect(SLOT_X(k) + (int)(cosf(an) * rr), zona(j) + (int)(sinf(an) * rr), 2, 2,
                         i % 2 ? d->tinta : C_AMARELO);
            }
        }
        if (e->valor > 0 && p > 0.45f && p < 0.95f) {           // a parte de fora: o placar
            float q = (p - 0.45f) / 0.5f;
            for (int i = 0; i < 10; i++) {
                float an = i * 0.628f + q * 3;
                int rr = 12 + (int)(q * 16);
                gfx_rect(PLACAR_X + (int)(cosf(an) * rr), zona(j) + (int)(sinf(an) * rr * 0.6f), 2, 2, C_AMARELO);
            }
        }
        break;
    }
    case AD_RATOEIRA: {                                         // a mola estala no dado e a barra vai ate o maior dele
        if (e->alvo_j == e->de_j && e->alvo_k == e->de_k) {     // anulado: a ratoeira fecha no vazio e o queijo fica
            float q = fminf(1, p / 0.18f), an = 3.1416f * (1 - q * q);
            if (p < 0.4f) gfx_linha_grossa(ax, ay, ax + (int)(cosf(an) * (R_DADO + 4)), ay - (int)(sinf(an) * (R_DADO + 4)), 3, C_PRATA);
            for (int i = 0; i < 8 && p > 0.18f && p < 0.34f; i++) {   // o estalo
                float a2 = i * 0.785f, rr = R_DADO + 3 + (p - 0.18f) * 60;
                gfx_rect(ax + (int)(cosf(a2) * rr), ay + (int)(sinf(a2) * rr), 2, 2, C_PRATA);
            }
            if (p > 0.22f && p < 0.95f) {                       // o queijo sobe do dado, balancando
                float s = fminf(1, (p - 0.22f) / 0.2f), ss = s * s * (3 - 2 * s);
                int cx = ax + (int)(sinf(t_fase * 5) * 2), cy = ay - (int)(ss * (R_DADO + 10));
                int w = 7, h = 5;
                gfx_disco(cx + 1, cy + h + 3, 4, C_SOMBRA);
                for (int y = -h; y <= h; y++) {                 // a fatia de lado: o corte reto a direita
                    int x0 = cx + w - (y + h) * w / h;
                    gfx_rect(x0, cy + y, cx + w - x0 + 1, 1, C_AMARELO);
                    gfx_pixel(x0, cy + y, C_OURO);             // a casca
                }
                gfx_rect(cx - w, cy + h, 2 * w + 1, 1, C_OURO);
                gfx_rect(cx + w, cy - h, 1, 2 * h + 1, C_LATAO);
                gfx_disco(cx + 3, cy + 1, 1, C_OURO); gfx_pixel(cx - 1, cy + 3, C_OURO); gfx_pixel(cx + 5, cy - 2, C_OURO);   // os furos
                for (int i = 0; i < 3 && s >= 1; i++) {        // e brilha
                    int fx = cx - 9 + i * 9, fy = cy - h - 4 - (int)(fmodf(t_fase * 20 + i * 7, 6));
                    if ((int)(t_fase * 8 + i) % 3) { gfx_pixel(fx, fy, C_BRANCO); gfx_pixel(fx - 1, fy, C_AMARELO); gfx_pixel(fx + 1, fy, C_AMARELO); }
                }
            }
            break;
        }
        int bx = SLOT_X(e->alvo_k), by = zona(e->alvo_j);
        float q = fminf(1, p / 0.15f);
        float an = 3.1416f * (1 - q);                           // a barra gira por cima do dado
        if (p < 0.5f) gfx_linha_grossa(ax, ay, ax + (int)(cosf(an) * (R_DADO + 4)), ay - (int)(sinf(an) * (R_DADO + 4)), 3, C_PRATA);
        float m = (p - 0.15f) / 0.3f;
        if (m > 0 && p < 0.9f) {                                // a mola esticando ate o alvo
            if (m > 1) m = 1;
            int n = 14;
            for (int i = 0; i < n; i++) {
                float s1 = i / (float)n * m, s2 = (i + 1) / (float)n * m;
                int x1 = ax + (int)((bx - ax) * s1) + (i % 2 ? 3 : -3), y1 = ay + (int)((by - ay) * s1);
                int x2 = ax + (int)((bx - ax) * s2) + (i % 2 ? -3 : 3), y2 = ay + (int)((by - ay) * s2);
                gfx_linha(x1 + 1, y1 + 1, x2 + 1, y2 + 1, C_SOMBRA);
                gfx_linha(x1, y1, x2, y2, d->tinta);
            }
            if (m >= 1) for (int i = 0; i < 12; i++) {          // o impacto
                float a2 = i * 0.5236f;
                int rr = R_DADO + 2 + (int)((p - 0.45f) * 30);
                gfx_rect(bx + (int)(cosf(a2) * rr), by + (int)(sinf(a2) * rr), 2, 2, d->tinta);
            }
        }
        break;
    }
    case AD_SELO: {
        int lx = ax + R_DADO - 4, ly = ay - R_DADO + 4;
        if (rompe) {                                            // o lacre racha e as metades caem
            float q = fminf(1, p / 0.7f);
            for (int h = -1; h <= 1 && p < 0.85f; h += 2)
                lacre_cera(lx + h * (1 + (int)(q * 12)), ly - (int)(sinf(q * 3.1416f) * 12) + (int)(q * q * 22), 4, h);
        } else {                                                // o carimbo desce e lacra: amassa ao bater
            float q = fminf(1, p / 0.3f);
            int bate = p > 0.3f && p < 0.4f;
            lacre_cera(lx, ly - (int)((1 - q * q) * 34), 4 + bate, 0);
            if (bate) for (int i = 0; i < 6; i++) gfx_pixel(lx - 7 + i * 3, ly + 6 - (i % 2), CERA[2]);
        }
        break;
    }
    case AD_CONFETE:                                            // a chuva de papel picado
        for (int i = 0; i < 24 && p < 0.95f; i++) {
            static const uint16_t K[6] = { RGB(228, 194, 106), RGB(96, 134, 196), RGB(226, 164, 168),
                                           RGB(88, 152, 84), RGB(190, 56, 60), RGB(150, 112, 160) };
            float an = i * 0.2618f + 0.4f, v = 50 + (i * 37) % 60, q = fminf(1, p / 0.8f);
            int x = ax + (int)(cosf(an) * v * q), y = ay + (int)(sinf(an) * v * q * 0.7f - 40 * q + 90 * q * q);
            gfx_rect(x, y, (i + (int)(t_fase * 12)) % 2 ? 2 : 3, (i + (int)(t_fase * 12)) % 2 ? 3 : 2, K[i % 6]);
        }
        break;
    case AD_ELETRONICO:                                         // raios em volta do dado
        if (p < 0.75f && (int)(t_fase * 24) % 3) {
            for (int b = 0; b < 4; b++) {
                float an = b * 1.5708f + 0.78f + p * 2;
                int x0 = ax + (int)(cosf(an) * (R_DADO + 2)), y0 = ay + (int)(sinf(an) * (R_DADO + 2));
                int x1 = x0, y1 = y0;
                for (int s = 1; s <= 3; s++) {
                    int x2 = ax + (int)(cosf(an + (s % 2 ? 0.25f : -0.25f)) * (R_DADO + 2 + s * 7));
                    int y2 = ay + (int)(sinf(an + (s % 2 ? 0.25f : -0.25f)) * (R_DADO + 2 + s * 7));
                    gfx_linha_grossa(x1, y1, x2, y2, 2, d->fundo);
                    gfx_linha(x1, y1, x2, y2, C_BRANCO);
                    x1 = x2; y1 = y2;
                }
            }
        }
        break;
    case AD_RASPADINHA:                                         // a raspa prateada saindo
        for (int i = 0; i < 16 && p < 0.7f; i++) {
            float q = fmodf(p * 2.2f + i * 0.13f, 1.0f);
            int x = ax - 8 + (i * 5) % 16 + (int)(q * ((i % 3) - 1) * 14), y = ay - (int)(q * 26) * (dir < 0 ? 1 : -1);
            gfx_rect(x, y, 2, 1, i % 2 ? C_PRATA : C_BRANCO);
        }
        break;
    case AD_FERMENTO:                                           // bolhas subindo e crescendo
        for (int i = 0; i < 8 && p < 0.95f; i++) {
            float q = fmodf(p * 1.5f + i * 0.125f, 1.0f);
            int x = ax - 12 + (i * 7) % 24 + (int)(sinf(q * 6 + i) * 3), y = ay + dir * (int)(q * 40);
            int r = 1 + (int)(q * 4);
            gfx_disco(x, y, r, gfx_mistura(fundo, C_FELTRO, (int)(q * 60)));
            if (r > 2) gfx_pixel(x - 1, y - 1, C_BRANCO);
        }
        break;
    case AD_DOURADO: {                                          // a moeda salta do dado para a sua faixa
        int bx = ficha_px[j] - 46, by = ficha_py[j];
        float q = (p - 0.12f) / 0.55f;
        for (int r = 3; r >= 0 && q > 0; r--) {
            float t = q - r * 0.05f;
            if (t < 0 || t > 1) continue;
            float s = t * t * (3 - 2 * t);
            int x = ax + (int)((bx - ax) * s), y = ay + (int)((by - ay) * s) - (int)(sinf(s * 3.1416f) * 60);
            if (r) { gfx_rect(x - 1, y - 1, 2, 2, C_AMARELO); continue; }
            gfx_disco(x, y, 6, C_LATAO_ESC);
            gfx_disco(x, y, 5, C_OURO);
            gfx_rect(x - 2, y - 3, 2, 2, C_AMARELO);
        }
        if (q > 1 && p < 0.95f)
            for (int i = 0; i < 6; i++) {                       // chegou: brilho
                float an = i * 1.047f;
                int rr = 6 + (int)((q - 1) * 30);
                gfx_rect(bx + (int)(cosf(an) * rr), by + (int)(sinf(an) * rr), 2, 2, C_AMARELO);
            }
        break;
    }
    case AD_COLEIRA: {                                          // a guia sai da coleira, laca o ladrao e da o tranco
        int tx = SLOT_X(e->alvo_k < N_FILA ? e->alvo_k : 0), ty = zona(e->alvo_j);
        float vai = fminf(1, p / 0.34f), tranco = p < 0.34f ? 0 : p < 0.46f ? (p - 0.34f) / 0.12f : 1;
        float volta = p > 0.70f ? fminf(1, (p - 0.70f) / 0.25f) : 0;
        float alcance = vai * (1 - volta);
        if (alcance > 0.02f) {
            float ex = ax + (tx - ax) * alcance, ey = ay + (ty - ay) * alcance;
            float bamba = (1 - tranco) * 18 * alcance;          // a guia bamba, que estica de uma vez no tranco
            int n = 24, px = ax, py = ay;
            for (int i = 1; i <= n; i++) {
                float q = i / (float)n;
                int x = ax + (int)((ex - ax) * q), y = ay + (int)((ey - ay) * q + sinf(q * 3.1416f) * bamba);
                gfx_linha_grossa(px + 1, py + 1, x + 1, y + 1, 2, C_BARRA);
                gfx_linha_grossa(px, py, x, y, 2, i % 3 ? d->fundo : d->luz);
                px = x; py = y;
            }
            if (tranco > 0 && tranco < 1) {                     // o tranco: o laco aperta no dado do ladrao
                anel(tx, ty, R_DADO + 2 + (int)(tranco * 8), 2, tranco < 0.5f ? C_BRANCO : d->luz);
                for (int i = 0; i < 6; i++) {
                    float an = i * 1.047f + 0.3f, r = R_DADO + 4 + tranco * 10;
                    gfx_rect(tx + (int)(cosf(an) * r), ty + (int)(sinf(an) * r), 2, 2, C_AMARELO);
                }
            }
        }
        if (p > 0.40f && p < 0.80f) {                           // o pingente balancando: o sininho
            float b = sinf((p - 0.40f) * 40) * (0.80f - p) * 6;
            int sx = ax + (int)b, sy = ay + R_DADO + 4;
            gfx_rect(sx - 3, sy - 2, 7, 6, C_BARRA);
            gfx_rect(sx - 2, sy - 1, 5, 4, C_OURO);
            gfx_pixel(sx - 1, sy, C_AMARELO);
        }
        break;
    }
    case AD_TIQUETE: {                                          // a catraca gira um terco de volta e a luz verde pisca
        int cx = ax, cy = ay - R_DADO - 16;
        float giro = p < 0.25f ? 0 : p < 0.60f ? (p - 0.25f) / 0.35f : 1;
        giro = giro * giro * (3 - 2 * giro);
        if (p < 0.92f) {
            gfx_rect(cx - 9, cy + 6, 19, 5, C_BARRA);            // o pe da catraca
            gfx_rect(cx - 8, cy + 7, 17, 3, C_ACO);
            for (int b = 0; b < 3; b++) {                        // os tres bracos
                float an = -1.5708f + b * 2.0944f + giro * 2.0944f;
                int bx = cx + (int)(cosf(an) * 11), by = cy + (int)(sinf(an) * 6);
                gfx_linha_grossa(cx + 1, cy + 1, bx + 1, by + 1, 2, C_BARRA);
                gfx_linha_grossa(cx, cy, bx, by, 2, C_PRATA);
            }
            gfx_rect(cx - 2, cy - 2, 5, 5, C_BARRA);
            gfx_rect(cx - 1, cy - 1, 3, 3, C_FERRO);
            bool bip = (p > 0.12f && p < 0.24f) || (p > 0.62f && p < 0.80f && (int)(p * 40) % 2);
            gfx_rect(cx + 7, cy - 9, 4, 4, C_BARRA);
            gfx_rect(cx + 8, cy - 8, 2, 2, bip ? RGB(130, 204, 112) : RGB(36, 60, 40));
        }
        break;
    }
    case AD_LOBO: {                                             // tres garras no placar do rival
        int px = PLACAR_X, py = zona(e->alvo_j);
        for (int g = 0; g < 3; g++) {
            float q = (p - 0.2f - g * 0.08f) / 0.18f;
            if (q <= 0 || p > 0.95f) continue;
            if (q > 1) q = 1;
            int x0 = px - 22 + g * 12, y0 = py - 20, x1 = x0 + (int)(16 * q), y1 = y0 + (int)(38 * q);
            gfx_linha_grossa(x0 + 1, y0 + 1, x1 + 1, y1 + 1, 3, C_SOMBRA);
            gfx_linha_grossa(x0, y0, x1, y1, 3, d->fundo);
            gfx_linha(x0, y0, x1, y1, C_ROSA);
        }
        break;
    }
    case AD_MIRA: {                                             // a mira vai ate o alvo e trava
        int bx = SLOT_X(e->alvo_k), by = zona(e->alvo_j);
        float q = fminf(1, p / 0.4f), s = q * q * (3 - 2 * q);
        int x = ax + (int)((bx - ax) * s), y = ay + (int)((by - ay) * s);
        int r = q < 1 ? 14 : 14 + (int)(fmaxf(0, 0.6f - p) * 20);
        if (p < 0.9f) {
            for (int i = 0; i < 24; i++) {
                float an = i * 0.2618f;
                gfx_rect(x + (int)(cosf(an) * r), y + (int)(sinf(an) * r), 2, 2, d->luz);
            }
            gfx_rect(x - r - 5, y, 8, 2, d->luz); gfx_rect(x + r - 2, y, 8, 2, d->luz);
            gfx_rect(x, y - r - 5, 2, 8, d->luz); gfx_rect(x, y + r - 2, 2, 8, d->luz);
            if (q >= 1 && (int)(t_fase * 16) % 2) gfx_disco(x, y, 3, C_BRANCO);
        }
        break;
    }
    case AD_GORJETA: {                                          // as fichas do rival para voce
        int r = e->alvo_j;
        for (int i = 0; i < e->valor && i < 6; i++) {
            float q = p / 0.55f - i * 0.14f;
            if (q < 0 || q > 1) continue;
            float s = q * q * (3 - 2 * q);
            int x = ficha_px[r] + (int)((ficha_px[j] - ficha_px[r]) * s) + 30;
            int y = ficha_py[r] + (int)((ficha_py[j] - ficha_py[r]) * s) - (int)(sinf(s * 3.1416f) * 40);
            ficha(x, y, d->luz);
        }
        char sm[8], sp[8];
        snprintf(sm, sizeof sm, "-%d", e->valor);
        snprintf(sp, sizeof sp, "+%d", e->valor);
        if (p > 0.15f && p < 0.9f) txt_sombra_c(ficha_px[r] + 46, ficha_py[r] - 4, sm, C_VINHO_CLR, 1);
        if (p > 0.6f) txt_sombra_c(ficha_px[j] + 46, ficha_py[j] - 4 - (int)((p - 0.6f) * 16), sp, C_OURO, 1);
        break;
    }
    case AD_BIS: {                                              // um lugar fantasma voa para depois do ultimo da sequencia
        int nf = max_fila(j) < N_FILA ? max_fila(j) : N_FILA - 1;
        int bx = SLOT_X(nf), by = zona(j);
        float q = 0;
        for (int f = 0; f < 1; f++) {
            q = (p - 0.15f - f * 0.12f) / 0.5f;
            if (q <= 0 || q >= 1) continue;
            float s = q * q * (3 - 2 * q);
            int x = ax + (int)((bx - ax) * s), y = ay + (int)((by - ay) * s) - (int)(sinf(s * 3.1416f) * (40 + f * 14));
            int w = 14 - (int)(s * 6);
            ad_caixa_borda(x - w / 2, y - w / 2, w, w, d->luz);
            gfx_rect(x - 1, y - 1, 2, 2, C_BRANCO);
        }
        if (q >= 1 && p < 0.95f) {
            char t[8];
            snprintf(t, sizeof t, "+1");
            txt_sombra_c(bx, by - 26 - (int)((p - 0.77f) * 20), t, d->luz, 1);
        }
        break;
    }
    default: break;
    }
}

// O adesivo que agiu no pouso (adesivos_pousou): o mesmo gesto do fim da
// rodada, por cima da mesa, com o adesivo do dado aceso.
// A Dinamite que nao saiu: o adesivo dela salta do dado e fica no ar um
// instante, com a faisca chiando no pavio (o quanto cresceu sobe do dado:
// pouso_toca), e volta.
static void pavio_cresce(const pouso_ad_t *q, float p)
{
    int ax = SLOT_X(q->k), ay = zona(q->j), dir = q->j == baixo ? -1 : 1;   // para o meio da mesa
    float sobe = p < 0.7f ? fminf(1, p / 0.18f) : fmaxf(0, 1 - (p - 0.7f) / 0.3f);
    int sx = ax + R_DADO - 2, sy = ay + dir * (R_DADO - 4 + (int)lroundf(sobe * (2 - sobe) * 12));
    if (sobe <= 0) return;
    if (p > 0.12f && p < 0.6f)                                // o clarao da faisca acendendo
        disco_pontilhado(sx + 5, sy - 9, 7, C_FOGO, 0.25f + 0.15f * sinf(t_fase * 40));
    ad_solto_d(sx, sy, AD_DINAMITE, 2, 0);
}

static void desenha_pouso(void)
{
    if (!n_pouso || fase == F_EFEITOS) return;
    const pouso_ad_t *q = &pouso_q[0];
    if (q->k < 0 || q->k >= N_FILA) return;
    if (q->ad == AD_DINAMITE) { pavio_cresce(q, fminf(1, t_pouso / pouso_dura(q))); return; }
    evento_t e = { 0 };
    e.tipo = EV_ADESIVO;
    e.ad = q->ad;
    e.de_j = (uint8_t)q->j;
    e.de_k = e.alvo_k = (uint8_t)q->k;
    e.alvo_j = (uint8_t)q->q;
    e.bolsa_i = (uint8_t)q->i;
    e.bolsa_lados = q->lados;
    e.bolsa_capa = q->capa;
    e.valor = q->ad == AD_MASSINHA ? pega_lado(q->lados) : q->n;
    desenha_adesivo_agindo(&e, fminf(1, t_pouso / pouso_dura(q)), SLOT_X(q->k), zona(q->j));
}

// Terremoto: a falha corre pelo feltro, do Terremoto ate o dado do
// oponente, em zigue-zague, com a lava acesa dentro e pedrinhas saltando na
// frente; o dado salta dela, e no fim ela se fecha. Por baixo do letreiro.
static void desenha_falha(void)
{
    if (fase != F_EFEITOS || ev_i >= n_ev || t_respiro >= 0) return;
    const evento_t *e = &ev[ev_i];
    float p = t_fase / duracao_evento(ev_i);
    if (e->tipo == EV_TREMOR && e->ad == AD_CASCA) return;   // a casca nao abre falha: ela voa (casca_no_evento)
    if (e->tipo == EV_TREMOR && e->alvo_k < N_FILA) {
        int ax = SLOT_X(e->de_k), ay = zona(e->de_j), bx = SLOT_X(e->alvo_k), by = zona(e->alvo_j);
        int y0 = ay + (by > ay ? R_DADO + 4 : -R_DADO - 4), y1 = by + (by > ay ? -R_DADO - 2 : R_DADO + 2);
        float q = (p - TREMOR_RACHA) / (TREMOR_SALTA - TREMOR_RACHA);
        float fecha = p > TREMOR_POUSA ? (p - TREMOR_POUSA) / (1 - TREMOR_POUSA) : 0;
        if (q > 0 && fecha < 1) {
            if (q > 1) q = 1;
            enum { N = 14 };
            float px[N + 1], py[N + 1];
            float dx = (float)(bx - ax), dy = (float)(y1 - y0), len = sqrtf(dx * dx + dy * dy);
            float nx = len > 0 ? -dy / len : 0, ny = len > 0 ? dx / len : 0;
            for (int i = 0; i <= N; i++) {
                float t = i / (float)N, off = (i == 0 || i == N) ? 0 : (float)((int)(hash2(i, e->de_k * 7 + e->alvo_k) % 15) - 7) * 1.4f;
                px[i] = ax + dx * t + nx * off;
                py[i] = y0 + dy * t + ny * off;
            }
            float frente = q * N;
            int w = (int)lroundf(4 * (1 - fecha));
            for (int pass = 0; pass < 3; pass++) {           // a beira escura, a lava e o miolo aceso
                int ww = pass == 0 ? w + 2 : pass == 1 ? w : w - 2;
                if (ww < 1) continue;
                uint16_t c = pass == 0 ? C_BARRA : pass == 1 ? C_FOGO : ((int)(t_fase * 14) % 2 ? C_AMARELO : RGB(238, 162, 74));
                for (int i = 0; i < N && i < frente; i++) {
                    float f = frente - i < 1 ? frente - i : 1;
                    gfx_linha_grossa((int)px[i], (int)py[i], (int)(px[i] + (px[i + 1] - px[i]) * f),
                                     (int)(py[i] + (py[i + 1] - py[i]) * f), ww, c);
                }
            }
            for (int i = 3; i < N && i < frente && fecha < 0.5f; i += 4) {   // os galhos, secos
                int s2 = (i / 4) % 2 ? 1 : -1;
                gfx_linha_grossa((int)px[i], (int)py[i], (int)(px[i] + nx * 9 * s2 + dx / len * 4),
                                 (int)(py[i] + ny * 9 * s2 + dy / len * 4), 1, C_BARRA);
            }
            if (q < 1) {                                      // pedrinhas na frente da falha
                int fi = (int)frente < N ? (int)frente : N - 1;
                float fx = px[fi] + (px[fi + 1] - px[fi]) * (frente - fi), fy = py[fi] + (py[fi + 1] - py[fi]) * (frente - fi);
                for (int k2 = 0; k2 < 5; k2++) {
                    float tt = fmodf(t_fase * 4 + k2 * 0.21f, 1.0f);
                    int rx = (int)(fx + ((int)(hash2(k2, 3) % 13) - 6) * tt * 1.6f);
                    int ry = (int)(fy - sinf(tt * 3.1416f) * (8 + k2 * 2));
                    gfx_rect(rx - 1, ry - 1, 3, 3, C_BARRA);
                    gfx_rect(rx, ry, 2, 2, k2 % 2 ? C_CINZA : C_TERRA);
                }
            }
        }
    }
}

// O que o evento em curso desenha por cima da mesa: o traco do ataque, os
// pontos que saem de um placar e entram no outro.
static void desenha_evento_dentro(const evento_t *e, float p)
{
    if (e->tipo == EV_AVISO) return;             // so o texto (e o amuleto acende na faixa)
    if (e->tipo == EV_VAMPIRO) {                 // gotas saem dos dados do oponente e vao ate o Vampiro
        int bx = SLOT_X(e->de_k), by = zona(e->de_j);
        for (int k = 0; k < N_FILA; k++) {
            if (!(e->mascara >> k & 1)) continue;
            float q = (p - 0.15f - k * 0.08f) / 0.5f;
            if (q < 0 || q > 1) continue;
            float s = q * q * (3 - 2 * q);
            int ax = SLOT_X(k), ay = zona(e->alvo_j);
            for (int t = 0; t < 4; t++) {
                float s2 = s - t * 0.05f;
                if (s2 < 0) continue;
                int gx = ax + (int)((bx - ax) * s2), gy = ay + (int)((by - ay) * s2);
                gfx_disco(gx, gy, t < 2 ? 3 : 2, gfx_mistura(C_VINHO_CLR, C_FELTRO, t * 22));
            }
        }
        return;
    }
    if (e->tipo == EV_CHEFE) {                   // pontos direto no placar: o +N sobe nele
        char t[8];
        snprintf(t, sizeof t, "+%d", e->valor);
        txt_sombra_c(PLACAR_X, zona(e->de_j) - 10 - (int)(p * 30), t, e->de_j == 0 ? C_OURO : C_VINHO_CLR, 1);
        return;
    }
    int ax = SLOT_X(e->de_k), ay = zona(e->de_j);
    if (e->tipo == EV_ADESIVO) { desenha_adesivo_agindo(e, p, ax, ay); return; }
    if (e->tipo == EV_RESSUSCITA) {
        // O Agnus: a gloria acende em cima dele (a aureola abrindo, os raios
        // crescendo) e, de la, uma luz desce em arco ate cada anulado, um
        // depois do outro; quando chega, o dado se levanta (desenha_fila) e a
        // luz se abre num anel e apaga. No fim, a gloria apaga.
        float t = t_fase, dur = duracao_evento(ev_i);
        float g = fminf(fminf(1, t / 0.30f), fmaxf(0, (dur - t) / 0.40f));
        int gx = ax, gy = ay - R_DADO - 13;
        if (g > 0) {
            float rx = 3 + 5 * g, ry = 1 + 1.2f * g;
            for (int pass = 0; pass < 2; pass++)
                for (int i = 0; i < 44; i++) {
                    float an = i * 0.1428f;
                    int px = gx + (int)lroundf(cosf(an) * rx), py = gy + (int)lroundf(sinf(an) * ry);
                    if (!pass) gfx_pixel(px, py + 1, C_BARRA);
                    else gfx_pixel(px, py, an < 3.1416f ? C_BRANCO : C_AMARELO);
                }
            for (int k = 0; k < 7; k++) {           // os raios, em leque, crescendo e piscando
                float an = -3.1416f * (0.15f + 0.7f * k / 6.0f), cmp = (4 + 4 * g) * (k % 2 ? 0.7f : 1);
                bool aceso = ((int)(t * 7) + k) % 3 != 0;
                int x0 = gx + (int)lroundf(cosf(an) * (rx + 1)), y0 = gy + (int)lroundf(sinf(an) * (ry + 1));
                int x1 = gx + (int)lroundf(cosf(an) * (rx + 1 + cmp)), y1 = gy + (int)lroundf(sinf(an) * (ry + 1 + cmp * 0.8f));
                gfx_linha(x0, y0, x1, y1, aceso ? C_AMARELO : C_OURO);
                if (aceso) gfx_pixel(x1, y1, C_BRANCO);
            }
        }
        for (int k = 0; k < N_FILA; k++) {
            float t0 = agnus_sai(e, e->de_j, k);
            if (t0 < 0 || t < t0) continue;
            float q = (t - t0) / AGNUS_LEVANTA;     // a luz indo, 0..1; depois, apagando
            int bx = SLOT_X(k), by = ay - R_DADO + 3;
            float mx = (gx + bx) * 0.5f, my = fminf(gy, by) - 16;
            float apaga = q > 1 ? fmaxf(0, 1 - (q - 1) * AGNUS_LEVANTA / 0.5f) : 1;
            float ate = fminf(q, 1);
            for (int i = 0; i <= 26; i++) {         // o arco de luz, da gloria ate onde ela ja chegou
                float s2 = ate * i / 26.0f, a1 = 1 - s2;
                int px = (int)lroundf(a1 * a1 * gx + 2 * a1 * s2 * mx + s2 * s2 * bx);
                int py = (int)lroundf(a1 * a1 * (gy + 2) + 2 * a1 * s2 * my + s2 * s2 * by);
                float cauda = q < 1 ? 0.35f + 0.65f * (float)i / 26 : 0.55f;   // mais forte na frente
                luz_ponto(px, py, cauda * apaga);
            }
            if (q >= 1 && apaga > 0) {              // chegou: o anel de luz se abre no dado
                float aq = 1 - apaga;
                int rr = (int)(R_DADO * (0.6f + 0.9f * aq));
                for (int i = 0; i < 40; i++) {
                    float an = i * 0.157f;
                    int px = bx + (int)lroundf(cosf(an) * rr), py = ay + (int)lroundf(sinf(an) * rr * 0.9f);
                    if (bayer(px, py) < apaga) gfx_pixel(px, py, i % 2 ? C_AMARELO : C_BRANCO);
                }
            }
            if (q >= 1 && q * AGNUS_LEVANTA < 1.0f) faiscas(bx, ay, t - t0, C_AMARELO);   // e as faiscas subindo
        }
        return;
    }
    // Ataques: um projetil em arco do dado que age ate o alvo (o dado, ou o
    // placar do rival), com rastro, e um anel de impacto quando chega.
    // (A Autofagia comendo, EV_COME: a mesma cobra, sem derrubar o dado.)
    if (e->tipo == EV_ANULA || e->tipo == EV_TIRA || e->tipo == EV_COME) {
        bool praga = TIPO[F[e->de_j].tipo[e->de_k]].efeito == EF_MALDICAO;
        uint16_t c = praga ? C_VIOLETA : C_VINHO_CLR;
        int bx = e->tipo != EV_TIRA ? SLOT_X(e->alvo_k) : PLACAR_X, by = zona(e->alvo_j);
        bool bate = e->tipo == EV_ANULA && (e->bloqueado >> e->alvo_k & 1);   // na bolha da capa
        if (TIPO[F[e->de_j].tipo[e->de_k]].efeito == EF_LASER) {
            // Laser: um raio verde reto sai do emissor e chega ao alvo,
            // tremulando, e fica aceso um instante antes do impacto (com a
            // capa, o raio para na bolha).
            float q = p / 0.3f;
            if (q > 1) q = 1;
            int lx = bx, ly = by;
            if (bate) ate_a_bolha(ax, ay - R_DADO, &lx, &ly);
            int ex = ax + (int)((lx - ax) * q), ey = ay - R_DADO + (int)((ly - (ay - R_DADO)) * q);
            if (p < 0.6f) {
                int tr = ((int)(t_fase * 40) % 2) ? 5 : 4;
                gfx_linha_grossa(ax, ay - R_DADO, ex, ey, tr + 2, gfx_mistura(C_LASER, C_FELTRO, 55));
                gfx_linha_grossa(ax, ay - R_DADO, ex, ey, tr, C_LASER);
                gfx_linha_grossa(ax, ay - R_DADO, ex, ey, 1, C_BRANCO);
                gfx_disco(ex, ey, tr, C_BRANCO);
            }
            float tt = (p - 0.3f) / 0.5f;           // anel do impacto no alvo
            if (tt > 0 && tt < 1 && !bate) {
                int rr = (int)(R_DADO * (0.6f + tt * 1.2f));
                for (int a = 0; a < 32; a++) {
                    float an = a * 0.19635f;
                    gfx_rect(bx + (int)(cosf(an) * rr) - 1, by + (int)(sinf(an) * rr) - 1, 3, 3,
                             gfx_mistura(C_LASER, C_FELTRO, (int)(tt * 80)));
                }
            }
        } else if (TIPO[F[e->de_j].tipo[e->de_k]].efeito == EF_AGNUS) {
            // Agnus com 8: a gloria acende em cima dele e desce dela um raio de
            // luz reto ate o alvo (com a capa, para na bolha); quando chega, a
            // luz se abre num anel, as faiscas sobem e a gloria apaga.
            int gx = ax, gy = ay - R_DADO - 13;
            float g = fminf(1, p / 0.12f) * fminf(1, fmaxf(0, (0.92f - p) / 0.22f));
            if (g > 0) {
                float rx = 3 + 5 * g, ry = 1 + 1.2f * g;
                for (int pass = 0; pass < 2; pass++)
                    for (int i = 0; i < 44; i++) {
                        float an = i * 0.1428f;
                        int px = gx + (int)lroundf(cosf(an) * rx), py = gy + (int)lroundf(sinf(an) * ry);
                        if (!pass) gfx_pixel(px, py + 1, C_BARRA);
                        else gfx_pixel(px, py, an < 3.1416f ? C_BRANCO : C_AMARELO);
                    }
            }
            int lx = bx, ly = by;
            if (bate) ate_a_bolha(gx, gy, &lx, &ly);
            float q = (p - 0.12f) / 0.16f;           // o raio descendo: 0..1, depois aceso e apagando
            if (q > 0) {
                float ate = fminf(q, 1), forca = q < 1 ? 1 : fmaxf(0, 1 - (p - 0.28f) / 0.3f);
                float dx = (float)(lx - gx), dy = (float)(ly - gy), l = sqrtf(dx * dx + dy * dy);
                int n = (int)(l * ate / 2) + 1;
                float nx = l > 0 ? -dy / l : 0, ny = l > 0 ? dx / l : 0;   // o lado do raio, para a largura
                int larg = q < 1 ? 1 : 2;
                for (int i = 0; i <= n && forca > 0; i++) {
                    float s2 = ate * i / n;
                    int px = gx + (int)lroundf(dx * s2), py = gy + (int)lroundf(dy * s2);
                    float frente = q < 1 ? 0.45f + 0.55f * (float)i / n : 0.8f;
                    for (int w = -larg; w <= larg; w++)
                        luz_ponto(px + (int)lroundf(nx * w * 2), py + (int)lroundf(ny * w * 2),
                                  frente * forca * (w ? 0.55f : 1));
                }
            }
            float tt = (p - 0.28f) / 0.42f;          // chegou: o anel de luz abre no alvo
            if (tt > 0 && tt < 1 && !bate) {
                int rr = (int)(R_DADO * (0.6f + 0.9f * tt));
                for (int i = 0; i < 40; i++) {
                    float an = i * 0.157f;
                    int px = bx + (int)lroundf(cosf(an) * rr), py = by + (int)lroundf(sinf(an) * rr * 0.9f);
                    if (bayer(px, py) < 1 - tt) gfx_pixel(px, py, i % 2 ? C_AMARELO : C_BRANCO);
                }
                faiscas(bx, by, p - 0.28f, C_AMARELO);
            }
        } else if (TIPO[F[e->de_j].tipo[e->de_k]].efeito == EF_AUTOFAGIA) {
            // Autofagia: a cobra sai do dado, desliza rente a fila ate o mais
            // fraco e se fecha em volta dele, mordendo o rabo.
            float q = p / 0.4f;
            int lado = by < GFX_H / 2 ? 1 : -1;           // pelo lado de fora da mesa
            int yb = by + lado * (R_DADO + 7);
            if (q < 1) {
                for (int i = 9; i >= 0; i--) {
                    float t = q - i * 0.035f;
                    if (t < 0) continue;
                    int x = ax + (int)((bx - ax) * t), y = yb + (int)(sinf(t * 14 - i * 0.6f) * 3);
                    gfx_disco(x, y, i == 0 ? 4 : 3 - i / 4, i == 0 ? C_VERDE : gfx_mistura(C_VERDE, C_FELTRO, i * 6));
                    if (i == 0) gfx_pixel(x + (bx > ax ? 1 : -1), y - 1, C_BARRA);
                }
            } else if (p < 0.9f) {
                float a = fminf(1, (q - 1) / 0.6f) * 6.2832f;   // o anel se fecha em volta do alvo (ou da bolha)
                int rr = bate ? (int)capa_raio(R_DADO) + 3 : R_DADO + 6;
                for (float s2 = 0; s2 < a; s2 += 0.12f) {
                    float an = 1.5708f * lado + s2;
                    int w = 1 + (int)(s2 / 2.5f);
                    gfx_disco(bx + (int)(cosf(an) * rr), by + (int)(sinf(an) * rr), w, C_VERDE);
                }
                float an = 1.5708f * lado + a;            // a cabeca, na ponta
                int hx = bx + (int)(cosf(an) * rr), hy = by + (int)(sinf(an) * rr);
                gfx_disco(hx, hy, 4, C_VERDE);
                gfx_pixel(hx, hy - 1, C_BARRA);
            }
        } else if (TIPO[F[e->de_j].tipo[e->de_k]].efeito == EF_BONECO) {
            // Boneco de Neve: um sopro de flocos sai dele em arco ate o 4o do
            // oponente, que congela - o gelo se espalha e prende o dado.
            for (int i = 0; i < 9; i++) {
                float q = (p - i * 0.03f) / 0.42f;
                if (q < 0 || q > 1) continue;
                float sq = q * q * (3 - 2 * q);
                int x = ax + (int)((bx - ax) * sq + sinf(q * 9 + i * 1.7f) * 7);
                int y = ay - R_DADO + (int)((by - (ay - R_DADO)) * sq - sinf(sq * 3.1416f) * 40 + cosf(q * 7 + i) * 4);
                floco(x, y, i % 2 ? C_BRANCO : C_VENTO);
            }
            if (p > 0.35f && !bate) gelo_sobre(bx, by, (p - 0.35f) / 0.4f);
        } else if (TIPO[F[e->de_j].tipo[e->de_k]].efeito == EF_TSUNAMI) {
            // Tsunami: a crista sai dele, atravessa a mesa e quebra em cima do
            // dado do oponente, que some na espuma.
            float q = p / 0.5f;
            int dir = by > ay ? 1 : -1;
            if (q < 1) {                                     // tres cristas rolando, a da frente maior
                float sq = q * q * (3 - 2 * q);
                for (int c2 = 2; c2 >= 0; c2--) {
                    float s2 = sq - c2 * 0.13f;
                    if (s2 < 0) continue;
                    int x = ax + (int)((bx - ax) * s2), y = ay + (int)((by - ay) * s2);
                    crista(x, y, dir, 4 + (int)(q * 4) - c2);
                }
            } else if (p < 0.95f) {
                float t = (p - 0.5f) / 0.45f;                // a espuma espirrando em volta do alvo
                for (int i = 0; i < 12; i++) {
                    float an = i * 0.5236f + 0.2f, rr = R_DADO * (0.5f + t * 1.4f);
                    int x = bx + (int)(cosf(an) * rr), y = by + (int)(sinf(an) * rr * 0.8f) + (int)(t * t * 10);
                    gfx_rect(x - 1, y - 1, 3, 3, gfx_mistura(i % 3 ? C_BRANCO : RGB(96, 182, 198), C_FELTRO, (int)(t * 75)));
                }
                if (t < 0.4f) crista(bx, by, dir, 10);
            }
        } else if (TIPO[F[e->de_j].tipo[e->de_k]].efeito == EF_OURICO) {
            // Ourico: um leque de espinhos voa dele ate o placar do rival.
            for (int i = 0; i < 5; i++) {
                float q = p / 0.5f - i * 0.06f;
                if (q < 0 || q > 1) continue;
                float x = ax + (bx - ax) * q + (i - 2) * 6 * sinf(q * 3.1416f);
                float y = ay + (by - ay) * q - sinf(q * 3.1416f) * (30 + i * 4);
                float an = atan2f((float)(by - ay), (float)(bx - ax));
                float vx[3] = { x + cosf(an) * 6, x + cosf(an + 2.6f) * 3, x + cosf(an - 2.6f) * 3 };
                float vy[3] = { y + sinf(an) * 6, y + sinf(an + 2.6f) * 3, y + sinf(an - 2.6f) * 3 };
                poligono(vx, vy, 3, i % 2 ? C_TERRA : C_MADEIRA_CLR);
            }
        } else {
            if (bate) ate_a_bolha(ax, ay, &bx, &by);
            projetil(ax, ay, bx, by, p / 0.42f, c);
        }
    }
    // A Onda junta 9: a agua sobe e cobre o dado; quando baixa, ele e um
    // Tsunami.
    if (e->tipo == EV_ONDA) {
        float h = p < 0.48f ? p / 0.48f : p < 0.85f ? 1 - (p - 0.48f) / 0.37f : 0;
        h = h * h * (3 - 2 * h);
        int base = ay + R_DADO + 6, topo = base - (int)(h * (2 * R_DADO + 22));
        if (h > 0) {
            for (int xx = ax - R_DADO - 10; xx <= ax + R_DADO + 10; xx++) {
                int ty = topo + (int)(sinf(xx * 0.35f + t_fase * 14) * 2);
                for (int yy = ty; yy < base; yy++)
                    gfx_pixel(xx, yy, ((yy - ty) / 4) % 3 == 1 ? RGB(96, 182, 198) : C_AZUL);
                gfx_pixel(xx, ty, C_BRANCO);
                if ((xx + (int)(t_fase * 40)) % 5 == 0) gfx_rect(xx, ty - 2, 2, 2, C_BRANCO);
            }
        }
        if (p > 0.5f && p < 0.97f) {
            int ty = zona(e->de_j) < CENTRO ? ay + R_DADO + 12 : ay - R_DADO - 34;
            int w = gfx_largura("TSUNAMI!", 1) + 12;
            gfx_rect(ax - w / 2, ty - 2, w, TXT_H + 4, C_BARRA);
            txt_c(ax, ty, "TSUNAMI!", RGB(96, 182, 198), true);
            for (int i = 0; i < 8; i++) {                    // gotas que sobram da onda
                float q = fmodf((p - 0.5f) * 2.2f + i * 0.125f, 1.0f);
                int gx = ax - R_DADO + (i * 11) % (2 * R_DADO), gy = ay - R_DADO - 6 + (int)(q * q * 30);
                gfx_rect(gx, gy, 2, 3, gfx_mistura(RGB(96, 182, 198), C_FELTRO, (int)(q * 70)));
            }
        }
    }
    // Treno: do treno saem os presentes, um para cada dado valendo antes dele,
    // do primeiro (+1) ao ultimo; cada um cai em arco em cima do dado, que acende.
    if (treno_agora(e)) {
        static const uint16_t COR[3] = { C_VERMELHO, C_VERDE, C_AZUL };
        int n = 0;
        for (int k = 0; k < N_FILA; k++) {
            if (!(e->mascara >> k & 1)) continue;
            float q = (p - treno_sai(n)) / TRENO_VOO;
            int bx = SLOT_X(k), by = ay - R_DADO - 8;
            if (q >= 0 && q < 2.2f) {
                float sq = q > 1 ? 1 : q * q * (3 - 2 * q);
                int x = ax + (int)((bx - ax) * sq), y = ay - R_DADO + (int)((by - (ay - R_DADO)) * sq) - (int)(sinf(sq * 3.1416f) * 30);
                if (q > 1) y -= (int)(sinf((q - 1) * 6) * 2);     // assenta com um pulinho
                presente(x, y, COR[n % 3]);
                if (q < 1)                                        // o rastro de neve
                    for (int r = 1; r <= 3; r++) {
                        float s2 = sq - r * 0.06f;
                        if (s2 < 0) continue;
                        int rx = ax + (int)((bx - ax) * s2), ry = ay - R_DADO + (int)((by - (ay - R_DADO)) * s2) - (int)(sinf(s2 * 3.1416f) * 30);
                        gfx_rect(rx, ry, 2, 2, gfx_mistura(C_BRANCO, C_FELTRO, r * 25));
                    }
            }
            n++;
        }
    }
    // Rena: o nariz acende e uma luz vermelha corre ate cada vizinho valendo
    // (o nariz guia o caminho); o vizinho acende quando ela chega.
    if (e->tipo == EV_BONUS && e->de_k < N_FILA && F[e->de_j].tipo[e->de_k] == D_RENA) {
        int nx = ax, ny = ay + (int)(R_DADO * 0.34f);
        float pulso = 0.5f + 0.5f * sinf(t_fase * 16);
        if (p < 0.9f) {
            int hr = 4 + (int)(pulso * 3);
            for (int a = 0; a < 16; a++)
                gfx_pixel(nx + (int)(cosf(a * 0.3927f) * hr), ny + (int)(sinf(a * 0.3927f) * hr), gfx_mistura(C_VERMELHO, C_ROSA, (int)(pulso * 60)));
        }
        for (int k = 0; k < N_FILA; k++) {
            if (!(e->mascara >> k & 1)) continue;
            float q = (p - 0.18f) / 0.42f;
            if (q < 0 || q >= 1.35f) continue;
            float s = q > 1 ? 1 : q * q * (3 - 2 * q);
            int bx = SLOT_X(k), by = ay - R_DADO - 2;
            for (int r = 3; r >= 0; r--) {                  // a luz e o rastro
                float s2 = s - r * 0.07f;
                if (s2 < 0 || (q > 1 && r)) continue;
                int lx = nx + (int)((bx - nx) * s2), ly = ny + (int)((by - ny) * s2) - (int)(sinf(s2 * 3.1416f) * 22);
                gfx_disco(lx, ly, r ? 2 : 3, gfx_mistura(C_VERMELHO, C_FELTRO, r * 22));
                if (!r) gfx_pixel(lx - 1, ly - 1, C_ROSA);
            }
        }
    }
    // Tres Patinhos: na vez que conta, os tres saltam do dado, um atras do
    // outro, e ficam em fila em cima dele.
    if (e->tipo == EV_MULT)
        for (int k = 0; k < N_FILA; k++) {
            if (!(e->mascara >> k & 1) || F[e->de_j].tipo[k] != D_PATINHOS || !patinhos_ativo(F[e->de_j].fixo[k])) continue;
            int bx = SLOT_X(k), by = e->de_j == baixo ? zona(e->de_j) - R_DADO - 16 : zona(e->de_j) + R_DADO + 20;
            for (int i = 0; i < 3; i++) {
                float q = (p - 0.10f - i * 0.12f) / 0.22f;
                if (q < 0) continue;
                int hop = q < 1 ? (int)(sinf(q * 3.1416f) * 12) : (int)(fabsf(sinf((p + i * 0.3f) * 14)) * 2);
                patinho(bx - 16 + i * 15, by - hop);
            }
        }
    // Sabotador: uma serra gira da mao dele ate o maior do rival e o corta
    // na diagonal; dali em diante ele vale metade.
    if (e->tipo == EV_CORTA) {
        int bx = SLOT_X(e->alvo_k), by = zona(e->alvo_j);
        int sx = e->de_k < N_FILA ? ax : 60, sy = e->de_k < N_FILA ? ay : zona(e->de_j);   // o Ranzinza: da mao dele
        float q = p / 0.4f;
        if (q < 1) {
            float s = q * q * (3 - 2 * q);
            int x = sx + (int)((bx - sx) * s), y = sy + (int)((by - sy) * s) - (int)(sinf(s * 3.1416f) * 30);
            gfx_disco(x, y, 6, C_PRATA);
            for (int i = 0; i < 8; i++) {                // os dentes, girando
                float an = t_fase * 18 + i * 0.785f;
                gfx_rect(x + (int)(cosf(an) * 7) - 1, y + (int)(sinf(an) * 7) - 1, 2, 2, C_FERRO);
            }
            gfx_disco(x, y, 2, C_FERRO);
        } else if (p < 0.85f) {
            float c2 = (p - 0.4f) / 0.25f;               // o corte desce na diagonal
            if (c2 > 1) c2 = 1;
            int x0 = bx - R_DADO, y0 = by - R_DADO;
            gfx_linha_grossa(x0, y0, x0 + (int)(2 * R_DADO * c2), y0 + (int)(2 * R_DADO * c2), 2, C_VINHO_CLR);
            for (int i = 0; i < 6; i++)                 // lascas
                gfx_rect(x0 + (int)(2 * R_DADO * c2) + (i % 3) * 3 - 3, y0 + (int)(2 * R_DADO * c2) - (i / 3) * 4,
                         2, 2, i % 2 ? C_PRATA : C_MARFIM_S);
        }
    }
    // Medusa: o olhar dela sai como uma onda cinza e passa pela fila; cada
    // dado que ela alcanca vira pedra (racha e acinzenta a borda).
    if (e->tipo == EV_MEDUSA) {
        float q = p / 0.55f;
        if (q < 1) {
            int rr = (int)(q * 150);
            for (int a = 0; a < 40; a++) {
                float an = a * 0.15708f;
                gfx_rect(ax + (int)(cosf(an) * rr) - 1, ay + (int)(sinf(an) * rr * 0.4f) - 1, 3, 2,
                         gfx_mistura(C_CINZA, C_FELTRO, (int)(q * 70)));
            }
        }
    }
    // Agiota: as fichas do rival saem da faixa dele e pousam na sua.
    // Garimpeiro: de cada outro dado que vale sai uma pepita que volta, em arco,
    // para a bolsa de quem joga; a bolsa acende quando elas chegam.
    if (e->tipo == EV_GARIMPO) {
        int j = e->de_j, bx = GFX_W - 110, by = (j != baixo ? 0 : GFX_H - FAIXA_H) + FAIXA_H / 2;
        int n = 0;
        for (int k = 0; k < F[j].lancados && k < N_FILA; k++) {
            if (!(e->mascara >> k & 1)) continue;
            float q0 = (p - 0.08f - n++ * 0.09f) / 0.45f;
            for (int r = 3; r >= 0; r--) {                   // a pepita e um rastro que se apaga
                float q = q0 - r * 0.05f;
                if (q < 0 || q >= 1) continue;
                float s = q * q * (3 - 2 * q);
                int sx = SLOT_X(k), sy = zona(j), m = r ? 3 - r / 2 : 5;
                int x = sx + (int)((bx - sx) * s), y = sy + (int)((by - sy) * s) - (int)(sinf(s * 3.1416f) * 36);
                float vx[4] = { (float)(x - m), (float)x, (float)(x + m), (float)x };
                float vy[4] = { (float)y, (float)(y - m * 3 / 4), (float)y, (float)(y + m * 3 / 4) };
                poligono(vx, vy, 4, r ? gfx_mistura(C_OURO, C_FELTRO, 25 * r) : C_OURO);
                if (!r) gfx_rect(x - 1, y - 1, 2, 1, C_AMARELO);
            }
        }
        if (p > 0.5f) {                                      // a bolsa recebe
            float q = (p - 0.5f) / 0.5f;
            int rr = 10 + (int)(q * 10);
            for (int a = 0; a < 28; a++) {
                float an = a * 0.2244f;
                gfx_rect(bx + (int)(cosf(an) * rr), by + (int)(sinf(an) * rr), 1, 1, gfx_mistura(C_OURO, C_BARRA, (int)(q * 85)));
            }
        }
    }
    if (e->tipo == EV_AGIOTA) {
        int r = e->alvo_j, d = e->de_j;
        for (int i = 0; i < 2; i++) {
            float q = p / 0.55f - i * 0.14f;
            if (q < 0 || q > 1) continue;
            float s = q * q * (3 - 2 * q);
            int x = ficha_px[r] + (int)((ficha_px[d] - ficha_px[r]) * s) + 30;
            int y = ficha_py[r] + (int)((ficha_py[d] - ficha_py[r]) * s) - (int)(sinf(s * 3.1416f) * 40);
            ficha(x, y, C_OURO);
        }
        char menos[8], mais[8];                              // o tanto que ele leva (AGIOTA_FICHAS)
        snprintf(menos, sizeof menos, "-%d", AGIOTA_FICHAS);
        snprintf(mais, sizeof mais, "+%d", AGIOTA_FICHAS);
        if (p > 0.15f && p < 0.9f) txt_sombra_c(ficha_px[r] + 46, ficha_py[r] - 4, menos, C_VINHO_CLR, 1);
        if (p > 0.6f) txt_sombra_c(ficha_px[d] + 46, ficha_py[d] - 4 - (int)((p - 0.6f) * 16), mais, C_OURO, 1);
    }
    // Cavalo de Troia: atingido, se abre onde estiver (no lugar dele ou, se foi
    // roubado, entre os roubados do outro) e de dentro sai um soldado para
    // cada dado de quem o atingiu; os dados piscam e caem.
    if (e->tipo == EV_CAVALO) {
        int ox = ax, oy = ay, eu = -1;
        if (vis_est[e->de_j][e->de_k] == V_ROUBADO)
            for (int i = vis_nroubo[e->alvo_j] - 1; i >= 0 && eu < 0; i--)
                if (vis_roubo[e->alvo_j][i].tipo == D_CAVALO) { eu = i; ox = ROUBO_X(i); oy = zona(e->alvo_j); }
        // As tabuas se soltam: lascas de madeira saltando do cavalo.
        float q = (p - 0.1f) / 0.35f;
        if (q > 0 && q < 1)
            for (int i = 0; i < 10; i++) {
                float an = i * 0.6283f + 0.3f;
                int r0 = 14 + (int)(q * 26), r1 = r0 + 7;
                gfx_linha_grossa(ox + (int)(cosf(an) * r0), oy + (int)(sinf(an) * r0),
                                 ox + (int)(cosf(an) * r1), oy + (int)(sinf(an) * r1), 3,
                                 gfx_mistura(i % 2 ? C_TERRA : C_MADEIRA_CLR, C_FELTRO, (int)(q * 70)));
            }
        // E de dentro sai um soldado para cada dado de quem o atingiu.
        int n = 0, by = zona(e->alvo_j);
        for (int k = 0; k < N_FILA; k++)
            if (e->mascara >> k & 1) projetil(ox, oy, SLOT_X(k), by, (p - 0.22f - 0.07f * n++) / 0.4f, C_TERRA);
        for (int i = 0; i < vis_nroubo[e->alvo_j]; i++)         // e nos que ele tinha roubado
            if (i != eu) projetil(ox, oy, ROUBO_X(i), by, (p - 0.22f - 0.07f * n++) / 0.4f, C_TERRA);
    }
    // Terremoto: a falha corre por baixo do letreiro (desenha_falha); aqui,
    // o dado arranca do chao com estilhacos em volta.
    if (e->tipo == EV_TREMOR && e->ad == AD_CASCA) { casca_no_evento(e, p); return; }
    if (e->tipo == EV_TREMOR && e->alvo_k < N_FILA) {
        int bx = SLOT_X(e->alvo_k), by = zona(e->alvo_j);
        float sq = (p - TREMOR_SALTA) / 0.16f;                // o dado arranca do chao: estilhacos em volta
        if (sq > 0 && sq < 1)
            for (int k2 = 0; k2 < 10; k2++) {
                float an = k2 * 0.628f + 0.3f, rr = R_DADO * 0.6f + sq * 26;
                int rx = bx + (int)(cosf(an) * rr), ry = by + (int)(sinf(an) * rr * 0.6f) - (int)(sinf(sq * 3.1416f) * 10);
                gfx_rect(rx - 1, ry - 1, 3, 3, C_BARRA);
                gfx_rect(rx, ry, 2, 2, k2 % 3 ? C_TERRA : C_FOGO);
            }
    }
    // Ficha Coringa: os naipes saem do dado do oponente que ela copia e
    // chegam nela em arco; ela brilha, sobe girando e cai virada (desenha_fila).
    if (e->tipo == EV_CORINGA && e->alvo_k < N_FILA) {
        static const char *const NAIPE[4][5] = {
            { "..#..", ".###.", "#####", "..#..", ".###." },  // espadas
            { ".#.#.", "#####", "#####", ".###.", "..#.." },  // copas
            { "..#..", ".###.", "#####", ".###.", "..#.." },  // ouros
            { "..#..", ".###.", "#.#.#", "#####", "..#.." } };  // paus
        int bx = SLOT_X(e->alvo_k), by = zona(e->alvo_j);
        if (p < 0.34f) aro(bx, by, ((int)(t_fase * 12) % 2) ? C_OURO : C_REAL);   // o que ela vai copiar acende
        for (int i = 0; i < 4; i++) {
            float q = (p - i * 0.05f) / 0.24f;
            if (q < 0 || q > 1) continue;
            float s2 = q * q * (3 - 2 * q), arco = -46.0f - i * 9;
            int x = bx + (int)((ax - bx) * s2 + sinf(s2 * 6.28f + i) * 6 * (1 - s2));
            int y = by + (int)((ay - by) * s2 + arco * 4 * s2 * (1 - s2));
            sprite_em(x, y, NAIPE[i], 5, i % 2 ? C_VERMELHO : C_MARFIM, C_BRANCO, C_EBANO, false, q > 0.85f ? (q - 0.85f) / 0.15f : 0);
        }
        float c = (p - 0.26f) / 0.14f;                       // chegaram: um anel de brilho na ficha
        if (c > 0 && c < 1)
            for (int a2 = 0; a2 < 24; a2++) {
                float an = a2 * 0.2618f, rr = R_DADO + 2 + c * 14;
                if (bayer(a2 * 3, (int)(c * 9)) < c) continue;
                gfx_rect(ax + (int)(cosf(an) * rr), ay + (int)(sinf(an) * rr), 2, 2, a2 % 2 ? C_OURO : C_AMARELO);
            }
    }
    // Espelho: um reflexo sai do maior dado do rival e chega nele.
    if (e->tipo == EV_ESPELHO && e->alvo_k < N_FILA)
        projetil(SLOT_X(e->alvo_k), zona(e->alvo_j), ax, ay, p / 0.5f, C_ACO);
    // Ficha de Fogo: linha de fogo tremulando ate o alvo, brasas subindo dele.
    if (e->tipo == EV_FOGO) {
        float q = p / 0.35f;
        if (q > 1) q = 1;
        int bx = SLOT_X(e->alvo_k), by = zona(e->alvo_j), lx = bx, ly = by;
        bool bate = e->bloqueado >> e->alvo_k & 1;
        if (bate) ate_a_bolha(ax, ay, &lx, &ly);             // com a capa: o fogo para na bolha
        int ex = ax + (int)((lx - ax) * q), ey = ay + (int)((ly - ay) * q);
        uint16_t c = ((int)(t_fase * 16) % 2) ? C_FOGO : C_AMARELO;
        gfx_linha_grossa(ax, ay, ex, ey + ((int)(t_fase * 20) % 3) - 1, 5, c);
        if (p > 0.35f && !bate)
            for (int i = 0; i < 10; i++) {
                int px = bx - 18 + (i * 7) % 36;
                int py = by - 24 - ((int)(t_fase * 70) + i * 9) % 40;
                gfx_rect(px, py, 4, 4, i % 2 ? C_AMARELO : C_FOGO);
            }
    }
    // Jackpot: letreiro piscando sobre a maquininha e moedas caindo no placar.
    if (e->tipo == EV_JACKPOT) {
        for (int i = 0; i < 14; i++) {
            float q = fmodf(p * 1.6f + i * 0.137f, 1.0f);
            int mx = ax - 60 + (i * 53) % 120 + (int)(sinf(t_fase * 6 + i) * 4);
            int my = ay - 70 + (int)(q * 90);
            gfx_disco(mx, my, 4, i % 3 ? C_OURO : C_AMARELO);
            gfx_rect(mx - 1, my - 2, 2, 2, C_BRANCO);
        }
        // A placa fica a esquerda da fila, longe do texto do meio da mesa.
        int lx = 96, ly = ay - 24;
        uint16_t c = ((int)(t_fase * 8) % 2) ? C_AMARELO : C_VERMELHO;
        int w = gfx_largura("JACKPOT!", 2) + 16;
        gfx_rect(lx - w / 2, ly - 4, w, 48, C_BARRA);
        gfx_moldura(lx - w / 2, ly - 4, w, 48, 2, c);
        for (int i = 0; i < 8; i++)                        // lampadas da moldura
            gfx_disco(lx - w / 2 + 6 + i * (w - 12) / 7, ly - 4, 2,
                      ((i + (int)(t_fase * 10)) % 2) ? C_AMARELO : C_VERMELHO);
        txt_c2(lx, ly, "JACKPOT!", c);
        if (p > 0.5f) {
            int ty = zona(e->de_j) - 10 - (int)((p - 0.5f) * 30);
            txt_sombra_c(PLACAR_X - 64, ty, "+10", C_OURO, 1);
        }
    }
    // Semente: o broto cresce da moeda, e o +10 sobe em verde.
    if (e->tipo == EV_SEMENTE) {
        float q = p / 0.6f;
        if (q > 1) q = 1;
        int alto = (int)(q * 34);
        int sx = ax, sy = ay - R_DADO;
        gfx_rect(sx - 1, sy - alto, 4, alto, C_VERDE);
        if (q > 0.5f) {
            gfx_rect(sx - 12, sy - alto + 8, 11, 6, C_VERDE);
            gfx_rect(sx + 3, sy - alto + 3, 11, 6, C_VERDE);
        }
        if (p > 0.5f) {
            int ty = zona(e->de_j) - 10 - (int)((p - 0.5f) * 30);
            txt_sombra_c(PLACAR_X - 64, ty, "+10", C_VERDE, 1);
        }
    }
    // Bonus fixos do fim, cada um com o seu gesto, e o +N subindo no placar.
    if (e->tipo == EV_EXTRA) {
        int t = F[e->de_j].tipo[e->de_k];
        uint16_t c = cor_dado(t);
        if (t == D_MISERICORDIOSO) {
            // Uma luz sai de cada dado anulado e vem pousar nele.
            const fila_t *f = &F[e->de_j];
            for (int i = 0; i < f->lancados; i++) {
                if (vis_est[e->de_j][i] != V_ANULADO) continue;
                float q = p / 0.55f - i * 0.08f;
                if (q < 0 || q > 1) continue;
                int sx = SLOT_X(i), bx = ax;
                int lx = sx + (int)((bx - sx) * q), ly = ay - (int)(sinf(q * 3.1416f) * 34);
                gfx_disco(lx, ly, 4, C_HALO);
                gfx_disco(lx, ly, 2, C_BRANCO);
            }
        } else if (t == D_SOLITARIO) {
            // Um facho de luz de cima, so nele: o feltro sobe na rampa.
            float q = p < 0.3f ? p / 0.3f : (p > 0.8f ? (1 - p) / 0.2f : 1);
            int topo = ay - 70, base = ay + R_DADO;
            for (int yy = topo; yy < base; yy += 2) {
                int meia = 6 + (yy - topo) * 22 / (base - topo);
                ui_clareia(ax - meia, yy, 2 * meia, 2, 1.6f * q);
            }
        } else if (t == D_CAPITAO && e->mascara) {
            // Um galao dourado sai dele em arco e vai pousar em cada dado
            // seu que vale; o dele sobe primeiro.
            for (int k = 0; k < N_FILA; k++) {
                if (!(e->mascara >> k & 1)) continue;
                float q = (p - capitao_sai(e, k)) / CAPITAO_VOO;
                if (q < 0 || q >= 1) continue;
                float s = q * q * (3 - 2 * q);
                int bx = SLOT_X(k), by = ay - R_DADO - 7;
                int gx = ax + (int)((bx - ax) * s);
                int gy = ay - R_DADO + (int)((by - (ay - R_DADO)) * s) - (int)(sinf(s * 3.1416f) * 26);
                galao(gx, gy);
            }
        } else if (t == D_LEQUE) {
            // O Leque se abre em cima dele e abana; o vento corre ate cada dado
            // seu no adesivo, que acende quando ele chega (desenha_fila).
            float q = fminf(1, p / LEQUE_ABRE), fecha = p > 0.82f ? (1 - p) / 0.18f : 1;
            leque_aberto(ax, ay - R_DADO + 2, 24, q * q * (3 - 2 * q) * fecha, q >= 1 ? sinf(t_fase * 10) * 0.16f : 0);
            for (int k = 0; k < N_FILA; k++) {
                if (!(e->mascara >> k & 1)) continue;
                float w = (p - LEQUE_ABRE) / (0.06f + 0.05f * abs(k - e->de_k) + 0.02f);
                if (w < 0 || w > 1.3f) continue;
                int bx = SLOT_X(k);
                for (int i = 0; i < 3; i++) {                // tres riscos de vento ondulando
                    float wi = w - i * 0.12f;
                    if (wi < 0 || wi > 1) continue;
                    int sx = ax + (int)((bx - ax) * wi), sy = ay - 8 + i * 8;
                    for (int d = 0; d < 9; d++)
                        gfx_pixel(sx - d * (bx > ax ? 1 : -1), sy + (int)lroundf(sinf((sx - d) * 0.45f + i) * 1.5f),
                                  d < 3 ? C_BRANCO : d < 6 ? C_VENTO : C_MARFIM_S);
                }
            }
        } else if (t == D_BALAO) {
            balao_estouro(ax, ay, p);                        // o ar guardado saindo de uma vez: estoura
        } else if (t == D_CHECKPOINT) {
            // A bandeira quadriculada sobe do dado e tremula: daqui em diante, +3.
            float q = p / 0.3f;
            if (q > 1) q = 1;
            int topo = ay - R_DADO - 4 - (int)(q * 38);
            gfx_linha_grossa(ax, ay - R_DADO - 4, ax, topo, 2, C_PRATA);
            int w = (int)(q * 24);
            for (int cy2 = 0; cy2 < 3; cy2++)
                for (int cx2 = 0; cx2 * 4 < w; cx2++) {
                    int onda = (int)(sinf(t_fase * 10 + cx2 * 0.9f) * 2);
                    gfx_rect(ax + 1 + cx2 * 4, topo + cy2 * 4 + onda, 4, 4, (cx2 + cy2) & 1 ? C_BARRA : C_BRANCO);
                }
            gfx_disco(ax, topo, 2, C_PRATA);
        } else if (t == D_DOMINO && e->mascara) {
            // Domino: uma pedra sobe dele e tomba em cima do seguinte.
            float q = p / 0.45f;
            if (q < 1) {
                int bx = SLOT_X(e->de_k + 1);
                float s = q * q * (3 - 2 * q), an = s * 1.5708f;
                float x = ax + (bx - ax) * s, y = ay - R_DADO - 12 - sinf(s * 3.1416f) * 24;
                float hw = 5, hh = 9, cs = cosf(an), sn = sinf(an);
                float vx[4], vy[4];
                static const float CX[4] = { -1, 1, 1, -1 }, CY[4] = { -1, -1, 1, 1 };
                for (int i = 0; i < 4; i++) {
                    vx[i] = x + CX[i] * hw * cs - CY[i] * hh * sn;
                    vy[i] = y + CX[i] * hw * sn + CY[i] * hh * cs;
                }
                poligono(vx, vy, 4, C_BARRA);
                for (int i = 0; i < 4; i++) { vx[i] = x + (vx[i] - x) * 0.8f; vy[i] = y + (vy[i] - y) * 0.8f; }
                poligono(vx, vy, 4, C_MARFIM);
                gfx_linha_grossa((int)(x - 4 * cs), (int)(y - 4 * sn), (int)(x + 4 * cs), (int)(y + 4 * sn), 1, C_BARRA);
            }
        } else if (t == D_FICHA_VELHA) {
            // Ficha Velha: a rachadura acende e ela paga - seis moedas saem
            // dela, uma atras da outra, e voam em arco ate o placar.
            static const float CR[5][2] = { { 0.50f, -0.42f }, { 0.36f, -0.24f }, { 0.47f, -0.08f }, { 0.37f, 0.10f }, { 0.44f, 0.24f } };
            if (p < 0.55f) {
                uint16_t cr = ((int)(p * 14) % 2) ? C_AMARELO : C_OURO;
                for (int i = 0; i < 4; i++)
                    gfx_linha_grossa(ax + (int)(CR[i][0] * R_DADO), ay + (int)(CR[i][1] * R_DADO),
                                     ax + (int)(CR[i + 1][0] * R_DADO), ay + (int)(CR[i + 1][1] * R_DADO), 1, cr);
            }
            int px = PLACAR_X, py = zona(e->de_j);
            for (int i = 0; i < FICHA_VELHA_PTS; i++) {
                float q = (p - 0.22f - i * 0.06f) / 0.32f;
                if (q < 0 || q >= 1) continue;
                float sq = q * q * (3 - 2 * q);
                int mx = ax + (int)((px - ax) * sq), my = ay - (int)(sinf(sq * 3.1416f) * (30 + i * 3)) + (int)((py - ay) * sq);
                gfx_disco(mx, my, 4, C_LATAO_ESC);
                gfx_disco(mx, my - 1, 3, C_OURO);
                gfx_rect(mx - 1, my - 3, 2, 1, C_AMARELO);
            }
        } else if (t == D_MEIA && e->valor > 0) {
            // Meia na Lareira pagando: as moedas saltam da boca da meia, uma
            // atras da outra, e voam em arco ate o placar.
            int px = PLACAR_X, py = zona(e->de_j), n = e->valor < 10 ? (e->valor + 1) / 2 : 5;
            for (int i = 0; i < n; i++) {
                float q = (p - 0.08f - i * 0.07f) / 0.40f;
                if (q < 0 || q >= 1) continue;
                float sq = q * q * (3 - 2 * q);
                moedinha(ax + (int)((px - ax) * sq), ay - R_DADO / 2 + (int)((py - ay) * sq) - (int)(sinf(sq * 3.1416f) * (34 + i * 4)));
            }
        } else if (t == D_MEIA) {
            // Meia anulada: uma moeda cai do alto dentro dela e some, com um brilho.
            float q = p / 0.45f;
            if (q < 1) moedinha(ax - 2, ay - R_DADO - 34 + (int)(q * q * 30));
            else if (p < 0.85f) estrelinha(ax - 2, ay - R_DADO / 2, (int)(2 + (p - 0.45f) * 8), C_AMARELO);
        } else if (t == D_ESTRELA && e->mascara) {
            // Estrela de Belem: a estrela sobe do dado e brilha; dela desce um
            // facho de luz em cada dado valendo abaixo, do mais perto ao mais longe.
            int sx = ax, sy = ay - R_DADO - 14 - (int)(suave(0, 0.15f, p) * 6);
            float pulso = 0.5f + 0.5f * sinf(t_fase * 14);
            estrelinha(sx, sy, 5 + (int)(pulso * 2), C_AMARELO);
            estrelinha(sx, sy, 2, C_BRANCO);
            int n = 0;
            for (int k = N_FILA - 1; k >= 0; k--) {
                if (!(e->mascara >> k & 1)) continue;
                float q = (p - 0.15f - n++ * 0.12f) / 0.22f;
                if (q < 0 || p > 0.92f) continue;
                float s = q > 1 ? 1 : q * q * (3 - 2 * q);
                int bx = SLOT_X(k), by = ay - R_DADO + 2;
                int fx = sx + (int)((bx - sx) * s), fy = sy + (int)((by - sy) * s);
                gfx_linha_grossa(sx, sy, fx, fy, 1, gfx_mistura(C_AMARELO, C_FELTRO, q > 1 ? (int)((q - 1) * 30) : 0));
                if (q >= 1) estrelinha(bx, by - 3, 3 + (int)(pulso * 2), C_AMARELO);
            }
        } else if (t == D_JINGLE && e->mascara) {
            // Jingle Bells: os sinos batem um no outro no ar (desenha_fila os
            // move); em cada batida, um estalo de luz onde encostam, e
            // notinhas sobem deles.
            float b = sinos_juntos(p);
            int n = 0, xs[N_FILA], ys[N_FILA];
            for (int k = 0; k < N_FILA; k++)
                if (e->mascara >> k & 1) { sino_pos(e, p, k, &xs[n], &ys[n]); n++; }
            if (b > 0.80f)
                for (int i = 0; i + 1 < n; i++) {
                    int cx = (xs[i] + xs[i + 1]) / 2, cy = ys[i] - 4, m = (int)((b - 0.80f) / 0.20f * 9) + 3;
                    for (int a = 0; a < 8; a++) {
                        float an = a * 0.7854f;
                        gfx_linha(cx + (int)(cosf(an) * 3), cy + (int)(sinf(an) * 3),
                                  cx + (int)(cosf(an) * m), cy + (int)(sinf(an) * m), a % 2 ? C_AMARELO : C_BRANCO);
                    }
                }
            for (int i = 0; i < n * 2 && p > 0.12f; i++) {
                float q = fmodf(p * 1.4f + i * 0.23f, 1.0f);
                if (p > 0.86f && q > 0.5f) continue;
                int nx = xs[i / 2] + (i % 2 ? 14 : -16) + (int)(sinf(q * 6 + i) * 3);
                int ny = ys[i / 2] - 4 - (int)(q * 12);
                notinha(nx, ny, gfx_mistura(i % 3 ? C_OURO : C_AMARELO, C_FELTRO, (int)(q * 70)));
            }
        } else if (t == D_MARTIR && e->mascara) {
            // Martir: a aureola sobe do dado caido e se reparte em luzes, uma
            // para cada dado seu que vale.
            float q = p / 0.25f;
            int hy = ay - R_DADO - 6 - (int)((q < 1 ? q : 1) * 16);
            if (p < 0.4f) {
                for (int a = 0; a < 24; a++) {
                    float an = a * 0.2618f;
                    gfx_rect(ax + (int)(cosf(an) * 10) - 1, hy + (int)(sinf(an) * 3) - 1, 2, 2, C_OURO);
                }
            }
            for (int k = 0; k < N_FILA; k++) {
                if (!(e->mascara >> k & 1)) continue;
                float s = (p - 0.3f - k * 0.06f) / 0.3f;
                if (s < 0 || s > 1) continue;
                int lx = ax + (int)((SLOT_X(k) - ax) * s), ly = hy + (int)((ay - R_DADO - hy) * s) - (int)(sinf(s * 3.1416f) * 14);
                gfx_disco(lx, ly, 4, C_HALO);
                gfx_disco(lx, ly, 2, C_OURO);
            }
        } else if (t == D_PUXA_FILA) {
            // Puxa-fila: um rastro dourado corre a fila inteira, da frente ao fim.
            float q = p / 0.5f;
            if (q < 1) {
                int x0 = SLOT_X(0), x1 = SLOT_X(F[e->de_j].n - 1), y = ay + (ay < CENTRO ? R_DADO + 8 : -R_DADO - 8);
                int x = x0 + (int)((x1 - x0 + 30) * q) - 15;
                gfx_linha_grossa(x0 - 15, y, x, y, 2, gfx_mistura(C_OURO, C_FELTRO, 40));
                for (int i = 0; i < 3; i++) {
                    int cx = x - i * 7;
                    gfx_linha_grossa(cx - 4, y - 4, cx, y, 2, C_OURO);
                    gfx_linha_grossa(cx - 4, y + 4, cx, y, 2, C_OURO);
                }
            }
        } else if (t == D_COVEIRO) {
            // Coveiro: de cada dado anulado na mesa sobe uma cruzinha que vem
            // para a mao dele.
            int n = 0;
            for (int q2 = 0; q2 < 2; q2++)
                for (int i = 0; i < F[q2].lancados; i++) {
                    if (vis_est[q2][i] != V_ANULADO) continue;
                    float s = (p - n++ * 0.07f) / 0.5f;
                    if (s < 0 || s > 1) continue;
                    int sx = SLOT_X(i), sy = zona(q2);
                    int x = sx + (int)((ax - sx) * s), y = sy + (int)((ay - sy) * s) - (int)(sinf(s * 3.1416f) * 30);
                    gfx_rect(x - 1, y - 5, 3, 10, C_CINZA);
                    gfx_rect(x - 4, y - 2, 9, 3, C_CINZA);
                }
        } else if (t == D_HEXA && e->mascara) {
            // Hexa: um hexagono se acende em volta de cada dado de seis lados.
            int n = 0;
            for (int k = 0; k < N_FILA; k++) {
                if (!(e->mascara >> k & 1)) continue;
                float s = (p - 0.08f - n++ * 0.12f) / 0.3f;
                if (s < 0) continue;
                float rr = R_DADO + 4 + (s < 1 ? (1 - s) * 8 : 0);
                float vx[6], vy[6];
                for (int i = 0; i < 6; i++) { vx[i] = SLOT_X(k) + cosf(i * 1.0472f) * rr; vy[i] = ay + sinf(i * 1.0472f) * rr; }
                for (int i = 0; i < 6; i++)
                    gfx_linha_grossa((int)vx[i], (int)vy[i], (int)vx[(i + 1) % 6], (int)vy[(i + 1) % 6], 2,
                                     s < 1 ? C_FOGO : gfx_mistura(C_FOGO, C_FELTRO, 40));
            }
        } else if (t == D_AMPULHETA) {
            // Ampulheta: ela sobe, vira e a areia cai.
            float q = p / 0.35f;
            if (q > 1) q = 1;
            int cx = ax, cy = ay - R_DADO - 26;
            float an = q * 3.1416f, cs = cosf(an), sn = sinf(an);
            // o vidro (dois triangulos), as tampas e a areia: embaixo antes de
            // virar, caindo depois
            static const float HX[6] = { -9, 9, 0, 9, -9, 0 }, HY[6] = { -13, -13, 0, 13, 13, 0 };
            float vx[4], vy[4];
            for (int m = 0; m < 2; m++) {
                for (int i = 0; i < 3; i++) {
                    float x = HX[m * 3 + i], y = HY[m * 3 + i];
                    vx[i] = cx + x * cs - y * sn; vy[i] = cy + x * sn + y * cs;
                }
                poligono(vx, vy, 3, C_MARFIM_S);
                for (int i = 0; i < 3; i++) { vx[i] = cx + (vx[i] - cx) * 0.7f; vy[i] = cy + (vy[i] - cy) * 0.7f; }
                if ((m == 1) == (q < 1)) poligono(vx, vy, 3, C_AMARELO);       // a areia
            }
            for (int m = -1; m <= 1; m += 2) {                                  // as tampas
                static const float TX[4] = { -11, 11, 11, -11 }, TY[4] = { -2, -2, 1, 1 };
                for (int i = 0; i < 4; i++) {
                    float x = TX[i], y = TY[i] + m * 14;
                    vx[i] = cx + x * cs - y * sn; vy[i] = cy + x * sn + y * cs;
                }
                poligono(vx, vy, 4, C_MADEIRA_CLR);
            }
            if (q >= 1 && p < 0.9f)
                for (int i = 0; i < 4; i++) {
                    int yy = cy + (int)(fmodf(t_fase * 30 + i * 3, 11));
                    gfx_rect(cx, yy, 1, 2, C_AMARELO);
                }
        } else if (t == D_RANCOR) {
            // Rancor: uma camada escura para cada rodada perdida desce do alto e
            // se assenta no dado, uma sobre a outra.
            int n = e->valor < 8 ? e->valor : 8;
            for (int i = 0; i < n; i++) {
                float q = (p - i * 0.07f) / 0.28f;
                if (q < 0 || q >= 1) continue;
                float s = q * q;                                   // cai pesado
                int cy = ay - R_DADO - 44 + (int)(s * 40), w = 7 - (q > 0.85f ? 2 : 0);
                float vx[3] = { (float)(ax - w), (float)(ax + w), (float)ax };
                float vy[3] = { (float)(cy - 4), (float)(cy - 4), (float)(cy + 5) };
                poligono(vx, vy, 3, i % 2 ? C_VINHO : C_BRASA);
            }
            if (n && p > 0.2f && p < 0.2f + n * 0.07f + 0.3f) aro(ax, ay, C_VINHO);
        } else if (t == D_POTE_QUENTE) {
            // Pote Quente: losangos de calor se abrem do dado, um atras do
            // outro, e brasas sobem tremendo.
            for (int o = 0; o < 3; o++) {
                float q = (p - o * 0.14f) / 0.5f;
                if (q < 0 || q > 1) continue;
                int rr = R_DADO + 2 + (int)(q * 22);
                uint16_t cq = gfx_mistura(o == 0 ? C_FOGO : C_AMARELO, C_FELTRO, (int)(q * 80));
                for (int i = 0; i < 4; i++) {
                    float a0 = i * 1.5708f, a1 = a0 + 1.5708f;
                    gfx_linha_grossa(ax + (int)(cosf(a0) * rr), ay + (int)(sinf(a0) * rr),
                                     ax + (int)(cosf(a1) * rr), ay + (int)(sinf(a1) * rr), 1, cq);
                }
            }
            for (int i = 0; i < 6 && p < 0.9f; i++) {
                float q = fmodf(p * 1.6f + i * 0.17f, 1);
                int bx = ax - 12 + i * 5 + (int)(sinf(t_fase * 9 + i) * 2), by = ay - R_DADO - (int)(q * 30);
                gfx_rect(bx, by, 2, 2, gfx_mistura(i % 2 ? C_FOGO : C_AMARELO, C_FELTRO, (int)(q * 70)));
            }
        } else if (t == D_DESAFIANTE) {
            // A flamula sobe do dado e se abre, tremulando: ele e o maior da mesa.
            float q = p / 0.4f;
            if (q > 1) q = 1;
            int topo = ay - R_DADO - 4 - (int)(q * 40);
            gfx_linha_grossa(ax, ay - R_DADO - 4, ax, topo, 2, C_LATAO);
            int w = (int)(q * 30), onda = (int)(sinf(t_fase * 12) * 3);
            if (w > 2) {
                float vx[3] = { (float)ax, (float)(ax + w), (float)ax };
                float vy[3] = { (float)topo, (float)(topo + 7 + onda), (float)(topo + 15) };
                poligono(vx, vy, 3, C_CARMIM);
            }
            gfx_disco(ax, topo, 2, C_OURO);
            if (q >= 1 && p < 0.85f) faiscas(ax + 12, topo + 10, t_fase, C_OURO);
        }
        // Anel que se abre do dado (os sinos nao: eles saem do lugar).
        float tt = t == D_JINGLE ? 1 : p / 0.6f;
        if (tt < 1) {
            int rr = (int)(R_DADO * (0.8f + tt * 1.3f));
            for (int a = 0; a < 40; a++) {
                float an = a * 0.15708f;
                gfx_rect(ax + (int)(cosf(an) * rr) - 1, ay + (int)(sinf(an) * rr) - 1, 2, 2,
                         gfx_mistura(c, C_FELTRO, (int)(tt * 85)));
            }
        }
        float pm = capitao_agora(e) ? 0.7f : 0.45f;   // o Capitao: depois do ultimo galao
        if (p > pm && e->valor) {             // (a Meia anulada so guarda: nada sobe)
            char mais[8];
            snprintf(mais, sizeof mais, "+%d", e->valor);
            int ty = zona(e->de_j) - 10 - (int)((p - pm) * 30);
            txt_sombra_c(PLACAR_X - 64, ty, mais, C_OURO, 1);
        }
    }
    // Ferreiro: a marreta desce no dado seguinte e solta faiscas.
    if (e->tipo == EV_BONUS && e->de_k < N_FILA && F[e->de_j].tipo[e->de_k] == D_FERREIRO) {
        int bx = SLOT_X(e->de_k + 1), by = zona(e->de_j) - R_DADO - 6;
        float q = p / 0.3f;
        if (q <= 1) {
            float a = -1.1f + q * 1.1f;                    // o cabo girando ate bater
            int hx = bx + (int)(cosf(a - 1.5708f) * 24), hy = by + (int)(sinf(a - 1.5708f) * 24) + 24;
            gfx_linha_grossa(bx + 18, by + 16, hx, hy, 3, C_MADEIRA_CLR);
            gfx_rect(hx - 6, hy - 4, 12, 8, C_FERRO);
        } else if (p < 0.9f) {
            for (int i = 0; i < 10; i++) {
                float an = i * 0.628f + p * 3;
                int rr = (int)((p - 0.3f) * 70);
                gfx_rect(bx + (int)(cosf(an) * rr), by + 8 + (int)(sinf(an) * rr * 0.6f), 3, 2,
                         i % 2 ? C_FOGO : C_AMARELO);
            }
        }
    }
    if ((e->tipo == EV_TIRA || e->tipo == EV_PIRATA) && p > 0.2f) {
        float q = (p - 0.2f) / 0.6f;
        if (q > 1) q = 1;
        int sy = zona(e->alvo_j) - 10 - (int)(q * 18);
        char menos[8];
        snprintf(menos, sizeof menos, "-%d", e->valor);
        txt_sombra_c(PLACAR_X - 64, sy, menos, C_VINHO_CLR, 1);
        if (e->tipo == EV_PIRATA) {
            int y0 = zona(e->alvo_j), y1 = zona(e->de_j);
            int fy = y0 + (int)((y1 - y0) * q);
            ficha(PLACAR_X + 46, fy, C_OURO);
            if (q >= 1) txt_sombra_c(PLACAR_X - 64, zona(e->de_j) - 28, "+4", C_OURO, 1);
        }
    }
}

// O evento da vez; e, nos dados com a capa do Impermeavel que ele atingiu,
// a bolha acendendo quando o efeito chega (a onda da Medusa, em cada um
// quando ela passa). O efeito vai ate eles e espirra para fora.
static void desenha_evento(void)
{
    if (fase != F_EFEITOS || ev_i >= n_ev || t_respiro >= 0) return;
    const evento_t *e = &ev[ev_i];
    float p = t_fase / duracao_evento(ev_i);
    desenha_evento_dentro(e, p);
    if (!e->bloqueado || e->alvo_j > 1) return;
    uint16_t c = e->tipo == EV_FOGO ? C_FOGO : e->tipo == EV_MEDUSA ? C_CINZA : C_VENTO;
    for (int k = 0; k < N_FILA; k++) {
        if (!(e->bloqueado >> k & 1)) continue;
        float chega = e->tipo == EV_MEDUSA ? 0.1f + 0.45f * abs(k - e->de_k) / 3.0f : e->tipo == EV_FOGO ? 0.35f : 0.38f;
        if (p < chega) continue;
        capa_segura(SLOT_X(k), zona(e->alvo_j), (p - chega) / (1 - chega), c);
    }
}

static void pote_mesa(void)
{
    int n = pote_c.mostra / 10 + 1;
    if (n > 9) n = 9;
    int y = CENTRO + 10;
    for (int i = 0; i < n; i++) {
        int sobe = 0;                            // na onda do crescendo, as fichas pulam
        if (t_onda >= 0) {
            float q = (t_onda - 0.3f - i * 0.03f) / 0.24f;
            if (q > 0 && q < 1) sobe = (int)(sinf(q * 3.1416f) * (onda_nivel + 1));
        }
        ficha(POTE_X, y - i * 4 - sobe, (i % 3 == 0) ? C_LATAO : (i % 3 == 1 ? C_VINHO : C_MARFIM_S));
    }
    char s[16];
    snprintf(s, sizeof s, "%d", pote_c.mostra);
    txt_c(POTE_X, y + 12 - (pote_c.pulo > 0.4f ? 1 : 0), s, conta_cor(&pote_c, C_OURO), true);
    txt_c(POTE_X, y - n * 4 - 26, "pote", C_TEXTO_M, false);
}
