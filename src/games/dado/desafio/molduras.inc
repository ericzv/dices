// ---------------------------------------------------------------------------
// As molduras de retrato: cada chefe da a sua a quem o vence um tanto de
// vezes no Desafiante, em qualquer nivel (MOL_VEZES: o Crupie 5, a Dona 7, o
// Barao 9, o Coringa 10 - partidas vencidas, contadas no fim de cada uma). A
// do Papai Noel, que em dezembro senta no lugar do Barao, segue como era: no
// ultimo nivel, levando todas as rodadas da partida - nenhuma perdida,
// nenhuma empatada (conquistas.inc, cq_partida_fim). O perfil escolhe uma na
// tela de Estilo; ela vai em volta do retrato dele onde ele aparecer: a faixa
// da mesa, os perfis, a foto da run campea e a escolha dos dois jogadores. O
// visitante e os oponentes ficam com a moldura de sempre.
//
// Guardadas no perfil sem mudar o salvamento, na reserva que um jogo mais
// velho regrava intacta: cq_reserva[0], bit m - 1: a moldura m foi ganha;
// cq_reserva[1]: a que esta em uso (MOL_NENHUMA: a de latao, de sempre).
// cq_reserva[2], bit 0: o Saco de Lixo ja apareceu aberto na escolha da bolsa
// (o bit dele em bolsas_vistas um jogo mais velho apaga: perfis_le_de).
// cq_reserva[3..6]: as partidas vencidas contra o Crupie, a Dona, o Barao e o
// Coringa (um byte cada, ate 255; as de antes desta conta nao ficaram
// guardadas: comeca do zero, e a moldura ja ganha continua ganha).
// ---------------------------------------------------------------------------
enum { MOL_NENHUMA, MOL_CRUPIE, MOL_DONA, MOL_BARAO, MOL_CORINGA, MOL_NOEL, MOL_N };
#define MOL_TODAS ((uint8_t)((1u << (MOL_N - 1)) - 1))
#define RES_LIXO_VISTA 1                 // cq_reserva[2]
#define RES_VENCEU 3                     // cq_reserva[RES_VENCEU + m - MOL_CRUPIE]: as vitorias contra o chefe da moldura m
// Quantas vitorias contra o chefe dao a moldura dele (0: nao e por vitorias).
static const uint8_t MOL_VEZES[MOL_N] = { 0, 5, 7, 9, 10, 0 };
static const char *const NOME_MOLDURA[MOL_N] = { "Nenhuma", "Moldura do Crupiê", "Moldura da Dona", "Moldura do Barão",
                                                 "Moldura do Coringa", "Moldura do Papai Noel" };
static const uint16_t COR_MOLDURA[MOL_N] = { C_LATAO, C_VERDE, C_VINHO_CLR, C_OURO, C_REAL, C_BRASA };

static bool moldura_ganha_de(const perfil_t *p, int m)
{
    if (m == MOL_NENHUMA) return true;
    return m > 0 && m < MOL_N && (p->cq_reserva[0] >> (m - 1) & 1);
}
// A moldura em uso do perfil i (so uma que ele ganhou; senao, a de sempre).
static int moldura_de(int i)
{
    if (i < 0 || i >= N_PERFIS || !perfis[i].nome[0]) return MOL_NENHUMA;
    int m = perfis[i].cq_reserva[1];
    return m < MOL_N && moldura_ganha_de(&perfis[i], m) ? m : MOL_NENHUMA;
}
static int moldura_atual(void) { return moldura_de(perfil_atual); }
static void moldura_usa(int i, int m)
{
    if (i < 0 || i >= N_PERFIS || m < 0 || m >= MOL_N || !moldura_ganha_de(&perfis[i], m)) return;
    perfis[i].cq_reserva[1] = (uint8_t)m;
    perfis_salva();
}
// A moldura do chefe c (CH_*) com o oponente perso sentado: a do Papai Noel
// e a dele, nao a do Barao.
static int moldura_do_chefe(int c, int perso)
{
    if (perso == PERSO_NOEL) return MOL_NOEL;
    return c >= CH_CRUPIE && c <= CH_CORINGA ? MOL_CRUPIE + c : MOL_NENHUMA;
}
// As partidas que o perfil ja venceu contra o chefe da moldura m (0 na que
// nao e por vitorias).
static int moldura_vitorias_de(const perfil_t *p, int m)
{
    return m > MOL_NENHUMA && m < MOL_N && MOL_VEZES[m] ? p->cq_reserva[RES_VENCEU + m - MOL_CRUPIE] : 0;
}
// Mais uma (cq_partida_fim, uma vez por partida): para no 255. Devolve se
// chegou as vezes que dao a moldura.
static bool moldura_conta_vitoria(perfil_t *p, int m)
{
    if (m <= MOL_NENHUMA || m >= MOL_N || !MOL_VEZES[m]) return false;
    uint8_t *v = &p->cq_reserva[RES_VENCEU + m - MOL_CRUPIE];
    if (*v < 255) (*v)++;
    return *v >= MOL_VEZES[m];
}
// Como se ganha: "Vença o Crupiê 5 vezes"; a do Papai Noel, "Vença o Papai
// Noel (em dezembro) no Nível 10 sem perder nem empatar nenhuma rodada".
static const char *const MOL_QUEM[MOL_N] = { "", "o Crupiê", "a Dona do Salão", "o Barão", "o Coringa", "o Papai Noel" };
static void moldura_como(int m, char *s, int n)
{
    if (m <= MOL_NENHUMA || m >= MOL_N) { snprintf(s, (size_t)n, "A moldura de sempre"); return; }
    if (MOL_VEZES[m]) snprintf(s, (size_t)n, "Vença %s %d vezes", MOL_QUEM[m], MOL_VEZES[m]);
    else snprintf(s, (size_t)n, "Vença %s (em dezembro) no Nível %d sem perder nem empatar nenhuma rodada", MOL_QUEM[m], N_NIVEIS);
}
// O que aconteceu, para o card e o registro: "Você venceu o Crupiê 5 vezes".
static void moldura_feito(int m, char *s, int n)
{
    if (m <= MOL_NENHUMA || m >= MOL_N) { s[0] = 0; return; }
    if (MOL_VEZES[m]) snprintf(s, (size_t)n, "venceu %s %d vezes", MOL_QUEM[m], MOL_VEZES[m]);
    else snprintf(s, (size_t)n, "venceu %s no Nível %d levando todas as rodadas", MOL_QUEM[m], N_NIVEIS);
}

// ---- O desenho --------------------------------------------------------------
// Barato de proposito (vai na mesa em todo quadro): o aro de metal de sempre
// na cor do chefe - ou um aro listrado - com 3 pixels (um a mais que o de
// latao, para dentro, na margem vazia do retrato) e meia duzia de enfeites
// pequenos nos cantos, em pixels contados (dobrados no retrato grande).
#define MOL_ARO 3
static int mol_apaga;                    // > 0: a moldura fora de foco, misturada no escuro (0..100)
static uint16_t mc(uint16_t c) { return mol_apaga ? gfx_mistura(c, C_BARRA, mol_apaga) : c; }
// Um enfeite: as letras do mapa e as cores delas ('.': nada), com o canto de
// cima a esquerda em (x, y) e s pixels por ponto.
static void mol_enfeite(int x, int y, int s, const char *const *m, int linhas, const char *chaves, const uint16_t *cores)
{
    for (int j = 0; j < linhas; j++)
        for (int i = 0; m[j][i]; i++) {
            if (m[j][i] == '.') continue;
            const char *p = strchr(chaves, m[j][i]);
            if (p) gfx_rect(x + i * s, y + j * s, s, s, mc(cores[p - chaves]));
        }
}
// O mesmo enfeite (de sw x sh pontos) no canto k do aro (bit 0: a direita;
// bit 1: embaixo), passando ox e oy pontos para fora dele.
typedef struct { int x, y, x1, y1, s; } mol_aro_t;
static void mol_canto(const mol_aro_t *a, int k, int sw, int sh, int ox, int oy,
                      const char *const *m, const char *chaves, const uint16_t *cores)
{
    int x = k & 1 ? a->x1 - (sw - ox) * a->s : a->x - ox * a->s;
    int y = k & 2 ? a->y1 - (sh - oy) * a->s : a->y - oy * a->s;
    mol_enfeite(x, y, a->s, m, sh, chaves, cores);
}
// O aro listrado (o Coringa e o Papai Noel): em faixas de 3 na diagonal, de
// duas cores.
static void mol_listras(int x, int y, int w, int h, uint16_t a, uint16_t b)
{
    a = mc(a); b = mc(b);
    for (int v = 0; v < h; v++) {
        bool beira = v < MOL_ARO || v >= h - MOL_ARO;
        for (int u = 0; u < w; u++) {
            if (!beira && u == MOL_ARO) u = w - MOL_ARO;    // o meio: pula para a outra beira
            gfx_pixel(x + u, y + v, ((u + v) / 3) & 1 ? a : b);
        }
    }
}
// O aro de metal de sempre (interface.inc), na cor c, com e pixels.
static void mol_metal(int x, int y, int w, int h, int e, uint16_t c, bool apagada)
{
    uint16_t r[4];
    ui_rampa(c, apagada, r);
    ui_aro(x, y, w, h, e, r, UI_VIVO);
}

// A moldura m (de MOL_CRUPIE em diante) no retangulo do aro (x, y, w, h): no
// lugar do aro de latao. Vai depois do retrato: o aro entra 1 pixel na margem
// dele e os enfeites dos cantos passam um pouco para fora e por cima.
static void moldura_aro(int m, int x, int y, int w, int h, bool apagada)
{
    static const uint16_t K = RGB(36, 22, 16), VINHO_ESC = RGB(118, 30, 38);
    if (m <= MOL_NENHUMA || m >= MOL_N) return;
    mol_apaga = apagada ? 45 : 0;
    mol_aro_t a = { x, y, x + w, y + h, w >= 64 ? 2 : 1 };   // o retrato grande (3 pixels por ponto): os enfeites em dobro
    int x1 = a.x1, y1 = a.y1, cx = x + w / 2, s = a.s;
    switch (m) {
    case MOL_CRUPIE: {                           // o feltro verde com o filete de latao, e uma ficha em cada canto
        mol_metal(x, y, w, h, MOL_ARO, C_VERDE, apagada);
        gfx_rect(x + 1, y + 1, w - 2, 1, mc(C_OURO)); gfx_rect(x + 1, y1 - 2, w - 2, 1, mc(C_LATAO));
        gfx_rect(x + 1, y + 1, 1, h - 2, mc(C_OURO)); gfx_rect(x1 - 2, y + 1, 1, h - 2, mc(C_LATAO));
        static const char *const FICHA[7] = { "..KKK..", ".KAwAK.", "KAAAAAK", "KwAmAwK", "KAAAAAK", ".KAwAK.", "..KKK.." };
        const uint16_t verm[4] = { K, C_BRASA, C_BRANCO, C_MARFIM }, preta[4] = { K, C_EBANO_B, C_BRANCO, C_MARFIM };
        for (int k = 0; k < 4; k++) mol_canto(&a, k, 7, 7, 2, 2, FICHA, "KAwm", k == 0 || k == 3 ? verm : preta);
        break;
    }
    case MOL_DONA: {                             // o veludo vinho com um fio de perolas, e uma rosa em dois cantos
        mol_metal(x, y, w, h, MOL_ARO, C_VINHO, apagada);
        for (int u = 10; u < w - 9; u += 6) {
            gfx_rect(x + u, y, 2, 2, mc(C_MARFIM)); gfx_pixel(x + u, y, mc(C_BRANCO));
            gfx_rect(x + u, y1 - 2, 2, 2, mc(C_MARFIM_S)); gfx_pixel(x + u, y1 - 2, mc(C_MARFIM));
        }
        for (int v = 10; v < h - 9; v += 6) {
            gfx_rect(x, y + v, 2, 2, mc(C_MARFIM)); gfx_pixel(x, y + v, mc(C_BRANCO));
            gfx_rect(x1 - 2, y + v, 2, 2, mc(C_MARFIM_S)); gfx_pixel(x1 - 2, y + v, mc(C_MARFIM));
        }
        static const char *const ROSA[7] = { "..KKK..", ".KRrRK.", "KRrRRrK", "KrRrRRK", "KRRRrRK", ".KRrRKg", "..KKKgG" };
        static const char *const ROSA2[7] = { "Gg.KKK.", "gKRrRK.", "KRrRRrK", "KrRrRRK", "KRRRrRK", ".KRrRK.", "..KKK.." };
        static const char *const TACHA[4] = { ".KK.", "KYyK", "KyyK", ".KK." };            // nos outros dois, uma tacha de ouro
        const uint16_t cores[5] = { K, C_VINHO_CLR, VINHO_ESC, C_VERDE, C_LASER }, tacha[3] = { K, C_AMARELO, C_OURO };
        mol_canto(&a, 0, 7, 7, 2, 2, ROSA, "KRrgG", cores);
        mol_canto(&a, 3, 7, 7, 2, 2, ROSA2, "KRrgG", cores);
        mol_canto(&a, 1, 4, 4, 1, 1, TACHA, "KYy", tacha);
        mol_canto(&a, 2, 4, 4, 1, 1, TACHA, "KYy", tacha);
        break;
    }
    case MOL_BARAO: {                            // o ouro, com a coroa em cima e um rubi em cada canto
        mol_metal(x, y, w, h, MOL_ARO, C_OURO, apagada);
        gfx_rect(x + 2, y, w - 4, 1, mc(C_AMARELO));                                          // a beira de cima polida
        gfx_rect(x + 1, y + 1, 1, h - 2, mc(C_AMARELO));
        static const char *const RUBI[5] = { "..K..", ".KRK.", "KRwRK", ".KrK.", "..K.." };
        const uint16_t rubi[4] = { K, C_BRASA, C_ROSA, VINHO_ESC };
        for (int k = 0; k < 4; k++) mol_canto(&a, k, 5, 5, 1, 1, RUBI, "KRwr", rubi);
        static const char *const COROA[8] = { "..K...K...K..", ".KRK.KAK.KRK.", ".KYK.KYK.KYK.", "KYYYKYYYKYYYK",
                                              "KYAYYYAYYYAYK", "KYYYYYYYYYYYK", "KyyRyyAyyRyyK", ".KKKKKKKKKKK." };
        const uint16_t coroa[5] = { K, C_OURO, C_AMARELO, C_LATAO, C_BRASA };
        mol_enfeite(cx - 13 * s / 2, y - 5 * s, s, COROA, 8, "KYAyR", coroa);
        break;
    }
    case MOL_CORINGA: {                          // o arlequim, roxo e ouro, com um guizo em cada canto de cima
        mol_listras(x, y, w, h, C_REAL, C_OURO);
        static const char *const GUIZO[6] = { "..KK..", ".KAYK.", "KAYYYK", "KYKKYK", ".KYyK.", "..KK.." };
        const uint16_t guizo[4] = { K, C_OURO, C_AMARELO, C_LATAO };
        mol_canto(&a, 0, 6, 6, 3, 3, GUIZO, "KYAy", guizo);
        mol_canto(&a, 1, 6, 6, 3, 3, GUIZO, "KYAy", guizo);
        static const char *const POMPOM[5] = { ".KKK.", "KRwRK", "KRRRK", "KRRrK", ".KKK." };
        const uint16_t pom[4] = { K, C_BRASA, C_ROSA, VINHO_ESC };
        mol_canto(&a, 2, 5, 5, 2, 2, POMPOM, "KRwr", pom);
        mol_canto(&a, 3, 5, 5, 2, 2, POMPOM, "KRwr", pom);
        static const char *const LOSANGO[5] = { "..K..", ".KPK.", "KPpPK", ".KPK.", "..K.." };   // e um losango no meio de cima e de baixo
        const uint16_t los[3] = { K, C_VIOLETA, RGB(206, 180, 218) };
        mol_enfeite(cx - 5 * s / 2, y - s, s, LOSANGO, 5, "KPp", los);
        mol_enfeite(cx - 5 * s / 2, y1 - 4 * s, s, LOSANGO, 5, "KPp", los);
        break;
    }
    default: {                                   // o Papai Noel: a bengala doce, com neve em cima e o azevinho embaixo
        mol_listras(x, y, w, h, C_BRASA, C_BRANCO);
        static const uint8_t NEVE[8] = { 1, 2, 3, 2, 3, 1, 2, 3 };                            // a neve assentada, com pingos
        for (int u = -s; u < w + s; u++) {
            int n = 2 * s + (u < 0 || u >= w ? -1 : NEVE[((u + 16) / s) & 7] - 1);
            gfx_rect(x + u, y - 2 * s, 1, n, mc(C_BRANCO));
            gfx_pixel(x + u, y - 2 * s + n, mc(C_CELESTE));
        }
        static const char *const AZEVINHO[6] = { ".gG..Gg.", "gGGGGGGg", ".gGRRGg.", "..RrRR..", "..RRRr..", "...rr..." };
        const uint16_t az[4] = { C_VERDE, C_LASER, C_BRASA, VINHO_ESC };
        mol_canto(&a, 2, 8, 6, 3, 1, AZEVINHO, "gGRr", az);
        mol_canto(&a, 3, 8, 6, 3, 1, AZEVINHO, "gGRr", az);
        break;
    }
    }
    mol_apaga = 0;
}

// O retrato pequeno (1 pixel por ponto, na escolha dos dois jogadores): so um
// fio na cor da moldura no lugar do contorno escuro (x, y, w, h), com os
// cantos acesos. Tambem depois do retrato.
static void moldura_fio(int m, int x, int y, int w, int h)
{
    if (m <= MOL_NENHUMA || m >= MOL_N) return;
    static const uint16_t SEG[MOL_N] = { 0, C_OURO, C_MARFIM, C_AMARELO, C_OURO, C_BRANCO };   // a segunda cor de cada uma
    gfx_rect(x, y, w, 1, COR_MOLDURA[m]); gfx_rect(x, y + h - 1, w, 1, COR_MOLDURA[m]);
    gfx_rect(x, y, 1, h, COR_MOLDURA[m]); gfx_rect(x + w - 1, y, 1, h, COR_MOLDURA[m]);
    bool listrada = m == MOL_CORINGA || m == MOL_NOEL;
    for (int u = 0; u < w; u++)
        if (listrada ? (u / 3) & 1 : u % 6 == 3) { gfx_pixel(x + u, y, SEG[m]); gfx_pixel(x + u, y + h - 1, SEG[m]); }
    for (int v = 0; v < h; v++)
        if (listrada ? (v / 3) & 1 : v % 6 == 3) { gfx_pixel(x, y + v, SEG[m]); gfx_pixel(x + w - 1, y + v, SEG[m]); }
    gfx_rect(x - 1, y - 1, 2, 2, SEG[m]); gfx_rect(x + w - 1, y - 1, 2, 2, SEG[m]);
    gfx_rect(x - 1, y + h - 1, 2, 2, SEG[m]); gfx_rect(x + w - 1, y + h - 1, 2, 2, SEG[m]);
}

// A amostra: o retrato do avatar av (-1: a silhueta) com e pixels por ponto,
// centrado em (cx, cy), na moldura m (MOL_NENHUMA: a de latao). O aviso de
// moldura nova, o card dela e a fila da tela de Estilo.
static void moldura_amostra(int m, int cx, int cy, int e, int av, bool apagada)
{
    int w = RT_W * e, h = RT_H * e, x = cx - w / 2, y = cy - h / 2;
    ui_contorno(x - 3, y - 3, w + 6, h + 6, C_BARRA);
    if (!m) mol_metal(x - 2, y - 2, w + 4, h + 4, 2, C_LATAO, apagada);
    gfx_rect(x, y, w, h, gfx_mistura(C_FELTRO_ESC, C_BARRA, 30));
    if (av < 0) silhueta_visitante(x, y, e);
    else retrato(x, y, e, RETRATO_AVATAR + av, 0, false, 0, RT_H);
    if (m) moldura_aro(m, x - 2, y - 2, w + 4, h + 4, apagada);
}
