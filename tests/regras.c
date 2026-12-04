// Teste das regras dos dados, com jogadas montadas a mao: cada caso poe dados
// e valores exatos na fila e confere o que a regra da fila e o fim da rodada
// fazem. Inclui o dado.c para alcancar as funcoes internas.
#include <stdio.h>
#include <ctype.h>
#include "../src/games/dado.c"

static uint16_t fb[GFX_W * GFX_H];
uint16_t *display_fb(void) { return fb; }
int64_t esp_timer_get_time(void) { return 1; }
void som_toca(int s) { (void)s; }
void som_toca_tom(int s, int t) { (void)s; (void)t; }
bool som_liga(bool on) { (void)on; return false; }
bool som_ligado(void) { return false; }
bool som_falhou(void) { return false; }
void som_rufo(bool on) { (void)on; }
void som_rufo_moeda(void) {}
void som_rufo_de(int q) { (void)q; }
void som_rufo_forca(float f) { (void)f; }
void som_giro(bool on) { (void)on; }
static bool teste_motor;                  // o motor do elevador ligado (o som de verdade nao toca aqui)
void som_motor(bool on) { teste_motor = on; }
void som_suspense(bool on) { (void)on; }
void som_cadeia(bool on) { (void)on; }
void som_chefe(int q, bool t) { (void)q; (void)t; }
void som_volume(int c, int n) { (void)c; (void)n; }
int som_volume_de(int c) { (void)c; return SOM_NIVEIS; }

// Salvamento do Modo Desafiante na memoria (sem arquivo nos testes).
#include "salva_mem.h"

static int falhas;

// Posicao (na lista do evento) de um dado do tipo t; -1 se nao ha.
#define CONFERE(cond, ...) do { if (!(cond)) { printf("FALHOU %s:%d: ", __FILE__, __LINE__); \
    printf(__VA_ARGS__); putchar('\n'); falhas++; } } while (0)

static void limpa(void)
{
    memset(F, 0, sizeof F);
    primeiro = 0;
    n_ev = 0;
}

// Poe o dado de tipo t com o valor v no fim da fila de j e aplica a regra.
static void joga(int j, int t, int v)
{
    fila_t *f = &F[j];
    int k = f->lancados;
    if (k >= N_FILA) return;
    f->tipo[k] = (uint8_t)t;
    f->n = k + 1;
    f->cru[k] = f->valor[k] = v;
    f->lancados = k + 1;
    aplica_regra(j, k);
}

// Como joga, mas o dado cai pela regra completa (Ventania inclusive) e os
// lances que ela refaz saem de 'r'.
static int sempre_dois(int lados) { (void)lados; return 2; }
static int lances_sr[2], li_sr;           // os dois lances do Sorte/Reves, em ordem
static int rola_sr(int lados) { (void)lados; return lances_sr[li_sr++ % 2]; }
static int sempre_cinco(int lados) { return lados < 5 ? lados : 5; }
static void joga_com(int j, int t, int v, int (*r)(int))
{
    fila_t *f = &F[j];
    int k = f->lancados;
    f->tipo[k] = (uint8_t)t;
    f->n = k + 1;
    f->cru[k] = f->valor[k] = v;
    f->lancados = k + 1;
    pousa(j, k, r);
}

// Poe na fila de j o dado i da bolsa dele (com os adesivos), tirando v.
static void joga_ad(int j, int i, int v)
{
    fila_t *f = &F[j];
    int k = f->lancados, t = J[j].col[i].tipo;
    if (k >= N_FILA) return;
    f->idx[k] = (int8_t)i;
    f->tipo[k] = (uint8_t)t;
    f->n = k + 1;
    f->cru[k] = f->valor[k] = v;
    f->lado[k] = (uint8_t)lado_do_lance(t, v, 0);
    f->lancados = k + 1;
    aplica_regra(j, k);
}
// Como joga_ad, para o Oculto, a Ficha Coringa e o Carrossel: caem virados,
// com o curinga para cima ou girando (como pousa, fila.inc), antes da regra.
static void joga_espera(int j, int i, int v)
{
    fila_t *f = &F[j];
    int k = f->lancados, ef = TIPO[J[j].col[i].tipo].efeito;
    if (k >= N_FILA) return;
    f->escondido[k] = ef == EF_OCULTO;
    f->curinga[k] = ef == EF_FICHA_CORINGA;
    f->gira[k] = ef == EF_CARROSSEL;
    joga_ad(j, i, v);
}
// Como joga_ad, mas o dado cai pela regra completa (o Calibre de antes sobe o lance).
static void joga_ad_com(int j, int i, int v, int (*r)(int))
{
    fila_t *f = &F[j];
    int k = f->lancados, t = J[j].col[i].tipo;
    if (k >= N_FILA) return;
    f->idx[k] = (int8_t)i;
    f->tipo[k] = (uint8_t)t;
    f->n = k + 1;
    f->cru[k] = f->valor[k] = v;
    f->lado[k] = (uint8_t)lado_do_lance(t, v, 0);
    f->lancados = k + 1;
    pousa(j, k, r);
}
// Refaz a sequencia de j sem nada ter mudado: da a mesma (estados, numeros e lados)?
static bool refaz_igual(int j)
{
    fila_t a = F[j];
    refaz_sequencia(j, F[j].lancados);
    bool igual = true;
    for (int k = 0; k < a.lancados; k++)
        igual &= a.est[k] == F[j].est[k] && a.valor[k] == F[j].valor[k] && a.lado[k] == F[j].lado[k];
    return igual;
}
static int sempre_um(int lados) { (void)lados; return 1; }
static int seq_v[8], seq_n;                 // os lances que r_seq devolve, um a um
static int r_seq(int lados) { (void)lados; return seq_n < 8 ? seq_v[seq_n++] : 1; }
static int lance_fixo = 1;                  // o lance que lance_q devolve (no limite dos lados)
static int lance_q(int lados) { return lance_fixo < lados ? lance_fixo : lados; }
static int lances_seq[8], li_seq;           // os lances em ordem (adesivos que mexem no sorteio)
static int rola_seq(int lados) { (void)lados; return lances_seq[li_seq++ % 8]; }
static int sempre_tres(int lados) { return lados < 3 ? lados : 3; }

static bool ev_tipo_ad(int i, int a) { return ev[i].tipo == EV_ADESIVO && ev[i].ad == a; }
// O lado (o mais baixo) de uma mascara de lados (pouso_ad_t.lados: bit l, o lado l); 0 se vazia.
static int lado_da_mascara(uint32_t m) { for (int l = 1; l < 32; l++) if (m >> l & 1) return l; return 0; }

static desfecho_t fim(void)
{
    desfecho_t d;
    calcula_desfecho(&d, true);
    // Nenhum aviso cortado: o texto inteiro cabe em ev[].txt. O do fim da
    // rodada termina no numero ou fecha o parentese do "(fica ...)".
    for (int i = 0; i < n_ev; i++) {
        const char *t = ev[i].txt;
        size_t n = strlen(t);
        CONFERE(n < sizeof ev[i].txt - 1, "aviso cortado (%zu letras): %s", n, t);
        if (ev[i].tipo == EV_MULT)
            CONFERE(n && strstr(t, " vira ") && (strstr(t, " (fica ") || strstr(t, " (o ") ? t[n - 1] == ')' : isdigit((unsigned char)t[n - 1])),
                    "aviso do multiplicador incompleto: %s", t);
    }
    return d;
}

// Mesa de apostas limpa: A (jogador 0) joga primeiro e abre a aposta.
static void aposta_zera(int a, int b)
{
    J[0].fichas = a; J[1].fichas = b;
    pote = 0; a_pagar = 0; passes = 0; aumentou = false;
    primeiro = vez = 0;
    fase = F_APOSTA;
}

// Comeco de rodada com estas fichas e este pote parado na mesa.
static void entrada(int a, int b, int p)
{
    for (int j = 0; j < 2; j++) colecao_inicial(&J[j]);
    J[0].fichas = a; J[1].fichas = b; pote = p;
    rodada = 1;
    fase = F_RESULTADO;
    nova_rodada();
}

static uint32_t teste_estado = 12345;
static uint32_t teste_rnd(void)
{
    teste_estado ^= teste_estado << 13; teste_estado ^= teste_estado >> 17; teste_estado ^= teste_estado << 5;
    return teste_estado;
}

// ---------------------------------------------------------------------------
// Os achados do desfecho (A01-A36, revisao da v1.29): cada conserto entra com
// o teste da mesa que mostrava o erro. A = jogador 0, B = jogador 1.
// ---------------------------------------------------------------------------
// A mesa vazia, sem amuletos, com a bolsa vazia (e os nomes, para os textos).
static void achado_zera(void)
{
    limpa(); memset(J, 0, sizeof J); amul[0] = amul[1] = 0; modo = M_DOIS; rodada = 1; reg_op = 0;
    J[0].nome = "A"; J[1].nome = "B";
    for (int j = 0; j < 2; j++) for (int k = 0; k < N_FILA; k++) F[j].idx[k] = -1;
}
// A fila limpa entre duas jogadas (sem herdar a peca 0 da bolsa: idx = -1).
static void achado_fila(int quem_abre)
{
    limpa();
    for (int j = 0; j < 2; j++) for (int k = 0; k < N_FILA; k++) F[j].idx[k] = -1;
    primeiro = quem_abre;
}
// A peca i da bolsa de j: tipo t, com o adesivo a no lado l (a = 0: sem adesivo).
static void achado_peca(int j, int i, int t, int l, int a)
{
    if (J[j].n_col <= i) J[j].n_col = i + 1;
    J[j].col[i] = (peca_t){ .tipo = (uint8_t)t };
    J[j].onde[i] = NA_BOLSA;
    if (a) ad_cola(&J[j].col[i], l, a);
}

static void achados_desfecho(void)
{
    jogador_t g0 = J[0], g1 = J[1];
    amul_t am0 = amul[0], am1 = amul[1];
    int modo0 = modo, rodada0 = rodada, prim0 = primeiro;
    uint8_t reg0 = reg_op;
    desfecho_t d;

    // A02: o Bilhete Premiado so dobra se o dado dele terminar valendo - a
    // Mira de B anula o dado do Bilhete, e o placar nao depende de quem abre.
    achado_zera();
    achado_peca(0, 0, D_D6, 2, AD_BILHETE);
    achado_peca(1, 0, D_D6, 4, AD_MIRA);
    for (int p = 0; p < 2; p++) {
        achado_fila(p);
        joga_ad(0, 0, 2); joga(0, D_CAPITAO, 3);
        joga_ad(1, 0, 4);
        d = fim();
        CONFERE(d.est[0][0] == V_ANULADO && d.total[0] == 4,
                "A02: Bilhete num dado anulado pela Mira nao dobra (abre %d: A fez %d, esperado 4)", p, d.total[0]);
    }
    // ...e copiado pelo Holografico: a copia tambem so dobra Bilhete que terminou valendo.
    achado_zera();
    achado_peca(0, 0, D_D6, 2, AD_BILHETE);
    achado_peca(0, 1, D_D6, 5, AD_HOLOGRAFICO);
    achado_peca(1, 0, D_D6, 4, AD_MIRA);
    for (int p = 0; p < 2; p++) {
        achado_fila(p);
        joga_ad(0, 0, 2); joga_ad(0, 1, 5); joga(0, D_CAPITAO, 3);
        joga_ad(1, 0, 4);
        d = fim();
        int dobras = 0;
        for (int i = 0; i < n_ev; i++) dobras += ev_tipo_ad(i, AD_BILHETE);
        CONFERE(d.est[0][0] == V_ANULADO && dobras == 0,
                "A02: Holografico nao copia o Bilhete de um dado anulado (abre %d: %d dobras)", p, dobras);
    }

    // A01: o Ourico cobra a Assombracao do rival abra quem abrir a rodada.
    achado_zera();
    for (int p = 0; p < 2; p++) {
        achado_fila(p);
        joga(0, D_OURICO, 3);
        joga(1, D_ASSOMBRACAO, 4);
        d = fim();
        CONFERE(d.atacados[0] == 1 && d.delta[1] == -OURICO_PTS && d.total[1] == 0,
                "A01: Ourico x Assombracao (abre %d): B delta %d, total %d", p, d.delta[1], d.total[1]);
    }
    // A13: com a Saideira do dono, o Ourico cobra tudo de novo, uma vez so no fim
    // (um ataque do Pirata: -5 sem Saideira, -10 com ela, num evento so).
    achado_zera(); modo = M_DESAFIO; rodada = DES_RODADAS;
    for (int s = 0; s < 2; s++) {
        achado_fila(0); amul[0] = s ? AM_BIT(A_SAIDEIRA) : 0;
        joga(0, D_OURICO, 3);
        joga(1, D_PIRATA, 7);
        d = fim();
        int ouricos = 0;
        for (int i = 0; i < n_ev; i++) ouricos += ev[i].tipo == EV_TIRA && !strncmp(ev[i].txt, "Ouriço", 6);
        CONFERE(d.delta[1] == -OURICO_PTS * (s ? 2 : 1) && ouricos == 1,
                "A13: Ourico %s Saideira: B delta %d em %d eventos", s ? "com" : "sem", d.delta[1], ouricos);
    }
    amul[0] = 0; modo = M_DOIS; rodada = 1;

    // A04: a segunda passada da Saideira (Carrasco 4 de A, duas vezes) derruba
    // dados de B antes de os efeitos do fim de B serem pagos: o Capitao conta
    // os 2 que sobraram (+2) e o Martir, caido so na segunda, paga.
    achado_zera(); modo = M_DESAFIO; rodada = DES_RODADAS;
    achado_fila(0); amul[0] = AM_BIT(A_SAIDEIRA);
    joga(0, D_CARRASCO, 4);
    joga(1, D_D6, 1); joga(1, D_CAPITAO, 3); joga(1, D_D8, 5); joga(1, D_D8, 7);
    d = fim();
    CONFERE(d.est[1][2] == V_ANULADO && d.est[1][3] == V_ANULADO && d.total[1] == 6,
            "A04: Saideira x Capitao: B fez %d (esperado 6: 1 + 3 + 2)", d.total[1]);
    achado_fila(0); amul[0] = AM_BIT(A_SAIDEIRA);
    joga(0, D_CARRASCO, 4);
    joga(1, D_D6, 1); joga(1, D_MARTIR, 4); joga(1, D_D8, 7);
    d = fim();
    CONFERE(d.est[1][1] == V_ANULADO && d.total[1] == 3, "A04: Saideira x Martir: B fez %d (esperado 3)", d.total[1]);
    amul[0] = 0; modo = M_DOIS; rodada = 1;

    // A03: Mira contra Mira - as duas agem, abra quem abrir (como dois Carrascos).
    achado_zera();
    achado_peca(0, 0, D_D6, 4, AD_MIRA);
    achado_peca(1, 0, D_D6, 4, AD_MIRA);
    for (int p = 0; p < 2; p++) {
        achado_fila(p);
        joga_ad(0, 0, 4); joga_ad(1, 0, 4);
        d = fim();
        CONFERE(d.est[0][0] == V_ANULADO && d.est[1][0] == V_ANULADO && d.total[0] == 0 && d.total[1] == 0,
                "A03: Mira x Mira (abre %d): A %d (est %d), B %d (est %d)", p, d.total[0], d.est[0][0], d.total[1], d.est[1][0]);
    }
    // A38: um adesivo que paga "se terminar valendo" (o Confete de A) nao paga
    // antes de a Mira de B anular o dado, abra quem abrir.
    achado_zera();
    achado_peca(0, 0, D_D6, 2, AD_CONFETE);
    achado_peca(1, 0, D_D6, 4, AD_MIRA);
    for (int p = 0; p < 2; p++) {
        achado_fila(p);
        joga_ad(0, 0, 2); joga(0, D_D6, 5);
        joga_ad(1, 0, 4);
        d = fim();
        CONFERE(d.est[0][0] == V_ANULADO && d.semente[0] == 0 && d.total[0] == 5,
                "A38: Confete num dado que a Mira anula (abre %d): A %d, semente %d", p, d.total[0], d.semente[0]);
    }

    // A09: a Fenix e o Agnus 7 revivem tambem o dado que a Mira (adesivo) anulou -
    // a da fase das Miras e a copiada pelo Holografico, na passada dos adesivos.
    achado_zera();
    achado_peca(1, 0, D_D6, 4, AD_MIRA);
    achado_peca(1, 1, D_D6, 5, AD_HOLOGRAFICO);
    achado_fila(0);
    joga(0, D_FENIX, 2); joga(0, D_D6, 5); joga_ad(1, 0, 4);
    d = fim();
    CONFERE(d.est[0][0] == V_VALIDO && d.total[0] == 7, "A09: Fenix anulada pela Mira renasce (A %d, est %d)", d.total[0], d.est[0][0]);
    achado_fila(0);
    joga(0, D_D6, 2); joga(0, D_AGNUS, 7); joga_ad(1, 0, 4);
    d = fim();
    CONFERE(d.est[0][0] == V_VALIDO && d.total[0] == 9, "A09: Agnus 7 ressuscita o anulado pela Mira (A %d)", d.total[0]);
    achado_fila(0);
    joga(0, D_FENIX, 2); joga(0, D_D6, 3); joga(0, D_D6, 5); joga_ad(1, 0, 4); joga_ad(1, 1, 5);
    d = fim();
    CONFERE(d.est[0][0] == V_VALIDO && d.total[0] == 10,
            "A09: Fenix renasce tambem da Mira copiada pelo Holografico (A %d, est %d %d %d)",
            d.total[0], d.est[0][0], d.est[0][1], d.est[0][2]);

    // A05: o Gatuno anulado pelo Cavalo de Troia no 1o roubo para de roubar.
    achado_zera(); achado_fila(0);
    joga(0, D_D6, 1); joga(0, D_D8, 1); joga(0, D_GATUNO, 6);
    joga(1, D_CAVALO, 2); joga(1, D_D8, 7);
    d = fim();
    CONFERE(d.est[0][2] == V_ANULADO && d.est[1][1] == V_VALIDO && d.total[0] == 0 && d.total[1] == 7,
            "A05: Gatuno anulado pelo Cavalo nao rouba mais (A %d, B %d, 7 de B est %d)", d.total[0], d.total[1], d.est[1][1]);

    // A06: dois Agnus com 7, o primeiro roubado pelo Caridoso: o segundo ressuscita.
    achado_zera(); achado_fila(0);
    joga(1, D_AGNUS, 7); joga(1, D_AGNUS, 7); joga(1, D_D8, 8); joga(1, D_D6, 2);
    joga(0, D_CARIDOSO, 3);
    d = fim();
    CONFERE(d.est[1][0] == V_ROUBADO && d.est[1][2] == V_VALIDO && d.est[1][3] == V_VALIDO && d.total[1] == 17,
            "A06: o 2o Agnus 7 ressuscita com o 1o roubado (B %d, est %d %d %d %d)", d.total[1],
            d.est[1][0], d.est[1][1], d.est[1][2], d.est[1][3]);

    // A08: o Carrasco que tirou 1, preso pela Ancora, fica; os outros que
    // tiraram 1 caem, e o que nao tirou 1 fica.
    achado_zera(); achado_fila(0);
    joga(0, D_CARRASCO, 1); joga(0, D_D6, 1); joga(0, D_D6, 5);
    F[0].ancora[0] = 1;
    d = fim();
    CONFERE(d.est[0][0] == V_VALIDO && d.est[0][1] == V_ANULADO && d.est[0][2] == V_VALIDO && d.total[0] == 6,
            "A08: Carrasco 1 ancorado nao anula a si mesmo (est %d %d %d, A %d)", d.est[0][0], d.est[0][1], d.est[0][2], d.total[0]);
    // O Carrasco com 1 anula todos os seus que tiraram 1, ele tambem; o 5 fica.
    achado_zera(); achado_fila(0);
    joga(0, D_CARRASCO, 1); joga(0, D_D6, 1); joga(0, D_D6, 1); joga(0, D_D6, 5);
    d = fim();
    CONFERE(d.est[0][0] == V_ANULADO && d.est[0][1] == V_ANULADO && d.est[0][2] == V_ANULADO && d.est[0][3] == V_VALIDO
            && d.total[0] == 5, "Carrasco 1: devia anular os tres 1 e deixar o 5 (est %d %d %d %d, A %d)",
            d.est[0][0], d.est[0][1], d.est[0][2], d.est[0][3], d.total[0]);

    // O Carrasco olha o numero que o dado mostra: o Digital (lance escondido
    // 1) so cai se mostrar 1; senao fica como ficaria com um d4 comum no
    // lugar do Carrasco.
    achado_zera(); achado_fila(0);
    joga(0, D_D4, 1); joga(0, D_DIGITAL, 1); joga(0, D_D6, 6);
    d = fim();
    uint8_t dig_comum = d.est[0][1];
    achado_zera(); achado_fila(0);
    joga(0, D_CARRASCO, 1); joga(0, D_DIGITAL, 1); joga(0, D_D6, 6);
    d = fim();
    CONFERE(d.est[0][0] == V_ANULADO && d.est[0][1] == (F[0].valor[1] == 1 && dig_comum == V_VALIDO ? V_ANULADO : dig_comum),
            "Carrasco 1: o Digital (mostra %d) (est %d %d, comum %d)", F[0].valor[1], d.est[0][0], d.est[0][1], dig_comum);
    // Com a Prensa, o 1 vira 3: rolou 1 mas mostra 3, entao o Carrasco nao o
    // derruba (nem a si mesmo, que tambem mostra 3).
    achado_zera(); achado_fila(0); modo = M_DESAFIO; amul[0] = AM_BIT(A_PRENSA);
    joga(0, D_D6, 1); joga(0, D_CARRASCO, 1); joga(0, D_D6, 5);
    d = fim();
    amul[0] = 0; modo = M_DOIS;
    CONFERE(F[0].valor[0] == 3 && F[0].valor[1] == 3 && d.est[0][0] == V_VALIDO && d.est[0][1] == V_VALIDO && d.est[0][2] == V_VALIDO,
            "Carrasco 1 com a Prensa: ninguem mostra 1, ninguem cai (valor %d %d, est %d %d %d)",
            F[0].valor[0], F[0].valor[1], d.est[0][0], d.est[0][1], d.est[0][2]);
    // O Carrasco com 1 antes do Gatuno derruba os 1 antes do roubo: a mira
    // do Gatuno nao pode prometer roubo nenhum.
    achado_zera(); achado_fila(0);
    joga(0, D_CARRASCO, 1); joga(0, D_GATUNO, 3);
    joga(1, D_D6, 2); joga(1, D_D6, 5);
    {
        uint8_t mira[2];
        miras_agora(mira);
        d = fim();
        CONFERE(mira[1] == 0 && d.est[1][0] == V_VALIDO && d.est[1][1] == V_VALIDO,
                "Carrasco 1 + Gatuno: sem roubo e sem mira no oponente (mira %d, est %d %d)", mira[1], d.est[1][0], d.est[1][1]);
    }

    // A10: o roubo leva o dado como ele pontua agora - com o corte do
    // Sabotador (8 -> 4) e o -1 do Vampiro (8 -> 7) ja aplicados.
    achado_zera(); achado_fila(0);
    joga(0, D_D6, 1); joga(0, D_SABOTADOR, 5); joga(0, D_GATUNO, 6);
    joga(1, D_D8, 8);
    d = fim();
    CONFERE(d.roubo_val[0] == 4 && d.total[0] == 16, "A10: Gatuno rouba o 8 cortado pelo Sabotador (roubo %d, A %d)",
            d.roubo_val[0], d.total[0]);
    achado_fila(0);
    joga(0, D_VAMPIRO, 2); joga(0, D_CARIDOSO, 3);
    joga(1, D_D8, 8);
    d = fim();
    CONFERE(d.roubo_val[0] == 7 && d.total[0] == 12, "A10: Caridoso rouba o 8 com o -1 do Vampiro (roubo %d, A %d)",
            d.roubo_val[0], d.total[0]);

    // A11: os adesivos colados na Tela em Branco agem duas vezes - a
    // Purpurina e o Holografico tambem.
    achado_zera();
    achado_peca(0, 0, D_TELA, 3, AD_PURPURINA);
    achado_fila(0); joga_ad(0, 0, 3);
    d = fim();
    int purps = 0, tela_txt = 0;
    for (int i = 0; i < n_ev; i++) if (ev_tipo_ad(i, AD_PURPURINA)) { purps++; tela_txt += !strncmp(ev[i].txt, "Tela em Branco", 14); }
    CONFERE(purps == 2 && tela_txt == 1, "A11: Purpurina na Tela age duas vezes (%d eventos, %d da Tela)", purps, tela_txt);
    achado_zera();
    achado_peca(0, 0, D_D6, 2, AD_CONFETE);
    achado_peca(0, 1, D_TELA, 3, AD_HOLOGRAFICO);
    achado_fila(0); joga_ad(0, 0, 2); joga_ad(0, 1, 3);
    d = fim();
    int copias = 0;
    tela_txt = 0;
    for (int i = 0; i < n_ev; i++)
        if (ev_tipo_ad(i, AD_CONFETE) && ev[i].copia) { copias++; tela_txt += !strncmp(ev[i].txt, "Tela em Branco", 14); }
    CONFERE(copias == 2 && tela_txt == 1 && d.semente[0] == 12,
            "A11: Holografico na Tela copia duas vezes (%d copias, %d da Tela, semente %d)", copias, tela_txt, d.semente[0]);

    // A12: o Holografico que copia a Corrente paga o que ela pagou (1 elo, +3),
    // nao a conta do ultimo dado com adesivo (2 elos).
    achado_zera();
    achado_peca(0, 0, D_D6, 1, AD_HOLOGRAFICO);
    achado_peca(0, 1, D_D6, 2, AD_CORRENTE);
    achado_peca(0, 2, D_D6, 3, AD_CONFETE);
    achado_fila(0); joga_ad(0, 0, 1); joga_ad(0, 1, 2); joga_ad(0, 2, 3);
    d = fim();
    int copia_corr = -1;
    for (int i = 0; i < n_ev; i++) if (ev_tipo_ad(i, AD_CORRENTE) && ev[i].copia) copia_corr = ev[i].valor;
    CONFERE(copia_corr == CORRENTE_CADA && d.semente[0] == 3 + 4 + 3 + 4,
            "A12: Holografico copia a Corrente pelo que ela pagou (copia %d, semente %d)", copia_corr, d.semente[0]);

    // A14: o roubo contra o dado com a capa do Impermeavel fracassa (bate na
    // bolha), e o Seguranca nao vai no lugar.
    achado_zera();
    J[1].n_col = 2;
    J[1].col[0] = (peca_t){ .tipo = D_D6 }; ad_cola(&J[1].col[0], 1, AD_IMPERMEAVEL);
    J[1].col[1] = (peca_t){ .tipo = D_SEGURANCA };
    achado_fila(0);
    joga(0, D_CARIDOSO, 3);
    joga_ad(1, 0, 1); joga_ad(1, 1, 3);
    d = fim();
    int bolhas = 0;
    for (int i = 0; i < n_ev; i++) bolhas += ev[i].bloqueado != 0;
    CONFERE(d.est[1][0] == V_VALIDO && d.est[1][1] == V_VALIDO && d.roubo_val[0] == 0 && bolhas == 1,
            "A14: roubo contra a capa fracassa (est %d %d, roubo %d, %d bolhas)", d.est[1][0], d.est[1][1], d.roubo_val[0], bolhas);

    // A15: o Seguranca preso pela Ancora leva o golpe no lugar e segura: nao
    // cai nem e roubado (o aviso "protegido"), e o outro dado fica a salvo.
    achado_zera(); achado_fila(0);
    joga(1, D_D6, 2); joga(1, D_SEGURANCA, 3); F[1].ancora[1] = 1;
    joga(0, D_CARRASCO, 4);
    d = fim();
    int segura = 0;
    for (int i = 0; i < n_ev; i++) segura += ev[i].alvo_j == 1 && (ev[i].bloqueado >> 1 & 1);
    CONFERE(d.est[1][0] == V_VALIDO && d.est[1][1] == V_VALIDO && segura == 1,
            "A15: Seguranca ancorado segura o Carrasco (est %d %d, %d avisos)", d.est[1][0], d.est[1][1], segura);
    achado_fila(0);
    joga(1, D_D6, 2); joga(1, D_SEGURANCA, 3); F[1].ancora[1] = 1;
    joga(0, D_CARIDOSO, 3);
    d = fim();
    CONFERE(d.est[1][0] == V_VALIDO && d.est[1][1] == V_VALIDO && d.roubo_val[0] == 0,
            "A15: Seguranca ancorado segura o roubo (est %d %d, roubo %d)", d.est[1][0], d.est[1][1], d.roubo_val[0]);

    // A16: o Holografico carimbado copia o Bilhete: a 1a copia e a 2a (a do
    // Carimbo) sobem um degrau cada, como os Bilhetes se somam. Confete 4 e as
    // duas copias dele pelo Holografico: 12; Bilhete, copia e copia carimbada
    // somam 12 cada: 48 (com os Bilhetes dobrando o ja dobrado, 72).
    achado_zera();
    achado_peca(0, 0, D_D6, 1, AD_CONFETE);
    achado_peca(0, 1, D_D6, 2, AD_BILHETE);
    achado_peca(0, 2, D_D6, 3, AD_CARIMBO);
    achado_peca(0, 3, D_D6, 4, AD_HOLOGRAFICO);
    achado_fila(0); joga_ad(0, 0, 1); joga_ad(0, 1, 2); joga_ad(0, 2, 3); joga_ad(0, 3, 4);
    d = fim();
    CONFERE(d.semente[0] == 48, "A16: Holografico carimbado copiando o Bilhete (semente %d, esperado 48)", d.semente[0]);
    {   // o aviso mais comprido do Bilhete vai inteiro, com o "(fica x4)" no fim
        bool achou = false;
        for (int i = 0; i < n_ev; i++)
            achou |= strstr(ev[i].txt, "Carimbo » Holográfico, como Bilhete: bônus em dobro, +12 (fica x4)") != NULL;
        CONFERE(achou, "A16: o aviso do Holografico carimbado devia terminar em (fica x4)");
    }

    // A Tela com Holografico copiando o Eletronico e o Lenticular: o prefixo
    // comprido e o "(fica x5)" cabem no aviso.
    achado_zera();
    achado_peca(0, 0, D_D20, 3, AD_ELETRONICO);
    achado_peca(0, 1, D_TELA, 4, AD_HOLOGRAFICO);
    achado_peca(0, 2, D_D20, 19, AD_LENTICULAR);
    achado_fila(0); joga_ad(0, 0, 3); joga_ad(0, 1, 4); joga_ad(0, 2, 19); joga(1, D_D4, 3);
    d = fim();
    {
        int n = 0;
        for (int i = 0; i < n_ev; i++)
            n += strstr(ev[i].txt, "Tela em Branco » Holográfico, como ") && strstr(ev[i].txt, ": x3 no 4 (fica x") != NULL;
        CONFERE(n == 2, "Tela + Holografico: os dois avisos com (fica xN) inteiros, achou %d", n);
    }

    // Quatro multiplicadores do fim no mesmo aviso (Dobro, Fartura, Piramide,
    // Abre-Alas) com o Eletronico: o aviso fecha o parentese.
    achado_zera(); modo = M_DESAFIO; amul[0] = AM_BIT(A_ABRE_ALAS) | AM_BIT(A_PIRAMIDE);
    achado_peca(0, 0, D_D4, 2, AD_ELETRONICO);
    achado_peca(0, 1, D_DOBRO, 3, 0);
    achado_peca(0, 2, D_D4, 3, 0);
    achado_peca(0, 3, D_FARTURA, 4, 0);
    achado_fila(0); joga_ad(0, 0, 2); joga_ad(0, 1, 3); joga_ad(0, 2, 3); joga_ad(0, 3, 4); joga(1, D_D4, 3);
    d = fim();
    {
        const char *t = NULL;
        for (int i = 0; i < n_ev; i++) if (ev[i].tipo == EV_MULT) t = ev[i].txt;
        CONFERE(t && t[strlen(t) - 1] == ')' && strstr(t, " vira "), "quatro multiplicadores: aviso %s", t ? t : "(nenhum)");
    }
    // Seis dados com multiplicadores diferentes: o "(o 1 fica x4, ...)" nao
    // cabe; o aviso sai sem ele, nunca pela metade (fim() confere).
    achado_zera(); modo = M_DESAFIO; amul[0] = AM_BIT(A_PIRAMIDE);
    achado_peca(0, 0, D_DOBRO, 1, 0);
    {
        static const int v[5] = { 1, 2, 3, 4, 4 };
        for (int i = 0; i < 5; i++) achado_peca(0, i + 1, D_D4, v[i], AD_ELETRONICO);
        achado_fila(0); joga_ad(0, 0, 1);
        for (int i = 0; i < 5; i++) joga_ad(0, i + 1, v[i]);
        joga(1, D_D4, 3);
        d = fim();
        int n = 0;
        for (int i = 0; i < n_ev; i++) n += ev[i].tipo == EV_MULT;
        CONFERE(n == 1, "seis dados multiplicados: um aviso do fim, achou %d", n);
    }
    // Oito multiplicadores: os nomes que nao cabem viram "e mais N" e o aviso
    // termina no numero.
    achado_zera(); modo = M_DESAFIO; amul[0] = AM_BIT(A_PIRAMIDE) | AM_BIT(A_ABRE_ALAS);
    J[0].perdeu_ultima = true; fichas_ini[0] = 10;
    {
        static const int t[6] = { D_DOBRO, D_FARTURA, D_AZARAO, D_ESPERANCA, D_PATINHOS, D_PISCA }, x[6] = { 1, 2, 2, 3, 3, 4 };
        for (int i = 0; i < 6; i++) achado_peca(0, i, t[i], x[i], 0);
        achado_fila(0);
        for (int i = 0; i < 6; i++) { joga_ad(0, i, x[i]); F[0].fixo[i] = t[i] == D_PATINHOS ? 2 : 0; }
        joga(1, D_D4, 3);
        d = fim();
        const char *e = NULL;
        for (int i = 0; i < n_ev; i++) if (ev[i].tipo == EV_MULT) e = ev[i].txt;
        CONFERE(e && strstr(e, " e mais "), "oito multiplicadores: o aviso devia dizer 'e mais': %s", e ? e : "(nenhum)");
    }
    fichas_ini[0] = 0;
    amul[0] = 0; modo = M_DOIS;
    // O Oculto escondido corta a sequencia: o dado logo depois dele nao
    // compara com ninguem (o print do Ilusionista: d4 3, Oculto, Teimoso 1,
    // d6 3 - antes o Teimoso anulava o d4 e ele voltava no fim). No fim o
    // Oculto mostra o 5 e o Teimoso, que nunca cai, anula o Oculto.
    achado_zera();
    achado_peca(1, 0, D_COPIADOR, 3, 0);
    achado_peca(1, 1, D_OCULTO, 5, 0);
    achado_peca(1, 2, D_TEIMOSO, 1, 0);
    achado_peca(1, 3, D_D6, 3, 0);
    achado_fila(1);
    joga_ad(1, 0, 3);
    joga_espera(1, 1, 5);
    joga_ad(1, 2, 1);
    CONFERE(F[1].est[0] == V_VALIDO && F[1].est[1] == V_ESPERA && F[1].est[2] == V_VALIDO,
            "Oculto escondido: o Teimoso depois dele nao anula o d4 de antes (est %d %d %d)", F[1].est[0], F[1].est[1], F[1].est[2]);
    joga_ad(1, 3, 3);
    CONFERE(F[1].pontos == 3 + 1 + 3, "Oculto escondido: placar parcial 7, deu %d", F[1].pontos);
    joga(0, D_D4, 3);
    d = fim();
    CONFERE(d.total[1] == 11 && d.est[1][0] == V_VALIDO && d.est[1][1] == V_ANULADO && d.est[1][2] == V_VALIDO,
            "Oculto no fim: o 5 aparece e o Teimoso o anula (total %d, est %d %d %d)", d.total[1], d.est[1][0], d.est[1][1], d.est[1][2]);
    // O aviso do dado logo depois do Oculto escondido diz que ele compara no fim.
    achado_zera();
    achado_peca(1, 0, D_D6, 4, 0);
    achado_peca(1, 1, D_OCULTO, 2, 0);
    achado_peca(1, 2, D_D6, 3, 0);
    achado_fila(1);
    joga_ad(1, 0, 4);
    joga_espera(1, 1, 2);
    joga_ad(1, 2, 3);
    CONFERE(F[1].est[0] == V_VALIDO && F[1].est[2] == V_VALIDO && strstr(veredito, "o Oculto pode mudar isso no fim"),
            "depois do Oculto: o 3 nao derruba o 4 e o aviso diz que compara no fim (%s; est %d %d %d)", veredito, F[1].est[0], F[1].est[1], F[1].est[2]);
    // Com uma Ponte entre o Oculto e o dado, o aviso ainda fala do Oculto (a
    // regra pula a Ponte); e a Ponte logo depois dele fica com o aviso dela.
    achado_zera();
    achado_peca(1, 0, D_D6, 4, 0);
    achado_peca(1, 1, D_OCULTO, 6, 0);
    achado_peca(1, 2, D_PONTE, 1, 0);
    achado_peca(1, 3, D_D6, 3, 0);
    achado_fila(1);
    joga_ad(1, 0, 4);
    joga_espera(1, 1, 6);
    joga_ad(1, 2, 1);
    CONFERE(!strstr(veredito, "pode mudar"), "a Ponte logo depois do Oculto nao diz que o Oculto a muda (%s)", veredito);
    joga_ad(1, 3, 3);
    CONFERE(strstr(veredito, "o Oculto pode mudar isso no fim") != NULL, "Ponte entre o Oculto e o 3: o aviso fala do Oculto (%s)", veredito);
    // A Sanguessuga logo depois do Oculto escondido nao suga o dado de antes
    // dele; no fim suga o Oculto.
    achado_zera();
    achado_peca(1, 0, D_D6, 5, 0);
    achado_peca(1, 1, D_OCULTO, 6, 0);
    achado_peca(1, 2, D_SANGUESSUGA, 3, 0);
    achado_fila(1);
    joga_ad(1, 0, 5);
    joga_espera(1, 1, 6);
    joga_ad(1, 2, 3);
    CONFERE(F[1].est[0] == V_VALIDO && F[1].est[2] == V_VALIDO, "Sanguessuga depois do Oculto: nao suga o 5 de antes (est %d %d)", F[1].est[0], F[1].est[2]);
    joga(0, D_D4, 3);
    d = fim();
    CONFERE(d.est[1][0] == V_VALIDO && d.est[1][1] == V_ANULADO && d.est[1][2] == V_VALIDO,
            "Sanguessuga depois do Oculto: no fim suga o Oculto (est %d %d %d)", d.est[1][0], d.est[1][1], d.est[1][2]);
    // O Carrossel girando tambem corta: o 2 depois dele nao derruba o 5.
    achado_zera();
    achado_peca(1, 0, D_D6, 5, 0);
    achado_peca(1, 1, D_CARROSSEL, 1, 0);
    achado_peca(1, 2, D_D6, 2, 0);
    achado_fila(1);
    joga_ad(1, 0, 5);
    joga_espera(1, 1, 1);
    CONFERE(F[1].gira[1] && F[1].est[1] == V_ESPERA, "o Carrossel lancado gira fora da sequencia");
    joga_ad(1, 2, 2);
    CONFERE(F[1].est[0] == V_VALIDO && F[1].est[2] == V_VALIDO, "Carrossel girando: o 2 depois dele nao derruba o 5 (est %d %d)", F[1].est[0], F[1].est[2]);
    // Anulado depois do Oculto, mas so de jeito provisorio: a mesa o mostra
    // com "?" e nao com o X (anulados_incertos). O exemplo do Ilusionista:
    // Oculto, 2, 1 - o 1 derruba o 2. O 2 cai de qualquer jeito (pelo 1, ou
    // no fim pelo Oculto maior que ele); o 1 volta a valer se o Oculto
    // mostrar 3 ou mais.
    achado_zera();
    achado_peca(1, 0, D_OCULTO, 5, 0);
    achado_peca(1, 1, D_D6, 2, 0);
    achado_peca(1, 2, D_D6, 1, 0);
    achado_fila(1);
    joga_espera(1, 0, 5);
    joga_ad(1, 1, 2);
    joga_ad(1, 2, 1);
    {
        fila_t antes[2];
        memcpy(antes, F, sizeof F);
        char ver0[sizeof veredito];
        memcpy(ver0, veredito, sizeof ver0);
        uint8_t inc = anulados_incertos(1);
        CONFERE(F[1].est[1] == V_ANULADO && F[1].est[2] == V_ANULADO && inc == (1 << 2),
                "Oculto, 2, 1: so o 1 fica com '?' (o 2 cai de qualquer jeito) (incertos 0x%02x, est %d %d)", inc, F[1].est[1], F[1].est[2]);
        CONFERE(!memcmp(antes, F, sizeof F) && !strcmp(ver0, veredito), "anulados_incertos devolve a mesa e o aviso como estavam");
        veredito_incerto(1);
        CONFERE(strstr(veredito, "anulou o 2; o 1 espera o Oculto") && anulou_a == 1 && anulou_b == -1 && ver_tipo == 1,
                "Oculto, 2, 1: o aviso diz que o 1 espera o Oculto (%s; anulou %d %d, tipo %d)", veredito, anulou_a, anulou_b, ver_tipo);
    }
    joga(0, D_D4, 3);
    d = fim();
    CONFERE(d.est[1][0] == V_ANULADO && d.est[1][1] == V_ANULADO && d.est[1][2] == V_VALIDO,
            "Oculto 5, 2, 1: no fim o 2 cai no Oculto e o 1 volta a valer (est %d %d %d)", d.est[1][0], d.est[1][1], d.est[1][2]);
    // A Sentinela depois do Oculto cai sozinha protegendo o 4: com o Oculto
    // maior que o 4, no fim ela vale. Nada anulado de vez: aviso sem X nem
    // som de anulado (tipo 5).
    achado_zera();
    achado_peca(1, 0, D_OCULTO, 6, 0);
    achado_peca(1, 1, D_D6, 4, 0);
    achado_peca(1, 2, D_SENTINELA, 2, 0);
    achado_fila(1);
    joga_espera(1, 0, 6);
    joga_ad(1, 1, 4);
    joga_ad(1, 2, 2);
    {
        uint8_t inc = anulados_incertos(1);
        CONFERE(F[1].est[2] == V_ANULADO && inc == (1 << 2), "Sentinela depois do Oculto: fica com '?' (incertos 0x%02x, est %d)", inc, F[1].est[2]);
        veredito_incerto(1);
        CONFERE(ver_tipo == 5 && strstr(veredito, "o 2 espera o Oculto") && anulou_b == -1,
                "Sentinela depois do Oculto: o aviso diz que ela espera (%s; tipo %d)", veredito, ver_tipo);
    }
    // O Egoista depois do Oculto anula de vez: nada de "?".
    achado_zera();
    achado_peca(1, 0, D_OCULTO, 6, 0);
    achado_peca(1, 1, D_D6, 5, 0);
    achado_peca(1, 2, D_EGOISTA, 3, 0);
    achado_fila(1);
    joga_espera(1, 0, 6);
    joga_ad(1, 1, 5);
    joga_ad(1, 2, 3);
    {
        char ver0[sizeof veredito];
        memcpy(ver0, veredito, sizeof ver0);
        uint8_t inc = anulados_incertos(1);
        veredito_incerto(1);
        CONFERE(F[1].est[1] == V_ANULADO && inc == 0 && !strcmp(ver0, veredito),
                "Egoista depois do Oculto: o 5 cai de vez, sem '?' (incertos 0x%02x, %s)", inc, veredito);
    }
    // A Ficha Coringa sem nada para virar (o oponente sem valido): ela cai
    // sozinha e o de depois compara com o de antes dela. 4, Ficha, 3, 2: o 2
    // volta a valer - fica com "?".
    achado_zera();
    achado_peca(1, 0, D_D6, 1, 0); achado_peca(1, 1, D_FICHA_CORINGA, 1, 0);
    achado_peca(1, 2, D_D6, 1, 0); achado_peca(1, 3, D_D6, 1, 0);
    achado_fila(1);
    joga_ad(1, 0, 4); joga_espera(1, 1, 1); joga_ad(1, 2, 3); joga_ad(1, 3, 2);
    CONFERE(anulados_incertos(1) >> 3 & 1, "Ficha sem nada para virar: o 2 depois do 3 fica com '?' (incertos 0x%02x)", anulados_incertos(1));
    joga(0, D_D6, 5); joga(0, D_D6, 3);
    d = fim();
    CONFERE(d.est[1][3] == V_VALIDO, "Ficha sem nada para virar: no fim o 2 vale (est %d)", d.est[1][3]);
    // O adesivo do lado do Oculto: o "?" nao pode depender do que ele tirou
    // (Transparente no lado 3: com 3 ou com 6, a mesma resposta).
    {
        uint8_t r[2];
        for (int q = 0; q < 2; q++) {
            achado_zera();
            achado_peca(1, 0, D_OCULTO, 3, AD_TRANSPARENTE); achado_peca(1, 1, D_D6, 1, 0); achado_peca(1, 2, D_D6, 1, 0);
            achado_fila(1);
            joga_espera(1, 0, q ? 6 : 3); joga_ad(1, 1, 5); joga_ad(1, 2, 4);
            r[q] = anulados_incertos(1);
        }
        CONFERE(r[0] == r[1] && r[0] == (1 << 2), "Oculto com Transparente: o '?' nao depende do que ele tirou (0x%02x com 3, 0x%02x com 6)", r[0], r[1]);
    }
    // Impermeavel no 8 do Oculto: 7, 4 depois dele - o 4 nao volta com
    // nenhum lado de verdade (com o 8, a bolha segura o Oculto e o 7 cai).
    achado_zera();
    achado_peca(1, 0, D_OCULTO, 8, AD_IMPERMEAVEL); achado_peca(1, 1, D_D8, 1, 0); achado_peca(1, 2, D_D6, 1, 0);
    achado_fila(1);
    joga_espera(1, 0, 2); joga_ad(1, 1, 7); joga_ad(1, 2, 4);
    {
        int volta = 0;
        fila_t g[2];
        memcpy(g, F, sizeof F);
        for (int v = 1; v <= 8; v++) {
            F[1].escondido[0] = false; F[1].valor[0] = F[1].cru[0] = v; F[1].lado[0] = (uint8_t)v;
            refaz_sequencia(1, 3);
            volta |= F[1].est[2] == V_VALIDO;
            memcpy(F, g, sizeof F);
        }
        CONFERE(((anulados_incertos(1) >> 2) & 1) == volta, "Impermeavel no Oculto: '?' no 4 so se ele volta (incertos 0x%02x, volta %d)", anulados_incertos(1), volta);
    }
    // O Calibre antes do Oculto so soma ate o maior lado: d8 vai de 2 a 8.
    // Calibre 1, Oculto, 8, 5: o 5 nao volta com nenhum desses.
    achado_zera();
    achado_peca(1, 0, D_CALIBRE, 1, 0); achado_peca(1, 1, D_OCULTO, 1, 0); achado_peca(1, 2, D_D8, 1, 0); achado_peca(1, 3, D_D6, 1, 0);
    achado_fila(1);
    joga_ad(1, 0, 1); joga_ad_com(1, 1, 4, sempre_dois); joga_ad(1, 2, 8); joga_ad(1, 3, 5);
    CONFERE(F[1].escondido[1] && F[1].est[3] == V_ANULADO && !(anulados_incertos(1) >> 3 & 1),
            "Calibre antes do Oculto: o 5 cai de vez, sem '?' (incertos 0x%02x, est %d)", anulados_incertos(1), F[1].est[3]);
    // A Rede com dados ainda por lancar: parando agora, ela segura o de antes
    // do ultimo lancado. Oculto 4, 6, 3 (um por lancar): o 6 pode voltar.
    achado_zera();
    amul[1] = AM_BIT(A_REDE); modo = M_DESAFIO;
    achado_peca(1, 0, D_OCULTO, 1, 0); achado_peca(1, 1, D_D6, 1, 0); achado_peca(1, 2, D_D6, 1, 0); achado_peca(1, 3, D_D6, 1, 0);
    achado_fila(1);
    joga_espera(1, 0, 4); joga_ad(1, 1, 6);
    F[1].idx[2] = 2; F[1].tipo[2] = D_D6; F[1].cru[2] = F[1].valor[2] = 3; F[1].lado[2] = 3; F[1].lancados = 3; F[1].n = 4;
    F[1].idx[3] = 3; F[1].tipo[3] = D_D6;
    aplica_regra(1, 2);
    CONFERE(F[1].est[1] == V_ANULADO && (anulados_incertos(1) >> 1 & 1), "Rede com um por lancar: o 6 fica com '?' (est %d, incertos 0x%02x)",
            F[1].est[1], anulados_incertos(1));
    amul[1] = 0; modo = M_DOIS;
    // No fim da rodada, o "?" segue ate o Oculto mostrar (vis_incerto), e
    // sai quando o evento dele refaz a sequencia.
    achado_zera();
    achado_peca(1, 0, D_OCULTO, 5, 0); achado_peca(1, 1, D_D6, 2, 0); achado_peca(1, 2, D_D6, 1, 0);
    achado_fila(1);
    joga_espera(1, 0, 5); joga_ad(1, 1, 2); joga_ad(1, 2, 1);
    joga(0, D_D4, 3);
    desfecho();
    {
        int rv = -1;
        for (int i = 0; i < n_ev; i++) if (ev[i].tipo == EV_REVELA && ev[i].de_j == 1) rv = i;
        CONFERE(fase == F_EFEITOS && vis_est[1][2] == V_ANULADO && (vis_incerto[1] >> 2 & 1) && rv >= 0,
                "no comeco do fim o 1 segue com '?' (fase %d, vis_est %d, vis_incerto 0x%02x, revela %d)", fase, vis_est[1][2], vis_incerto[1], rv);
        if (rv >= 0) aplica_evento(rv);
        CONFERE(vis_incerto[1] == 0 && vis_est[1][2] == V_VALIDO, "o Oculto mostrou: o '?' sai e o 1 vale (vis_incerto 0x%02x, vis_est %d)",
                vis_incerto[1], vis_est[1][2]);
        fase = F_JOGA; n_ev = ev_i = 0;
    }
    // O Oculto (d8) nao mostra 10: o 5 depois do 10 so voltaria com um Oculto
    // maior que 10, entao cai de vez.
    achado_zera();
    achado_peca(1, 0, D_OCULTO, 1, 0);
    achado_peca(1, 1, D_D12, 10, 0);
    achado_peca(1, 2, D_D6, 5, 0);
    achado_fila(1);
    joga_espera(1, 0, 1);
    joga_ad(1, 1, 10);
    joga_ad(1, 2, 5);
    CONFERE(F[1].est[2] == V_ANULADO && anulados_incertos(1) == 0,
            "Oculto d8, 10, 5: o 5 so voltaria com o Oculto acima de 10 - cai de vez (incertos 0x%02x)", anulados_incertos(1));
    // Rodada grande tambem pelos adesivos: o Holografico copiando dois
    // Eletronicos poe um dado em x3 (sem multiplicador do fim). Um
    // Eletronico so (x2) nao comemora.
    achado_zera();
    achado_peca(0, 0, D_D6, 2, AD_ELETRONICO);
    achado_peca(0, 1, D_D6, 5, AD_HOLOGRAFICO);
    achado_peca(0, 2, D_D6, 4, AD_ELETRONICO);
    achado_fila(0); joga_ad(0, 0, 2); joga_ad(0, 2, 4); joga_ad(0, 1, 5); joga(1, D_D4, 3);
    d = fim();
    {
        bool grande = false, mult_fim = false;
        int x3 = 0;
        for (int k = 0; k < N_FILA; k++) x3 += d.mult[0][k] >= 3;
        for (int i = 0; i < n_ev; i++) { grande |= evento_grande(&ev[i]); mult_fim |= ev[i].tipo == EV_MULT; }
        CONFERE(x3 == 1 && !mult_fim && grande, "Holografico + dois Eletronicos: um dado x3 so por adesivo devia comemorar (x3: %d, aviso do fim: %d, grande: %d)",
                x3, mult_fim, grande);
    }
    achado_zera();
    achado_peca(0, 0, D_D6, 2, AD_ELETRONICO);
    achado_fila(0); joga_ad(0, 0, 2); joga(1, D_D4, 1);
    d = fim();
    {
        bool grande = false;
        for (int i = 0; i < n_ev; i++) grande |= evento_grande(&ev[i]);
        CONFERE(!grande && d.mult[0][0] == 2, "um Eletronico so (x2) nao e rodada grande (x%d)", d.mult[0][0]);
    }

    // A segunda comemoracao do mesmo dado na rodada e maior (a mesa para mais
    // tempo); outro dado chegando a x3 comemora do tamanho normal.
    {
        bool toff = tremor_off;
        tremor_off = false;
        memset(festejou, 0, sizeof festejou);
        evento_t e1 = { .tipo = EV_MULT, .de_j = 0, .mascara = 1u << 1 };
        e1.por_dado[1] = 3;
        t_congela = 0; golpe_evento(&e1);
        float p1 = t_congela;
        t_congela = 0; e1.por_dado[1] = 4; golpe_evento(&e1);
        float p2 = t_congela;
        evento_t e2 = { .tipo = EV_MULT, .de_j = 0, .mascara = 1u << 1 | 1u << 2 };
        e2.por_dado[1] = 2; e2.por_dado[2] = 3;
        t_congela = 0; golpe_evento(&e2);
        float p3 = t_congela;
        CONFERE(p1 > 0 && p2 > p1 * 1.5f && fabsf(p3 - p1) < 1e-6f,
                "comemoracao: a segunda do mesmo dado maior, a de outro dado normal (%.3f %.3f %.3f)", p1, p2, p3);
        t_congela = 0; congela_j = -1; t_tremor = 0; t_onda = -1;
        memset(festejou, 0, sizeof festejou);
        tremor_off = toff;
    }

    // A17: o Holografico num dado anulado que copia um Fragil nao quebra o proprio dado.
    achado_zera();
    achado_peca(0, 0, D_D6, 3, AD_FRAGIL);
    achado_peca(0, 1, D_D6, 5, AD_HOLOGRAFICO);
    achado_fila(0); joga_ad(0, 0, 3); joga_ad(0, 1, 5);
    joga(1, D_CARRASCO, 4);
    d = fim();
    CONFERE(d.est[0][1] == V_ANULADO && !(d.fragil[0] >> 1 & 1), "A17: a copia do Fragil nao quebra o dado do Holografico (fragil 0x%02x)", d.fragil[0]);

    // A18: o Vampiro so tira de quem pontua mais que 0 (o Trevo sem o 4 fica em 0).
    achado_zera(); achado_fila(0);
    joga(0, D_VAMPIRO, 2);
    joga(1, D_TREVO, 2); joga(1, D_D6, 5);
    d = fim();
    CONFERE(d.total[1] == 4 && d.bonus[1][0] == 0, "A18: Vampiro nao deixa o Trevo em -1 (B %d, bonus do Trevo %d)", d.total[1], d.bonus[1][0]);
    achado_fila(0);
    joga(0, D_VAMPIRO, 2);
    joga(1, D_TREVO, 2);
    d = fim();
    CONFERE(d.bruto[1] == 0 && d.atacados[1] == 0, "A18: Vampiro sem ninguem para morder nao ataca (bruto %d, atacados %d)", d.bruto[1], d.atacados[1]);

    // A20: o Sabotador e o Ranzinza cortam o de maior numero entre os que pontuam.
    achado_zera(); achado_fila(0);
    joga(0, D_SABOTADOR, 5);
    joga(1, D_D4, 2); joga(1, D_TREVO, 3);
    d = fim();
    CONFERE(d.total[1] == 1 && d.atacados[1] == 1, "A20: Sabotador corta o D4 2, nao o Trevo 3 que pontua 0 (B %d, atacados %d)", d.total[1], d.atacados[1]);
    achado_zera(); achado_fila(0);
    modo = M_DESAFIO; reg_op = REG_RANZINZA; rodada = 5;
    joga(0, D_D4, 2); joga(0, D_TREVO, 3);
    joga(1, D_D6, 1);
    d = fim();
    CONFERE(d.total[0] == 1, "A20: Ranzinza corta o D4 2, nao o Trevo 3 (A %d)", d.total[0]);
    modo = M_DOIS; reg_op = 0; rodada = 1;

    // A21: o Porta-Retrato nao repete a Sujeira (o barro do oponente nao e adesivo seu).
    achado_zera();
    achado_peca(0, 0, D_RETRATO, 2, AD_SUJEIRA);
    achado_fila(0);
    joga(0, D_D6, 1); joga_ad(0, 0, 2);
    d = fim();
    CONFERE(d.delta[0] == -2 && d.atacados[0] == 1 && d.ad_agiram[0] == 0,
            "A21: Porta-Retrato na Sujeira cobra o -2 uma vez (delta %d, atacados %d, agiram %d)", d.delta[0], d.atacados[0], d.ad_agiram[0]);

    // A22 (regra do dono, v1.31): o alvo que ja caiu no contra-ataque nao e
    // anulado de novo - o golpe procura outro alvo pela mesma regra (o Laser,
    // o novo ultimo valido de B: o Ourico). Sem outro, se perde e conta 1 tentativa.
    achado_zera();
    achado_peca(0, 0, D_LASER, 0, 0);
    achado_peca(0, 1, D_D6, 6, AD_RATOEIRA);
    achado_fila(0);
    joga_ad(0, 0, 5); joga_ad(0, 1, 6);
    joga(1, D_OURICO, 2); joga(1, D_CARRASCO, 4);
    d = fim();
    {
        int anula_b = 0, rato = 0, laser_ourico = 0;
        for (int e = 0; e < n_ev; e++) {
            if (ev[e].tipo == EV_ANULA && ev[e].alvo_j == 1) anula_b++;
            if (ev[e].tipo == EV_ANULA && ev[e].alvo_j == 1 && ev[e].alvo_k == 0 && strstr(ev[e].txt, "Laser anula o 2")) laser_ourico++;
            if (ev[e].tipo == EV_ADESIVO && ev[e].ad == AD_RATOEIRA && ev[e].alvo_j == 1) rato++;
        }
        CONFERE(rato == 1 && anula_b == 1 && laser_ourico == 1 && d.atacados[1] == 2 && d.est[1][1] == V_ANULADO && d.est[1][0] == V_ANULADO,
                "A22: o Laser, com o Carrasco ja caido, anula o novo ultimo (ratoeira %d, anula %d, ourico %d, atacados %d)",
                rato, anula_b, laser_ourico, d.atacados[1]);
    }
    achado_zera();
    achado_peca(0, 0, D_LASER, 0, 0);
    achado_peca(0, 1, D_D6, 6, AD_RATOEIRA);
    achado_fila(0);
    joga_ad(0, 0, 5); joga_ad(0, 1, 6);
    joga(1, D_CARRASCO, 4);
    d = fim();
    {
        int anula_b = 0;
        for (int e = 0; e < n_ev; e++) anula_b += ev[e].tipo == EV_ANULA && ev[e].alvo_j == 1;
        CONFERE(anula_b == 0 && d.atacados[1] == 2 && d.est[1][0] == V_ANULADO,
                "A22: sem outro alvo, o golpe do Laser se perde e conta (anula %d, atacados %d)", anula_b, d.atacados[1]);
    }

    // A23: a Casca de Banana conta ataque para o Ourico tambem na previa.
    achado_zera();
    achado_peca(1, 0, D_D6, 3, AD_CASCA);
    achado_fila(0);
    joga(0, D_D4, 1); joga(0, D_D4, 2); joga(0, D_D4, 3); joga(0, D_D6, 4);
    joga_ad(1, 0, 3);
    {
        desfecho_t pv;
        calcula_desfecho(&pv, false);
        d = fim();
        CONFERE(pv.atacados[0] == 1 && d.atacados[0] == 1, "A23: a Casca conta 1 ataque na previa e no fim (previa %d, fim %d)", pv.atacados[0], d.atacados[0]);
    }

    // A24: a Autofagia so fica armada (e com mira) quando pode comer: bolsa com 8 dados em jogo.
    achado_zera(); achado_fila(0);
    joga(0, D_D6, 1); joga(0, D_AUTOFAGIA, 3);
    {
        uint8_t mira[2] = { 0, 0 };
        miras_agora(mira);
        CONFERE(poder_armado(0, 1) == 0 && mira[0] == 0, "A24: Autofagia sem bolsa de 8 nao arma (armado %d, mira %02x)", poder_armado(0, 1), mira[0]);
    }
    achado_zera();
    achado_peca(0, 0, D_AUTOFAGIA, 0, 0);
    for (int i = 1; i < 8; i++) achado_peca(0, i, D_D6, 0, 0);
    achado_fila(0);
    joga_ad(0, 1, 1); joga_ad(0, 0, 3);
    {
        uint8_t mira[2] = { 0, 0 };
        miras_agora(mira);
        CONFERE(poder_armado(0, 1) == 2 && mira[0] == 1, "A24: Autofagia com bolsa de 8 arma e mira o 1 (armado %d, mira %02x)", poder_armado(0, 1), mira[0]);
    }

    // A25: o sorteio do pouso (Barro, Massinha, Infectado, Xerox) nao cai em dado comido pela Autofagia.
    achado_zera();
    achado_peca(0, 0, D_D6, 0, 0);
    achado_peca(0, 1, D_D6, 0, 0);
    achado_peca(0, 2, D_D6, 0, 0);
    J[0].onde[1] = COMIDO;
    achado_fila(0);
    {
        int no_comido = 0, nenhum = 0;
        for (uint32_t h = 0; h < 300; h++) {
            int i = pega_dado(0, h * 2654435761u + 7);
            no_comido += i == 1;
            nenhum += i < 0;
        }
        CONFERE(no_comido == 0 && nenhum == 0, "A25: o sorteio do pouso pula o dado comido (caiu nele %d vezes, em nenhum %d)", no_comido, nenhum);
    }

    // A26: a Mira copiada pelo Papagaio, contra a capa, sai com o texto do Papagaio.
    achado_zera();
    achado_peca(0, 0, D_D6, 2, AD_MIRA);
    achado_peca(1, 0, D_D6, 5, AD_IMPERMEAVEL);
    achado_fila(0);
    joga_ad(0, 0, 2); joga(0, D_PAPAGAIO, 3); joga_ad(1, 0, 5);
    d = fim();
    {
        int papagaio = 0, holo = 0;
        for (int e = 0; e < n_ev; e++) {
            papagaio += strstr(ev[e].txt, "Papagaio, como Mira") != NULL;
            holo += strstr(ev[e].txt, "Holográfico") != NULL;
        }
        CONFERE(papagaio == 1 && holo == 0, "A26: Mira do Papagaio na capa diz Papagaio (papagaio %d, holografico %d)", papagaio, holo);
    }

    // A27: a Couraca so acende quando ha roubo armado (o Caridoso com 1 nao rouba).
    achado_zera(); modo = M_DESAFIO; amul[1] = AM_BIT(A_COURACA);
    achado_fila(0);
    joga(0, D_CARIDOSO, 1); joga(1, D_D6, 5);
    am_brilho[A_COURACA] = 0;
    d = fim();
    {
        float b1 = am_brilho[A_COURACA];
        achado_fila(0);
        joga(0, D_CARIDOSO, 3); joga(1, D_D6, 5);
        am_brilho[A_COURACA] = 0;
        d = fim();
        CONFERE(b1 == 0 && am_brilho[A_COURACA] > 0 && d.roubo_val[0] == 0,
                "A27: Couraca acende so com roubo armado (Caridoso 1: %.1f, Caridoso 3: %.1f)", b1, am_brilho[A_COURACA]);
    }
    modo = M_DOIS; amul[1] = 0;

    // A28: com a Couraca de quem escorrega, a Casca nao sorteia nada: o fim nao e incerto.
    achado_zera(); modo = M_DESAFIO; amul[0] = AM_BIT(A_COURACA);
    achado_peca(1, 0, D_D6, 3, AD_CASCA);
    achado_fila(0);
    joga(0, D_D4, 1); joga(0, D_D4, 2); joga(0, D_D4, 3); joga(0, D_D6, 4);
    joga_ad(1, 0, 3);
    CONFERE(!casca_no_fim(), "A28: com a Couraca, a Casca nao deixa o fim incerto");
    amul[0] = 0;
    CONFERE(casca_no_fim(), "A28: sem a Couraca, a Casca deixa o fim incerto");
    modo = M_DOIS;

    // A29: a previa nao deixa bits em am_disparou (a faixa dos amuletos acenderia sem nada ter agido).
    achado_zera(); modo = M_DESAFIO; amul[0] = AM_BIT(A_PRENSA);
    achado_fila(0);
    joga(0, D_D6, 5); joga(0, D_ESPELHO, 2);     // o Espelho espera; na previa vira o 1 do rival, e a Prensa o faz 3
    joga(1, D_D2, 1);
    am_disparou = 0;
    {
        desfecho_t pv;
        calcula_desfecho(&pv, false);
        CONFERE(am_disparou == 0, "A29: a previa nao acende amuletos (am_disparou %llx)", (unsigned long long)am_disparou);
    }
    modo = M_DOIS; amul[0] = 0;

    // A31: a lista de eventos nao enche nem no pior caso medido (fila de 6, Telas com Moldura, Holograficos,
    // Selo) com a Saideira dos dois na ultima rodada.
    achado_zera(); modo = M_DESAFIO; rodada = DES_RODADAS; amul[0] = amul[1] = AM_BIT(A_SAIDEIRA);
    for (int j = 0; j < 2; j++)
        for (int i = 0; i < N_FILA; i++) {
            bool holo = i >= N_FILA - 2;
            achado_peca(j, i, holo ? D_D6 : D_TELA, 3, holo ? AD_HOLOGRAFICO : AD_MOLDURA);
            if (!holo) { ad_cola(&J[j].col[i], 2, AD_CONFETE); ad_cola(&J[j].col[i], 4, AD_CONFETE); }
            J[j].col[i].selo = 1;
        }
    achado_fila(0);
    for (int j = 0; j < 2; j++) for (int i = 0; i < N_FILA; i++) joga_ad(j, i, 3);
    for (int j = 0; j < 2; j++) for (int i = 0; i < N_FILA; i++) F[j].est[i] = V_VALIDO;
    d = fim();
    CONFERE(n_ev < MAX_EV && ev_perdidos == 0, "A31: a lista de eventos nao enche no pior caso (%d de %d, perdidos %d)", n_ev, MAX_EV, ev_perdidos);
    modo = M_DOIS; rodada = 1; amul[0] = amul[1] = 0;

    // A33: o tremor rola o dado como o lance normal (lanca_peca): o Previsivel com Reflexivo rola o
    // segundo como um d12 comum, nos dois.
    achado_zera();
    achado_peca(1, 0, D_PREVISIVEL, 1, AD_REFLEXIVO);
    for (int l = 2; l <= 12; l++) ad_cola(&J[1].col[0], l, AD_REFLEXIVO);
    achado_fila(0);
    joga_ad(1, 0, 3);
    {
        int difere = 0;
        fila_t guarda = F[1];
        for (uint32_t s = 1; s <= 60; s++) {
            uint32_t sem = s * 2654435761u;
            abalo_s = sem;
            lance_t l = lanca_peca(F[1].tipo[0], F[1].fixo[0], peca_fila(1, 0), rola_abalo);
            F[1] = guarda;
            treme_dado(1, 0, sem);
            difere += F[1].valor[0] != l.x;
            F[1] = guarda;
        }
        CONFERE(difere == 0, "A33: o tremor rola como o lance normal (diferentes em %d de 60)", difere);
    }

    // A35: com o Carimbo de antes roubado, a segunda vez do adesivo da Tela e dela: o texto diz Tela em Branco.
    achado_zera();
    achado_peca(0, 0, D_D6, 1, AD_CARIMBO);
    achado_peca(0, 1, D_TELA, 3, AD_CONFETE);
    achado_fila(0);
    joga_ad(0, 0, 1); joga_ad(0, 1, 3);
    joga(1, D_CARIDOSO, 3);
    d = fim();
    {
        int tela = 0, carimbo = 0;
        for (int e = 0; e < n_ev; e++) {
            tela += strstr(ev[e].txt, "Tela em Branco » Confete") != NULL;
            carimbo += strstr(ev[e].txt, "Carimbo » Confete") != NULL;
        }
        CONFERE(d.est[0][0] == V_ROUBADO && tela == 1 && carimbo == 0,
                "A35: Carimbo roubado, a Tela diz Tela em Branco (roubado %d, tela %d, carimbo %d)", d.est[0][0] == V_ROUBADO, tela, carimbo);
    }

    // A36: o evento do Espelho aponta o dado copiado (alvo_k), nao o primeiro do rival.
    achado_zera(); achado_fila(0);
    joga(0, D_D6, 1); joga(0, D_ESPELHO, 2);
    joga(1, D_D6, 2); joga(1, D_D8, 5);
    d = fim();
    {
        int k_ev = -1;
        for (int e = 0; e < n_ev; e++) if (ev[e].tipo == EV_ESPELHO) k_ev = ev[e].alvo_k;
        CONFERE(k_ev == 1, "A36: o Espelho aponta o 5 de B, o segundo dado (alvo_k %d)", k_ev);
    }

    // A07: o Camaleao le o que o dado copiado mostra (o Pisca-pisca aceso ou apagado), nao o proprio fixo.
    achado_zera(); achado_fila(0);
    joga(0, D_PISCA, 2); F[0].fixo[0] = 1;       // apagado
    joga(0, D_CAMALEAO, 3);
    d = fim();
    CONFERE(d.total[0] == 5 && d.mult[0][1] == 0, "A07: Camaleao atras do Pisca apagado nao dobra (A %d, mult %d)", d.total[0], d.mult[0][1]);
    achado_fila(0);
    joga(0, D_PISCA, 2); F[0].fixo[0] = 0;       // aceso
    joga(0, D_CAMALEAO, 3); F[0].fixo[1] = 1;
    d = fim();
    CONFERE(d.total[0] == 10 && d.mult[0][1] > 0, "A07: Camaleao atras do Pisca aceso dobra (A %d, mult %d)", d.total[0], d.mult[0][1]);

    // R130 (respostas do dono, v1.30) -----------------------------------
    // 6: o Domino so encaixa se o proximo tambem terminar valendo.
    achado_zera(); achado_fila(0);
    joga(0, D_DOMINO, 3); joga(0, D_D6, 3);
    d = fim();
    CONFERE(d.total[0] == 9, "R130-6: Domino 3 e o proximo 3 valendo, +3 (A %d)", d.total[0]);
    CONFERE(poder_armado(0, 0) != 0, "R130-6: o Domino brilha com o proximo valendo");
    achado_fila(0);
    joga(0, D_DOMINO, 3); joga(0, D_D6, 3);
    F[0].est[1] = V_ANULADO;
    d = fim();
    {
        int dom = 0;
        for (int e = 0; e < n_ev; e++) dom += strstr(ev[e].txt, "Dominó") != NULL;
        CONFERE(d.total[0] == 3 && dom == 0, "R130-6: com o proximo anulado o Domino nao encaixa (A %d, eventos %d)", d.total[0], dom);
        CONFERE(poder_armado(0, 0) == 0, "R130-6: o Domino nao brilha com o proximo anulado");
    }

    // 7: o tremor repete o que mexe no lance - o tremor rola com lanca_do_dado
    // (o mesmo lance da mesa, com o Estilingue, o Piao e a Gelatina).
    achado_zera(); achado_fila(0);
    joga(1, D_ESTILINGUE, 1); joga(1, D_D8, 3);
    {
        int no_max = 0;
        fila_t guarda = F[1];
        for (uint32_t s = 1; s <= 30; s++) {
            int q = treme_dado(1, 1, s * 2654435761u);
            no_max += F[1].valor[1] == 8 && (q & TREME_ESTILINGUE);
            F[1] = guarda;
        }
        CONFERE(no_max == 30, "R130-7: o Estilingue de antes com 1 manda o tremor no 8 (%d de 30)", no_max);
    }
    achado_zera(); achado_fila(0);
    joga(1, D_D6, 5); joga(1, D_GELATINA, 6);
    {
        int difere = 0, quicou = 0;
        fila_t guarda = F[1];
        for (uint32_t s = 1; s <= 60; s++) {
            uint32_t sem = s * 2654435761u;
            int fora;
            abalo_s = sem;
            lance_t l = lanca_do_dado(1, 1, D_GELATINA, F[1].fixo[1], peca_fila(1, 1), rola_abalo, &fora);
            F[1] = guarda;
            int q = treme_dado(1, 1, sem);
            difere += F[1].valor[1] != l.x;
            quicou += (q & TREME_QUICOU) != 0;
            F[1] = guarda;
        }
        CONFERE(difere == 0 && quicou > 0, "R130-7: a Gelatina quica no tremor como no lance (diferentes %d, quicou %d)", difere, quicou);
    }
    achado_zera();
    achado_peca(1, 0, D_PIAO, 6, AD_CONFETE);
    achado_fila(0);
    joga_ad(1, 0, 6);
    {
        int difere = 0, girou = 0;
        fila_t guarda = F[1];
        for (uint32_t s = 1; s <= 60; s++) {
            uint32_t sem = s * 2654435761u;
            int fora;
            abalo_s = sem;
            lance_t l = lanca_do_dado(1, 0, D_PIAO, F[1].fixo[0], peca_fila(1, 0), rola_abalo, &fora);
            F[1] = guarda;
            int q = treme_dado(1, 0, sem);
            difere += F[1].valor[0] != l.x;
            girou += (q & TREME_GIROU) != 0;
            F[1] = guarda;
        }
        CONFERE(difere == 0 && girou > 0, "R130-7: o Piao gira de novo no tremor como no lance (diferentes %d, girou %d)", difere, girou);
    }

    // 8: com dois Sacrificios, o segundo vai para o proximo menor (2 x2 e 3 x2, nao 2 x4).
    achado_zera(); achado_fila(0);
    joga(0, D_D6, 2); joga(0, D_D6, 3); joga(0, D_SACRIFICIO, 3); joga(0, D_SACRIFICIO, 4);
    d = fim();
    CONFERE(d.total[0] == 10 && d.mult[0][0] > 0 && d.mult[0][1] > 0,
            "R130-8: dois Sacrificios dobram o 2 e o 3 (A %d, mult %d e %d)", d.total[0], d.mult[0][0], d.mult[0][1]);
    CONFERE(poder_armado(0, 2) != 0 && poder_armado(0, 3) != 0, "R130-8: os dois Sacrificios brilham");
    achado_fila(0);
    joga(0, D_D6, 2); joga(0, D_SACRIFICIO, 3); joga(0, D_SACRIFICIO, 4);
    d = fim();
    CONFERE(d.total[0] == 4, "R130-8: sem outro dado que pontue, o segundo Sacrificio nao age (A %d)", d.total[0]);
    CONFERE(poder_armado(0, 1) != 0 && poder_armado(0, 2) == 0, "R130-8: so o primeiro Sacrificio brilha");

    // 9: o Holografico copia a Ratoeira: anulado, ele tambem da o queijo.
    achado_zera();
    achado_peca(0, 0, D_D6, 3, AD_RATOEIRA);
    achado_peca(0, 1, D_D6, 4, AD_HOLOGRAFICO);
    achado_fila(0);
    joga_ad(0, 0, 3); joga_ad(0, 1, 4);
    F[0].est[0] = F[0].est[1] = V_ANULADO;
    d = fim();
    {
        int holo = 0;
        for (int e = 0; e < n_ev; e++) holo += strstr(ev[e].txt, "Holográfico, como Ratoeira") != NULL;
        CONFERE(holo == 1 && d.total[0] == 2 * RATOEIRA_PONTOS, "R130-9: o Holografico anulado copia a Ratoeira (eventos %d, A %d)", holo, d.total[0]);
    }

    // 10: o Camaleao anulado atras da Meia nao guarda nem avisa que guarda (so a Meia de verdade).
    achado_zera(); achado_fila(0);
    joga(0, D_MEIA, 2); joga(0, D_CAMALEAO, 3);
    F[0].est[1] = V_ANULADO;
    d = fim();
    {
        int guarda = 0;
        for (int e = 0; e < n_ev; e++) guarda += strstr(ev[e].txt, "guarda +") != NULL;
        CONFERE(guarda == 0 && poder_armado(0, 1) == 0, "R130-10: o Camaleao anulado atras da Meia nao avisa (eventos %d, brilho %d)", guarda, poder_armado(0, 1));
    }
    achado_fila(0);
    joga(0, D_MEIA, 2);
    F[0].est[0] = V_ANULADO;
    d = fim();
    {
        int guarda = 0;
        for (int e = 0; e < n_ev; e++) guarda += strstr(ev[e].txt, "Meia na Lareira anulada: guarda +") != NULL;
        CONFERE(guarda == 1 && poder_armado(0, 0) != 0, "R130-10: a Meia anulada ainda avisa que guarda (eventos %d)", guarda);
    }

    J[0] = g0; J[1] = g1; amul[0] = am0; amul[1] = am1;
    modo = modo0; rodada = rodada0; primeiro = prim0; reg_op = reg0;
    limpa();
}

// A Prensa (amuleto): o lado 1 de cada dado de quem a tem vale 3, como um
// Remendo. O dado fica no lado 1 (o adesivo de la age), e nada do 1 acontece.
// Lanca de verdade o dado i da bolsa de j (lanca_do_dado e pousa, como a mesa).
static void prensa_lanca(int j, int i, int (*r)(int))
{
    fila_t *f = &F[j];
    int k = f->lancados, t = J[j].col[i].tipo, fora;
    f->idx[k] = (int8_t)i;
    f->tipo[k] = (uint8_t)t;
    f->fixo[k] = J[j].col[i].fixo;
    f->n = k + 1;
    lance_t l = lanca_do_dado(j, k, t, f->fixo[k], &J[j].col[i], r, &fora);
    f->cru[k] = f->valor[k] = l.x;
    f->lado[k] = (uint8_t)l.lado;
    f->bomba[k] = l.bomba;
    f->bomba1[k] = (int8_t)l.x1;
    f->descarte[k] = (uint8_t)l.menor;
    f->lancados = k + 1;
    pousa(j, k, r);
}
static void prensa_regras(void)
{
    jogador_t g0 = J[0], g1 = J[1];
    int modo0 = modo;
    amul_t am0 = amul[0], am1 = amul[1];
    int menor, lado, antes, fora;
    desfecho_t d;
    for (int com = 1; com >= 0; com--) {         // com a Prensa; e sem ela, tudo como sempre
        const char *q = com ? "com a Prensa" : "sem a Prensa";
        modo = M_DESAFIO; amul[0] = com ? AM_BIT(A_PRENSA) : 0; amul[1] = 0;
        memset(J[0].col, 0, sizeof J[0].col);
        J[0].n_col = 8;
        int um = com ? 3 : 1;                    // o que o lado 1 vale

        // O Carrasco no lado 1: com a Prensa e um 3, e ele nao castiga ninguem.
        J[0].col[0] = (peca_t){ .tipo = D_CARRASCO }; J[0].col[1] = (peca_t){ .tipo = D_D6 };
        limpa();
        prensa_lanca(0, 1, sempre_um); prensa_lanca(0, 0, sempre_um);
        joga(1, D_D6, 5);
        CONFERE(F[0].valor[1] == um && F[0].cru[1] == um && F[0].lado[1] == 1 && F[0].valor[0] == um && F[0].lado[0] == 1,
                "%s, Carrasco no lado 1: vale %d, no lado 1 (%d, lado %d)", q, um, F[0].valor[1], F[0].lado[1]);
        CONFERE(poder_armado(0, 1) == (com ? 0 : 2), "%s, Carrasco no lado 1: a mira (%d)", q, poder_armado(0, 1));
        d = fim();
        CONFERE(d.est[0][0] == (com ? V_VALIDO : V_ANULADO) && d.est[0][1] == (com ? V_VALIDO : V_ANULADO) && d.total[0] == (com ? 6 : 0),
                "%s, Carrasco no lado 1: o castigo (est %d %d, total %d)", q, d.est[0][0], d.est[0][1], d.total[0]);

        // O Vidro no lado 1: com a Prensa nao estilhaca.
        J[0].col[0] = (peca_t){ .tipo = D_VIDRO };
        limpa();
        prensa_lanca(0, 0, sempre_um);
        CONFERE(F[0].valor[0] == um && vidro_quebra(0, 0) == !com && F[0].est[0] == (com ? V_VALIDO : V_ANULADO),
                "%s, Vidro no lado 1: %d, quebra %d, est %d", q, F[0].valor[0], vidro_quebra(0, 0), F[0].est[0]);
        d = fim();
        CONFERE(d.total[0] == (com ? 3 : 0), "%s, Vidro no lado 1: total %d", q, d.total[0]);

        // O Gatuno: o lado 1 de outro dado seu, com a Prensa, nao e mais um 1 - nao rouba.
        J[0].col[0] = (peca_t){ .tipo = D_D6 }; J[0].col[1] = (peca_t){ .tipo = D_GATUNO };
        limpa();
        prensa_lanca(0, 0, sempre_um); prensa_lanca(0, 1, sempre_tres);
        joga(1, D_D6, 2); joga(1, D_D6, 5);
        d = fim();
        {
            int roubados = 0;
            for (int k = 0; k < 2; k++) roubados += d.est[1][k] == V_ROUBADO;
            CONFERE(roubados == (com ? 0 : 1), "%s, Gatuno com o lado 1 de outro dado: rouba %d", q, roubados);
        }

        // O Tudo ou Nada no lado 1: com a Prensa, sem o -5.
        J[0].col[0] = (peca_t){ .tipo = D_TUDO_NADA };
        limpa();
        prensa_lanca(0, 0, sempre_um);
        CONFERE(poder_armado(0, 0) == (com ? 0 : 2), "%s, Tudo ou Nada no lado 1: a mira (%d)", q, poder_armado(0, 0));

        // O Estilingue no lado 1: com a Prensa nao arma o dado seguinte.
        J[0].col[0] = (peca_t){ .tipo = D_ESTILINGUE };
        limpa();
        prensa_lanca(0, 0, sempre_um);
        F[0].tipo[1] = D_D6; F[0].n = 2;
        CONFERE(estilingue_armado(0, 1) == !com, "%s, Estilingue no lado 1: arma %d", q, estilingue_armado(0, 1));

        // A Moeda com adesivo no lado 1: cai no lado 1, o adesivo age (o
        // Confete paga os +4), e o numero e o 3.
        J[0].col[0] = (peca_t){ .tipo = D_D2 };
        ad_cola(&J[0].col[0], 1, AD_CONFETE);
        limpa(); am_disparou = 0;
        prensa_lanca(0, 0, sempre_um);
        d = fim();
        CONFERE(F[0].lado[0] == 1 && ad_fila(0, 0) == AD_CONFETE && F[0].valor[0] == um && d.total[0] == um + 4,
                "%s, Moeda com o Confete no lado 1: lado %d, vale %d, total %d", q, F[0].lado[0], F[0].valor[0], d.total[0]);
        CONFERE((int)(am_disparou >> A_PRENSA & 1) == com, "%s, Moeda no lado 1: a Prensa acende (%d)", q, (int)(am_disparou >> A_PRENSA & 1));
        // No lado 2, a Prensa nao faz nada e nao acende.
        limpa(); am_disparou = 0;
        prensa_lanca(0, 0, sempre_dois);
        d = fim();
        CONFERE(F[0].valor[0] == 2 && d.total[0] == 2 && !(am_disparou >> A_PRENSA & 1), "%s, Moeda no lado 2: %d, total %d", q, F[0].valor[0], d.total[0]);

        // O Avesso no lado 1 do d4: vira o 4, como sempre.
        peca_t pa = { .tipo = D_D4 };
        ad_cola(&pa, 1, AD_AVESSO);
        J[0].col[0] = pa;
        limpa();
        lance_t l = lanca_do_dado(0, 0, D_D4, 0, &J[0].col[0], sempre_um, &fora);
        CONFERE(l.x == 4 && l.lado == 4 && l.antes1 == 1, "%s, Avesso no lado 1 do d4: termina no 4 (%d, lado %d, de %d)", q, l.x, l.lado, l.antes1);
        // A Nota Dez no lado 1 do d6: vira o 6.
        pa = (peca_t){ .tipo = D_D6 };
        ad_cola(&pa, 1, AD_NOTA_DEZ);
        J[0].col[0] = pa;
        l = lanca_do_dado(0, 0, D_D6, 0, &J[0].col[0], sempre_um, &fora);
        CONFERE(l.x == 6 && l.lado == 6, "%s, Nota Dez no lado 1 do d6: termina no 6 (%d, lado %d)", q, l.x, l.lado);
        // O Avesso no lado 4 do d4: vira o lado 1, que vale 3 com a Prensa.
        pa = (peca_t){ .tipo = D_D4 };
        ad_cola(&pa, 4, AD_AVESSO);
        J[0].col[0] = pa;
        lance_fixo = 4;
        l = lanca_do_dado(0, 0, D_D4, 0, &J[0].col[0], lance_q, &fora);
        CONFERE(l.x == um && l.lado == 1, "%s, Avesso no lado 4 do d4: cai no lado 1 (%d, lado %d)", q, l.x, l.lado);

        // O Remendo no lado 1: 3, com ou sem a Prensa (nao soma duas vezes).
        pa = (peca_t){ .tipo = D_D6 };
        ad_cola(&pa, 1, AD_REMENDO);
        J[0].col[0] = pa;
        l = lanca_do_dado(0, 0, D_D6, 0, &J[0].col[0], sempre_um, &fora);
        CONFERE(l.x == 3 && l.lado == 1 && remenda_de(0, D_D6, &pa, 1) == 3, "%s, Remendo no lado 1: 3 (%d, lado %d)", q, l.x, l.lado);
        // A Moldura no lado 1 com o Remendo no 2: o lado parte do 3 e soma os 2 do vizinho.
        pa = (peca_t){ .tipo = D_D6 };
        ad_cola(&pa, 1, AD_MOLDURA); ad_cola(&pa, 2, AD_REMENDO);
        J[0].col[0] = pa;
        l = lanca_do_dado(0, 0, D_D6, 0, &J[0].col[0], sempre_um, &fora);
        CONFERE(l.x == um + 2 && l.lado == 1, "%s, Moldura no lado 1 com um Remendo vizinho: %d (lado %d)", q, l.x, l.lado);
        // A Moldura no lado 1 sem vizinho remendado: so o lado.
        pa = (peca_t){ .tipo = D_D6 };
        ad_cola(&pa, 1, AD_MOLDURA);
        CONFERE(remenda_de(0, D_D6, &pa, 1) == um && remenda_de(0, D_D6, &pa, 2) == 2 && remenda_de(0, D_D6, NULL, 1) == um,
                "%s, Moldura no lado 1 sem Remendo vizinho: %d", q, remenda_de(0, D_D6, &pa, 1));

        // O Dobro no lado 1: com a Prensa e um 3, e o 3 ainda dobra o seguinte.
        J[0].col[0] = (peca_t){ .tipo = D_DOBRO }; J[0].col[1] = (peca_t){ .tipo = D_D6 };
        limpa();
        prensa_lanca(0, 0, sempre_um);
        lance_fixo = 4; prensa_lanca(0, 1, lance_q);
        d = fim();
        CONFERE(F[0].valor[0] == um && d.total[0] == um + 8, "%s, Dobro no lado 1: vale %d e dobra o 4 (total %d)", q, F[0].valor[0], d.total[0]);

        // O Viciado com os lados 1 e 2: com a Prensa fica o lado 1 (3), nao o 2.
        lances_seq[0] = 1; lances_seq[1] = 2; li_seq = 0;
        J[0].col[0] = (peca_t){ .tipo = D_VICIADO };
        limpa();
        l = lanca_do_dado(0, 0, D_VICIADO, 0, &J[0].col[0], rola_seq, &fora);
        CONFERE(l.x == (com ? 3 : 2) && l.lado == (com ? 1 : 2) && l.menor == (com ? 2 : 1),
                "%s, Viciado 1 e 2: fica %d (lado %d, descarta %d)", q, l.x, l.lado, l.menor);
        // O Sorte/Reves: a Sorte no lado 1 (3) menos o Reves 1 da 2; e a conta
        // que da 1 (5 - 4) fica 1 - a Prensa e o lado 1, nao o resultado 1.
        lances_sr[0] = 1; lances_sr[1] = 1; li_sr = 0;
        int x = sorteia_peca(D_SORTE_REVES, 0, NULL, rola_sr, &menor, &lado, &antes);
        CONFERE(x == 0 && lado == 1, "Sorte/Reves fora de um lance: o sorteio sozinho nao sabe da Prensa (%d, lado %d)", x, lado);
        J[0].col[0] = (peca_t){ .tipo = D_SORTE_REVES };
        limpa(); li_sr = 0;
        prensa_lanca(0, 0, rola_sr);
        CONFERE(F[0].valor[0] == (com ? 2 : 0) && F[0].lado[0] == 1, "%s, Sorte/Reves 1-1: %d (lado %d)", q, F[0].valor[0], F[0].lado[0]);
        lances_sr[0] = 1; lances_sr[1] = 2; li_sr = 0;   // a Sorte no lado 1 menos o Reves 2: com a Prensa, 3 - 2 = 1, e fica 1
        limpa();
        prensa_lanca(0, 0, rola_sr);
        CONFERE(F[0].valor[0] == (com ? 1 : -1) && F[0].lado[0] == 1 && strcmp(F[0].tag[0], "=3"),
                "%s, Sorte/Reves 1-2: %d (lado %d, %s)", q, F[0].valor[0], F[0].lado[0], F[0].tag[0]);
        lances_sr[0] = 5; lances_sr[1] = 4; li_sr = 0;
        limpa();
        prensa_lanca(0, 0, rola_sr);
        CONFERE(F[0].valor[0] == 1 && F[0].cru[0] == 1 && F[0].lado[0] == 5 && strcmp(F[0].tag[0], "=3"),
                "%s, Sorte/Reves 5-4: %d (lado %d, %s)", q, F[0].valor[0], F[0].lado[0], F[0].tag[0]);

        // O Bumerangue no lado 1: com a Prensa e um 3, e nao volta.
        J[0].col[0] = (peca_t){ .tipo = D_BUMERANGUE };
        limpa();
        lances_seq[0] = 1; lances_seq[1] = 5; li_seq = 0;
        prensa_lanca(0, 0, rola_seq);
        CONFERE(F[0].valor[0] == (com ? 3 : 5) && F[0].lado[0] == (com ? 1 : 5), "%s, Bumerangue no lado 1: %d (lado %d)", q, F[0].valor[0], F[0].lado[0]);
        // E o que volta e cai no lado 1: 3.
        limpa();
        lances_seq[0] = 2; lances_seq[1] = 1; li_seq = 0;
        prensa_lanca(0, 0, rola_seq);
        CONFERE(F[0].valor[0] == um && F[0].lado[0] == 1, "%s, Bumerangue que volta no lado 1: %d (lado %d)", q, F[0].valor[0], F[0].lado[0]);

        // O Calibre antes: sobe o que o lado 1 vale (3 > 4).
        J[0].col[0] = (peca_t){ .tipo = D_CALIBRE }; J[0].col[1] = (peca_t){ .tipo = D_D6 };
        limpa();
        prensa_lanca(0, 0, sempre_um); prensa_lanca(0, 1, sempre_um);
        CONFERE(F[0].valor[1] == um + 1, "%s, Calibre antes do lado 1: %d", q, F[0].valor[1]);

        // O numero que nao vem do lado. O Digital, primeiro da sequencia,
        // acende 1: com a Prensa fica 3, mostrando o lado 1 (nao vira).
        J[0].col[0] = (peca_t){ .tipo = D_DIGITAL };
        limpa();
        prensa_lanca(0, 0, sempre_cinco);
        CONFERE(F[0].valor[0] == um && F[0].lado[0] == 1, "%s, Digital abrindo a sequencia: %d (lado %d)", q, F[0].valor[0], F[0].lado[0]);
        // O Espelho que tirou 2 e copia o 1 do rival: fica 3, no lado 1.
        J[0].col[0] = (peca_t){ .tipo = D_ESPELHO };
        limpa();
        joga(1, D_D6, 1);
        prensa_lanca(0, 0, sempre_dois);
        CONFERE(F[0].valor[0] == um && F[0].lado[0] == 1 && F[0].cru[0] == 2, "%s, Espelho copia o 1 do rival: %d (lado %d, rolou %d)", q, F[0].valor[0], F[0].lado[0], F[0].cru[0]);
        // O Espelho no lado 1: com a Prensa e um 3 e nao espelha.
        limpa();
        joga(1, D_D6, 6);
        prensa_lanca(0, 0, sempre_um);
        CONFERE(F[0].valor[0] == (com ? 3 : 6), "%s, Espelho no lado 1: %d", q, F[0].valor[0]);
        // O Quebrado de 1 e o Fantasma (pontua sempre 1): o lado deles e o 1.
        J[0].col[0] = (peca_t){ .tipo = D_QUEBRADO, .fixo = 1 }; J[0].col[1] = (peca_t){ .tipo = D_FANTASMA };
        limpa();
        prensa_lanca(0, 0, sempre_cinco); prensa_lanca(0, 1, sempre_cinco);
        CONFERE(F[0].valor[0] == um && F[0].valor[1] == um, "%s, Quebrado de 1 e Fantasma: %d %d", q, F[0].valor[0], F[0].valor[1]);
        // O Vazio (o lado do 0) e o Universo (nada interfere): a Prensa nao age.
        J[0].col[0] = (peca_t){ .tipo = D_VAZIO }; J[0].col[1] = (peca_t){ .tipo = D_UNIVERSO };
        limpa(); am_disparou = 0;
        prensa_lanca(0, 0, sempre_um); prensa_lanca(0, 1, sempre_um);
        CONFERE(F[0].valor[0] == 0 && F[0].valor[1] == 1 && F[0].cru[1] == 1 && !(am_disparou >> A_PRENSA & 1)
                && remenda_de(0, D_UNIVERSO, NULL, 1) == 1 && remenda_de(0, D_VAZIO, NULL, 1) == 1,
                "%s, Vazio e Universo: %d %d", q, F[0].valor[0], F[0].valor[1]);

        // O lance imaginado sem a peca (a IA, a hora da verdade) chega com
        // 1 no lado 1: o pouso o acerta.
        limpa();
        F[0].idx[0] = -1; F[0].tipo[0] = D_D6; F[0].n = 1; F[0].cru[0] = F[0].valor[0] = 1; F[0].lado[0] = 1; F[0].lancados = 1;
        pousa(0, 0, sempre_um);
        CONFERE(F[0].valor[0] == um && F[0].cru[0] == um && F[0].lado[0] == 1 && !F[0].tag[0][0], "%s, lance sem a peca no lado 1: %d (%s)", q, F[0].valor[0], F[0].tag[0]);

        // O risco: depois de um 3, o d4 cai com 1 ou 2 (50%); com a Prensa, so com o 2 (25%).
        J[0].col[0] = (peca_t){ .tipo = D_D6 }; J[0].col[1] = (peca_t){ .tipo = D_D4 };
        limpa();
        prensa_lanca(0, 0, sempre_tres);
        F[0].idx[1] = 1; F[0].tipo[1] = D_D4; F[0].n = 2;
        CONFERE(risco(0) == (com ? 25 : 50), "%s, risco do d4 depois de um 3: %d", q, risco(0));
        // O Vidro abrindo a sequencia: so o lado 1 o quebra; com a Prensa, nunca.
        J[0].col[1] = (peca_t){ .tipo = D_VIDRO };
        limpa();
        F[0].idx[0] = 1; F[0].tipo[0] = D_VIDRO; F[0].n = 1;
        CONFERE(risco(0) == (com ? 0 : 100 / TIPO[D_VIDRO].lados), "%s, risco do Vidro abrindo: %d", q, risco(0));

        // A regra vale dos dois lados: a Prensa de um nao mexe no dado do outro.
        limpa();
        joga(1, D_D6, 1);
        CONFERE(F[1].valor[0] == 1, "%s, o 1 do oponente (sem a Prensa): %d", q, F[1].valor[0]);
        amul[1] = AM_BIT(A_PRENSA);
        limpa();
        joga(1, D_D6, 1);
        CONFERE(F[1].valor[0] == 3 && F[1].cru[0] == 3, "a Prensa do oponente: o 1 dele vale %d", F[1].valor[0]);
        amul[1] = 0;
    }
    lance_fixo = 1;
    CONFERE(!lance_prensa, "o lance terminou e a Prensa do lance ficou ligada");
    J[0] = g0; J[1] = g1; amul[0] = am0; amul[1] = am1; modo = modo0; am_disparou = 0;
    limpa();
}

// A previa do poder na mao (telas.inc, previa_lados): os lados que ligam e os
// contra o dono, com os adesivos; e nada do jogo muda (a mesa, a bolsa, os
// sorteios, os amuletos que acenderam, as bonecas, o lance do Estilingue).
static void previa_confere(const peca_t *q, uint32_t bom, uint32_t mau, int linha)
{
    J[0].n_col = 1;
    J[0].col[0] = *q;
    // uma mesa no meio da rodada, para ver que volta igual
    achado_fila(0);
    joga(0, D_D6, 5); joga(1, D_D8, 3);
    snprintf(veredito, sizeof veredito, "antes");
    ver_tipo = 7; anulou_a = 1; anulou_b = 2; resistiu = 3; anulou_masc = 5; ver_comum = true; primeiro = 1;
    am_disparou = AM_BIT(A_LUVA); bonecas_ult = 0x1234; lance_no_maximo = true;
    static fila_t f0[2]; static jogador_t j0[2]; static char v0[sizeof veredito];
    memcpy(f0, F, sizeof F); memcpy(j0, J, sizeof J); memcpy(v0, veredito, sizeof veredito);
    uint32_t s0 = semente, si0 = semente_ia;
    uint32_t b, m;
    bool tem = previa_lados(0, 0, &b, &m);
    CONFERE(b == bom && m == mau && tem == (bom || mau),
            "previa (linha %d, %s): liga %08x contra %08x, esperava %08x %08x", linha, TIPO[q->tipo].nome, b, m, bom, mau);
    CONFERE(!memcmp(f0, F, sizeof F) && !memcmp(j0, J, sizeof J) && !memcmp(v0, veredito, sizeof veredito)
            && ver_tipo == 7 && anulou_a == 1 && anulou_b == 2 && resistiu == 3 && anulou_masc == 5 && ver_comum
            && primeiro == 1 && am_disparou == AM_BIT(A_LUVA) && bonecas_ult == 0x1234 && lance_no_maximo
            && semente == s0 && semente_ia == si0,
            "previa (linha %d, %s): mexeu no jogo", linha, TIPO[q->tipo].nome);
    lance_no_maximo = false; am_disparou = 0; bonecas_ult = 0; primeiro = 0;
}
static void achados_previa(void)
{
    achado_zera();
    static const struct { int t; int l1, a1, l2, a2; uint32_t bom, mau; } C[] = {
        { D_CARRASCO,     0, 0, 0, 0,                         1u << 4,                 1u << 1 },
        { D_CARRASCO,     1, AD_AVESSO, 2, AD_REMENDO,        1u << 1 | 1u << 2 | 1u << 4, 0 },
        { D_CARRASCO,     4, AD_AVESSO, 0, 0,                 0,                       1u << 1 | 1u << 4 },
        { D_CARRASCO,     1, AD_CHUMBO, 3, AD_REFLEXIVO,      1u << 4,                 1u << 1 },   // o Chumbo nao muda; o Reflexivo fica de fora
        { D_TREVO,        1, AD_NOTA_DEZ, 0, 0,               1u << 1 | 1u << 4,       0 },
        { D_TUDO_NADA,    0, 0, 0, 0,                         1u << 2,                 1u << 1 },
        { D_VIDRO,        0, 0, 0, 0,                         0,                       1u << 1 },
        { D_ESTILINGUE,   0, 0, 0, 0,                         1u << 1,                 0 },
        { D_D6,           0, 0, 0, 0,                         0,                       0 },
        { D_FICHAS,       0, 0, 0, 0,                         0,                       0 },         // nao depende do lado
        { D_TERREMOTO,    0, 0, 0, 0,                         1u << 7 | 1u << 8,       0 },         // a semente do tremor nao conta como acaso
        { D_LASER,        5, AD_BOMBA, 0, 0,                  1u << 6,                 0 },         // o 5 com Papel Bomba rola de novo: fora
    };
    for (unsigned c = 0; c < sizeof C / sizeof C[0]; c++) {
        peca_t q; memset(&q, 0, sizeof q); q.tipo = (uint8_t)C[c].t; q.fixo = nova_peca(C[c].t).fixo;
        if (C[c].l1) q.ad[C[c].l1 - 1] = (uint8_t)C[c].a1;
        if (C[c].l2) q.ad[C[c].l2 - 1] = (uint8_t)C[c].a2;
        previa_confere(&q, C[c].bom, C[c].mau, (int)c);
    }
    // Com a Prensa (que acende no lance de mentira e tem de apagar): o lado 1
    // vale 3 - o Carrasco nao castiga mais no 1, a Fartura nao liga mais no 1.
    modo = M_DESAFIO; amul[0] = AM_BIT(A_PRENSA);
    peca_t q; memset(&q, 0, sizeof q);
    q.tipo = D_FARTURA; previa_confere(&q, 1u << 2, 0, 100);
    q.tipo = D_CARRASCO; previa_confere(&q, 1u << 4, 0, 101);
    amul[0] = 0; modo = M_DOIS;

    // O relogio da volta (t_relogio vai a 0 a cada 1000 s) com o cursor parado
    // no mesmo dado: a previa recomeca do primeiro lado, sem tempo negativo.
    float t0 = t_relogio;
    t_relogio = 900; previa_t(5); t_relogio = 901; previa_t(5);
    t_relogio = 3;
    float tv = previa_t(5);
    bool bem = false;
    int lado = previa_face(1u << 4, 1u << 1, tv, &bem);
    CONFERE(tv >= 0 && lado == 4 && bem, "previa depois da volta do relogio: t %.1f, lado %d", tv, lado);
    t_relogio = t0;

    // A mira ao vivo do Carrasco com 1 nao promete o Espelho que espera: ele
    // ainda mostra o 1 que rolou, mas vira no fim, antes do castigo.
    achado_zera(); achado_fila(0);
    joga(0, D_CARRASCO, 1); joga(0, D_ESPELHO, 1);
    {
        uint8_t mira[2] = { 0, 0 };
        miras_agora(mira);
        CONFERE(F[0].espera[1] && mira[0] == 1, "mira do Carrasco com o Espelho esperando: espera %d, mira %02x", F[0].espera[1], mira[0]);
    }
    achado_zera();
}

// A mesa em movimento (so desenho e relogios, sem regra): o balao que quebra
// em linhas, o numero flutuante que da lugar ao menu, o aviso da ultima
// rodada, o relogio do fim da partida, o dado que voa da mao para o lugar,
// os rostos e as dicas com dois na mesma mesa.
// O escuro feito por tabela (gfx_rect_alfa grande, a luz da vez dos dois)
// tem de dar exatamente o que o gfx_mistura daria, pixel a pixel.
static void escuro_por_tabela(void)
{
    static uint16_t antes[GFX_W * GFX_H], ref[GFX_W * GFX_H];
    uint16_t *fb = display_fb();
    uint32_t h = 12345;
    for (int i = 0; i < GFX_W * GFX_H; i++) { h = h * 1103515245u + 12345u; fb[i] = (uint16_t)(h >> 9); }
    memcpy(antes, fb, sizeof antes);
    int dif = 0;
    for (int alfa = 0; alfa <= 255; alfa += 17) {
        uint16_t c = (uint16_t)(alfa * 257 + 99);
        memcpy(fb, antes, sizeof antes);
        gfx_rect_alfa(20, 30, 400, 200, c, alfa);
        memcpy(ref, antes, sizeof ref);
        int pct = alfa * 100 / 255;
        for (int y = 30; y < 230; y++) for (int x = 20; x < 420; x++) ref[y * GFX_W + x] = gfx_mistura(antes[y * GFX_W + x], c, pct);
        dif += memcmp(fb, ref, sizeof ref) != 0;
    }
    CONFERE(dif == 0, "gfx_rect_alfa por tabela: igual ao gfx_mistura (%d alfas diferentes)", dif);
    // A luz da vez: forca e lugar quaisquer, contra a conta pixel a pixel.
    vez_luz_forca = 0.8f; vez_luz_y = 140; t_hora = 0;
    memcpy(fb, antes, sizeof antes);
    desenha_vez_luz();
    memcpy(ref, antes, sizeof ref);
    for (int y = 0; y < VEZ_LUZ_H; y++)
        for (int x = 0; x < VEZ_LUZ_W; x++) {
            int i = (MESA_Y0 + y) * GFX_W + MESA_X0 + x;
            if (vez_luz_escuro[y][x]) ref[i] = gfx_mistura(antes[i], C_BARRA, vez_luz_escuro[y][x]);
        }
    CONFERE(!memcmp(fb, ref, sizeof ref), "a luz da vez por tabela: igual ao gfx_mistura");
    vez_luz_forca = 0;
}

static void mesa_em_movimento(void)
{
    // O balao do oponente: curto, numa linha; comprido, quebra nas palavras
    // sem passar da coluna da fila dele.
    balao_x_min = MESA_X0 + 8; balao_x_max = SLOT_X(0) - R_DADO - 10;
    balao_t b = balao_mede(BALAO_OP_TX, "Ah.");
    CONFERE(b.nl == 1 && b.x + b.W <= balao_x_max, "balao curto: uma linha (%d), ate %d", b.nl, b.x + b.W);
    const char *longa = "Toquei no trevo três vezes antes de sentar, e mais uma.";
    b = balao_mede(BALAO_OP_TX, longa);
    CONFERE(b.nl >= 2 && b.nl <= BALAO_LINHAS, "balao comprido: quebra em %d linhas", b.nl);
    CONFERE(b.x >= balao_x_min && b.x + b.W <= balao_x_max, "balao comprido: fica antes da fila (%d..%d, limite %d)", b.x, b.x + b.W, balao_x_max);
    CONFERE(b.corte[0] == 0 && b.corte[b.nl] == (int)strlen(longa), "balao comprido: as linhas cobrem a fala toda");
    for (int l = 1; l < b.nl; l++) CONFERE(longa[b.corte[l] - 1] == ' ', "balao comprido: a linha %d comeca numa palavra", l);
    balao_x_max = 0;
    b = balao_mede(BALAO_OP_TX, longa);
    CONFERE(b.nl == 1, "balao sem coluna: uma linha so");
    // O aviso do alto para na faixa de madeira: nunca desce ate os dados.
    for (int h = 40; h <= 52; h += 12) {
        int x, y;
        aviso_alto_lugar(270, h, 1, &x, &y);
        CONFERE(y >= 0 && y + h <= MESA_Y0 && x >= 0 && x + 270 <= GFX_W, "aviso do alto (h %d): em %d,%d", h, x, y);
    }

    // O numero flutuante e o menu: o numero para antes da faixa reservada;
    // se nem parado cabe, o menu espera e o relogio do numero corre.
    modo = M_DOIS; baixo = 0;
    n_flut = 0; flut_pressa = false; flut_quadro = 100; flut_res_visto = 0;
    CONFERE(flutua_reserva(FR_MENU, 170, 470, 143, 205, true), "sem numero no ar: o menu aparece");
    flut_quadro = 200; flut_res_visto = 0;
    flutua(300, 234, -1, C_OURO, 0, "+%d", 4);           // da fila de baixo: sobe, com folga
    int livre = flutua_livre(&flut[0]);
    CONFERE(livre >= 0 && livre < FLUT_SOBE, "numero da fila de baixo: anda %d antes do menu", livre);
    CONFERE(flutua_reserva(FR_MENU, 170, 470, 143, 205, true) && !flut_pressa, "numero que cabe: o menu nao espera");
    n_flut = 0; flut_quadro = 300; flut_res_visto = 0;
    flutua(300, 123, 1, C_OURO, 0, "+%d", 4);            // da fila de cima, com o menu colado nela
    CONFERE(!flutua_reserva(FR_MENU, 170, 470, 131, 193, true) && flut_pressa, "numero que nao cabe: o menu espera");
    float t0 = flut[0].t;
    flutua_passo(0.1f);
    CONFERE(n_flut == 1 && flut[0].t > t0 + 0.29f && !flut_pressa, "com o menu esperando, o numero corre 3x (%.2f)", flut[0].t - t0);
    flutua_passo(0.1f);
    CONFERE(flut[0].t < t0 + 0.41f, "sem menu esperando, o numero volta ao passo dele");
    for (int i = 0; i < 20 && n_flut; i++) { flut_quadro++; if (!flutua_reserva(FR_MENU, 170, 470, 131, 193, true)) flutua_passo(1 / 60.0f); }
    CONFERE(n_flut == 0 || flut_res_visto == flut_quadro, "o menu nao espera mais que um instante");
    flut_quadro++;
    CONFERE(flutua_reserva(FR_MENU, 170, 470, 131, 193, true), "o numero sumiu: o menu aparece");
    flutua(300, 123, 1, C_OURO, 0, "+%d", 2);
    flut_quadro++;
    CONFERE(flutua_reserva(FR_MENU, 170, 470, 131, 193, true), "menu ja na tela: um numero novo nao o esconde");
    flutua(540, 128, 1, C_OURO, 0, "+%d", 2);            // o do placar: fora da largura do menu
    CONFERE(flutua_livre(&flut[n_flut - 1]) == FLUT_SOBE, "numero do placar: o menu nao esta no caminho");
    n_flut = 0; flut_res[0] = flut_res[1] = 0;

    // A ultima rodada se anuncia; as outras, nao.
    modo = M_DOIS; cpu = 0; remoto = 0;
    CONFERE(rodada_e_ultima(MAX_RODADAS) && !rodada_e_ultima(DES_RODADAS) && !rodada_e_extra(MAX_RODADAS), "2 jogadores: a ultima e a %d", MAX_RODADAS);
    entrada(60, 60, 0);
    CONFERE(rodada == 2 && t_aviso_rodada <= 0, "rodada 2: sem aviso de ultima rodada");
    rodada = MAX_RODADAS - 1; fase = F_RESULTADO;
    nova_rodada();
    CONFERE(rodada == MAX_RODADAS && t_aviso_rodada > 0, "ultima rodada: o aviso (%d, %.1f)", rodada, t_aviso_rodada);
    float ta = t_aviso_rodada;
    dado_passo(0.5f);
    CONFERE(t_aviso_rodada < ta, "o aviso da ultima rodada passa com o tempo");
    modo = M_DESAFIO;
    CONFERE(rodada_e_ultima(DES_RODADAS) && rodada_e_extra(DES_RODADAS + 1) && !rodada_e_ultima(DES_RODADAS + 1), "Desafiante: a ultima e a %d, depois as extras", DES_RODADAS);
    modo = M_DOIS;

    // O relogio do fim da partida comeca do zero (o t_fase nao recomeca).
    t_fim_partida = 7; t_fase = 3;
    encerra(0);
    CONFERE(fase == F_FIM && t_fim_partida == 0, "fim da partida: o relogio da cena comeca do zero");
    dado_passo(0.25f);
    CONFERE(t_fim_partida > 0.24f && t_fim_partida < 0.26f, "fim da partida: o relogio anda (%.2f)", t_fim_partida);
    venc_partida = 1;
    CONFERE(fim_letreiro_t() > FIM_LETRA_0 && !strcmp(fim_letreiro(), "DERROTA"), "o letreiro da derrota");
    venc_partida = 2;
    CONFERE(!strcmp(fim_letreiro(), "EMPATE"), "o letreiro do empate");

    // A estampa do feltro (as casas das filas, o lugar do pote e o brasao):
    // cada marca so com o lugar dela livre, nada fora da partida, e a mesa
    // pronta nunca e mexida (a estampa vai numa copia).
    {
        static uint16_t antes[GFX_W * GFX_H];
        int fs = fase, vz = vez, bx = baixo, md = modo, cp = cpu, feltro0 = estilo_feltro, mesa0 = estilo_mesa;
        float tr = t_relogio, ta = t_anuncio;
        modo = M_DOIS; cpu = 0; baixo = 0; vez = 0; t_anuncio = 0;
        aplica_estilo(FT_VERDE, MS_NOGUEIRA);
        fase = F_ABERTURA; mesa_feita = false; mesa();
        memcpy(antes, mesa_pronta, sizeof antes);
        // (um pixel de cada marca: a cantoneira da primeira casa de cada fila, o aro do pote, a ponta do losango)
        const int m = R_DADO + 6;
        int casa_c = (LINHA_CIMA - m) * GFX_W + SLOT_X(0) - m, casa_b = (LINHA_BAIXO - m) * GFX_W + SLOT_X(0) - m;
        int pote_i = (CENTRO + 10) * GFX_W + POTE_X + 11, brasao_i = CENTRO * GFX_W + GFX_W / 2 - 40;
        #define ESTAMPA_EM(f) (fase = (f), mesa_estampa(), t_relogio = fmodf(t_relogio + 2 * ESTAMPA_T, 900), mesa_estampa())
        const uint16_t *e = ESTAMPA_EM(F_ABERTURA);
        CONFERE(e == mesa_pronta, "estampa: fora da partida (o menu), a mesa pronta sem nada");
        e = ESTAMPA_EM(F_ROLANDO);
        CONFERE(e != mesa_pronta && e[casa_c] != antes[casa_c] && e[casa_b] != antes[casa_b] && e[pote_i] != antes[pote_i]
                && e[brasao_i] != antes[brasao_i], "estampa: os dados rolando, as casas das duas filas, o lugar do pote e o brasao");
        int marcados = 0;
        for (int i = 0; i < GFX_W * GFX_H; i++) marcados += e[i] != antes[i];
        CONFERE(marcados > 300 && marcados < 2500, "estampa: so uns pontos do feltro (%d)", marcados);
        CONFERE(!memcmp(antes, mesa_pronta, sizeof antes), "estampa: a mesa pronta fica como foi pintada");
        e = ESTAMPA_EM(F_APOSTA);
        CONFERE(e[brasao_i] == antes[brasao_i] && e[casa_c] != antes[casa_c] && e[pote_i] != antes[pote_i],
                "estampa: na aposta (texto e botoes no meio) o brasao sai; as casas e o pote ficam");
        e = ESTAMPA_EM(F_JOGA);
        CONFERE(e[brasao_i] == antes[brasao_i], "estampa: com o menu de quem joga no meio, sem brasao");
        cpu = 1;                                 // a maquina joga com a mesa limpa
        e = ESTAMPA_EM(F_JOGA);
        CONFERE(anuncia_maquina() && e[brasao_i] != antes[brasao_i], "estampa: a maquina jogando (sem menu), o brasao fica");
        cpu = 0;
        e = ESTAMPA_EM(F_ORDEM);
        CONFERE(e[casa_b] == antes[casa_b] && e[casa_c] != antes[casa_c] && e[brasao_i] == antes[brasao_i],
                "estampa: montando, as casas somem da linha de quem monta (a de baixo) e ficam na outra");
        vez = 1;
        e = ESTAMPA_EM(F_ORDEM);
        CONFERE(e[casa_c] == antes[casa_c] && e[casa_b] != antes[casa_b], "estampa: e da de cima, quando quem monta e o de cima");
        vez = 0;
        fase = F_ROLANDO; mesa_estampa(); t_relogio = fmodf(t_relogio + 2 * ESTAMPA_T, 900); mesa_estampa();
        fase = F_APOSTA; mesa_estampa(); t_relogio += ESTAMPA_T / 2;
        e = mesa_estampa();
        int meio = 0, cheio = 0;
        for (int x = GFX_W / 2 - 40; x <= GFX_W / 2 + 40; x++)
            for (int y = CENTRO - 20; y <= CENTRO + 20; y++) meio += e[y * GFX_W + x] != antes[y * GFX_W + x];
        t_relogio += 2 * ESTAMPA_T;
        e = ESTAMPA_EM(F_ROLANDO);
        for (int x = GFX_W / 2 - 40; x <= GFX_W / 2 + 40; x++)
            for (int y = CENTRO - 20; y <= CENTRO + 20; y++) cheio += e[y * GFX_W + x] != antes[y * GFX_W + x];
        CONFERE(meio > cheio / 5 && meio < cheio * 4 / 5, "estampa: o brasao sai no pontilhado (%d de %d pontos no meio do caminho)", meio, cheio);
        for (int f = F_PREMIO; f <= F_LOJA; f++) {
            if (f != F_PREMIO && f != F_FIM && f != F_LOJA) continue;
            e = ESTAMPA_EM(f);
            CONFERE(e == mesa_pronta, "estampa: nada no premio, no fim da partida nem na loja (fase %d)", f);
        }
        aplica_estilo(FT_GALAXIA, MS_NOGUEIRA);  // um feltro com desenho proprio no meio
        fase = F_ROLANDO; mesa_feita = false; mesa();
        memcpy(antes, mesa_pronta, sizeof antes);
        e = ESTAMPA_EM(F_ROLANDO);
        CONFERE(e[casa_c] != antes[casa_c] && e[brasao_i] == antes[brasao_i], "estampa: no feltro Galaxia, as casas sim, o brasao nao");
        #undef ESTAMPA_EM
        aplica_estilo(feltro0, mesa0);
        fase = F_ABERTURA; mesa_estampa(); t_relogio = fmodf(t_relogio + 2 * ESTAMPA_T, 900); mesa_estampa();
        fase = fs; vez = vz; baixo = bx; modo = md; cpu = cp; t_relogio = tr; t_anuncio = ta;
        mesa_feita = false;
    }

    // O lance da aposta: a etiqueta guarda o botao apertado, fica enquanto a
    // aposta durar, some depois, nao entra na coluna do pote e da a vez ao
    // numero que sobe do placar.
    {
        int fs = fase, md = modo, cp = cpu, bx = baixo;
        modo = M_DOIS; cpu = 0; baixo = 0;
        lance_marca(0, OP_APOSTAR25, "apostou %d", 25);
        lance_marca(1, OP_PASSAR, "passou", 0);
        CONFERE(lance_op[0] == OP_APOSTAR25 && lance_op[1] == OP_PASSAR && !strcmp(lance_txt[0], "apostou 25") && t_lance[1] == LANCE_T,
                "lance: a etiqueta guarda o texto e o botao apertado");
        fase = F_APOSTA;
        for (int i = 0; i < 300; i++) dado_passo(1 / 60.0f);
        CONFERE(fase == F_APOSTA && t_lance[0] > 0 && t_lance[0] <= LANCE_FICA && t_lance[1] > 0,
                "lance: fica enquanto a aposta durar (%.2f depois de 5 s)", t_lance[0]);
        for (int j = 0; j < 2; j++) {
            int x, y, w;
            lance_caixa(j, &x, &y, &w);
            CONFERE(x + w <= PLACAR_X + 32 && x + w < POTE_X - 12, "lance: a etiqueta de %d nao entra na coluna do pote (vai ate %d)", j, x + w);
            CONFERE(j == baixo ? y + LANCE_H <= zona(j) - 24 + 2 : y >= zona(j) + 24 - 2, "lance: presa na beira de dentro do placar de %d (y %d)", j, y);
        }
        int x, y, w;
        lance_caixa(0, &x, &y, &w);
        n_flut = 0;
        CONFERE(!lance_sob_numero(x, y, w), "lance: sem numero subindo, a etiqueta aparece");
        flutua(PLACAR_X, zona(0) - 30, -1, C_OURO, 0, "+%d", 4);
        CONFERE(n_flut == 1 && lance_sob_numero(x, y, w), "lance: o numero que sobe do placar passa na frente");
        flut[0].atraso = 0.5f;
        CONFERE(!lance_sob_numero(x, y, w), "lance: o numero que ainda nao saiu nao esconde a etiqueta");
        n_flut = 0;
        flutua(SLOT_X(0), zona(0) - R_DADO - 10, -1, C_OURO, 0, "+%d", 4);
        CONFERE(!lance_sob_numero(x, y, w), "lance: o numero de um dado longe dela nao a esconde");
        n_flut = 0;
        fase = F_FIM;
        for (int i = 0; i < 60; i++) dado_passo(1 / 60.0f);
        CONFERE(t_lance[0] <= 0 && t_lance[1] <= 0, "lance: acabada a aposta, a etiqueta some (%.2f)", t_lance[0]);
        fase = fs; modo = md; cpu = cp; baixo = bx;
    }

    // O dado escolhido voa da mao para o lugar (e volta): nunca nos dois.
    for (int i = 0; i < MAO; i++) { ordv_ord[i] = -1; ordv_desde[i] = -1; }
    t_relogio = 10;
    int de = -1;
    CONFERE(ordem_voo(0, -1, &de) == 0, "na mao: parado");
    float q = ordem_voo(0, 2, &de);
    CONFERE(q > 0 && q < 0.05f && de == 2, "escolhido: ja sai da mao para o lugar 3 (%.2f, %d)", q, de);
    t_relogio = 10 + ORD_VOO_T / 2;
    q = ordem_voo(0, 2, &de);
    CONFERE(q > 0.4f && q < 0.6f && de == 2, "no meio do voo (%.2f)", q);
    t_relogio = 10 + ORD_VOO_T + 0.01f;
    CONFERE(ordem_voo(0, 2, &de) == 1, "chegou ao lugar");
    CONFERE(ordem_voo(0, 1, &de) == 1 && de == 1, "so mudou de lugar: nao voa");
    q = ordem_voo(0, -1, &de);
    CONFERE(q < 1 && q > 0.95f && de == 1, "tirado: ja volta do lugar 2 (%.2f, %d)", q, de);
    t_relogio += ORD_VOO_T / 2;
    q = ordem_voo(0, -1, &de);
    CONFERE(q > 0.4f && q < 0.6f && de == 1, "voltando (%.2f)", q);
    t_relogio += ORD_VOO_T;
    CONFERE(ordem_voo(0, -1, &de) == 0, "de volta na mao");

    // Dois na mesma mesa: o rosto de cada um e as dicas do controle de quem joga.
    perfil_t guarda[N_PERFIS];
    int pa = perfil_atual;
    memcpy(guarda, perfis, sizeof guarda);
    memset(perfis, 0, sizeof perfis);
    perfil_atual = -1;
    int dp[2] = { dois_perfil[0], dois_perfil[1] };
    dois_perfil[0] = dois_perfil[1] = -1;
    CONFERE(retrato_dois(0) == -1 && retrato_dois(1) == -1, "sem perfil: os dois com a silhueta");
    CONFERE(!strcmp(dois_nome(0), "VISITANTE 1") && !strcmp(dois_nome(1), "VISITANTE 2"), "dois visitantes: 1 e 2");
    snprintf(perfis[1].nome, sizeof perfis[1].nome, "ANA"); perfis[1].avatar = 3;
    perfil_atual = 1;
    CONFERE(retrato_dois(0) == -1 && retrato_dois(1) == -1, "o perfil em uso nao entra sozinho: so o escolhido");
    dois_perfil[1] = 1;
    CONFERE(retrato_dois(0) == -1 && retrato_dois(1) == RETRATO_AVATAR + 3, "o JOGADOR 2 escolheu a ANA: o avatar dela");
    CONFERE(!strcmp(dois_nome(0), "VISITANTE") && !strcmp(dois_nome(1), "ANA"), "um visitante so: sem numero (%s, %s)", dois_nome(0), dois_nome(1));
    snprintf(perfis[0].nome, sizeof perfis[0].nome, "BIA"); perfis[0].avatar = 5;
    dois_perfil[0] = 0;
    CONFERE(retrato_dois(0) == RETRATO_AVATAR + 5 && retrato_dois(1) == RETRATO_AVATAR + 3, "dois perfis: cada um com o seu");
    dois_perfil[0] = 2;
    CONFERE(retrato_dois(0) == -1 && !strcmp(dois_nome(0), "VISITANTE"), "o perfil apagado vira visitante");
    // A tela da escolha: o JOGADOR 1, depois o 2; o mesmo perfil nao vale
    // para os dois; a ultima escolha volta na proxima vez.
    {
        int fase0 = fase, modo0 = modo;
        bool pl0 = perfis_lidos;
        salva_apaga("dois");
        perfis_lidos = true;
        dois_abre();
        CONFERE(fase == F_DOIS && dois_vez == 0 && dois_perfil[0] == 1 && dois_perfil[1] == 0 && dois_cur == 1,
                "a primeira vez: o perfil em uso no JOGADOR 1, o outro no 2 (%d, %d, card %d)", dois_perfil[0], dois_perfil[1], dois_cur);
        trata_tecla(KEY_LEFT);                           // BIA (0), ANA (1), visitante (2)
        CONFERE(dois_cur == 0, "a seta anda pelos cards");
        trata_tecla(KEY_ENTER);
        CONFERE(fase == F_DOIS && dois_vez == 1 && dois_perfil[0] == 0 && dois_perfil[1] == -1 && dois_cur == 2,
                "o JOGADOR 1 pegou a BIA: o 2, que estava nela, cai no visitante (card %d)", dois_cur);
        trata_tecla(KEY_RIGHT);
        CONFERE(dois_cur == 1, "a seta pula o card do JOGADOR 1 (%d)", dois_cur);
        trata_tecla(KEY_RIGHT); trata_tecla(KEY_RIGHT);
        CONFERE(dois_cur == 1, "e da a volta sem parar nele (%d)", dois_cur);
        trata_tecla('1');
        CONFERE(fase == F_DOIS && dois_perfil[1] == -1, "nem pelo numero o JOGADOR 2 pega o perfil do 1");
        trata_esc();
        CONFERE(fase == F_DOIS && dois_vez == 0 && dois_cur == 0, "ESC: de volta ao JOGADOR 1");
        trata_tecla(KEY_ENTER); trata_tecla(KEY_LEFT);   // de novo a BIA; o 2 vai do visitante para a ANA
        CONFERE(dois_vez == 1 && dois_cur == 1, "o JOGADOR 2 na ANA (%d)", dois_cur);
        trata_tecla(KEY_ENTER);
        CONFERE(fase == F_DOIS, "o ENTER logo depois da troca nao escolhe pelo JOGADOR 2 (o toque duplo)");
        dado_passo(0.35f);
        trata_tecla(KEY_ENTER);
        CONFERE(fase == F_LOJA && modo == M_DOIS && !strcmp(J[0].nome, "BIA") && !strcmp(J[1].nome, "ANA")
                && J[0].cor == C_CELESTE && J[1].cor == C_ROSA, "a partida abre com os nomes dos perfis e as cores de sempre (%s, %s)", J[0].nome, J[1].nome);
        dois_perfil[0] = dois_perfil[1] = -1;
        dois_abre();
        CONFERE(dois_perfil[0] == 0 && dois_perfil[1] == 1 && dois_cur == 0, "a ultima escolha volta escolhida");
        trata_tecla(KEY_RIGHT); trata_tecla(KEY_RIGHT); trata_tecla(KEY_ENTER);   // o 1 visitante
        dado_passo(0.35f); trata_tecla(KEY_RIGHT); trata_tecla(KEY_ENTER);        // e o 2 tambem (da ANA para o visitante)
        CONFERE(fase == F_LOJA && !strcmp(J[0].nome, "VISITANTE 1") && !strcmp(J[1].nome, "VISITANTE 2"),
                "os dois podem ser visitantes (%s, %s)", J[0].nome, J[1].nome);
        // No toque (ou no clique): o card escolhe, o do JOGADOR 1 fica apagado
        // para o 2, e o lugar do JOGADOR 1 volta a escolha dele.
        {
            int mx0 = mouse_x, my0 = mouse_y;
            dois_abre(); dado_desenha();
            dado_mouse(256 + 64, 120, 3);                // os cards: BIA (x 114), ANA (256), visitante (398)
            CONFERE(fase == F_DOIS && dois_vez == 1 && dois_perfil[0] == 1, "o toque no card escolhe: o JOGADOR 1 e a ANA (%d)", dois_perfil[0]);
            dado_desenha();
            dado_mouse(256 + 64, 120, 3);
            CONFERE(fase == F_DOIS && dois_vez == 1, "o card do JOGADOR 1 nao aceita o toque do 2");
            dado_mouse(GFX_W / 2 - 100, 240, 3);
            CONFERE(fase == F_DOIS && dois_vez == 0, "o toque no lugar do JOGADOR 1: ele escolhe de novo");
            dado_desenha(); dado_mouse(256 + 64, 120, 3);
            dado_passo(0.35f);
            dado_desenha(); dado_mouse(398 + 64, 120, 3);
            CONFERE(fase == F_LOJA && !strcmp(J[0].nome, "ANA") && !strcmp(J[1].nome, "VISITANTE"), "pelo toque: %s e %s", J[0].nome, J[1].nome);
            mouse_x = mx0; mouse_y = my0; armada.ativo = false;
        }
        memset(perfis[1].nome, 0, sizeof perfis[1].nome);                         // a ANA apagada
        dois_perfil[0] = 0; dois_perfil[1] = 1; dois_grava();
        dois_abre();
        CONFERE(dois_perfil[0] == 0 && dois_perfil[1] == -1, "o perfil apagado nao volta escolhido");
        trata_esc();
        CONFERE(fase == F_ABERTURA && menu_cur == MN_DOIS, "ESC no JOGADOR 1: de volta ao menu");
        memset(perfis, 0, sizeof perfis);                // sem perfil nenhum: um ENTER so
        dois_abre();
        CONFERE(fase == F_DOIS && dois_perfil[0] == -1 && dois_perfil[1] == -1 && dois_cur == 0, "sem perfis: os dois visitantes");
        trata_tecla(KEY_ENTER);
        CONFERE(fase == F_LOJA && modo == M_DOIS && !strcmp(J[0].nome, "VISITANTE 1"), "sem perfis: um ENTER comeca");
        salva_apaga("dois");
        fase = fase0; modo = modo0; perfis_lidos = pl0;
    }
    dois_perfil[0] = dp[0]; dois_perfil[1] = dp[1];
    memcpy(perfis, guarda, sizeof guarda);
    perfil_atual = pa;
    modo = M_DOIS; cpu = 0; fase = F_JOGA; vez = 1; ctrl_aberto = false;
    dado_controle(CONTROLE_XBOX); dado_controle_de(0, CONTROLE_XBOX); dado_controle_de(1, CONTROLE_PS);
    CONFERE(dica_estilo() == CONTROLE_PS, "dois controles, vez do JOGADOR 2: as dicas do controle dele");
    vez = 0;
    CONFERE(dica_estilo() == CONTROLE_XBOX, "dois controles, vez do JOGADOR 1: as dicas do controle dele");
    vez = 1; dado_controle_de(0, CONTROLE_NENHUM);
    CONFERE(dica_estilo() == CONTROLE_XBOX, "um controle so: as dicas do ultimo usado");
    dado_controle_de(0, CONTROLE_XBOX); dado_controle(CONTROLE_NENHUM);
    CONFERE(dica_estilo() == CONTROLE_NENHUM, "no teclado: as dicas mostram as teclas");
    modo = M_UM; dado_controle(CONTROLE_XBOX);
    CONFERE(dica_estilo() == CONTROLE_XBOX, "fora dos 2 jogadores: o ultimo controle usado");
    dado_controle(CONTROLE_NENHUM); dado_controle_de(0, CONTROLE_NENHUM); dado_controle_de(1, CONTROLE_NENHUM);
    modo = M_DOIS;

    // A vinheta do dado muito bom: valendo 10 pontos ou mais, ou a face
    // maxima de um dado de 8 lados ou mais; nunca um dado anulado, nem na hora
    // da verdade, nem no online. E o veredito espera a luz voltar.
    {
        int modo0 = modo, fase0 = fase, hora0 = hora, vez0 = vez, cpu0 = cpu;
        modo = M_DOIS; cpu = 0; hora = 0; t_vinheta = -1;
        limpa(); joga(0, D_D6, 6);
        CONFERE(!dado_muito_bom(0, 0), "vinheta: o 6 do D6 nao e muito bom (face maxima so de D8 em diante)");
        limpa(); joga(0, D_D8, 8);
        CONFERE(dado_muito_bom(0, 0), "vinheta: o 8 do D8 (face maxima)");
        limpa(); joga(0, D_D8, 7);
        CONFERE(!dado_muito_bom(0, 0), "vinheta: o 7 do D8 nao");
        limpa(); joga(0, D_D12, 10);
        CONFERE(dado_muito_bom(0, 0), "vinheta: o 10 do D12 (10 pontos)");
        limpa(); joga(0, D_D20, 9);
        CONFERE(!dado_muito_bom(0, 0), "vinheta: o 9 do D20 nao");
        limpa(); joga(0, D_D20, 12); joga(0, D_D20, 5);             // o segundo nao subiu: os dois anulados
        CONFERE(F[0].est[0] == V_ANULADO || F[0].est[1] == V_ANULADO, "vinheta: a mesa do teste tem um anulado");
        for (int k = 0; k < 2; k++)
            if (F[0].est[k] != V_VALIDO) CONFERE(!dado_muito_bom(0, k), "vinheta: dado anulado nunca (posicao %d)", k);
        limpa(); joga(1, D_D20, 20);
        CONFERE(dado_muito_bom(1, 0), "vinheta: vale para o oponente tambem");
        vinheta_pouso(1, 0);
        CONFERE(t_vinheta == 0 && vinheta_j == 1 && vinheta_k == 0, "vinheta: o pouso a acende");
        CONFERE(vinheta_env() == 0 && vinheta_pop(1, 0) == 0 && vinheta_pop(0, 0) == 0, "vinheta: comeca do zero");
        t_vinheta = 0.5f;
        CONFERE(vinheta_env() == 1 && vinheta_pop(1, 0) > 0.2f && vinheta_pop(1, 1) == 0, "vinheta: no meio, a luz inteira e so o dado dela maior");
        // o veredito espera: com a luz acesa, a fase nao anda; apagada, anda
        fase = F_VEREDITO; vez = 1; ver_tipo = 0; t_fase = 5; F[1].n = 2; F[1].lancados = 1; t_vinheta = 1.0f;
        dado_passo(1 / 60.0f);
        CONFERE(fase == F_VEREDITO && t_vinheta > 1.0f, "vinheta: o veredito espera a luz (fase %d)", fase);
        for (int i = 0; i < 200 && fase == F_VEREDITO; i++) dado_passo(1 / 60.0f);
        CONFERE(fase != F_VEREDITO && t_vinheta < 0, "vinheta: a luz volta e o jogo segue (fase %d, t %.2f)", fase, t_vinheta);
        // uma tecla no veredito apaga a luz junto
        fase = F_VEREDITO; t_fase = 0; t_vinheta = 0.3f; F[1].lancados = 1;
        trata_tecla(KEY_ENTER);
        CONFERE(t_vinheta < 0, "vinheta: a tecla que adianta o veredito apaga a luz");
        t_vinheta = -1; hora = 1;
        vinheta_pouso(1, 0);
        CONFERE(t_vinheta < 0, "vinheta: na hora da verdade nao entra");
        hora = 0; modo = M_ONLINE;
        vinheta_pouso(1, 0);
        CONFERE(t_vinheta < 0, "vinheta: no online nao entra");
        modo = modo0; fase = fase0; hora = hora0; vez = vez0; cpu = cpu0; t_vinheta = -1;
        limpa();
    }
    // A fala fica na mesa pelo tamanho dela (em letras, com acento contando uma).
    CONFERE(fabsf(fala_tempo("Ah.") - (FALA_BASE + 3 * FALA_LETRA)) < 0.001f, "fala curta: %.2f s", fala_tempo("Ah."));
    CONFERE(fabsf(fala_tempo("É") - (FALA_BASE + FALA_LETRA)) < 0.001f, "fala: a letra acentuada conta uma (%.2f s)", fala_tempo("É"));
    CONFERE(fala_tempo("5º andar. Meus clientes começam a apostar em você.") > 4.5f, "fala comprida do chefe: fica mais (%.2f s)",
            fala_tempo("5º andar. Meus clientes começam a apostar em você."));
    CONFERE(fala_tempo("Toquei no trevo três vezes antes de sentar, e mais uma, e outra, e outra.") == FALA_TETO, "fala: o teto");
    // A virada: a cara virada so aparece depois do instante da virada, dentro do anuncio.
    t_virada = VIRADA_DUR;
    CONFERE(!virada_a_vista(), "virada: no comeco do anuncio o chefe ainda esta calmo");
    t_virada = VIRADA_DUR - VIRADA_TV - 0.01f;
    CONFERE(virada_a_vista(), "virada: depois do instante, a cara virada");
    t_virada = 0;
    CONFERE(virada_a_vista(), "virada: acabado o anuncio, a cara virada fica");
}

// A linha da opcao o no painel de opcoes agora (-1: nao esta nele).
static int som_linha_de(int o)
{
    int op[OP_N], n = som_opcoes(op);
    for (int i = 0; i < n; i++) if (op[i] == o) return SOM_CANAIS + i;
    return -1;
}

// A janela de mentira do teste do painel de opcoes (dado_janela).
static bool jt_cheia;
static int  jt_mesa;
static bool jt_e_cheia(void) { return jt_cheia; }
static void jt_alterna(void) { jt_cheia = !jt_cheia; }
static int  jt_mesa_agora(void) { return jt_mesa; }
static void jt_muda(int d) { jt_mesa += d; if (jt_mesa < 50) jt_mesa = 50; if (jt_mesa > 100) jt_mesa = 100; }

// Os dados que ja vem da loja com adesivos deles (o Adesivado e a Colcha de Retalhos).
static bool vem_adesivado(int t) { return t == D_ADESIVADO || t == D_MAIS_ADESIVADO || t == D_COLCHA; }
int main(void)
{
    natal_forcado = 0;                   // a epoca nao depende do dia em que o teste roda
    desfecho_t d;

    // Espinhoso: com 3 ou 4 tira 4 do oponente (e vale para o dono).
    limpa();
    joga(0, D_MARTELO, 4);
    joga(1, D_D6, 6);
    d = fim();
    CONFERE(d.total[1] == 2, "Espinhoso 4: oponente devia ficar com 2, ficou %d", d.total[1]);
    CONFERE(d.total[0] == 4, "Espinhoso 4: dono devia fazer 4, fez %d", d.total[0]);
    limpa();
    joga(0, D_MARTELO, 3);
    joga(1, D_D6, 6);
    d = fim();
    CONFERE(d.total[1] == 2 && d.total[0] == 3, "Espinhoso 3: tira 4 (%d x %d)", d.total[0], d.total[1]);
    limpa();
    joga(0, D_MARTELO, 2);
    joga(1, D_D6, 6);
    d = fim();
    CONFERE(d.total[1] == 6 && d.total[0] == 2, "Espinhoso 2: nao tira nada (%d x %d)", d.total[0], d.total[1]);

    // Maldito: soma para o dono e tira o mesmo do oponente.
    limpa();
    joga(0, D_MALDICAO, 3);
    joga(1, D_D8, 8);
    d = fim();
    CONFERE(d.total[0] == 3 && d.total[1] == 5, "Maldito 3: esperava 3 x 5, deu %d x %d", d.total[0], d.total[1]);

    // Semente: seus dados somam 12 ou mais, +6.
    limpa();
    joga(0, D_SEMENTE, 2); joga(0, D_D6, 4); joga(0, D_D8, 6);
    d = fim();
    CONFERE(d.total[0] == 12 + 6, "Semente com 12: esperava 18, deu %d", d.total[0]);
    limpa();
    joga(0, D_SEMENTE, 2); joga(0, D_D6, 4); joga(0, D_D8, 5);
    d = fim();
    CONFERE(d.total[0] == 11, "Semente com 11: esperava 11, deu %d", d.total[0]);

    // Trevo: 4 vale 12; 1 a 3, zero.
    limpa();
    joga(0, D_TREVO, 4);
    d = fim();
    CONFERE(d.total[0] == 12, "Trevo 4: esperava 12, deu %d", d.total[0]);
    limpa();
    joga(0, D_TREVO, 3);
    d = fim();
    CONFERE(d.total[0] == 0, "Trevo 3: esperava 0, deu %d", d.total[0]);

    // Par: igual ao ultimo que vale, +6.
    limpa();
    joga(0, D_D4, 3); joga(0, D_PAR, 3);
    d = fim();
    CONFERE(d.total[0] == 3 + 3 + 6, "Par: esperava 12, deu %d", d.total[0]);

    // Pirata: com 7 ou 8 tira 4 do oponente, sem ficar com eles; com 6, nao.
    limpa();
    joga(0, D_PIRATA, 7);
    joga(1, D_D8, 8);
    d = fim();
    CONFERE(d.total[0] == 7 && d.total[1] == 4, "Pirata 7: esperava 7 x 4, deu %d x %d", d.total[0], d.total[1]);
    limpa();
    joga(0, D_PIRATA, 6);
    joga(1, D_D8, 8);
    d = fim();
    CONFERE(d.total[0] == 6 && d.total[1] == 8, "Pirata 6: esperava 6 x 8, deu %d x %d", d.total[0], d.total[1]);

    // Agouro: 5 ou menos derruba a sequencia; 6, nao.
    limpa();
    joga(0, D_D6, 5);
    joga(0, D_MALDITO, 5);
    CONFERE(F[0].est[0] == V_ANULADO && F[0].est[1] == V_ANULADO, "Agouro 5 devia anular a sequencia");
    limpa();
    joga(0, D_D6, 5);
    joga(0, D_MALDITO, 6);
    CONFERE(F[0].est[0] == V_VALIDO && F[0].est[1] == V_VALIDO, "Agouro 6 nao devia anular");

    // Copiador 4: cada outro 4 ganha +4.
    limpa();
    joga(0, D_COPIADOR, 4);
    joga(0, D_D6, 4);
    joga(0, D_D8, 4);
    joga(0, D_D8, 7);
    d = fim();
    CONFERE(d.total[0] == 4 + 8 + 8 + 7, "Copiador: esperava 27, deu %d", d.total[0]);

    // Copiador anulado nao da nada.
    limpa();
    joga(0, D_D8, 5);
    joga(0, D_COPIADOR, 3);          // menor: anula os dois
    joga(0, D_D6, 3);
    d = fim();
    CONFERE(d.total[0] == 3, "Copiador anulado: esperava 3, deu %d", d.total[0]);

    // Jackpot: so contam os dados iguais a ele. Tres 5 ao lado de um Jackpot
    // com 1 nao valem nada.
    limpa();
    joga(0, D_JACKPOT, 1);
    joga(0, D_D6, 5);
    joga(0, D_D6, 5);
    joga(0, D_D8, 5);
    d = fim();
    CONFERE(d.total[0] == 1 + 15, "Jackpot 1 com tres 5: esperava 16, deu %d", d.total[0]);
    bool viu = false;
    for (int i = 0; i < n_ev; i++) if (ev[i].tipo == EV_JACKPOT || (ev[i].tipo == EV_EXTRA && ev[i].de_k == 0)) viu = true;
    CONFERE(!viu, "Jackpot 1 com tres 5: nao devia agir");
    // Jackpot 2, d6 3, d6 3: os dois d6 sao iguais entre si, mas nao a ele.
    limpa();
    joga(0, D_JACKPOT, 2);
    joga(0, D_D6, 3);
    joga(0, D_D6, 3);
    CONFERE(poder_armado(0, 0) == 0, "Jackpot 2 com dois 3: nao devia acender");
    d = fim();
    CONFERE(d.total[0] == 2 + 3 + 3, "Jackpot 2 com dois 3: esperava 8, deu %d", d.total[0]);
    // Jackpot 2, d6 2, d6 3: o d6 com 2 e igual a ele, +4.
    limpa();
    joga(0, D_JACKPOT, 2);
    joga(0, D_D6, 2);
    CONFERE(poder_armado(0, 0) == 1, "Jackpot 2 com um 2: devia acender");
    joga(0, D_D6, 3);
    d = fim();
    CONFERE(d.total[0] == 2 + 2 + 3 + 4, "Jackpot 2 com um 2: esperava 11, deu %d", d.total[0]);
    // Jackpot 2 com dois 2: tres com ele, +10 e o evento.
    limpa();
    joga(0, D_JACKPOT, 2);
    joga(0, D_D6, 2);
    joga(0, D_D8, 2);
    d = fim();
    CONFERE(d.total[0] == 6 + 10, "Jackpot 2 com dois 2: esperava 16, deu %d", d.total[0]);
    viu = false;
    for (int i = 0; i < n_ev; i++) if (ev[i].tipo == EV_JACKPOT) viu = true;
    CONFERE(viu, "Jackpot com trinca: faltou o evento");

    // Jackpot contando ele mesmo na trinca.
    limpa();
    joga(0, D_D4, 3);
    joga(0, D_JACKPOT, 3);
    joga(0, D_D6, 3);
    d = fim();
    CONFERE(d.total[0] == 9 + 10, "Jackpot na trinca: esperava 19, deu %d", d.total[0]);

    // So dois iguais: +4.
    limpa();
    joga(0, D_JACKPOT, 2);
    joga(0, D_D6, 2);
    joga(0, D_D6, 5);
    d = fim();
    CONFERE(d.total[0] == 9 + 4, "Jackpot com dois iguais: esperava 13, deu %d", d.total[0]);
    // Nenhum igual: nada.
    limpa();
    joga(0, D_JACKPOT, 2);
    joga(0, D_D6, 3);
    joga(0, D_D6, 5);
    d = fim();
    CONFERE(d.total[0] == 10, "Jackpot sem iguais: esperava 10, deu %d", d.total[0]);

    // Trinca sem Jackpot, nada.
    limpa();
    joga(0, D_D6, 4);
    joga(0, D_D6, 4);
    joga(0, D_D6, 4);
    d = fim();
    CONFERE(d.total[0] == 12, "Trinca sem Jackpot: esperava 12, deu %d", d.total[0]);

    // Um dado ataca antes de cair: quando um poder vai anular um dado do
    // oponente que tem um ataque armado, o ataque dele vem antes. O Laser 6
    // mira o Carrasco 4, e o Carrasco 4 mira o Laser: os dois caem, quem quer
    // que tenha aberto a rodada.
    for (int p = 0; p < 2; p++) {
        limpa();
        primeiro = p;
        joga(1, D_D4, 2);
        joga(1, D_LASER, 6);
        joga(0, D_CARRASCO, 4);
        d = fim();
        CONFERE(d.est[1][1] == V_ANULADO && d.est[0][0] == V_ANULADO,
                "Laser x Carrasco (abre o %d): os dois deviam cair (%d, %d)", p, d.est[1][1], d.est[0][0]);
        CONFERE(d.total[1] == 2 && d.total[0] == 0, "Laser x Carrasco (abre o %d): %d x %d", p, d.total[0], d.total[1]);
        // e o ataque de quem ia cair aparece antes do que o derruba
        int ic = -1, il = -1;
        for (int i = 0; i < n_ev; i++) {
            if (ev[i].tipo == EV_ANULA && ev[i].de_j == 0 && ic < 0) ic = i;
            if (ev[i].tipo == EV_ANULA && ev[i].de_j == 1 && il < 0) il = i;
        }
        if (p == 1) CONFERE(ic >= 0 && il > ic, "Laser x Carrasco: o Carrasco devia agir antes de cair (%d, %d)", ic, il);
    }
    // Quem cai sem ataque armado nao reage: o Carrasco com 2 so cai.
    limpa();
    primeiro = 1;
    joga(1, D_LASER, 6);
    joga(0, D_CARRASCO, 2);
    d = fim();
    CONFERE(d.est[0][0] == V_ANULADO && d.est[1][0] == V_VALIDO, "Laser x Carrasco 2: so o Carrasco cai");
    // Tirar pontos tambem e ataque: o Espinhoso 4 que o Laser derruba ainda tira 4.
    limpa();
    primeiro = 1;
    joga(1, D_LASER, 6);
    joga(1, D_D8, 8);
    joga(0, D_MARTELO, 4);
    d = fim();
    CONFERE(d.est[0][0] == V_ANULADO && d.total[1] == 6 + 8 - 4,
            "Laser x Espinhoso: o Espinhoso devia tirar 4 antes de cair (%d)", d.total[1]);

    // Egoista: anula os anteriores ao chegar e os que vierem depois; o Escudo resiste.
    limpa();
    joga(0, D_D6, 2);
    joga(0, D_ESCUDO, 3);
    joga(0, D_EGOISTA, 9);
    CONFERE(F[0].est[0] == V_ANULADO, "Egoista: devia anular o d6 anterior");
    CONFERE(F[0].est[1] == V_VALIDO, "Egoista: o Escudo devia resistir");
    CONFERE(F[0].est[2] == V_VALIDO, "Egoista: devia valer");
    joga(0, D_D12, 11);
    CONFERE(F[0].est[3] == V_ANULADO, "Egoista: devia anular o dado de depois");
    d = fim();
    CONFERE(d.total[0] == 3 + 9, "Egoista: esperava 12, deu %d", d.total[0]);

    // Egoista nao cai na queda da fila.
    limpa();
    joga(0, D_D12, 12);
    joga(0, D_EGOISTA, 1);
    CONFERE(F[0].est[1] == V_VALIDO, "Egoista 1 depois de 12: nao devia cair");
    CONFERE(F[0].est[0] == V_ANULADO, "Egoista 1 depois de 12: o 12 devia ser anulado por ele");

    // O Egoista e nao anulavel: o Carrasco com 4 nao derruba ele.
    limpa();
    joga(1, D_EGOISTA, 8);
    joga(0, D_CARRASCO, 4);
    d = fim();
    CONFERE(d.est[1][0] == V_VALIDO, "Carrasco nao devia anular o Egoista");
    CONFERE(d.total[1] == 8, "Egoista atacado: esperava 8, deu %d", d.total[1]);
    // Nem cai na queda da sequencia diante de um Teimoso maior (os dois ficam).
    limpa();
    joga(0, D_TEIMOSO, 6);
    joga(0, D_EGOISTA, 3);
    CONFERE(F[0].est[0] == V_VALIDO && F[0].est[1] == V_VALIDO, "Egoista 3 depois do Teimoso 6: os dois ficam");

    // E o risco depois dele e total (a IA usa isso para parar).
    limpa();
    joga(0, D_EGOISTA, 6);
    F[0].tipo[1] = D_D20; F[0].n = 2;
    CONFERE(risco(0) == 100, "risco depois do Egoista devia ser 100, deu %d", risco(0));

    // Moeda da sorte: 1 da +1 nos impares (ela inclusive), 2 da +1 nos pares.
    limpa();
    joga(0, D_SORTE, 1);
    joga(0, D_D6, 3);
    joga(0, D_D6, 4);
    d = fim();
    CONFERE(d.total[0] == (1 + 1) + (3 + 1) + 4, "Moeda 1: esperava 10, deu %d", d.total[0]);
    limpa();
    joga(0, D_SORTE, 2);
    joga(0, D_D6, 3);
    joga(0, D_D6, 4);
    d = fim();
    CONFERE(d.total[0] == (2 + 1) + 3 + (4 + 1), "Moeda 2: esperava 11, deu %d", d.total[0]);

    // Viciado: o veredito conta os dois lances.
    limpa();
    F[0].descarte[0] = 2;
    joga(0, D_VICIADO, 5);
    CONFERE(strstr(veredito, "5 e 2") != NULL, "Viciado: veredito devia citar os dois lances: %s", veredito);

    // ---- Apostas -------------------------------------------------------
    // Dobrar completo: A aposta 10, B cobre e sobe 10, A paga 10.
    aposta_zera(100, 100);
    executa(OP_APOSTAR10);
    executa(OP_AUMENTAR);
    CONFERE(a_pagar == 10, "dobrar completo: A devia pagar 10, paga %d", a_pagar);
    CONFERE(J[1].fichas == 80 && pote == 30, "dobrar completo: B %d, pote %d", J[1].fichas, pote);
    executa(OP_PAGAR);
    CONFERE(J[0].fichas == 80 && J[1].fichas == 80 && pote == 40,
            "dobrar completo: A %d B %d pote %d", J[0].fichas, J[1].fichas, pote);

    // Dobrar parcial: B tem 30 contra a aposta de 25; cobre 25 e sobe so 5.
    aposta_zera(100, 30);
    executa(OP_APOSTAR25);
    int op[4], n_op = opcoes(op);
    char rot[24] = "";
    for (int i = 0; i < n_op; i++) if (op[i] == OP_AUMENTAR) rotulo_op(op[i], rot, sizeof rot);
    CONFERE(!strcmp(rot, "subir 5"), "dobrar parcial: rotulo devia ser 'subir 5', foi '%s'", rot);
    executa(OP_AUMENTAR);
    CONFERE(J[1].fichas == 0, "dobrar parcial: B devia ficar com 0, ficou %d", J[1].fichas);
    CONFERE(a_pagar == 5, "dobrar parcial: A devia pagar 5, paga %d", a_pagar);
    executa(OP_PAGAR);
    CONFERE(J[0].fichas == 70 && pote == 60, "dobrar parcial: A %d pote %d", J[0].fichas, pote);

    // Limitado pelo rival: A aposta 25 e fica com 3; B so pode subir 3.
    aposta_zera(28, 100);
    executa(OP_APOSTAR25);
    executa(OP_AUMENTAR);
    CONFERE(a_pagar == 3 && J[1].fichas == 72, "limite do rival: a pagar %d, B %d", a_pagar, J[1].fichas);
    executa(OP_PAGAR);
    CONFERE(J[0].fichas == 0 && pote == 56, "limite do rival: A %d pote %d", J[0].fichas, pote);

    // Sem nada para subir alem de cobrir, nao ha opcao de dobrar.
    aposta_zera(100, 25);
    executa(OP_APOSTAR25);
    n_op = opcoes(op);
    bool tem_dobrar = false;
    for (int i = 0; i < n_op; i++) tem_dobrar |= op[i] == OP_AUMENTAR;
    CONFERE(!tem_dobrar, "B com fichas so para cobrir nao devia poder dobrar");

    // Nunca fica saldo negativo, e o pote e sempre o que saiu dos dois.
    for (int a = 0; a <= 60; a += 3)
        for (int b = 0; b <= 60; b += 4)
            for (int abre = 0; abre < 2; abre++) {
                aposta_zera(a, b);
                executa(abre ? OP_APOSTAR25 : OP_APOSTAR10);
                if (fase != F_APOSTA) continue;
                n_op = opcoes(op);
                for (int i = 0; i < n_op; i++) if (op[i] == OP_AUMENTAR) { executa(OP_AUMENTAR); break; }
                if (fase == F_APOSTA && a_pagar) executa(OP_PAGAR);
                CONFERE(J[0].fichas >= 0 && J[1].fichas >= 0, "saldo negativo com %d x %d", a, b);
                CONFERE(J[0].fichas + J[1].fichas + pote == a + b, "fichas sumiram com %d x %d", a, b);
                CONFERE(a - J[0].fichas == b - J[1].fichas, "contribuicoes diferentes com %d x %d: %d e %d",
                        a, b, a - J[0].fichas, b - J[1].fichas);
            }

    // ---- Quem joga em segundo e passou do alvo: a vez acaba sozinha --------
    {
        int m0 = modo; modo = M_UM;
        limpa(); primeiro = 1;
        joga(1, D_D6, 4);                         // o oponente abriu com 4
        F[0].n = 3; joga(0, D_D6, 3); F[0].n = 3;
        CONFERE(!ja_vence(0), "3 x 4 ainda nao vence");
        joga(0, D_D6, 5); F[0].n = 3;
        CONFERE(ja_vence(0) && !ja_vence(1), "3 e 5 contra 4 devia vencer (e so quem joga em segundo)");
        // Empate nao encerra: ainda pode jogar.
        limpa(); primeiro = 1; joga(1, D_D6, 6); F[0].n = 3; joga(0, D_D6, 6); F[0].n = 3;
        CONFERE(!ja_vence(0), "empate nao devia encerrar a vez");
        // Um Oculto ainda escondido: o placar nao sabe, a vez segue.
        limpa(); primeiro = 1; joga(1, D_D6, 2); F[1].escondido[0] = false;
        F[0].n = 3; joga(0, D_D6, 6); F[0].n = 3;
        CONFERE(ja_vence(0), "6 x 2 devia vencer");
        F[1].escondido[0] = true;
        CONFERE(!ja_vence(0), "com um Oculto escondido a vez nao devia acabar");
        // No passo: o veredito de quem ja venceu termina o turno em vez de abrir a jogada.
        limpa(); primeiro = 1; vez = 0;
        joga(1, D_D6, 4); F[0].n = 3; joga(0, D_D6, 5); F[0].n = 3;
        vence_j = 0; t_fase = 5; fase = F_VEREDITO;
        dado_passo(1 / 60.0f);
        CONFERE(fase != F_JOGA && fase != F_VEREDITO, "passou do alvo: a vez devia acabar sozinha (fase %d)", fase);
        vence_j = -1;
        modo = m0;
    }

    // ---- Entrada da rodada ----------------------------------------------
    entrada(3, 100, 0);
    CONFERE(fase == F_FIM && venc_partida == 1, "so A sem entrada: B devia vencer (%d)", venc_partida);
    entrada(100, 4, 0);
    CONFERE(fase == F_FIM && venc_partida == 0, "so B sem entrada: A devia vencer (%d)", venc_partida);
    entrada(4, 2, 194);
    CONFERE(fase == F_FIM && venc_partida == 0, "os dois sem entrada: vence quem tem mais (%d)", venc_partida);
    entrada(1, 3, 196);
    CONFERE(fase == F_FIM && venc_partida == 1, "os dois sem entrada: vence quem tem mais (%d)", venc_partida);
    entrada(0, 0, 200);
    CONFERE(fase == F_FIM && venc_partida == 2, "os dois zerados: devia empatar (%d)", venc_partida);

    // ---- Multiplicadores se somam pelo que passa de x1 -----------------
    // Dobro antes: x2. Dobro e Fartura no mesmo dado de 2: x2 + x2 = x3.
    limpa();
    joga(0, D_DOBRO, 1);
    joga(0, D_D6, 5);
    d = fim();
    CONFERE(d.total[0] == 1 + 10, "Dobro: esperava 11, deu %d", d.total[0]);
    limpa();
    joga(0, D_FARTURA, 1);
    joga(0, D_DOBRO, 1);
    joga(0, D_D4, 2);
    d = fim();
    // Fartura 1 (x2 = 2), Dobro 1 (x2 = 2), d4 2: Dobro + Fartura = x3 = 6.
    CONFERE(d.total[0] == 2 + 2 + 6, "Dobro + Fartura: esperava 10, deu %d", d.total[0]);
    // Com o Tudo ou Nada 2 junto: +5 em cada dado, antes dos multiplicadores.
    limpa();
    joga(0, D_TUDO_NADA, 2);
    joga(0, D_FARTURA, 2);
    joga(0, D_DOBRO, 2);
    joga(0, D_D4, 2);
    d = fim();
    // Cada um vale 2 + 5 = 7; Fartura x2 em todos (sao todos 2); o d4 ainda x2 do Dobro: x3.
    CONFERE(d.total[0] == 14 + 14 + 14 + 21, "Tudo ou Nada 2 com multiplicadores: esperava 63, deu %d", d.total[0]);

    // ---- Tudo ou Nada: 2 da +5 em cada dado seu; 1 tira 5 de cada ----------
    limpa();
    joga(0, D_TUDO_NADA, 2); joga(0, D_D6, 4);
    d = fim();
    CONFERE(d.total[0] == 7 + 9, "Tudo ou Nada 2: esperava 16, deu %d", d.total[0]);
    limpa();
    joga(0, D_TUDO_NADA, 1); joga(0, D_D12, 10); joga(0, D_D20, 15);
    d = fim();
    CONFERE(d.total[0] == -4 + 5 + 10, "Tudo ou Nada 1: esperava 11, deu %d", d.total[0]);
    limpa();
    joga(0, D_D20, 18); joga(0, D_D20, 19);
    joga(0, D_TUDO_NADA, 1);                           // cai com o 19; ainda tira 5 do 18
    d = fim();
    CONFERE(d.est[0][2] == V_ANULADO && d.est[0][0] == V_VALIDO && d.total[0] == 18 - 5,
            "Tudo ou Nada 1 caido: esperava 13, deu %d", d.total[0]);

    // ---- Agouro: Teimoso e Escudo seguram, e a mensagem diz isso -------
    limpa();
    joga(0, D_TEIMOSO, 6);
    joga(0, D_MALDITO, 1);
    d = fim();
    CONFERE(d.total[0] == 6, "Agouro x Teimoso: o Teimoso devia ficar (6), deu %d", d.total[0]);
    CONFERE(strstr(veredito, "Teimoso") != NULL, "Agouro x Teimoso: veredito devia citar o Teimoso: %s", veredito);
    limpa();
    joga(0, D_D6, 5);
    joga(0, D_MALDITO, 3);
    CONFERE(strstr(veredito, "zerou a sequência") != NULL, "Agouro: veredito '%s'", veredito);

    // ---- O resultado pago e o do motor, e os eventos chegam nele --------
    for (int caso = 0; caso < 4000; caso++) {
        limpa();
        for (int j = 0; j < 2; j++) {
            int n = 1 + (int)(teste_rnd() % FILA_NORMAL);
            for (int k = 0; k < n; k++) {
                int t = (int)(teste_rnd() % D_N);
                int v = 1 + (int)(teste_rnd() % TIPO[t].lados);
                if (F[j].lancados < N_FILA) F[j].fixo[F[j].lancados] = (uint8_t)v;
                joga(j, t, v);
            }
        }
        J[0].fichas = J[1].fichas = 100; pote = 10;
        desfecho();
        for (int i = 0; i < n_ev; i++) aplica_evento(i);
        for (int j = 0; j < 2; j++)
            CONFERE(total_visivel(j) == resolvido.total[j],
                    "caso %d: eventos mostram %d, o motor paga %d (jogador %d)",
                    caso, total_visivel(j), resolvido.total[j], j);
        if (fase == F_EFEITOS) conclui_rodada();
        for (int j = 0; j < 2; j++)
            CONFERE(F[j].total == resolvido.total[j], "caso %d: pagou %d, motor %d", caso, F[j].total, resolvido.total[j]);
        if (falhas > 20) break;
    }

    // ---- Lastro: 4 a 12, cada um 1 em 9 ---------------------------------
    {
        int cont[13] = { 0 }, n = 90000, menor;
        semente = 0x1234567u;                    // o sorteio da partida, semeado
        for (int i = 0; i < n; i++) {
            int v = sorteia_valor(D_LASTRO, 0, rola, &menor);
            CONFERE(v >= 4 && v <= 12, "Lastro tirou %d", v);
            if (v >= 4 && v <= 12) cont[v]++;
        }
        for (int v = 4; v <= 12; v++)
            CONFERE(cont[v] > n / 9 * 0.94 && cont[v] < n / 9 * 1.06,
                    "Lastro: o %d saiu %d vezes em %d (esperado ~%d)", v, cont[v], n, n / 9);
        CONFERE(TIPO[D_LASTRO].raridade == RAR_LENDA, "Lastro devia ser lendario");
        CONFERE(TIPO[D_D12].raridade == RAR_RARO && TIPO[D_D20].raridade == RAR_LENDA, "D12 raro e D20 lenda");
        // Risco com barra 9: 4, 5, 6, 7 e 8 caem = 5 em 9.
        limpa();
        joga(0, D_D12, 9);
        F[0].tipo[1] = D_LASTRO; F[0].n = 2;
        CONFERE(risco(0) == 500 / 9, "Lastro com barra 9: risco %d, esperado %d", risco(0), 500 / 9);
    }

    // Todo dado que a loja vende tem preco.
    for (int i = 0; i < (int)sizeof VITRINE; i++)
        CONFERE(TIPO[VITRINE[i]].preco > 0, "%s esta na loja sem preco", TIPO[VITRINE[i]].nome);

    // ---- Dados novos: Sentinela, Vidro, Ferreiro, Pobreza, ... ------------
    {
        desfecho_t d;
        // Sentinela cai sozinha: o 6 de antes continua valendo.
        limpa();
        joga(0, D_D8, 6); joga(0, D_SENTINELA, 2);
        CONFERE(F[0].est[0] == V_VALIDO && F[0].est[1] == V_ANULADO, "Sentinela: o de antes devia ficar");
        d = fim();
        CONFERE(d.total[0] == 6 + 2, "Sentinela: o de antes ganha +2, esperava 8, deu %d", d.total[0]);
        // o de antes anulado depois (o Carrasco do oponente pega o maior): sem o +2
        limpa();
        joga(0, D_D8, 6); joga(0, D_SENTINELA, 2);
        joga(1, D_CARRASCO, 4);
        d = fim();
        CONFERE(d.est[0][0] == V_ANULADO && d.total[0] == 0, "Sentinela: o protegido anulado nao ganha (deu %d)", d.total[0]);
        // a Sentinela que fica de pe (o de antes era menor) nao da o +2
        limpa();
        joga(0, D_D6, 2); joga(0, D_SENTINELA, 3); joga(0, D_D8, 7);
        d = fim();
        CONFERE(d.total[0] == 12, "Sentinela de pe: sem +2, esperava 12, deu %d", d.total[0]);
        // Sentinela que passa a barra vale normal.
        limpa();
        joga(0, D_D6, 2); joga(0, D_SENTINELA, 3);
        d = fim();
        CONFERE(d.total[0] == 5, "Sentinela valendo: esperava 5, deu %d", d.total[0]);
        // Dado comum que cai sobre a Sentinela derruba os dois, como sempre.
        limpa();
        joga(0, D_SENTINELA, 4); joga(0, D_D4, 1);
        CONFERE(F[0].est[0] == V_ANULADO && F[0].est[1] == V_ANULADO, "queda sobre a Sentinela: os dois caem");

        // Vidro com 1: se estilhaca e derruba o de antes, como na queda.
        limpa();
        joga(0, D_D6, 5); joga(0, D_VIDRO, 1);
        CONFERE(F[0].est[0] == V_ANULADO && F[0].est[1] == V_ANULADO, "Vidro 1: devia anular ele e o anterior");
        joga(0, D_D8, 6);
        d = fim();
        CONFERE(d.total[0] == 6, "Vidro 1: esperava 6, deu %d", d.total[0]);
        // O Teimoso de antes segura o Vidro quebrado.
        limpa();
        joga(0, D_TEIMOSO, 5); joga(0, D_VIDRO, 1);
        CONFERE(F[0].est[0] == V_VALIDO && F[0].est[1] == V_ANULADO, "Vidro 1 sobre o Teimoso: o Teimoso fica");
        // Vidro com outro numero e um D8 comum.
        limpa();
        joga(0, D_VIDRO, 6);
        d = fim();
        CONFERE(d.total[0] == 6, "Vidro 6: esperava 6, deu %d", d.total[0]);
        // O Vidro quebrado sai da colecao no fim da rodada.
        limpa();
        colecao_inicial(&J[0]); colecao_inicial(&J[1]);
        J[0].col[J[0].n_col] = nova_peca(D_VIDRO); J[0].onde[J[0].n_col++] = NA_MAO;
        int nc = J[0].n_col;
        joga(0, D_VIDRO, 1);
        F[0].idx[0] = (int8_t)(nc - 1);
        memset(vis_queima, 0, sizeof vis_queima);
        recolhe_quebrados();
        bool ainda = false;
        for (int i = 0; i < J[0].n_col; i++) if (J[0].col[i].tipo == D_VIDRO) ainda = true;
        CONFERE(J[0].n_col == nc - 1 && !ainda, "Vidro quebrado devia sair da bolsa (%d dados)", J[0].n_col);
        // Saiu um dado da bolsa: os de depois descem com o pavio da Dinamite,
        // e a fila segue apontando para cada um (o resultado mostra os adesivos).
        {
            limpa();
            jogador_t *p = &J[0];
            static const uint8_t T[7] = { D_D4, D_VIDRO, D_D6, D_D6, D_D6, D_D6, D_D6 };
            p->n_col = 7;
            for (int i = 0; i < 7; i++) { p->col[i] = nova_peca(T[i]); p->onde[i] = NA_BOLSA; p->pavio[i] = 0; }
            ad_cola(&p->col[2], 6, AD_DINAMITE);
            p->pavio[2] = 6;
            memset(vis_queima, 0, sizeof vis_queima);
            joga_ad(0, 1, 1); joga_ad(0, 2, 5);
            recolhe_quebrados();
            CONFERE(p->n_col == 6 && p->col[1].tipo == D_D6 && ad_conta(&p->col[1], AD_DINAMITE) == 1,
                    "o Vidro devia sair e a Dinamite descer (%d dados)", p->n_col);
            CONFERE(p->pavio[1] == 6 && p->pavio[2] == 0, "o pavio devia descer com a Dinamite (%d, %d)", p->pavio[1], p->pavio[2]);
            CONFERE(peca_fila(0, 1) == &p->col[1] && peca_fila(0, 0) == NULL && F[0].idx[0] == IDX_SAIU,
                    "a fila devia apontar para a Dinamite (idx %d %d)", F[0].idx[0], F[0].idx[1]);
            // O premio que tira um dado da bolsa (tira_da_bolsa) tambem.
            p->pavio[0] = 0; p->pavio[1] = 4;
            cosmo_recem[0][1] = true;
            tira_da_bolsa(0, 0);
            CONFERE(p->n_col == 5 && ad_conta(&p->col[0], AD_DINAMITE) == 1 && p->pavio[0] == 4 && cosmo_recem[0][0]
                    && !cosmo_recem[0][1], "tirar um dado devia descer o pavio e a marca (%d)", p->pavio[0]);
            memset(cosmo_recem, 0, sizeof cosmo_recem);
            memset(p->pavio, 0, sizeof p->pavio);
        }
        // A Ventania nao conserta o vidro quebrado.
        limpa();
        joga(0, D_VIDRO, 1);
        joga_com(0, D_VENTANIA, 9, sempre_dois);
        CONFERE(F[0].valor[0] == 1 && F[0].est[0] == V_ANULADO, "Ventania rolou o Vidro quebrado");

        // Ferreiro: pontua; valendo com 4, +4 no dado seguinte se este vale tambem.
        limpa();
        joga(0, D_FERREIRO, 4); joga(0, D_D6, 5);
        d = fim();
        CONFERE(d.total[0] == 4 + 5 + 4 && F[0].tag[1][0], "Ferreiro 4: esperava 4 + 5 + 4 = 13, deu %d", d.total[0]);
        // Com 3 ou menos, so pontua.
        limpa();
        joga(0, D_FERREIRO, 3); joga(0, D_D6, 5);
        d = fim();
        CONFERE(d.total[0] == 3 + 5 && !F[0].tag[1][0], "Ferreiro 3: esperava 8, deu %d", d.total[0]);
        limpa();
        joga(0, D_FERREIRO, 1); joga(0, D_D6, 5);
        d = fim();
        CONFERE(d.total[0] == 1 + 5 && !F[0].tag[1][0], "Ferreiro 1: esperava 6, deu %d", d.total[0]);
        // O seguinte caiu: nada de +4, e o Ferreiro sozinho vale o que tirou.
        limpa();
        joga(0, D_FERREIRO, 4); joga(0, D_D6, 5); joga(0, D_D4, 1);
        d = fim();
        CONFERE(d.total[0] == 4, "Ferreiro sem o seguinte: esperava 4, deu %d", d.total[0]);
        // Ferreiro 4, Dobro 4 e D6: o Dobro ganha +4 (4 + 4) e, com 4, nao dobra: 4 + 8 + 6 = 18.
        limpa();
        joga(0, D_FERREIRO, 4); joga(0, D_DOBRO, 4); joga(0, D_D6, 6);
        d = fim();
        CONFERE(d.total[0] == 18, "Ferreiro + Dobro: esperava 18, deu %d", d.total[0]);

        // Pobreza: +4 se o oponente comecou a rodada com mais fichas.
        limpa();
        fichas_ini[0] = 50; fichas_ini[1] = 80;
        joga(0, D_COBRADOR, 3);
        d = fim();
        CONFERE(d.total[0] == 7, "Pobreza rendendo: esperava 7, deu %d", d.total[0]);
        limpa();
        fichas_ini[0] = 80; fichas_ini[1] = 50;
        joga(0, D_COBRADOR, 3);
        d = fim();
        CONFERE(d.total[0] == 3, "Pobreza sem render: esperava 3, deu %d", d.total[0]);
        fichas_ini[0] = fichas_ini[1] = 0;

        // Misericordioso: +2 por dado seu anulado.
        limpa();
        joga(0, D_D8, 6); joga(0, D_D4, 2); joga(0, D_MISERICORDIOSO, 3);
        d = fim();
        CONFERE(d.total[0] == 3 + 4, "Misericordioso: esperava 7, deu %d", d.total[0]);
        // Anulado, nao da nada.
        limpa();
        joga(0, D_D8, 6); joga(0, D_D4, 2); joga(0, D_MISERICORDIOSO, 3); joga(0, D_D4, 1);
        d = fim();
        CONFERE(d.total[0] == 0, "Misericordioso anulado: esperava 0, deu %d", d.total[0]);

        // Solitario: +5 se nao ha dado valendo logo antes nem logo depois.
        limpa();
        joga(0, D_D6, 5); joga(0, D_D4, 1); joga(0, D_SOLITARIO, 2);
        d = fim();
        CONFERE(d.total[0] == 2 + SOLITARIO_PTS && SOLITARIO_PTS == 5, "Solitario sem vizinhos: esperava 7, deu %d", d.total[0]);
        limpa();
        joga(0, D_D6, 1); joga(0, D_SOLITARIO, 2);
        d = fim();
        CONFERE(d.total[0] == 3, "Solitario com vizinho: esperava 3, deu %d", d.total[0]);
        // Primeiro da fila; o segundo cai com o terceiro: sem vizinhos, +5.
        limpa();
        joga(0, D_SOLITARIO, 2); joga(0, D_D4, 3); joga(0, D_D6, 1);
        d = fim();
        CONFERE(d.total[0] == 2 + 5, "Solitario na ponta: esperava 7, deu %d", d.total[0]);
        // Um dado valendo mais longe (nao vizinho) nao atrapalha.
        limpa();
        joga(0, D_D4, 1); joga(0, D_D4, 3); joga(0, D_D4, 2); joga(0, D_SOLITARIO, 4);
        d = fim();
        CONFERE(d.total[0] == 1 + 4 + 5, "Solitario com dado longe: esperava 10, deu %d", d.total[0]);

        // Desafiante: +4 se for o maior dado da rodada (empate nao conta).
        limpa();
        joga(0, D_DESAFIANTE, 7); joga(1, D_D6, 5);
        d = fim();
        CONFERE(d.total[0] == 11, "Desafiante maior: esperava 11, deu %d", d.total[0]);
        limpa();
        joga(0, D_DESAFIANTE, 7); joga(1, D_D8, 7);
        d = fim();
        CONFERE(d.total[0] == 7, "Desafiante empatado: esperava 7, deu %d", d.total[0]);
        // Um dado maior, mas anulado, nao conta.
        limpa();
        joga(0, D_DESAFIANTE, 7); joga(1, D_D20, 15); joga(1, D_D4, 2);
        d = fim();
        CONFERE(d.total[0] == 11, "Desafiante com o maior anulado: esperava 11, deu %d", d.total[0]);

        // Acumulador: o bonus guardado vale junto.
        limpa();
        F[0].fixo[0] = 3;
        joga(0, D_ACUMULADOR, 5);
        d = fim();
        CONFERE(d.total[0] == 8, "Acumulador +3: esperava 8, deu %d", d.total[0]);
        limpa();
        F[0].fixo[0] = 9;                       // nunca passa de +8
        joga(0, D_ACUMULADOR, 5);
        d = fim();
        CONFERE(ACUM_MAX == 8 && d.total[0] == 13, "Acumulador no teto: esperava 13, deu %d", d.total[0]);
    }

    // ---- Desafiante: a run nova e o salvamento ---------------------------
    {
        int modo_antes = modo;
        des_nova_run();
        CONFERE(fase == F_RAMULETO && run.estado == R_AMULETO, "run nova devia comecar escolhendo amuleto");
        amuleto_escolhido(0);
        CONFERE(am_conta(run_amuletos()) == 1 && fase == F_RLOJA, "amuleto inicial: %llx, fase %d", (unsigned long long)run_amuletos(), fase);
        run.moedas = 77;
        des_salva();
        run_t r;
        CONFERE(des_carrega(&r) && r.moedas == 77 && r.amuletos == run.amuletos, "salvamento novo nao volta");
        salva_apaga(chave_run());
        modo = modo_antes;
        // Fora do Desafiante, amuleto nenhum vale.
        amul[0] = 0xFFF;
        modo = M_UM;
        CONFERE(!tem_am(0, A_LUVA) && tam_mao(0) == 7 && max_fila(0) == FILA_NORMAL, "amuleto valendo fora do Desafiante");
        amul[0] = 0;
        modo = modo_antes;
    }

    // ---- Amuletos no motor (so com modo = Desafiante) ---------------------
    {
        int modo_antes = modo;
        desfecho_t d;
        modo = M_DESAFIO;
        // Luva de Couro: o primeiro nao cai.
        limpa(); amul[0] = 1 << A_LUVA; F[0].n = 2;
        joga(0, D_D6, 5); joga(0, D_D4, 2);
        CONFERE(F[0].est[0] == V_VALIDO && F[0].est[1] == V_ANULADO, "Luva: o primeiro devia ficar");
        // Rede: o ultimo da sequencia cai sozinho.
        limpa(); amul[0] = 1 << A_REDE; F[0].n = 3;
        joga(0, D_D4, 2); joga(0, D_D6, 5); joga(0, D_D4, 1);
        CONFERE(F[0].est[1] == V_VALIDO && F[0].est[2] == V_ANULADO, "Rede: o de antes do ultimo devia ficar");
        // Sem amuleto, cai como sempre.
        limpa(); amul[0] = 0; F[0].n = 2;
        joga(0, D_D6, 5); joga(0, D_D4, 2);
        CONFERE(F[0].est[0] == V_ANULADO, "sem Luva, o primeiro cai");
        // Dado de Ouro: numero maximo +2. Peso Pena: 2 e 4 lados +1.
        limpa(); amul[0] = 1 << A_OURO;
        joga(0, D_D6, 6);
        d = fim();
        CONFERE(d.total[0] == 8, "Dado de Ouro: esperava 8, deu %d", d.total[0]);
        limpa(); amul[0] = 1 << A_PENA | 1 << A_OURO;
        joga(0, D_D4, 4);
        d = fim();
        CONFERE(d.total[0] == 4 + 2 + 1, "Ouro + Pena num D4 com 4: esperava 7, deu %d", d.total[0]);
        // O oponente nunca tem amuleto.
        limpa(); amul[0] = 1 << A_OURO;
        joga(1, D_D6, 6);
        d = fim();
        CONFERE(d.total[1] == 6, "amuleto valeu para o oponente: %d", d.total[1]);
        // Couraca (com o Ima dentro): o Caridoso do oponente nao rouba.
        limpa(); amul[0] = 1 << A_COURACA; primeiro = 0;
        joga(0, D_D4, 2); joga(1, D_CARIDOSO, 3);
        d = fim();
        CONFERE(d.est[0][0] == V_VALIDO && d.total[0] == 2, "Couraca: o dado foi roubado");
        CONFERE(!amuleto_no_jogo(A_IMA) && amuleto_no_jogo(A_COURACA), "o Ima saiu do jogo (virou parte da Couraca)");
        // Couraca: o Carrasco do oponente nao anula.
        limpa(); amul[0] = 1 << A_COURACA;
        joga(0, D_D6, 5); joga(1, D_CARRASCO, 4);
        d = fim();
        CONFERE(d.est[0][0] == V_VALIDO && d.total[0] == 5, "Couraca: o dado foi anulado");
        // Contrato Sujo: sequencia de 3; Bolsa Funda e Saco Furado: tamanho da mao.
        amul[0] = 1 << A_CONTRATO;
        CONFERE(max_fila(0) == 3 && max_fila(1) == FILA_NORMAL, "Contrato: sequencia de %d", max_fila(0));
        amul[0] = 1 << A_BOLSA | 1 << A_FURADO;
        CONFERE(tam_mao(0) == 9 && tam_mao(1) == 5, "Bolsa/Saco: maos %d e %d", tam_mao(0), tam_mao(1));
        // Os trunfos feitos deles (o Mao grande, a Dona do Salao) mexem 1 so; o amuleto da Cobertura, 2.
        amul[0] = 0; amul[1] = 1 << A_BOLSA | 1 << A_FURADO;
        CONFERE(tam_mao(1) == 8 && tam_mao(0) == 6, "trunfos Bolsa/Saco: maos %d e %d", tam_mao(1), tam_mao(0));
        op_amul_extra = A_FURADO;
        CONFERE(tam_mao(0) == 5, "Saco Furado da Cobertura: mao %d", tam_mao(0));
        op_amul_extra = -1; amul[1] = 0;
        amul[0] = 0;
        modo = modo_antes;
    }

    // ---- Amuletos que as dificuldades abrem -------------------------------
    {
        int modo_antes = modo;
        desfecho_t d;
        modo = M_DESAFIO;
        // Ferradura: na primeira queda da rodada, o de antes fica; o novo cai.
        limpa(); amul[0] = 1u << A_FERRADURA; am_disparou = 0;
        joga(0, D_D6, 5); joga(0, D_D4, 2);
        CONFERE(F[0].est[0] == V_VALIDO && F[0].est[1] == V_ANULADO && (am_disparou >> A_FERRADURA & 1),
                "Ferradura: o 5 devia ficar e o 2 cair");
        CONFERE(F[0].ferradura == 2, "Ferradura: a queda que ela segurou fica marcada (%d)", F[0].ferradura);
        joga(0, D_D6, 6); joga(0, D_D4, 1);              // a primeira queda ja pousou
        CONFERE(F[0].est[2] == V_ANULADO && F[0].est[3] == V_ANULADO, "Ferradura: a segunda queda devia cair");
        // Dado Pesado: +1 nos de 6 lados.
        limpa(); amul[0] = 1u << A_PESADO;
        joga(0, D_D6, 4); joga(0, D_D8, 4);
        d = fim();
        CONFERE(d.total[0] == 5 + 4, "Dado Pesado: esperava 9, deu %d", d.total[0]);
        // Coroa do Azarao: +1 so com menos fichas no comeco da rodada.
        limpa(); amul[0] = 1u << A_COROA; fichas_ini[0] = 10; fichas_ini[1] = 20;
        joga(0, D_D6, 3);
        d = fim();
        CONFERE(d.total[0] == 4, "Coroa atras no placar: esperava 4, deu %d", d.total[0]);
        limpa(); fichas_ini[0] = 30;
        joga(0, D_D6, 3);
        d = fim();
        CONFERE(d.total[0] == 3, "Coroa na frente: esperava 3, deu %d", d.total[0]);
        fichas_ini[0] = fichas_ini[1] = 0;
        // Prensa: o lado 1 vale 3.
        limpa(); amul[0] = 1u << A_PRENSA;
        joga(0, D_D6, 1);
        d = fim();
        CONFERE(F[0].valor[0] == 3 && d.total[0] == 3, "Prensa: esperava 3, deu %d", d.total[0]);
        // A Prensa vale para todos: o lado 1 do Vidro vale 3 e ele nao quebra.
        limpa(); amul[0] = 1u << A_PRENSA;
        joga(0, D_D4, 2); joga(0, D_VIDRO, 1);
        d = fim();
        CONFERE(F[0].valor[1] == 3 && d.est[0][0] == V_VALIDO && d.est[0][1] == V_VALIDO && d.total[0] == 5,
                "Prensa no Vidro: 1 vira 3, sem quebrar (deu %d)", d.total[0]);
        // Nada interfere no Universo: nem a Prensa, nem o Coringa, nem o Dado de Ouro.
        limpa(); amul[0] = 1u << A_PRENSA | 1u << A_CORINGA | 1u << A_CONTRATO;
        joga(0, D_UNIVERSO, 1);
        d = fim();
        CONFERE(d.total[0] == 1, "Universo com amuletos: pontua so o que tirou, deu %d", d.total[0]);
        limpa(); amul[0] = 1u << A_OURO;
        joga(0, D_UNIVERSO, 100);
        d = fim();
        CONFERE(d.total[0] == 100, "Universo com Dado de Ouro: 100, deu %d", d.total[0]);
        // O Dado de Ouro vale tambem para o Espelho que tira o maximo (6).
        limpa(); amul[0] = 1u << A_OURO;
        joga(0, D_ESPELHO, 6);
        d = fim();
        CONFERE(d.total[0] == 8, "Dado de Ouro no Espelho com 6: 8, deu %d", d.total[0]);
        // Coringa: o primeiro da sequencia vale +2.
        limpa(); amul[0] = 1u << A_CORINGA;
        joga(0, D_D6, 4); joga(0, D_D8, 5);
        d = fim();
        CONFERE(d.total[0] == 6 + 5, "Coringa: esperava 11, deu %d", d.total[0]);
        // Contrato Sujo: +4 no terceiro dado, se vale; a sequencia leva 3.
        limpa(); amul[0] = 1u << A_CONTRATO;
        joga(0, D_D6, 3); joga(0, D_D8, 5);
        d = fim();
        CONFERE(d.total[0] == 3 + 5 && max_fila(0) == 3, "Contrato com 2 dados: esperava 8 e fila de 3, deu %d", d.total[0]);
        limpa();
        joga(0, D_D6, 3); joga(0, D_D8, 5); joga(0, D_D6, 6);
        d = fim();
        CONFERE(d.total[0] == 3 + 5 + 6 + CONTRATO_PTS && CONTRATO_PTS == 4, "Contrato no terceiro: esperava 18, deu %d", d.total[0]);
        // Dupla: +2 em cada um dos que repetem o numero.
        limpa(); amul[0] = 1u << A_DUPLA;
        joga(0, D_D6, 3); joga(0, D_D8, 3); joga(0, D_D8, 5);
        d = fim();
        CONFERE(d.total[0] == 3 + 3 + 5 + 4, "Dupla: esperava 15, deu %d", d.total[0]);
        // Relogio de Bolso: atras em fichas, o oponente abre a rodada.
        amul[0] = 1u << A_RELOGIO;
        for (int i = 0; i < 4; i++) { entrada(30, 40, 0); CONFERE(primeiro == 1, "Relogio: quem abre e %d", primeiro); }
        primeiro = 0; entrada(40, 40, 0);
        CONFERE(primeiro == 0, "Relogio sem estar atras: quem abre e %d", primeiro);
        // Trinca: dado que tirar 3 ganha +3.
        limpa(); amul[0] = 1u << A_TRINCA;
        joga(0, D_D6, 3); joga(0, D_D8, 5);
        d = fim();
        CONFERE(d.total[0] == 3 + 3 + 5, "Trinca: esperava 11, deu %d", d.total[0]);
        // Prensa com Trinca: o lado 1 vale 3 e ainda ganha +3.
        limpa(); amul[0] = 1u << A_PRENSA | 1u << A_TRINCA;
        joga(0, D_D6, 1);
        d = fim();
        CONFERE(d.total[0] == 6, "Prensa com Trinca: esperava 6, deu %d", d.total[0]);
        // Piramide: x2 nos de 4 lados.
        limpa(); amul[0] = 1u << A_PIRAMIDE;
        joga(0, D_D4, 3); joga(0, D_D6, 5);
        d = fim();
        CONFERE(d.total[0] == 6 + 5, "Piramide: esperava 11, deu %d", d.total[0]);
        // Abre-Alas: x2 no primeiro da sequencia (so se ele terminar valendo).
        limpa(); amul[0] = 1u << A_ABRE_ALAS;
        joga(0, D_D6, 2); joga(0, D_D6, 5);
        d = fim();
        CONFERE(d.total[0] == 4 + 5, "Abre-Alas: esperava 9, deu %d", d.total[0]);
        limpa(); joga(0, D_D6, 5); joga(0, D_D6, 2);
        d = fim();
        CONFERE(d.total[0] == 0, "Abre-Alas caido nao vale: %d", d.total[0]);
        // Corrimao: so 1 abaixo nao cai; 2 abaixo, cai.
        limpa(); amul[0] = 1u << A_CORRIMAO; am_disparou = 0;
        joga(0, D_D6, 5); joga(0, D_D6, 4);
        CONFERE(F[0].est[0] == V_VALIDO && F[0].est[1] == V_VALIDO && (am_disparou >> A_CORRIMAO & 1),
                "Corrimao: 5 e 4 deviam ficar");
        joga(0, D_D6, 2);
        CONFERE(F[0].est[1] == V_ANULADO && F[0].est[2] == V_ANULADO && F[0].est[0] == V_VALIDO,
                "Corrimao: 4 e 2 deviam cair");
        limpa(); joga(0, D_D6, 5); F[0].n = 2; F[0].tipo[1] = D_D6;   // o proximo, um D6: so 1, 2 e 3 derrubam
        CONFERE(risco(0) == 50, "Corrimao: risco depois do 5 devia ser 50, deu %d", risco(0));
        // Saideira: na ultima rodada, os poderes do fim agem duas vezes.
        int rod = rodada;
        limpa(); amul[0] = 1u << A_SAIDEIRA; rodada = DES_RODADAS - 1;
        joga(0, D_D6, 2); joga(0, D_CAPITAO, 3);
        d = fim();
        CONFERE(d.total[0] == 2 + 3 + 2, "Saideira antes da ultima: esperava 7, deu %d", d.total[0]);
        rodada = DES_RODADAS;
        d = fim();
        CONFERE(d.total[0] == 2 + 3 + 2 + 2, "Saideira: esperava 9, deu %d", d.total[0]);
        bool aviso = false;
        for (int i = 0; i < n_ev; i++) aviso |= ev[i].tipo == EV_AVISO && (ev[i].am >> A_SAIDEIRA & 1);
        CONFERE(aviso, "Saideira: sem o aviso de tudo de novo");
        limpa(); amul[0] = 1u << A_SAIDEIRA | 1u << A_ABRE_ALAS;     // x2 de novo: x3
        joga(0, D_D6, 4);
        d = fim();
        CONFERE(d.total[0] == 12, "Saideira com Abre-Alas: esperava 12, deu %d", d.total[0]);
        limpa(); amul[0] = 1u << A_SAIDEIRA;                         // nada para repetir: nem o aviso
        joga(0, D_D6, 4);
        d = fim();
        CONFERE(d.total[0] == 4 && n_ev == 0, "Saideira sem poderes: %d pontos, %d eventos", d.total[0], n_ev);
        rodada = rod;
        // Fora do Desafiante, nenhum deles vale.
        modo = M_UM; amul[0] = 0xFFFFFFFFu;
        limpa(); joga(0, D_D6, 1); joga(0, D_D6, 4);
        d = fim();
        CONFERE(d.total[0] == 5, "amuleto novo valendo fora do Desafiante: %d", d.total[0]);
        amul[0] = 0;
        modo = modo_antes;
    }

    // ---- Dados que as dificuldades abrem ----------------------------------
    {
        desfecho_t d;
        // Bumerangue: tirou 1, rola de novo uma vez.
        limpa();
        joga_com(0, D_BUMERANGUE, 1, sempre_dois);
        d = fim();
        CONFERE(F[0].valor[0] == 2 && d.total[0] == 2, "Bumerangue: esperava 2, deu %d", d.total[0]);
        // Com 2 tambem volta; com 3, nao.
        limpa();
        joga_com(0, D_BUMERANGUE, 2, sempre_cinco);
        CONFERE(F[0].valor[0] == 5 && !strcmp(F[0].tag[0], "2>5"), "Bumerangue 2: devia voltar e tirar 5 (%d)", F[0].valor[0]);
        limpa();
        joga_com(0, D_BUMERANGUE, 3, sempre_cinco);
        CONFERE(F[0].valor[0] == 3 && !F[0].tag[0][0], "Bumerangue 3: nao devia voltar (%d)", F[0].valor[0]);
        // Capitao: +1 por dado seu valendo, ele incluido.
        limpa();
        joga(0, D_D6, 2); joga(0, D_D4, 3); joga(0, D_CAPITAO, 5);
        d = fim();
        CONFERE(d.total[0] == 2 + 3 + 5 + 3, "Capitao: esperava 13, deu %d", d.total[0]);
        limpa();
        joga(0, D_D6, 5); joga(0, D_D4, 2); joga(0, D_CAPITAO, 6);
        d = fim();
        CONFERE(d.total[0] == 6 + 1, "Capitao sozinho: esperava 7, deu %d", d.total[0]);
        // Viuva Negra: x2 se for o unico dado seu valendo.
        limpa();
        joga(0, D_D6, 5); joga(0, D_D4, 2); joga(0, D_VIUVA, 7);
        d = fim();
        CONFERE(d.total[0] == 14, "Viuva sozinha: esperava 14, deu %d", d.total[0]);
        limpa();
        joga(0, D_D4, 2); joga(0, D_VIUVA, 7);
        d = fim();
        CONFERE(d.total[0] == 9, "Viuva acompanhada: esperava 9, deu %d", d.total[0]);
        limpa();
        joga(0, D_VIUVA, 3);
        joga(1, D_CARRASCO, 4); joga(1, D_D6, 5);              // o Carrasco anula o maior: ela
        d = fim();
        CONFERE(d.est[0][0] == V_ANULADO && d.total[0] == 0, "Viuva anulada pelo Carrasco: esperava 0, deu %d", d.total[0]);
        // O Carrasco do oponente anula o outro: ela fica sozinha e dobra.
        limpa();
        joga(0, D_VIUVA, 3); joga(0, D_D8, 7);
        joga(1, D_CARRASCO, 4);
        d = fim();
        CONFERE(d.total[0] == 6, "Viuva que ficou sozinha: esperava 6, deu %d", d.total[0]);
        limpa();
        joga(0, D_D6, 2); joga(0, D_D8, 7); joga(0, D_CAPITAO, 3);   // caiu: nao da nada
        d = fim();
        CONFERE(d.total[0] == 2, "Capitao anulado: esperava 2, deu %d", d.total[0]);
        // Berserker: valendo, anula um outro dado seu ao acaso.
        limpa();
        joga(0, D_D6, 3); joga(0, D_BERSERKER, 15);
        d = fim();
        CONFERE(d.est[0][0] == V_ANULADO && d.total[0] == 15, "Berserker: esperava 15, deu %d", d.total[0]);
        limpa();
        joga(0, D_D4, 2); joga(0, D_D6, 4); joga(0, D_BERSERKER, 12);
        d = fim();
        CONFERE((d.est[0][0] == V_ANULADO) + (d.est[0][1] == V_ANULADO) == 1 && d.est[0][2] == V_VALIDO,
                "Berserker: devia anular so um dos outros");
        limpa();
        joga(0, D_ESCUDO, 3); joga(0, D_BERSERKER, 15);
        d = fim();
        CONFERE(d.total[0] == 18, "Berserker com Escudo: esperava 18, deu %d", d.total[0]);
        limpa();
        joga(0, D_BERSERKER, 17);
        d = fim();
        CONFERE(d.total[0] == 17, "Berserker sozinho: esperava 17, deu %d", d.total[0]);
        limpa();
        joga(0, D_D6, 2); joga(0, D_D12, 9); joga(0, D_BERSERKER, 5);   // caiu: nao anula
        d = fim();
        CONFERE(d.est[0][1] == V_ANULADO && d.est[0][2] == V_ANULADO && d.est[0][0] == V_VALIDO && d.total[0] == 2,
                "Berserker anulado nao devia agir (%d)", d.total[0]);
        limpa();
        joga(0, D_FENIX, 4); joga(0, D_BERSERKER, 10);
        d = fim();
        CONFERE(d.total[0] == 14, "Berserker + Fenix: a Fenix renasce, esperava 14, deu %d", d.total[0]);
        // Autofagia (d8): valendo, depois da contagem come o outro dado seu
        // de menor numero que vale (no empate, o primeiro). O comido ainda
        // pontua na rodada; sai da bolsa ate o fim da partida, e o numero dele
        // fica guardado. Tirando 8, ela pontua 8 + tudo o que guardou.
        CONFERE(TIPO[D_AUTOFAGIA].lados == 8, "Autofagia devia ter 8 lados");
        limpa();
        joga(0, D_D4, 2); joga(0, D_D8, 5); joga(0, D_AUTOFAGIA, 7);
        d = fim();
        CONFERE(d.est[0][0] == V_VALIDO && d.est[0][1] == V_VALIDO && d.total[0] == 2 + 5 + 7 && d.come[0] == 0,
                "Autofagia fora da bolsa: nao come nem anula (deu %d)", d.total[0]);
        CONFERE(poder_armado(0, 2) == 0, "Autofagia fora da bolsa: nao come, entao nao brilha");
        limpa();
        joga(0, D_AUTOFAGIA, 7);
        d = fim();
        CONFERE(d.total[0] == 7, "Autofagia sozinha: esperava 7, deu %d", d.total[0]);
        // Tirando 8: o exemplo do dono do jogo - comeu um 2, um 3 e um 5.
        limpa();
        F[0].fixo[0] = 2 + 3 + 5;
        joga(0, D_AUTOFAGIA, 8);
        d = fim();
        CONFERE(d.total[0] == 18 && !strcmp(F[0].tag[0], "+10"), "Autofagia no 8 com 10 guardado: esperava 18, deu %d", d.total[0]);
        limpa();
        F[0].fixo[0] = 10;
        joga(0, D_AUTOFAGIA, 7);
        d = fim();
        CONFERE(d.total[0] == 7, "Autofagia fora do 8: pontua so o numero (deu %d)", d.total[0]);
        limpa();
        F[0].fixo[0] = 10;
        joga(0, D_D8, 7); joga(0, D_AUTOFAGIA, 8);
        joga(0, D_D4, 1);                                // 1 depois do 8: os dois caem
        d = fim();
        CONFERE(d.total[0] == 7, "Autofagia caida no 8 nao pontua o guardado (deu %d)", d.total[0]);
        // Come de verdade: com 8 dados em jogo na bolsa.
        {
            jogador_t guarda = J[0];
            J[0].n_col = 8;
            for (int i = 0; i < 8; i++) { J[0].col[i] = (peca_t){ .tipo = D_D6, .fixo = 0 }; J[0].onde[i] = NA_BOLSA; }
            J[0].col[2] = (peca_t){ .tipo = D_AUTOFAGIA, .fixo = 0 };
            limpa();
            joga(0, D_D4, 2); joga(0, D_D8, 5); joga(0, D_AUTOFAGIA, 7);
            F[0].idx[0] = 0; F[0].idx[1] = 1; F[0].idx[2] = 2;
            desfecho_t pre;
            calcula_desfecho(&pre, false);
            d = fim();
            CONFERE(d.come[0] == 1 && d.come_de[0] == 3, "Autofagia com 8 em jogo devia comer o 2");
            CONFERE(d.est[0][0] == V_VALIDO && d.total[0] == 2 + 5 + 7 && pre.total[0] == d.total[0],
                    "Autofagia: o comido ainda pontua (deu %d, previa %d)", d.total[0], pre.total[0]);
            int ic = -1;
            for (int i = 0; i < n_ev; i++) if (ev[i].tipo == EV_COME) ic = i;
            CONFERE(ic == n_ev - 1 && ev[ic].de_k == 2 && ev[ic].alvo_k == 0 && ev[ic].valor == 2,
                    "Autofagia: o evento de comer devia vir por ultimo, do dado 2 no 0, guardando 2");
            autofagia_come(0, &d);
            CONFERE(J[0].onde[0] == COMIDO && J[0].col[2].fixo == 2 && em_jogo(&J[0]) == 7,
                    "Autofagia: o comido devia sair da bolsa e ela guardar o 2 (guardou %d)", J[0].col[2].fixo);
            d = fim();
            CONFERE(d.come[0] == 0 && d.est[0][0] == V_VALIDO, "Autofagia com 7 em jogo: nao come nem anula");
            // Soma sem limite: come de novo e junta.
            J[0].onde[0] = NA_BOLSA;
            limpa();
            joga(0, D_D6, 3); joga(0, D_D6, 6); joga(0, D_AUTOFAGIA, 7);
            F[0].idx[0] = 0; F[0].idx[1] = 1; F[0].idx[2] = 2;
            d = fim();
            autofagia_come(0, &d);
            CONFERE(J[0].col[2].fixo == 2 + 3, "Autofagia: devia somar 2 + 3 (deu %d)", J[0].col[2].fixo);
            // No empate, o primeiro; o Escudo nao e comido (vai o seguinte).
            J[0].onde[0] = NA_BOLSA;
            limpa();
            joga(0, D_D4, 3); joga(0, D_D6, 3); joga(0, D_AUTOFAGIA, 4);
            F[0].idx[0] = 0; F[0].idx[1] = 1; F[0].idx[2] = 2;
            d = fim();
            CONFERE(d.come[0] == 1 && d.est[0][0] == V_VALIDO && d.est[0][1] == V_VALIDO, "Autofagia no empate: devia comer o primeiro");
            limpa();
            joga(0, D_ESCUDO, 2); joga(0, D_D8, 5); joga(0, D_AUTOFAGIA, 7);
            F[0].idx[0] = 0; F[0].idx[1] = 1; F[0].idx[2] = 2;
            d = fim();
            CONFERE(d.come[0] == 2 && d.est[0][1] == V_VALIDO, "Autofagia: o Escudo fica, vai o 5");
            // Caida, nao come.
            limpa();
            joga(0, D_D4, 2); joga(0, D_D8, 7); joga(0, D_AUTOFAGIA, 3);
            F[0].idx[0] = 0; F[0].idx[1] = 1; F[0].idx[2] = 2;
            d = fim();
            CONFERE(F[0].est[2] == V_ANULADO && d.come[0] == 0 && d.total[0] == 2, "Autofagia caida nao devia comer (deu %d)", d.total[0]);
            // O guardado para no tamanho do campo.
            J[0].col[2].fixo = AUTO_TETO - 1;
            limpa();
            joga(0, D_D4, 4); joga(0, D_AUTOFAGIA, 5);
            F[0].idx[0] = 0; F[0].idx[1] = 2;
            d = fim();
            autofagia_come(0, &d);
            CONFERE(J[0].col[2].fixo == AUTO_TETO, "Autofagia: o guardado para em %d (deu %d)", AUTO_TETO, J[0].col[2].fixo);
            J[0] = guarda;
        }
        // ---- Os dados das builds ------------------------------------------
        // Eco: o mesmo do primeiro que vale (ate 6); pode cair se a fila subiu.
        limpa();
        joga(0, D_D6, 4); joga(0, D_ECO, 1);
        CONFERE(F[0].valor[1] == 4 && F[0].est[1] == V_VALIDO && !strcmp(F[0].tag[1], "=4"), "Eco devia repetir o 4");
        limpa();
        joga(0, D_D4, 3); joga(0, D_D6, 5); joga(0, D_ECO, 6);
        CONFERE(F[0].valor[2] == 3 && F[0].est[2] == V_ANULADO && F[0].est[1] == V_ANULADO, "Eco 3 depois do 5 devia cair");
        limpa();
        joga(0, D_D8, 7); joga(0, D_ECO, 2);
        CONFERE(F[0].valor[1] == 2, "Eco: acima de 6, rola normal");
        limpa();
        joga(0, D_ECO, 5);
        CONFERE(F[0].valor[0] == 5, "Eco primeiro: rola normal");
        // Domino: o seguinte com o mesmo numero, +3; um a mais, +2; dois a mais, +1.
        limpa();
        joga(0, D_DOMINO, 3); joga(0, D_D6, 3);
        d = fim();
        CONFERE(d.total[0] == 3 + 3 + 3, "Domino: esperava 9, deu %d", d.total[0]);
        limpa();
        joga(0, D_DOMINO, 3); joga(0, D_D6, 4);
        d = fim();
        CONFERE(d.total[0] == 3 + 4 + 2, "Domino com um a mais: esperava 9, deu %d", d.total[0]);
        limpa();
        joga(0, D_DOMINO, 3); joga(0, D_D6, 5);
        d = fim();
        CONFERE(d.total[0] == 3 + 5 + 1, "Domino com dois a mais: esperava 9, deu %d", d.total[0]);
        limpa();
        joga(0, D_DOMINO, 2); joga(0, D_D6, 6);
        d = fim();
        CONFERE(d.total[0] == 8, "Domino sem encaixe: esperava 8, deu %d", d.total[0]);
        // Ancora: o seguinte nao cai nem e roubado; menor, cai ela.
        limpa();
        joga(0, D_D4, 2); joga(0, D_ANCORA, 3); joga(0, D_D6, 1);
        d = fim();
        CONFERE(F[0].ancora[2] && F[0].est[2] == V_VALIDO && F[0].est[1] == V_ANULADO && d.total[0] == 3,
                "Ancora: o 1 preso devia ficar e ela cair (deu %d)", d.total[0]);
        limpa();
        joga(0, D_ANCORA, 2); joga(0, D_D8, 7);
        joga(1, D_CARRASCO, 4);
        d = fim();
        CONFERE(d.est[0][1] == V_VALIDO && d.est[0][0] == V_ANULADO, "Ancora: o Carrasco devia pular o 7 preso");
        limpa();
        joga(0, D_ANCORA, 4); joga(0, D_D4, 4);
        joga(1, D_CARIDOSO, 3);
        d = fim();
        CONFERE(d.est[0][1] == V_VALIDO && d.est[0][0] == V_ROUBADO, "Ancora: o preso nao e roubado");
        // Martir: caido, +2 em cada um que vale.
        limpa();
        joga(0, D_D4, 2); joga(0, D_D8, 6); joga(0, D_MARTIR, 3); joga(0, D_D8, 7);
        d = fim();
        CONFERE(d.est[0][2] == V_ANULADO && d.total[0] == 2 + 7 + 4, "Martir caido: esperava 13, deu %d", d.total[0]);
        CONFERE(poder_armado(0, 2) == 1, "Martir caido devia brilhar");
        limpa();
        joga(0, D_MARTIR, 3);
        d = fim();
        CONFERE(d.total[0] == 3, "Martir de pe: esperava 3, deu %d", d.total[0]);
        // Puxa-fila: primeiro, e os quatro valendo, +5.
        limpa();
        joga(0, D_PUXA_FILA, 1); joga(0, D_D4, 2); joga(0, D_D6, 3); joga(0, D_D8, 4);
        d = fim();
        CONFERE(d.total[0] == 1 + 2 + 3 + 4 + 5, "Puxa-fila: esperava 15, deu %d", d.total[0]);
        limpa();
        joga(0, D_PUXA_FILA, 1); joga(0, D_D4, 2); joga(0, D_D6, 3);
        d = fim();
        CONFERE(d.total[0] == 6, "Puxa-fila com tres: esperava 6, deu %d", d.total[0]);
        // Coveiro: valendo, +1 por anulado na mesa (com qualquer numero).
        limpa();
        joga(0, D_D6, 5); joga(0, D_D4, 2); joga(0, D_COVEIRO, 6);
        joga(1, D_D6, 4); joga(1, D_D4, 1);
        d = fim();
        CONFERE(d.total[0] == 6 + 4, "Coveiro 6 com 4 anulados: esperava 10, deu %d", d.total[0]);
        limpa();
        joga(0, D_D6, 5); joga(0, D_D4, 2); joga(0, D_COVEIRO, 4);
        d = fim();
        CONFERE(d.total[0] == 4 + 2, "Coveiro 4 com 2 anulados: esperava 6, deu %d", d.total[0]);
        // Hexa: +1 por d6 seu valendo, ele incluido.
        limpa();
        joga(0, D_D6, 2); joga(0, D_HEXA, 3); joga(0, D_D4, 4);
        d = fim();
        CONFERE(d.total[0] == 2 + 3 + 4 + 2, "Hexa: esperava 11, deu %d", d.total[0]);
        // Ourico: na fila, cada tentativa do oponente de anular, atacar ou tirar pontos custa 5 a ele.
        limpa();
        joga(0, D_OURICO, 3);
        d = fim();
        CONFERE(d.total[0] == 3, "Ourico sem ataque: esperava 3, deu %d", d.total[0]);
        limpa();
        joga(0, D_OURICO, 3); joga(0, D_D8, 7);
        joga(1, D_CARRASCO, 4);
        d = fim();
        CONFERE(d.est[0][1] == V_ANULADO && d.total[0] == 3 && d.total[1] == 0, "Ourico: esperava 3 x 0, deu %d x %d",
                d.total[0], d.total[1]);
        limpa();                                  // o Pirata so tira pontos: tambem espeta
        joga(0, D_OURICO, 5);
        joga(1, D_PIRATA, 7);
        d = fim();
        CONFERE(d.total[0] == 1 && d.total[1] == 7 - 5, "Ourico contra o Pirata: esperava 1 x 2, deu %d x %d",
                d.total[0], d.total[1]);
        // Calibre: o seguinte tira 1 a mais, ate o maximo dele.
        limpa();
        joga(0, D_CALIBRE, 2); joga_com(0, D_LASER, 4, sempre_dois);
        CONFERE(F[0].valor[1] == 5 && F[0].calibre[1] && poder_armado(0, 1) == 1, "Calibre: o Laser 4 devia virar 5");
        limpa();
        joga(0, D_CALIBRE, 3); joga_com(0, D_D4, 4, sempre_dois);
        CONFERE(F[0].valor[1] == 4 && !F[0].calibre[1], "Calibre: o 4 do d4 ja e o maximo");
        limpa();
        joga(0, D_CALIBRE, 1); joga_com(0, D_TREVO, 3, sempre_dois);
        d = fim();
        CONFERE(d.total[0] == 1 + 12, "Calibre + Trevo: o 3 vira 4 e vale 12 (deu %d)", d.total[0]);
        // Sabotador: com 5 ou 6, o maior do oponente vale metade.
        limpa();
        joga(0, D_SABOTADOR, 6);
        joga(1, D_D8, 7); joga(1, D_D12, 9);
        d = fim();
        CONFERE(d.total[1] == 7 + 4 && d.total[0] == 6, "Sabotador: esperava 6 x 11, deu %d x %d", d.total[0], d.total[1]);
        limpa();
        joga(0, D_SABOTADOR, 4);
        joga(1, D_D12, 9);
        d = fim();
        CONFERE(d.total[1] == 9, "Sabotador 4: esperava 9, deu %d", d.total[1]);
        // Azarao: perdeu a rodada anterior, x2. Atras em fichas nao conta mais.
        limpa();
        J[0].perdeu_ultima = true;
        joga(0, D_AZARAO, 3);
        d = fim();
        CONFERE(d.total[0] == 6, "Azarao depois de perder: esperava 6, deu %d", d.total[0]);
        J[0].perdeu_ultima = false;
        limpa();
        fichas_ini[0] = 30; fichas_ini[1] = 50;
        joga(0, D_AZARAO, 3);
        d = fim();
        CONFERE(d.total[0] == 3, "Azarao atras em fichas, sem ter perdido: esperava 3, deu %d", d.total[0]);
        fichas_ini[0] = fichas_ini[1] = 0;
        limpa();
        J[1].perdeu_ultima = true;
        joga(0, D_AZARAO, 3);
        d = fim();
        CONFERE(d.total[0] == 3, "Azarao: quem perdeu foi o oponente, esperava 3, deu %d", d.total[0]);
        J[1].perdeu_ultima = false;
        // O dado da mao que nao rende agora fica apagado, e a dica diz por que.
        {
            int rod = rodada;
            rodada = 2; fichas_ini[0] = 31; fichas_ini[1] = 24; J[0].perdeu_ultima = false;
            const char *m = poder_desligado(0, D_COBRADOR);
            CONFERE(!poder_desligado(0, D_FICHAS) && m && !strcmp(m, "Você tem mais fichas que o oponente"),
                    "na frente: a Riqueza rende, a Pobreza nao (%s)", m ? m : "-");
            m = poder_desligado(0, D_AZARAO);
            CONFERE(m && !strcmp(m, "Você não perdeu a rodada anterior"), "Azarao sem ter perdido: %s", m ? m : "-");
            J[0].perdeu_ultima = true;
            CONFERE(!poder_desligado(0, D_AZARAO) && !poder_desligado(0, D_D6), "Azarao depois de perder: rende");
            J[0].perdeu_ultima = false; rodada = 1; fichas_ini[1] = 31;
            m = poder_desligado(0, D_FICHAS);
            CONFERE(m && !strcmp(m, "Você e o oponente têm o mesmo número de fichas") && poder_desligado(0, D_COBRADOR)
                    && !strcmp(poder_desligado(0, D_AZARAO), "É a primeira rodada da partida"), "empate na 1a rodada: %s", m ? m : "-");
            fichas_ini[0] = fichas_ini[1] = 0; rodada = rod;
        }
        // Ampulheta: +1 a cada 3 rodadas jogadas, ate +4.
        {
            int rod = rodada;
            rodada = 7; limpa(); joga(0, D_AMPULHETA, 4); d = fim();
            CONFERE(d.total[0] == 4 + 2, "Ampulheta na 7a: esperava 6, deu %d", d.total[0]);
            rodada = 15; limpa(); joga(0, D_AMPULHETA, 4); d = fim();
            CONFERE(d.total[0] == 4 + 4, "Ampulheta na 15a: esperava 8, deu %d", d.total[0]);
            rodada = 1; limpa(); joga(0, D_AMPULHETA, 4); d = fim();
            CONFERE(d.total[0] == 4, "Ampulheta na 1a: esperava 4, deu %d", d.total[0]);
            rodada = rod;
        }
        // Agiota: valendo, 3 fichas do oponente no fim.
        limpa();
        joga(0, D_AGIOTA, 2);
        d = fim();
        CONFERE(d.agiota[0] == 3 && d.agiota[1] == 0 && d.total[0] == 2, "Agiota: devia cobrar 3 fichas (cobrou %d)", d.agiota[0]);
        limpa();
        joga(0, D_D6, 5); joga(0, D_AGIOTA, 2);
        d = fim();
        CONFERE(d.agiota[0] == 0, "Agiota caido nao cobra");
        // Medusa: valendo, a fila vira Quebrados com o que tirou (os caidos
        // tambem; os roubados, nao).
        {
            jogador_t guarda = J[0];
            limpa();
            joga(0, D_D6, 4); joga(0, D_D8, 2); joga(0, D_MEDUSA, 9);
            F[0].idx[0] = 0; F[0].idx[1] = 1; F[0].idx[2] = 2;
            J[0].n_col = 3;
            J[0].col[0] = (peca_t){ .tipo = D_D6, .fixo = 0 }; J[0].col[1] = (peca_t){ .tipo = D_D8, .fixo = 0 }; J[0].col[2] = (peca_t){ .tipo = D_MEDUSA, .fixo = 0 };
            d = fim();
            CONFERE(d.medusa[0] && !d.medusa[1] && d.total[0] == 9, "Medusa valendo devia agir (total %d)", d.total[0]);
            medusa_petrifica(0, &d);
            CONFERE(J[0].col[0].tipo == D_QUEBRADO && J[0].col[0].fixo == 4 && J[0].col[1].tipo == D_QUEBRADO
                    && J[0].col[1].fixo == 2 && J[0].col[2].tipo == D_QUEBRADO && J[0].col[2].fixo == 9,
                    "Medusa: a fila devia virar Quebrados 4, 2 e 9");
            limpa();
            joga(0, D_D12, 9); joga(0, D_MEDUSA, 3);
            d = fim();
            CONFERE(!d.medusa[0], "Medusa caida nao age");
            // O Sorte/Reves negativo vira pedra negativa, e ela sai com esse numero.
            limpa();
            joga(0, D_SORTE_REVES, -3); joga(0, D_MEDUSA, 2);
            F[0].idx[0] = 0; F[0].idx[1] = 1;
            J[0].n_col = 2;
            J[0].col[0] = (peca_t){ .tipo = D_SORTE_REVES, .fixo = 0 }; J[0].col[1] = (peca_t){ .tipo = D_MEDUSA, .fixo = 0 };
            d = fim();
            medusa_petrifica(0, &d);
            CONFERE(J[0].col[0].tipo == D_QUEBRADO && (int8_t)J[0].col[0].fixo == -3,
                    "Medusa num Reves -3: devia virar Quebrado -3 (deu %d)", (int8_t)J[0].col[0].fixo);
            int menor = 0;
            CONFERE(sorteia_valor(D_QUEBRADO, J[0].col[0].fixo, sempre_dois, &menor) == -3, "Quebrado -3 sai -3");
            // Jogada: na partida rapida, se desfaz como todo Quebrado; no
            // Desafiante, se parte e deixa o Dado Misterioso.
            int modo0 = modo;
            for (int m = 0; m < 2; m++) {
                modo = m ? M_DESAFIO : M_UM;
                J[0].n_col = FILA_NORMAL + 2;
                for (int i = 0; i < J[0].n_col; i++) { J[0].col[i] = (peca_t){ .tipo = D_D6, .fixo = 0 }; J[0].onde[i] = NA_MAO; }
                J[0].col[3] = (peca_t){ .tipo = D_QUEBRADO, .fixo = (uint8_t)(int8_t)-3 };
                limpa();
                memset(vis_queima, 0, sizeof vis_queima);
                joga(0, D_QUEBRADO, -3);
                F[0].idx[0] = 3; F[0].fixo[0] = J[0].col[3].fixo;
                recolhe_quebrados();
                if (m) CONFERE(J[0].n_col == FILA_NORMAL + 2 && J[0].col[3].tipo == D_MISTERIOSO && F[0].quebra[0],
                               "Desafiante: a pedra negativa devia deixar o Dado Misterioso");
                else CONFERE(J[0].n_col == FILA_NORMAL + 1 && J[0].col[3].tipo == D_D6, "rapida: o Quebrado -3 se desfaz");
            }
            modo = modo0;
            t_misterio = 0;
            J[0] = guarda;
        }
        // Rancor: +1 por rodada perdida na partida, valendo.
        {
            int p0 = J[0].perdidas;
            J[0].perdidas = 3;
            limpa(); joga(0, D_RANCOR, 2); d = fim();
            CONFERE(d.total[0] == 2 + 3, "Rancor com 3 perdidas: esperava 5, deu %d", d.total[0]);
            limpa(); joga(0, D_D8, 6); joga(0, D_RANCOR, 2); d = fim();
            CONFERE(d.total[0] == 0, "Rancor caido nao soma (deu %d)", d.total[0]);
            J[0].perdidas = 0;
            limpa(); joga(0, D_RANCOR, 2); d = fim();
            CONFERE(d.total[0] == 2 && !poder_armado(0, 0), "Rancor sem rodada perdida: so o 2 (deu %d)", d.total[0]);
            J[0].perdidas = p0;
        }
        // Esperanca: comecou a rodada com 40 fichas ou menos, x2.
        {
            int f0 = fichas_ini[0], f1 = fichas_ini[1];
            fichas_ini[0] = 40; fichas_ini[1] = 60;
            limpa(); joga(0, D_D4, 2); joga(0, D_ESPERANCA, 5); d = fim();
            CONFERE(d.total[0] == 2 + 10, "Esperanca com 40 fichas: esperava 12, deu %d", d.total[0]);
            fichas_ini[0] = 41;
            limpa(); joga(0, D_D4, 2); joga(0, D_ESPERANCA, 5); d = fim();
            CONFERE(d.total[0] == 2 + 5, "Esperanca com 41 fichas: esperava 7, deu %d", d.total[0]);
            fichas_ini[0] = f0; fichas_ini[1] = f1;
        }
        // Ponte: nunca cai, e o seguinte compara com o de antes dela.
        limpa(); joga(0, D_D8, 6); joga(0, D_PONTE, 1);
        CONFERE(F[0].est[0] == V_VALIDO && F[0].est[1] == V_VALIDO, "Ponte com 1 depois do 6: os dois ficam");
        F[0].n = 3; F[0].tipo[2] = D_D6;
        CONFERE(risco(0) == 83, "depois da Ponte, o D6 compara com o 6: risco 83, deu %d", risco(0));
        joga(0, D_D6, 4);
        CONFERE(F[0].est[0] == V_ANULADO && F[0].est[1] == V_VALIDO && F[0].est[2] == V_ANULADO,
                "4 depois de 6 e Ponte: caem o 6 e o 4, a Ponte fica");
        limpa(); joga(0, D_D4, 2); joga(0, D_PONTE, 4); joga(0, D_D6, 3);
        CONFERE(F[0].est[0] == V_VALIDO && F[0].est[1] == V_VALIDO && F[0].est[2] == V_VALIDO,
                "a Ponte com 4 nao sobe a regua: o 3 compara com o 2");
        limpa(); joga(0, D_PONTE, 3); joga(0, D_D2, 1);
        CONFERE(F[0].est[0] == V_VALIDO && F[0].est[1] == V_VALIDO, "Ponte primeira: o seguinte vale como o primeiro");
        limpa(); joga(0, D_D6, 5); joga(0, D_PONTE, 2); joga(0, D_GEMEO, 1);
        CONFERE(F[0].valor[2] == 5 && F[0].est[2] == V_VALIDO, "Gemeo depois da Ponte copia o de antes dela");
        // Pote Quente: +1 a cada 10 fichas no pote, valendo.
        {
            int pt = pote;
            pote = 60;
            limpa(); joga(0, D_POTE_QUENTE, 5); d = fim();
            CONFERE(d.total[0] == 5 + 2, "Pote Quente com 60 no pote: esperava 7, deu %d", d.total[0]);
            pote = 24;
            limpa(); joga(0, D_POTE_QUENTE, 5); d = fim();
            CONFERE(d.total[0] == 5, "Pote Quente com 24 no pote: esperava 5, deu %d", d.total[0]);
            pote = pt;
        }
        // Garimpeiro: valendo, os outros dados que valem voltam para a bolsa;
        // ele mesmo, os que cairam e os que ficaram na mao, nao.
        {
            jogador_t guarda = J[0];
            J[0].n_col = 9;
            for (int i = 0; i < 9; i++) { J[0].col[i] = (peca_t){ .tipo = D_D6, .fixo = 0 }; J[0].onde[i] = i < 7 ? NA_MAO : FORA; }
            limpa(); joga(0, D_D6, 5); joga(0, D_D4, 3); joga(0, D_GARIMPEIRO, 4); joga(0, D_D8, 7);
            F[0].idx[0] = 0; F[0].idx[1] = 3; F[0].idx[2] = 5; F[0].idx[3] = 1;
            d = fim();
            CONFERE(d.garimpo[0] == 1 << 3, "Garimpeiro: so o 7 que vale devia voltar (mascara %d)", d.garimpo[0]);
            garimpa(0, &d);
            CONFERE(J[0].onde[1] == NA_BOLSA && J[0].onde[5] == NA_MAO && J[0].onde[0] == NA_MAO && J[0].onde[3] == NA_MAO
                    && J[0].onde[7] == FORA, "Garimpeiro: so os outros que valem voltam para a bolsa");
            limpa(); joga(0, D_GARIMPEIRO, 4); d = fim();
            CONFERE(!d.garimpo[0] && !poder_armado(0, 0), "Garimpeiro sozinho nao devolve nada");
            limpa(); joga(0, D_D8, 6); joga(0, D_GARIMPEIRO, 4); d = fim();
            CONFERE(!d.garimpo[0], "Garimpeiro caido nao age");
            J[0] = guarda;
        }
        // Os dados novos: Previsivel, Oculto, Sacrificio, Vazio, Media, Vampiro,
        // Colecionador, Pacto e Assombracao.
        {
            int menor = 0;
            CONFERE(sorteia_valor(D_PREVISIVEL, 0, sempre_dois, &menor) == 1 && sorteia_valor(D_PREVISIVEL, 4, sempre_dois, &menor) == 5
                    && sorteia_valor(D_PREVISIVEL, 11, sempre_dois, &menor) == 12 && sorteia_valor(D_PREVISIVEL, 20, sempre_dois, &menor) == 12,
                    "Previsivel: 1, 2, 3... ate 12");
            limpa(); joga(0, D_D6, 4); F[0].n = 2; F[0].tipo[1] = D_PREVISIVEL; F[0].fixo[1] = 2;
            CONFERE(risco(0) == 100, "Previsivel: o 3 depois de um 4 cai com certeza (%d)", risco(0));
            F[0].fixo[1] = 3;
            CONFERE(risco(0) == 0, "Previsivel: o 4 depois de um 4 vale com certeza (%d)", risco(0));
            // Oculto: escondido nao cai nem derruba; no fim aparece e a sequencia e refeita.
            limpa(); joga(0, D_D8, 5); joga_com(0, D_OCULTO, 3, sempre_dois);
            CONFERE(F[0].escondido[1] && F[0].est[1] == V_ESPERA && F[0].est[0] == V_VALIDO && F[0].pontos == 5,
                    "Oculto: escondido devia ficar fora da sequencia");
            joga(0, D_D6, 6);
            CONFERE(F[0].est[2] == V_VALIDO, "Oculto: o seguinte compara com o de antes dele");
            desfecho_t pv;
            calcula_desfecho(&pv, false);
            CONFERE(pv.total[0] == 11 && F[0].escondido[1], "Oculto: a previa nao sabe o numero (%d)", pv.total[0]);
            d = fim();
            CONFERE(!F[0].escondido[1] && F[0].est[0] == V_ANULADO && F[0].est[1] == V_ANULADO && d.total[0] == 6,
                    "Oculto: o 3 aparece, derruba o 5 e o 6 recomeca (total %d)", d.total[0]);
            int revela = 0;
            for (int i = 0; i < n_ev; i++) revela += ev[i].tipo == EV_REVELA;
            CONFERE(revela == 1, "Oculto: devia ter o evento de revelar");
            CONFERE(melhor_lance(0, &(peca_t){ 0 }), "melhor lance com o Oculto ja aberto");
            limpa(); joga(0, D_D4, 2); joga_com(0, D_OCULTO, 8, sempre_dois);
            {
                peca_t cp;
                CONFERE(melhor_lance(0, &cp) && cp.tipo == D_D4, "Coringa nao copia o Oculto escondido");
            }
            // Sacrificio: nao pontua; valendo, x2 no menor que pontua.
            limpa(); joga(0, D_D4, 2); joga(0, D_SACRIFICIO, 3); joga(0, D_D8, 5); d = fim();
            CONFERE(d.total[0] == 4 + 0 + 5, "Sacrificio: esperava 9, deu %d", d.total[0]);
            // Vazio: vale 0, nunca cai, e baixa a barra.
            limpa(); joga(0, D_D12, 10); joga(0, D_VAZIO, 0); joga(0, D_D4, 2); d = fim();
            CONFERE(F[0].est[0] == V_VALIDO && F[0].est[1] == V_VALIDO && F[0].est[2] == V_VALIDO && d.total[0] == 12,
                    "Vazio: esperava 12, deu %d", d.total[0]);
            limpa(); joga(0, D_D12, 10); F[0].n = 2; F[0].tipo[1] = D_VAZIO;
            CONFERE(risco(0) == 0 && sorteia_valor(D_VAZIO, 0, sempre_dois, &menor) == 0, "Vazio nunca cai e vale 0");
            // Vazio nao pode ser anulado: nem pela sequencia nem por dado nenhum.
            limpa(); joga(0, D_VAZIO, 0); joga(1, D_LASER, 6); d = fim();
            CONFERE(d.est[0][0] == V_VALIDO, "Vazio anulado pelo Laser");
            limpa(); joga(0, D_D6, 4); joga(0, D_VAZIO, 0); joga(0, D_SANGUESSUGA, 3);
            CONFERE(F[0].est[1] == V_VALIDO && F[0].est[2] == V_VALIDO, "Vazio sugado pela Sanguessuga");
            limpa(); joga(0, D_VAZIO, 0); joga(0, D_SORTE_REVES, -3);
            CONFERE(F[0].est[0] == V_VALIDO && F[0].est[1] == V_ANULADO, "Vazio derrubado por um negativo depois dele");
            limpa(); joga(0, D_EGOISTA, 5); joga(0, D_VAZIO, 0);
            CONFERE(F[0].est[0] == V_VALIDO && F[0].est[1] == V_VALIDO, "Vazio anulado pelo Egoista");
            limpa(); joga(0, D_D6, 3); joga(0, D_VAZIO, 0); joga(0, D_MALDITO, 5);
            CONFERE(F[0].est[0] == V_ANULADO && F[0].est[1] == V_VALIDO, "Vazio anulado pelo Agouro");
            CONFERE(nao_anulavel_t(D_VAZIO) && !nao_roubavel_t(D_VAZIO), "Vazio: nao anulavel, mas pode ser roubado");
            // Media: + o total dividido por 4.
            limpa(); joga(0, D_D6, 4); joga(0, D_MEDIA, 4); joga(0, D_D8, 8); d = fim();
            CONFERE(d.total[0] == 16 + 4, "Media: esperava 20, deu %d", d.total[0]);
            // Vampiro: valendo, -1 em cada dado do oponente que vale.
            limpa(); joga(1, D_D6, 3); joga(1, D_D6, 5); joga(0, D_VAMPIRO, 1); d = fim();
            CONFERE(d.total[1] == 2 + 4 && d.total[0] == 1, "Vampiro: oponente devia ficar com 6, ficou %d", d.total[1]);
            limpa(); joga(1, D_D6, 3); joga(0, D_D4, 4); joga(0, D_VAMPIRO, 2); d = fim();
            CONFERE(d.total[1] == 3, "Vampiro caido nao age");
            // Colecionador: com 6, + metade dos dados que voce tem.
            for (int j = 0; j < 2; j++) colecao_inicial(&J[j]);
            int tem = em_jogo(&J[0]);
            limpa(); joga(0, D_COLECIONADOR, 6); d = fim();
            CONFERE(d.total[0] == 6 + tem / 2, "Colecionador com 6: esperava %d, deu %d", 6 + tem / 2, d.total[0]);
            limpa(); joga(0, D_COLECIONADOR, 5); d = fim();
            CONFERE(d.total[0] == 5, "Colecionador sem 6 nao ganha nada");
            // Pacto: lancado, um Fantasma na sua bolsa; Assombracao valendo, na do oponente.
            int c0 = J[0].n_col, c1 = J[1].n_col;
            limpa(); joga(0, D_D8, 7); joga(0, D_PACTO, 2);           // o Pacto caiu: cobra do mesmo jeito
            recolhe_quebrados();
            CONFERE(J[0].n_col == c0 + 1 && J[0].col[c0].tipo == D_FANTASMA && J[1].n_col == c1, "Pacto: um Fantasma na sua bolsa");
            limpa(); joga(0, D_ASSOMBRACAO, 4);
            recolhe_quebrados();
            CONFERE(J[1].n_col == c1 + 2 && J[1].col[c1].tipo == D_FANTASMA && J[1].col[c1 + 1].tipo == D_FANTASMA,
                    "Assombracao valendo: dois Fantasmas na bolsa dele");
            {
                int nc = J[1].n_col;
                limpa(); joga(0, D_ASSOMBRACAO, 4); joga(1, D_D6, 5);
                desfecho_t da = fim();
                CONFERE(da.total[0] == 4 && da.total[1] == 5 - ASSOMBRA_PTS && ASSOMBRA_PTS == 2,
                        "Assombracao valendo: o susto, -2 no oponente (deu %d x %d)", da.total[0], da.total[1]);
                limpa(); joga(0, D_D6, 6); joga(0, D_ASSOMBRACAO, 2); joga(1, D_D6, 5);
                da = fim();
                CONFERE(da.total[0] == 0 && da.total[1] == 5, "Assombracao caida: sem susto (deu %d x %d)", da.total[0], da.total[1]);
                J[1].n_col = nc;
            }
            limpa(); joga(0, D_D6, 6); joga(0, D_ASSOMBRACAO, 2);
            recolhe_quebrados();
            CONFERE(J[1].n_col == c1 + 2, "Assombracao caida nao assombra");
            some_fantasmas();
            for (int j = 0; j < 2; j++) colecao_inicial(&J[j]);
            // Ficha Velha: valendo, conta o que tirou; anulada (caida ou atacada), +4 no fim.
            limpa(); joga(0, D_FICHA_VELHA, 2); d = fim();
            CONFERE(d.total[0] == 2, "Ficha Velha valendo: esperava 2, deu %d", d.total[0]);
            limpa(); joga(0, D_D6, 5); joga(0, D_FICHA_VELHA, 1); d = fim();
            CONFERE(F[0].est[0] == V_ANULADO && F[0].est[1] == V_ANULADO && d.total[0] == FICHA_VELHA_PTS,
                    "Ficha Velha caida: os dois anulados e +%d, deu %d", FICHA_VELHA_PTS, d.total[0]);
            CONFERE(poder_armado(0, 1) == 1, "Ficha Velha anulada: o poder fica armado");
            limpa(); joga(0, D_FICHA_VELHA, 2); joga(1, D_LASER, 6); d = fim();
            CONFERE(d.est[0][0] == V_ANULADO && d.total[0] == FICHA_VELHA_PTS,
                    "Ficha Velha atacada pelo Laser: +%d, deu %d", FICHA_VELHA_PTS, d.total[0]);
            // Sanguessuga: ao pousar anula o seu de antes, nunca cai, e nada a anula.
            limpa(); joga(0, D_D6, 5); joga(0, D_SANGUESSUGA, 3);
            CONFERE(F[0].est[0] == V_ANULADO && F[0].est[1] == V_VALIDO && ver_tipo == 4,
                    "Sanguessuga menor: suga o 5 e fica (est %d %d)", F[0].est[0], F[0].est[1]);
            joga(0, D_D6, 4);                                       // compara com ela (3): vale
            joga(0, D_D4, 1);                                       // menor que o 4: cai so o 4 e ele
            d = fim();
            CONFERE(F[0].est[1] == V_VALIDO && F[0].est[2] == V_ANULADO && F[0].est[3] == V_ANULADO && d.total[0] == 3,
                    "Sanguessuga: a seguir a sequencia parte dela (total %d)", d.total[0]);
            limpa(); joga(0, D_D6, 2); joga(0, D_SANGUESSUGA, 7); joga(0, D_D4, 3); d = fim();
            CONFERE(F[0].est[0] == V_ANULADO && F[0].est[1] == V_VALIDO && F[0].est[2] == V_ANULADO && d.total[0] == 7,
                    "Sanguessuga maior tambem suga, e o 3 cai sem derruba-la (total %d)", d.total[0]);
            limpa(); joga(0, D_SANGUESSUGA, 6); d = fim();
            CONFERE(F[0].est[0] == V_VALIDO && d.total[0] == 6, "Sanguessuga sozinha so vale");
            limpa(); joga(0, D_ESCUDO, 4); joga(0, D_SANGUESSUGA, 2); d = fim();
            CONFERE(F[0].est[0] == V_VALIDO && d.total[0] == 6, "o Escudo resiste a Sanguessuga (total %d)", d.total[0]);
            limpa(); joga(0, D_SANGUESSUGA, 8); joga(1, D_LASER, 6); d = fim();
            CONFERE(d.est[0][0] == V_VALIDO && d.total[0] == 8, "o Laser nao anula a Sanguessuga");
            limpa(); joga(0, D_D8, 6); F[0].n = 2; F[0].tipo[1] = D_SANGUESSUGA;
            CONFERE(risco(0) == 0, "Sanguessuga nunca cai: risco 0");
            limpa(); joga(0, D_D8, 6); joga(0, D_SANGUESSUGA, 2); joga(0, D_MALDITO, 3);   // o Agouro zera a sequencia
            CONFERE(F[0].est[1] == V_VALIDO, "o Agouro nao derruba a Sanguessuga");
            // Treno valendo: +1, +2, +3 nos seus dados valendo antes dele (dentro
            // dos multiplicadores); caido, nada.
            limpa(); joga(0, D_D4, 2); joga(0, D_D6, 3); joga(0, D_D6, 5); joga(0, D_TRENO, 6); d = fim();
            CONFERE(d.total[0] == 2 + 3 + 5 + 6 + 1 + 2 + 3, "Treno: esperava 22, deu %d", d.total[0]);
            CONFERE(n_ev == 1 && ev[0].tipo == EV_BONUS && ev[0].por_dado[0] == 1 && ev[0].por_dado[2] == 3,
                    "Treno: um evento de bonus, +1 no primeiro e +3 no terceiro");
            limpa(); joga(0, D_D6, 5); joga(0, D_D4, 1); joga(0, D_D6, 4); joga(0, D_TRENO, 6); d = fim();
            CONFERE(d.total[0] == 4 + 6 + 1, "Treno: so o valendo de antes ganha (+1), deu %d", d.total[0]);
            limpa(); joga(0, D_DOBRO, 2); joga(0, D_D6, 5); joga(0, D_TRENO, 6); d = fim();
            CONFERE(d.total[0] == (2 + 1) + (5 + 2) * 2 + 6, "Treno com o Dobro: esperava 23, deu %d", d.total[0]);
            limpa(); joga(0, D_D8, 7); joga(0, D_TRENO, 3); d = fim();
            CONFERE(d.total[0] == 0, "Treno caido nao puxa");
            limpa(); joga(0, D_TRENO, 5); d = fim();
            CONFERE(d.total[0] == 5 && poder_armado(0, 0) == 0, "Treno sozinho: so o que tirou");
            // Boneco de Neve valendo com 8: congela e anula o 4o do oponente.
            limpa(); joga(1, D_D4, 1); joga(1, D_D4, 2); joga(1, D_D6, 3); joga(1, D_D8, 5); joga(0, D_BONECO, 8); d = fim();
            CONFERE(d.est[1][3] == V_ANULADO && d.total[1] == 6 && d.total[0] == 8, "Boneco: o 4o do oponente cai (total %d)", d.total[1]);
            CONFERE(poder_armado(0, 0) == 1, "Boneco com 8: armado");
            limpa(); joga(1, D_D4, 1); joga(1, D_D4, 2); joga(1, D_D6, 3); joga(1, D_D8, 5); joga(0, D_BONECO, 7); d = fim();
            CONFERE(d.est[1][3] == V_VALIDO && d.total[1] == 11, "Boneco com 7 nao congela");
            limpa(); joga(1, D_D4, 1); joga(1, D_D4, 2); joga(1, D_D6, 3); joga(0, D_BONECO, 8); d = fim();
            CONFERE(d.total[1] == 6, "Boneco: sem 4o dado, nada");
            limpa(); joga(1, D_D4, 1); joga(1, D_D4, 2); joga(1, D_D6, 3); joga(1, D_ESCUDO, 4); joga(0, D_BONECO, 8); d = fim();
            CONFERE(d.est[1][3] == V_VALIDO, "o Escudo no 4o resiste ao Boneco");
            limpa(); joga(1, D_SEGURANCA, 1); joga(1, D_D4, 2); joga(1, D_D6, 3); joga(1, D_D8, 5); joga(0, D_BONECO, 8); d = fim();
            CONFERE(d.est[1][0] == V_ANULADO && d.est[1][3] == V_VALIDO, "Boneco: o Seguranca leva no lugar do 4o");
            limpa(); joga(1, D_D4, 1); joga(1, D_D4, 2); joga(1, D_D6, 3); joga(1, D_D8, 5);
            joga(0, D_D12, 9); joga(0, D_BONECO, 8); d = fim();
            CONFERE(d.est[1][3] == V_VALIDO, "Boneco caido nao congela");
            // Jingle Bell: com 2 ou mais valendo, +3 em cada; um so, nada.
            limpa(); joga(0, D_JINGLE, 2); joga(0, D_JINGLE, 3); d = fim();
            CONFERE(d.total[0] == 2 + 3 + 2 * JINGLE_PTS, "dois Jingle Bells: esperava %d, deu %d", 2 + 3 + 2 * JINGLE_PTS, d.total[0]);
            CONFERE(poder_armado(0, 0) == 1 && poder_armado(0, 1) == 1, "dois sinos valendo: armados");
            limpa(); joga(0, D_JINGLE, 1); joga(0, D_JINGLE, 2); joga(0, D_D6, 3); joga(0, D_JINGLE, 3); d = fim();
            CONFERE(d.total[0] == 1 + 2 + 3 + 3 + 3 * JINGLE_PTS, "tres Jingle Bells: esperava %d, deu %d", 1 + 2 + 3 + 3 + 3 * JINGLE_PTS, d.total[0]);
            limpa(); joga(0, D_JINGLE, 2); joga(0, D_D6, 6); joga(0, D_JINGLE, 3); d = fim();
            CONFERE(d.total[0] == 2, "um Jingle so valendo (o outro caiu) nao toca: deu %d", d.total[0]);
            limpa(); joga(0, D_JINGLE, 4); d = fim();
            CONFERE(d.total[0] == 4 && poder_armado(0, 0) == 0, "um Jingle sozinho nao toca");
            // Terminando valendo, deixa uma copia (com os adesivos) na bolsa
            // ate o fim da partida; caido, nao deixa.
            {
                for (int j = 0; j < 2; j++) colecao_inicial(&J[j]);
                int n0 = J[0].n_col;
                J[0].col[n0] = nova_peca(D_JINGLE);
                ad_cola(&J[0].col[n0], 2, AD_CONFETE);
                J[0].onde[n0] = NA_MAO;
                J[0].n_col++;
                limpa(); joga(0, D_D6, 6); joga_ad(0, n0, 2);        // caiu: sem copia
                CONFERE(F[0].est[1] != V_VALIDO, "Jingle depois do 6: caiu");
                recolhe_quebrados();
                CONFERE(J[0].n_col == n0 + 1 && !jingle_copias[0], "Jingle caido: sem copia (%d dados)", J[0].n_col);
                J[0].onde[n0] = NA_MAO;
                limpa(); joga(0, D_D6, 1); joga_ad(0, n0, 2);        // valendo: a copia
                CONFERE(F[0].est[1] == V_VALIDO, "Jingle depois do 1: vale");
                recolhe_quebrados();
                CONFERE(J[0].n_col == n0 + 2 && J[0].col[n0 + 1].tipo == D_JINGLE && J[0].col[n0 + 1].fixo == 1
                        && ad_no_lado(&J[0].col[n0 + 1], 2) == AD_CONFETE && J[0].onde[n0 + 1] == NA_BOLSA
                        && jingle_copias[0] == 2, "Jingle: a copia, com o adesivo, na bolsa");
                some_fantasmas();
                CONFERE(J[0].n_col == n0 + 1 && J[0].col[n0].tipo == D_JINGLE && J[0].col[n0].fixo == 0,
                        "fim da partida: a copia some, o original fica");
                // O Fragil quebra a copia (com os adesivos dela, o Fragil
                // vem junto): ela vira Quebrado, mas ainda some no fim da
                // partida e o original fica. Quebrando o original, ele fica
                // como Quebrado e a copia some.
                for (int caso = 0; caso < 2; caso++) {
                    colecao_inicial(&J[0]);
                    int o = J[0].n_col, c = o + 1, q = caso ? o : c;
                    J[0].col[o] = nova_peca(D_JINGLE);
                    ad_cola(&J[0].col[o], 2, AD_FRAGIL);
                    J[0].col[c] = J[0].col[o];
                    J[0].col[c].fixo = 1;
                    J[0].onde[o] = J[0].onde[c] = NA_BOLSA;
                    J[0].n_col = c + 1;
                    J[0].onde[q] = NA_MAO;
                    limpa(); joga(0, D_D4, 4); joga_ad(0, q, 2); joga(1, D_D4, 3);   // o 2 depois do 4: anulado
                    desfecho_t df = fim();
                    adesivos_ficam(0, &df);
                    recolhe_quebrados();
                    CONFERE(J[0].col[q].tipo == D_QUEBRADO && J[0].de_copia[q] == (caso == 0),
                            "Fragil no Jingle %s: vira Quebrado (marca de copia %d)", caso ? "original" : "copia", J[0].de_copia[q]);
                    some_fantasmas();
                    int sinos = 0, quebrados = 0, copias = 0;
                    for (int i = 0; i < J[0].n_col; i++) {
                        sinos += J[0].col[i].tipo == D_JINGLE;
                        copias += copia_jingle(&J[0].col[i]);
                        quebrados += J[0].col[i].tipo == D_QUEBRADO;
                    }
                    CONFERE(J[0].n_col == o + 1 && !copias && sinos == (caso == 0) && quebrados == (caso == 1),
                            "fim da partida, %s quebrado: %d dados, %d Jingle, %d Quebrado (copias %d)",
                            caso ? "o original" : "a copia", J[0].n_col, sinos, quebrados, copias);
                }
                // A Medusa petrifica a copia: a pedra tambem some no fim da partida.
                {
                    colecao_inicial(&J[0]);
                    int o = J[0].n_col;
                    J[0].col[o] = nova_peca(D_JINGLE);
                    J[0].col[o].fixo = 1;
                    J[0].col[o + 1] = nova_peca(D_MEDUSA);
                    J[0].onde[o] = J[0].onde[o + 1] = NA_MAO;
                    J[0].n_col = o + 2;
                    limpa(); joga_ad(0, o, 3); joga_ad(0, o + 1, 9); joga(1, D_D4, 1);
                    desfecho_t df = fim();
                    medusa_petrifica(0, &df);
                    CONFERE(df.medusa[0] && J[0].col[o].tipo == D_QUEBRADO && J[0].de_copia[o] && !J[0].de_copia[o + 1],
                            "Medusa na copia do Jingle: pedra marcada (%d)", J[0].de_copia[o]);
                    some_fantasmas();
                    CONFERE(J[0].n_col == o + 1 && J[0].col[o].tipo == D_QUEBRADO && J[0].col[o].fixo == 9,
                            "fim da partida: a pedra da copia some, a da Medusa fica (%d dados)", J[0].n_col);
                }
                // Com a bolsa no minimo, o que era copia e sai da bolsa deixa um
                // d4 no lugar: esse d4 tambem so fica ate o fim da partida.
                {
                    J[0].n_col = FILA_NORMAL;
                    for (int i = 0; i < FILA_NORMAL; i++) { J[0].col[i] = nova_peca(D_D6); J[0].onde[i] = NA_BOLSA; J[0].de_copia[i] = 0; }
                    J[0].col[3] = (peca_t){ .tipo = D_QUEBRADO, .fixo = 2 };
                    J[0].onde[3] = NA_MAO;
                    J[0].de_copia[3] = 1;                                  // o que sobrou de uma copia quebrada
                    limpa(); joga_ad(0, 3, 2); joga(1, D_D4, 1);
                    recolhe_quebrados();
                    CONFERE(J[0].n_col == FILA_NORMAL && J[0].col[3].tipo == D_D4 && J[0].de_copia[3],
                            "bolsa no minimo: o Quebrado da copia deixa um d4 marcado");
                    some_fantasmas();
                    CONFERE(J[0].n_col == FILA_NORMAL - 1 && !J[0].de_copia[3],
                            "fim da partida: o d4 no lugar da copia some (%d dados)", J[0].n_col);
                }
                for (int j = 0; j < 2; j++) colecao_inicial(&J[j]);
            }
            // Furia (d6): tirando 4 a 6 guarda +2, tirando 1 ou 2 perde 1; o bonus soma no que tira.
            CONFERE(TIPO[D_FURIA].lados == 6 && furia_depois(0, 4) == 2 && furia_depois(0, 6) == 2 && furia_depois(2, 5) == 4
                    && furia_depois(4, 1) == 3 && furia_depois(3, 2) == 2 && furia_depois(3, 3) == 3
                    && furia_depois(0, 1) == -1 && furia_depois((uint8_t)(int8_t)-1, 1) == -2 && furia_depois(FURIA_MAX, 4) == FURIA_MAX,
                    "Furia: a conta do bonus");
            limpa(); joga(0, D_FURIA, 4); d = fim();
            CONFERE(d.total[0] == 4 + 2, "Furia com 4: esperava 6, deu %d", d.total[0]);
            limpa(); F[0].fixo[0] = 3; joga(0, D_FURIA, 1); d = fim();
            CONFERE(d.total[0] == 1 + 2, "Furia +3 que tira 1: esperava 3, deu %d", d.total[0]);
            limpa(); F[0].fixo[1] = (uint8_t)(int8_t)-3; joga(0, D_D4, 1); joga(0, D_FURIA, 3); d = fim();
            CONFERE(d.total[0] == 1 + 3 - 3, "Furia negativa: esperava 1, deu %d", d.total[0]);
            {
                int n0 = J[0].n_col;
                J[0].col[n0] = (peca_t){ .tipo = D_FURIA, .fixo = 2 };
                J[0].n_col++;
                limpa(); joga(0, D_D8, 8); F[0].fixo[1] = 2; joga_ad(0, n0, 4); d = fim();   // caiu: guarda mesmo assim
                contadores_ficam(0, &d);
                CONFERE(J[0].col[n0].fixo == 4, "Furia guarda o 4 mesmo caida (fixo %d)", J[0].col[n0].fixo);
                J[0].n_col--;
            }
            // Onda: pontua o que tirou; valendo, guarda; com 9, vira Tsunami.
            {
                int n0 = J[0].n_col;
                J[0].col[n0] = (peca_t){ .tipo = D_ONDA, .fixo = 4 };
                J[0].n_col++;
                limpa(); F[0].fixo[0] = 4; joga_ad(0, n0, 3); d = fim();
                CONFERE(d.total[0] == 3 && !strcmp(F[0].tag[0], "4+3/9") && !d.onda[0], "Onda: pontua 3 e guarda (tag %s, %d)", F[0].tag[0], d.total[0]);
                contadores_ficam(0, &d);
                CONFERE(J[0].col[n0].tipo == D_ONDA && J[0].col[n0].fixo == 7, "Onda guardou 7 (%d)", J[0].col[n0].fixo);
                limpa(); F[0].fixo[0] = 7; joga_ad(0, n0, 2); d = fim();
                CONFERE(d.onda[0] == 1 && n_ev == 1 && ev[0].tipo == EV_ONDA && poder_armado(0, 0) == 1, "Onda com 9: vira Tsunami");
                contadores_ficam(0, &d);
                CONFERE(J[0].col[n0].tipo == D_TSUNAMI && J[0].col[n0].fixo == 0, "a Onda virou Tsunami na bolsa");
                J[0].col[n0] = (peca_t){ .tipo = D_ONDA, .fixo = 7 };
                limpa(); joga(0, D_D6, 5); F[0].fixo[1] = 7; joga_ad(0, n0, 4); joga(0, D_D4, 1); d = fim();
                CONFERE(!d.onda[0], "Onda caida nao vira");
                contadores_ficam(0, &d);
                CONFERE(J[0].col[n0].tipo == D_ONDA && J[0].col[n0].fixo == 7, "Onda caida nao guarda");
                // Guardou 9 valendo: vira, mesmo sem o aviso da rodada (d.onda).
                limpa(); F[0].fixo[0] = 7; joga_ad(0, n0, 2); d = fim(); d.onda[0] = 0;
                contadores_ficam(0, &d);
                CONFERE(J[0].col[n0].tipo == D_TSUNAMI && J[0].col[n0].fixo == 0, "a Onda que guarda 9 vira Tsunami, com ou sem o aviso");
                // A que ficou com 9 guardados sem virar (versao de antes): vira no
                // fim da proxima rodada (valendo ou nao) e no comeco da partida.
                J[0].col[n0] = (peca_t){ .tipo = D_ONDA, .fixo = 9 };
                limpa(); joga(0, D_D6, 5); F[0].fixo[1] = 9; joga_ad(0, n0, 4); joga(0, D_D4, 1); d = fim();
                contadores_ficam(0, &d);
                CONFERE(J[0].col[n0].tipo == D_TSUNAMI, "a Onda com 9 guardados vira no fim da rodada, ate caida");
                J[0].col[n0] = (peca_t){ .tipo = D_ONDA, .fixo = 9 };
                zera_acumuladores(&J[0].col[n0], 1);
                CONFERE(J[0].col[n0].tipo == D_TSUNAMI && J[0].col[n0].fixo == 0, "a Onda com 9 guardados vira no comeco da partida");
                J[0].col[n0] = (peca_t){ .tipo = D_ONDA, .fixo = 8 };
                zera_acumuladores(&J[0].col[n0], 1);
                CONFERE(J[0].col[n0].tipo == D_ONDA && J[0].col[n0].fixo == 8, "a Onda com 8 segue Onda, com os 8");
                J[0].n_col--;
                limpa(); F[0].fixo[0] = 8; joga(0, D_ONDA, 4); d = fim();    // sem peca da bolsa (a copia do Coringa): nao vira
                CONFERE(!d.onda[0], "Onda sem peca nao vira");
            }
            // Tsunami valendo de 9 a 12: anula um dado do oponente.
            limpa(); joga(1, D_D6, 5); joga(0, D_TSUNAMI, 10); d = fim();
            CONFERE(d.est[1][0] == V_ANULADO && d.total[0] == 10 && d.total[1] == 0, "Tsunami com 10 anula o 5");
            limpa(); joga(1, D_D6, 5); joga(0, D_TSUNAMI, 8); d = fim();
            CONFERE(d.est[1][0] == V_VALIDO, "Tsunami com 8 nao anula");
            CONFERE(sem_sorteio(D_TSUNAMI) && peso_dado(D_TSUNAMI, 0) == 0 && !dado_liberado(D_TSUNAMI) && no_catalogo(D_TSUNAMI),
                    "Tsunami: so da Onda, mas na colecao");
            // Tres Patinhos: na 3a, 6a... vez lancados, x3 se valem; a contagem fica no dado.
            limpa(); joga(0, D_PATINHOS, 3); d = fim();
            CONFERE(d.total[0] == 3, "Patinhos na 1a vez: 3, deu %d", d.total[0]);
            limpa(); F[0].fixo[0] = 2; joga(0, D_PATINHOS, 3); d = fim();
            CONFERE(d.total[0] == 9 && !strcmp(F[0].tag[0], "x3") && poder_armado(0, 0) == 1, "Patinhos na 3a vez: x3, deu %d", d.total[0]);
            limpa(); F[0].fixo[1] = 5; joga(0, D_DOBRO, 1); joga(0, D_PATINHOS, 4); d = fim();
            CONFERE(d.total[0] == 1 + 4 * 4, "Patinhos na 6a vez com o Dobro: x3 + x2 = x4, deu %d", d.total[0]);
            {
                int n0 = J[0].n_col;
                J[0].col[n0] = (peca_t){ .tipo = D_PATINHOS, .fixo = 1 };
                J[0].n_col++;
                limpa(); F[0].fixo[0] = 1; joga_ad(0, n0, 2); d = fim();
                contadores_ficam(0, &d);
                CONFERE(J[0].col[n0].fixo == 2, "Patinhos valendo contam mais um");
                limpa(); joga(0, D_D6, 6); F[0].fixo[1] = 2; joga_ad(0, n0, 2); d = fim();
                contadores_ficam(0, &d);
                CONFERE(J[0].col[n0].fixo == 3, "Patinhos caidos tambem contam (%d)", J[0].col[n0].fixo);
                J[0].n_col--;
            }
            // Revolver: cada lance carrega uma bala; o quarto dispara, +12, e o tambor esvazia.
            limpa(); joga(0, D_REVOLVER, 4); d = fim();
            CONFERE(d.total[0] == 4 && !F[0].tag[0][0], "Revolver com 1 bala: 4, deu %d", d.total[0]);
            limpa(); F[0].fixo[0] = 2; joga(0, D_REVOLVER, 4); d = fim();
            CONFERE(d.total[0] == 4, "Revolver com 3 balas: 4, deu %d", d.total[0]);
            limpa(); F[0].fixo[0] = 3; joga(0, D_REVOLVER, 4); d = fim();
            CONFERE(d.total[0] == 4 + REVOLVER_TIRO && REVOLVER_TIRO == 12 && !strcmp(F[0].tag[0], "+12"), "Revolver na 4a: 16, deu %d", d.total[0]);
            limpa(); joga(0, D_D6, 6); F[0].fixo[1] = 3; joga(0, D_REVOLVER, 2); d = fim();
            CONFERE(d.total[0] == REVOLVER_TIRO && d.est[0][1] == V_ANULADO && poder_armado(0, 1) == 1,
                    "Revolver anulado na 4a: o tiro ja saiu, +12 no fim, deu %d", d.total[0]);
            {   // A Dinamite: cada lance que nao cai nela poe +2 no pavio (ate 30), e a mesa mostra no pouso
                int n0 = J[0].n_col, cresce = 0, fora = 0, nela = 0, mostra = 0;
                J[0].col[n0] = nova_peca(D_D6);
                ad_cola(&J[0].col[n0], 6, AD_DINAMITE);
                J[0].n_col++;
                for (int i = 0; i < 120; i++) {
                    limpa(); primeiro = 0; vez = 0; n_pouso = 0; n_voo = 0;
                    J[0].pavio[n0] = i % 10 == 9 ? DINAMITE_MAX : 0;     // de vez em quando, ja no teto
                    int antes = J[0].pavio[n0];
                    F[0].idx[0] = (int8_t)n0; F[0].tipo[0] = D_D6; F[0].n = 1;
                    lanca_proximo();
                    n_voo = 0;
                    if (F[0].lado[0] == 6) { nela += J[0].pavio[n0] == antes && !pavio_mais[0][0]; continue; }
                    fora++;
                    int espera = antes + 2 > DINAMITE_MAX ? DINAMITE_MAX : antes + 2;
                    cresce += J[0].pavio[n0] == espera && pavio_mais[0][0] == espera - antes;
                    F[0].lancados = 1;
                    adesivos_pousou(0, 0);
                    mostra += espera > antes ? n_pouso == 1 && pouso_q[0].ad == AD_DINAMITE && pouso_q[0].n == 2 && pouso_dura(&pouso_q[0]) < 1
                                             : n_pouso == 0;
                    n_pouso = 0;
                }
                CONFERE(DINAMITE_CADA == 2 && fora > 60 && cresce == fora && mostra == fora && nela == 120 - fora,
                        "Dinamite: +2 no pavio por lance fora dela e a mesa mostra (%d/%d/%d de %d)", cresce, mostra, nela, fora);
                J[0].n_col--;
                J[0].pavio[n0] = 0;
            }
            {
                int n0 = J[0].n_col;
                J[0].col[n0] = (peca_t){ .tipo = D_REVOLVER, .fixo = 1 };
                J[0].n_col++;
                limpa(); F[0].fixo[0] = 1; joga_ad(0, n0, 2); d = fim();
                contadores_ficam(0, &d);
                CONFERE(J[0].col[n0].fixo == 2, "Revolver: mais uma bala (%d)", J[0].col[n0].fixo);
                limpa(); joga(0, D_D6, 6); F[0].fixo[1] = 2; joga_ad(0, n0, 2); d = fim();
                contadores_ficam(0, &d);
                CONFERE(d.est[0][1] == V_ANULADO && J[0].col[n0].fixo == 3, "Revolver anulado tambem carrega (%d)", J[0].col[n0].fixo);
                limpa(); F[0].fixo[0] = 3; joga_ad(0, n0, 3); d = fim();
                contadores_ficam(0, &d);
                CONFERE(d.total[0] == 3 + REVOLVER_TIRO && J[0].col[n0].fixo == 0, "Revolver: disparou e esvaziou (%d, %d)", d.total[0], J[0].col[n0].fixo);
                // Disparou e alguem correu: o tambor esvazia do mesmo jeito (antes
                // ficava cheio e disparava de novo no lance seguinte)
                for (int quem = 0; quem < 2; quem++) {
                    J[0].col[n0].fixo = 3;
                    limpa(); F[0].fixo[0] = 3; joga_ad(0, n0, 3);
                    CONFERE(revolver_dispara(F[0].fixo[0]), "Revolver: a 4a bala dispara");
                    int pote0 = pote;
                    pote = 10; vez = quem; fase = F_APOSTA;
                    executa(OP_CORRER);
                    CONFERE(fase == F_RESULTADO && J[0].col[n0].fixo == 0,
                            "Revolver: disparou e %s correu, o tambor esvazia (%d)", quem ? "o oponente" : "ele mesmo", J[0].col[n0].fixo);
                    pote = pote0;
                }
                J[0].col[n0].fixo = 1;
                limpa(); F[0].fixo[0] = 1; joga_ad(0, n0, 5);
                { int pote0 = pote; pote = 10; vez = 1; fase = F_APOSTA; executa(OP_CORRER); pote = pote0; }
                CONFERE(J[0].col[n0].fixo == 2, "Revolver: lancado e o oponente correu, carrega a bala (%d)", J[0].col[n0].fixo);
                J[0].n_col--;
            }
            {
                int cb = 0;
                while (cb < N_PERSO - 1 && strcmp(PERSO[cb].nome, "O CAUBÓI")) cb++;
                CONFERE(PERSO[cb].nucleo[0] == D_REVOLVER && PERSO[cb].fav[0] == D_REVOLVER, "o Revolver e do Caubói");
            }
            // Digital: acende o ultimo valido +1, seja qual for; primeiro, 1. Nunca cai.
            limpa(); joga(0, D_D6, 4); joga(0, D_DIGITAL, 1); d = fim();
            CONFERE(F[0].valor[1] == 5 && d.est[0][1] == V_VALIDO && d.total[0] == 9, "Digital depois do 4: 5, deu %d (%d)", F[0].valor[1], d.total[0]);
            limpa(); joga(0, D_DIGITAL, 6); d = fim();
            CONFERE(F[0].valor[0] == 1 && d.total[0] == 1, "Digital primeiro: 1, deu %d", F[0].valor[0]);
            limpa(); joga(0, D_D20, 20); joga(0, D_DIGITAL, 3);
            CONFERE(F[0].valor[1] == 21 && F[0].est[1] == V_VALIDO, "Digital depois do 20: 21, deu %d", F[0].valor[1]);
            limpa(); joga(0, D_D6, 3); joga(0, D_D6, 5); joga(0, D_D6, 2); joga(0, D_DIGITAL, 6);
            CONFERE(F[0].valor[3] == 4 && F[0].est[3] == V_VALIDO, "Digital depois de uma queda: o 3 +1, deu %d", F[0].valor[3]);
            limpa(); joga(0, D_D6, 4); joga(0, D_PONTE, 1); joga(0, D_DIGITAL, 1);
            CONFERE(F[0].valor[2] == 5, "Digital passa por cima da Ponte: 5, deu %d", F[0].valor[2]);
            limpa(); joga(0, D_D6, 3); joga(0, D_CALIBRE, 4); joga_com(0, D_DIGITAL, 1, sempre_dois);
            CONFERE(F[0].valor[2] == 6 && F[0].calibre[2], "Digital com o Calibre antes: 4 +1 +1, deu %d", F[0].valor[2]);
            limpa(); joga(0, D_D12, 11); F[0].n = 2; F[0].tipo[1] = D_DIGITAL;
            CONFERE(risco(0) == 0, "Digital nunca cai: risco %d", risco(0));
            // Relogio: tira o numero da rodada (de 1 a 20), sem sorteio.
            {
                int r0 = rodada, menor;
                rodada = 7;
                CONFERE(sorteia_valor(D_RELOGIO, 0, sempre_dois, &menor) == 7, "Relogio na 7a rodada: 7");
                rodada = 1;
                CONFERE(sorteia_valor(D_RELOGIO, 0, sempre_dois, &menor) == 1, "Relogio na 1a rodada: 1");
                rodada = 33;
                CONFERE(sorteia_valor(D_RELOGIO, 0, sempre_dois, &menor) == RELOGIO_MAX, "Relogio para no 20");
                rodada = 3;
                limpa(); joga(0, D_D6, 5); F[0].n = 2; F[0].tipo[1] = D_RELOGIO;
                CONFERE(risco(0) == 100, "Relogio com 3 depois do 5: cai com certeza (%d)", risco(0));
                rodada = r0;
            }
            // Ficha Coringa: fora da sequencia ate o fim; ai vira o ultimo valido do oponente.
            limpa(); joga(1, D_D6, 3); joga(1, D_D8, 7);
            joga(0, D_D6, 4); joga_com(0, D_FICHA_CORINGA, 1, sempre_dois); joga(0, D_D8, 8);
            CONFERE(F[0].est[1] == V_ESPERA && F[0].est[2] == V_VALIDO && poder_armado(0, 1) == 1 && F[0].pontos == 12,
                    "Coringa esperando: fora da sequencia (%d, %d)", F[0].est[1], F[0].pontos);
            calcula_desfecho(&d, false);
            CONFERE(d.total[0] == 19 && F[0].curinga[1] && F[0].est[1] == V_ESPERA, "previa: 4 + 7 + 8, e a ficha segue esperando (%d)", d.total[0]);
            d = fim();
            CONFERE(F[0].valor[1] == 7 && !F[0].curinga[1] && d.est[0][1] == V_VALIDO && d.total[0] == 19,
                    "Coringa vira o 7: 19, deu %d", d.total[0]);
            CONFERE(n_ev >= 1 && ev[0].tipo == EV_CORINGA && ev[0].alvo_k == 1, "o evento da Coringa aponta o 7");
            limpa(); joga(1, D_D8, 7); joga(0, D_D6, 4); joga_com(0, D_FICHA_CORINGA, 2, sempre_dois); joga(0, D_D6, 5); d = fim();
            CONFERE(F[0].valor[1] == 7 && d.est[0][1] == V_ANULADO && d.est[0][2] == V_ANULADO && d.total[0] == 4,
                    "Coringa vira 7 antes do 5: os dois caem, fica 4 (%d)", d.total[0]);
            limpa(); joga(1, D_D6, 6); joga(1, D_D6, 2); joga(0, D_D6, 1); joga_com(0, D_FICHA_CORINGA, 2, sempre_dois); joga(0, D_D6, 3);
            calcula_desfecho(&d, false);
            CONFERE(d.est[0][1] == V_ANULADO && d.total[0] == 4 && F[0].curinga[1], "previa: sem valido do oponente, a ficha cai (%d)", d.total[0]);
            d = fim();
            CONFERE(d.est[0][1] == V_ANULADO && d.est[0][0] == V_VALIDO && d.est[0][2] == V_VALIDO && d.total[0] == 4
                    && F[0].curinga_nada[1] && n_ev >= 1 && ev[0].tipo == EV_CORINGA && ev[0].alvo_k == 0xFF,
                    "sem valido do oponente: so a ficha e anulada, os outros ficam (%d)", d.total[0]);
            limpa(); joga(1, D_UNIVERSO, 40); joga_com(0, D_FICHA_CORINGA, 1, sempre_dois); d = fim();
            CONFERE(d.est[0][0] == V_ANULADO && d.total[0] == 0, "so o Universo do outro lado: nada a copiar, anulada");
            limpa(); joga(1, D_D6, 5); joga_com(1, D_FICHA_CORINGA, 1, sempre_dois);
            joga(0, D_D6, 3); joga_com(0, D_FICHA_CORINGA, 2, sempre_dois); d = fim();
            CONFERE(F[0].valor[1] == 5 && F[1].valor[1] == 3, "duas Coringas: cada uma vira o ultimo do outro (%d, %d)", F[0].valor[1], F[1].valor[1]);
            limpa(); joga(1, D_D6, 4); joga(1, D_UNIVERSO, 77); joga_com(0, D_FICHA_CORINGA, 1, sempre_dois); d = fim();
            CONFERE(F[0].valor[0] == 4, "Coringa nao copia o Universo: 4, deu %d", F[0].valor[0]);
            limpa(); joga(1, D_D6, 5); joga(0, D_D6, 2); joga(0, D_CALIBRE, 3); joga_com(0, D_FICHA_CORINGA, 1, sempre_dois); d = fim();
            CONFERE(F[0].valor[2] == 6, "Coringa com o Calibre antes: 5 +1, deu %d", F[0].valor[2]);
            limpa(); joga(1, D_D6, 5); joga_com(0, D_FICHA_CORINGA, 2, sempre_dois); F[0].n = 2; F[0].tipo[1] = D_D6;
            CONFERE(risco(0) == 0 && F[0].pontos == 0, "depois da Coringa, o seguinte nao tem com quem comparar");
            // Carrossel: fora da sequencia ate o fim; ai vale quantos dados valem na
            // mesa, dos dois lados, ele incluido (1 a 8), e entra na sequencia.
            limpa(); joga(1, D_D6, 3); joga(1, D_D8, 7);
            joga(0, D_D6, 4); joga_com(0, D_CARROSSEL, 1, sempre_dois); joga(0, D_D8, 8);
            CONFERE(F[0].est[1] == V_ESPERA && F[0].est[2] == V_VALIDO && F[0].gira[1] && poder_armado(0, 1) == 1 && F[0].pontos == 12,
                    "Carrossel girando: fora da sequencia (%d, %d)", F[0].est[1], F[0].pontos);
            CONFERE(carrossel_conta() == 5, "girando, mostra 5: os 4 validos e ele (%d)", carrossel_conta());
            calcula_desfecho(&d, false);
            CONFERE(d.total[0] == 17 && F[0].gira[1] && F[0].est[1] == V_ESPERA, "previa: 4 + 5 + 8, e ele segue girando (%d)", d.total[0]);
            d = fim();
            CONFERE(F[0].valor[1] == 5 && !F[0].gira[1] && d.est[0][1] == V_VALIDO && d.total[0] == 17,
                    "Carrossel para no 5: 17, deu %d", d.total[0]);
            CONFERE(n_ev >= 1 && ev[0].tipo == EV_CARROSSEL && ev[0].de_k == 1 && ev[0].valor == 5, "o evento do Carrossel diz o 5");
            limpa(); joga(0, D_D6, 6); joga(0, D_D6, 2);     // um dado que cai deixa o numero menor
            CONFERE(F[0].est[0] == V_ANULADO && F[0].est[1] == V_ANULADO, "o 2 depois do 6: os dois caem");
            joga_com(0, D_CARROSSEL, 1, sempre_dois);
            CONFERE(carrossel_conta() == 1, "so ele vale na mesa: 1 (%d)", carrossel_conta());
            d = fim();
            CONFERE(F[0].valor[2] == 1 && d.est[0][2] == V_VALIDO && d.total[0] == 1, "sozinho, para no 1 e vale 1 (%d)", d.total[0]);
            limpa(); joga(0, D_D8, 8); joga_com(0, D_CARROSSEL, 1, sempre_dois); d = fim();
            CONFERE(F[0].valor[1] == 2 && d.est[0][0] == V_ANULADO && d.est[0][1] == V_ANULADO && d.total[0] == 0,
                    "para no 2 depois do 8: os dois caem (%d)", d.total[0]);
            limpa(); joga(1, D_D6, 1); joga(1, D_D6, 2); joga(1, D_D6, 3);
            joga(0, D_D6, 1); joga_com(0, D_CARROSSEL, 1, sempre_dois); joga(0, D_D6, 2); d = fim();
            CONFERE(F[0].valor[1] == 6 && d.est[0][1] == V_ANULADO && d.est[0][2] == V_ANULADO && d.est[0][0] == V_VALIDO && d.total[0] == 1,
                    "para no 6 antes do 2: o 2 cai e leva ele (%d)", d.total[0]);
            limpa(); joga(1, D_D6, 1); joga(1, D_D6, 2); joga(1, D_D6, 3); joga(1, D_D6, 4);
            joga(0, D_D6, 1); joga(0, D_D6, 2); joga(0, D_D6, 3); joga_com(0, D_CARROSSEL, 1, sempre_dois);
            CONFERE(carrossel_conta() == 8, "a mesa cheia valendo: 8 (%d)", carrossel_conta());
            d = fim();
            CONFERE(F[0].valor[3] == 8 && d.est[0][3] == V_VALIDO, "para no 8, o maximo (%d)", F[0].valor[3]);
            limpa(); joga(1, D_D6, 1); joga(1, D_D6, 2); joga(1, D_D6, 3); joga(1, D_D6, 4);
            joga(0, D_D6, 1); joga(0, D_D6, 2); joga(0, D_CALIBRE, 3); joga_com(0, D_CARROSSEL, 1, sempre_dois); d = fim();
            CONFERE(F[0].calibre[3] && F[0].valor[3] == 8, "Calibre no 8: fica 8 (%d)", F[0].valor[3]);
            limpa(); joga(1, D_D6, 5); joga(0, D_CALIBRE, 2); joga_com(0, D_CARROSSEL, 1, sempre_dois); d = fim();
            CONFERE(F[0].valor[1] == 4 && n_ev >= 1 && ev[0].tipo == EV_CARROSSEL, "Calibre antes: 3 validos +1, deu %d", F[0].valor[1]);
            limpa(); joga_com(1, D_OCULTO, 6, sempre_dois); joga_com(0, D_CARROSSEL, 1, sempre_dois);
            CONFERE(carrossel_conta() == 1, "o Oculto escondido ainda nao conta (%d)", carrossel_conta());
            d = fim();
            CONFERE(F[0].valor[0] == 2, "no fim, o Oculto aparece antes e conta: 2 (%d)", F[0].valor[0]);
            // Dois Carrosseis: param um de cada vez, os de quem abriu primeiro, cada um no numero da mesa naquela hora.
            limpa(); primeiro = 0;
            joga(0, D_D6, 5); joga_com(0, D_CARROSSEL, 1, sempre_dois); joga_com(1, D_CARROSSEL, 1, sempre_dois);
            CONFERE(carrossel_conta() == 3, "dois girando e um valido: 3 (%d)", carrossel_conta());
            d = fim();
            CONFERE(F[0].valor[1] == 3 && d.est[0][0] == V_ANULADO && d.est[0][1] == V_ANULADO && F[1].valor[0] == 1,
                    "o primeiro para no 3 e cai com o 5; o outro, sozinho, no 1 (%d, %d)", F[0].valor[1], F[1].valor[0]);
            limpa(); joga(1, D_D6, 5); joga_com(0, D_CARROSSEL, 2, sempre_dois); F[0].n = 2; F[0].tipo[1] = D_D6;
            CONFERE(risco(0) == 0 && F[0].pontos == 0, "depois do Carrossel, o seguinte nao tem com quem comparar");
            CONFERE(!carbono_age(0, 0), "o Papel Carbono nao mexe no Carrossel");
            // Terremoto: valendo com 7 ou 8, o ultimo valido do oponente rola de novo (pela semente do pouso).
            {
                uint32_t um = 0, seis = 0;               // sementes que dao 1 e 6 num d6
                for (uint32_t sd = 1; sd < 5000 && (!um || !seis); sd++) {
                    abalo_s = sd;
                    int x = rola_abalo(6);
                    if (x == 1 && !um) um = sd;
                    if (x == 6 && !seis) seis = sd;
                }
                limpa(); joga(1, D_D6, 2); joga(1, D_D6, 5); F[1].idx[0] = F[1].idx[1] = -1;
                joga(0, D_TERREMOTO, 8); F[0].abalo[0] = um;
                CONFERE(poder_armado(0, 0) == 1, "Terremoto com 8 armado");
                calcula_desfecho(&d, false);
                CONFERE(d.total[1] == 7 && F[1].valor[1] == 5, "previa sem o tremor: 7 (%d)", d.total[1]);
                d = fim();
                CONFERE(F[1].valor[1] == 1 && d.est[1][1] == V_ANULADO && d.est[1][0] == V_ANULADO && d.total[1] == 0,
                        "tremor: o 5 vira 1 e derruba o 2, fica 0 (%d)", d.total[1]);
                CONFERE(n_ev >= 1 && ev[0].tipo == EV_TREMOR && ev[0].antes == 5 && ev[0].valor == 1, "o evento do tremor: 5 vira 1");
                limpa(); joga(1, D_D6, 2); joga(1, D_D6, 5); F[1].idx[0] = F[1].idx[1] = -1;
                joga(0, D_TERREMOTO, 7); F[0].abalo[0] = seis; d = fim();
                CONFERE(F[1].valor[1] == 6 && d.total[1] == 8, "tremor para cima: 2 + 6 (%d)", d.total[1]);
                limpa(); joga(1, D_D6, 2); joga(1, D_D6, 5); F[1].idx[0] = F[1].idx[1] = -1;
                joga(0, D_TERREMOTO, 6); F[0].abalo[0] = um; d = fim();
                CONFERE(F[1].valor[1] == 5 && d.total[1] == 7 && poder_armado(0, 0) == 0, "Terremoto com 6 nao treme");
                limpa(); joga(1, D_D6, 2); joga(1, D_UNIVERSO, 40); F[1].idx[0] = F[1].idx[1] = -1;
                joga(0, D_TERREMOTO, 8); F[0].abalo[0] = um; d = fim();
                CONFERE(F[1].valor[1] == 40 && F[1].valor[0] == 1, "o Universo nao treme: treme o 2 (%d)", F[1].valor[0]);
                limpa(); joga(1, D_D6, 2); joga(1, D_D6, 5); joga(1, D_D6, 3); F[1].idx[0] = F[1].idx[1] = F[1].idx[2] = -1;
                joga(0, D_D4, 1); joga(0, D_TERREMOTO, 8); F[0].abalo[1] = seis;
                {
                    uint8_t mira[2];
                    miras_agora(mira);
                    CONFERE(mira[1] == 1, "a mira do tremor: o ultimo valido do oponente (%02x)", mira[1]);
                }
                d = fim();
                CONFERE(F[1].valor[0] == 6 && d.est[1][0] == V_ANULADO && d.est[1][1] == V_ANULADO && d.est[1][2] == V_VALIDO
                        && d.total[1] == 3, "tremor no 2 (o 5 e o 3 tinham caido): vira 6, o 5 derruba os dois e o 3 fica (%d)", d.total[1]);
            }
            // Adesivado: sempre 3 adesivos diferentes, em 3 lados de 1 a 6; fora do Desafiante, sem o Dourado.
            {
                int m0 = modo, ok = 1, lados[7] = { 0 }, tipos = 0;
                bool viu[AD_N] = { false };
                modo = M_UM;
                for (int i = 0; i < 200; i++) {
                    peca_t p = nova_peca(D_ADESIVADO);
                    int n = 0, ruim = 0;
                    for (int l = 1; l <= AD_LADOS; l++) {
                        int a = ad_no_lado(&p, l);
                        if (!a) continue;
                        n++;
                        if (l <= 6) lados[l]++;
                        if (!viu[a]) { viu[a] = true; tipos++; }
                        ruim |= l > 6 || a == AD_DOURADO || ad_conta(&p, a) != 1;
                    }
                    if (n != ADESIVADO_N || ruim) ok = 0;
                }
                CONFERE(ok, "Adesivado: 3 adesivos diferentes nos lados 1 a 6");
                for (int l = 1; l <= 6; l++) CONFERE(lados[l] > 50, "Adesivado: o lado %d quase nunca tem adesivo (%d)", l, lados[l]);
                CONFERE(tipos >= 15, "Adesivado: so %d adesivos diferentes em 200", tipos);
                // O segredo: com os seis lados cheios, vira o Mais Adesivado (d8, os oito adesivos fixos).
                peca_t m = nova_peca(D_MAIS_ADESIVADO);
                bool fixos = m.tipo == D_MAIS_ADESIVADO && TIPO[m.tipo].lados == 8 && ad_quantos(&m) == 8;
                for (int l = 1; l <= 8; l++) fixos &= ad_no_lado(&m, l) == MAIS_ADESIVADO[l - 1];
                CONFERE(fixos && ad_no_lado(&m, 1) == AD_AVESSO && ad_no_lado(&m, 8) == AD_ELETRONICO && !ad_cabe(&m),
                        "Mais Adesivado: Avesso no 1 ... Eletronico no 8, sem lado livre");
                CONFERE(sem_sorteio(D_MAIS_ADESIVADO) && !no_catalogo(D_MAIS_ADESIVADO) && !dado_liberado(D_MAIS_ADESIVADO)
                        && no_catalogo(D_ADESIVADO), "Mais Adesivado: segredo, fora do sorteio e da colecao");
                peca_t ad = { .tipo = D_ADESIVADO };
                for (int l = 1; l <= 5; l++) ad_cola(&ad, l, AD_CONFETE + l);
                CONFERE(!vira_mais_adesivado(&ad) && ad.tipo == D_ADESIVADO, "Adesivado com 5: ainda nao vira");
                ad_cola(&ad, 6, AD_LOBO);
                CONFERE(vira_mais_adesivado(&ad) && ad.tipo == D_MAIS_ADESIVADO && ad_quantos(&ad) == 8, "Adesivado cheio vira");
                peca_t d6 = { .tipo = D_D6 };
                for (int l = 1; l <= 6; l++) ad_cola(&d6, l, AD_LOBO);
                CONFERE(!vira_mais_adesivado(&d6) && d6.tipo == D_D6, "um D6 cheio continua D6");
                // Pela loja do Desafiante: o sexto adesivo colado vira o dado na bolsa (e salva).
                {
                    run_t r0 = run;
                    run.n_col = 1;
                    run.col[0] = (peca_t){ .tipo = D_ADESIVADO };
                    for (int l = 1; l <= 5; l++) ad_cola(&run.col[0], l, AD_CONFETE + l);
                    run.adesivo = AD_LOBO; run.ad_vendido = 0; run.moedas = 99;
                    cola_premio = false; cola_pac = -1; t_lj_cola = 0; lj_vira = false;
                    lj_colando = 2; lj_cola_dado = 0;
                    cola_escolhe_lado(5);
                    CONFERE(run.col[0].tipo == D_MAIS_ADESIVADO && lj_vira && ad_no_lado(&lj_vira_de, 6) == AD_LOBO
                            && lj_vira_de.tipo == D_ADESIVADO, "loja: o sexto adesivo vira o Mais Adesivado");
                    for (int f = 0; f < 400 && (t_lj_cola > 0 || t_lj_vira > 0); f++) cola_passo(1 / 60.0f);
                    CONFERE(!lj_vira && t_lj_vira == 0 && lj_colando == 0, "loja: a virada acaba e a loja volta");
                    run = r0;
                }
                modo = m0;
            }
            // O ciclo cosmico: na faixa de cima, valendo, o bonus (evoluir, so terminando valendo).
            limpa(); joga(0, D_ASTRO, 4); d = fim();
            CONFERE(d.total[0] == 4 && !F[0].faixa[0], "Estrela com 4: 4, sem bonus (%d)", d.total[0]);
            limpa(); joga(0, D_ASTRO, 5); d = fim();
            CONFERE(d.total[0] == 6 && F[0].faixa[0] && !strcmp(F[0].tag[0], "+1"), "Estrela com 5: 6 (+1) (%d)", d.total[0]);
            limpa(); joga(0, D_CONSTELACAO, 5); d = fim();
            CONFERE(d.total[0] == 5 && !F[0].faixa[0], "Constelacao com 5: 5 (%d)", d.total[0]);
            limpa(); joga(0, D_CONSTELACAO, 6); d = fim();
            CONFERE(d.total[0] == 9 && F[0].faixa[0], "Constelacao com 6: 9 (%d)", d.total[0]);
            limpa(); joga(0, D_GALAXIA, 8); d = fim();
            CONFERE(d.total[0] == 8 && !F[0].faixa[0], "Galaxia com 8: 8 (%d)", d.total[0]);
            limpa(); joga(0, D_GALAXIA, 9); d = fim();
            CONFERE(d.total[0] == 14 && F[0].faixa[0], "Galaxia com 9: 14 (%d)", d.total[0]);
            limpa(); joga(0, D_D12, 12); joga(0, D_ASTRO, 6); d = fim();
            CONFERE(d.est[0][1] == V_ANULADO && F[0].faixa[1] && d.total[0] == 0, "Estrela anulada com 6: sem bonus (%d)", d.total[0]);
            // O Buraco Negro valendo, de 14 a 20: anula os seus vizinhos (os firmes ficam).
            limpa(); joga(0, D_D6, 3); joga(0, D_BURACO, 15); joga(0, D_D20, 18);
            CONFERE(poder_armado(0, 1) == 2, "Buraco Negro com 15: armado contra os seus");
            d = fim();
            CONFERE(d.est[0][0] == V_ANULADO && d.est[0][2] == V_ANULADO && d.total[0] == 15 && F[0].faixa[1],
                    "Buraco Negro com 15: anula os dois vizinhos (%d)", d.total[0]);
            limpa(); joga(0, D_D6, 3); joga(0, D_BURACO, 13); joga(0, D_D20, 18); d = fim();
            CONFERE(d.total[0] == 34 && !F[0].faixa[1], "Buraco Negro com 13: nada (%d)", d.total[0]);
            limpa(); joga(0, D_TEIMOSO, 3); joga(0, D_BURACO, 16); d = fim();
            CONFERE(d.est[0][0] == V_VALIDO && d.total[0] == 19, "Buraco Negro: o Teimoso resiste (%d)", d.total[0]);
            limpa(); joga(0, D_D6, 2); joga(0, D_D20, 18); joga(0, D_BURACO, 15); d = fim();
            CONFERE(d.est[0][0] == V_VALIDO && d.est[0][2] == V_ANULADO && F[0].faixa[2] && d.total[0] == 2,
                    "Buraco Negro anulado: nao engole (%d)", d.total[0]);
            // O Universo: pontua o que tirou, sempre faz o Big Bang, nao cai nem e atacado.
            limpa(); joga(0, D_UNIVERSO, 77); d = fim();
            CONFERE(d.total[0] == 77 && F[0].faixa[0], "Universo: 77 e Big Bang (%d)", d.total[0]);
            CONFERE(nao_anulavel_t(D_UNIVERSO) && nao_roubavel_t(D_UNIVERSO), "Universo: nao cai nem e roubado");
            limpa(); joga(0, D_UNIVERSO, 40); joga(1, D_LASER, 6); d = fim();
            CONFERE(d.est[0][0] == V_VALIDO && d.total[0] == 40, "Universo: o Laser nao alcanca (%d)", d.total[0]);
            limpa(); joga(0, D_UNIVERSO, 40); joga(1, D_SABOTADOR, 6); joga(1, D_VAMPIRO, 3); d = fim();
            CONFERE(d.total[0] == 40, "Universo: nem o Sabotador nem o Vampiro mexem nele (%d)", d.total[0]);
            limpa(); joga(0, D_UNIVERSO, 40); joga(1, D_ESPELHO, 1); d = fim();
            CONFERE(F[1].valor[0] != 40, "Universo: o Espelho nao copia o que ele tirou");
            {
                peca_t pc[3] = { { .tipo = D_D20 }, { .tipo = D_UNIVERSO }, { .tipo = D_D12 } };
                int ordem[N_FILA], q = fila_simples(pc, 3, ordem);
                CONFERE(q == 1 && ordem[0] == 1, "fila simples: o Universo vai sozinho");
            }
            {
                int n0 = J[0].n_col;
                J[0].col[n0] = (peca_t){ .tipo = D_ASTRO };
                ad_cola(&J[0].col[n0], 2, AD_CHUMBO);
                J[0].n_col++;
                // Evolui quem termina a rodada valendo, tire o que tirar; anulado, fica.
                limpa(); joga_ad(0, n0, 2); d = fim();
                contadores_ficam(0, &d);
                CONFERE(J[0].col[n0].tipo == D_CONSTELACAO && J[0].col[n0].velcro && !ad_quantos(&J[0].col[n0]),
                        "Estrela valendo com 2: evolui (Constelacao, sem os adesivos, e volta para a mao)");
                limpa(); joga(0, D_D12, 12); joga_ad(0, n0, 8); d = fim();
                contadores_ficam(0, &d);
                CONFERE(d.est[0][1] == V_ANULADO && J[0].col[n0].tipo == D_CONSTELACAO, "Constelacao anulada com 8: fica");
                limpa(); joga_ad(0, n0, 3); d = fim();
                contadores_ficam(0, &d);
                CONFERE(J[0].col[n0].tipo == D_GALAXIA, "Constelacao valendo com 3: evolui (Galaxia)");
                // Anulada no fim, por um poder do oponente: tambem fica.
                J[0].col[n0] = (peca_t){ .tipo = D_GALAXIA };
                limpa(); joga_ad(0, n0, 4); joga(1, D_LASER, 6); d = fim();
                contadores_ficam(0, &d);
                CONFERE(d.est[0][0] == V_ANULADO && J[0].col[n0].tipo == D_GALAXIA, "Galaxia que o Laser derruba: fica");
                J[0].col[n0] = (peca_t){ .tipo = D_BURACO };
                limpa(); joga(0, D_D20, 20); joga_ad(0, n0, 14); d = fim();
                contadores_ficam(0, &d);
                CONFERE(J[0].col[n0].tipo == D_BURACO, "Buraco Negro anulado com 14: fica");
                limpa(); joga_ad(0, n0, 2); d = fim();
                contadores_ficam(0, &d);
                CONFERE(J[0].col[n0].tipo == D_UNIVERSO && J[0].col[n0].velcro, "Buraco Negro valendo com 2: evolui");
                limpa(); joga_ad(0, n0, 50); d = fim();
                contadores_ficam(0, &d);
                CONFERE(J[0].col[n0].tipo == D_ASTRO && !J[0].col[n0].velcro, "Big Bang: volta a ser Estrela, sem voltar para a mao");
                J[0].col[n0] = (peca_t){ .tipo = D_GALAXIA };
                zera_acumuladores(J[0].col + n0, 1);
                CONFERE(J[0].col[n0].tipo == D_ASTRO, "partida nova: o ciclo recomeca da Estrela");
                J[0].n_col--;
            }
            CONFERE(!no_catalogo(D_GALAXIA) && sem_sorteio(D_UNIVERSO) && no_catalogo(D_ASTRO) && !sem_sorteio(D_ASTRO),
                    "so a Estrela aparece; o resto do ciclo e surpresa");
            {
                peca_t est = { .tipo = D_ASTRO }, con = { .tipo = D_CONSTELACAO }, uni = { .tipo = D_UNIVERSO };
                CONFERE(ad_cabe(&est) && !ad_cabe(&con) && !ad_cabe(&uni), "adesivo no ciclo cosmico: so na Estrela");
            }
            // Panetone: as frutas da fatia (0 a 3, a cada lance) somam no que tirou.
            limpa(); F[0].fruta[0] = 2; joga(0, D_PANETONE, 5); d = fim();
            CONFERE(d.total[0] == 7 && !strcmp(F[0].tag[0], "+2"), "Panetone com 2 frutas: 7, deu %d", d.total[0]);
            limpa(); joga(0, D_PANETONE, 5); d = fim();
            CONFERE(d.total[0] == 5 && !F[0].tag[0][0], "Panetone sem frutas: 5, deu %d", d.total[0]);
            limpa(); F[0].tipo[0] = D_PANETONE; fatia(0, 0, sempre_dois);
            F[0].tipo[1] = D_D8; F[0].fruta[1] = 3; fatia(0, 1, sempre_dois);
            CONFERE(F[0].fruta[0] == 1 && F[0].fruta[1] == 0, "a fatia: r(4) - 1, so no Panetone");
            // Pisca-pisca: aceso, x2; apagado, um d4 comum; acende ou nao, meio a meio, ao vir para a mao.
            limpa(); joga(0, D_PISCA, 3); d = fim();
            CONFERE(d.total[0] == 6 && !strcmp(F[0].tag[0], "x2") && poder_armado(0, 0) == 1, "Pisca aceso: 6, deu %d", d.total[0]);
            limpa(); F[0].fixo[0] = 1; joga(0, D_PISCA, 3); joga(0, D_D6, 5); d = fim();
            CONFERE(d.total[0] == 3 + 5 && !F[0].tag[0][0] && poder_armado(0, 0) == 0, "Pisca apagado: pontua o que tirou, deu %d", d.total[0]);
            limpa(); F[0].fixo[0] = 1; joga(0, D_PISCA, 4); joga(0, D_D4, 2); d = fim();
            CONFERE(d.est[0][0] == V_ANULADO && d.est[0][1] == V_ANULADO, "Pisca apagado ainda derruba quem tira menos");
            {
                int n0 = J[0].n_col;
                J[0].col[n0] = (peca_t){ .tipo = D_PISCA, .fixo = 0 };
                J[0].n_col++;
                limpa(); joga(0, D_D6, 6); joga_ad(0, n0, 2); d = fim();
                contadores_ficam(0, &d);
                CONFERE(J[0].col[n0].fixo == 0, "Pisca lancado nao alterna (%d)", J[0].col[n0].fixo);
                J[0].n_col--;
                // Na compra: so ele na bolsa, aceso mais ou menos metade das vezes.
                jogador_t guarda = J[1];
                int acesos = 0, N = 400;
                for (int i = 0; i < N; i++) {
                    J[1].n_col = 1; J[1].col[0] = (peca_t){ .tipo = D_PISCA, .fixo = (uint8_t)(i & 1) };
                    J[1].onde[0] = NA_BOLSA; J[1].n_mao = 0;
                    compra(&J[1]);
                    acesos += J[1].n_mao == 1 && pisca_aceso(J[1].col[0].fixo);
                }
                CONFERE(acesos > N * 4 / 10 && acesos < N * 6 / 10, "Pisca: na compra, aceso meio a meio (%d de %d)", acesos, N);
                J[1] = guarda;
            }
            // Meia na Lareira: anulada, guarda +2; valendo, paga tudo e esvazia.
            limpa(); F[0].fixo[0] = 6; joga(0, D_MEIA, 3); d = fim();
            CONFERE(d.total[0] == 9 && !strcmp(F[0].tag[0], "+6") && n_ev == 1 && ev[0].tipo == EV_EXTRA && ev[0].valor == 6,
                    "Meia com 6 paga: 9, deu %d", d.total[0]);
            limpa(); F[0].fixo[1] = 6; joga(0, D_DOBRO, 2); joga(0, D_MEIA, 3); d = fim();
            CONFERE(d.total[0] == 2 + 3 * 2 + 6, "Meia paga fora do x2: 14, deu %d", d.total[0]);
            limpa(); joga(0, D_MEIA, 3); d = fim();
            CONFERE(d.total[0] == 3 && n_ev == 0, "Meia vazia: so o numero");
            {
                int n0 = J[0].n_col;
                J[0].col[n0] = (peca_t){ .tipo = D_MEIA, .fixo = 4 };
                J[0].n_col++;
                limpa(); joga(0, D_D6, 6); F[0].fixo[1] = 4; joga_ad(0, n0, 2); d = fim();
                CONFERE(d.total[0] == 0 && n_ev == 1 && ev[0].valor == 0 && poder_armado(0, 1) == 1, "Meia anulada avisa que guarda");
                contadores_ficam(0, &d);
                CONFERE(J[0].col[n0].fixo == 4 + MEIA_GUARDA && MEIA_GUARDA == 4, "Meia anulada guardou 8 (%d)", J[0].col[n0].fixo);
                limpa(); F[0].fixo[0] = 6; joga_ad(0, n0, 2); d = fim();
                contadores_ficam(0, &d);
                CONFERE(d.total[0] == 8 && J[0].col[n0].fixo == 0, "Meia valendo paga e esvazia");
                J[0].n_col--;
            }
            // Estrela de Belem: lancada por ultimo e valendo, +2 por dado valendo abaixo.
            limpa(); joga(0, D_D4, 2); joga(0, D_D6, 3); joga(0, D_ESTRELA, 5); d = fim();
            CONFERE(d.total[0] == 2 + 3 + 5 + 2 * ESTRELA_PTS && poder_armado(0, 2) == 1, "Estrela no topo: 14, deu %d", d.total[0]);
            limpa(); joga(0, D_D4, 2); joga(0, D_ESTRELA, 5); joga(0, D_D8, 6); d = fim();
            CONFERE(d.total[0] == 13 && poder_armado(0, 1) == 0, "Estrela que nao e a ultima: 13, deu %d", d.total[0]);
            limpa(); joga(0, D_D4, 3); joga(0, D_D4, 1); joga(0, D_ESTRELA, 5); d = fim();
            CONFERE(d.total[0] == 5, "Estrela sem nenhum valendo abaixo: 5, deu %d", d.total[0]);
            // Rena valendo: +1 no vizinho de antes e no de depois, se valem.
            limpa(); joga(0, D_D4, 2); joga(0, D_RENA, 3); joga(0, D_D6, 4); d = fim();
            CONFERE(d.total[0] == 2 + 3 + 4 + 2 && poder_armado(0, 1) == 1, "Rena com dois vizinhos: 11, deu %d", d.total[0]);
            limpa(); joga(0, D_RENA, 3); joga(0, D_D8, 8); joga(0, D_D4, 1); d = fim();
            CONFERE(d.total[0] == 3 && poder_armado(0, 0) == 0, "Rena sem vizinho valendo: 3, deu %d", d.total[0]);
            limpa(); joga(0, D_RENA, 2); joga(0, D_RENA, 3); d = fim();
            CONFERE(d.total[0] == 2 + 3 + 2, "duas Renas puxam uma a outra: 7, deu %d", d.total[0]);
            // Presente: desembrulha um raro ao acaso (ou o D20, o especial), que
            // fica no lugar dele na bolsa (no Desafiante, pela run; nas outras,
            // ate o fim da partida).
            {
                int modo0 = modo;
                modo = M_DOIS;
                bool viu20 = false;
                for (int q = 1; q <= 40; q++) {
                    lance_fixo = q;
                    limpa(); F[0].tipo[0] = D_PRESENTE; F[0].idx[0] = -1;
                    int t = desembrulha(0, 0, lance_q);
                    viu20 |= t == D_D20;
                    CONFERE((TIPO[t].raridade == RAR_RARO || t == D_D20) && !sem_sorteio(t) && !so_desafio(t) && t != D_PRESENTE
                            && F[0].tipo[0] == t && F[0].presente[0], "Presente vira um raro (%s)", TIPO[t].nome);
                }
                CONFERE(viu20, "Presente tambem vira o D20");
                // Os dados de adesivo (Piao, Camelo, Leque, Porta-Retrato, Papagaio,
                // Colcha): fora do Desafiante, so no modo 2 jogadores e so para quem
                // joga; a maquina e o online nao os ganham. Os so do Desafiante
                // (Trono, Berserker, Autofagia, Garimpeiro) seguem so la.
                {
                    int cpu0 = cpu, r0 = rodada;
                    static const int ADES[] = { D_PIAO, D_CAMELO, D_LEQUE, D_RETRATO, D_PAPAGAIO, D_COLCHA };
                    for (int i = 0; i < 6; i++) {
                        int t = ADES[i], dois = 0, maq = 0, onl = 0, rap = 0;
                        for (rodada = 1; rodada <= 15; rodada++) {
                            modo = M_DOIS; cpu = 0;  dois += peso_dado(t, 0) > 0 && peso_dado(t, 1) > 0;
                            cpu = 2;                 maq += peso_dado(t, 1) > 0;
                            modo = M_ONLINE; cpu = 0; onl += peso_dado(t, 0) > 0;
                            modo = M_UM; cpu = 2;    rap += peso_dado(t, 0) > 0;
                        }
                        CONFERE(dois > 0 && !maq && !onl && !rap && dado_de_adesivo(t) && !so_desafio(t),
                                "%s: no premio do modo 2 jogadores (%d), nao para a maquina (%d), no online (%d) nem na rapida (%d)",
                                TIPO[t].nome, dois, maq, onl, rap);
                    }
                    static const int SO[] = { D_TRONO, D_BERSERKER, D_AUTOFAGIA, D_GARIMPEIRO };
                    for (int i = 0; i < 4; i++) {
                        int n = 0;
                        modo = M_DOIS; cpu = 0;
                        for (rodada = 1; rodada <= 15; rodada++) n += peso_dado(SO[i], 0) > 0;
                        CONFERE(!n && dado_fora_do_modo(SO[i], 0), "%s segue so no Desafiante", TIPO[SO[i]].nome);
                    }
                    // O Presente de quem joga, no modo 2 jogadores, tambem vira um deles
                    // (o Camelo e o Leque sao raros); o da maquina, nao.
                    bool viu_ad = false, maq_ad = false;
                    modo = M_DOIS;
                    for (int q = 1; q <= 40; q++) {
                        lance_fixo = q;
                        cpu = 0; limpa(); F[0].tipo[0] = D_PRESENTE; F[0].idx[0] = -1;
                        viu_ad |= dado_de_adesivo(desembrulha(0, 0, lance_q));
                        cpu = 1; limpa(); F[0].tipo[0] = D_PRESENTE; F[0].idx[0] = -1;
                        maq_ad |= dado_de_adesivo(desembrulha(0, 0, lance_q));
                    }
                    CONFERE(viu_ad && !maq_ad, "Presente no modo 2 jogadores: dado de adesivo para quem joga (%d), nao para a maquina (%d)", viu_ad, maq_ad);
                    // O Camelo fora do Desafiante ja vem armado: todo lado com adesivo do premio.
                    modo = M_DOIS; cpu = 0;
                    peca_t c = nova_peca(D_CAMELO);
                    int cheios = 0;
                    for (int l = 1; l <= 12; l++) cheios += ad_no_lado(&c, l) != AD_NADA && ad_no_premio(ad_no_lado(&c, l));
                    CONFERE(cheios == 12, "Camelo no modo 2 jogadores vem com os 12 lados cheios (%d)", cheios);
                    modo = M_DESAFIO;
                    c = nova_peca(D_CAMELO);
                    CONFERE(ad_quantos(&c) == 0, "Camelo do Desafiante vem vazio (arma no comeco da partida)");
                    modo = M_DOIS;
                    cpu = cpu0; rodada = r0;
                }
                for (int m = 0; m < 2; m++) {            // nos dois modos, e para os dois lados
                    modo = m ? M_DESAFIO : M_DOIS;
                    for (int j = 0; j < 2; j++) {
                        int n0 = J[j].n_col;
                        J[j].col[n0] = nova_peca(D_PRESENTE);
                        J[j].col[n0 + 1] = nova_peca(D_PRESENTE);
                        J[j].n_col += 2;
                        lance_fixo = 1;
                        limpa(); F[j].tipo[0] = D_PRESENTE; F[j].idx[0] = (int8_t)n0;
                        int t = desembrulha(j, 0, lance_q);
                        lance_fixo = 2;
                        limpa(); F[j].tipo[0] = D_PRESENTE; F[j].idx[0] = (int8_t)(n0 + 1);
                        int t2 = desembrulha(j, 0, lance_q);
                        CONFERE(J[j].col[n0].tipo == t && J[j].col[n0 + 1].tipo == t2 && t != D_PRESENTE && t2 != D_PRESENTE
                                && F[j].presente[0] == 2, "modo %d, jogador %d: os dois Presentes ficam", modo, j);
                        J[j].n_col -= 2;
                    }
                }
                // No Desafiante, o Presente do oponente tambem so vira dado que
                // voce ja abriu (como o resto da bolsa dele); sem nenhum, um D6.
                modo = M_DESAFIO;
                for (int q = 1; q <= 40; q++) {
                    lance_fixo = q;
                    limpa(); F[1].tipo[0] = D_PRESENTE; F[1].idx[0] = -1;
                    int t = desembrulha(1, 0, lance_q);
                    CONFERE(t == D_D6 || dado_liberado(t), "Presente do oponente no Desafiante virou %s, que voce nao abriu", TIPO[t].nome);
                }
                modo = modo0;
            }
            // Os trunfos de dezembro: o Ranzinza corta o seu maior da 5a rodada,
            // o Duende soma +1 por dado igual, o Papai Noel embrulha um dado seu.
            {
                int modo0 = modo, rod0 = rodada;
                amul_t a0 = amul[0], a1 = amul[1];
                uint8_t reg0 = reg_op;
                modo = M_DESAFIO; amul[0] = amul[1] = 0;
                reg_op = REG_RANZINZA; rodada = 5;
                limpa(); joga(0, D_D6, 2); joga(0, D_D8, 6); d = fim();
                CONFERE(d.total[0] == 2 + 3 && n_ev == 1 && ev[0].tipo == EV_CORTA, "Ranzinza: o 6 vale 3, deu %d", d.total[0]);
                rodada = 4;
                limpa(); joga(0, D_D6, 2); joga(0, D_D8, 6); d = fim();
                CONFERE(d.total[0] == 8, "Ranzinza antes da 5a rodada: nada, deu %d", d.total[0]);
                reg_op = REG_DUENDE;
                limpa(); joga(1, D_D6, 2); joga(1, D_D6, 3); joga(1, D_D8, 5); d = fim();
                CONFERE(d.total[1] == 2 + 3 + 5 + 2, "Duende: dois D6, +1 cada; deu %d", d.total[1]);
                limpa(); joga(0, D_D6, 2); joga(0, D_D6, 3); d = fim();
                CONFERE(d.total[0] == 5, "a linha de montagem e so dele");
                reg_op = REG_PRESENTE; rodada = 2;
                for (int j = 0; j < 2; j++) colecao_inicial(&J[j]);
                J[0].n_mao = 2; J[0].mao[0] = 0; J[0].mao[1] = 1;
                J[0].col[0] = nova_peca(D_D8); J[0].col[1] = nova_peca(D_D8);
                embrulha_um();
                CONFERE(embrulho >= 0 && embrulho <= 1 && J[0].col[embrulho].tipo == D_PRESENTE && embrulho_tipo == D_D8,
                        "Papai Noel: um dado da mao embrulhado");
                int e0 = embrulho;
                limpa(); F[0].tipo[0] = D_PRESENTE; F[0].idx[0] = (int8_t)e0;
                int t = desembrulha(0, 0, sempre_um);
                CONFERE(t == D_D8 && J[0].col[e0].tipo == D_D8 && embrulho < 0 && F[0].presente[0] == 3,
                        "o embrulho volta a ser o dado ao ser lancado");
                // Embrulhado, os lados que pegam adesivo (Barro, Infectado,
                // Xerox, Massinha) sao os do dado de dentro: o d4, ate o 4; o
                // Digital, so o lado unico.
                for (int c = 0; c < 2; c++) {
                    int td = c ? D_DIGITAL : D_D4;
                    J[0].col[0] = nova_peca(td); J[0].col[1] = nova_peca(td);
                    embrulha_um();
                    uint8_t ls[AD_LADOS];
                    limpa();
                    int nl = embrulho >= 0 ? pega_lados(0, embrulho, ls) : -1, maior = 0;
                    for (int i = 0; i < nl; i++) if (ls[i] > maior) maior = ls[i];
                    CONFERE(embrulho >= 0 && nl == ad_n_lados(td) && maior == ad_lado_max(td),
                            "embrulhado, o %s pega adesivo so nos lados dele (%d lados, ate o %d)", TIPO[td].nome, nl, maior);
                    desfaz_embrulho();
                }
                J[0].col[0] = nova_peca(D_D8); J[0].col[1] = nova_peca(D_D8);
                embrulha_um();
                e0 = embrulho;
                desfaz_embrulho();
                CONFERE(e0 >= 0 && J[0].col[e0].tipo == D_D8 && embrulho < 0, "nao lancado, desembrulha no fim");
                reg_op = REG_NADA;
                embrulha_um();
                CONFERE(embrulho < 0, "sem o Papai Noel, nada embrulhado");
                for (int j = 0; j < 2; j++) colecao_inicial(&J[j]);
                modo = modo0; rodada = rod0; amul[0] = a0; amul[1] = a1; reg_op = reg0;
            }
            // A epoca: os de Natal so em novembro e dezembro, e entao abertos
            // no Desafiante, no premio e na colecao; o feltro Natalino idem.
            {
                int antes = natal_forcado;
                natal_forcado = 0; le_epoca();
                int fora = n_catalogo();
                CONFERE(!natal && sem_sorteio(D_TRENO) && peso_dado(D_JINGLE, 0) == 0 && !dado_liberado(D_BONECO)
                        && !no_catalogo(D_TRENO) && !estilo_aberto(0, ABRE_FELTRO[FT_NATAL]), "fora do Natal: nada de Natal");
                natal_forcado = 1; le_epoca();
                rodada = 12;                                         // o premio dos raros
                CONFERE(natal && !sem_sorteio(D_TRENO) && peso_dado(D_TRENO, 0) > 0 && dado_liberado(D_BONECO)
                        && n_catalogo() == fora + 9 && estilo_aberto(-1, ABRE_FELTRO[FT_NATAL]), "no Natal: tudo aberto");
                rodada = 8;                                          // o Jingle Bell e incomum: no premio do meio
                CONFERE(peso_dado(D_JINGLE, 0) > 0 && TIPO[D_JINGLE].raridade == RAR_INCOMUM, "no Natal: o Jingle Bell (incomum) no premio");
                rodada = 12;
                CONFERE(nivel_do_dado(D_TRENO) == 0 && no_pacote(D_TRENO) && no_pacote(D_BONECO) && no_pacote(D_JINGLE),
                        "os de Natal: sem nivel, nos pacotes");
                rodada = 1;
                CONFERE(!dezembro && !reveillon, "novembro: nem dezembro, nem Reveillon");
                // As datas: de 20 de outubro a 6 de janeiro; o Reveillon de 26/12 a 6/1.
                static const struct { int8_t mes, dia; bool n, d, r; } DT[] = {
                    { 9, 19, 0, 0, 0 }, { 9, 20, 1, 0, 0 }, { 10, 15, 1, 0, 0 }, { 11, 1, 1, 1, 0 }, { 11, 25, 1, 1, 0 },
                    { 11, 26, 1, 1, 1 }, { 11, 31, 1, 1, 1 }, { 0, 1, 1, 0, 1 }, { 0, 6, 1, 0, 1 }, { 0, 7, 0, 0, 0 },
                    { 5, 15, 0, 0, 0 } };
                for (unsigned i = 0; i < sizeof DT / sizeof DT[0]; i++) {
                    poe_epoca(DT[i].mes, DT[i].dia);
                    CONFERE(natal == DT[i].n && dezembro == DT[i].d && reveillon == DT[i].r,
                            "dia %d/%d: natal %d dezembro %d reveillon %d", DT[i].dia, DT[i].mes + 1, natal, dezembro, reveillon);
                }
                natal_forcado = 1; le_epoca();
                natal_forcado = 2; le_epoca();
                CONFERE(natal && dezembro && !reveillon, "dezembro, antes do dia 26");
                natal_forcado = 3; le_epoca();
                CONFERE(natal && dezembro && reveillon, "do dia 26 em diante: o Reveillon");
                // Online, a epoca lida ao entrar na sala fica presa ate sair: a
                // revanche usa a mesma, mesmo que o relogio ja tenha virado.
                {
                    int m0 = modo;
                    natal_forcado = -1; modo = M_ONLINE; epoca_presa = false;
                    le_epoca();
                    CONFERE(epoca_presa, "online: a epoca devia ficar presa ao entrar na sala");
                    epoca_mes = 0; epoca_dia = 7;                  // como se a sala tivesse comecado em 7 de janeiro
                    le_epoca();                                    // a revanche
                    CONFERE(!natal && !dezembro && !reveillon, "online: a revanche usa a epoca da sala, nao o relogio");
                    epoca_mes = 11; epoca_dia = 31;
                    le_epoca();
                    CONFERE(natal && dezembro && reveillon, "online: a epoca presa vale ate sair da sala");
                    modo = m0; epoca_presa = false;
                }
                // Os estilos de Natal: abertos na epoca; o Reveillon, so do dia 26.
                CONFERE(ABRE_FELTRO[FT_NOITE_FELIZ] == ANDAR_NATAL && ABRE_FELTRO[FT_XADREZ] == ANDAR_NATAL
                        && ABRE_FELTRO[FT_REVEILLON] == ANDAR_REVEILLON && ABRE_MATERIAL[MAT_BOLA] == ANDAR_NATAL
                        && ABRE_MATERIAL[MAT_VELUDO] == ANDAR_NATAL && ABRE_MESA[MS_LAREIRA] == ANDAR_NATAL
                        && ABRE_MESA[MS_PINHO] == ANDAR_NATAL, "os estilos de Natal");
                CONFERE(estilo_aberto(-1, ANDAR_REVEILLON) && estilo_aberto(-1, ANDAR_NATAL), "dia 26: tudo aberto");
                natal_forcado = 2; le_epoca();
                CONFERE(!estilo_aberto(-1, ANDAR_REVEILLON) && estilo_aberto(-1, ANDAR_NATAL), "antes do dia 26: sem Reveillon");
                // Em dezembro, um oponente de Natal em cada salao e o Papai Noel
                // no lugar do Barao; fora dele, ninguem de Natal.
                {
                    run_t r0 = run;
                    static const int DE_NATAL[3] = { PERSO_RENA, PERSO_DUENDE, PERSO_RANZINZA };
                    for (int ep = 0; ep <= 2; ep += 2) {
                        natal_forcado = ep;
                        for (int a = 0; a < DES_ANDARES; a++)
                            for (int sd = 1; sd <= 6; sd++) {
                                run.semente = (uint32_t)(sd * 2654435761u);
                                run.andar = (uint8_t)a;
                                gera_andar();
                                int nat = 0;
                                for (int q = 0; q < DES_MESAS - 1; q++) nat += run.no[q].perso == DE_NATAL[a];
                                int chefe = run.no[DES_MESAS - 1].perso;
                                if (ep) CONFERE(nat == 1 && chefe == (a == 2 ? PERSO_NOEL : PERSO_CHEFE0 + a),
                                                "dezembro, salao %d: %d de Natal, chefe %d", a, nat, chefe);
                                else {
                                    bool algum = false;
                                    for (int q = 0; q < DES_MESAS; q++) algum |= perso_natal(run.no[q].perso);
                                    CONFERE(!algum && chefe == PERSO_CHEFE0 + a, "fora de dezembro, salao %d: ninguem de Natal", a);
                                }
                            }
                    }
                    run = r0;
                }
                CONFERE(chefe_idx(PERSO_NOEL) == 2 && chefe_idx(PERSO_CHEFE0 + 1) == 1 && chefe_idx(0) < 0
                        && perso_chefe(PERSO_NOEL) && !perso_chefe(PERSO_RANZINZA) && perso_natal(PERSO_RENA)
                        && !perso_natal(PERSO_CORINGA), "quem e chefe e quem e de Natal");
                natal_forcado = antes; le_epoca();
            }
            // Liberacao: no maximo LIB_DADOS por nivel, e todos os novos abrem em algum nivel.
            static const int NOVOS[] = { D_PREVISIVEL, D_OCULTO, D_SACRIFICIO, D_VAZIO, D_MEDIA, D_VAMPIRO,
                                         D_COLECIONADOR, D_PACTO, D_ASSOMBRACAO, D_FICHA_VELHA, D_SANGUESSUGA,
                                         D_FURIA, D_ONDA, D_PATINHOS, D_REVOLVER, D_ASTRO,
                                         D_FICHA_CORINGA, D_TERREMOTO, D_DIGITAL, D_RELOGIO, D_ADESIVADO, D_AGNUS };
            for (unsigned i = 0; i < sizeof NOVOS / sizeof NOVOS[0]; i++)
                CONFERE(nivel_do_dado(NOVOS[i]) >= 1 && nivel_do_dado(NOVOS[i]) <= N_NIVEIS && TEXTO_CAT[NOVOS[i]] && TEXTO_MEDIO[NOVOS[i]],
                        "%s: nivel %d", TIPO[NOVOS[i]].nome, nivel_do_dado(NOVOS[i]));
            limpa();
        }
        // O Dado Misterioso e oculto: um d20 sem poder, fora do premio, da loja
        // e da liberacao. Na colecao ele aparece fechado, como conquista secreta.
        CONFERE(TIPO[D_MISTERIOSO].lados == 20 && TIPO[D_MISTERIOSO].efeito == EF_NADA, "Misterioso: um d20 comum");
        CONFERE(peso_dado(D_MISTERIOSO, 0) == 0 && !dado_liberado(D_MISTERIOSO), "Misterioso nao sai em sorteio");
        {
            int vis = 0, achou = 0;
            for (int t = 0; t < D_N; t++) vis += !fora_de_epoca(t) && !cosmo_oculto(t) && !adesivado_secreto(t) && !aposentado(t);
            CONFERE(vis == n_catalogo(), "a colecao devia ter %d dados (tem %d)", vis, n_catalogo());
            for (int i = 0; i < n_catalogo(); i++) achou += cat_tipo(i) == D_MISTERIOSO;
            CONFERE(achou == 1, "Misterioso devia estar na colecao uma vez (%d)", achou);
            CONFERE(cq_do_dado(D_MISTERIOSO) == CQ_MISTERIOSO && CONQ[CQ_MISTERIOSO].secreta, "Misterioso: conquista secreta");
            for (int i = 0; i < n_basicos(); i++) CONFERE(basico(i) != D_MISTERIOSO, "Misterioso na partida rapida");
        }
        // Gemeo: tira o mesmo do anterior que vale; sozinho, fica com o seu.
        limpa();
        joga(0, D_D6, 4); joga(0, D_GEMEO, 2);
        d = fim();
        CONFERE(F[0].valor[1] == 4 && d.total[0] == 8, "Gemeo: esperava 8, deu %d", d.total[0]);
        limpa();
        joga(0, D_GEMEO, 5);
        d = fim();
        CONFERE(d.total[0] == 5, "Gemeo sozinho: esperava 5, deu %d", d.total[0]);
        // So ate 6 (e um d6): depois de um 9, fica com o que rolou (e pode cair).
        limpa();
        joga(0, D_D8, 6); joga(0, D_GEMEO, 2);
        CONFERE(F[0].valor[1] == 6 && F[0].est[1] == V_VALIDO, "Gemeo devia copiar o 6");
        limpa();
        joga(0, D_D12, 9); joga(0, D_GEMEO, 3);
        CONFERE(F[0].valor[1] == 3 && F[0].est[1] == V_ANULADO && F[0].est[0] == V_ANULADO,
                "Gemeo depois de 9: devia ficar com o 3 e cair (valor %d)", F[0].valor[1]);
        // Checkpoint valendo: +3 em cada dado seu valendo lancado depois dele.
        // Caido, nao age.
        limpa();
        joga(0, D_D4, 2); joga(0, D_CHECKPOINT, 3); joga(0, D_D6, 4); joga(0, D_D8, 6);
        d = fim();
        CONFERE(d.total[0] == 2 + 3 + 4 + 6 + 6, "Checkpoint: esperava 21, deu %d", d.total[0]);
        CONFERE(poder_armado(0, 1) == 1, "Checkpoint com dados depois devia brilhar");
        limpa();
        joga(0, D_D6, 5); joga(0, D_CHECKPOINT, 6); joga(0, D_D4, 2); joga(0, D_D8, 7);
        d = fim();
        CONFERE(F[0].est[1] == V_ANULADO && d.total[0] == 5 + 7,
                "Checkpoint caido nao age: esperava 12, deu %d", d.total[0]);
        CONFERE(poder_armado(0, 1) == 0, "Checkpoint caido nao devia brilhar");
        limpa();
        joga(0, D_CHECKPOINT, 6);
        d = fim();
        CONFERE(d.total[0] == 6, "Checkpoint sozinho: esperava 6, deu %d", d.total[0]);
        // Sorte/Reves: um d12 soma, um d4 tira; o dado vale a diferenca, ate
        // negativa, e o seguinte so precisa passar dela.
        {
            int menor;
            lances_sr[0] = 12; lances_sr[1] = 3; li_sr = 0;
            int x = sorteia_valor(D_SORTE_REVES, 0, rola_sr, &menor);
            CONFERE(x == 9 && menor == 3, "Sorte/Reves 12 e 3: esperava 9 (reves 3), deu %d (%d)", x, menor);
        }
        CONFERE(SR_REVES == 4, "o Reves e um d4");
        limpa();
        joga(0, D_D4, 3);
        F[0].descarte[1] = 3; joga(0, D_SORTE_REVES, 9);
        CONFERE(F[0].est[1] == V_VALIDO && !strcmp(F[0].tag[1], "12-3"), "Sorte/Reves: etiqueta %s", F[0].tag[1]);
        limpa();
        F[0].descarte[0] = 4; joga(0, D_SORTE_REVES, -3);
        joga(0, D_D4, 1);
        d = fim();
        CONFERE(F[0].est[0] == V_VALIDO && F[0].est[1] == V_VALIDO && d.bruto[0] == -2 && d.total[0] == 0,
                "Sorte/Reves negativo: esperava bruto -2 e total 0, deu %d e %d", d.bruto[0], d.total[0]);
        limpa();
        joga(0, D_D6, 5);
        F[0].tipo[1] = D_SORTE_REVES; F[0].n = 2;
        CONFERE(risco(0) == 54, "Sorte/Reves depois de um 5: esperava 54%% de cair (26 de 48), deu %d", risco(0));
        // Prisma: +1 por tipo diferente valendo.
        limpa();
        joga(0, D_D6, 2); joga(0, D_D4, 3); joga(0, D_PRISMA, 5);
        d = fim();
        CONFERE(d.total[0] == 2 + 3 + 5 + 3, "Prisma: esperava 13, deu %d", d.total[0]);
        // Pelo numero de lados: o D6 e o Hexa sao os dois d6, um tipo so.
        limpa();
        joga(0, D_D6, 2); joga(0, D_HEXA, 3); joga(0, D_PRISMA, 5);
        d = fim();
        CONFERE(d.total[0] == 2 + 3 + 5 + 2 + 2, "Prisma com dois d6: +2 (e o Hexa +2), deu %d", d.total[0]);
        // Fenix: anulado pela queda, renasce no fim.
        limpa();
        joga(0, D_D6, 5); joga(0, D_FENIX, 2);
        d = fim();
        CONFERE(d.est[0][1] == V_VALIDO && d.est[0][0] == V_ANULADO && d.total[0] == 2,
                "Fenix: esperava so ela (2), deu %d", d.total[0]);
        // Trono: +8 (TRONO_BONUS) se for o 4o da fila e os quatro terminarem valendo.
        limpa();
        joga(0, D_D4, 1); joga(0, D_D6, 3); joga(0, D_D8, 5); joga(0, D_TRONO, 10);
        d = fim();
        CONFERE(d.total[0] == 1 + 3 + 5 + 10 + TRONO_BONUS, "Trono em 4o: esperava 27, deu %d", d.total[0]);
        CONFERE(TRONO_BONUS == 8, "Trono: o bonus devia ser +8");
        CONFERE(poder_armado(0, 3) == 1, "Trono em 4o com todos valendo devia brilhar");
        limpa();
        joga(0, D_D6, 3); joga(0, D_TRONO, 10);                    // so dois dados
        d = fim();
        CONFERE(d.total[0] == 13 && poder_armado(0, 1) == 0, "Trono em 2o: esperava 13, deu %d", d.total[0]);
        limpa();
        joga(0, D_D6, 5); joga(0, D_D4, 2); joga(0, D_D8, 6); joga(0, D_TRONO, 8);   // o 5 e o 2 caem
        d = fim();
        CONFERE(d.total[0] == 14 && poder_armado(0, 3) == 0, "Trono com dado caido: esperava 14, deu %d", d.total[0]);
        limpa();
        joga(0, D_TRONO, 8); joga(0, D_D12, 9);
        d = fim();
        CONFERE(d.total[0] == 8 + 9, "Trono no meio: esperava 17, deu %d", d.total[0]);
        // Nenhum deles entra no sorteio das partidas basicas.
        for (int t = 0; t < D_N; t++) if (so_desafio(t)) CONFERE(peso_dado(t, 0) == 0, "dado %d na partida basica", t);
        // Fora do Desafiante, o premio sobe de raridade com as rodadas: 1 a 5,
        // comuns e incomuns; 6 a 10, incomuns e raros; 11 em diante, raros e
        // lendarios. A loja do comeco: so comuns e incomuns.
        int rod_antes = rodada;
        rodada = 3;
        CONFERE(peso_dado(D_VIDRO, 0) > 0 && peso_dado(D_JACKPOT, 0) > 0 && peso_dado(D_CARIDOSO, 0) == 0 && peso_dado(D_D20, 0) == 0,
                "rodada 3: so comuns e incomuns");
        rodada = 8;
        CONFERE(peso_dado(D_VIDRO, 0) == 0 && peso_dado(D_JACKPOT, 0) > 0 && peso_dado(D_CARIDOSO, 0) > 0 && peso_dado(D_D20, 0) == 0,
                "rodada 8: so incomuns e raros");
        rodada = 12;
        CONFERE(peso_dado(D_JACKPOT, 0) == 0 && peso_dado(D_CARIDOSO, 0) > 0 && peso_dado(D_D20, 0) > 0, "rodada 12: so raros e lendarios");
        rodada = rod_antes;
        for (unsigned i = 0; i < sizeof VITRINE; i++)
            CONFERE(TIPO[VITRINE[i]].raridade <= RAR_INCOMUM, "a loja do comeco vende o raro %s", TIPO[VITRINE[i]].nome);
    }

    // ---- Perfis: gravar e ler; precos da dificuldade e do Cupom ----------
    {
        salva_limpa_tudo();
        memset(perfis, 0, sizeof perfis);
        snprintf(perfis[1].nome, sizeof perfis[1].nome, "LILI");
        perfis[1].avatar = AV_NOMALISA; perfis[1].nivel = 5; perfis[1].venceu[4] = 4; perfis[1].runs = 300;
        perfis[1].cq_reserva[2] |= RES_TAB164;   // um perfil de hoje (o de antes da v1.64 e convertido uma vez: abaixo)
        perfil_atual = 1;
        perfis_salva();
        perfil_t copia[N_PERFIS];
        memcpy(copia, perfis, sizeof copia);
        memset(perfis, 0, sizeof perfis); perfil_atual = -1; perfis_lidos = false;
        perfis_le();
        CONFERE(!memcmp(copia, perfis, sizeof copia) && perfil_atual == 1, "perfis nao voltaram iguais");
        // A tabela da v1.64 (o dono mudou sete adesivos de lugar): o perfil de
        // antes dela continua com o que ja tinha aberto, convertido uma vez.
        {
            perfil_t guarda[N_PERFIS];
            int pa = perfil_atual;
            memcpy(guarda, perfis, sizeof guarda);
            memset(perfis, 0, sizeof perfis);
            snprintf(perfis[0].nome, sizeof perfis[0].nome, "VELHO");
            perfis[0].nivel = 2;                       // venceu o Normal e o Nivel 1 (o Barao do Nivel 1 tambem)
            perfil_atual = 0; perfis_salva();          // (sem a marca: como um perfil gravado pela v1.63)
            memset(perfis, 0, sizeof perfis); perfis_lidos = false; perfis_le();
            CONFERE(ABRE_ADESIVO[AD_FRAGIL].nivel == 7 && ABRE_ADESIVO[AD_FRAGIL].chefe == CH_DONA && ABRE_ADESIVO[AD_CHICLETE].nivel == 10
                    && ABRE_ADESIVO[AD_AVESSO].nivel == 2 && ABRE_ADESIVO[AD_AVESSO].chefe == CH_DONA && ABRE_ADESIVO[AD_BIS].nivel == 9
                    && ABRE_ADESIVO[AD_PATINHO].nivel == 4 && ABRE_ADESIVO[AD_BUSSOLA].nivel == 8 && ABRE_ADESIVO[AD_ESTRELINHA].nivel == 1
                    && ABRE_ADESIVO[AD_CORRENTE].nivel == 3 && ABRE_ADESIVO[AD_CORRENTE].chefe == CH_CRUPIE, "a tabela da v1.64");
            CONFERE((perfis[0].cq_reserva[2] & RES_TAB164) && adesivo_liberado(AD_FRAGIL) && adesivo_liberado(AD_CORRENTE)
                    && adesivo_liberado(AD_VELCRO) && adesivo_liberado(AD_BIS),
                    "perfil de antes, no Nivel 2: o Fragil, a Corrente, o Velcro e o Bis continuam abertos");
            CONFERE(!adesivo_liberado(AD_BARRO) && !adesivo_liberado(AD_CHICLETE) && !adesivo_liberado(AD_BUSSOLA),
                    "o Barro, o Chiclete e a Bussola, que ainda nao tinha aberto, seguem para a tabela nova");
            CONFERE(adesivo_liberado(AD_AVESSO) && adesivo_liberado(AD_ESTRELINHA), "e o que a tabela nova abre antes ja abre");
            uint8_t leg[8];
            memcpy(leg, perfis[0].legado, sizeof leg);
            perfis[0].nivel = 4;                       // a conversao e uma vez so: subir de nivel nao a refaz
            perfis_salva(); memset(perfis, 0, sizeof perfis); perfis_lidos = false; perfis_le();
            CONFERE(!memcmp(leg, perfis[0].legado, sizeof leg) && !adesivo_liberado(AD_BARRO), "convertido uma vez so");
            // O perfil novo nasce marcado: vencer o Crupie no Normal nao abre o Fragil (agora da Dona).
            memset(perfis, 0, sizeof perfis);
            snprintf(perfis[0].nome, sizeof perfis[0].nome, "NOVO"); perfis[0].cq_reserva[2] |= RES_TAB164;
            perfis[0].chefes[0] = 1;
            perfis_salva(); memset(perfis, 0, sizeof perfis); perfis_lidos = false; perfis_le();
            CONFERE(adesivo_liberado(AD_GORJETA) && !adesivo_liberado(AD_FRAGIL), "o perfil novo segue so a tabela nova");
            memcpy(perfis, guarda, sizeof guarda); perfil_atual = pa; perfis_salva();
        }
        CONFERE(!strcmp(chave_run(), "desafio2"), "perfil 2 grava em %s", chave_run());
        CONFERE(dado_liberado(D_FARTURA) && !dado_liberado(D_ESPELHO) && amuleto_liberado(A_COROA)
                && !amuleto_liberado(A_CUPOM), "o que abre com o nivel 5");
        CONFERE(!dado_liberado(D_CAPITAO) && !dado_liberado(D_CAVALO) && !dado_liberado(D_BERSERKER),
                "Capitao, Cavalo e Berserker fechados no nivel 5");
        perfis[1].nivel = 8;
        CONFERE(dado_liberado(D_CAPITAO) && !dado_liberado(D_CAVALO), "Capitao abre no 8, o Cavalo nao");
        perfis[1].nivel = 9;
        CONFERE(dado_liberado(D_CAVALO) && !dado_liberado(D_BERSERKER), "Cavalo no 9; o Berserker so no 10");
        perfis[1].nivel = 10;
        CONFERE(dado_liberado(D_BERSERKER) && dado_liberado(D_MEDUSA), "Berserker e Medusa no 10");
        perfis[1].nivel = 0;                         // no Normal, so os simples
        CONFERE(dado_liberado(D_PAR) && dado_liberado(D_ESCUDO) && !dado_liberado(D_LASER) && !dado_liberado(D_ESPELHO)
                && !dado_liberado(D_OCULTO), "no Normal so os dados simples");
        for (int n = 1; n <= N_NIVEIS; n++) {        // um amuleto por nivel
            int c = 0;
            for (int a = 0; a < A_N; a++) c += NIVEL_AMULETO[a] == n;
            CONFERE(c == 1, "nivel %d abre %d amuletos", n, c);
        }
        // Todo andar tem o seu estilo, e o Natal, o ceu, a madeira, a perola e
        // o led entram nos andares impares.
        for (int d = 0; d <= N_NIVEIS; d++) {
            char es[96];
            CONFERE(estilo_do_andar(d, es, sizeof es) >= 1, "o andar %d sem estilo", d);
        }
        CONFERE(ABRE_FELTRO[FT_GALAXIA] == 7 && ABRE_FELTRO[FT_NATAL] == ANDAR_NATAL && ABRE_MATERIAL[MAT_MADEIRA] == 5
                && ABRE_MATERIAL[MAT_PEROLA] == 1 && ABRE_MESA[MS_LED] == 9, "os estilos novos nos andares");
        CONFERE(ABRE_FELTRO[FT_MAR] == 10 && ABRE_FELTRO[FT_DECO] == 9 && ABRE_FELTRO[FT_COURO] == 5
                && ABRE_FELTRO[FT_LOSANGO] == 1 && ABRE_MATERIAL[MAT_MARMORE] == 6 && ABRE_MATERIAL[MAT_LAPIS] == 7
                && ABRE_MATERIAL[MAT_PEROLA_NEGRA] == 8 && ABRE_MATERIAL[MAT_BRONZE] == 3, "a segunda leva de estilos");
        for (int d = 0; d <= N_NIVEIS; d++) {            // nenhum andar com mais de tres partes (o card do estilo)
            int lin[8], k[8];
            CONFERE(estilo_partes(d, lin, k) <= 3, "o andar %d com estilo demais", d);
        }
        {                                                // o estilo guardado volta igual, ate a opcao 10
            int f, m, me;
            snprintf(perfis[0].nome, sizeof perfis[0].nome, "EST");
            for (int d = 0; d <= N_NIVEIS; d++) perfis[0].venceu[d] = 1;
            estilo_grava(0, FT_LOSANGO, MAT_BRONZE, MS_LED);
            estilo_le(0, &f, &m, &me);
            CONFERE(f == FT_LOSANGO && m == MAT_BRONZE && me == MS_LED, "estilo novo nao voltou: %d %d %d", f, m, me);
            memset(&perfis[0], 0, sizeof perfis[0]);
            salva_apaga(chave_estilo(0));
        }
        // Os chefes repartem o que cada nivel abre: todo dado com um chefe so,
        // todo chefe com alguma coisa, e o que fecha a run com a dificuldade.
        for (int d = 0; d < N_NIVEIS; d++) {
            int dados = 0, nos_pedacos = 0;
            for (int t = 0; t < D_N; t++) dados += nivel_do_dado(t) == d + 1 && marco_do_dado(t) < 0 && cq_do_dado(t) < 0;
            for (int c = 0; c < chefes_de(d); c++) {
                novidade_t pd[PEDACO_MAX];
                int n = pedaco(d, c, pd), dif = 0;
                for (int i = 0; i < n; i++) { nos_pedacos += pd[i].k == NV_DADO; dif += pd[i].k == NV_DIF; }
                CONFERE(n > 0 && dif == (c == chefe_final(d)), "dificuldade %d: %s com %d coisas", d, NOME_CHEFE[c], n);
            }
            CONFERE(dados == nos_pedacos, "dificuldade %d: %d dados, %d nos pedacos", d, dados, nos_pedacos);
        }
        perfis[1].nivel = 8;
        // Os fortes de antes: o Egoista ja abriu no nivel 8; Explosivo, Tudo ou
        // Nada e Agouro so com a conquista de cada um; D20 e Lastro so com o
        // chefe de cada salao vencido.
        CONFERE(dado_liberado(D_EGOISTA) && !dado_liberado(D_EXPLOSIVO) && !dado_liberado(D_TUDO_NADA)
                && !dado_liberado(D_MALDITO) && !dado_liberado(D_D20) && !dado_liberado(D_LASTRO),
                "dados fortes no nivel 8");
        perfis[1].conq = 1ull << CQ_EXPLOSIVO | 1ull << CQ_TUDO_NADA;
        CONFERE(dado_liberado(D_EXPLOSIVO) && dado_liberado(D_TUDO_NADA) && !dado_liberado(D_MALDITO),
                "Explosivo e Tudo ou Nada pela conquista");
        perfis[1].conq = 0;
        perfis[1].marcos = 1;
        CONFERE(dado_liberado(D_D20) && !dado_liberado(D_LASTRO), "D20 com o Crupie vencido");
        {
            float w[4] = { 0, 0, 1, 1 };             // so raros e lendarios
            for (int i = 0; i < 300; i++) {
                int t = sorteia_raridade(w);
                CONFERE(dado_liberado(t), "sorteou dado fechado: %s", TIPO[t].nome);
            }
        }
        // O perfil dos 5 niveis volta convertido: o nivel n vira 2n.
        {
            perfil_v_t v[N_PERFIS];
            static char buf[8 + 2 * sizeof v + 1];
            memset(v, 0, sizeof v);
            snprintf(v[2].nome, sizeof v[2].nome, "VELHA");
            v[2].avatar = AV_BERRO; v[2].nivel = 3; v[2].venceu[2] = 7; v[2].venceu[5] = 1; v[2].runs = 42; v[2].marcos = 3;
            memcpy(buf, "PER32", 5);
            hex_de(v, sizeof v, buf + 5);
            salva_grava("perfis", buf);
            perfis_lidos = false; perfis_le();
            CONFERE(perfil_atual == 2 && !strcmp(perfis[2].nome, "VELHA") && perfis[2].avatar == AV_BERRO
                    && perfis[2].nivel == 6 && perfis[2].venceu[4] == 7 && perfis[2].venceu[10] == 1
                    && !perfis[2].venceu[2] && perfis[2].runs == 42 && perfis[2].marcos == 3,
                    "perfil de antes: nivel %d, venceu[4] %d", perfis[2].nivel, perfis[2].venceu[4]);
        }
        // Salvamento estragado: nenhum perfil, sem quebrar - e nada some calado:
        // uma copia fica em "perfis_ruim" e a mesa avisa.
        memset(salvo_avisado, 0, sizeof salvo_avisado); t_aviso_salvo = 0;
        salva_grava("perfis", "PER4zz");
        perfis_lidos = false; perfis_le();
        CONFERE(perfil_atual == -1 && !perfis[0].nome[0] && perfil()->nivel == 0, "perfis estragados");
        {
            char b[32];
            CONFERE(salva_le("perfis_ruim", b, sizeof b) == 6 && !strcmp(b, "PER4zz") && t_aviso_salvo > 0
                    && strstr(aviso_salvo, "perfis"), "perfis estragados: sem copia (%s) ou sem aviso (%.1f)", b, t_aviso_salvo);
        }
        t_aviso_salvo = 0;
        memset(&run, 0, sizeof run);
        run.dificuldade = 3;
        CONFERE(preco_run(D_D8) == 4, "preco do D8: %d", preco_run(D_D8));
        run_poe_amuleto(A_CUPOM);
        CONFERE(run_amuletos() >> A_CUPOM & 1 && run.amuletos_hi, "amuleto 16+ nao entrou na parte alta");
        CONFERE(preco_run(D_D8) == 3, "D8 com Cupom: %d", preco_run(D_D8));
        memset(&run, 0, sizeof run);
        salva_limpa_tudo();
        perfil_atual = -1;
    }

    // ---- Salvamentos: a run de cada fase volta igual, nada estragado trava ou some calado ----
    {
        int modo_antes = modo;
        salva_limpa_tudo();
        memset(salvo_avisado, 0, sizeof salvo_avisado); t_aviso_salvo = 0;
        memset(perfis, 0, sizeof perfis);
        snprintf(perfis[0].nome, sizeof perfis[0].nome, "SALVA");
        perfis[0].nivel = N_NIVEIS; perfis[0].bolsas = BOLSAS_TODAS;
        perfil_atual = 0; perfis_lidos = true;
        des_dif = 4; des_bolsa = B_LATA; des_nova_run();
        // O elevador do comeco da run sobe ate o andar escolhido: mais alto,
        // mais demora; o ponteiro sai do Terreo, passa um tico do andar e
        // assenta nele; qualquer tecla pula.
        {
            CONFERE(elev_d == 4 && fabsf(t_elev - elev_dur(4)) < 1e-4f, "o elevador sobe ate o 4 (%d, %.2f)", elev_d, t_elev);
            CONFERE(elev_dur(0) < elev_dur(4) && elev_dur(4) < elev_dur(N_NIVEIS) && elev_dur(N_NIVEIS) < 2.6f,
                    "elevador: mais alto, mais demora (%.2f %.2f %.2f)", elev_dur(0), elev_dur(4), elev_dur(N_NIVEIS));
            float m = 0;
            for (float q = 0; q < elev_dur(7); q += 0.01f) { float p = elev_ponteiro(q, 7); if (p > m) m = p; }
            CONFERE(elev_ponteiro(0, 7) == 0 && m > 7 && m < 7.1f && fabsf(elev_ponteiro(elev_dur(7), 7) - 7) < 1e-4f,
                    "elevador: o ponteiro sai do T, passa um tico do 7 e assenta (%.3f)", m);
            for (int q = 0; q < 36; q++) dado_passo(1 / 60.0f);          // 0,6 s: o ponteiro ja saiu
            CONFERE(teste_motor, "o motor do elevador liga quando o ponteiro sai");
            key_event_t k = { .key = 'x' };
            dado_tecla(&k);
            dado_passo(1 / 60.0f);
            CONFERE(t_elev <= 0 && fase == F_RAMULETO && !teste_motor, "qualquer tecla pula o elevador e para o motor (%.2f)", t_elev);
        }
        amuleto_escolhido(0);
        // Cada fase da run, salva e continuada: a run volta igual e cai na tela certa.
        static const struct { int estado, fase; } FASES[] = {
            { R_LOJA_INI, F_RLOJA }, { R_MAPA, F_MAPA }, { R_LOJA, F_RLOJA }, { R_AMULETO, F_RAMULETO },
            { R_PARTIDA, -1 }, { R_VENCEU, -1 } };
        run.moedas = 23;
        for (unsigned i = 0; i < sizeof FASES / sizeof FASES[0]; i++) {
            run.estado = (uint8_t)FASES[i].estado;
            des_salva();
            run_t r, antes = run;
            CONFERE(des_carrega(&r), "a run salva na fase %d nao abriu", FASES[i].estado);
            antes.presente = 0;                          // (a leitura zera os campos sem uso)
            if (antes.estado != R_AMULETO) antes.am_novo = 0;
            CONFERE(!memcmp(&r, &antes, sizeof r), "a run salva na fase %d nao voltou igual", FASES[i].estado);
            memset(&run, 0, sizeof run);
            des_continua();
            CONFERE(modo == M_DESAFIO && run.n_col == antes.n_col && run.dificuldade == 4 && run.bolsa == B_LATA,
                    "fase %d: a run continuada nao e a salva", FASES[i].estado);
            if (FASES[i].fase >= 0) CONFERE(fase == FASES[i].fase, "fase %d: continuou na tela %d", FASES[i].estado, fase);
            for (int q = 0; q < 120; q++) { dado_passo(1 / 30.0f); if (q % 30 == 0) dado_desenha(); }
            CONFERE(t_aviso_salvo <= 0, "fase %d: aviso de salvamento sem motivo", FASES[i].estado);
            des_dif = 4; des_bolsa = B_LATA; des_nova_run(); amuleto_escolhido(0); run.moedas = 23;
        }
        // A run estragada: nao abre, nao trava, e fica guardada a parte com aviso
        // (uma vez so: o menu pergunta a cada quadro).
        des_salva();
        static char ok[2 * sizeof(run_t) + 8], b[2 * sizeof(run_t) + 8];
        int n = salva_le(chave_run(), ok, sizeof ok);
        memcpy(b, ok, (size_t)n + 1);
        b[n / 2] = 0;                                    // cortada ao meio
        salva_grava(chave_run(), b);
        run_t r;
        CONFERE(!des_carrega(&r) && r.n_col == 0, "a run cortada abriu");
        static char c[2 * sizeof(run_t) + 8];
        CONFERE(salva_le("desafio_ruim", c, sizeof c) == n / 2 && !strcmp(c, b) && t_aviso_salvo > 0 && strstr(aviso_salvo, "run"),
                "a run cortada sem copia ou sem aviso");
        t_aviso_salvo = 0;
        salva_grava("desafio_ruim", "x");
        CONFERE(!des_tem_run() && t_aviso_salvo <= 0 && salva_le("desafio_ruim", c, sizeof c) == 1,
                "o aviso da run estragada repetiu");
        des_continua();                                  // continuar a estragada: uma run nova, sem travar
        CONFERE(modo == M_DESAFIO && run.n_col > 0, "continuar a run estragada");
        // Cortes e trocas ao acaso numa run boa: o que abre e coerente, e
        // continuar nunca trava.
        uint32_t sx = 12345;
        int abriu = 0, recusou = 0;
        for (int it = 0; it < 160; it++) {
            memcpy(b, ok, (size_t)n + 1);
            sx ^= sx << 13; sx ^= sx >> 17; sx ^= sx << 5;
            if (it % 3 == 0) b[sx % (uint32_t)n] = 0;                                  // cortada
            else for (int k = 0; k < 1 + it % 5; k++) {                                // letras trocadas
                sx ^= sx << 13; sx ^= sx >> 17; sx ^= sx << 5;
                b[sx % (uint32_t)n] = "0123456789abcdefz"[sx >> 8 & 15 ? (sx >> 4) % 16 : 16];
            }
            salva_grava(chave_run(), b);
            memset(salvo_avisado, 0, sizeof salvo_avisado);
            if (des_carrega(&r)) {
                abriu++;
                bool coerente = r.n_col >= 1 && r.n_col <= MAX_COL && r.estado <= R_AMULETO && r.passo < DES_PASSOS
                             && r.dificuldade <= N_NIVEIS && r.bolsa < B_N;
                for (int i = 0; i < r.n_col; i++) coerente = coerente && r.col[i].tipo < D_N;
                CONFERE(coerente, "a run trocada %d abriu incoerente", it);
            } else recusou++;
            if (it % 8 == 0) {
                des_continua();
                for (int q = 0; q < 60; q++) { dado_passo(1 / 30.0f); if (q % 30 == 0) dado_desenha(); }
            }
        }
        CONFERE(abriu > 0 && recusou > 0, "cortes e trocas: %d abriram, %d recusadas", abriu, recusou);
        // O historico estragado: copia e aviso tambem (e nao apaga o resto).
        memset(salvo_avisado, 0, sizeof salvo_avisado); t_aviso_salvo = 0;
        salva_grava(chave_hist(0), "HIS2ff");
        hist_de = -1; hist_carrega(0);
        CONFERE(!memcmp(hist.marca, "HIS2", 4) && !hist.partidas && salva_le("hist1_ruim", c, sizeof c) == 6
                && t_aviso_salvo > 0 && strstr(aviso_salvo, "histórico"), "o historico estragado sem copia ou sem aviso");
        t_aviso_salvo = 0;
        hist_de = -1;
        memset(&run, 0, sizeof run);
        salva_limpa_tudo();
        perfil_atual = -1;
        // As opcoes e o estilo estragados: o padrao, uma copia a parte e o
        // aviso, como os perfis. E a copia sai inteira mesmo quando o texto
        // passa do espaco de leitura (um salvamento de uma versao mais nova).
        {
            static char longo[3000];
            memset(longo, '7', sizeof longo - 1);
            static const struct { const char *chave, *texto, *aviso; } OP[] = {
                { "vel", "9", "velocidade" }, { "letra", "x", "letra" }, { "tremor", "01", "tremor" },
                { "som", "a,b,c", "volumes" }, { "som", "4,99,4", "volumes" }, { "estilo1", "EST1z00", "estilo" },
                { "estilo1", "EST1", "estilo" }, { "vel", longo, "velocidade" }, { "estilo1", longo, "estilo" },
            };
            for (int i = 0; i < (int)(sizeof OP / sizeof OP[0]); i++) {
                memset(salvo_avisado, 0, sizeof salvo_avisado); t_aviso_salvo = 0;
                salva_limpa_tudo();
                salva_grava(OP[i].chave, OP[i].texto);
                int vel0 = velocidade, f, m, me;
                if (!strcmp(OP[i].chave, "som")) som_le_volumes();   // os volumes: so na primeira vez do dado_inicia
                else if (!strcmp(OP[i].chave, "estilo1")) {
                    estilo_le(0, &f, &m, &me);
                    CONFERE(f == FT_VERDE && m == MAT_MARFIM && me == MS_NOGUEIRA, "estilo estragado %d: nao voltou ao padrao", i);
                } else {
                    rapido_lido = letra_lida = tremor_lido = false;
                    dado_inicia(1);
                    CONFERE(velocidade == vel0 && !gfx_letra_e_maior() && !tremor_off, "opcao estragada %d mudou alguma coisa", i);
                }
                char k[24];
                snprintf(k, sizeof k, "%s_ruim", OP[i].chave);
                static char c[4096];
                CONFERE(salva_le(k, c, sizeof c) == (int)strlen(OP[i].texto) && !strcmp(c, OP[i].texto) && t_aviso_salvo > 0
                        && strstr(aviso_salvo, OP[i].aviso), "salvamento estragado %d (%s): sem copia inteira ou sem aviso", i, OP[i].chave);
            }
            // As boas abrem sem aviso nenhum.
            memset(salvo_avisado, 0, sizeof salvo_avisado); t_aviso_salvo = 0;
            salva_limpa_tudo();
            salva_grava("vel", "1"); salva_grava("letra", "0"); salva_grava("tremor", "1"); salva_grava("som", "10,10,10");
            salva_grava("estilo1", "EST1000");
            rapido_lido = letra_lida = tremor_lido = false;
            dado_inicia(1);
            som_le_volumes();
            int f, m, me;
            estilo_le(0, &f, &m, &me);
            CONFERE(t_aviso_salvo <= 0 && salva_le("vel_ruim", longo, sizeof longo) == 0, "opcoes boas deram aviso: %s", aviso_salvo);
            salva_limpa_tudo();
            rapido_lido = letra_lida = tremor_lido = false;
            dado_inicia(1);
            t_aviso_salvo = 0;
        }
        modo = modo_antes;
    }

    // ---- Perfis cheios: os tres, no maximo, cada um com a sua run e o seu historico ----
    {
        int modo_antes = modo;
        salva_limpa_tudo();
        memset(salvo_avisado, 0, sizeof salvo_avisado); t_aviso_salvo = 0;
        memset(perfis, 0, sizeof perfis);
        for (int i = 0; i < N_PERFIS; i++) {
            perfil_t *p = &perfis[i];
            snprintf(p->nome, sizeof p->nome, "%.10s", i == 0 ? "ABCDEFGHIJ" : i == 1 ? "ZZZZ ZZZZZ" : "1234567890");
            p->avatar = (uint8_t)(AV_N - 1); p->nivel = N_NIVEIS;
            p->cq_reserva[2] |= RES_TAB164;
            memset(p->venceu, 255, sizeof p->venceu);
            p->runs = p->partidas = 65535; p->marcos = 0xFF;
            memset(p->chefes, 0xFF, sizeof p->chefes);
            p->bolsas = p->bolsas_vistas = BOLSAS_TODAS; p->bolsa_ult = (uint8_t)(B_N - 1);
            memset(p->bolsa_rec, N_NIVEIS + 1, sizeof p->bolsa_rec);
        }
        perfil_atual = 2;
        perfis_salva();
        perfil_t copia[N_PERFIS];
        memcpy(copia, perfis, sizeof copia);
        memset(perfis, 0, sizeof perfis); perfil_atual = -1; perfis_lidos = false;
        perfis_le();
        CONFERE(!memcmp(copia, perfis, sizeof copia) && perfil_atual == 2 && t_aviso_salvo <= 0, "os tres perfis cheios nao voltaram iguais");
        // Uma run e um historico por perfil, sem misturar.
        for (int i = 0; i < N_PERFIS; i++) {
            perfil_atual = i;
            des_dif = i; des_bolsa = B_PANO; des_nova_run(); amuleto_escolhido(0);
            run.moedas = (uint8_t)(10 + i);
            des_salva();
            hist_de = -1; hist_carrega(i); hist.partidas = (uint16_t)(100 + i); hist_grava();
        }
        for (int i = 0; i < N_PERFIS; i++) {
            perfil_atual = i;
            run_t r;
            hist_de = -1; hist_carrega(i);
            CONFERE(des_carrega(&r) && r.moedas == 10 + i && r.dificuldade == i && hist.partidas == 100 + i,
                    "perfil %d: a run (%d moedas) ou o historico (%d) de outro", i, r.moedas, hist.partidas);
        }
        // Apagar o do meio leva so a run, o historico e o estilo dele.
        perfil_atual = 1; fase = F_PERFIS; pf_cur = 1; pf_apagando = true;
        t_elev = t_virada = t_anuncio = t_misterio = 0; bolsa_pop = -1; detalhe = -1;   // (o que a run nova deixou na tela)
        key_event_t e = { KEY_ENTER };
        dado_tecla(&e);
        run_t r;
        perfil_atual = 1; CONFERE(!des_carrega(&r) && t_aviso_salvo <= 0, "a run do perfil apagado ficou");
        perfil_atual = 0; CONFERE(des_carrega(&r) && r.moedas == 10, "apagar o perfil 2 levou a run do 1");
        perfil_atual = 2; CONFERE(des_carrega(&r) && r.moedas == 12, "apagar o perfil 2 levou a run do 3");
        CONFERE(!perfis[1].nome[0] && perfis[0].nome[0] && perfis[2].nome[0], "apagar o perfil do meio");
        hist_de = -1;
        memset(&run, 0, sizeof run);
        salva_limpa_tudo();
        perfil_atual = -1;
        modo = modo_antes;
    }

    // ---- O selo "novo": o que abriu aparece com ele ate ser visto ----
    {
        int modo_antes = modo, fase_antes = fase;
        salva_limpa_tudo();
        memset(perfis, 0, sizeof perfis);
        snprintf(perfis[0].nome, sizeof perfis[0].nome, "N");
        perfil_atual = 0; perfis_lidos = true; perfis[0].nivel = N_NIVEIS;
        modo = M_DESAFIO; fase = F_RLOJA;
        vistos_de = -2;
        bool algum = false;                       // um perfil sem a chave: tudo o que ja abriu conta como visto
        for (int t = 0; t < D_N; t++) algum |= item_novo(VS_DADO, t);
        char b[600] = { 0 };
        CONFERE(!algum && salva_le(chave_vistos(0), b, sizeof b) > 4 && !memcmp(b, "VIS1", 4), "vistos: sem a chave, nada e novo");
        // Abre um dado que estava fechado: novo ate ser visto; visto, o selo fica na tela e some na proxima.
        int t = D_CARRASCO;
        bool aberto = dado_liberado(t);
        int bit = vs_bit(VS_DADO, t);
        vistos[bit >> 3] &= (uint8_t)~(1u << (bit & 7));
        CONFERE(aberto && item_novo(VS_DADO, t), "vistos: o Carrasco nao visto e novo");
        item_visto(VS_DADO, t);
        CONFERE(item_novo(VS_DADO, t), "vistos: na mesma tela, o selo fica");
        fase = F_CATALOGO;
        CONFERE(!item_novo(VS_DADO, t), "vistos: na tela seguinte, some");
        vistos_de = -2;                           // relido da chave
        CONFERE(!item_novo(VS_DADO, t), "vistos: o visto ficou guardado");
        modo = modo_antes; fase = fase_antes; perfil_atual = -1; vistos_de = -2;
    }

    // ---- A loja nao repete: cada dado e cada adesivo a venda uma vez na run ----
    {
        int modo_antes = modo;
        salva_limpa_tudo();
        memset(perfis, 0, sizeof perfis);
        snprintf(perfis[0].nome, sizeof perfis[0].nome, "V");
        perfil_atual = 0; perfis_lidos = true;
        perfis[0].nivel = N_NIVEIS;                  // tudo aberto
        des_dif = 0; des_bolsa = B_PANO; des_nova_run();
        int visto[D_N] = { 0 }, ad_visto[AD_N] = { 0 }, rep = 0, rep_ad = 0, mostrou = 0, ad_mostrou = 0;
        for (int l = 0; l < 12; l++) {
            monta_loja_run();
            for (int tr = 0; tr < 3; tr++) {
                if (tr) { loja_vista(); run.trocas++; sorteia_loja(); }   // trocar a loja: tudo novo
                for (int i = 0; i < n_vitrine(); i++) { rep += visto[run.vitrine[i].tipo]++ > 0; mostrou++; }
                if (l < 4)                       // (os adesivos sao 34: 4 lojas cabem sem repetir)
                    for (int k = 0; k < n_adesivos_loja(); k++) { rep_ad += ad_visto[ad_loja(k)]++ > 0; ad_mostrou++; }
            }
        }
        CONFERE(!rep && !rep_ad && mostrou >= 36 && ad_mostrou >= 12, "a loja repetiu %d dados (de %d) e %d adesivos (de %d)",
                rep, mostrou, rep_ad, ad_mostrou);
        // Os pacotes repetem; acabados os novos, a vitrine volta a sortear entre todos.
        memset(run.vistos, 0xFF, sizeof run.vistos);
        memset(run.ad_vistos, 0xFF, sizeof run.ad_vistos);
        memset(run.ad_vistos2, 0xFF, sizeof run.ad_vistos2);
        monta_loja_run();
        CONFERE(dado_liberado(run.vitrine[0].tipo) && run.vitrine[0].tipo != run.vitrine[1].tipo && run.adesivo != AD_NADA,
                "acabados os novos: vitrine %d %d, adesivo %d", run.vitrine[0].tipo, run.vitrine[1].tipo, run.adesivo);
        // A run salva de antes (sem os vistos) abre sem nenhum visto.
        static char buf[2 * sizeof(run_t) + 1];
        hex_de(&run, RUN_TAM_SEM_VISTOS, buf);
        salva_grava(chave_run(), buf);
        run_t r;
        CONFERE(des_carrega(&r) && !r.vistos[0] && !r.ad_vistos[0] && r.lojas == run.lojas, "a run de antes da loja sem repeticao");
        // E a de antes da loja de dois adesivos abre com a loja de 1 adesivo.
        run.dois_adesivos = 1; run.adesivo2 = AD_LOBO; run.ad_vendido2 = 1;
        run.vistos[0] = 0x5A;
        hex_de(&run, RUN_TAM_SEM_LOJA2, buf);
        salva_grava(chave_run(), buf);
        CONFERE(des_carrega(&r) && !r.dois_adesivos && !r.adesivo2 && !r.ad_vendido2 && r.vistos[0] == 0x5A,
                "a run de antes da loja de dois adesivos");
        // E a de antes dos adesivos de papel abre com eles nunca vistos (a
        // loja de dois adesivos dela fica).
        CONFERE(RUN_TAM_SEM_VISTOS2 < sizeof(run_t) && RUN_TAM_SEM_VISTOS2 > RUN_TAM_SEM_LOJA2, "os tamanhos da run salva");
        memset(run.ad_vistos2, 0, sizeof run.ad_vistos2);
        marca_adesivo_visto(AD_NEON);
        CONFERE(adesivo_visto(AD_NEON) && !adesivo_visto(AD_LENTICULAR) && run.ad_vistos2[0], "o Neon visto, no segundo campo");
        hex_de(&run, RUN_TAM_SEM_VISTOS2, buf);
        salva_grava(chave_run(), buf);
        CONFERE(des_carrega(&r) && r.dois_adesivos && r.adesivo2 == AD_LOBO && !r.ad_vistos2[0],
                "a run de antes dos adesivos de papel");
        hex_de(&run, sizeof run, buf);
        salva_grava(chave_run(), buf);
        CONFERE(des_carrega(&r) && r.ad_vistos2[0] == run.ad_vistos2[0], "a run de agora guarda os vistos de 32 em diante");
        // Os dados de 128 em diante (o Carrossel) vao no segundo campo; a run de
        // antes deles abre com eles nunca vistos e o resto igual.
        memset(run.vistos2, 0, sizeof run.vistos2);
        marca_visto(D_CARROSSEL);
        CONFERE(D_CARROSSEL >= 128 && dado_visto(D_CARROSSEL) && run.vistos2[0] && !dado_visto(D_CARROSSEL - 128),
                "o Carrossel visto, no segundo campo");
        run.gasto = 7;
        hex_de(&run, RUN_TAM_SEM_DADOS2, buf);
        salva_grava(chave_run(), buf);
        CONFERE(RUN_TAM_SEM_DADOS2 == offsetof(run_t, vistos2) && des_carrega(&r) && !r.vistos2[0] && r.gasto == 7
                && r.ad_vistos2[0] == run.ad_vistos2[0], "a run de antes do 128o dado (%d gastas)", r.gasto);
        hex_de(&run, sizeof run, buf);
        salva_grava(chave_run(), buf);
        CONFERE(des_carrega(&r) && r.vistos2[0] == run.vistos2[0] && r.gasto == 7, "a run de agora guarda os vistos de 128 em diante");
        memset(&run, 0, sizeof run);
        salva_limpa_tudo();
        perfil_atual = -1;
        modo = modo_antes;
    }

    // ---- A Epidemia e o Saco de Lixo; as molduras de retrato dos chefes ------
    {
        int modo_antes = modo;
        salva_limpa_tudo();
        memset(perfis, 0, sizeof perfis);
        snprintf(perfis[0].nome, sizeof perfis[0].nome, "LIXO");
        perfil_atual = 0; perfis_lidos = true;
        modo = M_DESAFIO; des_dif = 0; des_bolsa = B_PANO;
        des_nova_run();
        // A conquista: todos os lados de todos os dados com adesivo. Falta um
        // lado: nada. O Quebrado so leva adesivo no lado do numero gravado.
        CONFERE(CONQ[CQ_EPIDEMIA].k == CQK_BOLSA && CONQ[CQ_EPIDEMIA].item == B_LIXO && cq_da_bolsa(B_LIXO) == CQ_EPIDEMIA
                && !strcmp(cq_nome(CQ_EPIDEMIA), "Epidemia") && cq_da_bolsa(B_COPO) < 0, "a Epidemia abre o Saco de Lixo");
        CONFERE(!bolsa_aberta(B_LIXO) && !cq_aberta(CQ_EPIDEMIA), "o Saco de Lixo comeca fechado");
        cq_confere();
        CONFERE(!cq_aberta(CQ_EPIDEMIA), "a bolsa do comeco, sem adesivo: nada");
        for (int i = 0; i < run.n_col; i++)
            for (int l = ad_lado_min(run.col[i].tipo); l <= ad_lado_max(run.col[i].tipo); l++) ad_cola(&run.col[i], l, AD_CONFETE);
        ad_cola(&run.col[run.n_col - 1], 1, AD_NADA);
        cq_confere();
        CONFERE(!cq_aberta(CQ_EPIDEMIA) && !bolsa_aberta(B_LIXO), "falta um lado de um dado: nada");
        abre_bolsa(B_LIXO);
        CONFERE(!bolsa_aberta(B_LIXO), "o Saco de Lixo so abre pela conquista");
        ad_cola(&run.col[run.n_col - 1], 1, AD_INFECTADO);
        run.col[run.n_col++] = (peca_t){ .tipo = D_QUEBRADO, .fixo = 4 };
        cq_confere();
        CONFERE(!cq_aberta(CQ_EPIDEMIA), "o Quebrado sem adesivo no lado dele: nada");
        ad_cola(&run.col[run.n_col - 1], 4, AD_BARRO);
        n_cq_avisos = n_cq_cards = 0; bolsa_nova = -1;
        cq_confere();
        CONFERE(cq_aberta(CQ_EPIDEMIA) && bolsa_aberta(B_LIXO) && (perfis[0].bolsas >> B_LIXO & 1), "todos os lados: a Epidemia abre o Saco de Lixo");
        {
            int ep = 0;                                  // (a mesma bolsa abre outras conquistas de adesivo: a da Epidemia esta entre elas)
            for (int i = 0; i < n_cq_avisos; i++) ep += cq_avisos[i] == CQ_EPIDEMIA;
            for (int i = 0; i < n_cq_cards; i++) ep += cq_cards[i] == CQ_EPIDEMIA;
            CONFERE(ep == 2 && bolsa_nova < 0 && cq_motivo[CQ_EPIDEMIA][0], "o aviso e o card da Epidemia (%d): %s", ep, cq_motivo[CQ_EPIDEMIA]);
        }
        nov_abre_conquistas(NOVD_LOJA);
        {
            int i = 0;
            while (i < n_nov && nov[i].k != NV_BOLSA) i++;
            CONFERE(fase == F_NOVIDADES && i < n_nov && nov[i].v == B_LIXO && nov[i].cq == CQ_EPIDEMIA + 1
                    && !strcmp(nov_nome(i), "Saco de Lixo"), "o card: a bolsa (%d de %d)", i, n_nov);
            nov_tudo(); nov_sel = i;
            dado_desenha();                              // o card da bolsa desenha
        }
        // Na Colecao: a linha da Epidemia e a do Saco de Lixo (so uma vez).
        {
            int n = n_cat_conquistas(), lixo = 0;
            for (int i = CQ_N; i < n; i++) lixo += lcq_bolsa(i) == B_LIXO;
            CONFERE(n == CQ_N + B_N - 2 && !lixo && lcq_bolsa(CQ_N) == B_COPO && lcq_bolsa(n - 1) == B_PRESENTE
                    && lcq_aberta(CQ_EPIDEMIA) && !strcmp(lcq_tipo(CQ_EPIDEMIA), "bolsa"), "a lista das conquistas: %d linhas", n);
        }
        // Um jogo mais velho apaga o bit da bolsa (e o de "ja vista"): a
        // conquista (e a reserva) trazem de volta ao abrir.
        perfis[0].bolsas_vistas = 0;
        abre_bolsas();
        CONFERE(fase == F_RBOLSAS && (bs_novas >> B_LIXO & 1), "na escolha, o Saco de Lixo chega como novo (%x, %d)", (unsigned)bs_novas, bs_cur);
        bs_marca_vistas();
        CONFERE((perfis[0].bolsas_vistas >> B_LIXO & 1) && (perfis[0].cq_reserva[2] & RES_LIXO_VISTA), "visto: no perfil e na reserva");
        {
            static perfil_9_t v9[N_PERFIS];
            static char b[16 + 2 * sizeof v9];
            int nb = salva_le("perfis", b, sizeof b);
            CONFERE(!memcmp(b, "PER9", 4) && nb == 5 + (int)(2 * sizeof v9), "o arquivo dos perfis: PER9, do tamanho de antes (%.4s, %d)", b, nb);
            CONFERE(de_hex(b + 5, v9, sizeof v9), "o PER9 abre");
            for (int i = 0; i < N_PERFIS; i++) {         // o que o jogo de antes faz: so as bolsas que ele conhece
                v9[i].bolsas &= (1u << B_LIXO) - 1; v9[i].bolsas_vistas &= (1u << B_LIXO) - 1;
                if (v9[i].bolsa_ult >= B_LIXO) v9[i].bolsa_ult = B_PANO;
            }
            hex_de(v9, sizeof v9, b + 5);
            salva_grava("perfis", b);
            perfis_lidos = false; perfis_le();
            CONFERE(perfil_atual == 0 && cq_aberta(CQ_EPIDEMIA) && bolsa_aberta(B_LIXO) && (perfis[0].bolsas >> B_LIXO & 1)
                    && (perfis[0].bolsas_vistas >> B_LIXO & 1), "depois de um jogo mais velho: o Saco de Lixo segue aberto e visto");
            abre_bolsas();
            CONFERE(!(bs_novas >> B_LIXO & 1), "e nao chega como novo de novo");
        }
        // Os dados do comeco: os 13 do Saco de Pano, cada um com um Infectado
        // (e so ele) num lado que existe; a mesma semente da os mesmos lados.
        des_bolsa = B_LIXO; des_nova_run();
        CONFERE(run.bolsa == B_LIXO && run.n_col == 13 && bolsa_n_dados(B_LIXO) == bolsa_n_dados(B_PANO)
                && !memcmp(BOLSA[B_LIXO].dados, BOLSA[B_PANO].dados, sizeof BOLSA[B_PANO].dados), "o Saco de Lixo: os dados do Pano (%d)", run.n_col);
        CONFERE(perfis[0].bolsa_ult == B_LIXO, "a ultima escolhida: o Saco de Lixo");
        {
            int ok = 0, lados_dif = 0;
            for (int i = 0; i < run.n_col; i++) {
                const peca_t *p = &run.col[i];
                int inf = 0, outros = 0, lado = 0;
                for (int l = 1; l <= AD_LADOS; l++) {
                    if (ad_no_lado(p, l) == AD_INFECTADO) { inf++; lado = l; }
                    else if (ad_no_lado(p, l)) outros++;
                }
                ok += inf == 1 && !outros && lado >= ad_lado_min(p->tipo) && lado <= ad_lado_max(p->tipo);
                lados_dif += lado != 1;
            }
            CONFERE(ok == 13, "cada dado com exatamente um Infectado (%d de 13)", ok);
            CONFERE(lados_dif > 0, "o lado e sorteado (nao sempre o 1)");
            run_t r1 = run;
            bolsa_monta_run(B_LIXO);
            CONFERE(!memcmp(r1.col, run.col, sizeof run.col), "a mesma semente: os mesmos lados");
            run.semente ^= 0x5555;
            bolsa_monta_run(B_LIXO);
            int mudou = memcmp(r1.col, run.col, sizeof run.col) != 0;
            run.semente += 77; bolsa_monta_run(B_LIXO);
            mudou |= memcmp(r1.col, run.col, sizeof run.col) != 0;
            CONFERE(mudou, "outra semente: outros lados");
        }
        // A loja: nenhum adesivo avulso e nenhum pacote de adesivos, em muitas
        // lojas e trocas; os dados a venda vem sem adesivo.
        {
            perfis[0].nivel = N_NIVEIS;              // tudo aberto: ha adesivos de sobra para vender
            for (int d = 0; d <= N_NIVEIS; d++) { perfis[0].venceu[d] = 1; perfis[0].chefes[d] = 0xff; }
            int com_ad = 0, pac_ad = 0, dados = 0, sujos = 0, pacotes = 0;
            for (int s = 0; s < 60; s++) {
                run.semente = 0x1234567u + (uint32_t)s * 7919u;
                run.lojas = (uint8_t)(s % 5); run.trocas = (uint8_t)(s % 3);
                sorteia_loja();
                com_ad += n_adesivos_loja() || run.adesivo != AD_NADA || run.adesivo2 != AD_NADA || run.dois_adesivos;
                pac_ad += pacote_de_adesivos();
                pacotes += tem_pacote();
                dados += n_vitrine();
                for (int i = 0; i < n_vitrine(); i++) sujos += ad_quantos(&run.vitrine[i]) > 0 && !vem_adesivado(run.vitrine[i].tipo);
                for (int i = 0; i < pac_n(); i++) sujos += ad_quantos(pac_carta_p(i)) > 0 && !vem_adesivado(pac_carta_p(i)->tipo);
            }
            CONFERE(!com_ad && !pac_ad, "Saco de Lixo: a loja sem adesivo (%d) e sem pacote de adesivos (%d)", com_ad, pac_ad);
            CONFERE(dados == 120 && pacotes == 60 && !sujos, "e com os 2 dados e o pacote de dados, sem adesivo neles (%d, %d, %d)", dados, pacotes, sujos);
            run.bolsa = B_PANO;                      // (o Saco de Pano, nas mesmas lojas, vende adesivo e pacote de adesivos)
            int pano_ad = 0, pano_pac = 0;
            for (int s = 0; s < 60; s++) {
                run.semente = 0x1234567u + (uint32_t)s * 7919u;
                run.lojas = (uint8_t)(s % 5); run.trocas = (uint8_t)(s % 3);
                sorteia_loja();
                pano_ad += n_adesivos_loja() > 0;
                pano_pac += pacote_de_adesivos();
            }
            CONFERE(pano_ad == 60 && pano_pac > 0, "o Saco de Pano vende adesivo em toda loja (%d) e pacotes de adesivos (%d)", pano_ad, pano_pac);
            run.bolsa = B_LIXO;
            memset(perfis[0].venceu, 0, sizeof perfis[0].venceu); memset(perfis[0].chefes, 0, sizeof perfis[0].chefes);
            perfis[0].nivel = 0;
        }
        // A run salva com ela abre igual.
        des_salva();
        {
            run_t r;
            CONFERE(des_carrega(&r) && r.bolsa == B_LIXO && r.n_col == run.n_col, "a run com o Saco de Lixo salva e abre (%d)", r.bolsa);
        }

        // As molduras dos quatro chefes: por partidas vencidas contra cada um,
        // em qualquer nivel (o Crupie 5, a Dona 7, o Barao 9, o Coringa 10),
        // contadas no perfil no fim de cada partida. A do Papai Noel tambem:
        // 10 (a partida contra ele nao soma na do Barao).
        CONFERE(MOL_VEZES[MOL_CRUPIE] == 5 && MOL_VEZES[MOL_DONA] == 7 && MOL_VEZES[MOL_BARAO] == 9 && MOL_VEZES[MOL_CORINGA] == 10
                && MOL_VEZES[MOL_NOEL] == 10 && !MOL_VEZES[MOL_NENHUMA], "as vezes de cada chefe");
        CONFERE(moldura_do_chefe(CH_CRUPIE, PERSO_CHEFE0) == MOL_CRUPIE && moldura_do_chefe(CH_DONA, PERSO_CHEFE0 + 1) == MOL_DONA
                && moldura_do_chefe(CH_BARAO, PERSO_CHEFE0 + 2) == MOL_BARAO && moldura_do_chefe(CH_CORINGA, PERSO_CORINGA) == MOL_CORINGA
                && moldura_do_chefe(CH_BARAO, PERSO_NOEL) == MOL_NOEL, "cada chefe com a sua (o Papai Noel no lugar do Barao)");
        {
            char como[160];
            moldura_como(MOL_CRUPIE, como, sizeof como);
            CONFERE(!strcmp(como, "Vença o Crupiê 5 vezes"), "como se ganha a do Crupie: %s", como);
            moldura_como(MOL_CORINGA, como, sizeof como);
            CONFERE(!strcmp(como, "Vença o Coringa 10 vezes"), "a do Coringa: %s", como);
            moldura_como(MOL_NOEL, como, sizeof como);
            CONFERE(!strcmp(como, "Vença o Papai Noel 10 vezes"), "a do Papai Noel: %s", como);
        }
        {
            no_t nc = { 0 };
            nc.tipo = NO_CHEFE; nc.perso = PERSO_CHEFE0;
            uint8_t *venceu = &perfis[0].cq_reserva[RES_VENCEU];      // o Crupie, a Dona, o Barao, o Coringa, o Papai Noel
#define FILA_MOL(...) do { static const int TV[][3] = { __VA_ARGS__ }; limpa(); \
                for (unsigned q = 0; q < sizeof TV / sizeof TV[0]; q++) { F[0].tipo[q] = (uint8_t)TV[q][0]; \
                    F[0].valor[q] = F[0].cru[q] = TV[q][1]; F[0].est[q] = (uint8_t)TV[q][2]; } \
                F[0].lancados = F[0].n = (int)(sizeof TV / sizeof TV[0]); } while (0)
            // Uma partida de n rodadas contra o no, ganha ou nao: voce leva
            // todas as rodadas, menos a perdeu_em (ele levou ou empatou - a
            // mesa chama cq_rodada igual); na correu_em, o oponente correu (a
            // rodada e sua).
#define PARTIDA_MOL(dif, salao, no, n, perdeu_em, correu_em, ganha) do { \
                run.dificuldade = (uint8_t)(dif); run.andar = (uint8_t)(salao); \
                cq_partida_comeca(); J[0].perdidas = 0; \
                for (int r_ = 0; r_ < (n); r_++) { \
                    FILA_MOL({ D_D4, 1, V_VALIDO }); F[0].total = 1; F[1].total = 0; venc_mao = r_ == (perdeu_em) ? 1 : 0; \
                    cq_rodada(r_ == (perdeu_em) ? 1 : 0, 2, r_ == (correu_em)); \
                } \
                cq_partida_fim(no, ganha); } while (0)
            n_cq_avisos = n_cq_cards = 0; mol_cards = 0;
            CONFERE(!venceu[0] && !venceu[1] && !venceu[2] && !venceu[3] && !moldura_vitorias_de(&perfis[0], MOL_CRUPIE), "comeca do zero");
            // Quatro vitorias sobre o Crupie, em niveis diferentes e perdendo
            // rodadas (a rodada de que ele correu e sua, e a partida conta igual).
            PARTIDA_MOL(1, CH_CRUPIE, &nc, 8, 3, -1, true);
            PARTIDA_MOL(4, CH_CRUPIE, &nc, 8, -1, 2, true);
            PARTIDA_MOL(N_NIVEIS, CH_CRUPIE, &nc, 8, -1, -1, true);  // (no nivel 10, levando todas: pela regra de antes ja dava - agora e so mais uma)
            PARTIDA_MOL(N_NIVEIS - 1, CH_CRUPIE, &nc, 6, 0, -1, true);
            CONFERE(venceu[0] == 4 && moldura_vitorias_de(&perfis[0], MOL_CRUPIE) == 4 && !perfis[0].cq_reserva[0] && !mol_cards,
                    "4 vitorias sobre o Crupie: nada ainda (%d, %x)", venceu[0], perfis[0].cq_reserva[0]);
            // A partida perdida nao conta; a mesa que nao e de chefe tambem nao.
            PARTIDA_MOL(N_NIVEIS, CH_CRUPIE, &nc, 8, 1, -1, false);
            CONFERE(venceu[0] == 4 && !perfis[0].cq_reserva[0], "a partida perdida para o Crupie nao conta (%d)", venceu[0]);
            no_t nn = { 0 };
            nn.tipo = NO_DIFICIL; nn.perso = PERSO_LADRAO;
            PARTIDA_MOL(N_NIVEIS, CH_CRUPIE, &nn, 8, -1, -1, true);
            CONFERE(venceu[0] == 4 && !perfis[0].cq_reserva[0], "uma mesa que nao e de chefe nao conta");
            // A partida largada no meio (a run guardada volta ao comeco dela e
            // a partida e refeita): so o fim da partida conta, uma vez.
            run.dificuldade = 2; run.andar = CH_CRUPIE;
            cq_partida_comeca();
            { FILA_MOL({ D_D4, 1, V_VALIDO }); F[0].total = 1; F[1].total = 0; venc_mao = 0; cq_rodada(0, 2, false); }
            cq_partida_comeca();                                 // (refeita, do zero)
            CONFERE(venceu[0] == 4, "a partida que nao acabou nao conta");
            // O contador e de cada chefe: a Dona vencida nao soma no do Crupie.
            nc.perso = PERSO_CHEFE0 + 1;
            PARTIDA_MOL(3, CH_DONA, &nc, 6, -1, -1, true);
            CONFERE(venceu[0] == 4 && venceu[1] == 1 && !venceu[2] && !venceu[3] && !perfis[0].cq_reserva[0], "cada chefe com a conta dele");
            // A quinta: a moldura do Crupie, com o aviso e o card.
            nc.perso = PERSO_CHEFE0;
            PARTIDA_MOL(1, CH_CRUPIE, &nc, 8, 3, -1, true);
            CONFERE(venceu[0] == 5 && perfis[0].cq_reserva[0] == 1 && moldura_ganha_de(&perfis[0], MOL_CRUPIE) && !moldura_ganha_de(&perfis[0], MOL_DONA),
                    "a 5a vitoria sobre o Crupie, no nivel 1: a moldura dele (%x)", perfis[0].cq_reserva[0]);
            CONFERE(n_cq_avisos >= 1 && cq_avisos[n_cq_avisos - 1] == MOL_AVISO + MOL_CRUPIE && (mol_cards >> MOL_CRUPIE & 1) && nov_tem_chefe(),
                    "o aviso e o card da moldura");
            CONFERE(moldura_atual() == MOL_NENHUMA, "ganha, mas nao posta sozinha");
            cq_avisos[0] = MOL_AVISO + MOL_CRUPIE; n_cq_avisos = 1; bolsa_nova = -1;
            CONFERE(cq_brilho_agora() == 0, "o aviso da moldura nao acende dado nenhum");
            dado_desenha();                              // e desenha
            n_nov = 0; n_cq_cards = 0; nov_poe_conquistas();
            CONFERE(n_nov == 1 && nov[0].k == NV_MOLDURA && nov[0].v == MOL_CRUPIE && !mol_cards, "o card da moldura (%d)", n_nov);
            CONFERE(strstr(nov_texto(0), "Você venceu o Crupiê 5 vezes") != NULL, "o card diz como foi: %s", nov_texto(0));
            PARTIDA_MOL(N_NIVEIS, CH_CRUPIE, &nc, 8, -1, -1, true);
            CONFERE(!mol_cards && venceu[0] == 6 && perfis[0].cq_reserva[0] == 1, "a 6a: conta, sem outro card");
            // A Dona na 7a, o Barao na 9a e o Coringa na 10a - nem uma antes.
            static const struct { int perso, salao, m; } CHF[3] = { { PERSO_CHEFE0 + 1, CH_DONA, MOL_DONA },
                { PERSO_CHEFE0 + 2, CH_BARAO, MOL_BARAO }, { PERSO_CORINGA, CH_CORINGA, MOL_CORINGA } };
            for (int q = 0; q < 3; q++) {
                nc.perso = (uint8_t)CHF[q].perso;
                while (venceu[CHF[q].m - MOL_CRUPIE] < MOL_VEZES[CHF[q].m] - 1) PARTIDA_MOL(1 + q, CHF[q].salao, &nc, 6, 2, -1, true);
                CONFERE(!moldura_ganha_de(&perfis[0], CHF[q].m) && moldura_vitorias_de(&perfis[0], CHF[q].m) == MOL_VEZES[CHF[q].m] - 1,
                        "%s: com %d vitorias, ainda nao", NOME_MOLDURA[CHF[q].m], MOL_VEZES[CHF[q].m] - 1);
                PARTIDA_MOL(1 + q, CHF[q].salao, &nc, 6, 2, -1, true);
                CONFERE(moldura_ganha_de(&perfis[0], CHF[q].m) && venceu[CHF[q].m - MOL_CRUPIE] == MOL_VEZES[CHF[q].m],
                        "%s: na %da vitoria", NOME_MOLDURA[CHF[q].m], MOL_VEZES[CHF[q].m]);
            }
            CONFERE(perfis[0].cq_reserva[0] == (1 | 2 | 4 | 8) && venceu[0] == 6 && venceu[1] == 7 && venceu[2] == 9 && venceu[3] == 10,
                    "as quatro dos chefes (%x)", perfis[0].cq_reserva[0]);
            // O Papai Noel: 10 vitorias sobre ele, em qualquer nivel (a partida
            // contra ele nao soma no contador do Barao; a perdida nao conta).
            nc.perso = PERSO_NOEL;
            PARTIDA_MOL(2, CH_BARAO, &nc, 6, 3, -1, false);
            CONFERE(!venceu[4] && venceu[2] == 9, "o Papai Noel: a perdida nao conta");
            while (venceu[4] < 9) PARTIDA_MOL(1 + venceu[4] % 3, CH_BARAO, &nc, 6, 2, -1, true);
            CONFERE(!moldura_ganha_de(&perfis[0], MOL_NOEL) && venceu[2] == 9 && moldura_vitorias_de(&perfis[0], MOL_NOEL) == 9,
                    "o Papai Noel com 9 vitorias: nada, e o Barao nao soma (%d)", venceu[2]);
            PARTIDA_MOL(1, CH_BARAO, &nc, 6, 2, -1, true);
            CONFERE(perfis[0].cq_reserva[0] == MOL_TODAS && venceu[4] == 10 && venceu[2] == 9,
                    "o Papai Noel na 10a vitoria: as cinco (%x)", perfis[0].cq_reserva[0]);
            // O contador para no 255.
            nc.perso = PERSO_CHEFE0; venceu[0] = 254;
            PARTIDA_MOL(1, CH_CRUPIE, &nc, 4, -1, -1, true);
            PARTIDA_MOL(1, CH_CRUPIE, &nc, 4, -1, -1, true);
            PARTIDA_MOL(1, CH_CRUPIE, &nc, 4, -1, -1, true);
            CONFERE(venceu[0] == 255 && venceu[1] == 7 && venceu[4] == 10 && !perfis[0].cq_reserva[RES_VENCEU + 5], "o contador para no 255 (%d)", venceu[0]);
            // A moldura ganha pela regra de antes (sem as vitorias contadas) continua ganha.
            memset(venceu, 0, 5);
            CONFERE(perfis[0].cq_reserva[0] == MOL_TODAS && moldura_ganha_de(&perfis[0], MOL_BARAO), "a ja ganha continua ganha, com o contador no zero");
#undef PARTIDA_MOL
#undef FILA_MOL
            // A partida de verdade: des_resultado conta uma vez, e a run fica
            // guardada ja vencida (continuar nao joga a mesma mesa de novo).
            perfis[0].cq_reserva[0] = 0;
            {
                int dif_antes = des_dif;
                run_t run_antes = run;
                des_dif = 1; des_bolsa = B_PANO; des_nova_run(); amuleto_escolhido(0);
                run.andar = CH_CRUPIE; gera_andar(); run.passo = (uint8_t)(mesas_do_salao() - 1);
                CONFERE(run.no[run.passo].tipo == NO_CHEFE, "a ultima mesa do salao: o chefe");
                des_comeca_partida();
                CONFERE(venceu[0] == 0, "a partida comecada nao conta");
                venc_partida = 0; des_resultado();
                run_t r;
                CONFERE(venceu[0] == 1 && des_carrega(&r) && r.estado == R_VENCEU, "a partida vencida: uma vitoria, e a run guardada ja vencida (%d)", venceu[0]);
                des_comeca_partida(); venc_partida = 1; des_resultado();
                CONFERE(venceu[0] == 1, "a perdida, na mesa de verdade: nao conta");
                des_dif = dif_antes;
                run = run_antes;
            }
            memset(venceu, 0, 5); venceu[0] = 3; venceu[3] = 200;
            perfis[0].cq_reserva[0] = MOL_TODAS;
            modo = M_DESAFIO; perfil_atual = 0;
            mol_cards = 0; n_cq_avisos = n_cq_cards = 0; bolsa_nova = -1;
        }
        // A escolha, na tela de Estilo: a quarta linha; so as abertas aparecem
        // (e so por elas as setas passam), com a conta "x de X".
        perfis[0].cq_reserva[0] = 1u << (MOL_DONA - 1);
        estilo_abre(0);
        CONFERE(fase == F_ESTILO && es_foco / ES_LIN == 0 && es_foco % ES_LIN == estilo_feltro, "a tela de Estilo abre no feltro em uso");
        {
            uint8_t ab[ES_LIN];
            int n = es_abertas(ES_MOLDURA, ab);
            CONFERE(n == 2 && ab[0] == MOL_NENHUMA && ab[1] == MOL_DONA, "a fila da moldura: nenhuma e a da Dona (%d)", n);
            for (int lin = 0; lin < ES_LINHAS; lin++) {
                n = es_abertas(lin, ab);
                bool so_abertas = n >= 1 && n <= ES_N[lin] && es_lugar(ab, n, es_em_uso(lin), -1) >= 0;
                for (int i = 0; i < n; i++) so_abertas = so_abertas && es_aberto(lin, ab[i]) && (i == 0 || ab[i] > ab[i - 1]);
                int abertas = 0;
                for (int k = 0; k < ES_N[lin]; k++) abertas += es_aberto(lin, k);
                CONFERE(so_abertas && n == abertas && ES_N[lin] <= ES_LIN, "linha %d: so as abertas, na ordem, com a em uso (%d de %d)", lin, n, ES_N[lin]);
            }
            // O que so abre na epoca fica de fora quando nao e a epoca.
            bool nat = natal, rev = reveillon;
            natal = false; reveillon = false;
            n = es_abertas(0, ab);
            CONFERE(es_lugar(ab, n, FT_NATAL, -1) < 0 && es_lugar(ab, n, FT_VERDE, -1) == 0, "fora da epoca, o feltro de Natal nao aparece");
            natal = true;
            n = es_abertas(0, ab);
            CONFERE(es_lugar(ab, n, FT_NATAL, -1) >= 0, "na epoca, aparece");
            natal = nat; reveillon = rev;
        }
        estilo_tecla(KEY_UP);
        CONFERE(es_foco / ES_LIN == ES_MOLDURA && moldura_ganha_de(&perfis[0], es_foco % ES_LIN), "para cima, da primeira linha: a da moldura, numa aberta (%d)", es_foco);
        es_foco = ES_MOLDURA * ES_LIN;
        estilo_tecla(KEY_RIGHT);
        CONFERE(es_foco % ES_LIN == MOL_DONA && moldura_atual() == MOL_DONA && perfis[0].cq_reserva[1] == MOL_DONA,
                "para a direita: pula as fechadas, a da Dona em uso (%d)", es_foco % ES_LIN);
        dado_desenha();
        estilo_tecla(KEY_RIGHT);
        CONFERE(es_foco % ES_LIN == MOL_NENHUMA && moldura_atual() == MOL_NENHUMA, "de novo: da a volta, nenhuma");
        estilo_tecla(KEY_LEFT);
        CONFERE(es_foco % ES_LIN == MOL_DONA && moldura_atual() == MOL_DONA, "para a esquerda: a volta ao contrario, a da Dona");
        es_foco = ES_MOLDURA * ES_LIN + MOL_NOEL; estilo_tecla('u');      // um clique numa fechada (nao ha onde clicar: nem assim)
        CONFERE(moldura_atual() == MOL_DONA, "a fechada nao entra");
        dado_desenha();
        estilo_tecla(KEY_DOWN);
        CONFERE(es_foco / ES_LIN == 0 && es_aberto(0, es_foco % ES_LIN), "para baixo, da ultima linha: volta ao feltro, numa aberta");
        // Cada linha, de ponta a ponta com as setas: so para em abertas, e
        // volta ao comeco; para cima e para baixo, sempre numa aberta.
        for (int lin = 0; lin < ES_LINHAS; lin++) {
            uint8_t ab[ES_LIN];
            int n = es_abertas(lin, ab);
            es_foco = lin * ES_LIN + ab[0];
            bool certo = true;
            for (int i = 1; i <= n; i++) {
                estilo_tecla(KEY_RIGHT);
                certo = certo && es_foco == lin * ES_LIN + ab[i % n] && es_em_uso(lin) == ab[i % n];
            }
            estilo_tecla(KEY_LEFT);
            certo = certo && es_foco == lin * ES_LIN + ab[n - 1];
            dado_desenha();
            estilo_tecla(KEY_DOWN);
            certo = certo && es_foco / ES_LIN == (lin + 1) % ES_LINHAS && es_aberto(es_foco / ES_LIN, es_foco % ES_LIN);
            CONFERE(certo, "linha %d: as setas so passam pelas abertas (%d)", lin, n);
            es_foco = lin * ES_LIN + ab[0]; estilo_tecla('u');
        }
        moldura_usa(0, MOL_DONA);
        // Guardada no PER9 de sempre, do mesmo tamanho, e lida igual; a que
        // nao foi ganha (um arquivo mexido) nao vale.
        {
            static char b[16 + 2 * sizeof(perfil_9_t[N_PERFIS])];
            int nb = salva_le("perfis", b, sizeof b);
            CONFERE(!memcmp(b, "PER9", 4) && nb == 5 + (int)(2 * sizeof(perfil_9_t[N_PERFIS])), "com a moldura: PER9, do mesmo tamanho (%d)", nb);
            perfil_t copia = perfis[0];
            memset(perfis, 0, sizeof perfis); perfis_lidos = false; perfis_le();
            CONFERE(!memcmp(&copia, &perfis[0], PERFIL_9_USADO) && moldura_atual() == MOL_DONA && cq_aberta(CQ_EPIDEMIA), "lido igual: a moldura e a Epidemia");
            CONFERE(perfis[0].cq_reserva[RES_VENCEU] == 3 && perfis[0].cq_reserva[RES_VENCEU + 1] == 0 && perfis[0].cq_reserva[RES_VENCEU + 3] == 200
                    && moldura_vitorias_de(&perfis[0], MOL_CORINGA) == 200, "e as vitorias contra cada chefe (%d, %d)",
                    perfis[0].cq_reserva[RES_VENCEU], perfis[0].cq_reserva[RES_VENCEU + 3]);
            perfis[0].cq_reserva[1] = MOL_CORINGA;
            CONFERE(moldura_atual() == MOL_NENHUMA, "a moldura que nao foi ganha nao vale");
            perfis[0].cq_reserva[1] = 77;
            CONFERE(moldura_atual() == MOL_NENHUMA && moldura_de(1) == MOL_NENHUMA && moldura_de(-1) == MOL_NENHUMA, "nem um numero de fora");
            perfis[0].cq_reserva[1] = MOL_DONA;
        }
        // Onde aparece: so no retrato do perfil. Na mesa do Desafiante, a sua
        // faixa; com dois na mesa, a de cada perfil (o visitante, nenhuma).
        modo = M_DESAFIO;
        CONFERE(moldura_da_faixa(0) == MOL_DONA && moldura_da_faixa(1) == MOL_NENHUMA, "Desafiante: a sua faixa com a moldura, a do oponente sem");
        snprintf(perfis[1].nome, sizeof perfis[1].nome, "DOIS");
        modo = M_DOIS; dois_perfil[0] = -1; dois_perfil[1] = 0;
        CONFERE(moldura_da_faixa(0) == MOL_NENHUMA && moldura_da_faixa(1) == MOL_DONA, "dois na mesa: o visitante sem, o perfil com a dele");
        dois_perfil[0] = 1;
        CONFERE(moldura_da_faixa(0) == MOL_NENHUMA, "o perfil que nao escolheu moldura: a de sempre");
        modo = M_UM;
        CONFERE(moldura_da_faixa(0) == MOL_NENHUMA, "fora do Desafiante e dos dois na mesa: nenhuma");
        // Todas desenham, em todos os tamanhos, sem sair da tela.
        for (int m = 0; m < MOL_N; m++)
            for (int e = 1; e <= 3; e++) {
                moldura_amostra(m, 4, 4, e, AV_ET, e == 2);
                moldura_amostra(m, GFX_W - 4, GFX_H - 4, e, -1, false);
                moldura_fio(m, GFX_W - 6, 2, RT_W + 2, RT_H + 2);
            }
        dois_perfil[0] = dois_perfil[1] = -1;
        memset(&perfis[1], 0, sizeof perfis[1]);
        modo = modo_antes;
        salva_limpa_tudo();
        perfil_atual = -1; perfis_lidos = false;
    }

    // ---- As bolsas do comeco: os dados, a regra de cada uma e o que abre ----
    {
        int modo_antes = modo;
        salva_limpa_tudo();
        memset(perfis, 0, sizeof perfis);
        snprintf(perfis[0].nome, sizeof perfis[0].nome, "B");
        perfil_atual = 0; perfis_lidos = true;
        des_dif = 0;
        // Fechada: a run comeca com o Saco de Pano. O Copo abre com o
        // Crupie vencido e os Fosforos com uma run vencida, ja de antes.
        des_bolsa = B_LAPIS; des_nova_run();
        CONFERE(run.bolsa == B_PANO && run.n_col == 13, "bolsa fechada: o Saco de Pano (%d)", run.bolsa);
        CONFERE(bolsa_aberta(B_PANO) && !bolsa_aberta(B_COPO) && !bolsa_aberta(B_FOSFORO), "so o Saco de Pano aberto");
        perfis[0].marcos = 1;
        CONFERE(bolsa_aberta(B_COPO), "o Crupie vencido abre o Copo");
        perfis[0].marcos = 0; perfis[0].venceu[3] = 1;
        CONFERE(bolsa_aberta(B_FOSFORO), "uma run vencida abre os Fosforos");
        perfis[0].venceu[3] = 0;
        CONFERE(perfis[0].bolsa_ult == B_PANO, "a ultima escolhida: %d", perfis[0].bolsa_ult);
        // So o Saco de Pano aberto: a escolha nem abre, a run comeca com ele.
        {
            int runs = perfis[0].runs;
            des_bolsa = B_LAPIS; fase = F_RDIFIC;
            abre_bolsas();
            CONFERE(fase == F_RAMULETO && perfis[0].runs == runs + 1 && run.bolsa == B_PANO,
                    "so o Pano: a run comeca sem a escolha (fase %d, bolsa %d)", fase, run.bolsa);
        }
        // A vitrine: as abertas primeiro e as fechadas no fim; as setas param
        // nas pontas; o clique numa ficha do lado (ou num pontinho) e os
        // numeros vao pelo lugar na fila.
        perfis[0].bolsas = (1u << B_COPO) | (1u << B_PRESENTE);
        perfis[0].bolsas_vistas = perfis[0].bolsas;
        abre_bolsas();
        CONFERE(fase == F_RBOLSAS && bs_cur == B_PANO && bs_ordem[0] == B_PANO && bs_ordem[1] == B_COPO
                && bs_ordem[2] == B_PRESENTE && bs_ordem[3] == B_LATA && bs_ordem[B_N - 1] == B_LIXO,
                "vitrine: abertas primeiro (%d %d %d %d ... %d)", bs_ordem[0], bs_ordem[1], bs_ordem[2], bs_ordem[3], bs_ordem[B_N - 1]);
        bs_tecla(KEY_LEFT, -1);
        CONFERE(bs_cur == B_PANO, "vitrine: a seta para na primeira (%d)", bs_cur);
        bs_tecla(KEY_RIGHT, 1); bs_tecla(KEY_RIGHT, 1);
        CONFERE(bs_cur == B_PRESENTE, "vitrine: duas para a direita, a Sacola de Presente (%d)", bs_cur);
        bs_tecla(TECLA_BS_VAI + 3, 0);
        CONFERE(bs_cur == B_LATA && bs_fechada(B_LATA), "vitrine: o clique vai ate a quarta, fechada (%d)", bs_cur);
        bs_tecla('2', 0);
        CONFERE(bs_cur == B_COPO, "vitrine: o 2 e a segunda da fila (%d)", bs_cur);
        for (int i = 0; i < B_N + 2; i++) bs_tecla(KEY_RIGHT, 1);
        CONFERE(bs_cur == B_LIXO, "vitrine: a seta para na ultima (%d)", bs_cur);
        // A trancada nao se escolhe: o ENTER (o A do controle, o clique, o toque)
        // so faz a placa do "para abrir" tremer e piscar, e a run nao comeca.
        {
            int runs = perfis[0].runs;
            t_fase = 99; bs_caiu = (1u << (2 * BS_LADO + 1)) - 1;
            bs_tecla(KEY_ENTER, 0);
            CONFERE(fase == F_RBOLSAS && t_bs_nega == 0 && t_bs_clique < 0 && perfis[0].runs == runs,
                    "bolsa trancada: o ENTER so sacode a placa (fase %d, nega %.2f)", fase, t_bs_nega);
            dado_desenha();                                   // a placa, tremendo
            gfx_letra_maior(true); dado_desenha(); gfx_letra_maior(false);
            for (int i = 0; i < 60; i++) bolsas_passo(1 / 60.0f);
            CONFERE(t_bs_nega < 0, "bolsa trancada: a placa para de tremer (%.2f)", t_bs_nega);
        }
        perfis[0].bolsas_vistas = 0;
        perfis[0].bolsas = 0xFF;
        // Copo de Couro: sem os D2, com um D8 e o Viciado; compra 6.
        des_bolsa = B_COPO; des_nova_run(); amuleto_escolhido(0); run_poe_amuletos(0); des_comeca_partida();   // sem amuleto: a mao e so a da bolsa
        int d2 = 0, d8 = 0, vic = 0;
        for (int i = 0; i < run.n_col; i++) { d2 += run.col[i].tipo == D_D2; d8 += run.col[i].tipo == D_D8; vic += run.col[i].tipo == D_VICIADO; }
        CONFERE(run.bolsa == B_COPO && run.n_col == 12 && !d2 && d8 == 1 && vic == 1 && tam_mao(0) == 6 && J[0].n_mao == 6,
                "Copo: %d dados, mao %d", run.n_col, J[0].n_mao);
        CONFERE(perfis[0].bolsa_ult == B_COPO, "a ultima escolhida, o Copo: %d", perfis[0].bolsa_ult);
        // Lata de Biscoito: o Adesivado (ja com 3 adesivos) no lugar do Par, a
        // vitrine com 1 e o adesivo 1 mais barato.
        des_bolsa = B_LATA; des_nova_run();
        int ad = 0, adesivado = 0, par = 0;
        for (int i = 0; i < run.n_col; i++) {
            ad += ad_quantos(&run.col[i]);
            adesivado += run.col[i].tipo == D_ADESIVADO; par += run.col[i].tipo == D_PAR;
        }
        run.dois_adesivos = 0;
        CONFERE(adesivado == 1 && !par && ad == 3 && run.n_col == 13 && n_vitrine() == 1
                && preco_adesivo(AD_LOBO) == ADESIVO[AD_LOBO].preco - 1,
                "Lata: %d Adesivado, %d adesivos, vitrine %d, Lobo %d", adesivado, ad, n_vitrine(), preco_adesivo(AD_LOBO));
        run.dois_adesivos = 1;
        CONFERE(n_vitrine() == 0 && n_adesivos_loja() == 2 && lj_item_pacote() == 2, "Lata na loja de dois adesivos: %d dados",
                n_vitrine());
        run.dois_adesivos = 0;
        run.pacote = PAC_ADESIVOS;
        int pac_ad = preco_pacote();
        run.pacote = PN_PRATA;
        CONFERE(pac_ad == PRECO_PAC_ADESIVOS - 1 && preco_pacote() == PRECO_NIVEL[PN_PRATA], "Lata: pacote de adesivos %d, de dados %d",
                pac_ad, preco_pacote());
        run_poe_amuleto(A_CARTOLA);
        CONFERE(n_vitrine() == 2, "Lata com a Cartola: %d", n_vitrine());
        // Porquinho: vem com Riqueza, Pobreza e Agiota; a mesa paga 1 a menos e
        // poe 2 nele; quebrar leva tudo.
        des_bolsa = B_PORCO; des_nova_run(); amuleto_escolhido(0);
        {
            int fi = 0, co = 0, ag = 0;
            for (int i = 0; i < run.n_col; i++) {
                fi += run.col[i].tipo == D_FICHAS; co += run.col[i].tipo == D_COBRADOR; ag += run.col[i].tipo == D_AGIOTA;
            }
            CONFERE(fi == 1 && co == 1 && ag == 1 && run.n_col == 15, "Porquinho: %d Riqueza, %d Pobreza, %d Agiota, %d dados",
                    fi, co, ag, run.n_col);
        }
        loja_sai();
        des_comeca_partida();
        int m = run.moedas;
        venc_partida = 0; des_resultado();
        CONFERE(run.ganho == moedas_mesa(0) - 1 && run.porco == PORCO_GUARDA && run.moedas == m + saque_total(),
                "Porquinho: mesa %d, porco %d", run.ganho, run.porco);
        m = run.moedas;
        porco_quebra();
        CONFERE(run.moedas == m + PORCO_GUARDA && !run.porco && run.porco_quebrou && !porco_inteiro(), "Porquinho quebrado: %d", run.moedas - m);
        porco_quebra();
        CONFERE(run.moedas == m + PORCO_GUARDA, "o Porquinho so quebra uma vez");
        // Saco de Sementes: -1 nas rodadas 1 e 2, +1 nas duas ultimas; vem com a Semente e o Par, e uma Moeda so.
        des_bolsa = B_SEMENTES; des_nova_run(); amuleto_escolhido(0); des_comeca_partida();
        int sb[9];
        for (int r = 1; r <= 8; r++) { rodada = r; sb[r] = sementes_bonus(0); }
        int sem = 0, trevo = 0, s_par = 0, s_d8 = 0, s_d2 = 0;
        for (int i = 0; i < run.n_col; i++) {
            sem += run.col[i].tipo == D_SEMENTE; trevo += run.col[i].tipo == D_TREVO; s_par += run.col[i].tipo == D_PAR;
            s_d8 += run.col[i].tipo == D_D8; s_d2 += run.col[i].tipo == D_D2;
        }
        CONFERE(sb[1] == -1 && sb[2] == -1 && sb[3] == 0 && sb[6] == 0 && sb[7] == 1 && sb[8] == 1 && !sementes_bonus(1),
                "Sementes: %d %d %d %d %d", sb[1], sb[2], sb[3], sb[7], sb[8]);
        CONFERE(sem == 1 && !trevo && s_par == 1 && !s_d8 && s_d2 == 1 && run.n_col == 13,
                "Sementes: %d Semente, %d Trevo, %d Par, %d D8, %d Moeda, %d dados", sem, trevo, s_par, s_d8, s_d2, run.n_col);
        rodada = 1;
        limpa(); joga(0, D_D6, 4);
        CONFERE(F[0].pontos == 3, "Sementes na rodada 1: o 4 pontua %d", F[0].pontos);
        // Estojo de Lapis: 5 na sequencia (4 com o Contrato Sujo), a rodada comeca com -2, e vem a Moeda sorte.
        des_bolsa = B_LAPIS; des_nova_run(); amuleto_escolhido(0); des_comeca_partida();
        int sorte = 0;
        for (int i = 0; i < run.n_col; i++) sorte += run.col[i].tipo == D_SORTE;
        CONFERE(max_fila(0) == 5 && max_fila(1) == 4 && LAPIS_PENA == 2 && sorte == 1, "Lapis: fila de %d", max_fila(0));
        limpa();
        for (int k = 0; k < 5; k++) joga(0, D_D6, k + 1);
        desfecho_t d;
        calcula_desfecho(&d, false);
        CONFERE(F[0].lancados == 5 && d.total[0] == 15 - LAPIS_PENA && F[0].pontos == 15 - LAPIS_PENA,
                "Lapis: 1+2+3+4+5 - 3 = %d (%d)", d.total[0], F[0].pontos);
        limpa(); joga(0, D_D6, 3);
        primeiro = 0;
        CONFERE(!zerou_de_vez(0), "Lapis: 3 - 3 nao conta como zerar");
        bis_fila[0] = 1;                     // o Estojo com o Bis: 6 na sequencia, e os lugares mais juntos
        CONFERE(max_fila(0) == 6 && N_FILA >= 6 && slot_x(5) == 202 + 52 * 5, "Lapis com o Bis: fila de %d", max_fila(0));
        bis_fila[0] = 0;
        run_poe_amuleto(A_CONTRATO); amul[0] = run_amuletos();
        CONFERE(max_fila(0) == 4, "Lapis com o Contrato Sujo: %d", max_fila(0));
        // Bauzinho: escolhe 2 dos 3 do comeco, e cabem 4.
        des_bolsa = B_BAU; des_nova_run();
        CONFERE(am_lugares() == 4 && fase == F_RAMULETO, "Bauzinho: %d lugares", am_lugares());
        amuleto_escolhido(1);
        CONFERE(fase == F_RAMULETO && am_conta(run_amuletos()) == 1 && run.am_oferta[1] == 0xFF
                && run.am_oferta[0] < A_N && run.am_oferta[2] < A_N, "Bauzinho: o segundo, dos dois que sobraram");
        amuleto_escolhido(2);
        CONFERE(fase == F_RLOJA && am_conta(run_amuletos()) == 2, "Bauzinho: 2 amuletos (%d)", am_conta(run_amuletos()));
        {
            int d8 = 0, d12 = 0, fv = 0;
            for (int i = 0; i < run.n_col; i++) {
                d8 += run.col[i].tipo == D_D8; d12 += run.col[i].tipo == D_D12; fv += run.col[i].tipo == D_FICHA_VELHA;
            }
            CONFERE(d8 == 1 && !d12 && fv == 1 && run.n_col == 14, "Bauzinho: vem com um D8 e a Ficha Velha (%d D8, %d D12, %d Ficha Velha)",
                    d8, d12, fv);
        }
        // Caixa de Fosforos: 45 fichas e a mao dele a vista.
        des_bolsa = B_FOSFORO; des_nova_run(); amuleto_escolhido(0); des_comeca_partida();
        CONFERE(J[0].fichas + ante_da(1) == DES_FICHAS - FOSFORO_FICHAS && fosf_n == J[1].n_mao && fosf_n > 0,
                "Fosforos: %d fichas, ve %d de %d", J[0].fichas, fosf_n, J[1].n_mao);
        {   // e os dois Quebrados, com o 4 e o 6 gravados
            int q4 = 0, q6 = 0;
            for (int i = 0; i < run.n_col; i++) {
                q4 += run.col[i].tipo == D_QUEBRADO && run.col[i].fixo == 4;
                q6 += run.col[i].tipo == D_QUEBRADO && run.col[i].fixo == 6;
            }
            CONFERE(q4 == 1 && q6 == 1 && run.n_col == 15, "Fosforos: Quebrados 4 (%d) e 6 (%d), %d dados", q4, q6, run.n_col);
        }
        // As bolsas da loja: a Carteira, a Caixa de Ferramentas, a Caixa de
        // Papelao, a Sacola de Feira, a Maleta do Apostador e a Sacola de Presente.
        perfis[0].bolsas = BOLSAS_TODAS;
        {   // Carteira: comeca com 4 moedas a menos (nunca abaixo de zero), com a
            // Moeda sorte e a Pobreza; o chefe paga 10 a mais.
            int dif_antes = des_dif;
            des_dif = 2; des_bolsa = B_CARTEIRA; des_nova_run();
            CONFERE(run.moedas == moedas_iniciais(2) - CARTEIRA_MENOS, "Carteira no nivel 2: %d moedas (de %d)", run.moedas,
                    moedas_iniciais(2));
            des_dif = dif_antes; des_bolsa = B_CARTEIRA; des_nova_run();
            int sorte = 0, cob = 0;
            for (int i = 0; i < run.n_col; i++) { sorte += run.col[i].tipo == D_SORTE; cob += run.col[i].tipo == D_COBRADOR; }
            CONFERE(run.bolsa == B_CARTEIRA && run.moedas == (moedas_iniciais(des_dif) > CARTEIRA_MENOS ? moedas_iniciais(des_dif) - CARTEIRA_MENOS : 0)
                    && fase == F_RAMULETO && sorte == 1 && cob == 1 && run.n_col == 14,
                    "Carteira: %d moedas, %d dados", run.moedas, run.n_col);
            amuleto_escolhido(0);
            run.andar = 0; gera_andar(); run.passo = 0;
            des_comeca_partida(); venc_partida = 0; des_resultado();
            CONFERE(!run.bolsa_ganho && run.ganho == moedas_mesa(0), "Carteira: a mesa comum paga o de sempre (%d a mais)", run.bolsa_ganho);
            run.passo = (uint8_t)(mesas_do_salao() - 1);
            int m = run.moedas;
            des_comeca_partida(); venc_partida = 0; des_resultado();
            CONFERE(run.bolsa_ganho == CARTEIRA_CHEFE && run.ganho == moedas_mesa(run.passo) && run.moedas == m + saque_total()
                    && saque_total() >= moedas_mesa(run.passo) + CARTEIRA_CHEFE, "Carteira: o chefe paga %d a mais", run.bolsa_ganho);
        }
        {   // Caixa de Ferramentas: 20 dados; um tirado de graca por loja (sem
            // subir o preco dos outros); cada mesa paga 1 a menos.
            des_bolsa = B_FERRAMENTAS; des_nova_run(); amuleto_escolhido(0);
            int fe = 0, so = 0, se = 0, ca = 0;
            for (int i = 0; i < run.n_col; i++) {
                fe += run.col[i].tipo == D_FERREIRO; so += run.col[i].tipo == D_SOLITARIO;
                se += run.col[i].tipo == D_SEGURANCA; ca += run.col[i].tipo == D_CALIBRE;
            }
            CONFERE(run.n_col == 20 && fe == 1 && so == 1 && se == 1 && ca == 1 && run.estado == R_LOJA_INI && preco_remove() == 0,
                    "Ferramentas: %d dados, tirar custa %d", run.n_col, preco_remove());
            run.moedas = 10;
            lj_tira_i = 0; lj_tira_confirma();
            CONFERE(run.n_col == 19 && run.moedas == 10 && run.tirou_gratis && !run.remocoes && run.tirados == 1
                    && preco_remove() == preco_ajusta(3), "Ferramentas: o de graca (%d moedas, o proximo custa %d)", run.moedas, preco_remove());
            lj_tira_i = 0; lj_tira_confirma();
            CONFERE(run.n_col == 18 && run.moedas == 10 - preco_ajusta(3) && run.remocoes == 1 && run.tirados == 2,
                    "Ferramentas: o segundo e pago (%d moedas)", run.moedas);
            monta_loja_run();
            CONFERE(preco_remove() == 0, "Ferramentas: a loja seguinte tem outro de graca");
            run.andar = 0; gera_andar(); run.passo = 0;
            des_comeca_partida(); venc_partida = 0; des_resultado();
            CONFERE(run.ganho == moedas_mesa(0) - 1 && !run.bolsa_ganho, "Ferramentas: a mesa paga %d (de %d)", run.ganho, moedas_mesa(0));
        }
        {   // Caixa de Papelao: o pacote com 4 cartas, todas diferentes, e
            // nenhum adesivo avulso na loja.
            des_bolsa = B_PAPELAO; des_nova_run(); amuleto_escolhido(0);
            int co = 0, oc = 0;
            for (int i = 0; i < run.n_col; i++) { co += run.col[i].tipo == D_COLECIONADOR; oc += run.col[i].tipo == D_OCULTO; }
            CONFERE(co == 1 && oc == 1 && run.n_col == 14 && pac_n() == 4 && !n_adesivos_loja() && run.adesivo == AD_NADA
                    && lj_n_cartoes() == n_vitrine() + 1 && n_vitrine() == 2, "Papelao: %d dados, pacote de %d, %d adesivos, %d dados a venda",
                    run.n_col, pac_n(), n_adesivos_loja(), n_vitrine());
            bool distintos = true, de_dados = false;
            for (int k = 0; k < 24; k++) {
                monta_loja_run();
                for (int i = 0; i < 4; i++)
                    for (int j2 = 0; j2 < i; j2++)
                        distintos &= pacote_de_adesivos() ? pac_carta_p(i)->ad[0] && pac_carta_p(i)->ad[0] != pac_carta_p(j2)->ad[0]
                                                          : pac_carta_p(i)->tipo != pac_carta_p(j2)->tipo;
                if (!pacote_de_adesivos()) { de_dados = true; break; }
            }
            CONFERE(distintos && de_dados, "Papelao: as 4 cartas do pacote sao diferentes");
            run.moedas = 50;
            run.pac_estado = PAC_VENDA;
            loja_pacote();
            int n0 = run.n_col;
            pacote_escolhe(3);                           // a quarta carta, a que fica no fim da run
            CONFERE(run.pacotes == 1 && run.n_col == n0 + 1 && run.col[run.n_col - 1].tipo == run.pac_op_mais[0].tipo
                    && run.pac_estado == PAC_USADO, "Papelao: leva a quarta carta");
            lj_pac = false; t_pac_fim = 0;
        }
        {   // Sacola de Feira: sem pacote; a primeira troca de cada loja de graca.
            des_bolsa = B_FEIRA; des_nova_run(); amuleto_escolhido(0);
            int fa = 0;
            for (int i = 0; i < run.n_col; i++) fa += run.col[i].tipo == D_FARTURA;
            CONFERE(fa == 1 && run.n_col == 13 && !tem_pacote() && !n_pacote_loja() && lj_n_cartoes() == n_vitrine() + n_adesivos_loja()
                    && lj_item_troca() == lj_item_pacote() && preco_troca() == 0, "Feira: %d dados, pacote %d, trocar custa %d",
                    run.n_col, run.pacote, preco_troca());
            run.moedas = 10;
            loja_troca();
            CONFERE(run.moedas == 10 && run.trocas == 1 && !tem_pacote() && preco_troca() == preco_ajusta(1),
                    "Feira: a troca de graca (%d moedas, a proxima custa %d)", run.moedas, preco_troca());
            loja_troca();
            CONFERE(run.moedas == 10 - preco_ajusta(1) && run.trocas == 2, "Feira: a segunda paga (%d moedas)", run.moedas);
            monta_loja_run();
            CONFERE(preco_troca() == 0, "Feira: a loja seguinte troca de graca de novo");
        }
        {   // Maleta do Apostador: 45 fichas; cada mesa paga 2 a mais; o
            // Jackpot, o Vidro, o Carrasco e o Trevo.
            des_bolsa = B_MALETA; des_nova_run(); amuleto_escolhido(0);
            int jk = 0, vi = 0, ca = 0, tr = 0;
            for (int i = 0; i < run.n_col; i++) {
                jk += run.col[i].tipo == D_JACKPOT; vi += run.col[i].tipo == D_VIDRO;
                ca += run.col[i].tipo == D_CARRASCO; tr += run.col[i].tipo == D_TREVO;
            }
            CONFERE(jk == 1 && vi == 1 && ca == 1 && tr == 1 && run.n_col == 16, "Maleta: %d dados", run.n_col);
            run.andar = 0; gera_andar(); run.passo = 0;
            des_comeca_partida();
            CONFERE(J[0].fichas + ante_da(1) == DES_FICHAS + (tem_am(0, A_RESERVA) ? 10 : 0) - FOSFORO_FICHAS,
                    "Maleta: %d fichas", J[0].fichas + ante_da(1));
            venc_partida = 0; des_resultado();
            CONFERE(run.bolsa_ganho == MALETA_MESA && run.ganho == moedas_mesa(0), "Maleta: a mesa paga %d a mais", run.bolsa_ganho);
        }
        {   // Sacola de Presente: sem amuleto, direto a loja da entrada; 3
            // Presentes; o chefe (o que nao fecha a run) deixa um dado raro.
            des_bolsa = B_PRESENTE; des_nova_run();
            int pr = 0;
            for (int i = 0; i < run.n_col; i++) pr += run.col[i].tipo == D_PRESENTE;
            CONFERE(fase == F_RLOJA && run.estado == R_LOJA_INI && !run_amuletos() && pr == 3 && run.n_col == 15,
                    "Presente: fase %d, %d amuletos, %d Presentes", fase, am_conta(run_amuletos()), pr);
            run.andar = 0; gera_andar(); run.passo = (uint8_t)(mesas_do_salao() - 1);
            des_comeca_partida();
            int n0 = run.n_col;
            venc_partida = 0; des_resultado();
            int t = run.col[run.n_col - 1].tipo;
            CONFERE(run.n_col == n0 + 1 && des_presente == t && do_presente_do_chefe(t),
                    "Presente: o chefe deixou %s", TIPO[t].nome);
            run.passo = 0;
            des_comeca_partida();
            n0 = run.n_col;
            venc_partida = 0; des_resultado();
            CONFERE(run.n_col == n0 && des_presente < 0, "Presente: a mesa comum nao deixa nada");
        }
        {   // O D20 nao se vende (nem a vitrine nem os pacotes o trazem); sai
            // do Presente e do dado que a Sacola de Presente ganha do chefe.
            perfil_t *pf = &perfis[perfil_atual >= 0 ? perfil_atual : 0];
            uint8_t marcos0 = pf->marcos;
            pf->marcos |= 1;                             // o Crupie vencido: o D20 aberto
            bool viu = false;
            for (int i = 0; i < 3000 && !viu; i++) viu = sorteia_vitrine(peso_do_salao()) == D_D20;
            peca_t pac[3];
            for (int i = 0; i < 400 && !viu; i++) { pac[0] = sorteia_do_nivel(i % PN_N, pac, 0); viu = pac[0].tipo == D_D20; }
            CONFERE(dado_liberado(D_D20) && !no_pacote(D_D20) && do_presente_do_chefe(D_D20) && !viu,
                    "D20 fora da loja e dos pacotes, mas no presente do chefe");
            char cl[32];
            classe(D_D20, cl, sizeof cl);
            CONFERE(strcmp(cl, "especial") == 0, "D20 na colecao: \"%s\"", cl);
            pf->marcos = marcos0;
        }
        // O que abre cada uma: adesivos, amuletos, a loja com 12, a virada,
        // as rodadas cheias.
        perfis[0].bolsas = 0;
        bolsa_nova = -1;
        des_bolsa = B_PANO; des_nova_run(); amuleto_escolhido(0);
        for (int i = 0; i < 3; i++) ad_cola(&run.col[i], 1, AD_LOBO);
        des_salva();
        CONFERE(bolsa_aberta(B_LATA) && bolsa_nova == B_LATA, "3 adesivos abrem a Lata");
        run.moedas = PORCO_ABRE; loja_sai();
        CONFERE(bolsa_aberta(B_PORCO), "sair da loja com 12 abre o Porquinho");
        for (int a = 0; a < AM_LUGARES; a++) run_poe_amuleto(a);
        des_salva();
        CONFERE(bolsa_aberta(B_BAU), "5 amuletos abrem o Bauzinho");
        des_comeca_partida();
        des_rod_cheias = LAPIS_ABRE - 1;
        limpa(); for (int k = 0; k < 4; k++) joga(0, D_D6, k + 1);
        des_rodada_vencida(0);
        CONFERE(bolsa_aberta(B_LAPIS), "rodadas cheias abrem o Estojo de Lapis");
        des_atras7 = true; venc_partida = 0; des_resultado();
        CONFERE(bolsa_aberta(B_SEMENTES), "a virada abre o Saco de Sementes");
        // As da loja: gastar 25, tirar 5, abrir 5 pacotes, trocar 3 vezes na
        // mesma loja, levar um pote de 60 e ter 3 dados raros.
        des_bolsa = B_PANO; des_nova_run(); amuleto_escolhido(0);
        run.moedas = 200;
        loja_paga(CARTEIRA_ABRE - 1);
        CONFERE(!bolsa_aberta(B_CARTEIRA), "24 moedas gastas nao abrem a Carteira");
        loja_paga(1);
        CONFERE(bolsa_aberta(B_CARTEIRA) && run.gasto == CARTEIRA_ABRE, "25 moedas gastas abrem a Carteira");
        for (int k = 0; k < FERRAMENTAS_ABRE - 1; k++) { lj_tira_i = 0; lj_tira_confirma(); }
        CONFERE(!bolsa_aberta(B_FERRAMENTAS), "4 tirados nao abrem a Caixa de Ferramentas");
        lj_tira_i = 0; lj_tira_confirma();
        CONFERE(bolsa_aberta(B_FERRAMENTAS) && run.tirados == FERRAMENTAS_ABRE, "5 tirados abrem a Caixa de Ferramentas");
        for (int k = 0; k < PAPELAO_ABRE; k++) { run.pacote = PN_BRONZE; run.pac_estado = PAC_VENDA; loja_pacote(); }
        lj_pac = false;
        CONFERE(bolsa_aberta(B_PAPELAO) && run.pacotes == PAPELAO_ABRE, "5 pacotes abertos abrem a Caixa de Papelao");
        monta_loja_run();
        for (int k = 0; k < FEIRA_ABRE - 1; k++) loja_troca();
        CONFERE(!bolsa_aberta(B_FEIRA), "2 trocas nao abrem a Sacola de Feira");
        loja_troca();
        CONFERE(bolsa_aberta(B_FEIRA), "3 trocas na mesma loja abrem a Sacola de Feira");
        des_rodada_vencida(MALETA_ABRE - 1);
        CONFERE(!bolsa_aberta(B_MALETA), "um pote de 59 nao abre a Maleta");
        des_rodada_vencida(MALETA_ABRE);
        CONFERE(bolsa_aberta(B_MALETA), "um pote de 60 abre a Maleta do Apostador");
        for (int k = 0; k < PRESENTE_RAROS - 1; k++) run.col[k] = (peca_t){ .tipo = D_ESCUDO };
        des_salva();
        CONFERE(!bolsa_aberta(B_PRESENTE), "2 dados raros nao abrem a Sacola de Presente");
        run.col[PRESENTE_RAROS - 1] = (peca_t){ .tipo = D_D20 };   // o lendario conta
        des_salva();
        CONFERE(bolsa_aberta(B_PRESENTE), "3 dados raros abrem a Sacola de Presente");
        // A run salva de antes das bolsas abre com o Saco de Pano; a desta, com a dela.
        {
            static char buf[2 * sizeof(run_t) + 1];
            perfis[0].bolsas = 0xFF;
            des_bolsa = B_LATA; des_nova_run();
            run_t r;
            CONFERE(des_carrega(&r) && r.bolsa == B_LATA, "a run salva guarda a bolsa (%d)", r.bolsa);
            run.porco = 9;
            hex_de(&run, RUN_TAM_SEM_BOLSA, buf);
            salva_grava(chave_run(), buf);
            CONFERE(des_carrega(&r) && r.bolsa == B_PANO && !r.porco && r.n_col == run.n_col, "a run de antes das bolsas (%d)", r.bolsa);
        }
        // A run salva de antes das bolsas da loja abre com a bolsa dela e
        // nada contado; a desta guarda o que conta.
        {
            static char buf[2 * sizeof(run_t) + 1];
            perfis[0].bolsas = BOLSAS_TODAS;
            des_bolsa = B_PAPELAO; des_nova_run();
            run.gasto = 9; run.pacotes = 2; run.tirados = 1; run.pac_op_mais[0].tipo = D_D8;
            hex_de(&run, RUN_TAM_SEM_BOLSAS2, buf);
            salva_grava(chave_run(), buf);
            run_t r;
            CONFERE(des_carrega(&r) && r.bolsa == B_PAPELAO && !r.gasto && !r.pacotes && !r.tirados && !r.pac_op_mais[0].tipo
                    && r.n_col == run.n_col, "a run de antes das bolsas da loja (%d gastas)", r.gasto);
            hex_de(&run, sizeof run, buf);
            salva_grava(chave_run(), buf);
            CONFERE(des_carrega(&r) && r.gasto == 9 && r.pacotes == 2 && r.tirados == 1 && r.pac_op_mais[0].tipo == D_D8,
                    "a run desta guarda o que as bolsas contam");
        }
        // Os perfis de antes das bolsas ("PER5") abrem com tudo e so o Saco de Pano.
        {
            perfil_5_t v[N_PERFIS];
            memset(v, 0, sizeof v);
            snprintf(v[1].nome, sizeof v[1].nome, "VELHO");
            v[1].nivel = 4; v[1].marcos = 1; v[1].chefes[2] = 5; v[1].runs = 7;
            static char buf[16 + 2 * sizeof v];
            memcpy(buf, "PER51", 5);
            hex_de(v, sizeof v, buf + 5);
            salva_grava("perfis", buf);
            perfis_lidos = false; perfis_le();
            perfil_atual = 1;
            CONFERE(!strcmp(perfis[1].nome, "VELHO") && perfis[1].nivel == 4 && perfis[1].chefes[2] == 5 && perfis[1].runs == 7
                    && !perfis[1].bolsas && bolsa_aberta(B_COPO) && !bolsa_aberta(B_LATA), "perfil PER5 convertido");
            perfil_atual = 0;
        }
        // Os de antes das bolsas da loja ("PER6", as 8 bolsas em 8 bits) abrem
        // com o que tinham; salvos de novo, vao em "PER7" e guardam as novas.
        {
            perfil_6_t v[N_PERFIS];
            memset(v, 0, sizeof v);
            snprintf(v[2].nome, sizeof v[2].nome, "SEIS");
            v[2].nivel = 3; v[2].runs = 11; v[2].bolsas = 0x16; v[2].bolsas_vistas = 0x06; v[2].bolsa_ult = 4; v[2].bolsa_rec[4] = 3;
            v[2].chefes[1] = 2;
            static char buf[16 + 2 * sizeof v];
            memcpy(buf, "PER62", 5);
            hex_de(v, sizeof v, buf + 5);
            salva_grava("perfis", buf);
            perfis_lidos = false; perfis_le();
            CONFERE(perfil_atual == 2 && !strcmp(perfis[2].nome, "SEIS") && perfis[2].nivel == 3 && perfis[2].runs == 11
                    && perfis[2].chefes[1] == 2 && perfis[2].bolsas == 0x16 && perfis[2].bolsas_vistas == 0x06 && perfis[2].bolsa_ult == 4
                    && perfis[2].bolsa_rec[4] == 3 && !perfis[2].bolsa_rec[B_CARTEIRA], "perfil PER6 convertido");
            perfis[2].bolsas |= (uint32_t)1 << B_PRESENTE;
            perfis_salva();
            perfis_lidos = false; perfis_le();
            CONFERE(perfil_atual == 2 && (perfis[2].bolsas >> B_PRESENTE & 1) && perfis[2].bolsa_rec[4] == 3,
                    "perfil PER7: a bolsa nova fica salva");
            perfil_atual = 0;
        }
        des_bolsa = B_PANO;
        bolsa_nova = -1;
        memset(&run, 0, sizeof run);
        salva_limpa_tudo();
        perfil_atual = -1;
        modo = modo_antes;
    }

    // ---- Conquistas: os itens que abrem so por feito ------------------------
    {
        int modo_antes = modo;
        salva_limpa_tudo();
        memset(perfis, 0, sizeof perfis);
        snprintf(perfis[0].nome, sizeof perfis[0].nome, "CQ");
        perfil_atual = 0; perfis_lidos = true;
        modo = M_DESAFIO; des_dif = 0;
        des_nova_run();
        // A tabela: cada conquista com o seu item (um so), um texto, e quatro
        // secretas (Agouro, Maldito, Agnus e o Misterioso, com a dica dele).
        int sec = 0;
        CONFERE(CQ_N <= 64, "conquistas demais para os 64 bits do perfil (%d)", CQ_N);
        for (int c = 0; c < CQ_N; c++) {
            CONFERE(CONQ[c].texto && CONQ[c].texto[0] && cq_do(CONQ[c].k, CONQ[c].item) == c,
                    "conquista %d (%s): sem texto ou com item repetido", c, cq_nome(c));
            sec += CONQ[c].secreta;
            if (CONQ[c].secreta && c != CQ_MISTERIOSO) CONFERE(!CONQ[c].dica, "%s: secreta sem dica", cq_nome(c));
        }
        CONFERE(sec == 4 && CONQ[CQ_AGOURO].secreta && CONQ[CQ_MALDITO].secreta && CONQ[CQ_AGNUS].secreta
                && CONQ[CQ_MISTERIOSO].secreta && CONQ[CQ_MISTERIOSO].dica
                && !strcmp(CONQ[CQ_MISTERIOSO].dica, "Por que você usaria esse dado?"), "as secretas (%d)", sec);
        CONFERE(CONQ[CQ_AGOURO].item == D_MALDITO && CONQ[CQ_MALDITO].item == D_MALDICAO && CONQ[CQ_AGNUS].item == D_AGNUS,
                "Agouro e o D_MALDITO, Maldito o D_MALDICAO");
        // So por conquista: no ultimo nivel, com todos os chefes vencidos, segue fechado.
        perfis[0].nivel = N_NIVEIS; perfis[0].marcos = 0xff;
        for (int d = 0; d <= N_NIVEIS; d++) { perfis[0].venceu[d] = 1; perfis[0].chefes[d] = 0xff; }
        for (int c = 0; c < CQ_N; c++) {
            int it = CONQ[c].item;
            bool lib = CONQ[c].k == CQK_DADO ? dado_liberado(it) : CONQ[c].k == CQK_AMULETO ? amuleto_liberado(it)
                     : CONQ[c].k == CQK_BOLSA ? bolsa_aberta(it) : adesivo_liberado(it);
            CONFERE(!lib, "%s aberto sem a conquista", cq_nome(c));
        }
        // ... e abre com ela (o Misterioso nunca sai em sorteio, mas abre na Colecao).
        perfis[0].conq = ~0ull;
        for (int c = 0; c < CQ_N; c++) {
            int it = CONQ[c].item;
            if (c == CQ_MISTERIOSO) continue;
            bool lib = CONQ[c].k == CQK_DADO ? dado_liberado(it) : CONQ[c].k == CQK_AMULETO ? amuleto_liberado(it)
                     : CONQ[c].k == CQK_BOLSA ? bolsa_aberta(it) : adesivo_liberado(it);
            CONFERE(lib, "%s fechado com a conquista", cq_nome(c));
        }
        memset(perfis[0].venceu, 0, sizeof perfis[0].venceu); memset(perfis[0].chefes, 0, sizeof perfis[0].chefes);
        perfis[0].nivel = 0; perfis[0].marcos = 0; perfis[0].conq = 0;
        // Fora do Desafiante, ou sem perfil, nada abre.
        modo = M_UM; cq_abre(CQ_JACKPOT); modo = M_DESAFIO;
        CONFERE(!cq_aberta(CQ_JACKPOT) && !n_cq_cards, "conquista fora do Desafiante");
        // Os feitos de uma rodada: o que ficou na sua fila.
        #define FILA_CQ(...) do { static const int TV[][3] = { __VA_ARGS__ }; limpa(); \
            for (unsigned q = 0; q < sizeof TV / sizeof TV[0]; q++) { F[0].tipo[q] = (uint8_t)TV[q][0]; \
                F[0].valor[q] = F[0].cru[q] = TV[q][1]; F[0].est[q] = (uint8_t)TV[q][2]; } \
            F[0].lancados = F[0].n = (int)(sizeof TV / sizeof TV[0]); } while (0)
        cq_partida_comeca();
        J[0].fichas = 50; fichas_ini[0] = fichas_ini[1] = 50; res_antes[0] = 30;
        FILA_CQ({ D_D6, 3, V_VALIDO }, { D_D6, 3, V_VALIDO }, { D_D6, 3, V_VALIDO }, { D_D6, 5, V_VALIDO });
        F[0].total = 14; F[1].total = 10; venc_mao = 0;
        cq_rodada(0, 10, false);
        CONFERE(cq_aberta(CQ_JACKPOT) && cq_aberta(CQ_AGNUS) && cq_aberta(CQ_PESADO) && !cq_aberta(CQ_MALDITO)
                && !cq_aberta(CQ_GEMEO) && !cq_aberta(CQ_PATINHOS) && !cq_aberta(CQ_DOMINO) && !cq_aberta(CQ_PRISMA),
                "3-3-3-5 em d6: Jackpot, Agnus e Dado Pesado");
        CONFERE(n_cq_cards == 3 && n_cq_avisos == 3 && dado_liberado(D_JACKPOT) && dado_liberado(D_AGNUS) && amuleto_liberado(A_PESADO),
                "tres conquistas, tres avisos e tres cards (%d, %d)", n_cq_avisos, n_cq_cards);
        // O que nao rola nao conta: o Quebrado 6 com dois 6 nao e o 6-6-6.
        FILA_CQ({ D_QUEBRADO, 6, V_VALIDO }, { D_D6, 6, V_VALIDO }, { D_D6, 6, V_VALIDO }, { D_D4, 2, V_ANULADO });
        F[0].total = 12; F[1].total = 12;
        cq_rodada(1, 0, false);
        CONFERE(!cq_aberta(CQ_MALDITO), "o Quebrado 6 nao conta para o 6-6-6");
        // Valendo ou nao, o 6-6-6 do lance abre o Maldito; e 2-3-4 em fila, o Domino.
        FILA_CQ({ D_D6, 6, V_ANULADO }, { D_D8, 6, V_VALIDO }, { D_D6, 6, V_VALIDO }, { D_D4, 2, V_VALIDO }, { D_D6, 3, V_VALIDO }, { D_D6, 4, V_VALIDO });
        cq_rodada(1, 0, false);
        CONFERE(cq_aberta(CQ_MALDITO) && cq_aberta(CQ_DOMINO) && !cq_aberta(CQ_DIGITAL), "6-6-6 e 2-3-4: Maldito e Domino");
        // Os que comparam as duas filas: 24 de vantagem (Dinamite), o empate alto (Espelho).
        FILA_CQ({ D_D12, 12, V_VALIDO }, { D_D20, 18, V_VALIDO });
        F[0].total = 34; F[1].total = 10; venc_mao = 0;
        cq_rodada(0, 10, false);
        CONFERE(cq_aberta(CQ_DINAMITE), "24 de vantagem: a Dinamite");
        // Correr conta como rodada vencida: o oponente corre, voce sem reserva
        // leva um pote de 90 (Tudo ou Nada) e a Maleta (60 levados) abre.
        {
            int b0 = des_bolsa;
            perfis[0].bolsas = 0;
            FILA_CQ({ D_D6, 1, V_VALIDO }, { D_D6, 2, V_VALIDO }, { D_D6, 4, V_VALIDO }, { D_D6, 6, V_VALIDO });
            J[0].fichas = 0; J[1].fichas = 40; pote = 90; vez = 1; fase = F_APOSTA; a_pagar = 0;
            executa(OP_CORRER);
            CONFERE(J[0].fichas == 90 && cq_aberta(CQ_TUDO_NADA) && bolsa_aberta(B_MALETA),
                    "o oponente correu: Tudo ou Nada e a Maleta (fichas %d)", J[0].fichas);
            // Voce correndo nao conta.
            perfis[0].conq &= ~(1ull << CQ_TUDO_NADA);
            J[0].fichas = 0; J[1].fichas = 40; pote = 90; vez = 0; fase = F_APOSTA;
            executa(OP_CORRER);
            CONFERE(!cq_aberta(CQ_TUDO_NADA), "voce correndo nao vence a rodada");
            des_bolsa = b0;
        }
        // A Viuva Negra: rodada vencida com 1 dado so, em 5 partidas (somando as runs).
        no_t nf = { 0 };
        nf.tipo = NO_FACIL; nf.perso = 2;
        for (int pt = 0; pt < CONQ[CQ_VIUVA].alvo; pt++) {
            cq_partida_comeca();
            FILA_CQ({ D_D6, 5, V_VALIDO }, { D_D6, 2, V_ANULADO });
            F[0].total = 5; F[1].total = 3; venc_mao = 0;
            cq_rodada(0, 4, false);
            cq_rodada(0, 4, false);              // duas na mesma partida contam uma
            CONFERE(!cq_aberta(CQ_VIUVA), "Viuva Negra antes do fim da partida %d", pt + 1);
            cq_partida_fim(&nf, pt % 2);          // vencida ou nao, a partida conta (no fim dela)
            CONFERE(perfis[0].cq_viuva == pt + 1 && cq_conta(CQ_VIUVA) == pt + 1
                    && cq_aberta(CQ_VIUVA) == (pt == CONQ[CQ_VIUVA].alvo - 1), "Viuva: %d partidas", perfis[0].cq_viuva);
        }
        CONFERE(cq_aberta(CQ_VIUVA), "Viuva Negra em 5 partidas");
        // Encontros: vencer o Ladrao 3 vezes abre o Gatuno; ate la, a mesa dele brilha.
        {
            no_t nl = { 0 };
            nl.tipo = NO_DIFICIL; nl.perso = PERSO_LADRAO;
            CONFERE(cq_encontro_aberto(PERSO_LADRAO) && !cq_encontro_aberto(2), "o Ladrao brilha no mapa; o Apostador nao");
            for (int v = 1; v <= 3; v++) {
                cq_partida_comeca();
                cq_partida_fim(&nl, false);      // perder nao conta
                cq_partida_fim(&nl, true);
                CONFERE(cq_conta(CQ_GATUNO) == v && cq_aberta(CQ_GATUNO) == (v == 3), "Ladrao vencido %d vezes", v);
            }
            CONFERE(!cq_encontro_aberto(PERSO_LADRAO) && dado_liberado(D_GATUNO), "depois do Gatuno, sem brilho");
            // O dado dele vem mesmo fechado: o Monge traz o Misericordioso.
            peca_t col[MAX_COL];
            no_t nm = { 0 };
            nm.tipo = NO_FACIL; nm.perso = PERSO_MONGE; nm.semente = 7;
            run.dificuldade = 0; run.andar = 0;
            int n = monta_oponente(&nm, 0, col), tem = 0;
            for (int i = 0; i < n; i++) tem += col[i].tipo == D_MISERICORDIOSO;
            CONFERE(tem && !dado_liberado(D_MISERICORDIOSO), "o Monge traz o Misericordioso fechado");
        }
        // As de partida: o chefe vencido sem perder rodada (Desafiante) e antes
        // da 5a rodada (Relogio de Bolso); o Coringa.
        {
            no_t nc = { 0 };
            nc.tipo = NO_CHEFE; nc.perso = PERSO_CHEFE0;
            run.andar = CH_CRUPIE;
            cq_partida_comeca();
            J[0].perdidas = 1;
            for (int r = 0; r < 5; r++) { FILA_CQ({ D_D4, 1, V_VALIDO }); F[0].total = 1; F[1].total = 0; venc_mao = 0; cq_rodada(0, 2, false); }
            cq_partida_fim(&nc, true);
            CONFERE(!cq_aberta(CQ_DESAFIANTE) && !cq_aberta(CQ_RELOGIO_BOLSO), "chefe na 5a rodada, perdendo uma: nada");
            CONFERE(cq_aberta(CQ_TACA), "5 rodadas seguidas: a Taca");
            cq_partida_comeca();
            J[0].perdidas = 0;
            for (int r = 0; r < 4; r++) { FILA_CQ({ D_D4, 1, V_VALIDO }); F[0].total = 1; F[1].total = 0; venc_mao = 0; cq_rodada(0, 2, false); }
            cq_partida_fim(&nc, true);
            CONFERE(cq_aberta(CQ_DESAFIANTE) && cq_aberta(CQ_RELOGIO_BOLSO) && amuleto_liberado(A_RELOGIO),
                    "chefe em 4 rodadas, sem perder: Desafiante e Relogio de Bolso");
            CONFERE(perfis[0].cq_crupie >> run.bolsa & 1, "o Crupie vencido com a bolsa da run (Camelo)");
            CONFERE(perfis[0].cq_rodadas >= 9 && perfis[0].cq_vitorias >= 2, "rodadas %d, vitorias %d", perfis[0].cq_rodadas, perfis[0].cq_vitorias);
        }
        // A bolsa e as moedas (cq_confere): o dado com 3 lados adesivados (Tela em Branco).
        {
            run.n_col = 1; run.col[0] = (peca_t){ .tipo = D_D6 };
            for (int l = 1; l <= 3; l++) ad_cola(&run.col[0], l, AD_CONFETE);
            cq_confere();
            CONFERE(cq_aberta(CQ_TELA) && !cq_aberta(CQ_ADESIVADO) && !cq_aberta(CQ_INFECTADO), "3 lados: a Tela em Branco");
        }
        // A pedra negativa jogada se parte: o Misterioso (secreto) abre.
        {
            jogador_t guarda = J[0];
            J[0].n_col = FILA_NORMAL + 2;
            for (int i = 0; i < J[0].n_col; i++) { J[0].col[i] = (peca_t){ .tipo = D_D6, .fixo = 0 }; J[0].onde[i] = NA_MAO; }
            J[0].col[3] = (peca_t){ .tipo = D_QUEBRADO, .fixo = (uint8_t)(int8_t)-3 };
            limpa();
            memset(vis_queima, 0, sizeof vis_queima);
            joga(0, D_QUEBRADO, -3);
            F[0].idx[0] = 3; F[0].fixo[0] = J[0].col[3].fixo;
            recolhe_quebrados();
            CONFERE(J[0].col[3].tipo == D_MISTERIOSO && cq_aberta(CQ_MISTERIOSO), "a pedra negativa: o Misterioso aberto");
            t_misterio = 0;
            J[0] = guarda;
        }
        // v1.32: os "tire" abrem no pouso do dado, com o motivo (os numeros) e
        // os seus dados que contaram; o Oculto ainda escondido nao conta (nem
        // voce viu o numero dele); o fim da rodada junta as da rodada e os
        // dados que brilham; a rodada seguinte comeca limpa.
        {
            perfis[0].conq &= ~(1ull << CQ_AGNUS | 1ull << CQ_DOMINO | 1ull << CQ_DIGITAL);
            n_cq_cards = n_cq_avisos = 0;
            cq_rodada_limpa();
            cq_rodada_abre();
            FILA_CQ({ D_D6, 3, V_VALIDO }, { D_OCULTO, 3, V_VALIDO }, { D_D6, 3, V_ANULADO });
            F[0].escondido[1] = true;
            cq_pousou();
            CONFERE(!cq_aberta(CQ_AGNUS) && !n_cq_rod, "o Oculto escondido nao conta para o 3-3-3");
            F[0].escondido[1] = false;
            cq_pousou();
            CONFERE(cq_aberta(CQ_AGNUS) && cq_dados_de[CQ_AGNUS] == 7 && !strcmp(cq_motivo[CQ_AGNUS], "3-3-3 na sua sequência")
                    && n_cq_rod == 1 && cq_rod[0] == CQ_AGNUS && n_cq_avisos == 1,
                    "o Agnus abre no pouso (dados %x, motivo '%s', %d na rodada)", cq_dados_de[CQ_AGNUS], cq_motivo[CQ_AGNUS], n_cq_rod);
            FILA_CQ({ D_D6, 2, V_ANULADO }, { D_D6, 3, V_VALIDO }, { D_D6, 4, V_VALIDO }, { D_D6, 5, V_VALIDO });
            cq_pousou();
            CONFERE(cq_aberta(CQ_DOMINO) && cq_aberta(CQ_DIGITAL) && cq_dados_de[CQ_DIGITAL] == 15
                    && !strcmp(cq_motivo[CQ_DIGITAL], "2-3-4-5: uma escada de 4") && n_cq_rod == 3,
                    "o Domino e o Digital no pouso (motivo '%s', %d na rodada)", cq_motivo[CQ_DIGITAL], n_cq_rod);
            fase = F_RESULTADO;
            CONFERE(cq_brilho_agora() == 15, "no fim da rodada, brilham os dados que contaram (%x)", cq_brilho_agora());
            cq_rodada_limpa();
            CONFERE(!n_cq_rod && !cq_brilho_agora(), "a rodada nova comeca sem o cartao");
            fase = F_JOGA;
            // v1.34: o Sorte/Reves avisa uma vez so, quando as duas metades
            // aconteceram, e o motivo conta as duas (nao so a desta rodada).
            perfis[0].conq &= ~(1ull << CQ_SORTE_REVES);
            cq_partida_comeca();
            cq_rodada_abre();
            FILA_CQ({ D_D6, 1, V_VALIDO }, { D_D4, 2, V_VALIDO });
            F[0].total = 8; F[1].total = 7; venc_mao = 0;
            cq_rodada(0, 10, false);
            CONFERE(!cq_aberta(CQ_SORTE_REVES), "so a vitoria por 1 nao abre o Sorte/Reves");
            F[0].total = 9; F[1].total = 10; venc_mao = 1;
            cq_rodada(1, 0, false);
            CONFERE(cq_aberta(CQ_SORTE_REVES) && !strcmp(cq_motivo[CQ_SORTE_REVES], "venceu uma rodada por 8 a 7 e perdeu outra por 9 a 10"),
                    "o Sorte/Reves com as duas metades no motivo ('%s')", cq_motivo[CQ_SORTE_REVES]);
            int avisos = n_cq_avisos, cards = n_cq_cards;
            cq_rodada(1, 0, false);                   // perde por 1 de novo: ja aberta, nada avisa
            int vezes = 0;
            for (int i = 0; i < n_cq_rod; i++) vezes += cq_rod[i] == CQ_SORTE_REVES;
            CONFERE(vezes == 1 && n_cq_avisos == avisos && n_cq_cards == cards, "a conquista aberta nao avisa de novo (%d vezes no cartao, avisos %d->%d)", vezes, avisos, n_cq_avisos);
            cq_rodada_limpa();
        }
        #undef FILA_CQ
        // Perdeu a partida com conquista nova: os cards antes do fim da run.
        {
            n_cq_cards = n_cq_avisos = 0;
            perfis[0].conq &= ~(1ull << CQ_JACKPOT);
            cq_abre(CQ_JACKPOT);
            run.estado = R_PARTIDA; run.passo = 0;
            venc_partida = 1;
            des_apos_fim();
            CONFERE(fase == F_NOVIDADES && nov_depois == NOVD_DERROTA && n_nov == 1 && nov[0].k == NV_DADO && nov[0].v == D_JACKPOT
                    && nov[0].cq == CQ_JACKPOT + 1, "derrota com conquista: o card antes (fase %d, %d cards)", fase, n_nov);
            for (int q = 0; q < 8 && fase == F_NOVIDADES; q++) { nov_tudo(); nov_tecla(KEY_ENTER); }
            CONFERE(fase == F_RFIM && !des_venceu_run, "depois do card, o fim da run (fase %d)", fase);
            // Uma run nova esquece o que nao foi mostrado.
            cq_abre(CQ_PRISMA);
            des_nova_run();
            CONFERE(!n_cq_cards && !n_cq_avisos, "a run nova sem cards de antes");
        }
        // O perfil de antes das conquistas ("PER7"): o que o chefe ja tinha aberto fica.
        {
            int baixo = -1, alto = -1;
            for (int c = 0; c < CQ_N; c++)
                if (CONQ[c].k == CQK_DADO) {
                    int nv = nivel_do_dado(CONQ[c].item);
                    if (nv >= 1 && nv <= 2 && baixo < 0) baixo = c;
                    if (nv >= 6 && alto < 0) alto = c;
                }
            perfil_7_t v[N_PERFIS];
            memset(v, 0, sizeof v);
            snprintf(v[1].nome, sizeof v[1].nome, "SETE");
            v[1].nivel = 2; v[1].runs = 9; v[1].bolsas = 0x5;
            static char buf[16 + 2 * sizeof v];
            memcpy(buf, "PER71", 5);
            hex_de(v, sizeof v, buf + 5);
            salva_grava("perfis", buf);
            perfis_lidos = false; perfis_le();
            perfil_atual = 1;
            CONFERE(baixo >= 0 && alto >= 0 && !strcmp(perfis[1].nome, "SETE") && perfis[1].runs == 9 && perfis[1].bolsas == 0x5
                    && cq_aberta(baixo) && !cq_aberta(alto) && !perfis[1].cq_vitorias,
                    "PER7 convertido: %s aberto, %s fechado", baixo >= 0 ? cq_nome(baixo) : "?", alto >= 0 ? cq_nome(alto) : "?");
            perfis[1].cq_vitorias = 12; perfis[1].cq_encontro[2] = 2;
            perfis_salva();
            perfis_lidos = false; perfis_le();
            CONFERE(perfis[1].cq_vitorias == 12 && perfis[1].cq_encontro[2] == 2 && cq_aberta(baixo), "PER8: os contadores ficam salvos");
            perfil_atual = 0;
        }
        // As da v1.26: a 3a run abre o Bumerangue; 5 derrotas para chefe, a Furia;
        // vencer com 3 pontos ou menos lancando, a Moeda sorte.
        {
            memset(&perfis[0], 0, sizeof perfis[0]);
            snprintf(perfis[0].nome, sizeof perfis[0].nome, "CQ");
            perfil_atual = 0; modo = M_DESAFIO; des_dif = 0;
            for (int r = 1; r <= 3; r++) {
                n_cq_cards = 0;
                des_nova_run();
                CONFERE(perfis[0].runs == r && cq_aberta(CQ_BUMERANGUE) == (r == 3) && dado_liberado(D_BUMERANGUE) == (r == 3),
                        "Bumerangue na run %d", r);
            }
            CONFERE(n_cq_cards == 1 && cq_cards[0] == CQ_BUMERANGUE, "o card do Bumerangue espera a loja");
            no_t nf = { 0 }, nc = { 0 };
            nf.tipo = NO_FACIL; nf.perso = 2; nc.tipo = NO_CHEFE; nc.perso = PERSO_CHEFE0;
            run.andar = CH_CRUPIE;
            for (int i = 0; i < 4; i++) { cq_partida_comeca(); cq_partida_fim(&nf, false); }   // perder para quem nao e chefe nao conta
            for (int i = 1; i <= 5; i++) {
                cq_partida_comeca(); cq_partida_fim(&nc, true);    // vencer o chefe tambem nao
                cq_partida_comeca(); cq_partida_fim(&nc, false);
                CONFERE(perfis[0].cq_derrotas == i && cq_conta(CQ_FURIA) == i && cq_aberta(CQ_FURIA) == (i == 5), "Furia: %d derrotas", i);
            }
            #define FILA_MS(...) do { static const int TV[][3] = { __VA_ARGS__ }; limpa(); \
                for (unsigned q = 0; q < sizeof TV / sizeof TV[0]; q++) { F[0].tipo[q] = (uint8_t)TV[q][0]; \
                    F[0].valor[q] = F[0].cru[q] = TV[q][1]; F[0].est[q] = (uint8_t)TV[q][2]; } \
                F[0].lancados = F[0].n = (int)(sizeof TV / sizeof TV[0]); } while (0)
            cq_partida_comeca();
            limpa(); F[0].total = 0; F[1].total = -2; venc_mao = 0;      // o oponente estourou antes: 0 sem jogar
            cq_rodada(0, 10, false);
            CONFERE(!cq_aberta(CQ_MOEDA_SORTE), "vencer sem lancar nao abre a Moeda sorte");
            FILA_MS({ D_D4, 4, V_VALIDO }); F[0].total = 4; F[1].total = 0; venc_mao = 0;
            cq_rodada(0, 10, false);
            CONFERE(!cq_aberta(CQ_MOEDA_SORTE), "4 pontos nao abre a Moeda sorte");
            FILA_MS({ D_D4, 3, V_VALIDO }, { D_D6, 2, V_ANULADO }); F[0].total = 3; F[1].total = 3; venc_mao = 1;
            cq_rodada(1, 0, false);
            CONFERE(!cq_aberta(CQ_MOEDA_SORTE), "perder com 3 nao abre a Moeda sorte");
            FILA_MS({ D_D4, 3, V_VALIDO }); F[0].total = 3; F[1].total = 1; venc_mao = 0;
            cq_rodada(0, 10, true);
            CONFERE(!cq_aberta(CQ_MOEDA_SORTE), "o oponente correndo nao abre a Moeda sorte");
            cq_rodada(0, 10, false);
            CONFERE(cq_aberta(CQ_MOEDA_SORTE) && dado_liberado(D_SORTE), "3 a 1 lancando: a Moeda sorte");
            #undef FILA_MS
            perfil_atual = 0;
        }
        // A tabela de chefes da v1.26: cada chefe de cada nivel abre alguma
        // coisa, quantidades parecidas, um amuleto da Dona em cada nivel, e
        // nada sem dono (o que tinha nivel antes tem lugar na tabela).
        {
            for (int d = 0; d < N_NIVEIS; d++) {
                int menor = 99, maior = 0, amd = 0;
                for (int c = 0; c < chefes_de(d); c++) {
                    novidade_t pd[PEDACO_MAX];
                    int n = pedaco(d, c, pd), itens = 0;
                    for (int i = 0; i < n; i++) {
                        itens += pd[i].k == NV_DADO || pd[i].k == NV_ADESIVO || pd[i].k == NV_AMULETO;
                        amd += pd[i].k == NV_AMULETO;
                        if (pd[i].k == NV_AMULETO) CONFERE(c == CH_DONA, "amuleto fora da Dona no nivel %d", d + 1);
                    }
                    CONFERE(itens >= 1, "nivel %d: %s nao abre nada", d + 1, NOME_CHEFE[c]);
                    if (itens < menor) menor = itens;
                    if (itens > maior) maior = itens;
                }
                CONFERE(maior - menor <= 2 && amd == 1, "nivel %d: chefes de %d a %d itens, %d amuletos", d + 1, menor, maior, amd);
            }
            for (int t = 0; t < D_N; t++) {
                if (cq_do_dado(t) >= 0 || marco_do_dado(t) >= 0 || sem_sorteio(t)) continue;
                CONFERE((nivel_antes(t) > 0) == (nivel_do_dado(t) > 0), "%s: nivel antes %d, agora %d", TIPO[t].nome, nivel_antes(t), nivel_do_dado(t));
                if (nivel_do_dado(t) > 0) CONFERE(chefe_do_dado(t) < chefes_de(nivel_do_dado(t) - 1), "%s: chefe que nao existe no nivel", TIPO[t].nome);
            }
            for (int a = AD_NADA + 1; a < AD_N; a++)
                if (ad_a_venda(a) && cq_do_adesivo(a) < 0)
                    CONFERE((ADESIVO[a].nivel > 0) == (nivel_do_adesivo(a) > 0) && chefe_do_adesivo(a) < chefes_de(nivel_do_adesivo(a) > 0 ? nivel_do_adesivo(a) - 1 : 0),
                            "%s: nivel antes %d, agora %d", ADESIVO[a].nome, ADESIVO[a].nivel, nivel_do_adesivo(a));
            CONFERE(NIVEL_AMULETO[A_PIRAMIDE] == 9 && NIVEL_AMULETO_ANTES[A_PIRAMIDE] == 0 && chefe_do_dado(D_BERSERKER) == CH_CORINGA
                    && nivel_do_dado(D_CARROSSEL) == 7, "a tabela aprovada");
        }
        // O perfil da v1.25 ("PER8"): ganha as conquistas novas que o chefe ja
        // tinha aberto, e o que a tabela nova abre mais tarde fica aberto para
        // quem ja tinha (o legado); um perfil novo comeca sem eles.
        {
            perfil_9_t v[N_PERFIS];
            memset(v, 0, sizeof v);
            snprintf(v[0].nome, sizeof v[0].nome, "OITO");
            v[0].nivel = 4; v[0].runs = 2; v[0].cq_vitorias = 7;
            static char buf[16 + 2 * sizeof v];
            memcpy(buf, "PER80", 5);
            hex_de(v, sizeof v, buf + 5);
            salva_grava("perfis", buf);
            perfis_lidos = false; perfis_le();
            CONFERE(perfil_atual == 0 && !strcmp(perfis[0].nome, "OITO") && perfis[0].cq_vitorias == 7, "PER8 aberto");
            CONFERE(cq_aberta(CQ_BUMERANGUE) && !cq_aberta(CQ_FURIA) && !cq_aberta(CQ_MOEDA_SORTE),
                    "PER8: o Bumerangue (Nivel 1) vira conquista feita; Furia (6) e Moeda sorte (5), nao");
            CONFERE(dado_liberado(D_CARROSSEL) && dado_liberado(D_PONTE) && amuleto_liberado(A_PIRAMIDE) && amuleto_liberado(A_DESFORRA)
                    && adesivo_liberado(AD_PATINHO) && adesivo_liberado(AD_AVESSO),
                    "PER8 no Nivel 4: o que ja estava aberto continua (Carrossel, Ponte, Piramide, Patinho Feio...)");
            CONFERE(!dado_liberado(D_CAPITAO) && !adesivo_liberado(AD_ETIQUETA) && !dado_liberado(D_LEQUE),
                    "PER8 no Nivel 4: o que nao estava aberto segue fechado (Capitao, Etiqueta, Leque)");
            perfis_salva();                              // salvo de novo, em "PER9", e lido: igual, sem converter de novo
            perfis[0].conq &= ~(1ull << CQ_BUMERANGUE);
            perfis_salva();
            perfis_lidos = false; perfis_le();
            CONFERE(!cq_aberta(CQ_BUMERANGUE) && dado_liberado(D_CARROSSEL), "PER9 lido sem converter de novo");
            // v1.60: o tempo de jogo. O salvamento de antes ("PER9", sem ele)
            // abre com tudo o que tinha e o tempo em zero; gravado de novo,
            // vai em "PERA" e o tempo volta igual.
            {
                char *salvo0 = salvo_inteiro("perfis");
                perfil_t perfis0[N_PERFIS];
                int pa0 = perfil_atual;
                memcpy(perfis0, perfis, sizeof perfis0);
                perfil_9_t n9[N_PERFIS];
                memset(n9, 0xA5, sizeof n9);             // (o enchimento sujo: a conversao nao pode levar ele para o tempo)
                for (int i = 0; i < N_PERFIS; i++) {
                    memset(n9[i].nome, 0, sizeof n9[i].nome); n9[i].avatar = n9[i].nivel = 0;
                    memset(n9[i].venceu, 0, sizeof n9[i].venceu); n9[i].runs = n9[i].partidas = 0; n9[i].marcos = 0;
                    memset(n9[i].chefes, 0, sizeof n9[i].chefes); n9[i].bolsa_ult = 0;
                    memset(n9[i].bolsa_rec, 0, sizeof n9[i].bolsa_rec); n9[i].bolsas = n9[i].bolsas_vistas = 0;
                    n9[i].conq = 0; n9[i].cq_oponentes = n9[i].cq_crupie = 0;
                    n9[i].cq_vitorias = n9[i].cq_cheias = n9[i].cq_colados = n9[i].cq_rodadas = 0; n9[i].cq_viuva = 0;
                    memset(n9[i].cq_encontro, 0, sizeof n9[i].cq_encontro); n9[i].cq_derrotas = 0;
                    memset(n9[i].legado, 0, sizeof n9[i].legado); memset(n9[i].cq_reserva, 0, sizeof n9[i].cq_reserva);
                }
                snprintf(n9[1].nome, sizeof n9[1].nome, "NOVE");
                n9[1].avatar = AV_SUSTO; n9[1].nivel = 7; n9[1].venceu[6] = 3; n9[1].runs = 41; n9[1].partidas = 512;
                n9[1].marcos = 3; n9[1].chefes[7] = 5; n9[1].bolsa_ult = B_COPO; n9[1].bolsa_rec[B_COPO] = 4;
                n9[1].bolsas = 7; n9[1].bolsas_vistas = 3; n9[1].conq = 0x8000000000000123ull;
                n9[1].cq_oponentes = 0xABCDEF; n9[1].cq_crupie = 0x1F; n9[1].cq_vitorias = 300; n9[1].cq_cheias = 77;
                n9[1].cq_colados = 55; n9[1].cq_rodadas = 4000; n9[1].cq_viuva = 9; n9[1].cq_encontro[5] = 6;
                n9[1].cq_derrotas = 4; n9[1].legado[7] = 0x81; n9[1].cq_reserva[15] = 0x5A;
                snprintf(n9[2].nome, sizeof n9[2].nome, "OUTRO"); n9[2].runs = 2;
                static char b9[16 + 2 * sizeof n9];
                memcpy(b9, "PER91", 5);
                hex_de(n9, sizeof n9, b9 + 5);
                salva_grava("perfis", b9);
                memset(salvo_avisado, 0, sizeof salvo_avisado); t_aviso_salvo = 0;
                perfis_lidos = false; perfis_le();
                const perfil_t *q = &perfis[1];
                CONFERE(perfil_atual == 1 && t_aviso_salvo <= 0 && !strcmp(q->nome, "NOVE") && q->avatar == AV_SUSTO && q->nivel == 7
                        && q->venceu[6] == 3 && q->runs == 41 && q->partidas == 512 && q->marcos == 3 && q->chefes[7] == 5
                        && q->bolsa_ult == B_COPO && q->bolsa_rec[B_COPO] == 4 && q->bolsas == 7 && q->bolsas_vistas == 3
                        && q->conq == 0x8000000000000123ull && q->cq_oponentes == 0xABCDEF && q->cq_crupie == 0x1F
                        && q->cq_vitorias == 300 && q->cq_cheias == 77 && q->cq_colados == 55 && q->cq_rodadas == 4000
                        && q->cq_viuva == 9 && q->cq_encontro[5] == 6 && q->cq_derrotas == 4 && q->legado[7] == 0x81
                        && q->cq_reserva[15] == 0x5A, "PER9 -> PERA: nada se perde");
                CONFERE(perfis[0].segundos == 0 && perfis[1].segundos == 0 && perfis[2].segundos == 0 && !strcmp(perfis[2].nome, "OUTRO")
                        && perfis[2].runs == 2 && !perfis[0].nome[0], "PER9 -> PERA: o tempo de jogo comeca em zero");
                perfis[1].segundos = 12345;
                perfis_salva();
                {   // O arquivo dos perfis segue no "PER9" de antes, do mesmo
                    // tamanho (um jogo mais velho o abre); o tempo vai a parte.
                    static char b[16 + 2 * sizeof(perfil_9_t[N_PERFIS])];
                    int nb = salva_le("perfis", b, sizeof b);
                    CONFERE(!memcmp(b, "PER91", 5) && nb == 5 + (int)(2 * sizeof(perfil_9_t[N_PERFIS])),
                            "gravado de novo: o formato de antes, do mesmo tamanho (%.5s, %d)", b, nb);
                }
                perfil_t copia[N_PERFIS];
                memcpy(copia, perfis, sizeof copia);
                memset(perfis, 0, sizeof perfis); perfis_lidos = false; perfis_le();
                CONFERE(!memcmp(copia, perfis, sizeof copia) && perfis[1].segundos == 12345 && perfil_atual == 1, "PER9 + tempo lido igual, com o tempo");
                // O lugar apagado e refeito com outro nome (num jogo mais
                // velho, que nao conhece o tempo): o tempo nao passa para ele.
                snprintf(perfis[1].nome, sizeof perfis[1].nome, "NOVO");
                {
                    static perfil_9_t v9[N_PERFIS];
                    static char b[16 + 2 * sizeof v9];
                    memset(v9, 0, sizeof v9);
                    for (int i = 0; i < N_PERFIS; i++) memcpy(&v9[i], &perfis[i], PERFIL_9_USADO);
                    memcpy(b, "PER91", 5); hex_de(v9, sizeof v9, b + 5); salva_grava("perfis", b);   // (so os perfis: o tempo ficou o de antes)
                }
                perfis_lidos = false; perfis_le();
                CONFERE(!strcmp(perfis[1].nome, "NOVO") && perfis[1].segundos == 0, "perfil refeito com outro nome: o tempo comeca do zero (%u)", (unsigned)perfis[1].segundos);
                memcpy(perfis, copia, sizeof perfis); perfis_salva();
                // "PERA" (o teste que gravava o tempo junto dos perfis): abre
                // com o tempo (o maior: o dele ou o da chave), e ja volta a
                // "PER9", com o tempo na chave.
                {
                    static char b[16 + 2 * sizeof perfis];
                    uint32_t s1 = perfis[1].segundos;
                    perfis[1].segundos = 100; tempo_salva();          // a chave com menos
                    perfis[1].segundos = s1;
                    memcpy(b, "PERA1", 5); hex_de(perfis, sizeof perfis, b + 5); salva_grava("perfis", b);
                    memset(perfis, 0, sizeof perfis); perfis_lidos = false; perfis_le();
                    CONFERE(perfis[1].segundos == 12345 && !strcmp(perfis[1].nome, "NOVE"), "PERA aberto com o maior tempo (%u)", (unsigned)perfis[1].segundos);
                    salva_le("perfis", b, sizeof b);
                    CONFERE(!memcmp(b, "PER9", 4), "PERA lido ja vira PER9 (%.4s)", b);
                    memset(perfis, 0, sizeof perfis); perfis_lidos = false; perfis_le();
                    CONFERE(perfis[1].segundos == 12345, "e o tempo foi para a chave (%u)", (unsigned)perfis[1].segundos);
                    perfis[1].segundos = 100;                          // e uma chave com mais que o PERA: fica a chave
                    memcpy(b, "PERA1", 5); hex_de(perfis, sizeof perfis, b + 5); salva_grava("perfis", b);
                    memset(perfis, 0, sizeof perfis); perfis_lidos = false; perfis_le();
                    CONFERE(perfis[1].segundos == 12345, "a chave com mais que o PERA: fica a chave (%u)", (unsigned)perfis[1].segundos);
                }

                // O tempo conta so jogando, para depois de 5 minutos sem
                // tecla nem clique, e vai gravado sem ser a cada quadro.
                int fase0 = fase, modo0 = modo, dp0 = dois_perfil[0], dp1 = dois_perfil[1];
                memset(tempo_frac, 0, sizeof tempo_frac);
                modo = M_DESAFIO; fase = F_MAPA; perfil_atual = 1; perfis[1].segundos = 0; perfis[2].segundos = 0;
                tempo_entrada(); tempo_fase_ant = fase; tempo_jogando_ant = true; tempo_sujo = false; tempo_por_salvar = 0;
                for (int i = 0; i < 30 * 60; i++) tempo_passo(1 / 60.0f);
                CONFERE(perfis[1].segundos >= 29 && perfis[1].segundos <= 30 && perfis[2].segundos == 0, "30 s de run: %u s no perfil em uso", (unsigned)perfis[1].segundos);
                memset(perfis, 0, sizeof perfis); perfis_lidos = false; perfis_le();
                CONFERE(perfis[1].segundos == 12345, "antes de um minuto ainda nao gravou (%u)", (unsigned)perfis[1].segundos);
                perfis[1].segundos = 0; tempo_sujo = false; tempo_por_salvar = 0; tempo_entrada();
                for (int i = 0; i < 62 * 60; i++) tempo_passo(1 / 60.0f);
                unsigned jogado = perfis[1].segundos;
                memset(perfis, 0, sizeof perfis); perfis_lidos = false; perfis_le();
                CONFERE(perfis[1].segundos >= 59 && perfis[1].segundos <= jogado, "jogando, grava a cada minuto (%u de %u)", (unsigned)perfis[1].segundos, jogado);
                perfis[1].segundos = 0; tempo_entrada();
                for (int i = 0; i < 20 * 1000; i++) tempo_passo(0.05f);          // 1000 s sem tocar em nada
                CONFERE(perfis[1].segundos >= 299 && perfis[1].segundos <= 301, "sem tecla nem clique: para em 5 minutos (%u s)", (unsigned)perfis[1].segundos);
                { key_event_t ev1 = { 0 }; ev1.key = 't'; dado_tecla(&ev1); dado_tecla(&ev1); t_aviso_tremor = 0; }   // uma tecla (o tremor, ida e volta)
                CONFERE(t_sem_entrada == 0, "a tecla acorda o contador");
                for (int i = 0; i < 10 * 60; i++) tempo_passo(1 / 60.0f);
                CONFERE(perfis[1].segundos >= 308 && perfis[1].segundos <= 311, "de volta: mais 10 s (%u s)", (unsigned)perfis[1].segundos);
                t_sem_entrada = TEMPO_PARADO;
                dado_mouse(10, 10, -1);
                CONFERE(t_sem_entrada == TEMPO_PARADO, "a escala da janela mudando nao e ninguem jogando");
                dado_mouse(10, 10, 0);
                CONFERE(t_sem_entrada == 0, "o mouse andando acorda o contador");
                unsigned antes = perfis[1].segundos;
                fase = F_ABERTURA;                                               // no menu nao conta, e a saida grava
                for (int i = 0; i < 10 * 60; i++) tempo_passo(1 / 60.0f);
                CONFERE(perfis[1].segundos == antes && !tempo_sujo, "no menu o tempo nao conta, e o que faltava foi gravado");
                memset(perfis, 0, sizeof perfis); perfis_lidos = false; perfis_le();
                CONFERE(perfis[1].segundos == antes, "gravado na volta ao menu (%u)", (unsigned)perfis[1].segundos);
                fase = F_PERFIS; tempo_passo(5.0f); fase = F_DOIS; tempo_passo(5.0f); fase = F_CATALOGO; tempo_passo(5.0f);
                CONFERE(perfis[1].segundos == antes, "nem nos perfis, na escolha dos 2 jogadores ou na Colecao");
                // Dois na mesma mesa: os dois perfis escolhidos; o visitante, ninguem.
                modo = M_DOIS; fase = F_JOGA; dois_perfil[0] = 2; dois_perfil[1] = 1; perfil_atual = 0; tempo_entrada();
                unsigned a1 = perfis[1].segundos, a2 = perfis[2].segundos;
                for (int i = 0; i < 10 * 60; i++) tempo_passo(1 / 60.0f);
                CONFERE(perfis[1].segundos - a1 >= 9 && perfis[2].segundos - a2 >= 9 && perfis[0].segundos == 0,
                        "2 jogadores: conta para os dois escolhidos (+%u, +%u)", (unsigned)(perfis[1].segundos - a1), (unsigned)(perfis[2].segundos - a2));
                dois_perfil[1] = -1; a1 = perfis[1].segundos; a2 = perfis[2].segundos;
                for (int i = 0; i < 10 * 60; i++) tempo_passo(1 / 60.0f);
                CONFERE(perfis[1].segundos == a1 && perfis[2].segundos - a2 >= 9, "com um visitante: so o perfil do outro");
                fase = F_FIM; tempo_passo(1 / 60.0f);
                CONFERE(!tempo_sujo, "o fim da partida grava");
                memset(perfis, 0, sizeof perfis); perfis_lidos = false; perfis_le();
                CONFERE(perfis[2].segundos >= a2 + 9, "e gravou mesmo (%u)", (unsigned)perfis[2].segundos);
                modo = M_DESAFIO; fase = F_MAPA; perfil_atual = 1; tempo_entrada();
                perfis[1].segundos = UINT32_MAX - 1;
                for (int i = 0; i < 5 * 60; i++) tempo_passo(1 / 60.0f);
                CONFERE(perfis[1].segundos == UINT32_MAX, "o contador nao da a volta");
                char tx[24];
                tempo_txt(0, tx, sizeof tx);      CONFERE(!strcmp(tx, "menos de 1 min"), "0 s: %s", tx);
                tempo_txt(59, tx, sizeof tx);     CONFERE(!strcmp(tx, "menos de 1 min"), "59 s: %s", tx);
                tempo_txt(60, tx, sizeof tx);     CONFERE(!strcmp(tx, "1 min"), "60 s: %s", tx);
                tempo_txt(25 * 60 + 59, tx, sizeof tx); CONFERE(!strcmp(tx, "25 min"), "25 min: %s", tx);
                tempo_txt(3 * 3600 + 25 * 60, tx, sizeof tx); CONFERE(!strcmp(tx, "3 h 25 min"), "3 h 25: %s", tx);
                tempo_txt(3600, tx, sizeof tx);   CONFERE(!strcmp(tx, "1 h 0 min"), "1 h: %s", tx);
                // De volta ao que o resto do teste espera.
                fase = fase0; modo = modo0; dois_perfil[0] = dp0; dois_perfil[1] = dp1;
                tempo_sujo = false; tempo_por_salvar = 0; tempo_fase_ant = fase; tempo_jogando_ant = tempo_em_jogo();
                memset(tempo_frac, 0, sizeof tempo_frac);
                salva_grava("perfis", salvo0 ? salvo0 : "");
                free(salvo0);
                memcpy(perfis, perfis0, sizeof perfis0);
                perfil_atual = pa0; perfis_lidos = true;
            }
            // v1.35: o Neon aberto pelo legado (o Crupie do Nivel 7, na regra de
            // antes) ja sai na loja; vencer o Barao que o abre na tabela nova nao
            // o anuncia como novo, so o resto do pedaco.
            {
                memset(perfis[0].legado, 0, sizeof perfis[0].legado);
                memset(perfis[0].chefes, 0, sizeof perfis[0].chefes);
                for (int i = 0; i < N_LEGADO; i++)
                    if (LEGADO[i].k == LG_ADESIVO && LEGADO[i].id == AD_NEON) perfis[0].legado[i >> 3] |= (uint8_t)(1u << (i & 7));
                int dn = nivel_do_adesivo(AD_NEON) - 1, cn = chefe_do_adesivo(AD_NEON);
                novidade_t pn[PEDACO_MAX];
                int npn = pedaco(dn, cn, pn), tem = 0, esperado = 0;
                for (int i = 0; i < npn; i++) {
                    tem += pn[i].k == NV_ADESIVO && pn[i].v == AD_NEON;
                    esperado += pn[i].k != NV_DIF && !(pn[i].k == NV_ADESIVO && pn[i].v == AD_NEON);
                }
                CONFERE(cn == CH_BARAO && adesivo_liberado(AD_NEON) && !chefe_abriu(dn, cn) && tem == 1,
                        "o Neon do legado: aberto na loja e no pedaco do Barao (chefe %d, %d no pedaco)", cn, tem);
                run.dificuldade = (uint8_t)dn; des_chefe_c = cn; des_chefe_novo = true; n_nov = 0;
                nov_poe_pedaco();
                int neon = 0;
                for (int i = 0; i < n_nov; i++) neon += nov[i].k == NV_ADESIVO && nov[i].v == AD_NEON;
                CONFERE(neon == 0 && n_nov == esperado && esperado > 0,
                        "o card do Barao nao anuncia o Neon do legado (%d vezes, %d cards de %d)", neon, n_nov, esperado);
                n_nov = 0;
            }
            memset(&perfis[0], 0, sizeof perfis[0]);     // um perfil novo, no mesmo nivel: sem o legado
            snprintf(perfis[0].nome, sizeof perfis[0].nome, "NOVO");
            perfis[0].nivel = 4;
            CONFERE(!dado_liberado(D_CARROSSEL) && !amuleto_liberado(A_PIRAMIDE) && !amuleto_liberado(A_ABRE_ALAS) && amuleto_liberado(A_DESFORRA) && dado_liberado(D_VAMPIRO),
                    "perfil novo no Nivel 4: so a tabela nova");
        }
        n_cq_cards = n_cq_avisos = 0;
        memset(&run, 0, sizeof run);
        salva_limpa_tudo();
        memset(perfis, 0, sizeof perfis);
        perfil_atual = -1;
        modo = modo_antes;
        fase = F_ORDEM;
        limpa();
    }

    // ---- Run: o salao, as moedas de cada mesa, a loja e o fim -------------
    {
        int modo_antes = modo;
        salva_limpa_tudo();
        memset(perfis, 0, sizeof perfis);
        snprintf(perfis[0].nome, sizeof perfis[0].nome, "T");
        perfis[0].conq = ~0ull;                      // as conquistas ja feitas: os cards aqui sao so dos chefes
        perfil_atual = 0; perfis_lidos = true;
        des_dif = 0;
        des_nova_run();
        int d2 = 0, d4 = 0, d6 = 0, d8 = 0;
        for (int i = 0; i < run.n_col; i++) {
            d2 += run.col[i].tipo == D_D2; d4 += run.col[i].tipo == D_D4; d6 += run.col[i].tipo == D_D6; d8 += run.col[i].tipo == D_D8;
        }
        CONFERE(run.n_col == 13 && d2 == 2 && d4 == 4 && d6 == 6 && d8 == 1 && run.moedas == DES_MOEDAS,
                "run nova: %d dados (%d, %d, %d, %d), %d moedas", run.n_col, d2, d4, d6, d8, run.moedas);
        // As moedas do comeco: 4 no terreo, e uma a mais a cada andar (14 na Cobertura).
        CONFERE(moedas_iniciais(0) == 4 && moedas_iniciais(1) == 5 && moedas_iniciais(2) == 6
                && moedas_iniciais(N_NIVEIS) == 4 + N_NIVEIS, "moedas do comeco: %d %d %d ... %d",
                moedas_iniciais(0), moedas_iniciais(1), moedas_iniciais(2), moedas_iniciais(N_NIVEIS));
        // O salao: dois oponentes, o facil e o dificil, e o chefe; sem repetir.
        CONFERE(mesas_do_salao() == 3 && run.no[0].tipo == NO_FACIL && run.no[1].tipo == NO_DIFICIL
                && run.no[2].tipo == NO_CHEFE && run.no[2].perso == PERSO_CHEFE0 && run.no[3].tipo == NO_VAZIO
                && run.no[0].perso != run.no[1].perso && run.no[1].perso != 0, "salao verde");
        amuleto_escolhido(0);
        CONFERE(fase == F_RLOJA && run.estado == R_LOJA_INI && am_conta(run_amuletos()) == 1, "a loja da entrada");
        loja_sai();
        CONFERE(fase == F_MAPA && run.estado == R_MAPA && run.passo == 0, "da loja da entrada, o mapa");
        // A cortina: fecha sobre a loja, segura as luzes do salao enquanto
        // nao abre; qualquer tecla pula a cortina e o salao acendendo.
        {
            CONFERE(t_cort >= 0 && t_luz == LUZ_T, "da loja para o salao novo: a cortina (t %.2f, luz %.2f)", t_cort, t_luz);
            for (int i = 0; i < 30; i++) dado_passo(1 / 60.0f);
            CONFERE(t_cort > 0 && t_luz == LUZ_T, "com a cortina passando, o salao espera para acender (luz %.2f)", t_luz);
            t_elev = 0; bolsa_pop = -1;              // o elevador da tela de antes ja chegou
            key_event_t e = { .key = 'x' };
            dado_tecla(&e);
            CONFERE(t_cort < 0 && t_luz == 0 && fase == F_MAPA, "qualquer tecla pula a cortina e acende o salao (t %.2f, luz %.2f)", t_cort, t_luz);
        }
        // Cada mesa vencida paga a tabela e abre a loja; o chefe deixa antes um
        // amuleto (o primeiro, incomum).
        static const int VALE[DES_MESAS] = { 3, 5, 6 };
        for (int p = 0; p < DES_MESAS; p++) {
            CONFERE(run.passo == p && fase == F_MAPA, "mesa %d: passo %d, fase %d", p, run.passo, fase);
            des_comeca_partida();
            if (p == DES_MESAS - 1) {                // Pedagio: o chefe comeca com 10 fichas a menos
                int sem = J[1].fichas;
                run_poe_amuleto(A_PEDAGIO);
                des_comeca_partida();
                CONFERE(J[1].fichas == sem - 10, "Pedagio: %d, sem ele %d", J[1].fichas, sem);
            }
            int m = run.moedas;
            venc_partida = 0;
            des_resultado();
            int extra = run.colar + run.juros + run.taca + run.dourado + run.bolsa_ganho;   // o do amuleto escolhido (o Cofre...)
            CONFERE(run.moedas == m + VALE[p] + extra && run.ganho == VALE[p] && run.estado == R_VENCEU,
                    "mesa %d pagou %d (%d da mesa)", p, run.moedas - m, run.ganho);
            run_t r;
            CONFERE(des_carrega(&r) && r.estado == R_VENCEU, "a vitoria nao ficou salva");
            des_apos_fim();
            if (p == DES_MESAS - 1) {            // o Crupie vencido pela 1a vez: o D20 e o pedaco dele, em cards
                novidade_t pc[PEDACO_MAX];
                int npc = pedaco(0, CH_CRUPIE, pc);
                CONFERE(fase == F_NOVIDADES && n_nov == 1 + npc && nov[0].k == NV_DADO && nov[0].v == D_D20 && !nov_pronto(),
                        "o chefe devia mostrar o D20 e o pedaco dele (fase %d, %d cards)", fase, n_nov);
                nov_tudo();                      // TAB: todos vistos, esperando na fileira
                CONFERE(fase == F_NOVIDADES && nov_parado() && !nov_pronto() && nov_sel == 0,
                        "TAB devia deixar os cards na fileira, esperando, sem ir ao resumo");
                nov_passo();
                nov_tecla(KEY_RIGHT);            // as setas escolhem o card
                CONFERE(nov_sel == 1 && nov_parado(), "a seta devia escolher o 2o card (%d)", nov_sel);
                nov_tecla(KEY_LEFT); nov_tecla(KEY_LEFT);
                CONFERE(nov_sel == n_nov - 1, "a seta para tras devia dar a volta (%d de %d)", nov_sel, n_nov);
                nov_tecla('d');                  // A e D tambem escolhem (como nas outras telas)
                CONFERE(nov_sel == 0, "o D devia escolher o proximo (%d)", nov_sel);
                CONFERE(tipo_em_foco() == D_D20, "I nas Novidades: o dado do card escolhido (%d)", tipo_em_foco());
                int nd = -1;                     // um card que nao e dado: sem detalhes
                for (int q = 0; q < n_nov && nd < 0; q++) if (nov[q].k != NV_DADO) nd = q;
                if (nd >= 0) { nov_sel = nd; CONFERE(tipo_em_foco() == -1, "I num card que nao e dado devia nao abrir nada"); }
                nov_tecla('a');
                CONFERE(nov_sel == (nd >= 0 ? nd - 1 + n_nov : n_nov - 1) % n_nov, "o A devia escolher o anterior (%d)", nov_sel);
                t_fase += 30;                    // parado nao segue sozinho
                CONFERE(nov_parado() && !nov_pronto(), "os cards na fileira deviam esperar o jogador");
                nov_tecla(KEY_ENTER);            // ENTER: o resumo
                CONFERE(fase == F_NOVIDADES && nov_pronto() && !nov_parado(), "ENTER na fileira devia abrir o resumo");
                nov_tecla(KEY_ENTER);            // segue
                CONFERE(fase == F_RAMULETO && run.am_volta == AV_CHEFE && RAR_AMULETO[run.am_oferta[0]] == AMR_INCOMUM,
                        "o chefe devia deixar um incomum (fase %d)", fase);
                amuleto_escolhido(cursor);
            }
            CONFERE(fase == F_RLOJA && run.estado == R_LOJA, "mesa %d: depois, a loja (fase %d)", p, fase);
            loja_sai();
        }
        CONFERE(run.andar == 1 && run.passo == 0 && fase == F_MAPA && run.no[2].perso == PERSO_CHEFE0 + 1,
                "depois do Crupie, o Salao Vermelho (andar %d)", run.andar);
        CONFERE(t_cort >= 0, "o Salao Vermelho tambem abre com a cortina");
        t_cort = -1;
        CONFERE(perfis[0].partidas == 3 && (perfis[0].marcos & 1) && dado_liberado(D_D20) && !dado_liberado(D_LASTRO),
                "vencer o Crupie devia abrir o D20 (partidas %d)", perfis[0].partidas);
        // Cofre (1 a cada 3 moedas, sem limite) e Taca (1 a cada 3 rodadas vencidas).
        run_poe_amuletos(1u << A_COFRE | 1u << A_TACA);
        des_comeca_partida();
        run.moedas = 12; des_rod_vencidas = 7; venc_partida = 0;
        des_resultado();
        CONFERE(run.ganho == 5 && run.juros == 4 && run.taca == 2 && run.moedas == 12 + 11,
                "Cofre e Taca: mesa %d, Cofre %d, Taca %d", run.ganho, run.juros, run.taca);
        run.moedas = 40; des_comeca_partida(); venc_partida = 0; des_resultado();
        CONFERE(run.juros == 13, "Cofre sem limite: 40 moedas rendem %d", run.juros);
        // Colar de Perolas (o amuleto 33: alem dos 32 bits): 2 moedas por mesa
        // vencida, e a run salva o guarda.
        run_poe_amuletos(AM_BIT(A_COLAR) | AM_BIT(A_COFRE));
        CONFERE(run.amuletos_x == 1 && (run_amuletos() >> A_COLAR & 1) && am_conta(run_amuletos()) == 2,
                "Colar no bit 32: %d", run.amuletos_x);
        run.moedas = 12; des_comeca_partida(); venc_partida = 0; des_resultado();
        CONFERE(run.ganho == 5 && run.colar == 2 && run.juros == 4 && run.moedas == 12 + 11 && saque_total() == 11,
                "Colar: mesa %d, Colar %d, Cofre %d (moedas %d)", run.ganho, run.colar, run.juros, run.moedas);
        CONFERE((amul[0] >> A_COLAR & 1) && NIVEL_AMULETO[A_COLAR] == 0 && RAR_AMULETO[A_COLAR] == AMR_COMUM
                && amuleto_liberado(A_COLAR), "Colar: na partida, comum e aberto desde o comeco");
        {
            run_t r;
            des_salva();
            CONFERE(des_carrega(&r) && (amul_t)r.amuletos_x << 32 == AM_BIT(A_COLAR) && r.colar == 2,
                    "Colar salvo e carregado (x %d, colar %d)", r.amuletos_x, r.colar);
        }
        run_poe_amuletos(0); des_comeca_partida(); venc_partida = 0; des_resultado();
        CONFERE(run.colar == 0, "sem o Colar, nada: %d", run.colar);
        // A mao comprada vem em ordem: de menos lados para mais, os iguais juntos.
        {
            static const uint8_t T[10] = { D_D20, D_D6, D_D2, D_D8, D_D4, D_D12, D_D6, D_D4, D_D20, D_D2 };
            static jogador_t guarda;
            guarda = J[0];
            jogador_t pj = J[0];
            pj.n_col = 10;
            for (int i = 0; i < 10; i++) pj.col[i] = (peca_t){ .tipo = T[i] };
            bool ok = true;
            for (int vez_ = 0; vez_ < 20 && ok; vez_++) {
                for (int i = 0; i < 10; i++) pj.onde[i] = NA_BOLSA;
                pj.n_mao = 0;
                J[0] = pj;
                compra(&J[0]);
                pj = J[0];
                for (int i = 1; i < pj.n_mao; i++)
                    ok &= TIPO[pj.col[pj.mao[i - 1]].tipo].lados <= TIPO[pj.col[pj.mao[i]].tipo].lados;
            }
            J[0] = guarda;
            CONFERE(ok && pj.n_mao >= 6, "a mao devia vir do d2 ao d20 (%d dados)", pj.n_mao);
        }
        // O pop-up da bolsa: abre a do oponente, a partida espera, qualquer tecla fecha.
        {
            bolsa_abre(1);
            float tf = t_fase;
            int f0 = fase;
            for (int i = 0; i < 30; i++) dado_passo(1 / 60.0f);
            CONFERE(bolsa_pop == 1 && t_fase == tf && fase == f0, "pop-up aberto: a partida devia esperar (%.2f -> %.2f)", tf, t_fase);
            key_event_t e = { .key = 'x' };
            dado_tecla(&e);
            CONFERE(bolsa_pop < 0 && fase == f0, "qualquer tecla fecha o pop-up (pop %d)", bolsa_pop);
        }
        // Selo de Divida: o chefe deixa o incomum a escolher e mais um sorteado
        // (comum ou incomum); depois, a loja.
        run_poe_amuletos(1u << A_SELO | 1u << A_PEDAGIO);
        run.andar = 0; gera_andar(); run.passo = DES_MESAS - 1;
        run.estado = R_VENCEU;
        des_pos_vitoria();
        CONFERE(fase == F_RAMULETO && run.estado == R_AMULETO && run.am_volta == AV_CHEFE && !run.am_novo,
                "chefe: sem amuleto (fase %d)", fase);
        for (int i = 0; i < 3; i++)
            CONFERE(run.am_oferta[i] < A_N && RAR_AMULETO[run.am_oferta[i]] == AMR_INCOMUM,
                    "o primeiro chefe devia deixar incomuns: %d", run.am_oferta[i]);
        int esc = run.am_oferta[cursor];
        amuleto_escolhido(cursor);
        int sel = run.am_oferta[1];
        CONFERE(fase == F_RAMULETO && run.am_volta == AV_SELO && cursor == 1 && sel < A_N
                && run.am_oferta[0] == 0xFF && run.am_oferta[2] == 0xFF
                && (RAR_AMULETO[sel] == AMR_COMUM || RAR_AMULETO[sel] == AMR_INCOMUM) && (run_amuletos() >> esc & 1),
                "Selo: o segundo amuleto (fase %d, volta %d, %d)", fase, run.am_volta, sel);
        run_t r2;
        CONFERE(des_carrega(&r2) && r2.estado == R_AMULETO && r2.am_volta == AV_SELO, "Selo: o segundo nao ficou salvo");
        amuleto_escolhido(1);
        CONFERE(am_conta(run_amuletos()) == 4 && (run_amuletos() >> sel & 1) && !run.am_selo && fase == F_RLOJA,
                "Selo: depois do segundo, a loja (fase %d, %d amuletos)", fase, am_conta(run_amuletos()));
        // O segundo chefe e o Barao da Cobertura deixam raros; o Barao antes dela, nada.
        run.andar = 1;
        CONFERE(chefe_deixa_amuleto(), "o segundo chefe devia deixar amuleto");
        oferece_amuleto(AV_CHEFE);
        for (int i = 0; i < 3; i++)
            CONFERE(run.am_oferta[i] < A_N && RAR_AMULETO[run.am_oferta[i]] == AMR_RARO, "o segundo chefe: raros");
        run.andar = 2; run.dificuldade = CORINGA_DESDE - 1;
        CONFERE(!chefe_deixa_amuleto() && fim_da_run(), "o Barao antes do Nivel 5 fecha a run, sem amuleto");
        run.dificuldade = CORINGA_DESDE;
        CONFERE(chefe_deixa_amuleto() && !fim_da_run(), "o Barao do Nivel 5 deixa amuleto (o Coringa vem depois)");
        run.dificuldade = N_NIVEIS;
        CONFERE(chefe_deixa_amuleto() && !fim_da_run(), "o Barao da Cobertura deixa amuleto");
        run.dificuldade = 0; run.andar = 0;
        // Cinco lugares: o sexto pede troca. Voltar devolve a escolha; trocar tira o escolhido.
        run_poe_amuletos(1u << A_BOLSA | 1u << A_OURO | 1u << A_PENA | 1u << A_COURACA | 1u << A_COFRE);
        oferece_amuleto(AV_CHEFE);
        cursor = 2;
        int novo = run.am_oferta[2];
        amuleto_escolhido(2);
        CONFERE(run.am_novo == novo + 1 && fase == F_RAMULETO && am_conta(run_amuletos()) == 5 && run.estado == R_AMULETO,
                "troca: o novo devia esperar (am_novo %d)", run.am_novo);
        CONFERE(des_carrega(&r2) && r2.am_novo == novo + 1, "troca: nao ficou salva");
        amuleto_desiste();
        CONFERE(!run.am_novo && fase == F_RAMULETO && cursor == 2, "troca: voltar devia devolver a escolha");
        amuleto_escolhido(2);
        amuleto_troca(A_OURO);
        CONFERE(am_conta(run_amuletos()) == 5 && !(run_amuletos() >> A_OURO & 1) && (run_amuletos() >> novo & 1)
                && !run.am_novo && fase == F_RLOJA, "troca: o Ouro devia sair e o %d entrar", novo);
        // Todos tem raridade (menos o Ima, que virou parte da Couraca); os que voltaram, nas que foram escolhidas.
        for (int a = 0; a < A_N; a++) CONFERE(amuleto_no_jogo(a) == (a != A_IMA), "amuleto %d: raridade errada", a);
        CONFERE(RAR_AMULETO[A_FERRADURA] == AMR_RARO && RAR_AMULETO[A_COROA] == AMR_INCOMUM
                && RAR_AMULETO[A_PRENSA] == AMR_INCOMUM && RAR_AMULETO[A_CUPOM] == AMR_COMUM
                && RAR_AMULETO[A_TACA] == AMR_COMUM && RAR_AMULETO[A_CORINGA] == AMR_INCOMUM
                && RAR_AMULETO[A_DUPLA] == AMR_COMUM, "raridade dos que voltaram");
        // Os de nivel so saem depois de abertos: no Normal, nem a Ferradura nem a Dupla.
        run_poe_amuletos(0);
        for (int i = 0; i < 300; i++) {
            uint8_t a;
            sorteia_amuletos(&a, 1, AMR(AMR_COMUM) | AMR(AMR_INCOMUM) | AMR(AMR_RARO));
            CONFERE(a < A_N && amuleto_liberado(a), "sorteou amuleto fechado: %d", a);
        }
        // Depois do Barao: do Nivel 5, o salao do Coringa (so ele); antes, a
        // run acaba ali, sem moedas.
        static const int DIFS[] = { CORINGA_DESDE - 1, CORINGA_DESDE, N_NIVEIS };
        for (unsigned di = 0; di < sizeof DIFS / sizeof DIFS[0]; di++) {
            int dif = DIFS[di];
            run.dificuldade = (uint8_t)dif;
            run.andar = DES_ANDARES - 1; gera_andar(); run.passo = DES_MESAS - 1;
            des_comeca_partida();
            int m = run.moedas;
            venc_partida = 0; des_venceu_run = false;
            des_resultado();
            if (dif < CORINGA_DESDE) {
                CONFERE(run.moedas == m && !run.ganho, "o Barao antes do Nivel 5 nao paga: %d", run.moedas - m);
                des_apos_fim();
                CONFERE(fase == F_RFIM && des_venceu_run, "dificuldade %d: a run devia acabar no Barao", dif);
                continue;
            }
            CONFERE(run.moedas == m + 21, "o Barao com o Coringa depois paga 21: %d", run.moedas - m);
            run_poe_amuletos(0);
            des_apos_fim();
            for (int q = 0; q < 4 && fase == F_NOVIDADES; q++) { nov_tudo(); nov_tecla(KEY_ENTER); }   // o pedaco do Barao, se abriu
            CONFERE(fase == F_RAVISO, "Barao do Nivel %d: antes do amuleto, o aviso (fase %d)", dif, fase);
            for (int i = 0; i < 2 && fase == F_RAVISO; i++) des_tecla(KEY_ENTER, 0);   // a frase toda, e segue
            CONFERE(fase == F_RAMULETO && RAR_AMULETO[run.am_oferta[0]] == AMR_RARO, "Barao do Nivel %d: raro", dif);
            amuleto_escolhido(cursor);
            CONFERE(fase == F_RLOJA, "Barao do Nivel %d: a loja", dif);
            loja_sai();
            CONFERE(run.andar == DES_ANDAR_FINAL && run.passo == 0 && mesas_do_salao() == 1
                    && run.no[0].tipo == NO_CHEFE && run.no[0].perso == PERSO_CORINGA && fase == F_MAPA,
                    "Nivel %d: devia abrir o salao do Coringa (andar %d, fase %d)", dif, run.andar, fase);
            run_t rr2;
            CONFERE(des_carrega(&rr2) && rr2.andar == DES_ANDAR_FINAL, "o salao do Coringa devia ficar salvo");
            run.no[0].semente = 4242;
            des_comeca_partida();
            CONFERE(reg_op == REG_CORINGA && nivel_jog[1] == (dif >= MESTRE_DESDE[DES_ANDAR_FINAL] ? 3 : dif >= CORINGA_SOME ? 2 : 0),
                    "Coringa: trunfo %d, nivel %d", reg_op, nivel_jog[1]);
            int fracos = 0, bons = 0, fechados = 0;   // a bolsa dele: sem dados de saida, so do tema
            for (int i = 0; i < J[1].n_col; i++) {
                int t = J[1].col[i].tipo;
                fracos += t == D_D2 || t == D_D4 || t == D_D6;
                bons += t == D_D20 || t == D_ESCUDO || t == D_LASER;
                fechados += !dado_liberado(t);
            }
            CONFERE(fracos == 0 && bons >= 3, "Coringa: bolsa com %d dados fracos e %d bons", fracos, bons);
            CONFERE(J[1].n_col == 13 + dif - CORINGA_DESDE
                    && (dif == N_NIVEIS || !fechados), "Coringa no %d: %d dados (%d fechados)", dif, J[1].n_col, fechados);
            m = run.moedas;
            venc_partida = 0;
            des_resultado();
            CONFERE(run.moedas == m, "o Coringa nao paga: fecha a run");
            des_apos_fim();
            CONFERE(fase == F_RFIM && des_venceu_run, "vencer o Coringa devia fechar a run");
        }
        // ESC ESC no meio de uma partida da run: conta como derrota e a run
        // acaba (antes, continuar recomecava a mesma mesa do zero). Na tela da
        // ultima rodada, a partida ja decidida termina com o resultado real.
        {
            des_comeca_partida();
            CONFERE(fase == F_ORDEM && des_abandono(), "partida da run: ESC devia abandonar");
            trata_esc();
            CONFERE(t_sair >= 0 && fase == F_ORDEM, "o primeiro ESC so avisa (fase %d)", fase);
            trata_esc();
            CONFERE(fase == F_FIM && venc_partida == 1 && des_saiu && !des_tem_run(),
                    "o segundo ESC devia perder a mesa e apagar a run (fase %d, venc %d)", fase, venc_partida);
            trata_tecla(KEY_ENTER);
            CONFERE(fase == F_RFIM && !des_venceu_run, "depois de sair, o fim da run (fase %d)", fase);
            // No meio da partida, mesmo ganhando: derrota.
            des_comeca_partida();
            rodada = 3; J[0].fichas = 70; J[1].fichas = 20; pote = 0; venc_mao = 0; fase = F_RESULTADO;
            trata_esc(); trata_esc();
            CONFERE(fase == F_FIM && venc_partida == 1 && des_saiu, "sair na rodada 3 ganhando ainda e derrota (venc %d)", venc_partida);
            // Na tela da ultima rodada, ja decidida: o resultado de verdade.
            run.estado = R_PARTIDA; des_salva();
            des_comeca_partida();
            rodada = DES_RODADAS; J[0].fichas = 70; J[1].fichas = 20; pote = 0; venc_mao = 0; fase = F_RESULTADO;
            trata_esc(); trata_esc();
            CONFERE(fase == F_FIM && venc_partida == 0 && !des_saiu && run.estado == R_VENCEU,
                    "sair na ultima rodada vencida devia vencer a mesa (fase %d, venc %d)", fase, venc_partida);
            // Fora do Desafiante, o ESC ESC de sempre: volta ao menu.
            modo = M_UM; fase = F_ORDEM; t_sair = -1;
            CONFERE(!des_abandono(), "fora do Desafiante nao ha abandono");
        }
        // Os chefes do Nivel 2 vencidos pela primeira vez: cada um abre o seu
        // pedaco do que vem com o Nivel 3, nos cards logo depois da partida (o
        // Crupie e a Dona) ou no fim da run (o Barao, com a dificuldade).
        {
            perfil_t *pf = &perfis[perfil_atual];
            pf->nivel = 2; pf->venceu[2] = 0; pf->chefes[2] = 0; pf->marcos = 3;
            pf->conq = ~0ull;                        // as conquistas ja feitas: aqui so os chefes abrem
            run.dificuldade = 2; run.andar = 0; gera_andar(); run.passo = DES_MESAS - 1;
            int dc = -1, dd = -1;                    // um dado do Crupie e um da Dona
            for (int t = 0; t < D_N; t++)
                if (nivel_do_dado(t) == 3 && marco_do_dado(t) < 0) {
                    if (chefe_do_dado(t) == CH_CRUPIE && dc < 0) dc = t;
                    if (chefe_do_dado(t) == CH_DONA && dd < 0) dd = t;
                }
            // Os adesivos do Nivel 3: a Corrente com o Crupie, o Transparente com o Barao.
            CONFERE(nivel_do_adesivo(AD_CORRENTE) == 3 && chefe_do_adesivo(AD_CORRENTE) == CH_CRUPIE
                    && nivel_do_adesivo(AD_TRANSPARENTE) == 3 && chefe_do_adesivo(AD_TRANSPARENTE) == CH_BARAO, "os adesivos do Nivel 3");
            CONFERE(dc >= 0 && dd >= 0 && !dado_liberado(dc) && !adesivo_liberado(AD_CORRENTE) && !adesivo_liberado(AD_TRANSPARENTE),
                    "Nivel 2: o pedaco do Nivel 3 ainda fechado");
            {                                        // o Relogio de Bolso e de conquista: o amuleto da Dona no Nivel 3 e a Trinca
                novidade_t pdn[PEDACO_MAX];
                int npd = pedaco(2, CH_DONA, pdn), amd = 0, am = -1;
                for (int i = 0; i < npd; i++) if (pdn[i].k == NV_AMULETO) { amd++; am = pdn[i].v; }
                CONFERE(amd == 1 && am == A_TRINCA && cq_do_amuleto(A_RELOGIO) == CQ_RELOGIO_BOLSO,
                        "a Dona do Nivel 2 com %d amuletos (%d)", amd, am);
            }
            J[0].n_col = run.n_col; memcpy(J[0].col, run.col, sizeof run.col);
            venc_partida = 0;
            des_resultado();
            CONFERE(dado_liberado(dc) && !dado_liberado(dd) && adesivo_liberado(AD_CORRENTE) && !adesivo_liberado(AD_TRANSPARENTE)
                    && (pf->chefes[2] & 1) && des_chefe_novo, "o Crupie devia abrir os comuns e o adesivo dele");
            des_apos_fim();
            novidade_t pc[PEDACO_MAX];
            int npc = pedaco(2, CH_CRUPIE, pc);
            CONFERE(fase == F_NOVIDADES && nov_depois == NOVD_CHEFE && n_nov == npc && nov[n_nov - 1].k == NV_ADESIVO,
                    "o Crupie: os cards logo depois (fase %d, %d de %d)", fase, n_nov, npc);
            for (int q = 0; q < 4 && fase == F_NOVIDADES; q++) { nov_tudo(); nov_tecla(KEY_ENTER); }   // a fileira, o resumo, segue
            CONFERE(fase == F_RAMULETO, "depois dos cards do Crupie, o amuleto dele (fase %d)", fase);
            // De novo, ja aberto: sem cards.
            run.andar = 0; gera_andar(); run.passo = DES_MESAS - 1;
            venc_partida = 0; des_resultado();
            CONFERE(!des_chefe_novo, "o Crupie de novo nao abre nada");
            run.andar = 1; gera_andar(); run.passo = DES_MESAS - 1;
            venc_partida = 0; des_resultado();
            CONFERE(dado_liberado(dd) && des_chefe_novo, "a Dona devia abrir o dado dela");
            // O Barao fecha a run: a dificuldade e o pedaco dele (os mais raros e o estilo do andar).
            run.andar = 2; gera_andar(); run.passo = DES_MESAS - 1;
            venc_partida = 0; des_resultado();
            des_apos_fim();
            novidade_t pb[PEDACO_MAX];
            int npb = pedaco(2, CH_BARAO, pb);
            CONFERE(fase == F_RFIM && des_liberou == 3 && n_nov == npb && nov[0].k == NV_DIF && nov[0].v == 3
                    && nov[n_nov - 1].k == NV_ESTILO && nov[n_nov - 1].v == 2,
                    "o Barao: a dificuldade e o pedaco dele (%d cards de %d)", n_nov, npb);
            for (int i = 2; i < n_nov - 1; i++)
                CONFERE(TIPO[nov[i].v].raridade >= TIPO[nov[i - 1].v].raridade, "novidades: os dados fora de ordem (%d)", i);
            trata_tecla(KEY_ENTER);
            CONFERE(fase == F_NOVIDADES && !nov_pronto(), "ENTER no fim da run devia abrir as novidades (fase %d)", fase);
            int toques = 0;
            while (!nov_parado() && toques < 100) { nov_tecla(KEY_ENTER); toques++; }
            CONFERE(nov_parado() && !nov_pronto() && toques <= 3 * n_nov + 1,
                    "ENTER devia levar card a card ate a fileira, esperando (%d toques)", toques);
            nov_tecla(KEY_ENTER);
            CONFERE(nov_pronto(), "ENTER na fileira devia abrir o resumo");
            nov_tecla(KEY_ENTER);
            CONFERE(fase == F_CREDITOS, "do resumo, os creditos (fase %d)", fase);
            // Sem nada novo (o Nivel 2 ja vencido antes, sem subir): direto aos creditos.
            pf->nivel = 5; pf->venceu[2] = 1;
            encerra_run(true);
            CONFERE(n_nov == 0, "nada abriu: sem novidades (%d)", n_nov);
            trata_tecla(KEY_ENTER);
            CONFERE(fase == F_CREDITOS, "sem novidades, direto aos creditos (fase %d)", fase);
            // Os perfis de antes dos chefes (PER4) voltam iguais, sem chefe anotado.
            perfil_4_t v4[N_PERFIS];
            static char b4[8 + 2 * sizeof v4 + 1];
            memset(v4, 0, sizeof v4);
            snprintf(v4[0].nome, sizeof v4[0].nome, "QUATRO");
            v4[0].nivel = 4; v4[0].venceu[3] = 2; v4[0].runs = 9; v4[0].marcos = 1;
            memcpy(b4, "PER40", 5);
            hex_de(v4, sizeof v4, b4 + 5);
            salva_grava("perfis", b4);
            perfis_lidos = false; perfis_le();
            CONFERE(perfil_atual == 0 && !strcmp(perfis[0].nome, "QUATRO") && perfis[0].nivel == 4 && perfis[0].venceu[3] == 2
                    && perfis[0].runs == 9 && perfis[0].marcos == 1 && !perfis[0].chefes[4] && dado_liberado(D_GATUNO)
                    && !dado_liberado(D_INVEJOSO), "perfil PER4: nivel %d", perfis[0].nivel);
        }
        // A run de antes desta estrutura nao abre: comeca outra.
        salva_grava(chave_run(), "DES2zz");
        CONFERE(!des_tem_run(), "run salva de antes devia ficar para tras");
        salva_limpa_tudo();
        memset(perfis, 0, sizeof perfis);
        perfil_atual = -1;
        modo = modo_antes;
    }

    // ---- A loja: vitrine, trocar a vitrine, tirar um dado ------------------
    {
        int modo_antes = modo;
        salva_limpa_tudo();
        memset(perfis, 0, sizeof perfis);
        snprintf(perfis[0].nome, sizeof perfis[0].nome, "T");
        perfil_atual = 0; perfis_lidos = true;
        des_dif = 0;
        des_nova_run();
        amuleto_escolhido(0);
        run_poe_amuletos(0);
        CONFERE(fase == F_RLOJA && n_vitrine() == (run.dois_adesivos ? 1 : 2) && n_vitrine() + n_adesivos_loja() == 3,
                "a loja da entrada: %d dados e %d adesivos", n_vitrine(), n_adesivos_loja());
        // Precos: 3, 4, 6 e 9 pela raridade; o D12 liso, 2 a mais
        // (o D20 nao se vende).
        CONFERE(preco_run(D_FICHAS) == 3 && preco_run(D_PAR) == 4 && preco_run(D_D12) == 6 + LISO_A_MAIS
                && preco_run(D_D8) == 4,
                "precos %d %d %d %d", preco_run(D_FICHAS), preco_run(D_PAR), preco_run(D_D12), preco_run(D_D8));
        // Sem moedas: nada sai, e o cartao treme.
        int n = run.n_col;
        run.moedas = 0;
        cursor = 0;
        loja_tecla(KEY_ENTER, 0);
        CONFERE(run.n_col == n && !run.levou[0] && t_lj_nega[0] > 0, "comprou sem moedas");
        // Com moedas: o dado vai para a bolsa (uma vez so).
        run.moedas = 30;
        peca_t v0 = run.vitrine[0];
        int pr = preco_run(v0.tipo);
        loja_tecla(KEY_ENTER, 0);
        CONFERE(run.n_col == n + 1 && run.col[n].tipo == v0.tipo && run.levou[0] && run.moedas == 30 - pr
                && bolsa_voando == 1, "compra: %d dados, %d moedas", run.n_col, run.moedas);
        loja_compra(0);
        CONFERE(run.n_col == n + 1 && run.moedas == 30 - pr, "comprou duas vezes");
        // A vitrine sai do sorteio da run: a mesma na volta.
        peca_t v1 = run.vitrine[1];
        monta_vitrine();
        CONFERE(run.vitrine[0].tipo == v0.tipo && run.vitrine[1].tipo == v1.tipo, "vitrine mudou sem trocar");
        run.levou[0] = 1;
        // Trocar a vitrine: 1, depois 2, 3...; volta a 1 na loja seguinte.
        int m = run.moedas;
        loja_troca();
        CONFERE(run.moedas == m - 1 && run.trocas == 1 && !run.levou[0] && preco_troca() == 2, "troca 1");
        loja_troca();
        CONFERE(run.moedas == m - 3 && preco_troca() == 3, "troca 2: %d", run.moedas);
        run_t r;
        CONFERE(des_carrega(&r) && r.vitrine[0].tipo == run.vitrine[0].tipo && r.trocas == 2, "a vitrine nao ficou salva");
        monta_loja_run();
        CONFERE(preco_troca() == 1, "a troca devia voltar a 1 na loja seguinte");
        // Tirar um dado: 3, 5, 7... na run inteira; a bolsa nao fica com menos de 5.
        run.moedas = 200;
        n = run.n_col;
        loja_tira_abre();
        CONFERE(lj_tirando, "tirar devia abrir a bolsa");
        #define TIRA(i) do { loja_tira(i); loja_passo(LJ_TIRA_T + 0.01f); loja_passo(1.0f); } while (0)
        loja_tira(0);
        CONFERE(run.n_col == n && t_lj_tira > 0, "tirar: so sai quando estoura");
        loja_passo(LJ_TIRA_T + 0.01f);
        CONFERE(run.n_col == n - 1 && run.moedas == 197 && run.remocoes == 1 && preco_remove() == 5, "tirar 1");
        loja_passo(1.0f);
        CONFERE(!lj_tirando, "depois de tirar, a loja devia voltar");
        TIRA(0);
        CONFERE(run.moedas == 192 && preco_remove() == 7, "tirar 2: %d", run.moedas);
        while (run.n_col > BOLSA_MIN) TIRA(0);
        int m2 = run.moedas;
        TIRA(0);
        CONFERE(run.n_col == BOLSA_MIN && run.moedas == m2, "a bolsa ficou abaixo do minimo");
        #undef TIRA
        lj_tirando = false;
        loja_tira_abre();
        CONFERE(!lj_tirando && t_lj_nega[lj_item_tira()] > 0, "no minimo, tirar nao devia abrir");
        // Cartola: 3 na vitrine. Cupom: 1 a menos em tudo, nunca abaixo de 1.
        run_poe_amuleto(A_CARTOLA);
        CONFERE(n_vitrine() == 3, "Cartola: vitrine de %d", n_vitrine());
        run_poe_amuleto(A_CUPOM);
        run.trocas = 0;
        CONFERE(preco_run(D_FICHAS) == 2 && preco_run(D_D12) == 5 + LISO_A_MAIS && preco_troca() == 1,
                "Cupom: %d %d %d", preco_run(D_FICHAS), preco_run(D_D12), preco_troca());
        // ---- O pacote: de dados (Bronze a Diamante) ou de adesivos, meio a meio; 3 dentro, leva 1 ----
        {
            int de_adesivos = 0, por_nivel[2][PN_N] = { { 0 } };
            for (int vit = 1; vit <= 8; vit += 7) {     // depois do 1o oponente e do 8o
                run.vitorias = (uint8_t)vit;
                for (int l = 0; l < 400; l++) {
                    run.lojas = (uint8_t)(l & 0xFF);
                    run.trocas = (uint8_t)(l >> 8);
                    monta_pacote();
                    int g = run.pacote;
                    CONFERE(g <= PAC_ADESIVOS && run.pac_estado == PAC_VENDA, "pacote %d na loja %d", g, l);
                    if (g > PAC_ADESIVOS) break;
                    if (g == PAC_ADESIVOS) {     // o de adesivos: 3 abertos, diferentes
                        de_adesivos++;
                        for (int i = 0; i < PAC_OPCOES; i++) {
                            int a = pac_ad(i);
                            CONFERE(adesivo_liberado(a), "pacote de adesivos com %d", a);
                            for (int k = 0; k < i; k++) CONFERE(pac_ad(k) != a, "pacote com adesivo repetido");
                        }
                        continue;
                    }
                    por_nivel[vit > 1][g]++;
                    for (int i = 0; i < PAC_OPCOES; i++) {   // o de dados: 3 abertos, quaisquer, diferentes
                        int t = run.pac_op[i].tipo;
                        CONFERE(no_pacote(t), "pacote de %s com %s", NOME_PACOTE[g], TIPO[t].nome);
                        for (int k = 0; k < i; k++) CONFERE(run.pac_op[k].tipo != t, "pacote com %s repetido", TIPO[t].nome);
                    }
                }
            }
            run.trocas = 0;
            CONFERE(de_adesivos > 800 * 0.4 && de_adesivos < 800 * 0.6, "pacotes de adesivos: %d de 800", de_adesivos);
            // Depois do 1o oponente, quase so Bronze; depois do 8o, nenhum Bronze e Diamante na maioria.
            int n1 = 0, n8 = 0;
            for (int g = 0; g < PN_N; g++) { n1 += por_nivel[0][g]; n8 += por_nivel[1][g]; }
            CONFERE(por_nivel[0][PN_BRONZE] > n1 * 0.6 && por_nivel[0][PN_DIAMANTE] < n1 * 0.05
                    && !por_nivel[1][PN_BRONZE] && por_nivel[1][PN_DIAMANTE] > n8 * 0.45,
                    "niveis: 1o %d %d %d %d, 8o %d %d %d %d", por_nivel[0][0], por_nivel[0][1], por_nivel[0][2], por_nivel[0][3],
                    por_nivel[1][0], por_nivel[1][1], por_nivel[1][2], por_nivel[1][3]);
            run.vitorias = 0;
        }
        // A Etiqueta: com uma colada na bolsa (e aberta), todo pacote de adesivos
        // traz, alem das cartas de sempre, uma Etiqueta (as de sempre saem sem ela);
        // sem nenhuma na bolsa, o pacote fica como era. Com a Caixa de Papelao, 5 cartas.
        {
            run_t r0 = run;
            uint8_t nv0 = perfis[0].nivel;
            perfis[0].nivel = N_NIVEIS;
            run.bolsa = B_PANO;
            int com = 0, sem = 0, rep = 0, extra_sem = 0, caixa = 0;
            for (int etq = 0; etq < 2; etq++) {
                run.n_col = 0;
                run.col[run.n_col++] = nova_peca(D_D6);
                run.col[run.n_col++] = nova_peca(D_D8);
                if (etq) ad_cola(&run.col[1], 3, AD_ETIQUETA);
                for (int l = 0; l < 300; l++) {
                    run.lojas = (uint8_t)(l & 0xFF);
                    run.trocas = (uint8_t)(l >> 8);
                    monta_pacote();
                    if (!pacote_de_adesivos()) continue;
                    if (!etq) { sem++; extra_sem += pac_n() != PAC_OPCOES || pac_etiqueta_extra(); continue; }
                    com += pac_n() == PAC_OPCOES + 1 && pac_ad(PAC_OPCOES) == AD_ETIQUETA;
                    for (int i = 0; i < PAC_OPCOES; i++) rep += pac_ad(i) == AD_ETIQUETA;
                }
            }
            run.bolsa = B_PAPELAO;
            for (int l = 0; l < 300 && !caixa; l++) {
                run.lojas = (uint8_t)l;
                monta_pacote();
                if (pacote_de_adesivos()) caixa = pac_n() == PAC_MAX + 1 && pac_ad(PAC_MAX) == AD_ETIQUETA && pac_carta_p(PAC_MAX)->ad[0] == AD_ETIQUETA;
            }
            CONFERE(com > 50 && sem > 50 && !rep && !extra_sem && caixa,
                    "Etiqueta extra no pacote: com %d, sem %d, repetida %d, extra sem ter %d, Caixa %d", com, sem, rep, extra_sem, caixa);
            perfis[0].nivel = 0;                         // fechada no perfil: nao vem (mesmo com uma na bolsa)
            CONFERE(!tem_etiqueta_na_bolsa(), "Etiqueta fechada no perfil nao entra no pacote");
            perfis[0].nivel = nv0;
            run = r0;
        }
        {
            // A raridade dentro de cada nivel (com tudo aberto): o Bronze quase so
            // comuns, o Diamante so raros e lendarios.
            perfis[0].nivel = N_NIVEIS;
            int rar[PN_N][4] = { { 0 } };
            for (int nv = 0; nv < PN_N; nv++)
                for (int l = 0; l < 300; l++) {
                    rs = 0x9E3779B9u * (uint32_t)(l + 1) + (uint32_t)nv;
                    peca_t p[PAC_OPCOES];
                    for (int i = 0; i < PAC_OPCOES; i++) { p[i] = sorteia_do_nivel(nv, p, i); rar[nv][TIPO[p[i].tipo].raridade]++; }
                }
            CONFERE(rar[PN_BRONZE][RAR_COMUM] > 600 && !rar[PN_BRONZE][RAR_LENDA] && rar[PN_PRATA][RAR_INCOMUM] > 500
                    && !rar[PN_OURO][RAR_COMUM] && rar[PN_OURO][RAR_RARO] > 500 && rar[PN_DIAMANTE][RAR_LENDA] > 200
                    && !rar[PN_DIAMANTE][RAR_COMUM] && !rar[PN_DIAMANTE][RAR_INCOMUM],
                    "raridade por nivel: bronze %d/%d/%d/%d diamante %d/%d/%d/%d", rar[0][0], rar[0][1], rar[0][2], rar[0][3],
                    rar[3][0], rar[3][1], rar[3][2], rar[3][3]);
            perfis[0].nivel = 0;
        }
        run.pacote = PN_OURO;
        CONFERE(preco_pacote() == PRECO_NIVEL[PN_OURO] - 1, "pacote com Cupom: %d", preco_pacote());   // o Cupom ainda vale
        run_poe_amuletos(0);
        CONFERE(preco_pacote() == PRECO_NIVEL[PN_OURO], "pacote: %d", preco_pacote());
        run.pacote = PAC_ADESIVOS;
        CONFERE(preco_pacote() == PRECO_PAC_ADESIVOS, "pacote de adesivos: %d", preco_pacote());
        // Trocar a loja troca tudo: os dados, os adesivos e o pacote.
        {
            monta_loja_run();
            int muda = 0;
            for (int tr = 0; tr < 8; tr++) {
                int v0 = run.vitrine[0].tipo, a0 = run.adesivo, g0 = run.pacote, o0 = run.pac_op[0].tipo + 256 * run.pac_op[0].ad[0];
                run.moedas = 50;
                loja_troca();
                muda |= (run.vitrine[0].tipo != v0) | (run.adesivo != a0) << 1
                      | (run.pacote != g0 || run.pac_op[0].tipo + 256 * run.pac_op[0].ad[0] != o0) << 2;
                CONFERE(run.pac_estado == PAC_VENDA && !run.ad_vendido && !run.ad_vendido2, "a loja trocada volta inteira a venda");
            }
            CONFERE(muda == 7, "trocar a loja devia trocar os dados, os adesivos e o pacote (%d)", muda);
        }
        do { run.trocas = 0; monta_loja_run(); } while (pacote_de_adesivos());   // um de dados
        peca_t op[PAC_OPCOES];
        memcpy(op, run.pac_op, sizeof op);
        int pr_pac = preco_pacote();
        // Sem moedas: treme e nao abre.
        run.moedas = pr_pac - 1;
        cursor = lj_item_pacote();
        loja_tecla(KEY_ENTER, 0);
        CONFERE(!lj_pac && run.pac_estado == PAC_VENDA && t_lj_nega[lj_item_pacote()] > 0, "abriu o pacote sem moedas");
        // Abre: paga, fica salvo aberto, com as mesmas cartas.
        run.moedas = 20;
        n = run.n_col;
        loja_tecla(KEY_ENTER, 0);
        CONFERE(lj_pac && run.pac_estado == PAC_ABERTO && run.moedas == 20 - pr_pac, "abrir o pacote: %d moedas", run.moedas);
        CONFERE(des_carrega(&r) && r.pac_estado == PAC_ABERTO && r.pac_op[2].tipo == op[2].tipo, "o pacote aberto nao ficou salvo");
        loja_tecla(KEY_ENTER, 0);                // antes de pousar, ENTER so adianta
        CONFERE(lj_pac && run.n_col == n, "ENTER durante a animacao nao devia escolher");
        loja_abriu();                            // saiu e voltou: o pacote aberto de novo
        CONFERE(lj_pac && t_pac >= PAC_RASGA, "voltar devia reabrir o pacote");
        loja_passo(PAC_PRONTO);
        cursor = 2;
        loja_tecla(KEY_ENTER, 0);
        CONFERE(run.n_col == n + 1 && run.col[n].tipo == op[2].tipo && run.pac_estado == PAC_USADO, "levar a 3a carta");
        CONFERE(des_carrega(&r) && r.pac_estado == PAC_USADO && r.n_col == n + 1, "a escolha nao ficou salva");
        loja_passo(PAC_FIM + 0.01f);
        CONFERE(!lj_pac && cursor == lj_item_pacote(), "depois de escolher, a loja devia voltar");
        loja_tecla(KEY_ENTER, 0);
        CONFERE(!lj_pac && run.moedas == 20 - pr_pac, "o pacote abriu duas vezes");
        // O pacote de adesivos: leva a carta, escolhe o dado e o lado, cola de
        // graca (o pacote ja foi pago); voltar do dado volta as cartas.
        do monta_loja_run(); while (!pacote_de_adesivos());
        run.moedas = 10;
        loja_pacote();
        loja_passo(PAC_PRONTO + 0.01f);
        int a_pac = pac_ad(1);
        cursor = 1;
        loja_tecla(KEY_ENTER, 0);
        CONFERE(lj_colando == 1 && cola_ad() == a_pac && run.pac_estado == PAC_ABERTO, "pacote de adesivos: escolher o dado");
        loja_tecla(KEY_BKSP, 0);
        CONFERE(!lj_colando && lj_pac && cursor == 1 && run.pac_estado == PAC_ABERTO, "pacote de adesivos: voltar as cartas");
        loja_tecla(KEY_ENTER, 0);
        int dado_p = cursor;
        loja_tecla(KEY_ENTER, 0);
        int lado_p = ad_lado_min(run.col[dado_p].tipo) + cursor;
        loja_tecla(KEY_ENTER, 0);
        CONFERE(ad_no_lado(&run.col[dado_p], lado_p) == a_pac && run.pac_estado == PAC_USADO && run.moedas == 10 - PRECO_PAC_ADESIVOS,
                "pacote de adesivos: colou o %s no lado %d (%d moedas)", ADESIVO[a_pac].nome, lado_p, run.moedas);
        CONFERE(des_carrega(&r) && r.pac_estado == PAC_USADO && ad_no_lado(&r.col[dado_p], lado_p) == a_pac, "pacote de adesivos: salvo");
        for (int q = 0; q < 120 && lj_colando; q++) loja_passo(1 / 60.0f);
        CONFERE(!lj_pac && !lj_colando && cursor == lj_item_pacote(), "pacote de adesivos: a loja volta");
        // Pular: BACKSPACE vai ao "pular", ENTER confirma; nada entra na bolsa.
        do monta_loja_run(); while (pacote_de_adesivos());
        run.moedas = 20;
        n = run.n_col;
        int pr_pulo = preco_pacote();
        loja_pacote();
        loja_passo(PAC_PRONTO + 0.01f);
        loja_tecla(KEY_BKSP, 0);
        CONFERE(lj_pac && cursor == PAC_OPCOES && run.pac_estado == PAC_ABERTO, "BACKSPACE devia so ir ao pular");
        loja_tecla(KEY_ENTER, 0);
        CONFERE(run.n_col == n && run.pac_estado == PAC_USADO && run.moedas == 20 - pr_pulo, "pular o pacote");
        loja_passo(PAC_FIM + 0.01f);
        // Seguir com uma conquista feita na loja (o Dourado: 15 moedas): o
        // card dela antes; depois, da loja da entrada, o mapa.
        run.moedas = 0; cq_confere();
        n_cq_cards = n_cq_avisos = 0;
        perfis[0].conq &= ~(1ull << CQ_DOURADO);
        run.moedas = CQ_DOURADO_MOEDAS; cq_confere();
        CONFERE(n_cq_cards == 1 && cq_cards[0] == CQ_DOURADO && cq_aberta(CQ_DOURADO) && adesivo_liberado(AD_DOURADO),
                "o Dourado com 15 moedas (%d cards)", n_cq_cards);
        run.estado = R_LOJA_INI;
        loja_tecla(KEY_TAB, 0);
        CONFERE(fase == F_NOVIDADES && nov_depois == NOVD_LOJA && n_nov == 1 && nov[0].k == NV_ADESIVO && nov[0].v == AD_DOURADO
                && nov[0].cq == CQ_DOURADO + 1 && !n_cq_cards && run.estado == R_LOJA_INI,
                "seguir da loja com conquista: o card antes (fase %d, %d cards)", fase, n_nov);
        for (int q = 0; q < 8 && fase == F_NOVIDADES; q++) { nov_tudo(); nov_tecla(KEY_ENTER); }
        CONFERE(fase == F_MAPA && run.estado == R_MAPA && bolsa_voando == 0, "seguir da loja");
        salva_limpa_tudo();
        memset(perfis, 0, sizeof perfis);
        perfil_atual = -1;
        modo = modo_antes;
    }

    // ---- Adesivos: um por lado, o lance, o fim da rodada e a loja -----------
    {
        int modo_antes = modo;
        // Um por lado, meio byte cada, nos 20 lados.
        peca_t p = { .tipo = D_D20 };
        for (int l = 1; l <= AD_LADOS; l++) ad_cola(&p, l, 1 + (l % (AD_N - 1)));
        bool ok = true;
        for (int l = 1; l <= AD_LADOS; l++) ok &= ad_no_lado(&p, l) == 1 + (l % (AD_N - 1));
        CONFERE(ok && ad_quantos(&p) == 20 && !ad_cabe(&p), "adesivos nos 20 lados");
        ad_cola(&p, 7, AD_NADA);
        CONFERE(ad_quantos(&p) == 19 && ad_cabe(&p) && ad_no_lado(&p, 8) == 1 + (8 % (AD_N - 1)), "tirar um adesivo");
        CONFERE(ad_oposto(D_D6, 1) == 6 && ad_oposto(D_D20, 1) == 20 && ad_oposto(D_LASTRO, 4) == 12
                && ad_lado_min(D_LASTRO) == 4 && ad_n_lados(D_SORTE_REVES) == 12, "o lado do avesso e os lados de cada tipo");

        // O lance: Avesso, Remendo, Chumbo.
        int menor, lado, antes;
        peca_t d6 = { .tipo = D_D6 };
        ad_cola(&d6, 1, AD_AVESSO);
        int x = sorteia_peca(D_D6, 0, &d6, sempre_um, &menor, &lado, &antes);
        CONFERE(x == 6 && lado == 6 && antes == 1, "o Avesso no 1 vira 6: %d (lado %d, de %d)", x, lado, antes);
        d6 = (peca_t){ .tipo = D_D6 };
        ad_cola(&d6, 3, AD_REMENDO);
        x = sorteia_peca(D_D6, 0, &d6, sempre_tres, &menor, &lado, &antes);
        CONFERE(x == 5 && lado == 3 && !antes, "o Remendo no 3 vale 5: %d (lado %d)", x, lado);
        // O Previsivel nao rola, mas o lado da escada vira: Avesso no 1 (vira 12), Nota Dez no 2 (vira 12).
        peca_t prev = { .tipo = D_PREVISIVEL };
        ad_cola(&prev, 1, AD_AVESSO);
        ad_cola(&prev, 2, AD_NOTA_DEZ);
        x = sorteia_peca(D_PREVISIVEL, 0, &prev, sempre_tres, &menor, &lado, &antes);
        CONFERE(x == 12 && lado == 12 && antes == 1, "Previsivel com Avesso no 1 vira 12: %d (lado %d, de %d)", x, lado, antes);
        x = sorteia_peca(D_PREVISIVEL, 1, &prev, sempre_tres, &menor, &lado, &antes);
        CONFERE(x == 12 && lado == 12 && antes == 2, "Previsivel com Nota Dez no 2 vira 12: %d (lado %d, de %d)", x, lado, antes);
        x = sorteia_peca(D_PREVISIVEL, 2, &prev, sempre_um, &menor, &lado, &antes);
        CONFERE(x == 3 && lado == 3 && !antes, "Previsivel sem adesivo no 3: %d", x);
        // Reflexivo no lado da escada: rola de novo de verdade, como um d12.
        prev = (peca_t){ .tipo = D_PREVISIVEL };
        ad_cola(&prev, 1, AD_REFLEXIVO);
        {
            lance_t l = lanca_peca(D_PREVISIVEL, 0, &prev, sempre_tres);
            CONFERE(l.reflete && l.x1 == 1 && l.x == 3 && l.lado == 3, "Previsivel com Reflexivo no 1 rola de novo: %d (%d)", l.x, l.x1);
            int vistos = 0;
            for (int i = 0; i < 400; i++) { l = lanca_peca(D_PREVISIVEL, 0, &prev, rola); vistos |= 1 << l.x; }
            CONFERE(vistos == 0x1FFE, "Previsivel com Reflexivo sai de 1 a 12 (%x)", vistos);
            l = lanca_peca(D_PREVISIVEL, 1, &prev, sempre_tres);
            CONFERE(!l.reflete && l.x == 2, "Previsivel no 2, sem Reflexivo: %d", l.x);
        }
        // O Vazio tem um lado so (o do 0): cai sempre nele; o Remendo ali vale sempre 2.
        peca_t vazio = { .tipo = D_VAZIO };
        CONFERE(ad_lado_min(D_VAZIO) == 1 && ad_lado_max(D_VAZIO) == 1 && ad_livres(&vazio) == 1 && lado_mostra(D_VAZIO, 1) == 0
                && lado_do_lance(D_VAZIO, 5, 0) == 1, "o Vazio tem um lado so, o 0");
        ad_cola(&vazio, 1, AD_REMENDO);
        int vz = 0;
        for (int i = 0; i < 60; i++) { x = sorteia_peca(D_VAZIO, 0, &vazio, rola, &menor, &lado, &antes); vz += x == 2 && lado == 1; }
        CONFERE(vz == 60 && !ad_cabe(&vazio), "o Vazio com Remendo: sempre 2, sempre no lado dele (%d de 60)", vz);
        {   // e o adesivo dele age em todo lance (o Confete, valendo)
            int n0 = J[0].n_col;
            J[0].col[n0] = (peca_t){ .tipo = D_VAZIO };
            ad_cola(&J[0].col[n0], 1, AD_CONFETE);
            J[0].n_col++;
            limpa(); joga_ad(0, n0, 0); desfecho_t dv = fim();
            CONFERE(F[0].lado[0] == 1 && ad_fila(0, 0) == AD_CONFETE && dv.total[0] > 0,
                    "o Vazio: o adesivo do lado dele age (lado %d, total %d)", F[0].lado[0], dv.total[0]);
            J[0].n_col--;
        }
        x = sorteia_peca(D_SORTE_REVES, 0, NULL, rola_sr, &menor, &lado, &antes);
        lances_sr[0] = 9; lances_sr[1] = 4; li_sr = 0;
        x = sorteia_peca(D_SORTE_REVES, 0, NULL, rola_sr, &menor, &lado, &antes);
        CONFERE(x == 5 && lado == 9, "Sorte/Reves: o lado e o da Sorte (%d, lado %d)", x, lado);
        d6 = (peca_t){ .tipo = D_D6 };
        ad_cola(&d6, 6, AD_CHUMBO);
        int seis = 0, N = 6000;
        for (int i = 0; i < N; i++) { sorteia_peca(D_D6, 0, &d6, rola, &menor, &lado, &antes); seis += lado == 6; }
        CONFERE(seis > N * 0.41 && seis < N * 0.48, "o Chumbo no 6: %d de %d (esperado ~44%%)", seis, N);
        // Dois Chumbos (o maximo): cada um sai um terco das vezes (e mais o que rolar); o resto, normal.
        ad_cola(&d6, 2, AD_CHUMBO);
        int dois = 0, fora = 0;
        seis = 0;
        for (int i = 0; i < N; i++) {
            sorteia_peca(D_D6, 0, &d6, rola, &menor, &lado, &antes);
            seis += lado == 6; dois += lado == 2; fora += lado != 2 && lado != 6;
        }
        CONFERE(fora > N * 0.19 && fora < N * 0.26 && seis > N * 0.35 && seis < N * 0.43 && dois > N * 0.35 && dois < N * 0.43,
                "dois Chumbos (2 e 6): %d e %d de %d, %d fora", dois, seis, N, fora);
        CONFERE(!ad_cabe_o(&d6, AD_CHUMBO) && ad_cabe_o(&d6, AD_CONFETE) && ad_conta(&d6, AD_CHUMBO) == 2,
                "no maximo dois Chumbos por dado");

        // A fila: a sequencia nao ve o dado no lado do Transparente (como a Ponte);
        // o lado que conta e o de cima no fim.
        // (Na partida rapida: sem amuletos nem trunfos no meio da conta.)
        modo = M_UM;
        memset(J, 0, sizeof J);
        J[0].n_col = 6;
        J[0].col[0] = (peca_t){ .tipo = D_D8 };
        J[0].col[1] = (peca_t){ .tipo = D_D6 };
        ad_cola(&J[0].col[1], 2, AD_TRANSPARENTE);
        limpa();
        joga_ad(0, 0, 5);
        joga_ad(0, 1, 2);
        CONFERE(F[0].est[1] == V_VALIDO && F[0].est[0] == V_VALIDO, "o Transparente no 2: nem cai nem derruba o 5: %d %d", F[0].est[0], F[0].est[1]);
        joga(0, D_D6, 4);                          // o seguinte compara com o 5, de antes dele
        CONFERE(F[0].est[2] == V_ANULADO && F[0].est[0] == V_ANULADO && F[0].est[1] == V_VALIDO,
                "depois do Transparente, o 4 compara com o 5 e cai com ele: %d %d %d", F[0].est[0], F[0].est[1], F[0].est[2]);
        CONFERE(risco(0) >= 0, "risco depois do Transparente");
        limpa();
        joga_ad(0, 0, 5);
        joga_ad(0, 1, 2);
        joga(1, D_LASER, 6);
        {
            desfecho_t dl = fim();
            CONFERE(dl.est[0][1] == V_ANULADO, "o Transparente nao protege de outro dado: o Laser derruba (%d)", dl.est[0][1]);
        }
        limpa();
        joga_ad(0, 0, 5);
        F[0].n = 2; F[0].idx[1] = 1; F[0].tipo[1] = D_D6;   // o proximo: o d6 com o Transparente no 2
        CONFERE(risco(0) == 50, "o d6 contra o 5: cai no 1, 3 e 4 (o 2 e o Transparente): risco %d", risco(0));
        // O Trevo com 4 no lado do Transparente: a sequencia nao o ve, vale 12, e a etiqueta diz.
        J[0].col[3] = (peca_t){ .tipo = D_TREVO };
        ad_cola(&J[0].col[3], lado_do_lance(D_TREVO, 4, 0), AD_TRANSPARENTE);
        limpa();
        joga_ad(0, 0, 5);
        joga_ad(0, 3, 4);
        {
            desfecho_t dt = fim();
            CONFERE(F[0].est[1] == V_VALIDO && F[0].est[0] == V_VALIDO && dt.total[0] == 17
                    && !strcmp(F[0].tag[1], "=12") && !strcmp(F[0].tag_num[1], "=12"),
                    "o Trevo com 4 no Transparente: 5 + 12 e mostra =12 (%d, tag %s)", dt.total[0], F[0].tag[1]);
        }
        J[0].col[2] = (peca_t){ .tipo = D_GEMEO };
        ad_cola(&J[0].col[2], 2, AD_CONFETE);
        limpa();
        joga_ad(0, 0, 5);
        joga_ad(0, 2, 2);                         // o Gemeo tirou 2, mas vira 5: o Confete do 2 nao conta
        desfecho_t d = fim();
        CONFERE(F[0].lado[1] == 5 && d.total[0] == 10, "o Gemeo virou: o lado e o 5 e o Confete nao age (%d, lado %d)", d.total[0], F[0].lado[1]);

        // O Remendo muda o numero antes dos poderes: o 6 remendado do
        // Explosivo e um 8 e explode; o Trevo com Remendo no 2 tira 4.
        peca_t ex = { .tipo = D_EXPLOSIVO };
        ad_cola(&ex, 6, AD_REMENDO);
        lances_seq[0] = 6; lances_seq[1] = 5; li_seq = 0;
        x = sorteia_peca(D_EXPLOSIVO, 0, &ex, rola_seq, &menor, &lado, &antes);
        CONFERE(x == 13 && lado == 6 && li_seq == 2, "Explosivo com Remendo no 6: 8, explode e soma 5 (%d, lado %d)", x, lado);
        lances_seq[0] = 5; li_seq = 0;
        x = sorteia_peca(D_EXPLOSIVO, 0, &ex, rola_seq, &menor, &lado, &antes);
        CONFERE(x == 5 && li_seq == 1, "Explosivo com Remendo no 6, tirando 5: nao explode (%d)", x);
        ex = (peca_t){ .tipo = D_EXPLOSIVO };
        ad_cola(&ex, 8, AD_REMENDO);
        lances_seq[0] = 8; lances_seq[1] = 3; li_seq = 0;
        x = sorteia_peca(D_EXPLOSIVO, 0, &ex, rola_seq, &menor, &lado, &antes);
        CONFERE(x == 13 && lado == 8, "Explosivo com Remendo no 8: 10, explode e soma 3 (%d, lado %d)", x, lado);
        x = sorteia_peca(D_EXPLOSIVO, 0, NULL, sempre_tres, &menor, &lado, &antes);
        CONFERE(x == 3 && lado == 3, "Explosivo sem adesivo, tirando 3: %d", x);
        peca_t vi = { .tipo = D_VICIADO };
        ad_cola(&vi, 5, AD_REMENDO);
        lances_seq[0] = 5; lances_seq[1] = 6; li_seq = 0;
        x = sorteia_peca(D_VICIADO, 0, &vi, rola_seq, &menor, &lado, &antes);
        CONFERE(x == 7 && lado == 5 && menor == 6, "Viciado 5 (remendado: 7) e 6: fica o 7 (%d, lado %d, descarta %d)", x, lado, menor);
        lances_seq[0] = 6; lances_seq[1] = 5; li_seq = 0;
        x = sorteia_peca(D_VICIADO, 0, &vi, rola_seq, &menor, &lado, &antes);
        CONFERE(x == 7 && lado == 5 && menor == 6, "Viciado 6 e 5 (remendado: 7): fica o 7 (%d, lado %d, descarta %d)", x, lado, menor);
        // Cada lance do Viciado pousa de verdade: o Avesso, a Nota Dez e o
        // Chumbo agem tambem no segundo.
        peca_t va = { .tipo = D_VICIADO };
        ad_cola(&va, 1, AD_AVESSO);
        lances_seq[0] = 3; lances_seq[1] = 1; li_seq = 0;      // 3, e o 1 vira 6
        x = sorteia_peca(D_VICIADO, 0, &va, rola_seq, &menor, &lado, &antes);
        CONFERE(x == 6 && lado == 6 && menor == 3 && antes == 1, "Viciado 3 e 1 (Avesso: 6): fica o 6 (%d, lado %d, descarta %d, antes %d)", x, lado, menor, antes);
        lances_seq[0] = 1; lances_seq[1] = 3; li_seq = 0;      // o 1 vira 6, e o 3
        x = sorteia_peca(D_VICIADO, 0, &va, rola_seq, &menor, &lado, &antes);
        CONFERE(x == 6 && lado == 6 && menor == 3 && antes == 1, "Viciado 1 (Avesso: 6) e 3: fica o 6 (%d, lado %d, descarta %d, antes %d)", x, lado, menor, antes);
        lances_seq[0] = 1; lances_seq[1] = 1; li_seq = 0;      // os dois viram 6
        x = sorteia_peca(D_VICIADO, 0, &va, rola_seq, &menor, &lado, &antes);
        CONFERE(x == 6 && menor == 6, "Viciado 1 e 1, com o Avesso: 6 e 6 (%d, descarta %d)", x, menor);
        peca_t vn = { .tipo = D_VICIADO };
        ad_cola(&vn, 2, AD_NOTA_DEZ);
        lances_seq[0] = 4; lances_seq[1] = 2; li_seq = 0;      // 4, e o 2 vira 6
        x = sorteia_peca(D_VICIADO, 0, &vn, rola_seq, &menor, &lado, &antes);
        CONFERE(x == 6 && lado == 6 && menor == 4 && antes == 2, "Viciado 4 e 2 (Nota Dez: 6): fica o 6 (%d, descarta %d)", x, menor);
        peca_t vc = { .tipo = D_VICIADO };
        ad_cola(&vc, 5, AD_CHUMBO);
        lances_seq[0] = 2; lances_seq[1] = 2; lances_seq[2] = 3; lances_seq[3] = 1; li_seq = 0;   // 2 (o Chumbo nao puxa); 3, puxado ao 5
        x = sorteia_peca(D_VICIADO, 0, &vc, rola_seq, &menor, &lado, &antes);
        CONFERE(x == 5 && lado == 5 && menor == 2, "Viciado com Chumbo no 5: o segundo lance tambem e puxado (%d, descarta %d)", x, menor);
        J[0].col[3] = (peca_t){ .tipo = D_TREVO };
        ad_cola(&J[0].col[3], 2, AD_REMENDO);
        lances_seq[0] = 2; li_seq = 0;
        x = sorteia_peca(D_TREVO, 0, &J[0].col[3], rola_seq, &menor, &lado, &antes);
        limpa();
        joga_ad(0, 3, x);
        F[0].lado[0] = (uint8_t)lado;
        d = fim();
        CONFERE(x == 4 && lado == 2 && d.total[0] == 12, "Trevo com Remendo no 2: tira 4, SORTE (%d, lado %d, total %d)", x, lado, d.total[0]);
        // Corrente: +2 por elo, ela e cada adesivo que agiu antes dela.
        {
            peca_t s0 = J[0].col[0], s1 = J[0].col[1];
            J[0].col[0] = (peca_t){ .tipo = D_D6 }; ad_cola(&J[0].col[0], 3, AD_CONFETE);
            J[0].col[1] = (peca_t){ .tipo = D_D6 }; ad_cola(&J[0].col[1], 4, AD_CORRENTE);
            limpa(); joga_ad(0, 1, 4);
            desfecho_t dc = fim();
            CONFERE(dc.total[0] == 4 + CORRENTE_CADA, "Corrente sozinha: 4 e um elo (+3), deu %d", dc.total[0]);
            limpa(); joga_ad(0, 0, 3); joga_ad(0, 1, 4);
            dc = fim();
            CONFERE(dc.total[0] == 3 + 4 + 4 + 2 * CORRENTE_CADA, "Corrente depois do Confete: dois elos (+6), deu %d", dc.total[0]);
            J[0].col[0] = s0; J[0].col[1] = s1;
        }
        J[0].col[4] = ex;                         // o Remendo no 8: na etiqueta, o 10 e o que rolou de novo
        limpa();
        joga_ad(0, 4, 13);
        CONFERE(!strcmp(F[0].tag[0], "(10+3)"), "Explosivo com Remendo no 8: etiqueta %s", F[0].tag[0]);
        J[0].col[5] = (peca_t){ .tipo = D_BUMERANGUE };
        ad_cola(&J[0].col[5], 4, AD_REMENDO);
        limpa();
        F[0].idx[0] = 5; F[0].tipo[0] = D_BUMERANGUE; F[0].n = 1;
        F[0].cru[0] = F[0].valor[0] = 1; F[0].lado[0] = 1; F[0].lancados = 1;
        lances_seq[0] = 4; li_seq = 0;
        pousa(0, 0, rola_seq);
        CONFERE(F[0].valor[0] == 6 && F[0].lado[0] == 4 && !strcmp(F[0].tag[0], "1>6"),
                "Bumerangue volta e tira o 4 remendado: %d (lado %d, %s)", F[0].valor[0], F[0].lado[0], F[0].tag[0]);
        // O risco: depois de um 7, o Explosivo anula com 1 a 6; com o 6 remendado, so com 1 a 5.
        ex = (peca_t){ .tipo = D_EXPLOSIVO };
        J[0].col[4] = ex;
        limpa();
        joga_ad(0, 0, 7);
        F[0].idx[1] = 4; F[0].tipo[1] = D_EXPLOSIVO; F[0].n = 2;
        int r_sem = risco(0), c_sem = chance_cair(0);
        ad_cola(&J[0].col[4], 6, AD_REMENDO);
        F[0].fixo[1] = 1;                         // (o botao guarda a conta enquanto a mesa nao muda)
        int r_com = risco(0), c_com = chance_cair(0);
        CONFERE(r_sem == 75 && r_com == 62 && c_sem > 70 && c_sem < 80 && c_com > 57 && c_com < 68,
                "risco do Explosivo depois de um 7: sem Remendo %d (botao %d), com Remendo no 6 %d (botao %d)", r_sem, c_sem, r_com, c_com);

        // O fim da rodada: cada adesivo.
        static const struct { int ad, valendo, pontos0, pontos1; } C[] = {
            { AD_CONFETE, 1, 6 + 4, 3 }, { AD_RASPADINHA, 1, 6 + 10, 3 }, { AD_ELETRONICO, 1, 12, 3 },
            { AD_LOBO, 1, 6, 1 }, { AD_DOURADO, 1, 6, 3 }, { AD_BIS, 1, 6, 3 }, { AD_GORJETA, 1, 6, 3 },
            { AD_FERMENTO, 1, 6 + FERMENTO_CADA * 3, 3 }, { AD_CONFETE, 0, 0, 3 }, { AD_LOBO, 0, 0, 1 },
        };
        for (unsigned c = 0; c < sizeof C / sizeof C[0]; c++) {
            J[0].col[3] = (peca_t){ .tipo = D_D6 };
            ad_cola(&J[0].col[3], C[c].valendo ? 6 : 1, C[c].ad);
            J[0].col[3].fermento = 2;
            J[0].col[4] = (peca_t){ .tipo = D_D4 };
            limpa();
            if (!C[c].valendo) joga_ad(0, 4, 4);  // um 4 antes: o 1 com o adesivo cai (e leva o 4)
            joga_ad(0, 3, C[c].valendo ? 6 : 1);
            joga(1, D_D4, 3);
            d = fim();
            CONFERE(d.total[0] == C[c].pontos0 && d.total[1] == C[c].pontos1, "%s (%s): %d x %d, esperado %d x %d",
                    ADESIVO[C[c].ad].nome, C[c].valendo ? "valendo" : "anulado", d.total[0], d.total[1], C[c].pontos0, C[c].pontos1);
            bool ev = false;
            for (int i = 0; i < n_ev; i++) ev |= ev_tipo_ad(i, C[c].ad);
            CONFERE(ev == (C[c].valendo || C[c].ad == AD_LOBO), "%s: o evento", ADESIVO[C[c].ad].nome);
            if (C[c].ad == AD_DOURADO) CONFERE(d.moedas[0] == 1, "Dourado: %d moedas", d.moedas[0]);
            if (C[c].ad == AD_BIS) {             // a proxima rodada leva 1 lugar a mais na sequencia
                memset(bis_vem, 0, sizeof bis_vem);
                adesivos_ficam(0, &d);
                CONFERE(d.bis[0] == 1 && bis_vem[0] == 1 && !bis_vem[1], "Bis: %d (vem %d)", d.bis[0], bis_vem[0]);
                memset(bis_vem, 0, sizeof bis_vem);
            }
            if (C[c].ad == AD_GORJETA) CONFERE(d.gorjeta[0] == GORJETA_FICHAS && GORJETA_FICHAS == 4, "Gorjeta: %d", d.gorjeta[0]);
            if (C[c].ad == AD_FERMENTO) {        // depois da rodada, ele cresceu
                resolvido = d;
                adesivos_ficam(0, &d);
                CONFERE(J[0].col[3].fermento == 3, "o Fermento cresceu: %d", J[0].col[3].fermento);
            }
            if (C[c].ad == AD_RASPADINHA) {      // e a Raspadinha sai do dado
                adesivos_ficam(0, &d);
                CONFERE(ad_no_lado(&J[0].col[3], 6) == AD_NADA, "a Raspadinha devia sair");
            }
        }
        // Abre-Alas e Eletronico no primeiro dado: x2 + x2 = x3 (o 6 vale 18, nao 24).
        J[0].col[3] = (peca_t){ .tipo = D_D6 };
        ad_cola(&J[0].col[3], 6, AD_ELETRONICO);
        int modo_aa = modo;
        limpa(); modo = M_DESAFIO; amul[0] = 1u << A_ABRE_ALAS;   // amuleto: so no Desafiante
        joga_ad(0, 3, 6);
        joga(1, D_D4, 3);
        d = fim();
        amul[0] = 0; modo = modo_aa;
        CONFERE(d.total[0] == 18 && d.mult[0][0] == 3, "Abre-Alas + Eletronico: x3 (18), deu %d (x%d)", d.total[0], d.mult[0][0]);
        {
            const char *t = NULL;                 // o aviso diz quanto ficou: "Abre-Alas x2 no 6: 12 vira 18 (fica x3)"
            for (int i = 0; i < n_ev; i++) if (ev[i].tipo == EV_MULT) t = ev[i].txt;
            CONFERE(t && strstr(t, "(fica x3)"), "Abre-Alas + Eletronico: o aviso devia dizer (fica x3): %s", t ? t : "(sem aviso)");
            bool grande = false;                  // um dado em x3: a mesa comemora (rodada grande)
            for (int i = 0; i < n_ev; i++) grande |= ev[i].tipo == EV_MULT && evento_grande(&ev[i]);
            CONFERE(grande, "um dado em x3 devia ser rodada grande");
            limpa(); joga(0, D_DOBRO, 2); joga(0, D_D6, 5); joga(1, D_D4, 3); d = fim();
            grande = false;
            int mults = 0;
            for (int i = 0; i < n_ev; i++) if (ev[i].tipo == EV_MULT) { mults++; grande |= evento_grande(&ev[i]); }
            CONFERE(mults == 1 && !grande && d.total[0] == 2 + 10, "so um x2 nao e rodada grande (%d avisos, total %d)", mults, d.total[0]);
        }
        // Mais somas de multiplicador (o que passa de x1 de cada um se soma).
        {
            peca_t col_x[MAX_COL]; memcpy(col_x, J[0].col, sizeof col_x);
            int rod_x = rodada;
            modo = M_DESAFIO;
            // Carimbo (o adesivo do proximo age duas vezes) + Eletronico + Piramide no d4: x2 + x2 + x2 = x4.
            J[0].col[2] = (peca_t){ .tipo = D_D6 }; ad_cola(&J[0].col[2], 2, AD_CARIMBO);
            J[0].col[3] = (peca_t){ .tipo = D_D4 }; ad_cola(&J[0].col[3], 4, AD_ELETRONICO);
            limpa(); amul[0] = 1u << A_PIRAMIDE;
            joga_ad(0, 2, 2); joga_ad(0, 3, 4); d = fim();
            CONFERE(d.total[0] == 2 + 16 && d.mult[0][1] == 4, "Carimbo + Eletronico + Piramide: 2 + 4x4, deu %d (x%d)", d.total[0], d.mult[0][1]);
            // Imantado (x2 nele e nos vizinhos) + Abre-Alas no primeiro: 4x3 + 4x2.
            J[0].col[2] = (peca_t){ .tipo = D_D6 }; ad_cola(&J[0].col[2], 4, AD_IMANTADO);
            J[0].col[3] = (peca_t){ .tipo = D_D6 };
            limpa(); amul[0] = 1u << A_ABRE_ALAS;
            joga_ad(0, 2, 4); joga_ad(0, 3, 4); d = fim();
            CONFERE(d.total[0] == 12 + 8 && d.mult[0][0] == 3, "Imantado + Abre-Alas: 12 + 8, deu %d (x%d)", d.total[0], d.mult[0][0]);
            // Duas Farturas: o 2 da segunda e o do d4 ficam x3; o 1 da primeira, x3 tambem.
            limpa(); amul[0] = 0;
            joga(0, D_FARTURA, 1); joga(0, D_FARTURA, 2); joga(0, D_D4, 2); d = fim();
            CONFERE(d.total[0] == 3 + 6 + 6, "duas Farturas: 3 + 6 + 6, deu %d", d.total[0]);
            limpa();
            joga(0, D_FARTURA, 1); joga(0, D_FARTURA, 2); joga(0, D_DOBRO, 2); joga(0, D_D4, 2); d = fim();
            CONFERE(d.total[0] == 3 + 6 + 6 + 8, "duas Farturas + Dobro: 3 + 6 + 6 + 8, deu %d", d.total[0]);
            // Saideira (na ultima rodada os multiplicadores contam duas vezes) + Abre-Alas + Eletronico: x4.
            J[0].col[2] = (peca_t){ .tipo = D_D6 }; ad_cola(&J[0].col[2], 4, AD_ELETRONICO);
            rodada = DES_RODADAS;
            limpa(); amul[0] = 1u << A_SAIDEIRA | 1u << A_ABRE_ALAS;
            joga_ad(0, 2, 4); d = fim();
            CONFERE(d.total[0] == 16, "Saideira + Abre-Alas + Eletronico: 4x4, deu %d (x%d)", d.total[0], d.mult[0][0]);
            limpa(); amul[0] = 1u << A_SAIDEIRA;
            joga(0, D_FARTURA, 1); joga(0, D_FARTURA, 2); joga(0, D_DOBRO, 2); joga(0, D_D4, 2); d = fim();
            CONFERE(d.total[0] == 5 + 10 + 10 + 14, "Saideira + duas Farturas + Dobro: 5 + 10 + 10 + 14, deu %d", d.total[0]);
            rodada = rod_x;
            amul[0] = 0; modo = modo_aa;
            memcpy(J[0].col, col_x, sizeof col_x);
            limpa();
        }
        // A Mira: anula o menor do oponente que vale.
        J[0].col[3] = (peca_t){ .tipo = D_D6 };
        ad_cola(&J[0].col[3], 6, AD_MIRA);
        limpa();
        joga_ad(0, 3, 6);
        joga(1, D_D4, 2); joga(1, D_D6, 5);
        d = fim();
        CONFERE(d.est[1][0] == V_ANULADO && d.est[1][1] == V_VALIDO && d.total[1] == 5, "a Mira anula o 2: %d", d.total[1]);
        // O Selo: tirando o lado dele, lacra; o proximo lance, valendo, rompe e
        // paga +5 (caia onde cair); anulado, rompe sem pagar; tirando o Selo
        // de novo, rompe, paga e lacra outra vez.
        J[0].col[3] = (peca_t){ .tipo = D_D6 };
        J[0].col[4] = (peca_t){ .tipo = D_D4 };
        ad_cola(&J[0].col[3], 6, AD_SELO);
        limpa();
        joga_ad(0, 3, 6);
        joga(1, D_D4, 3);
        d = fim();
        bool lacrou = false;
        for (int i = 0; i < n_ev; i++) lacrou |= ev_tipo_ad(i, AD_SELO) && ev[i].valor == 0;
        CONFERE(d.total[0] == 6 && lacrou && !J[0].col[3].selo, "Selo: so lacra (%d)", d.total[0]);
        adesivos_ficam(0, &d);
        CONFERE(J[0].col[3].selo && J[0].col[3].fermento == 0, "Selo: o dado ficou lacrado");
        limpa();
        joga_ad(0, 3, 3);                         // o proximo lance, noutro lado, valendo
        joga(1, D_D4, 3);
        d = fim();
        CONFERE(d.total[0] == 3 + SELO_PONTOS, "Selo: o lacre paga no proximo lance: %d", d.total[0]);
        adesivos_ficam(0, &d);
        CONFERE(!J[0].col[3].selo, "Selo: o lacre rompeu");
        J[0].col[3].selo = 1;
        limpa();
        joga_ad(0, 4, 4);
        joga_ad(0, 3, 1);                         // anulado (depois de um 4)
        joga(1, D_D4, 3);
        d = fim();
        CONFERE(d.total[0] == 0, "Selo: anulado nao paga: %d", d.total[0]);
        adesivos_ficam(0, &d);
        CONFERE(!J[0].col[3].selo, "Selo: anulado, o lacre rompe igual");
        J[0].col[3].selo = 1;
        J[0].col[3].fermento = 7;                 // o lacre nao mexe no Fermento (dividem o byte)
        limpa();
        joga_ad(0, 3, 6);                         // tira o Selo de novo: paga e lacra outra vez
        joga(1, D_D4, 3);
        d = fim();
        CONFERE(d.total[0] == 6 + SELO_PONTOS, "Selo: paga e relacra: %d", d.total[0]);
        adesivos_ficam(0, &d);
        CONFERE(J[0].col[3].selo && J[0].col[3].fermento == 7, "Selo: lacrado de novo, o Fermento igual");
        limpa();

        // Os adesivos novos. (Os dados da bolsa: 3 a 7; o 3 leva o adesivo.)
        J[0].n_col = 8;
        J[0].col[4] = (peca_t){ .tipo = D_D4 };
        J[0].col[5] = (peca_t){ .tipo = D_D6 };
        J[0].col[6] = (peca_t){ .tipo = D_D6 };
        J[0].col[7] = (peca_t){ .tipo = D_D8 };
        // O Fragil: valendo, +6; anulado, o dado quebra e vira um Quebrado com o que tirou.
        J[0].col[3] = (peca_t){ .tipo = D_D6 };
        ad_cola(&J[0].col[3], 6, AD_FRAGIL);
        ad_cola(&J[0].col[3], 2, AD_FRAGIL);
        limpa();
        joga_ad(0, 3, 6);
        joga(1, D_D4, 3);
        d = fim();
        CONFERE(d.total[0] == 6 + FRAGIL_PONTOS && !d.fragil[0], "Fragil valendo: %d", d.total[0]);
        limpa();
        joga_ad(0, 4, 4);
        joga_ad(0, 3, 2);                         // anulado (depois de um 4)
        joga(1, D_D4, 3);
        d = fim();
        CONFERE(d.total[0] == 0 && d.fragil[0] == 2, "Fragil anulado: %d (bits %d)", d.total[0], d.fragil[0]);
        adesivos_ficam(0, &d);
        CONFERE(J[0].col[3].tipo == D_QUEBRADO && (int8_t)J[0].col[3].fixo == 2 && !ad_quantos(&J[0].col[3]),
                "Fragil: o dado quebrou num Quebrado de %d", (int8_t)J[0].col[3].fixo);
        // A Estrelinha: +2 por dado valendo da sequencia, ele incluido (anulado, conta os outros).
        J[0].col[3] = (peca_t){ .tipo = D_D6 };
        ad_cola(&J[0].col[3], 6, AD_ESTRELINHA);
        limpa();
        joga_ad(0, 4, 2); joga_ad(0, 5, 3); joga_ad(0, 6, 5); joga_ad(0, 3, 6);
        joga(1, D_D4, 3);
        d = fim();
        CONFERE(d.total[0] == 16 + 4 * ESTRELINHA_CADA && ESTRELINHA_CADA == 2, "Estrelinha com os 4: %d", d.total[0]);
        limpa();
        joga_ad(0, 4, 2); joga_ad(0, 5, 3); joga_ad(0, 3, 6);
        joga(1, D_D4, 3);
        d = fim();
        CONFERE(d.total[0] == 11 + 3 * 2, "Estrelinha com 3 dados: %d", d.total[0]);
        limpa();
        joga_ad(0, 4, 2); joga_ad(0, 5, 3); joga_ad(0, 3, 6); joga_ad(0, 6, 1);   // o 1 cai e leva o 6
        joga(1, D_D4, 3);
        d = fim();
        CONFERE(d.total[0] == 5 + 2 * 2, "Estrelinha anulada, os 2 que valem: %d", d.total[0]);
        // O Corretivo: o dado pontua, mas o seguinte compara com o de antes dele.
        J[0].col[3] = (peca_t){ .tipo = D_D6 };
        ad_cola(&J[0].col[3], 6, AD_CORRETIVO);
        limpa();
        joga_ad(0, 4, 2); joga_ad(0, 3, 6); joga_ad(0, 5, 3);
        CONFERE(F[0].est[0] == V_VALIDO && F[0].est[1] == V_VALIDO && F[0].est[2] == V_VALIDO,
                "Corretivo: 2, 6, 3 valem (%d %d %d)", F[0].est[0], F[0].est[1], F[0].est[2]);
        joga_ad(0, 6, 1);                         // o 1 cai diante do 3
        CONFERE(F[0].est[2] == V_ANULADO && F[0].est[3] == V_ANULADO && F[0].est[1] == V_VALIDO, "Corretivo: o 1 cai com o 3");
        limpa();
        joga_ad(0, 4, 4); joga_ad(0, 3, 6);
        J[0].col[3] = (peca_t){ .tipo = D_D6 };
        ad_cola(&J[0].col[3], 2, AD_CORRETIVO);
        limpa();
        joga_ad(0, 4, 4); joga_ad(0, 3, 2);       // o dado do Corretivo ainda cai
        CONFERE(F[0].est[0] == V_ANULADO && F[0].est[1] == V_ANULADO, "Corretivo: ele mesmo cai");
        // O Imantado: o seguinte tirou igual, os dois x2.
        J[0].col[3] = (peca_t){ .tipo = D_D6 };
        ad_cola(&J[0].col[3], 4, AD_IMANTADO);
        limpa();
        joga_ad(0, 3, 4); joga_ad(0, 5, 4);
        joga(1, D_D4, 3);
        d = fim();
        CONFERE(d.total[0] == 16, "Imantado, 4 e 4: %d", d.total[0]);
        limpa();
        joga_ad(0, 3, 4); joga_ad(0, 5, 5);
        joga(1, D_D4, 3);
        d = fim();
        CONFERE(d.total[0] == 9, "Imantado, 4 e 5: %d", d.total[0]);
        // ... e o anterior tambem: o 4 antes do Imantado com 4 (igual nao anula na sequencia).
        limpa();
        joga_ad(0, 5, 4); joga_ad(0, 3, 4);
        joga(1, D_D4, 3);
        d = fim();
        CONFERE(d.total[0] == 16, "Imantado com o anterior, 4 e 4: %d", d.total[0]);
        // Os dois vizinhos iguais: os tres x2, e o dele uma vez so.
        limpa();
        joga_ad(0, 5, 4); joga_ad(0, 3, 4); joga_ad(0, 6, 4);
        joga(1, D_D4, 3);
        d = fim();
        CONFERE(d.total[0] == 24, "Imantado no meio de tres 4: %d", d.total[0]);
        // O Holografico: repete cada adesivo que agiu nos seus dados.
        J[0].col[4] = (peca_t){ .tipo = D_D4 };
        ad_cola(&J[0].col[4], 2, AD_CONFETE);
        J[0].col[3] = (peca_t){ .tipo = D_D6 };
        ad_cola(&J[0].col[3], 6, AD_HOLOGRAFICO);
        limpa();
        joga_ad(0, 4, 2); joga_ad(0, 3, 6);
        joga(1, D_D4, 3);
        d = fim();
        bool copiou = false;
        for (int i = 0; i < n_ev; i++) copiou |= ev_tipo_ad(i, AD_CONFETE) && ev[i].copia && ev[i].de_k == 1;
        CONFERE(d.total[0] == 8 + 4 + 4 && copiou, "Holografico copia o Confete: %d", d.total[0]);
        ad_cola(&J[0].col[4], 2, AD_ELETRONICO);
        limpa();
        joga_ad(0, 4, 2); joga_ad(0, 3, 6);
        joga(1, D_D4, 3);
        d = fim();
        CONFERE(d.total[0] == 4 + 12, "Holografico copia o Eletronico: %d", d.total[0]);
        // ---- Os dados novos dos adesivos e da fila ----
        {
            // O Leque: +2 por outro dado seu valendo caido num lado com adesivo.
            J[0].col[4] = (peca_t){ .tipo = D_D4 };
            ad_cola(&J[0].col[4], 2, AD_CONFETE);
            J[0].col[3] = (peca_t){ .tipo = D_LEQUE };
            limpa();
            joga_ad(0, 4, 2); joga_ad(0, 3, 6);
            joga(1, D_D4, 3);
            d = fim();
            CONFERE(d.total[0] == 2 + 4 + 6 + LEQUE_PTS, "Leque: um no adesivo, esperava 14, deu %d", d.total[0]);
            limpa();
            joga_ad(0, 4, 3); joga_ad(0, 3, 6);    // o D4 caiu no lado vazio
            joga(1, D_D4, 3);
            d = fim();
            CONFERE(d.total[0] == 3 + 6, "Leque sem ninguem no adesivo: %d", d.total[0]);
            // O Papagaio: o ultimo adesivo que agiu age de novo nele.
            J[0].col[3] = (peca_t){ .tipo = D_PAPAGAIO };
            limpa();
            joga_ad(0, 4, 2); joga_ad(0, 3, 7);
            joga(1, D_D4, 3);
            d = fim();
            bool papagaio = false;
            for (int i = 0; i < n_ev; i++) papagaio |= ev_tipo_ad(i, AD_CONFETE) && (ev[i].modo & EVM_PAPAGAIO) && ev[i].de_k == 1;
            CONFERE(d.total[0] == 2 + 4 + 7 + 4 && papagaio, "Papagaio repete o Confete: %d", d.total[0]);
            // O Porta-Retrato: o adesivo do lado dele age tambem no de antes.
            J[0].col[4] = (peca_t){ .tipo = D_D4 };
            J[0].col[3] = (peca_t){ .tipo = D_RETRATO };
            ad_cola(&J[0].col[3], 5, AD_CONFETE);
            limpa();
            joga_ad(0, 4, 3); joga_ad(0, 3, 5);
            joga(1, D_D4, 3);
            d = fim();
            bool retrato = false;
            for (int i = 0; i < n_ev; i++) retrato |= ev_tipo_ad(i, AD_CONFETE) && (ev[i].modo & EVM_RETRATO) && ev[i].de_k == 0;
            CONFERE(d.total[0] == 3 + 5 + 4 + 4 && retrato, "Porta-Retrato: o Confete no de antes, %d", d.total[0]);
            J[0].col[3] = (peca_t){ .tipo = D_RETRATO };
            ad_cola(&J[0].col[3], 5, AD_ELETRONICO);
            limpa();
            joga_ad(0, 4, 3); joga_ad(0, 3, 5);
            joga(1, D_D4, 3);
            d = fim();
            CONFERE(d.total[0] == 6 + 10, "Porta-Retrato: o Eletronico dobra os dois, %d", d.total[0]);
            // A Colcha: os tres Remendos de fabrica.
            peca_t co = nova_peca(D_COLCHA);
            CONFERE(ad_no_lado(&co, 1) == AD_REMENDO && ad_no_lado(&co, 2) == AD_REMENDO && ad_no_lado(&co, 3) == AD_REMENDO
                    && !ad_no_lado(&co, 4) && remenda(&co, 1) == 3 && remenda(&co, 3) == 5 && remenda(&co, 4) == 4,
                    "Colcha: Remendo no 1, no 2 e no 3");
            // O Balao: com 7 ou 8 valendo, estoura e soma o ar; anulado ou fora da fila, enche +2 (ate 10).
            limpa();
            joga(0, D_D6, 2); joga(0, D_BALAO, 7);
            F[0].fixo[1] = 6;
            joga(1, D_D4, 3);
            d = fim();
            CONFERE(d.total[0] == 2 + 7 + 6 && d.balao[0] == 2, "Balao com 7 estoura 6: %d", d.total[0]);
            limpa();
            joga(0, D_D6, 2); joga(0, D_BALAO, 5);
            F[0].fixo[1] = 6;
            joga(1, D_D4, 3);
            d = fim();
            CONFERE(d.total[0] == 2 + 5 && !d.balao[0], "Balao com 5 segura: %d", d.total[0]);
            J[0].col[3] = (peca_t){ .tipo = D_BALAO, .fixo = 4 };
            J[0].col[5] = (peca_t){ .tipo = D_BALAO, .fixo = 9 };
            for (int i = 0; i < J[0].n_col; i++) J[0].onde[i] = NA_BOLSA;
            limpa();
            joga_ad(0, 4, 4); joga_ad(0, 3, 2);    // o Balao cai pela sequencia
            F[0].fixo[1] = 4;
            joga(1, D_D4, 3);
            d = fim();
            contadores_ficam(0, &d);
            CONFERE(J[0].col[3].fixo == 6 && J[0].col[5].fixo == 11, "Balao enche sem limite: anulado %d, fora %d",
                    J[0].col[3].fixo, J[0].col[5].fixo);
            CONFERE(balao_enche(30) == 32 && balao_enche(BALAO_GUARDA) == BALAO_GUARDA, "Balao: %d, %d",
                    balao_enche(30), balao_enche(BALAO_GUARDA));
            J[0].col[5] = (peca_t){ .tipo = D_D6 };
            // O Camaleao: o poder do dado de antes (o Pirata tira 4 duas vezes).
            limpa();
            joga(0, D_D6, 2); joga(0, D_PIRATA, 7); joga(0, D_CAMALEAO, 8);
            joga(1, D_D12, 10);
            d = fim();
            CONFERE(tipo_de(0, 2) == D_PIRATA && d.total[0] == 17 && d.total[1] == 10 - 8,
                    "Camaleao como Pirata: %d x %d", d.total[0], d.total[1]);
            limpa();
            joga(0, D_D6, 2); joga(0, D_CAMALEAO, 8);
            CONFERE(tipo_de(0, 1) == D_CAMALEAO, "Camaleao atras de um dado comum: um d8");
            // Os do lance, com o sorteio na mao (seq_r): a Matrioska, o Piao, a Gelatina e o Estilingue.
            int men, lad, fora;
            seq_n = 0; seq_v[0] = 6; seq_v[1] = 4; seq_v[2] = 2;
            bonecas_ult = 0;
            int x = sorteia_valor_de(D_MATRIOSKA, 0, 7, NULL, r_seq, &men, &lad);
            char lt[16];
            lances_matrioska(lt, sizeof lt, x, bonecas_ult);
            CONFERE(x == 7 + 6 + 4 + 2 && BONECAS_N(bonecas_ult) == 3 && !strcmp(lt, "7+6+4+2"),
                    "Matrioska abre as tres: %d (%s)", x, lt);
            seq_n = 0; seq_v[0] = 3; bonecas_ult = 0;
            x = sorteia_valor_de(D_MATRIOSKA, 0, 6, NULL, r_seq, &men, &lad);
            CONFERE(x == 9 && BONECAS_N(bonecas_ult) == 1, "Matrioska: o d6 com 3 nao abre (%d)", x);
            seq_n = 0; seq_v[0] = 5; seq_v[1] = 3; bonecas_ult = 0;
            x = sorteia_valor_de(D_MATRIOSKA, 0, 8, NULL, r_seq, &men, &lad);
            CONFERE(x == 16 && BONECAS_N(bonecas_ult) == 2, "Matrioska: o d4 com 3 nao abre (%d)", x);
            bonecas_ult = 0;
            x = sorteia_valor_de(D_MATRIOSKA, 0, 5, NULL, r_seq, &men, &lad);
            CONFERE(x == 5 && !BONECAS_N(bonecas_ult), "Matrioska com 5 fica fechada (%d)", x);
            J[0].col[3] = (peca_t){ .tipo = D_PIAO };
            ad_cola(&J[0].col[3], 6, AD_CONFETE);
            limpa();
            seq_n = 0; seq_v[0] = 2; seq_v[1] = 6;
            lance_t lp = lanca_do_dado(0, 0, D_PIAO, 0, &J[0].col[3], r_seq, &fora);
            CONFERE(lp.x == 6 && lp.giros == 1 && fora == 2, "Piao gira e acha o Confete: %d (%d giros)", lp.x, lp.giros);
            seq_n = 0; seq_v[0] = 1; seq_v[1] = 2; seq_v[2] = 3;
            lp = lanca_do_dado(0, 0, D_PIAO, 0, &J[0].col[3], r_seq, &fora);
            CONFERE(lp.x == 3 && lp.giros == PIAO_GIROS && fora == 2, "Piao gira duas vezes e fica o ultimo: %d", lp.x);
            J[0].col[3] = (peca_t){ .tipo = D_PIAO };
            seq_n = 0; seq_v[0] = 2;
            lp = lanca_do_dado(0, 0, D_PIAO, 0, &J[0].col[3], r_seq, &fora);
            CONFERE(lp.x == 2 && !lp.giros && fora < 0, "Piao sem adesivo: um d6 comum");
            limpa();
            joga(0, D_D6, 5);
            seq_n = 0; seq_v[0] = 3; seq_v[1] = 4;
            lp = lanca_do_dado(0, 1, D_GELATINA, 0, NULL, r_seq, &fora);
            CONFERE(lp.x == 4 && lp.quicou && fora == 3 && lp.n_re == 1 && lp.re_x[0] == 3, "Gelatina quica e vale o segundo: %d", lp.x);
            seq_n = 0; seq_v[0] = 3; seq_v[1] = 2;
            lp = lanca_do_dado(0, 1, D_GELATINA, 0, NULL, r_seq, &fora);
            CONFERE(lp.x == 2 && lp.quicou && fora == 3, "Gelatina: o segundo vale mesmo menor: %d", lp.x);
            seq_n = 0; seq_v[0] = 6;
            lp = lanca_do_dado(0, 1, D_GELATINA, 0, NULL, r_seq, &fora);
            CONFERE(lp.x == 6 && !lp.quicou, "Gelatina acima do de antes nao quica");
            limpa();
            joga(0, D_ESTILINGUE, 1);
            F[0].n = 4;
            CONFERE(poder_armado(0, 0) == 1, "Estilingue com 1 brilha");
            seq_n = 0; seq_v[0] = 3;
            lp = lanca_do_dado(0, 1, D_D12, 0, NULL, r_seq, &fora);
            CONFERE(lp.x == 12, "Estilingue com 1: o d12 sai 12 (%d)", lp.x);
            limpa();
            joga(0, D_ESTILINGUE, 2);
            seq_n = 0; seq_v[0] = 3;
            lp = lanca_do_dado(0, 1, D_D12, 0, NULL, r_seq, &fora);
            CONFERE(lp.x == 3, "Estilingue com 2: o d12 rola normal (%d)", lp.x);
            // O Camelo: a banca enche os lados vazios na partida e esvazia no fim.
            int nv0 = perfis[perfil_atual >= 0 ? perfil_atual : 0].nivel;
            int pa0 = perfil_atual;
            if (perfil_atual < 0) perfil_atual = 0;
            perfis[perfil_atual].nivel = N_NIVEIS;
            J[0].col[3] = (peca_t){ .tipo = D_CAMELO };
            ad_cola(&J[0].col[3], 5, AD_CONFETE);
            camelo_arma(0);
            CONFERE(ad_quantos(&J[0].col[3]) == 12 && J[0].col[3].fixo == 1 && ad_no_lado(&J[0].col[3], 5) == AD_CONFETE,
                    "Camelo arma a banca: %d adesivos", ad_quantos(&J[0].col[3]));
            camelo_desarma(J[0].col, J[0].n_col, 0);
            CONFERE(ad_quantos(&J[0].col[3]) == 1 && ad_no_lado(&J[0].col[3], 5) == AD_CONFETE && !J[0].col[3].fixo,
                    "Camelo desarma: fica o Confete colado");
            {   // e o sorteio da banca e por adesivo, sem o peso da raridade: um lendario sai tanto quanto um comum
                int saiu[4] = { 0 }, abertos[4] = { 0 };
                for (int a = AD_NADA + 1; a < AD_N; a++) if (ad_a_venda(a) && adesivo_liberado(a)) abertos[RAR_ADESIVO[a]]++;
                for (int vez = 0; vez < 400; vez++) {
                    camelo_arma(0);
                    for (int l = 1; l <= 12; l++) if (l != 5) saiu[RAR_ADESIVO[ad_no_lado(&J[0].col[3], l)]]++;
                    camelo_desarma(J[0].col, J[0].n_col, 0);
                }
                int rm = 3;                              // a raridade mais alta que esta aberta
                while (rm > 1 && !abertos[rm]) rm--;
                float comum = abertos[0] ? (float)saiu[0] / abertos[0] : 0, alto = abertos[rm] ? (float)saiu[rm] / abertos[rm] : 0;
                CONFERE(abertos[0] && abertos[rm] && alto > comum * 0.7f && alto < comum * 1.4f,
                        "Camelo: cada adesivo de raridade %d sai como cada comum (%.1f e %.1f por adesivo)", rm, alto, comum);
            }
            perfis[perfil_atual].nivel = (uint8_t)nv0;
            perfil_atual = pa0;
            J[0].col[3] = (peca_t){ .tipo = D_D6 };
            J[0].col[4] = (peca_t){ .tipo = D_D4 };
        }
        J[0].col[4] = (peca_t){ .tipo = D_D4 };
        limpa();
        joga_ad(0, 4, 2); joga_ad(0, 3, 6);
        joga(1, D_D4, 3);
        d = fim();
        CONFERE(d.total[0] == 8, "Holografico sem nada para copiar: %d", d.total[0]);
        // A Purpurina: +3 por adesivo seu que agiu, ela junto.
        J[0].col[3] = (peca_t){ .tipo = D_D6 };
        ad_cola(&J[0].col[3], 6, AD_PURPURINA);
        limpa();
        joga_ad(0, 3, 6);
        joga(1, D_D4, 3);
        d = fim();
        CONFERE(d.total[0] == 6 + PURPURINA_CADA, "Purpurina sozinha: %d", d.total[0]);
        ad_cola(&J[0].col[4], 2, AD_CONFETE);
        J[0].col[5] = (peca_t){ .tipo = D_D6 };
        ad_cola(&J[0].col[5], 6, AD_HOLOGRAFICO);
        limpa();
        joga_ad(0, 4, 2); joga_ad(0, 3, 6); joga_ad(0, 5, 6);
        joga(1, D_D4, 3);
        d = fim();
        // Confete +4, o Holografico como Confete +4, a Purpurina (3 adesivos) +9 e o Holografico como ela +9.
        CONFERE(d.total[0] == 14 + 4 + 4 + 9 + 9, "Purpurina com Confete e Holografico: %d", d.total[0]);
        J[0].col[4] = (peca_t){ .tipo = D_D4 };
        J[0].col[5] = (peca_t){ .tipo = D_D6 };
        // O Velcro: o dado volta para a mao na proxima rodada (e so nela).
        J[0].col[3] = (peca_t){ .tipo = D_D6 };
        ad_cola(&J[0].col[3], 6, AD_VELCRO);
        limpa();
        joga_ad(0, 3, 6);
        joga(1, D_D4, 3);
        d = fim();
        CONFERE(d.total[0] == 6 && d.velcro[0] == 1, "Velcro: %d (bits %d)", d.total[0], d.velcro[0]);
        adesivos_ficam(0, &d);
        for (int i = 0; i < J[0].n_col; i++) J[0].onde[i] = NA_BOLSA;
        J[0].onde[3] = NA_MAO;
        descarta_mao(&J[0]);
        CONFERE(J[0].n_mao == 1 && J[0].mao[0] == 3 && J[0].onde[3] == NA_MAO && !J[0].col[3].velcro,
                "Velcro: o dado ficou na mao (%d na mao)", J[0].n_mao);
        descarta_mao(&J[0]);
        CONFERE(J[0].n_mao == 0 && J[0].onde[3] == FORA, "Velcro: na outra rodada sai como sempre");
        // A Figurinha: cada dado com ela comeca com 1 figurinha; tirando o lado
        // dela, valendo, ativa todas (+1 por figurinha de todos) e o dado junta mais uma.
        J[0].col[3] = (peca_t){ .tipo = D_D6 };
        ad_cola(&J[0].col[3], 6, AD_FIGURINHA);
        ad_cola(&J[0].col[3], 5, AD_FIGURINHA);              // dois lados no mesmo dado: uma conta so
        J[0].col[5] = (peca_t){ .tipo = D_D6 };
        ad_cola(&J[0].col[5], 6, AD_FIGURINHA);
        J[0].col[5].figurinha = 1;                           // este ja juntou 2
        int fig[4];
        limpa(); joga_ad(0, 3, 6); joga(1, D_D4, 3);
        d = fim(); fig[0] = d.total[0]; adesivos_ficam(0, &d);   // 1 + 2 = 3; o dado 3 vai a 2
        limpa(); joga_ad(0, 5, 6); joga(1, D_D4, 3);
        d = fim(); fig[1] = d.total[0]; adesivos_ficam(0, &d);   // 2 + 2 = 4; o dado 5 vai a 3
        limpa(); joga_ad(0, 6, 6); joga_ad(0, 3, 5); joga(1, D_D4, 3);   // anulada: nada, e nao junta
        d = fim(); fig[2] = d.total[0]; adesivos_ficam(0, &d);
        limpa(); joga_ad(0, 3, 5); joga_ad(0, 5, 6); joga(1, D_D4, 3);   // as duas: 2 + 3 = 5, cada uma
        d = fim(); fig[3] = d.total[0]; adesivos_ficam(0, &d);
        CONFERE(fig[0] == 6 + 3 && fig[1] == 6 + 4 && fig[2] == 0 && fig[3] == 11 + 5 + 5
                && J[0].col[3].figurinha == 2 && J[0].col[5].figurinha == 3,
                "Figurinha: %d %d %d %d (juntadas %d e %d)", fig[0], fig[1], fig[2], fig[3],
                1 + J[0].col[3].figurinha, 1 + J[0].col[5].figurinha);
        // Antes de lancar, a dica ja diz quanto vale: as figurinhas da bolsa (3 + 4).
        CONFERE(ad_vale_agora(AD_FIGURINHA, &J[0].col[3], J[0].col, J[0].onde, J[0].n_col) == 7
                && ad_vale_agora(AD_FIGURINHA, &J[0].col[3], NULL, NULL, 0) == -1,
                "Figurinha: o valor de antes do lance (%d)", ad_vale_agora(AD_FIGURINHA, &J[0].col[3], J[0].col, J[0].onde, J[0].n_col));
        {
            int nd0 = n_dicas;
            peca_t copia = J[0].col[3];
            dica_peca(0, 0, 10, 10, &J[0].col[3]);
            dica_peca(0, 0, 10, 10, &copia);
            CONFERE(n_dicas == nd0 + 2 && dicas[nd0].dono == 0 && dica_vale(&dicas[nd0], AD_FIGURINHA) == 7
                    && dicas[nd0 + 1].dono == -1 && dica_vale(&dicas[nd0 + 1], AD_FIGURINHA) == -1,
                    "dica: o dado da bolsa sabe o dono (%d), a copia nao (%d)", dicas[nd0].dono, dicas[nd0 + 1].dono);
            n_dicas = nd0;
        }
        zera_acumuladores(J[0].col, J[0].n_col);             // o comeco e o fim de cada partida do Desafiante
        CONFERE(J[0].col[3].figurinha == 0 && J[0].col[5].figurinha == 0 && ad_conta(&J[0].col[3], AD_FIGURINHA) == 2,
                "Figurinha: as juntadas zeram na partida nova (%d e %d)", J[0].col[3].figurinha, J[0].col[5].figurinha);
        // O Fermento cresce de 1 em 1 (+1, +2, +3...).
        J[0].col[3] = (peca_t){ .tipo = D_D6 };
        ad_cola(&J[0].col[3], 6, AD_FERMENTO);
        int fer[3];
        for (int i = 0; i < 3; i++) { limpa(); joga_ad(0, 3, 6); joga(1, D_D4, 3); d = fim(); fer[i] = d.total[0] - 6; adesivos_ficam(0, &d); }
        CONFERE(fer[0] == 1 && fer[1] == 2 && fer[2] == 3, "Fermento: +%d, +%d, +%d", fer[0], fer[1], fer[2]);
        CONFERE(ad_vale_agora(AD_FERMENTO, &J[0].col[3], NULL, NULL, 0) == 4,
                "Fermento: antes do 4o lance, a dica devia dizer +4 (%d)", ad_vale_agora(AD_FERMENTO, &J[0].col[3], NULL, NULL, 0));
        // O Patinho Feio: valendo, no lado dele -2; em outro lado, +2 (por Patinho).
        J[0].col[3] = (peca_t){ .tipo = D_D6 };
        ad_cola(&J[0].col[3], 6, AD_PATINHO);
        ad_cola(&J[0].col[3], 1, AD_PATINHO);
        int pat[3];
        limpa(); joga_ad(0, 3, 6); joga(1, D_D4, 3); d = fim(); pat[0] = d.total[0];   // -2 e +2 do outro
        limpa(); joga_ad(0, 3, 4); joga(1, D_D4, 3); d = fim(); pat[1] = d.total[0];   // os dois +2
        limpa(); joga_ad(0, 4, 4); joga_ad(0, 3, 3); joga(1, D_D4, 3); d = fim(); pat[2] = d.total[0];   // anulado: nada
        CONFERE(pat[0] == 6 && pat[1] == 4 + 4 && pat[2] == 0, "Patinho Feio: %d %d %d", pat[0], pat[1], pat[2]);
        // A Etiqueta: +1 por Etiqueta nos dados da bolsa, ela junto.
        J[0].col[3] = (peca_t){ .tipo = D_D6 };
        ad_cola(&J[0].col[3], 6, AD_ETIQUETA);
        ad_cola(&J[0].col[3], 2, AD_ETIQUETA);
        ad_cola(&J[0].col[6], 1, AD_ETIQUETA);
        limpa(); joga_ad(0, 3, 6); joga(1, D_D4, 3); d = fim();
        CONFERE(d.total[0] == 6 + 3, "Etiqueta com 3 na bolsa: %d", d.total[0]);
        CONFERE(ad_vale_agora(AD_ETIQUETA, &J[0].col[3], J[0].col, J[0].onde, J[0].n_col) == 3,
                "Etiqueta: antes do lance, a dica devia dizer +3");
        J[0].col[6] = (peca_t){ .tipo = D_D6 };
        // O Bilhete Premiado: o bonus dos dados validos (poderes e adesivos) em dobro; o numero, nao.
        J[0].col[3] = (peca_t){ .tipo = D_D6 };
        ad_cola(&J[0].col[3], 6, AD_BILHETE);
        J[0].col[4] = (peca_t){ .tipo = D_D4 };
        ad_cola(&J[0].col[4], 2, AD_CONFETE);
        limpa(); joga_ad(0, 4, 2); joga_ad(0, 3, 6); joga(1, D_D4, 3); d = fim();
        CONFERE(d.total[0] == 8 + 4 + 4, "Bilhete Premiado com o Confete: %d", d.total[0]);
        limpa(); joga_ad(0, 3, 6); joga(1, D_D4, 3); d = fim();
        CONFERE(d.total[0] == 6, "Bilhete Premiado sem bonus: %d", d.total[0]);
        limpa(); joga_ad(0, 4, 2); joga_ad(0, 3, 6); F[0].bonus[0] = 3; joga(1, D_D4, 3); d = fim();
        CONFERE(d.total[0] == 8 + 3 + 3 + 4 + 4, "Bilhete Premiado com bonus no dado: %d", d.total[0]);
        J[0].col[5] = (peca_t){ .tipo = D_D6 };              // o Holografico copia o Confete e o Bilhete
        ad_cola(&J[0].col[5], 5, AD_HOLOGRAFICO);
        limpa(); joga_ad(0, 4, 2); joga_ad(0, 5, 5); joga_ad(0, 3, 6); joga(1, D_D4, 3); d = fim();
        CONFERE(d.total[0] == 2 + 5 + 6 + (4 + 4) * 3, "Holográfico copiando o Bilhete Premiado: x3, deu %d", d.total[0]);
        // Dois Bilhetes se somam como os multiplicadores: o bonus fica x3, nao x4.
        J[0].col[6] = (peca_t){ .tipo = D_D6 };
        ad_cola(&J[0].col[6], 6, AD_BILHETE);
        limpa(); joga_ad(0, 4, 2); joga_ad(0, 3, 6); joga_ad(0, 6, 6); joga(1, D_D4, 3); d = fim();
        bool fica3 = false;
        for (int i = 0; i < n_ev; i++) fica3 |= ev_tipo_ad(i, AD_BILHETE) && strstr(ev[i].txt, "(fica x3)") != NULL;
        CONFERE(d.total[0] == 2 + 6 + 6 + 4 * 3 && fica3, "dois Bilhetes: o bonus x3, deu %d (texto fica x3: %d)", d.total[0], fica3);
        J[0].col[6] = (peca_t){ .tipo = D_D6 };
        J[0].col[3] = (peca_t){ .tipo = D_D6 };
        J[0].col[4] = (peca_t){ .tipo = D_D4 };
        J[0].col[5] = (peca_t){ .tipo = D_D6 };
        // A Ratoeira: anulada por um poder do oponente, anula o maior dele que vale.
        J[1].n_col = 2;
        J[1].col[0] = (peca_t){ .tipo = D_D4 };
        ad_cola(&J[1].col[0], 2, AD_RATOEIRA);
        J[1].col[1] = (peca_t){ .tipo = D_D6 };
        J[0].col[3] = (peca_t){ .tipo = D_D6 };
        ad_cola(&J[0].col[3], 6, AD_MIRA);
        limpa();
        joga_ad(0, 4, 3); joga_ad(0, 3, 6);
        joga_ad(1, 0, 2); joga_ad(1, 1, 5);
        d = fim();
        CONFERE(d.est[1][0] == V_ANULADO && d.est[0][1] == V_ANULADO && d.est[0][0] == V_VALIDO && d.total[0] == 3
                && d.total[1] == 5 + RATOEIRA_PONTOS,
                "Ratoeira: a Mira anula o 2 e a Ratoeira, o 6; e o queijo fica, +2 (%d x %d)", d.total[0], d.total[1]);
        limpa();
        joga_ad(0, 4, 3);
        joga_ad(1, 0, 2); joga_ad(1, 1, 1);       // anulada pela propria sequencia: nao desarma, mas o queijo fica
        d = fim();
        CONFERE(d.est[0][0] == V_VALIDO && d.total[0] == 3 && d.est[1][0] == V_ANULADO && d.total[1] == RATOEIRA_PONTOS,
                "Ratoeira: so o oponente desarma; a sequencia so deixa o queijo (%d)", d.total[1]);
        limpa();
        joga_ad(0, 4, 3);
        joga_ad(1, 0, 2); joga_ad(1, 1, 5);       // valendo: nada
        d = fim();
        CONFERE(d.total[1] == 2 + 5 && d.total[0] == 3, "Ratoeira valendo: nada (%d)", d.total[1]);
        memset(&J[1], 0, sizeof J[1]);
        // O Post-it: o seguinte rola duas vezes e fica o maior (o Viciado, o maior de quatro).
        J[0].col[3] = (peca_t){ .tipo = D_D6 };
        ad_cola(&J[0].col[3], 1, AD_POSTIT);
        J[0].col[7] = (peca_t){ .tipo = D_VICIADO };
        for (int vic = 0; vic < 2; vic++) {
            int soma = 0, N2 = 4000;
            for (int i = 0; i < N2; i++) {
                limpa();
                joga_ad(0, 3, 1);
                F[0].idx[1] = (int8_t)(vic ? 7 : 5); F[0].tipo[1] = vic ? D_VICIADO : D_D6; F[0].n = 2;
                sim_lanca(0);
                soma += F[0].valor[1];
            }
            float media = (float)soma / N2;   // o maior de 2 d6: 4,47; de 4: 5,24
            CONFERE(vic ? media > 5.1f && media < 5.4f : media > 4.3f && media < 4.65f,
                    "Post-it %s: media %.2f", vic ? "no Viciado" : "no d6", media);
        }
        int fant = 0;
        for (int i = 0; i < 200; i++) {
            limpa();
            vez = 0;
            joga_ad(0, 3, 1);
            F[0].idx[1] = 5; F[0].tipo[1] = D_D6; F[0].n = 2;
            lanca_proximo();
            fant += n_voo == 2 && voo[1].fantasma && voo[1].valor <= F[0].valor[1];
        }
        CONFERE(fant == 200, "Post-it: o lance descartado fica de fantasma (%d de 200)", fant);
        // O Viciado com o Post-it: quatro dados na mesa - o que fica, o menor
        // dele e os dois do lance descartado, fantasmas, dentro da mesa.
        {
            peca_t g5 = J[0].col[5];
            J[0].col[5] = (peca_t){ .tipo = D_VICIADO };
            int quatro = 0;
            for (int i = 0; i < 200; i++) {
                limpa();
                vez = 0;
                joga_ad(0, 3, 1);
                F[0].idx[1] = 5; F[0].tipo[1] = D_VICIADO; F[0].n = 2;
                lanca_proximo();
                bool ok = n_voo == 4;
                for (int q = 1; q < n_voo; q++)
                    ok &= voo[q].fantasma && voo[q].valor <= F[0].valor[1] && voo[q].y >= MESA_Y0 + R_DADO && voo[q].y <= MESA_Y1 - R_DADO;
                quatro += ok;
            }
            CONFERE(quatro == 200, "Post-it no Viciado: os quatro dados, os tres de fora fantasmas e dentro da mesa (%d de 200)", quatro);
            J[0].col[5] = g5;
            n_voo = 0;
        }
        n_voo = 0;
        J[0].col[7] = (peca_t){ .tipo = D_D8 };
        limpa();

        // O Bis: na rodada em que vale, a sequencia leva 1 dado a mais; a mao nao muda.
        memset(bis_fila, 0, sizeof bis_fila);
        bis_fila[0] = 1;
        CONFERE(max_fila(0) == FILA_NORMAL + 1 && max_fila(1) == FILA_NORMAL && tam_mao(0) == MAO_NORMAL
                && slot_x(4) == 210 + 60 * 4, "o Bis: fila de %d, mao %d", max_fila(0), tam_mao(0));
        memset(bis_fila, 0, sizeof bis_fila);
        memset(J, 0, sizeof J);
        limpa();

        // A loja: um adesivo por visita, o dado e o lado; paga so ao colar.
        salva_limpa_tudo();
        memset(perfis, 0, sizeof perfis);
        snprintf(perfis[0].nome, sizeof perfis[0].nome, "T");
        perfil_atual = 0; perfis_lidos = true;
        des_dif = 0;
        des_nova_run();
        amuleto_escolhido(0);
        run_poe_amuletos(0);
        // A run salva de antes dos adesivos de um byte (meio byte por lado) abre
        // convertida: os adesivos, o lacre do Selo e o Fermento vem iguais.
        {
            run.col[0] = (peca_t){ .tipo = D_D20 };
            ad_cola(&run.col[0], 1, AD_SELO); ad_cola(&run.col[0], 2, AD_GORJETA); ad_cola(&run.col[0], 20, AD_CHUMBO);
            run.col[0].fermento = 9; run.col[0].selo = 1;
            run.moedas = 17; run.adesivo = AD_MIRA;
            static run13_t v;
            memset(&v, 0, sizeof v);
            memcpy(v.marca, run.marca, 4);
            v.andar = run.andar; v.passo = run.passo; v.estado = run.estado; v.moedas = run.moedas;
            v.semente = run.semente; v.n_col = run.n_col; v.dificuldade = run.dificuldade;
            for (int i = 0; i < run.n_col; i++) {
                v.col[i].tipo = run.col[i].tipo; v.col[i].fixo = run.col[i].fixo;
                v.col[i].fermento = run.col[i].fermento; v.col[i].selo = run.col[i].selo;
                for (int l = 1; l <= AD_LADOS; l++) {
                    int a = ad_no_lado(&run.col[i], l);
                    v.col[i].ad[(l - 1) / 2] |= (uint8_t)((l - 1) & 1 ? a << 4 : a);
                }
            }
            memcpy(v.no, run.no, sizeof v.no);
            v.amuletos = run.amuletos; v.pacote = run.pacote; v.pac_estado = run.pac_estado;
            for (int i = 0; i < PAC_OPCOES; i++) v.pac_op[i].tipo = run.pac_op[i].tipo;
            for (int i = 0; i < VITRINE_MAX; i++) v.vitrine[i].tipo = run.vitrine[i].tipo;
            v.adesivo = run.adesivo;
            static char hx[2 * sizeof(run13_t) + 1];
            hex_de(&v, sizeof v, hx);
            salva_grava(chave_run(), hx);
            run_t r;
            bool abriu = des_carrega(&r);
            CONFERE(abriu && r.n_col == run.n_col && r.moedas == 17 && r.adesivo == AD_MIRA && r.amuletos == run.amuletos,
                    "a run salva de antes abre convertida");
            CONFERE(ad_no_lado(&r.col[0], 1) == AD_SELO && ad_no_lado(&r.col[0], 2) == AD_GORJETA
                    && ad_no_lado(&r.col[0], 20) == AD_CHUMBO && ad_quantos(&r.col[0]) == 3
                    && r.col[0].fermento == 9 && r.col[0].selo && !r.col[0].velcro,
                    "a peca convertida: adesivos %d %d %d, Fermento %d", ad_no_lado(&r.col[0], 1), ad_no_lado(&r.col[0], 2),
                    ad_no_lado(&r.col[0], 20), r.col[0].fermento);
            for (int i = 1; i < run.n_col; i++)
                CONFERE(r.col[i].tipo == run.col[i].tipo && !ad_quantos(&r.col[i]), "a peca %d convertida", i);
            des_salva();                              // e salva no formato novo
            CONFERE(des_carrega(&r) && ad_no_lado(&r.col[0], 1) == AD_SELO, "a run convertida salva e abre de novo");
        }
        bool fechado = false, viu[AD_N] = { 0 };
        perfis[0].conq = 0;                          // sem conquistas: os de conquista ficam fora
        for (int l = 0; l < 200; l++) {
            run.lojas = (uint8_t)l;
            monta_adesivos();
            viu[run.adesivo] = true;
            fechado |= ADESIVO[run.adesivo].nivel > 0 || cq_do_adesivo(run.adesivo) >= 0;
        }
        CONFERE(!fechado && viu[AD_CONFETE] && viu[AD_LOBO] && viu[AD_REMENDO], "no Normal, so os adesivos abertos");
        perfis[0].nivel = N_NIVEIS;
        perfis[0].conq = ~0ull;                      // e as conquistas todas
        memset(viu, 0, sizeof viu);
        // A raridade pesa como na vitrine: no primeiro salao, o lendario e raro;
        // no terceiro, bem menos.
        uint32_t sem0 = run.semente;
        int por_rar[DES_ANDARES][4] = { { 0 } }, n_rar[4] = { 0 };
        for (int a = 1; a < AD_N; a++) if (ad_a_venda(a)) n_rar[RAR_ADESIVO[a]]++;
        for (int an = 0; an < DES_ANDARES; an += 2) {
            run.andar = (uint8_t)an;
            for (int sm = 0; sm < 20; sm++)
                for (int l = 0; l < 200; l++) {
                    run.semente = sem0 + (uint32_t)sm * 7919u;
                    run.lojas = (uint8_t)l;
                    monta_adesivos();
                    viu[run.adesivo] = true;
                    por_rar[an][RAR_ADESIVO[run.adesivo]]++;
                }
        }
        run.semente = sem0; run.andar = 0;
        int todos = 0, a_venda = 0;
        for (int a = 1; a < AD_N; a++) { todos += viu[a]; a_venda += ad_a_venda(a); }
        CONFERE(todos == a_venda && !viu[AD_SUJEIRA], "no ultimo nivel, todos os adesivos a venda: %d de %d (e a Sujeira nunca)", todos, a_venda);
        // Por adesivo: [comum, lendario] no 1o salao ~ 3 : 0,4; no 3o, 0,5 : 1,5.
        float c1 = (float)por_rar[0][RAR_COMUM] / n_rar[RAR_COMUM], l1 = (float)por_rar[0][RAR_LENDA] / n_rar[RAR_LENDA];
        float c3 = (float)por_rar[2][RAR_COMUM] / n_rar[RAR_COMUM], l3 = (float)por_rar[2][RAR_LENDA] / n_rar[RAR_LENDA];
        CONFERE(c1 > 5 * l1 && l3 > 2 * c3, "raridade dos adesivos na loja: 1o salao comum %.0f lendario %.0f; 3o comum %.0f lendario %.0f",
                c1, l1, c3, l3);
        perfis[0].nivel = 0;
        CONFERE(preco_adesivo(AD_CHUMBO) == 6 && preco_adesivo(AD_RASPADINHA) == 2 && preco_adesivo(AD_ETIQUETA) == 2,
                "precos dos adesivos");
        monta_loja_run();
        run.dois_adesivos = 0;
        run.adesivo = AD_ELETRONICO;
        run.ad_vendido = 0;
        run.moedas = 2;
        cursor = lj_item_adesivo(0);
        loja_tecla(KEY_ENTER, 0);
        CONFERE(!lj_colando && t_lj_nega[lj_item_adesivo(0)] > 0, "colar sem moedas");
        run.moedas = 20;
        int n = run.n_col;
        run.col[0] = (peca_t){ .tipo = D_D2 };
        ad_cola(&run.col[0], 1, AD_LOBO); ad_cola(&run.col[0], 2, AD_LOBO);   // a moeda cheia
        run.col[1] = (peca_t){ .tipo = D_D6 };
        ad_cola(&run.col[1], 6, AD_CONFETE);
        loja_tecla(KEY_ENTER, 0);
        CONFERE(lj_colando == 1 && cursor == 1, "escolher o dado: comeca no primeiro com lado livre (%d)", cursor);
        cursor = 0;
        loja_tecla(KEY_ENTER, 0);
        CONFERE(lj_colando == 1, "a moeda cheia nao abre os lados");
        loja_tecla(KEY_BKSP, 0);
        CONFERE(!lj_colando && run.moedas == 20 && cursor == lj_item_adesivo(0), "voltar nao custa nada");
        loja_tecla(KEY_ENTER, 0);
        cursor = 1;
        loja_tecla(KEY_ENTER, 0);
        CONFERE(lj_colando == 2 && lj_cola_dado == 1 && cursor == 0, "os lados do D6");
        cursor = 5;
        loja_tecla(KEY_ENTER, 0);
        CONFERE(t_lj_cola <= 0 && run.moedas == 20 && ad_no_lado(&run.col[1], 6) == AD_CONFETE, "o lado ocupado e bloqueado");
        loja_tecla(KEY_BKSP, 0);
        CONFERE(lj_colando == 1 && cursor == 1, "BACKSPACE volta ao dado");
        loja_tecla(KEY_ENTER, 0);
        cursor = 0;
        loja_tecla(KEY_ENTER, 0);
        CONFERE(ad_no_lado(&run.col[1], 1) == AD_ELETRONICO && run.moedas == 15 && run.ad_vendido && run.n_col == n,
                "colar no 1: %d moedas", run.moedas);
        run_t r;
        CONFERE(des_carrega(&r) && ad_no_lado(&r.col[1], 1) == AD_ELETRONICO && ad_no_lado(&r.col[1], 6) == AD_CONFETE
                && r.ad_vendido, "o adesivo colado nao ficou salvo");
        loja_passo(LJ_COLA_FIM + 0.01f);
        CONFERE(!lj_colando && cursor == lj_item_adesivo(0), "depois de colar, a loja volta");
        loja_tecla(KEY_ENTER, 0);
        CONFERE(!lj_colando && run.moedas == 15, "colou duas vezes");
        // A loja de dois adesivos: o segundo se compra sem mexer no primeiro.
        run.dois_adesivos = 1;
        run.adesivo2 = AD_LOBO;
        run.ad_vendido2 = 0;
        run.col[2] = (peca_t){ .tipo = D_D6 };
        CONFERE(lj_item_adesivo(1) == lj_item_adesivo(0) + 1 && lj_item_pacote() == lj_item_adesivo(1) + 1,
                "os itens da loja de dois adesivos");
        cursor = lj_item_adesivo(1);
        loja_tecla(KEY_ENTER, 0);
        cursor = 2;
        loja_tecla(KEY_ENTER, 0);
        cursor = 0;
        loja_tecla(KEY_ENTER, 0);
        CONFERE(ad_no_lado(&run.col[2], 1) == AD_LOBO && run.ad_vendido2 && run.ad_vendido
                && run.moedas == 15 - preco_adesivo(AD_LOBO), "o segundo adesivo: %d moedas", run.moedas);
        CONFERE(des_carrega(&r) && r.dois_adesivos && r.ad_vendido2 && ad_no_lado(&r.col[2], 1) == AD_LOBO,
                "o segundo adesivo nao ficou salvo");
        loja_passo(LJ_COLA_FIM + 0.01f);
        CONFERE(!lj_colando && cursor == lj_item_adesivo(1), "depois de colar o segundo, a loja volta nele");
        run.dois_adesivos = 0;
        // A partida leva os adesivos e devolve como ficaram.
        des_comeca_partida();
        CONFERE(ad_no_lado(&J[0].col[1], 1) == AD_ELETRONICO && ad_no_lado(&J[0].col[0], 2) == AD_LOBO, "a partida sem os adesivos");
        J[0].col[1].fermento = 4;
        ad_moedas[0] = 3;
        venc_partida = 0;
        int m0 = run.moedas;
        des_resultado();
        CONFERE(run.col[1].fermento == 4 && ad_no_lado(&run.col[1], 6) == AD_CONFETE && run.dourado == 3
                && run.moedas == m0 + saque_total(), "a run de volta: fermento %d, dourado %d", run.col[1].fermento, run.dourado);
        salva_limpa_tudo();
        memset(perfis, 0, sizeof perfis);
        perfil_atual = -1;
        modo = modo_antes;
        memset(J, 0, sizeof J);
        limpa();
    }

    // ---- Os adesivos de papel: Nota Dez, Papel Carbono, Papel Bomba,
    // Impermeavel, Lenticular e Neon ------------------------------------------
    {
        int modo_antes = modo;
        modo = M_DESAFIO;
        memset(J, 0, sizeof J);
        J[0].n_col = 8; J[1].n_col = 4;
        for (int i = 0; i < 8; i++) J[0].col[i] = (peca_t){ .tipo = D_D6 };
        for (int i = 0; i < 4; i++) J[1].col[i] = (peca_t){ .tipo = D_D4 };
        int menor, lado, antes, x;
        desfecho_t d;
        // A Nota Dez: vira o lado mais alto (com o Remendo la, 2 a mais),
        // uma vez so (o Avesso do lado mais alto nao vira de volta); no
        // proprio lado mais alto, nao vira.
        peca_t p = { .tipo = D_D6 };
        ad_cola(&p, 1, AD_NOTA_DEZ);
        x = sorteia_peca(D_D6, 0, &p, sempre_um, &menor, &lado, &antes);
        CONFERE(x == 6 && lado == 6 && antes == 1, "Nota Dez no 1 do d6: %d (lado %d, de %d)", x, lado, antes);
        ad_cola(&p, 6, AD_REMENDO);
        x = sorteia_peca(D_D6, 0, &p, sempre_um, &menor, &lado, &antes);
        CONFERE(x == 8 && lado == 6, "Nota Dez com o Remendo no 6: %d (lado %d)", x, lado);
        ad_cola(&p, 6, AD_AVESSO);
        x = sorteia_peca(D_D6, 0, &p, sempre_um, &menor, &lado, &antes);
        CONFERE(x == 6 && lado == 6, "Nota Dez vira uma vez so (o Avesso do 6 nao vira de volta): %d (lado %d)", x, lado);
        peca_t v20 = { .tipo = D_D20 };
        ad_cola(&v20, 3, AD_NOTA_DEZ);
        x = sorteia_peca(D_D20, 0, &v20, sempre_tres, &menor, &lado, &antes);
        CONFERE(x == 20 && lado == 20 && antes == 3, "Nota Dez no 3 do d20: %d (lado %d, de %d)", x, lado, antes);
        p = (peca_t){ .tipo = D_D6 };
        ad_cola(&p, 6, AD_NOTA_DEZ);
        lances_seq[0] = 6; li_seq = 0;
        x = sorteia_peca(D_D6, 0, &p, rola_seq, &menor, &lado, &antes);
        CONFERE(x == 6 && lado == 6 && !antes, "Nota Dez no proprio 6 nao vira: %d (de %d)", x, antes);
        peca_t lastro = { .tipo = D_LASTRO };
        ad_cola(&lastro, 5, AD_NOTA_DEZ);
        lances_seq[0] = 1; lances_seq[1] = 2; li_seq = 0;   // o Lastro: o lance de 12 e descartado; 3 + 2 = o lado 5
        x = sorteia_peca(D_LASTRO, 0, &lastro, rola_seq, &menor, &lado, &antes);
        CONFERE(x == 12 && lado == 12 && antes == 5, "Nota Dez no Lastro: %d (lado %d)", x, lado);

        // O Papel Bomba: rola de novo e soma os dois; o lado do segundo lance
        // nao faz rolar de novo (nem o Reflexivo, nem outro Papel Bomba).
        p = (peca_t){ .tipo = D_D6 };
        for (int l = 1; l <= 6; l++) ad_cola(&p, l, AD_BOMBA);
        lances_seq[0] = 2; lances_seq[1] = 5; lances_seq[2] = 4; li_seq = 0;
        lance_t lb = lanca_peca(D_D6, 0, &p, rola_seq);
        CONFERE(lb.x == 7 && lb.bomba && lb.reflete && lb.x1 == 2 && lb.lado == 5 && li_seq == 2,
                "Papel Bomba: 2 + 5 = %d (lado %d, %d lances)", lb.x, lb.lado, li_seq);
        ad_cola(&p, 5, AD_REFLEXIVO);
        lances_seq[0] = 2; lances_seq[1] = 5; li_seq = 0;
        lb = lanca_peca(D_D6, 0, &p, rola_seq);
        CONFERE(lb.x == 7 && li_seq == 2, "Papel Bomba e depois o Reflexivo: so um lance a mais (%d, %d lances)", lb.x, li_seq);
        ad_cola(&p, 2, AD_REFLEXIVO);
        lances_seq[0] = 2; lances_seq[1] = 4; li_seq = 0;
        lb = lanca_peca(D_D6, 0, &p, rola_seq);
        CONFERE(lb.x == 4 && !lb.bomba && lb.reflete, "o Reflexivo nao soma: %d", lb.x);
        // Na fila: a etiqueta "2+5", pontua 7; no Explosivo, a etiqueta e a do Papel Bomba.
        J[0].col[0] = (peca_t){ .tipo = D_D6 };
        for (int l = 1; l <= 6; l++) ad_cola(&J[0].col[0], l, AD_BOMBA);
        limpa();
        F[0].idx[0] = 0; F[0].tipo[0] = D_D6; F[0].n = 1; F[0].lancados = 1;
        F[0].cru[0] = F[0].valor[0] = 7; F[0].lado[0] = 5; F[0].bomba[0] = true; F[0].bomba1[0] = 2;
        aplica_regra(0, 0);
        joga(1, D_D4, 3);
        d = fim();
        CONFERE(F[0].est[0] == V_VALIDO && !strcmp(F[0].tag[0], "2+5") && d.total[0] == 7 && strstr(veredito, "Papel Bomba") == NULL,
                "Papel Bomba na fila: %s, %d", F[0].tag[0], d.total[0]);
        limpa();
        F[0].idx[0] = 0; F[0].tipo[0] = D_D6; F[0].n = 1; F[0].lancados = 1;
        F[0].cru[0] = F[0].valor[0] = 7; F[0].lado[0] = 5; F[0].bomba[0] = true; F[0].bomba1[0] = 2;
        aplica_regra(0, 0);
        CONFERE(strstr(veredito, "Papel Bomba! 2+5 pontua 7") != NULL, "o veredito do Papel Bomba: %s", veredito);

        // O Papel Carbono: copia o ultimo valido da sequencia (igual, nao
        // cai); o primeiro da sequencia fica com o que tirou.
        J[0].col[1] = (peca_t){ .tipo = D_D6 };
        for (int l = 1; l <= 6; l++) ad_cola(&J[0].col[1], l, AD_CARBONO);
        J[0].col[2] = (peca_t){ .tipo = D_D6 };
        limpa();
        joga_ad(0, 2, 5);
        joga_ad(0, 1, 2);
        CONFERE(F[0].valor[1] == 5 && F[0].cru[1] == 5 && F[0].copiou[1] && F[0].est[0] == V_VALIDO && F[0].est[1] == V_VALIDO
                && !strcmp(F[0].tag[1], "=5") && strstr(veredito, "Papel Carbono copia o 5") != NULL,
                "Papel Carbono depois de um 5: %d (%s, %s)", F[0].valor[1], F[0].tag[1], veredito);
        limpa();
        joga_ad(0, 1, 2);
        CONFERE(F[0].valor[0] == 2 && !F[0].copiou[0] && F[0].est[0] == V_VALIDO, "Papel Carbono primeiro: fica com o 2");
        limpa();                                  // depois da sequencia zerada, tambem nao copia
        joga_ad(0, 2, 5); joga_ad(0, 0, 3); joga_ad(0, 1, 2);
        CONFERE(F[0].valor[2] == 2 && !F[0].copiou[2], "Papel Carbono sem valido antes: %d", F[0].valor[2]);
        J[0].col[3] = (peca_t){ .tipo = D_D6 };   // o Corretivo nao conta: copia o de antes dele
        ad_cola(&J[0].col[3], 6, AD_CORRETIVO);
        limpa();
        joga_ad(0, 2, 4); joga_ad(0, 3, 6); joga_ad(0, 1, 1);
        CONFERE(F[0].valor[2] == 4 && F[0].est[2] == V_VALIDO, "Papel Carbono depois do Corretivo: copia o 4 (%d)", F[0].valor[2]);

        // O Impermeavel: o Vidro com 1 e com ele em cima nao se estilhaca (e
        // so cai pela sequencia, como um 1 comum).
        J[0].col[4] = (peca_t){ .tipo = D_VIDRO };
        ad_cola(&J[0].col[4], 1, AD_IMPERMEAVEL);
        limpa();
        joga_ad(0, 4, 1);
        CONFERE(F[0].est[0] == V_VALIDO && !vidro_quebra(0, 0) && impermeavel(0, 0), "Vidro impermeavel com 1: valido, inteiro");
        limpa();
        joga_ad(0, 2, 3); joga_ad(0, 4, 1);
        CONFERE(F[0].est[1] == V_VALIDO && F[0].est[0] == V_ANULADO && !vidro_quebra(0, 1) && strstr(veredito, "protegido"),
                "Vidro impermeavel com 1 depois de um 3: ele fica, o 3 cai (%s)", veredito);
        J[0].col[5] = (peca_t){ .tipo = D_VIDRO };
        limpa();
        joga_ad(0, 5, 1);
        CONFERE(F[0].est[0] == V_ANULADO && vidro_quebra(0, 0), "o Vidro comum com 1 se estilhaca");
        // O Quebrado mostra sempre o numero gravado: com o Impermeavel nesse
        // lado, ganha a capa e nao se desfaz no fim da rodada; sem, se desfaz.
        {
            jogador_t guarda = J[0];
            J[0].n_col = 12;
            for (int i = 0; i < J[0].n_col; i++) J[0].col[i] = (peca_t){ .tipo = D_D6 };
            J[0].col[6] = (peca_t){ .tipo = D_QUEBRADO, .fixo = 5 };
            ad_cola(&J[0].col[6], 5, AD_IMPERMEAVEL);
            J[0].col[7] = (peca_t){ .tipo = D_QUEBRADO, .fixo = 3 };
            limpa();
            memset(vis_queima, 0, sizeof vis_queima);
            joga_ad(0, 6, 5);
            CONFERE(impermeavel(0, 0), "Quebrado com o Impermeavel no 5: com a capa");
            recolhe_quebrados();
            CONFERE(J[0].n_col == 12 && J[0].col[6].tipo == D_QUEBRADO && !F[0].quebra[0],
                    "Quebrado de capa: nao se desfaz (%d dados)", J[0].n_col);
            limpa();
            memset(vis_queima, 0, sizeof vis_queima);
            joga_ad(0, 7, 3);
            recolhe_quebrados();
            CONFERE(J[0].n_col == 11 && F[0].quebra[0], "Quebrado comum: se desfaz (%d dados)", J[0].n_col);
            J[0] = guarda;
            // Na loja, so o lado do numero gravado leva adesivo: os outros
            // nunca ficam para cima. A pedra negativa nao leva nenhum.
            peca_t q5 = { .tipo = D_QUEBRADO, .fixo = 5 }, qn = { .tipo = D_QUEBRADO, .fixo = (uint8_t)(int8_t)-3 };
            CONFERE(ad_livres(&q5) == 1 && ad_lado_serve(&q5, 5) && !ad_lado_serve(&q5, 4) && ad_cabe(&q5),
                    "Quebrado 5: so o lado 5 (%d livres)", ad_livres(&q5));
            ad_cola(&q5, 5, AD_LOBO);
            CONFERE(!ad_cabe(&q5) && !ad_livres(&q5), "Quebrado 5 com o lado 5 ocupado: nao cabe mais");
            CONFERE(!ad_cabe(&qn), "a pedra negativa nao leva adesivo");
            peca_t d6 = { .tipo = D_D6 };
            CONFERE(ad_livres(&d6) == 6 && ad_cabe(&d6), "o d6 segue com os 6 lados");
        }
        // Agindo, a capa fica na peca ate o fim da partida: depois, nem a
        // sequencia o anula (o Fragil dele nunca quebra).
        J[0].col[3] = (peca_t){ .tipo = D_D6 };
        ad_cola(&J[0].col[3], 6, AD_IMPERMEAVEL);
        ad_cola(&J[0].col[3], 2, AD_FRAGIL);
        limpa();
        joga_ad(0, 3, 6);
        joga(1, D_D4, 3);
        d = fim();
        bool ev_capa = false;
        for (int i = 0; i < n_ev; i++) ev_capa |= ev_tipo_ad(i, AD_IMPERMEAVEL);
        CONFERE(d.capa[0] == 1 && ev_capa && d.total[0] == 6, "Impermeavel: a capa (bits %d), o evento", d.capa[0]);
        adesivos_ficam(0, &d);
        CONFERE(J[0].col[3].capa, "a capa ficou no dado");
        limpa();
        joga_ad(0, 2, 4); joga_ad(0, 3, 2);       // o 2 do Fragil depois de um 4: com a capa, fica (o 4 cai)
        CONFERE(F[0].est[1] == V_VALIDO && F[0].est[0] == V_ANULADO && strstr(veredito, "protegido"),
                "com a capa, a sequencia nao anula o 2 (%s)", veredito);
        joga(1, D_D4, 3);
        d = fim();
        adesivos_ficam(0, &d);
        CONFERE(!d.fragil[0] && J[0].col[3].tipo == D_D6 && d.total[0] == 2 + FRAGIL_PONTOS,
                "com a capa, o Fragil vale e nao quebra: %d", d.total[0]);
        limpa();                                  // e o dado de antes, de capa, segura a queda do seguinte
        joga_ad(0, 3, 5); joga_ad(0, 2, 3);
        CONFERE(F[0].est[0] == V_VALIDO && F[0].est[1] == V_ANULADO && strstr(veredito, "o 5 está protegido"),
                "o 3 depois do 5 de capa: so o 3 cai (%s)", veredito);
        // Os ataques do oponente miram nele como sempre e batem na capa: o
        // Carrasco com 4 (o maior), o Laser com 6 (o ultimo) - e nao passam
        // para outro dado.
        J[1].col[0] = (peca_t){ .tipo = D_CARRASCO }; J[1].col[1] = (peca_t){ .tipo = D_LASER };
        J[1].n_col = 4;
        limpa();
        joga_ad(0, 2, 3); joga_ad(0, 3, 5);
        joga_ad(1, 0, 4);
        d = fim();
        int ev_atk = -1;
        for (int i = 0; i < n_ev; i++) if (ev[i].tipo == EV_ANULA && ev[i].de_j == 1) ev_atk = i;
        CONFERE(d.est[0][0] == V_VALIDO && d.est[0][1] == V_VALIDO && ev_atk >= 0 && ev[ev_atk].alvo_k == 1 && ev[ev_atk].bloqueado == 2,
                "o Carrasco bate na capa do 5 e nao pega o 3");
        limpa();
        joga_ad(0, 3, 5); joga_ad(0, 2, 6);       // agora o de capa e o primeiro; o Laser mira o ultimo (o 6)
        joga_ad(1, 1, 6);
        d = fim();
        CONFERE(d.est[0][0] == V_VALIDO && d.est[0][1] == V_ANULADO, "o Laser no ultimo, sem capa: anula o 6");
        limpa();
        joga_ad(0, 2, 3); joga_ad(0, 3, 5);       // o de capa e o ultimo: bloqueado, o 3 fica
        joga_ad(1, 1, 6);
        d = fim();
        CONFERE(d.est[0][0] == V_VALIDO && d.est[0][1] == V_VALIDO, "o Laser bate na capa do ultimo");
        // O Egoista que chega anula os outros - menos o de capa.
        J[0].col[7] = (peca_t){ .tipo = D_EGOISTA };
        limpa();
        joga_ad(0, 2, 2); joga_ad(0, 3, 4); joga_ad(0, 7, 6);
        CONFERE(F[0].est[0] == V_ANULADO && F[0].est[1] == V_VALIDO && F[0].est[2] == V_VALIDO, "o Egoista nao anula o de capa");
        J[0].col[7] = (peca_t){ .tipo = D_D8 };
        limpa();                                  // com a capa, o evento nao se repete
        joga_ad(0, 3, 6);
        d = fim();
        ev_capa = false;
        for (int i = 0; i < n_ev; i++) ev_capa |= ev_tipo_ad(i, AD_IMPERMEAVEL);
        CONFERE(!ev_capa && !d.capa[0], "a capa nao se repete");
        // A Ficha Fogo mira o maior, como sempre: o de capa nao queima, e o
        // fogo nao passa para outro (o evento diz que ele esta protegido).
        J[0].col[6] = (peca_t){ .tipo = D_FOGO };
        limpa();
        joga_ad(0, 6, 2); joga_ad(0, 2, 4); joga_ad(0, 3, 5);   // o 5: um lado sem adesivo, mas com a capa de antes
        d = fim();
        int ev_fogo = -1;
        for (int i = 0; i < n_ev; i++) if (ev[i].tipo == EV_FOGO) ev_fogo = i;
        CONFERE(F[0].est[0] == V_VALIDO && F[0].est[2] == V_VALIDO && !d.queima[0][2] && !d.queima[0][1]
                && ev_fogo >= 0 && ev[ev_fogo].alvo_k == 2 && ev[ev_fogo].bloqueado == 4 && d.total[0] == 2 + 4 + 5 + 10,
                "a Ficha Fogo no de capa: bloqueado, nada queima (%d %d, total %d)", d.queima[0][1], d.queima[0][2], d.total[0]);
        J[0].col[3].capa = 0;                     // sem a capa, queima o 5
        d = fim();
        CONFERE(d.queima[0][2] && !d.queima[0][1], "sem a capa, a Ficha Fogo queima o 5");
        J[0].col[3].capa = 1;
        // Duas Fichas Fogo: a primeira no de capa (bloqueada), a segunda no
        // seguinte - o mesmo de sempre, sem capa ou com ela.
        J[0].col[7] = (peca_t){ .tipo = D_FOGO };
        limpa();
        joga_ad(0, 6, 1); joga_ad(0, 7, 2); joga_ad(0, 2, 4); joga_ad(0, 3, 5);
        d = fim();
        CONFERE(!d.queima[0][3] && d.queima[0][2], "duas Fichas Fogo: o de capa fica, o 4 queima (%d %d)", d.queima[0][2], d.queima[0][3]);
        J[0].col[7] = (peca_t){ .tipo = D_D8 };
        // A Medusa: o de capa nao vira pedra.
        J[0].col[6] = (peca_t){ .tipo = D_MEDUSA };
        limpa();
        joga_ad(0, 2, 3); joga_ad(0, 3, 5); joga_ad(0, 6, 6);
        d = fim();
        int ev_med = -1;
        for (int i = 0; i < n_ev; i++) if (ev[i].tipo == EV_MEDUSA) ev_med = i;
        CONFERE(d.medusa[0] && ev_med >= 0 && !(ev[ev_med].mascara >> 1 & 1) && (ev[ev_med].mascara & 1)
                && ev[ev_med].bloqueado == 2, "Medusa: o de capa fora da pedra (mascara %d, bloqueado %d)",
                ev_med >= 0 ? ev[ev_med].mascara : -1, ev_med >= 0 ? ev[ev_med].bloqueado : -1);
        resolvido = d;
        medusa_petrifica(0, &d);
        CONFERE(J[0].col[3].tipo == D_D6 && J[0].col[2].tipo == D_QUEBRADO, "Medusa: o de capa segue um d6");
        J[0].col[2] = (peca_t){ .tipo = D_D6 };
        // A Autofagia ia comer o de capa: ele se protege (nao e comido).
        J[0].col[6] = (peca_t){ .tipo = D_AUTOFAGIA };
        limpa();
        joga_ad(0, 3, 2); joga_ad(0, 2, 4); joga_ad(0, 6, 6);   // o menor que vale e o 2, com a capa
        d = fim();
        CONFERE(d.est[0][0] == V_VALIDO && !d.come[0], "Autofagia no de capa: bloqueada (est %d, come %d)", d.est[0][0], d.come[0]);
        J[0].col[3].capa = 0;
        d = fim();
        CONFERE(d.est[0][0] == V_VALIDO && d.come[0] == 1, "Autofagia sem a capa: come o 2, que ainda vale (est %d, come %d)", d.est[0][0], d.come[0]);
        J[0].col[3].capa = 1;
        // A capa e so da partida.
        peca_t cp = { .tipo = D_D6, .capa = 1 };
        zera_acumuladores(&cp, 1);
        CONFERE(!cp.capa, "a capa sai no fim da partida");

        // O Lenticular: valendo, x2; anulado, -4 no seu placar.
        J[0].col[3] = (peca_t){ .tipo = D_D6 };
        ad_cola(&J[0].col[3], 6, AD_LENTICULAR);
        ad_cola(&J[0].col[3], 1, AD_LENTICULAR);
        limpa();
        joga_ad(0, 3, 6);
        joga(1, D_D4, 3);
        d = fim();
        CONFERE(d.total[0] == 12, "Lenticular valendo: %d", d.total[0]);
        limpa();
        joga_ad(0, 2, 5); joga_ad(0, 7, 6); joga_ad(0, 3, 1);   // o 1 cai e leva o 6; o 5 fica
        joga(1, D_D4, 3);
        d = fim();
        CONFERE(d.total[0] == 5 - LENTICULAR_PERDE && d.delta[0] == -LENTICULAR_PERDE, "Lenticular anulado: %d", d.total[0]);

        // O Neon: valendo, +2 por adesivo no dado (ele junto).
        J[0].col[3] = (peca_t){ .tipo = D_D6 };
        ad_cola(&J[0].col[3], 6, AD_NEON);
        ad_cola(&J[0].col[3], 1, AD_CONFETE); ad_cola(&J[0].col[3], 2, AD_LOBO);
        ad_cola(&J[0].col[3], 3, AD_REMENDO); ad_cola(&J[0].col[3], 4, AD_BIS);
        limpa();
        joga_ad(0, 3, 6);
        joga(1, D_D4, 3);
        d = fim();
        CONFERE(d.total[0] == 6 + 5 * NEON_CADA, "Neon com 5 adesivos: %d", d.total[0]);
        limpa();
        joga_ad(0, 2, 5); joga_ad(0, 7, 6); joga_ad(0, 0, 2); joga_ad(0, 3, 6);   // o 2 cai e leva o 6; o Neon depois vale
        d = fim();
        CONFERE(d.total[0] == 5 + 6 + 5 * NEON_CADA, "Neon depois da queda: %d", d.total[0]);

        // ---- O Infectado, o Barro e a Sujeira ----------------------------------
        {
            jogador_t g0 = J[0], g1 = J[1];
            for (int q = 0; q < 2; q++) {
                J[q].n_col = 10;
                for (int i = 0; i < 10; i++) { J[q].col[i] = (peca_t){ .tipo = D_D6 }; J[q].onde[i] = NA_BOLSA; }
            }
            // O Infectado no 4: tirando 4, na hora do pouso um Infectado novo
            // gruda num lado livre da bolsa; no fim, valendo, so os +2.
            ad_cola(&J[0].col[0], 4, AD_INFECTADO);
            limpa();
            joga_ad(0, 0, 4); joga(1, D_D4, 3);
            pouso_ad_t o[2] = { 0 };
            int pegou = adesivos_no_pouso(0, 0, o, 2), inf = 0;
            for (int i = 0; i < J[0].n_col; i++) inf += ad_conta(&J[0].col[i], AD_INFECTADO);
            CONFERE(pegou == 1 && inf == 2 && o[0].ad == AD_INFECTADO && o[0].q == 0 && o[0].n == 1
                    && ad_no_lado(&J[0].col[o[0].i], lado_da_mascara(o[0].lados)) == AD_INFECTADO,
                    "Infectado: no pouso, pega num lado livre (%d, %d)", pegou, inf);
            d = fim();
            inf = 0;
            for (int i = 0; i < J[0].n_col; i++) inf += ad_conta(&J[0].col[i], AD_INFECTADO);
            CONFERE(d.total[0] == 4 + INFECTADO_PONTOS && inf == 2, "Infectado: no fim, so os +%d (%d, %d germes)", INFECTADO_PONTOS, d.total[0], inf);
            int ip = o[0].i, lp = lado_da_mascara(o[0].lados);
            J[0].col[ip].ad[lp - 1] = AD_NADA;      // a mesma mesa escolhe o mesmo lugar, sem gastar o sorteio
            uint32_t s0 = semente;
            pegou = adesivos_no_pouso(0, 0, o, 2);
            CONFERE(pegou == 1 && o[0].i == ip && lado_da_mascara(o[0].lados) == lp && semente == s0, "Infectado: o mesmo lugar de novo");
            // O lance de verdade: espalha no pouso, e o germe voa (o veredito
            // espera); se o oponente corre depois, o Infectado novo fica.
            J[0].col[ip].ad[lp - 1] = AD_NADA;
            limpa(); n_pouso = 0;
            joga_ad(0, 0, 4);
            adesivos_pousou(0, 0);
            CONFERE(n_pouso == 1 && pouso_q[0].ad == AD_INFECTADO && pouso_q[0].i == ip && ad_no_lado(&J[0].col[ip], lp) == AD_INFECTADO,
                    "Infectado no lance: pega na hora e a mesa mostra (%d)", n_pouso);
            int pote0 = pote;
            pote = 10; vez = 1; fase = F_APOSTA;
            executa(OP_CORRER);
            CONFERE(ad_no_lado(&J[0].col[ip], lp) == AD_INFECTADO && fase == F_RESULTADO, "Infectado: o oponente correu, e ele fica");
            pote = pote0; n_pouso = 0;
            // A IA, imaginando o lance, nao espalha, nao suja e nao molda nada.
            {
                jogador_t g = J[0];
                static const uint8_t POUSAM[3] = { AD_INFECTADO, AD_BARRO, AD_MASSINHA };
                for (int a = 0; a < 3; a++) {
                    J[0].col[5] = (peca_t){ .tipo = D_D6 };       // a Massinha precisa de um lado livre: o 1
                    for (int l = 1; l <= 6; l++) if (a != 2 || l > 1) ad_cola(&J[0].col[5], l, POUSAM[a]);
                    jogador_t antes = J[0], antes1 = J[1];
                    bool caiu = false, igual = true;
                    for (int t = 0; t < 8; t++) {
                        limpa();
                        F[0].idx[0] = 5; F[0].tipo[0] = D_D6; F[0].n = 1;
                        sim_lanca(0);
                        caiu |= ad_fila(0, 0) == POUSAM[a];
                        igual &= !memcmp(&antes.col, &J[0].col, sizeof antes.col) && !memcmp(&antes1.col, &J[1].col, sizeof antes1.col);
                    }
                    CONFERE(caiu && igual, "a IA imaginando o lance nao mexe nas bolsas (%s)", ADESIVO[POUSAM[a]].nome);
                }
                J[0] = g;
            }
            // Anulado tambem espalha (no pouso), mas sem os +2; carimbado, dois germes.
            limpa();
            joga(0, D_D6, 6); joga_ad(0, 0, 4);
            pegou = adesivos_no_pouso(0, 1, o, 2);
            d = fim();
            CONFERE(d.est[0][1] == V_ANULADO && pegou == 1 && d.semente[0] == 0, "Infectado anulado: espalha, sem os pontos (%d)",
                    d.semente[0]);
            ad_cola(&J[0].col[3], 2, AD_CARIMBO);
            limpa();
            joga_ad(0, 3, 2); joga_ad(0, 0, 4);
            pegou = adesivos_no_pouso(0, 1, o, 2);
            CONFERE(pegou == 2 && (o[0].i != o[1].i || o[0].lados != o[1].lados), "Infectado carimbado: dois germes (%d)", pegou);
            // Sem lado livre na bolsa: nada pega; valendo, os +2; anulado, nada.
            for (int i = 0; i < J[0].n_col; i++)
                for (int l = 1; l <= 6; l++) if (!ad_no_lado(&J[0].col[i], l)) ad_cola(&J[0].col[i], l, AD_LOBO);
            limpa();
            joga_ad(0, 0, 4);
            pegou = adesivos_no_pouso(0, 0, o, 2);
            d = fim();
            CONFERE(pegou == 0 && d.semente[0] == INFECTADO_PONTOS, "Infectado sem lado livre: so os +%d (%d)", INFECTADO_PONTOS, pegou);
            limpa();
            joga(0, D_D6, 6); joga_ad(0, 0, 4);
            d = fim();
            CONFERE(d.semente[0] == 0 && n_ev == 0, "Infectado anulado e sem lado livre: nada (%d eventos)", n_ev);
            // A cara de cima de um dado que ja caiu nesta rodada (e a de baixo
            // da Dupla Face de cima) nao pega nada: o que ja caiu nao muda.
            J[0].col[1].ad[5 - 1] = AD_NADA;             // so o 5 do dado 1 livre
            limpa();
            joga_ad(0, 1, 5); joga_ad(0, 0, 4);          // o dado 1 ja na mesa, com o 5 para cima
            pegou = adesivos_no_pouso(0, 1, o, 2);
            CONFERE(pegou == 0 && ad_no_lado(&J[0].col[1], 5) == AD_NADA, "Infectado: nao pega na cara de cima de um dado na mesa (%d)", pegou);
            limpa();
            joga_ad(0, 0, 4);                            // o dado 1 fora da mesa: pega ali
            pegou = adesivos_no_pouso(0, 0, o, 2);
            CONFERE(pegou == 1 && o[0].i == 1 && o[0].lados == 1u << 5, "Infectado: o mesmo lado, fora da mesa, pega (%d)", pegou);
            int lb = ad_oposto(D_D6, 5);
            ad_cola(&J[0].col[1], 5, AD_DUPLA);
            J[0].col[1].ad[lb - 1] = AD_NADA;            // agora so o lado de baixo da Dupla Face livre
            limpa();
            joga_ad(0, 1, 5); joga_ad(0, 0, 4);
            pegou = adesivos_no_pouso(0, 1, o, 2);
            CONFERE(pegou == 0 && ad_no_lado(&J[0].col[1], lb) == AD_NADA, "Infectado: nem embaixo da Dupla Face na mesa (%d)", pegou);
            ad_cola(&J[0].col[1], 5, AD_LOBO); ad_cola(&J[0].col[1], lb, AD_LOBO);
            // Pega no Adesivado (que, cheio, vira o Mais Adesivado no fim da
            // partida); no que a Autofagia comeu, nao: ele saiu da partida.
            J[0].col[1] = (peca_t){ .tipo = D_ADESIVADO };
            for (int l = 1; l <= 5; l++) ad_cola(&J[0].col[1], l, AD_CONFETE);
            limpa();
            joga_ad(0, 0, 4);
            pegou = adesivos_no_pouso(0, 0, o, 2);
            CONFERE(pegou == 1 && o[0].i == 1 && o[0].lados == 1u << 6, "Infectado: pega no Adesivado (%d, lado %d)", o[0].i,
                    lado_da_mascara(o[0].lados));
            zera_acumuladores(J[0].col, J[0].n_col);
            CONFERE(J[0].col[1].tipo == D_MAIS_ADESIVADO, "o Adesivado que o Infectado encheu vira o Mais Adesivado");
            J[0].col[2] = (peca_t){ .tipo = D_D6 };
            for (int l = 1; l <= 5; l++) ad_cola(&J[0].col[2], l, AD_CONFETE);
            J[0].onde[2] = COMIDO;
            limpa();
            joga_ad(0, 0, 4);
            pegou = adesivos_no_pouso(0, 0, o, 2);
            CONFERE(!(pegou == 1 && o[0].i == 2), "Infectado: nao pega no dado comido (%d, %d)", pegou, o[0].i);
            J[0].onde[2] = NA_BOLSA;
            // O Barro: assim que o dado cai, valendo ou nao, um lado livre de um
            // dado do oponente vira Sujeira; no fim da rodada, nada mais.
            for (int q = 0; q < 2; q++)
                for (int i = 0; i < 10; i++) J[q].col[i] = (peca_t){ .tipo = D_D6 };
            ad_cola(&J[0].col[1], 2, AD_BARRO);
            limpa();
            joga_ad(0, 1, 2);
            pegou = adesivos_no_pouso(0, 0, o, 2);
            int bi = o[0].i, ls = lado_da_mascara(o[0].lados), suj = 0;
            for (int i = 0; i < J[1].n_col; i++) suj += ad_conta(&J[1].col[i], AD_SUJEIRA);
            CONFERE(pegou == 1 && BARRO_LADOS == 1 && o[0].ad == AD_BARRO && o[0].j == 0 && o[0].q == 1 && o[0].n == 1 && !o[0].capa
                    && suj == 1 && ad_no_lado(&J[1].col[bi], ls) == AD_SUJEIRA, "Barro: no pouso, %d lado de um dado do oponente", suj);
            joga(1, D_D4, 3);
            d = fim();
            bool barro_fim = false;
            for (int i = 0; i < n_ev; i++) barro_fim |= ev_tipo_ad(i, AD_BARRO);
            suj = 0;
            for (int i = 0; i < J[1].n_col; i++) suj += ad_conta(&J[1].col[i], AD_SUJEIRA);
            CONFERE(d.total[1] == 3 && suj == 1 && !barro_fim, "Barro: no fim, nada mais (%d Sujeira)", suj);
            // Anulado tambem suja; e a mesa mostra, na hora.
            limpa(); n_pouso = 0;
            joga(0, D_D6, 6); joga_ad(0, 1, 2);
            adesivos_pousou(0, 1);
            d = fim();
            int ba = pouso_q[0].i, la = lado_da_mascara(pouso_q[0].lados);
            CONFERE(d.est[0][1] == V_ANULADO && n_pouso == 1 && pouso_q[0].ad == AD_BARRO && pouso_q[0].n == 1
                    && ad_no_lado(&J[1].col[ba], la) == AD_SUJEIRA, "Barro anulado: suja do mesmo jeito (%d)", n_pouso);
            J[1].col[ba].ad[la - 1] = AD_NADA;            // so a primeira Sujeira fica, para os testes de baixo
            n_pouso = 0;
            // A Sujeira: tirando o lado sujo, -2 no placar dele, valendo ou nao.
            limpa();
            joga(0, D_D4, 3); joga_ad(1, bi, ls);
            d = fim();
            CONFERE(d.bruto[1] == ls - SUJEIRA_PONTOS, "Sujeira: o %d sujo vale %d", ls, d.bruto[1]);
            // O Neon conta a Sujeira como um adesivo do dado.
            int ln = 1;
            while (ad_no_lado(&J[1].col[bi], ln)) ln++;
            ad_cola(&J[1].col[bi], ln, AD_NEON);
            limpa();
            joga_ad(1, bi, ln);
            d = fim();
            CONFERE(d.total[1] == ln + 2 * NEON_CADA, "Neon com a Sujeira no dado: conta os dois (%d)", d.total[1]);
            // A Sujeira fica para sempre: nem o fim da partida a tira.
            zera_acumuladores(J[1].col, J[1].n_col);
            CONFERE(ad_no_lado(&J[1].col[bi], ls) == AD_SUJEIRA && ad_no_lado(&J[1].col[bi], ln) == AD_NEON, "a Sujeira fica para sempre");
            // O Impermeavel: o dado sorteado com a bolha nao suja - a bolha de
            // antes, ou a que ele ganhou caindo no lado dela nesta rodada.
            for (int i = 0; i < 10; i++) {               // so o dado 0 dele tem lado livre
                J[1].col[i] = (peca_t){ .tipo = D_D6 };
                for (int l = 1; l <= 6; l++) if (i || l == 3) ad_cola(&J[1].col[i], l, i ? AD_LOBO : AD_IMPERMEAVEL);
            }
            J[1].col[0].capa = 1;
            limpa();
            joga_ad(0, 1, 2);
            pegou = adesivos_no_pouso(0, 0, o, 2);
            CONFERE(pegou == 1 && o[0].i == 0 && o[0].capa && o[0].n == 0 && ad_conta(&J[1].col[0], AD_SUJEIRA) == 0,
                    "Barro: a bolha de antes segura o barro (%d)", o[0].n);
            J[1].col[0].capa = 0;
            limpa(); primeiro = 1;                       // ele abriu a rodada, e o dado 0 caiu no Impermeavel
            joga_ad(1, 0, 3); joga_ad(0, 1, 2);
            pegou = adesivos_no_pouso(0, 0, o, 2);
            CONFERE(pegou == 1 && o[0].capa && ad_conta(&J[1].col[0], AD_SUJEIRA) == 0,
                    "Barro: caindo no Impermeavel nesta rodada, antes do barro, tambem segura (%d)", o[0].n);
            limpa();
            joga_ad(0, 1, 2);
            pegou = adesivos_no_pouso(0, 0, o, 2);
            CONFERE(pegou == 1 && !o[0].capa && o[0].i == 0 && o[0].n == 1 && lado_da_mascara(o[0].lados) != 3
                    && ad_conta(&J[1].col[0], AD_SUJEIRA) == 1, "Barro: sem a bolha, suja (%d)", o[0].n);
            CONFERE(!ad_a_venda(AD_SUJEIRA) && !ad_no_premio(AD_SUJEIRA) && !adesivo_liberado(AD_SUJEIRA)
                    && ad_a_venda(AD_BARRO) && ad_a_venda(AD_INFECTADO), "a Sujeira nao se vende");
            J[0] = g0; J[1] = g1;
        }

        // ---- O Chiclete: no pouso, o dado gruda e abre a proxima sequencia ------
        {
            jogador_t g0 = J[0], g1 = J[1];
            pouso_ad_t o[2];
            J[0].n_col = 4;
            for (int i = 0; i < 4; i++) { J[0].col[i] = (peca_t){ .tipo = D_D6 }; J[0].onde[i] = NA_BOLSA; }
            ad_cola(&J[0].col[1], 3, AD_CHICLETE);
            ad_cola(&J[0].col[2], 5, AD_CHICLETE);
            limpa();
            joga_ad(0, 1, 3);
            int pegou = adesivos_no_pouso(0, 0, o, 2);
            CONFERE(pegou == 1 && o[0].ad == AD_CHICLETE && o[0].i == 1 && F[0].chiclete == 1 && J[0].col[1].chiclete
                    && chic_valor[0] == 3 && chic_lado[0] == 3, "Chiclete: gruda assim que cai, com o 3 (%d)", pegou);
            joga_ad(0, 2, 5);                            // dois Chicletes: so o primeiro gruda
            pegou = adesivos_no_pouso(0, 1, o, 2);
            CONFERE(pegou == 0 && F[0].chiclete == 1 && !J[0].col[2].chiclete && chic_valor[0] == 3,
                    "Chiclete: so o primeiro gruda (%d)", pegou);
            // A Purpurina conta o que grudou; o segundo, que nao grudou, nao.
            ad_cola(&J[0].col[3], 6, AD_PURPURINA);
            joga_ad(0, 3, 6);
            d = fim();
            CONFERE(d.semente[0] == PURPURINA_CADA * 2, "Chiclete: a Purpurina conta o que grudou, e so ele (%d)", d.semente[0]);
            J[0].col[3] = (peca_t){ .tipo = D_D6 };
            J[0].col[1].chiclete = 0;
            limpa();
            joga(0, D_D6, 6); joga_ad(0, 1, 3);          // anulado pela sequencia: gruda tambem
            pegou = adesivos_no_pouso(0, 1, o, 2);
            CONFERE(F[0].est[1] == V_ANULADO && pegou == 1 && F[0].chiclete == 2 && J[0].col[1].chiclete,
                    "Chiclete anulado: gruda tambem (%d)", pegou);
            J[0].col[1].chiclete = 0;
            // O lance de verdade: gruda no pouso e a mesa mostra; se alguem corre
            // depois - o oponente ou ele mesmo -, ele fica grudado do mesmo jeito.
            for (int quem = 1; quem >= 0; quem--) {
                limpa(); n_pouso = 0;
                joga_ad(0, 1, 3);
                adesivos_pousou(0, 0);
                CONFERE(n_pouso == 1 && pouso_q[0].ad == AD_CHICLETE && pouso_q[0].k == 0 && J[0].col[1].chiclete,
                        "Chiclete no lance: gruda na hora e a mesa mostra (%d)", n_pouso);
                int pote0 = pote;
                pote = 10; vez = quem; fase = F_APOSTA;
                executa(OP_CORRER);
                CONFERE(J[0].col[1].chiclete && chic_valor[0] == 3 && chic_lado[0] == 3 && fase == F_RESULTADO,
                        "Chiclete: %s correu, e ele fica grudado", quem ? "o oponente" : "ele mesmo");
                pote = pote0; n_pouso = 0;
                J[0].fichas = g0.fichas; J[1].fichas = g1.fichas;
            }
            // A rodada seguinte: ele volta para a mao e ja abre a sequencia, pousado
            // com o 3, sem rolar - e nao sai dela, nem gruda de novo.
            descarta_mao(&J[0]);
            CONFERE(J[0].n_mao == 1 && J[0].mao[0] == 1 && J[0].onde[1] == NA_MAO, "Chiclete: volta para a mao");
            limpa();
            uint32_t s0 = semente;
            gruda_chiclete(0);
            CONFERE(F[0].n == 1 && F[0].lancados == 1 && F[0].idx[0] == 1 && F[0].valor[0] == 3 && F[0].lado[0] == 3
                    && F[0].est[0] == V_VALIDO && F[0].grudado && !J[0].col[1].chiclete && semente == s0,
                    "Chiclete: abre a sequencia ja com o 3, sem rolar");
            CONFERE(n_pouso == 0 && F[0].chiclete == 0, "Chiclete: o grudado chega no lado dele e nao gruda de novo");
            int vez0 = vez; vez = 0;
            poe_na_fila(0);                              // tentar tirar o grudado: nao sai
            vez = vez0;
            CONFERE(F[0].n == 1 && F[0].idx[0] == 1, "Chiclete: o grudado nao sai da sequencia");
            joga_ad(0, 3, 2);                            // menor que o 3: a sequencia derruba os dois
            d = fim();
            CONFERE(F[0].chiclete == 0 && d.est[0][0] == V_ANULADO && d.est[0][1] == V_ANULADO,
                    "Chiclete: grudado, nao gruda de novo; a sequencia derruba os dois");
            // Em ciclos: usado grudado, ele desgruda e sai da mao como os outros;
            // a proxima vez que rolar e cair no Chiclete, gruda de novo (na mesma
            // partida).
            adesivos_ficam(0, &d);
            descarta_mao(&J[0]);
            CONFERE(!J[0].col[1].chiclete && J[0].n_mao == 0 && J[0].onde[1] == FORA, "Chiclete: usado grudado, desgruda");
            limpa();
            joga_ad(0, 1, 3);                            // rolou normal e caiu no Chiclete outra vez
            pegou = adesivos_no_pouso(0, 0, o, 2);
            CONFERE(pegou == 1 && J[0].col[1].chiclete && chic_valor[0] == 3, "Chiclete: desgrudado, gruda de novo (%d)", pegou);
            J[0].col[1].chiclete = 0;
            // Pela Dupla Face (o Chiclete embaixo) gruda tambem, com o lado de cima.
            J[0].col[2] = (peca_t){ .tipo = D_D6 };
            ad_cola(&J[0].col[2], 2, AD_DUPLA); ad_cola(&J[0].col[2], 5, AD_CHICLETE);
            limpa();
            joga_ad(0, 2, 2);
            pegou = adesivos_no_pouso(0, 0, o, 2);
            CONFERE(pegou == 1 && J[0].col[2].chiclete && chic_valor[0] == 2 && chic_lado[0] == 2,
                    "Chiclete pela Dupla Face: gruda com o 2 (%d)", pegou);
            J[0].col[2].chiclete = 0;
            // Comido pela Autofagia, nao volta; e o fim da partida desgruda.
            J[0].col[1].chiclete = 1; J[0].onde[1] = COMIDO;
            descarta_mao(&J[0]);
            CONFERE(J[0].n_mao == 0 && !J[0].col[1].chiclete, "Chiclete: o comido nao volta para a mao");
            J[0].col[2].chiclete = 1;
            zera_acumuladores(J[0].col, J[0].n_col);
            CONFERE(!J[0].col[2].chiclete, "Chiclete: o fim da partida desgruda");
            J[0] = g0; J[1] = g1;
            limpa();
        }

        // ---- A Massinha: assim que cai, o lado mais baixo sem adesivo ganha um Remendo
        {
            jogador_t g0 = J[0];
            J[0].n_col = 2;
            for (int i = 0; i < 2; i++) { J[0].col[i] = (peca_t){ .tipo = D_D6 }; J[0].onde[i] = NA_BOLSA; }
            ad_cola(&J[0].col[0], 4, AD_MASSINHA);
            ad_cola(&J[0].col[0], 1, AD_CONFETE);           // o 1 ja tem adesivo: o Remendo vai no 2
            limpa();
            joga_ad(0, 0, 4);
            pouso_ad_t o[2] = { 0 };
            int n = adesivos_no_pouso(0, 0, o, 2);
            CONFERE(n == 1 && o[0].ad == AD_MASSINHA && o[0].q == 0 && o[0].i == 0 && o[0].lados == 1u << 2 && o[0].n == 1
                    && ad_no_lado(&J[0].col[0], 2) == AD_REMENDO && remenda(&J[0].col[0], 2) == 4,
                    "Massinha: no pouso, o 2 (o 1 ja tem adesivo) ganha o Remendo e passa a tirar 4 (%d)", n);
            d = fim();
            bool massinha_fim = false;
            for (int i = 0; i < n_ev; i++) massinha_fim |= ev_tipo_ad(i, AD_MASSINHA);
            CONFERE(d.total[0] == 4 && !massinha_fim && ad_no_lado(&J[0].col[0], 3) == AD_NADA, "Massinha: no fim, nada mais (%d)", d.total[0]);
            limpa();
            joga_ad(0, 1, 6); joga_ad(0, 0, 4);             // menor que o 6: anulada, molda do mesmo jeito
            n = adesivos_no_pouso(0, 1, o, 2);
            d = fim();
            CONFERE(d.est[0][1] == V_ANULADO && n == 1 && o[0].i == 0 && o[0].lados == 1u << 3 && ad_no_lado(&J[0].col[0], 3) == AD_REMENDO,
                    "Massinha: anulada tambem molda (o 3)");
            // O lance de verdade: molda na hora, a mesa mostra (o veredito espera),
            // e o Remendo fica mesmo se o oponente correr.
            limpa(); n_pouso = 0;
            joga_ad(0, 0, 4);
            adesivos_pousou(0, 0);
            CONFERE(n_pouso == 1 && pouso_q[0].ad == AD_MASSINHA && pouso_q[0].lados == 1u << 5 && ad_no_lado(&J[0].col[0], 5) == AD_REMENDO,
                    "Massinha no lance: molda na hora e a mesa mostra (%d)", n_pouso);
            {
                jogador_t g1 = J[1];
                int pote0 = pote, vez0 = vez, fase0 = fase;
                pote = 10; vez = 1; fase = F_APOSTA;
                executa(OP_CORRER);
                CONFERE(ad_no_lado(&J[0].col[0], 5) == AD_REMENDO && fase == F_RESULTADO, "Massinha: o oponente correu, e o Remendo fica");
                pote = pote0; vez = vez0; fase = fase0; J[1] = g1;
            }
            n_pouso = 0;
            for (int l = 1; l <= 6; l++) if (!ad_no_lado(&J[0].col[0], l)) ad_cola(&J[0].col[0], l, AD_CONFETE);
            limpa();
            joga_ad(0, 0, 4);
            n = adesivos_no_pouso(0, 0, o, 2);
            CONFERE(n == 0, "Massinha: com todos os lados cheios, nada (%d)", n);
            J[0] = g0;
            limpa();
        }

        // ---- O Carimbo: o adesivo do proximo dado age duas vezes ---------------
        {
            jogador_t g0 = J[0], g1 = J[1];
            J[0].n_col = 6;
            for (int i = 0; i < 6; i++) { J[0].col[i] = (peca_t){ .tipo = D_D6 }; J[0].onde[i] = NA_BOLSA; }
            J[1].n_col = 2;
            for (int i = 0; i < 2; i++) J[1].col[i] = (peca_t){ .tipo = D_D6 };
            ad_cola(&J[0].col[0], 2, AD_CARIMBO);
            ad_cola(&J[0].col[1], 3, AD_CONFETE);
            limpa();
            joga_ad(0, 0, 2); joga_ad(0, 1, 3);
            d = fim();
            int base = 2 + 3, carimbos = 0;
            for (int i = 0; i < n_ev; i++) carimbos += ev_tipo_ad(i, AD_CONFETE) && ev[i].modo == EVM_CARIMBO;
            CONFERE(d.total[0] == base + 8 && carimbos == 1, "Carimbo: o Confete de depois age duas vezes, +8 (%d)", d.total[0]);
            limpa();
            joga_ad(0, 1, 3); joga_ad(0, 0, 4);          // o Carimbo por ultimo (e no lado 4: nada) - e antes nao carimba
            d = fim();
            CONFERE(d.total[0] == 3 + 4 + 4, "Carimbo: so carimba o seguinte (%d)", d.total[0]);
            ad_cola(&J[0].col[2], 5, AD_ELETRONICO);
            limpa();
            joga_ad(0, 0, 2); joga_ad(0, 2, 5);
            d = fim();
            CONFERE(d.mult[0][1] == 3 && d.total[0] == 2 + 15, "Carimbo: o Eletronico sobe so um degrau, x3 (%d, x%d)", d.total[0], d.mult[0][1]);
            ad_cola(&J[0].col[3], 4, AD_BIS);
            limpa();
            joga_ad(0, 0, 2); joga_ad(0, 3, 4);
            d = fim();
            int bis = 0;
            for (int i = 0; i < n_ev; i++) bis += ev_tipo_ad(i, AD_BIS);
            CONFERE(d.bis[0] == 1 && bis == 1, "Carimbo: o Bis nao repete (%d eventos)", bis);
            ad_cola(&J[0].col[4], 5, AD_LOBO);
            limpa();
            joga_ad(0, 0, 2); joga_ad(0, 4, 5); joga(1, D_D6, 6);
            d = fim();
            CONFERE(d.total[1] == 6 - 4, "Carimbo: o Lobo tira 4 (%d)", d.total[1]);
            limpa();
            joga_ad(0, 0, 2); joga(0, D_D6, 6); joga_ad(0, 1, 3);   // o Confete anulado (3 depois do 6): nem uma vez
            d = fim();
            CONFERE(d.est[0][2] == V_ANULADO && d.semente[0] == 0, "Carimbo: o carimbado segue a regra dele (%d)", d.semente[0]);
            ad_cola(&J[0].col[5], 2, AD_CARIMBO);         // dois Carimbos seguidos: o Confete, duas vezes - nao quatro
            limpa();
            joga_ad(0, 0, 2); joga_ad(0, 5, 2); joga_ad(0, 1, 3);
            d = fim();
            CONFERE(d.semente[0] == 8, "Carimbo: carimbado, o Carimbo nao fica mais forte (%d)", d.semente[0]);
            // O Fermento carimbado paga o degrau seguinte e cresce duas vezes.
            J[0].col[1] = (peca_t){ .tipo = D_D6 };
            ad_cola(&J[0].col[1], 3, AD_FERMENTO);
            J[0].col[1].fermento = 1;
            limpa();
            joga_ad(0, 0, 2); joga_ad(0, 1, 3);
            d = fim();
            adesivos_ficam(0, &d);
            CONFERE(d.semente[0] == 2 + 3 && J[0].col[1].fermento == 3, "Carimbo: o Fermento paga +2 e +3 e cresce duas vezes (%d, %d)",
                    d.semente[0], J[0].col[1].fermento);
            // A Massinha carimbada: dois Remendos.
            J[0].col[1] = (peca_t){ .tipo = D_D6 };
            ad_cola(&J[0].col[1], 3, AD_MASSINHA);
            limpa();
            joga_ad(0, 0, 2); joga_ad(0, 1, 3);
            {
                pouso_ad_t o[2];
                int n = adesivos_no_pouso(0, 1, o, 2);
                CONFERE(n == 2 && o[0].lados == 1u << 1 && o[1].lados == 1u << 2 && ad_no_lado(&J[0].col[1], 1) == AD_REMENDO
                        && ad_no_lado(&J[0].col[1], 2) == AD_REMENDO, "Carimbo: a Massinha molda dois lados (%d)", n);
            }
            // A Purpurina conta a Massinha (que agiu no pouso) e o Carimbo que a fez agir duas vezes.
            ad_cola(&J[0].col[2], 5, AD_PURPURINA);
            limpa();
            joga_ad(0, 0, 2); joga_ad(0, 1, 3); joga_ad(0, 2, 5);
            d = fim();
            CONFERE(d.semente[0] == PURPURINA_CADA * 3, "Carimbo: Purpurina conta a Massinha, o Carimbo e ela (%d)", d.semente[0]);
            // A Purpurina conta o Carimbo que fez agir (uma vez), e o carimbado.
            J[0].col[1] = (peca_t){ .tipo = D_D6 };
            ad_cola(&J[0].col[1], 3, AD_CONFETE);
            ad_cola(&J[0].col[2], 5, AD_PURPURINA);
            limpa();
            joga_ad(0, 0, 2); joga_ad(0, 1, 3); joga_ad(0, 2, 5);
            d = fim();
            CONFERE(d.semente[0] == 8 + PURPURINA_CADA * 3, "Carimbo: Purpurina conta o Confete, o Carimbo e ela (%d)", d.semente[0]);
            J[0] = g0; J[1] = g1;
            limpa();
        }

        // ---- A Dupla Face: o adesivo do lado oposto tambem age -------------------
        {
            jogador_t g0 = J[0], g1 = J[1];
            J[0].n_col = 4;
            for (int i = 0; i < 4; i++) { J[0].col[i] = (peca_t){ .tipo = D_D6 }; J[0].onde[i] = NA_BOLSA; }
            ad_cola(&J[0].col[0], 1, AD_DUPLA);
            ad_cola(&J[0].col[0], 6, AD_CONFETE);
            limpa();
            joga_ad(0, 0, 1);
            d = fim();
            bool dupla = false;
            for (int i = 0; i < n_ev; i++) dupla |= ev_tipo_ad(i, AD_CONFETE) && ev[i].modo == EVM_DUPLA;
            CONFERE(d.total[0] == 1 + 4 && dupla, "Dupla Face: tirando 1, o Confete do 6 age (%d)", d.total[0]);
            limpa();
            joga_ad(0, 0, 6);                            // tirando o 6: so o Confete, uma vez
            d = fim();
            CONFERE(d.total[0] == 6 + 4, "Dupla Face: de baixo, nao age (%d)", d.total[0]);
            J[0].col[0].ad[5] = AD_CHUMBO;               // o do pouso, nao
            limpa();
            joga_ad(0, 0, 1);
            d = fim();
            CONFERE(d.total[0] == 1 && ad_oposto_fila(0, 0) == AD_NADA, "Dupla Face: os do pouso nao agem (%d)", d.total[0]);
            J[0].col[0].ad[5] = AD_PATINHO;              // o Patinho ja age dos outros lados: +2, nao -2
            limpa();
            joga_ad(0, 0, 1);
            d = fim();
            CONFERE(d.total[0] == 1 + PATINHO_PONTOS, "Dupla Face: o Patinho do outro lado da so +2 (%d)", d.total[0]);
            // A Ratoeira de baixo: anulado pela sequencia, o queijo fica.
            ad_cola(&J[0].col[1], 2, AD_DUPLA); ad_cola(&J[0].col[1], 5, AD_RATOEIRA);
            limpa();
            joga(0, D_D6, 6); joga_ad(0, 1, 2);
            d = fim();
            CONFERE(d.est[0][1] == V_ANULADO && d.semente[0] == RATOEIRA_PONTOS, "Dupla Face: a Ratoeira de baixo paga o queijo (%d)", d.semente[0]);
            // O Carimbo do outro lado carimba o dado seguinte; e o carimbado com a
            // Dupla Face faz o de baixo agir duas vezes.
            ad_cola(&J[0].col[2], 3, AD_DUPLA); ad_cola(&J[0].col[2], 4, AD_CARIMBO);
            ad_cola(&J[0].col[3], 5, AD_CONFETE);
            limpa();
            joga_ad(0, 2, 3); joga_ad(0, 3, 5);
            d = fim();
            CONFERE(d.semente[0] == 8, "Dupla Face: o Carimbo de baixo carimba o seguinte (%d)", d.semente[0]);
            J[0].col[2] = (peca_t){ .tipo = D_D6 };
            ad_cola(&J[0].col[2], 2, AD_CARIMBO);
            J[0].col[3] = (peca_t){ .tipo = D_D6 };
            ad_cola(&J[0].col[3], 2, AD_DUPLA); ad_cola(&J[0].col[3], 5, AD_CONFETE);
            limpa();
            joga_ad(0, 2, 2); joga_ad(0, 3, 2);
            d = fim();
            CONFERE(d.semente[0] == 8, "Dupla Face carimbada: o de baixo age duas vezes (%d)", d.semente[0]);
            J[0] = g0; J[1] = g1;
            limpa();
        }

        // ---- A Casca de Banana: o 4o dado do oponente escorrega -------------------
        {
            jogador_t g0 = J[0], g1 = J[1];
            J[0].n_col = J[1].n_col = 8;
            for (int i = 0; i < 8; i++) {
                J[0].col[i] = J[1].col[i] = (peca_t){ .tipo = D_D6 };
                J[0].onde[i] = J[1].onde[i] = NA_BOLSA;
            }
            for (int i = 0; i < 5; i++) ad_cola(&J[1].col[i], 4, AD_CASCA);
            // J1 abre com c cascas na mesa; J0 lanca quatro dados (cinco com o
            // Bis): com uma, so o 4o escorrega (o menor de dois: media 2,53); com
            // duas, o 3o tambem; com quatro, todos; a quinta nao faz nada.
            for (int c = 0; c <= 5; c++) {
                int soma[5] = { 0 }, N2 = 3000;
                for (int i = 0; i < N2; i++) {
                    limpa(); primeiro = 1;
                    for (int q = 0; q < c; q++) joga_ad(1, q, 4);
                    for (int k = 0; k < 5; k++) { F[0].idx[k] = (int8_t)k; F[0].tipo[k] = D_D6; }
                    F[0].n = 5;
                    for (int k = 0; k < 5; k++) { sim_lanca(0); soma[k] += F[0].valor[k]; }
                }
                int ruins = 0;
                for (int k = 0; k < 5; k++) {
                    float m = (float)soma[k] / N2;
                    bool escorrega = k <= CASCA_DADO && k >= CASCA_DADO + 1 - (c > 4 ? 4 : c);
                    ruins += escorrega ? !(m > 2.4f && m < 2.67f) : !(m > 3.35f && m < 3.65f);
                }
                CONFERE(ruins == 0, "Casca: com %d, escorregam os certos (%d errados)", c, ruins);
            }
            // Com a bolha do Impermeavel no 4o, ou o Post-it no 3o, nada.
            for (int caso = 0; caso < 2; caso++) {
                J[0].col[2] = J[0].col[3] = (peca_t){ .tipo = D_D6 };
                if (caso == 0) J[0].col[3].capa = 1;
                else for (int l = 1; l <= 6; l++) ad_cola(&J[0].col[2], l, AD_POSTIT);
                int soma = 0, N2 = 3000;
                for (int i = 0; i < N2; i++) {
                    limpa(); primeiro = 1;
                    joga_ad(1, 0, 4);
                    for (int k = 0; k < 4; k++) { F[0].idx[k] = (int8_t)k; F[0].tipo[k] = D_D6; }
                    F[0].n = 4;
                    for (int k = 0; k < 4; k++) sim_lanca(0);
                    soma += F[0].valor[3];
                }
                float m = (float)soma / N2;
                CONFERE(m > 3.35f && m < 3.65f, "Casca %s: o 4o rola normal (%.2f)", caso ? "e o Post-it se anulam" : "na bolha", m);
            }
            J[0].col[2] = J[0].col[3] = (peca_t){ .tipo = D_D6 };
            // O lance de verdade: o 4o escorrega, o descartado (o maior) fica de
            // fantasma; o 2o e o 3o nao. Sem casca na mesa, nada.
            int fant = 0, normal = 0;
            for (int i = 0; i < 200; i++) {
                limpa(); primeiro = 1; vez = 0;
                joga_ad(1, 0, 4);
                joga_ad(0, 4, 1); joga_ad(0, 5, 1); joga_ad(0, 6, 1);
                F[0].idx[3] = 3; F[0].tipo[3] = D_D6; F[0].n = 4;
                lanca_proximo();
                fant += voo[0].casca == 1 && n_voo == 2 && voo[1].fantasma && voo[1].valor >= F[0].valor[3];
                limpa(); primeiro = 1; vez = 0;
                joga_ad(1, 0, 4);
                joga_ad(0, 4, 1);
                F[0].idx[1] = 1; F[0].tipo[1] = D_D6; F[0].n = 4;
                lanca_proximo();
                normal += voo[0].casca == 0 && n_voo == 1;
            }
            CONFERE(fant == 200 && normal == 200, "Casca no lance: so o 4o, e o maior fica de fantasma (%d, %d de 200)", fant, normal);
            limpa(); primeiro = 1; vez = 0;
            joga_ad(1, 7, 4);
            joga_ad(0, 4, 1); joga_ad(0, 5, 1); joga_ad(0, 6, 1);
            F[0].idx[3] = 3; F[0].tipo[3] = D_D6; F[0].n = 4;
            lanca_proximo();
            CONFERE(voo[0].casca == 0 && n_voo == 1, "Casca: sem ela na mesa, o lance e normal");
            n_voo = 0;
            // Carimbada, sao duas; a de baixo da Dupla Face tambem conta.
            ad_cola(&J[1].col[6], 2, AD_CARIMBO);
            limpa(); primeiro = 1;
            joga_ad(1, 6, 2); joga_ad(1, 0, 4);
            CONFERE(cascas_de(1) == 2 && casca_dado(1, 0) == 1 && casca_dado(1, 1) == 1 && casca_dado(1, 2) == -1
                    && casca_pega(0, 2) && casca_pega(0, 3) && !casca_pega(0, 1) && casca_no_dado(0, 2) == 0 && casca_no_dado(0, 3) == 1,
                    "Casca carimbada: duas, no 3o e no 4o (%d)", cascas_de(1));
            ad_cola(&J[1].col[7], 3, AD_DUPLA); ad_cola(&J[1].col[7], 4, AD_CASCA);
            limpa(); primeiro = 1;
            joga_ad(1, 7, 3);
            CONFERE(cascas_de(1) == 1 && casca_pega(0, 3) && !casca_pega(0, 2) && !casca_pega(0, 4),
                    "Casca de baixo da Dupla Face conta, no 4o (%d)", cascas_de(1));
            // Quem abre com a casca nao muda o fim: o 4o de quem joga depois ja
            // escorregou no lance - ou ele nao jogou o 4o, e nada.
            limpa(); primeiro = 1;
            joga_ad(1, 0, 4);
            joga(0, D_D6, 2); joga(0, D_D6, 3); joga(0, D_D6, 5);
            CONFERE(!casca_no_fim(), "Casca de quem abriu: o fim nao muda");
            d = fim();
            int sobra = 0;
            for (int i = 0; i < n_ev; i++) sobra += ev[i].tipo == EV_TREMOR && ev[i].ad == AD_CASCA;
            CONFERE(sobra == 0, "Casca de quem abriu, sem o 4o: nada no fim (%d)", sobra);
            // A de quem joga depois: no fim, o 4o de quem abriu rola de novo e
            // fica o menor; menor que o de antes, a sequencia derruba os dois.
            int baixou = 0, derrubou = 0, viu = 0, ruins = 0, rodada0 = rodada;
            for (rodada = 1; rodada <= 12; rodada++)         // o sorteio do fim vem da mesa e da rodada
            for (int v2 = 1; v2 <= 6; v2++)
                for (int v3 = v2; v3 <= 6; v3++) {
                    limpa(); primeiro = 0;
                    joga(0, D_D6, 1); joga(0, D_D6, 1); joga(0, D_D6, v2); joga(0, D_D6, v3);
                    joga_ad(1, 0, 4);
                    CONFERE(fim_incerto(), "Casca de quem joga depois: o fim ainda muda");
                    d = fim();
                    int e = -1;
                    for (int i = 0; i < n_ev; i++) if (ev[i].tipo == EV_TREMOR && ev[i].ad == AD_CASCA) e = i;
                    if (e < 0 || ev[e].alvo_j != 0 || ev[e].alvo_k != 3 || ev[e].de_j != 1 || ev[e].de_k != 0) { ruins++; continue; }
                    viu++;
                    int depois = F[0].valor[3];
                    if (depois > v3) ruins++;
                    if (depois < v3) baixou++;
                    if (depois < v2) derrubou += d.est[0][2] == V_ANULADO && d.est[0][3] == V_ANULADO;
                    else if (d.est[0][2] != V_VALIDO || d.est[0][3] != V_VALIDO) ruins++;
                }
            rodada = rodada0;
            CONFERE(viu == 21 * 12 && ruins == 0 && baixou > 21 && derrubou > 0,
                    "Casca no fim: o 4o escorrega (%d vistos, %d baixaram, %d derrubados, %d errados)", viu, baixou, derrubou, ruins);
            // Quem abriu com tres dados: sem o 4o, nada.
            limpa(); primeiro = 0;
            joga(0, D_D6, 2); joga(0, D_D6, 3); joga(0, D_D6, 5);
            joga_ad(1, 0, 4);
            CONFERE(!casca_no_fim(), "Casca sem o 4o: o fim nao muda");
            d = fim();
            sobra = 0;
            for (int i = 0; i < n_ev; i++) sobra += ev[i].tipo == EV_TREMOR && ev[i].ad == AD_CASCA;
            CONFERE(sobra == 0 && F[0].valor[2] == 5, "Casca sem o 4o: nada no fim (%d)", sobra);
            // Duas cascas no fim: o 3o e o 4o. A bolha segura o dela.
            limpa(); primeiro = 0;
            J[0].col[3].capa = 1;
            joga(0, D_D6, 1); joga(0, D_D6, 2); joga(0, D_D6, 4); joga_ad(0, 3, 6);
            joga_ad(1, 6, 2); joga_ad(1, 0, 4);
            d = fim();
            int alvos = 0, prot = 0;
            for (int i = 0; i < n_ev; i++)
                if (ev[i].tipo == EV_TREMOR && ev[i].ad == AD_CASCA) {
                    alvos |= 1 << ev[i].alvo_k;
                    prot += ev[i].bloqueado == (1 << 3);
                }
            CONFERE(alvos == ((1 << 2) | (1 << 3)) && prot == 1 && F[0].valor[3] == 6,
                    "Casca no fim: duas, no 3o e no 4o; a bolha segura (alvos %x, %d)", alvos, prot);
            J[0] = g0; J[1] = g1;
            limpa();
        }

        // Os textos cabem: o curto em DICA_AD_TXT linhas na dica do mouse (e em
        // 4 na colecao, abaixo da etiqueta de quando ele age), e os detalhes
        // inteiros embaixo dele, nos dois tamanhos de letra.
        for (int lm = 0; lm < 2; lm++) {
            gfx_letra_maior(lm);
            for (int a = 1; a < AD_N; a++) {
                if (ad_aposentado(a)) continue;
                quebra_so_conta = true;
                int nd = quebra_linhas(0, 0, DICA_AD_W, 99, AD_TEXTO[a], 0), nt = quebra_linhas(0, 0, 320, 99, AD_TEXTO[a], 0);
                int ndet = AD_DETALHE[a] ? quebra_linhas_em(0, 0, 320, 99, AD_DETALHE[a], 0, GFX_MIUDO, LINHA_MIUDA) : 0;
                int nfix = AD_DETALHE[a] ? quebra_linhas_em(0, 0, 320, 99, AD_DETALHE[a], 0, GFX_MIUDO_FIXO, 10) : 0;
                quebra_so_conta = false;
                int y = 152 + ad_quando_h(a) + nt * LINHA_FINA + 5;   // o detalhe que nao cabe vai para a miuda fixa (colecao.inc)
                CONFERE(nd <= DICA_AD_TXT && nt <= 4 && (y + ndet * LINHA_MIUDA <= 268 || y + nfix * 10 <= 268),
                        "o texto do adesivo %s cabe (letra %s: %d, %d, %d)",
                        ADESIVO[a].nome, lm ? "maior" : "normal", nd, nt, ndet);
            }
        }
        gfx_letra_maior(false);
        // A dica do dado com os adesivos de regra mais longa (dois deles, ou
        // um), em todo dado, na mao com o "Poder desativado" (Riqueza,
        // Pobreza, Azarao) e fora dela, nas duas letras: cabe na tela.
        {
            int mx0 = mouse_x, my0 = mouse_y, nd0 = n_dicas, det0 = detalhe, ri0 = rodada;
            int fi0 = fichas_ini[0], fi1 = fichas_ini[1];
            bool pu0 = J[0].perdeu_ultima; dica_t dc0 = dicas[0];
            int longo[6] = { 0 }, nl[6] = { 0 };            // os 6 adesivos de regra mais longa na dica
            for (int a2 = 1; a2 < AD_N; a2++) {
                if (ad_aposentado(a2)) continue;
                quebra_so_conta = true;
                int l = quebra_linhas(0, 0, DICA_AD_W, 99, AD_TEXTO[a2], 0);
                quebra_so_conta = false;
                for (int i = 0; i < 6; i++) if (l > nl[i]) { for (int k = 5; k > i; k--) { nl[k] = nl[k - 1]; longo[k] = longo[k - 1]; } nl[i] = l; longo[i] = a2; break; }
            }
            fichas_ini[0] = fichas_ini[1] = 50; rodada = 1;  // Riqueza e Pobreza empatadas, o Azarao na 1a rodada: desligados
            J[0].perdeu_ultima = false;
            int ruins = 0, pior = 0, sem_regra = 0;
            for (int lm = 0; lm < 2; lm++) {
                gfx_letra_maior(lm);
                for (int t = 1; t < D_N; t++) for (int ia = 0; ia < 6; ia++) for (int ib = -1; ib < 6; ib++) for (int mao = 0; mao < 2; mao++) {
                    if (!TEXTO_MEDIO[t]) continue;   // os aposentados: sem dica
                    dica_t dd = { .x = 300, .y = 100, .w = 20, .h = 20, .tipo = DICA_DADO, .id = (uint8_t)t, .com_peca = 1, .dono = -1, .mao = (int8_t)mao };
                    dd.pc = (peca_t){ .tipo = (uint8_t)t };
                    ad_cola(&dd.pc, 1, longo[ia]);
                    if (ib >= 0) ad_cola(&dd.pc, 2, longo[ib]);
                    dicas[0] = dd; n_dicas = 1; mouse_x = 305; mouse_y = 105; detalhe = -1;
                    int r[4]; const dica_t *q;
                    if (!dica_rect(r, &q)) continue;
                    if (r[1] < 0 || r[1] + r[3] > GFX_H - 4) { if (!ruins++) pior = t; }
                    if (dica_regra == DR_SEM) sem_regra++;   // a regra do adesivo sumiu da dica
                }
            }
            CONFERE(!ruins, "a dica do dado com os adesivos de regra longa passa da tela (%d casos; o 1o num %s)", ruins, TIPO[pior].nome);
            CONFERE(!sem_regra, "a dica do dado ficou sem a regra do adesivo em %d casos", sem_regra);
            gfx_letra_maior(false);
            mouse_x = mx0; mouse_y = my0; n_dicas = nd0; detalhe = det0; rodada = ri0; fichas_ini[0] = fi0; fichas_ini[1] = fi1;
            J[0].perdeu_ultima = pu0; dicas[0] = dc0;
        }
        // Todos abrem e tem desenho, som, texto e raridade.
        for (int a = AD_NOTA_DEZ; a < AD_N; a++)
            if (ad_a_venda(a))
                CONFERE(ADESIVO[a].nome && AD_TEXTO[a] && ADESIVO[a].ic[0] && ADESIVO[a].nivel >= 1 && ADESIVO[a].nivel <= N_NIVEIS
                        && som_adesivo(a) != SOM_EFEITO && ADESIVO[a].preco > 0, "o adesivo %d completo", a);
        modo = modo_antes;
        memset(J, 0, sizeof J);
        limpa();
    }

    // ---- Trunfos proprios dos oponentes do Desafiante ----------------------
    {
        int modo_antes = modo;
        modo = M_DESAFIO;
        for (int j = 0; j < 2; j++) colecao_inicial(&J[j]);
        // O Crupie leva o empate.
        limpa(); reg_op = REG_CASA;
        memset(&resolvido, 0, sizeof resolvido);
        resolvido.total[0] = resolvido.total[1] = 7;
        J[0].fichas = J[1].fichas = 40; pote = 10;
        conclui_rodada();
        CONFERE(venc_mao == 1 && J[1].fichas == 50 && pote == 0, "Crupie: empate devia ser dele (%d, %d)", venc_mao, J[1].fichas);
        // O Ladrao, vencendo, leva mais 2 fichas suas.
        limpa(); reg_op = REG_BATEDOR;
        memset(&resolvido, 0, sizeof resolvido);
        resolvido.total[0] = 3; resolvido.total[1] = 9;
        J[0].fichas = J[1].fichas = 40; pote = 10;
        conclui_rodada();
        CONFERE(J[0].fichas == 38 && J[1].fichas == 52, "Ladrao: fichas %d x %d", J[0].fichas, J[1].fichas);
        // O Novato, depois de perder uma rodada, compra 6.
        limpa(); reg_op = REG_NERVOSO;
        memset(&resolvido, 0, sizeof resolvido);
        resolvido.total[0] = 9; resolvido.total[1] = 3;
        J[0].fichas = J[1].fichas = 40; pote = 10;
        conclui_rodada();
        CONFERE(op_nervoso && tam_mao(1) == 6 && tam_mao(0) == 7, "Novato: maos %d e %d", tam_mao(0), tam_mao(1));
        // A Detetive joga sempre por ultimo (o Relogio de Bolso do jogador vale mais).
        limpa(); reg_op = REG_ULTIMA; amul[0] = 0;
        for (int i = 0; i < 4; i++) { primeiro = 1; entrada(40, 30, 0); CONFERE(primeiro == 0, "Detetive atras: quem abre e %d", primeiro); }
        primeiro = 1; entrada(30, 40, 0);
        CONFERE(primeiro == 1, "Detetive na frente nao muda quem abre: %d", primeiro);
        amul[0] = 1u << A_RELOGIO;
        entrada(30, 40, 0);
        CONFERE(primeiro == 1, "Detetive com Relogio: quem abre e %d", primeiro);
        amul[0] = 0;
        // As viradas dos chefes, da 5a rodada em diante, pela dificuldade.
        {
            desfecho_t d;
            int modo_v = modo, perso_v = fala_perso;
            modo = M_DESAFIO; reg_op = REG_NADA;
            // Crupie no 3o andar: +1 em cada dado dele (antes da 5a, nada); no 2o ainda nao vira.
            fala_perso = PERSO_CHEFE0; run.dificuldade = 2;
            limpa(); rodada = 5; joga(1, D_D6, 3); d = fim();
            CONFERE(d.total[1] == 3, "Crupie no 2o andar nao vira: %d", d.total[1]);
            run.dificuldade = 3;
            limpa(); rodada = 4; joga(1, D_D6, 3); d = fim();
            CONFERE(d.total[1] == 3, "Crupie antes da virada: %d", d.total[1]);
            limpa(); rodada = 5; joga(1, D_D6, 3); joga(1, D_D6, 4); d = fim();
            CONFERE(d.total[1] == 4 + 5, "Crupie virado: esperava 9, deu %d", d.total[1]);
            CONFERE(tam_mao(0) == 7, "Crupie no 3o andar nao tira dado seu: %d", tam_mao(0));
            run.dificuldade = 7;
            CONFERE(tam_mao(0) == 7, "Crupie no 7o andar ainda nao tira dado seu: %d", tam_mao(0));
            run.dificuldade = 8;
            CONFERE(tam_mao(0) == 6, "Crupie no 8o andar: voce compra 6, comprou %d", tam_mao(0));
            // Barao no 4o andar: +3 por dado seu anulado e x2 no primeiro dele.
            fala_perso = PERSO_CHEFE0 + 2; run.dificuldade = 4;
            limpa(); rodada = 5;
            joga(1, D_D6, 2); joga(1, D_D6, 5);
            joga(0, D_D6, 5); joga(0, D_D6, 2);          // cai: os dois anulados
            d = fim();
            CONFERE(d.total[1] == 4 + 5 + 6, "Barao virado: esperava 15, deu %d", d.total[1]);
            // Na Cobertura, x2 tambem no segundo (o terceiro fica como saiu); no 9o ainda nao.
            run.dificuldade = 9;
            limpa(); rodada = 5;
            joga(1, D_D6, 2); joga(1, D_D6, 5); joga(1, D_D6, 6);
            d = fim();
            CONFERE(d.total[1] == 4 + 5 + 6, "Barao no 9o andar: esperava 15, deu %d", d.total[1]);
            run.dificuldade = 10;
            limpa(); rodada = 5;
            joga(1, D_D6, 2); joga(1, D_D6, 5); joga(1, D_D6, 6);
            d = fim();
            CONFERE(d.total[1] == 4 + 10 + 6, "Barao na Cobertura: esperava 20, deu %d", d.total[1]);
            // No 3o andar o Barao ainda nao vira.
            run.dificuldade = 3;
            limpa(); rodada = 5; joga(1, D_D6, 2); d = fim();
            CONFERE(d.total[1] == 2, "Barao sem virada no 3o andar: %d", d.total[1]);
            run.dificuldade = 0; fala_perso = perso_v; modo = modo_v; rodada = 1;
        }
        // A Maratonista: +1 nos dados dela da 6a rodada em diante.
        {
            desfecho_t d;
            reg_op = REG_FOLEGO;
            limpa(); rodada = 5;
            joga(1, D_D6, 3);
            d = fim();
            CONFERE(d.total[1] == 3, "Maratonista na 5a rodada: %d", d.total[1]);
            limpa(); rodada = 6;
            joga(1, D_D6, 3); joga(0, D_D6, 3);
            d = fim();
            CONFERE(d.total[1] == 4 && d.total[0] == 3, "Maratonista na 6a rodada: %d x %d", d.total[1], d.total[0]);
            // O Caubói: +1 no primeiro da sequência dele.
            reg_op = REG_SAQUE; rodada = 1;
            limpa();
            joga(1, D_D6, 4); joga(1, D_D8, 5);
            d = fim();
            CONFERE(d.total[1] == 4 + 1 + 5, "Caubói: esperava 10, deu %d", d.total[1]);
            // O Ilusionista (Dupla) vale para o oponente.
            reg_op = REG_NADA; amul[1] = 1u << A_DUPLA;
            limpa();
            joga(1, D_D6, 3); joga(1, D_D8, 3);
            d = fim();
            CONFERE(d.total[1] == 3 + 3 + 4, "Ilusionista: esperava 10, deu %d", d.total[1]);
            amul[1] = 0;
        }
        // Os trunfos novos: Revanche, Cara ou coroa, Velorio, Juros, Bruxaria e o Coringa.
        {
            desfecho_t d;
            // A Revanche do Rival e o amuleto Desforra: a mesma regra.
            reg_op = REG_NADA; rodada = 2;
            amul[1] = 1u << A_DESFORRA;
            J[1].perdeu_ultima = true;
            limpa(); joga(1, D_D6, 3); joga(1, D_D8, 5); d = fim();
            CONFERE(d.total[1] == 3 + 5 + 2, "Revanche depois de perder: esperava 10, deu %d", d.total[1]);
            J[1].perdeu_ultima = false;
            limpa(); joga(1, D_D6, 3); d = fim();
            CONFERE(d.total[1] == 3, "Revanche depois de vencer: esperava 3, deu %d", d.total[1]);
            amul[1] = 0; amul[0] = 1u << A_DESFORRA;
            J[0].perdeu_ultima = true;
            limpa(); joga(0, D_D6, 3); joga(0, D_D8, 5); d = fim();
            CONFERE(d.total[0] == 3 + 5 + 2, "Desforra depois de perder: esperava 10, deu %d", d.total[0]);
            J[0].perdeu_ultima = false; amul[0] = 0;
            reg_op = REG_MALUCO;
            maluco_lado = 2; limpa(); joga(1, D_D6, 3); joga(1, D_D8, 5); d = fim();
            CONFERE(d.total[1] == 3 + 5 + 4, "Maluco com cara: esperava 12, deu %d", d.total[1]);
            maluco_lado = -1; limpa(); joga(1, D_D6, 3); d = fim();
            CONFERE(d.total[1] == 2, "Maluco com coroa: esperava 2, deu %d", d.total[1]);
            reg_op = REG_NADA; amul[1] = 1u << A_CRISANTEMO;   // o Velorio do Coveiro
            limpa(); joga(1, D_D8, 6); joga(1, D_D4, 2); joga(1, D_D6, 5); d = fim();
            CONFERE(d.total[1] == 5 + 2, "Velorio: 2 caidos, esperava 7, deu %d", d.total[1]);
            amul[1] = 0; amul[0] = 1u << A_CRISANTEMO;         // e o seu Crisantemo
            limpa(); joga(0, D_D8, 6); joga(0, D_D4, 2); joga(0, D_D6, 5); d = fim();
            CONFERE(d.total[0] == 5 + 2, "Crisantemo: 2 caidos, esperava 7, deu %d", d.total[0]);
            amul[0] = 0;
            reg_op = REG_JUROS;
            entrada(30, 40, 0);
            CONFERE(J[0].fichas == 30 - 5 - 2 && pote == 12 && juros_rodada == 2, "Juros atras: %d fichas, pote %d", J[0].fichas, pote);
            entrada(40, 30, 0);
            CONFERE(J[0].fichas == 35 && pote == 10 && juros_rodada == 0, "Juros na frente: %d fichas", J[0].fichas);
            // Bruxaria: rodada vencida por ela, um Fantasma na sua bolsa.
            reg_op = REG_NADA; amul[1] = 1u << A_MAU_OLHADO;
            for (int j = 0; j < 2; j++) colecao_inicial(&J[j]);
            int antes = J[0].n_col;
            limpa();
            memset(&resolvido, 0, sizeof resolvido);
            resolvido.total[0] = 3; resolvido.total[1] = 9;
            J[0].fichas = J[1].fichas = 40; pote = 10;
            conclui_rodada();
            CONFERE(J[0].n_col == antes + 1 && J[0].col[antes].tipo == D_FANTASMA && J[0].onde[antes] == NA_BOLSA
                    && J[0].perdidas >= 1 && J[0].perdeu_ultima && fantasma_para == 0,
                    "Bruxaria: devia por um Fantasma na sua bolsa");
            // O seu Mau-Olhado: rodada vencida por voce, dois Fantasmas na bolsa dele.
            amul[1] = 0; amul[0] = 1u << A_MAU_OLHADO;
            int antes1 = J[1].n_col;
            limpa();
            memset(&resolvido, 0, sizeof resolvido);
            resolvido.total[0] = 9; resolvido.total[1] = 3;
            J[0].fichas = J[1].fichas = 40; pote = 10;
            conclui_rodada();
            CONFERE(J[1].n_col == antes1 + 2 && J[1].col[antes1].tipo == D_FANTASMA && J[1].col[antes1 + 1].tipo == D_FANTASMA
                    && fantasma_para == 1 && J[0].n_col == antes + 1, "Mau-Olhado: devia por dois Fantasmas na bolsa dele");
            amul[0] = 0;
            int menor = 0;
            CONFERE(sorteia_valor(D_FANTASMA, 1, sempre_dois, &menor) == 1, "Fantasma vale sempre 1");
            limpa(); joga(0, D_D6, 4); F[0].n = 2; F[0].tipo[1] = D_FANTASMA; F[0].fixo[1] = 1;
            CONFERE(risco(0) == 100, "Fantasma depois de um 4 cai com certeza (%d)", risco(0));
            some_fantasmas();
            CONFERE(J[0].n_col == antes, "fim da partida: o Fantasma some");
            CONFERE(peso_dado(D_FANTASMA, 0) == 0 && !dado_liberado(D_FANTASMA), "Fantasma nao sai em sorteio");
            // O Coringa: monta 3; o quarto e a copia do seu dado que tirou mais
            // no seu turno (empate: o ultimo).
            reg_op = REG_CORINGA;
            CONFERE(max_fila(1) == 3 && max_fila(0) == FILA_NORMAL, "Coringa monta 3");
            peca_t c;
            limpa(); joga(0, D_D8, 6); joga(0, D_D20, 9); joga(0, D_D12, 9);
            CONFERE(melhor_lance(0, &c) && c.tipo == D_D12, "Coringa: empate no 9 devia copiar o ultimo (D12), copiou %d", c.tipo);
            limpa(); joga(0, D_D12, 10); joga(0, D_D4, 3);
            CONFERE(melhor_lance(0, &c) && c.tipo == D_D12, "Coringa: o 10 caiu, mas foi o maior que voce tirou");
            // Voce ja jogou: o quarto e a copia, na hora.
            limpa(); primeiro = 0; joga(0, D_LASTRO, 8); F[0].fixo[0] = 3;
            F[1].n = 3; F[1].tipo[0] = F[1].tipo[1] = F[1].tipo[2] = D_D6;
            coringa_completa(1);
            CONFERE(F[1].n == 4 && !F[1].carta && F[1].tipo[3] == D_LASTRO && F[1].fixo[3] == 3 && F[1].idx[3] == -1,
                    "Coringa: a copia devia ser o quarto");
            // Ele abre: o quarto e a carta, em suspensao. Posta, nao cai.
            limpa(); primeiro = 1;
            F[1].n = 3; F[1].tipo[0] = F[1].tipo[1] = F[1].tipo[2] = D_D6;
            coringa_completa(1);
            CONFERE(F[1].n == 4 && F[1].carta && !carta_posta(1), "Coringa abrindo: o quarto devia ser a carta");
            joga(1, D_D6, 5); joga(1, D_D6, 5); joga(1, D_D6, 6);
            sim_lanca(1);
            CONFERE(carta_posta(1) && F[1].lancados == 4 && F[1].est[3] == V_ESPERA && F[1].est[2] == V_VALIDO
                    && F[1].pontos == 16, "Coringa: a carta posta devia esperar sem cair (est %d, pontos %d)", F[1].est[3], F[1].pontos);
            // Voce joga um 2 e um 9 no D20: a carta vira o D20 e e lancada.
            joga(0, D_D4, 2); joga(0, D_D20, 9);
            CONFERE(vira_carta(1) && !F[1].carta && F[1].tipo[3] == D_D20 && F[1].lancados == 3,
                    "Coringa: a carta devia virar o seu D20");
            joga(1, D_D20, 4);
            CONFERE(F[1].est[3] == V_ANULADO && F[1].est[2] == V_ANULADO, "a copia que tira menos cai, como qualquer dado");
            // Sem nada seu lancado, a carta sai da fila.
            limpa(); F[1].n = 4; F[1].carta = true; F[1].lancados = 4;
            CONFERE(!vira_carta(1) && F[1].n == 3 && !F[1].carta, "Coringa: sem o que copiar, a carta sai");
            // O botao "parar" de quem joga em segundo: com a carta posta, o fim ainda
            // depende dela - e so "parar", sem vence nem perde por tanto (e a vez
            // nao acaba sozinha). O mesmo com um Oculto, um Espelho esperando ou
            // uma Ficha Coringa por virar.
            {
                int vez0 = vez;
                vez = 0;
                char s[40];
                limpa(); primeiro = 1;
                F[1].n = 3; F[1].tipo[0] = F[1].tipo[1] = F[1].tipo[2] = D_D6;
                coringa_completa(1);
                joga(1, D_D6, 2); joga(1, D_D6, 3); joga(1, D_D6, 5); F[1].n = 4;
                sim_lanca(1);
                joga(0, D_D6, 6); joga(0, D_D8, 7);       // 13 x 10, e a carta ainda vira
                rotulo_parar(s, sizeof s);
                CONFERE(!strcmp(s, "parar") && !ja_vence(0), "parar com a carta posta: '%s'", s);
                // Sem a carta, a previa e certa, como sempre.
                limpa(); primeiro = 1;
                joga(1, D_D6, 2); joga(1, D_D6, 3);
                joga(0, D_D6, 4); joga(0, D_D8, 5);
                rotulo_parar(s, sizeof s);
                CONFERE(!strcmp(s, "parar: vence por 4") && ja_vence(0), "parar sem carta, vencendo: '%s'", s);
                limpa(); primeiro = 1;
                joga(1, D_D6, 2); joga(1, D_D6, 3);
                joga(0, D_D4, 1); joga(0, D_D4, 2);
                rotulo_parar(s, sizeof s);
                CONFERE(!strcmp(s, "parar: perde por 2"), "parar sem carta, perdendo: '%s'", s);
                static const char *const QUAL[3] = { "Oculto", "Espelho", "Ficha Coringa" };
                for (int q = 0; q < 3; q++) {             // a mesma mesa, com algo por virar no fim
                    limpa(); primeiro = 1;
                    joga(1, D_D6, 2); joga(1, D_D6, 3);
                    joga(0, D_D4, 1); joga(0, D_D4, 2);
                    if (q == 0) F[1].escondido[0] = true;
                    else if (q == 1) F[1].espera[0] = true;
                    else F[1].curinga[1] = true;
                    rotulo_parar(s, sizeof s);
                    CONFERE(!strcmp(s, "parar"), "parar com %s por virar: '%s'", QUAL[q], s);
                }
                // O risco do "jogar" aparece sempre, em toda dificuldade - menos na
                // vez do computador, que nem tem botao.
                {
                    int modo0 = modo, cpu0 = cpu, dif0 = run.dificuldade;
                    modo = M_DESAFIO; cpu = 2;
                    bool todas = true;
                    for (int dd = 0; dd <= N_NIVEIS; dd++) { run.dificuldade = (uint8_t)dd; vez = 0; todas &= mostra_chance(); }
                    vez = 1;
                    CONFERE(todas && !mostra_chance(), "o risco devia aparecer em toda dificuldade (e nao na vez do computador)");
                    modo = modo0; cpu = cpu0; run.dificuldade = (uint8_t)dif0;
                }
                vez = vez0;
            }
            // Da 5a rodada, dado seu anulado e destruido (antes, nao), do Nivel 7.
            int dif_c = run.dificuldade;
            for (int k = 0; k < 4; k++) {
                int r5 = 4 + (k & 1);
                run.dificuldade = (uint8_t)(k < 2 ? CORINGA_SOME : CORINGA_SOME - 1);
                for (int j = 0; j < 2; j++) colecao_inicial(&J[j]);
                int antes_c = J[0].n_col;
                limpa(); rodada = r5;
                joga(0, D_D6, 5); joga(0, D_D6, 2); joga(0, D_D8, 7);
                F[0].idx[0] = 0; F[0].idx[1] = 1; F[0].idx[2] = 2;
                recolhe_quebrados();
                int esperado = r5 >= VIRADA_RODADA && run.dificuldade >= CORINGA_SOME ? antes_c - 2 : antes_c;
                CONFERE(J[0].n_col == esperado, "Coringa no Nivel %d, rodada %d: bolsa com %d, esperava %d",
                        run.dificuldade, r5, J[0].n_col, esperado);
            }
            run.dificuldade = (uint8_t)dif_c;
            reg_op = REG_NADA; rodada = 1;
            for (int j = 0; j < 2; j++) colecao_inicial(&J[j]);
        }
        // Trunfos aos poucos, por dificuldade: nenhum comum no Normal; todos no 5.
        {
            int andar0 = run.andar, dif0 = run.dificuldade;
            run.dificuldade = 0;
            CONFERE(!trunfo_ativo(2) && !trunfo_ativo(16) && trunfo_ativo(PERSO_CHEFE0), "Normal: so os chefes");
            int antes = 0;
            for (int d = 1; d <= N_NIVEIS; d++) {
                run.dificuldade = (uint8_t)d;
                int com = 0;
                for (int p2 = 0; p2 < N_PERSO; p2++) com += !perso_chefe(p2) && p2 != PERSO_CORINGA && trunfo_ativo(p2);
                CONFERE(com > antes, "nivel %d: mais oponentes com trunfo (%d, antes %d)", d, com, antes);
                antes = com;
            }
            run.dificuldade = 1;
            CONFERE(trunfo_ativo(2) && !trunfo_ativo(16) && !trunfo_ativo(17), "Nivel 1: o Apostador sim, o Rival nao");
            run.dificuldade = N_NIVEIS;
            int todos = 1;
            for (int p2 = 0; p2 < N_PERSO; p2++) todos &= trunfo_ativo(p2);
            CONFERE(todos, "Nivel 5: todos com trunfo");
            run.dificuldade = (uint8_t)dif0;
            // O nucleo: o Rival sempre traz o Eco (e o Gemeo a partir do 2o salao),
            // quando o andar ja chega neles (os dois sao do Nivel 6: do 5o andar).
            int pa0 = perfil_atual;
            bool pl0 = perfis_lidos;
            perfil_t p0 = perfis[0];
            memset(&perfis[0], 0, sizeof perfis[0]);
            snprintf(perfis[0].nome, sizeof perfis[0].nome, "T");
            perfis[0].nivel = N_NIVEIS; perfis[0].conq = ~0ull; perfil_atual = 0; perfis_lidos = true;
            no_t no = { 0 };
            no.tipo = NO_FACIL; no.perso = 16; no.semente = 99;
            run.dificuldade = 5;
            for (int a = 0; a < 3; a++) {
                peca_t col[MAX_COL];
                run.andar = (uint8_t)a;
                int n = monta_oponente(&no, a, col), eco = 0, gemeo = 0;
                for (int i = 0; i < n; i++) { eco += col[i].tipo == D_ECO; gemeo += col[i].tipo == D_GEMEO; }
                CONFERE(eco >= 1 && (a == 0 || gemeo >= 1), "nucleo do Rival no salao %d: eco %d gemeo %d", a, eco, gemeo);
            }
            run.dificuldade = 4;                 // no 4o andar, ainda nao (mesmo com tudo aberto no perfil)
            {
                peca_t col[MAX_COL];
                int n = monta_oponente(&no, 2, col), alto = 0;
                for (int i = 0; i < n; i++) alto += col[i].tipo == D_ECO || col[i].tipo == D_GEMEO;
                CONFERE(!alto, "4o andar: o Rival ainda sem o Eco e o Gemeo (%d)", alto);
            }
            run.dificuldade = (uint8_t)dif0;
            // O Revolver do oponente chega vazio, como o seu: o primeiro tiro
            // so sai no 4o lance dele (nunca na 1a ou 2a rodada).
            {
                int cb = 0, revs = 0, cheios = 0;
                while (cb < N_PERSO - 1 && strcmp(PERSO[cb].nome, "O CAUBÓI")) cb++;
                no_t nc = { 0 };
                nc.perso = (uint8_t)cb;
                for (int sd = 1; sd <= 40; sd++)
                    for (int a = 0; a < 3; a++) {
                        peca_t col[MAX_COL];
                        nc.tipo = (uint8_t)(sd % 3); nc.semente = (uint32_t)(sd * 104729 + a);
                        run.andar = (uint8_t)a;
                        int n = monta_oponente(&nc, a, col);
                        for (int i = 0; i < n; i++)
                            if (col[i].tipo == D_REVOLVER) { revs++; cheios += col[i].fixo != 0; }
                    }
                CONFERE(revs > 0 && !cheios, "o Revolver do Cauboi chega vazio (%d de %d com balas)", cheios, revs);
            }
            // No Normal, a mesa facil do primeiro salao: nada fechado e no maximo
            // dois tipos de dado especial, para qualquer oponente. A excecao: os
            // seis de encontro trazem sempre o dado deles (vencer cada um 3 vezes
            // abre esse dado), mesmo fechado.
            perfis[0].nivel = 0; perfis[0].conq = 0; run.dificuldade = 0; run.andar = 0; run.passo = 3;
            for (int pp = 0; pp < N_PERSO; pp++) {
                if (perso_chefe(pp) || pp == PERSO_CORINGA) continue;
                no.perso = (uint8_t)pp; no.tipo = NO_FACIL;
                for (int sd = 1; sd <= 5; sd++) {
                    peca_t col[MAX_COL];
                    no.semente = (uint32_t)(sd * 7919 + pp);
                    int n = monta_oponente(&no, 0, col), tipos = 0, fechado = -1;
                    bool viu[D_N] = { false };
                    for (int i = 0; i < n; i++) {
                        int t = col[i].tipo;
                        bool assinatura = cq_encontro(pp) >= 0 && t == PERSO[pp].nucleo[0];
                        if (!dado_liberado(t) && !assinatura && fechado < 0) fechado = t;
                        if (!so_numero(t) && !viu[t]) { viu[t] = true; tipos++; }
                    }
                    CONFERE(fechado < 0 && tipos <= 2, "%s no Normal: %d tipos especiais, fechado %d", PERSO[pp].nome, tipos, fechado);
                    if (cq_encontro(pp) >= 0) {
                        bool tem = false;
                        for (int i = 0; i < n; i++) tem |= col[i].tipo == PERSO[pp].nucleo[0];
                        CONFERE(tem, "%s no Normal sem o dado de encontro (%s)", PERSO[pp].nome, TIPO[PERSO[pp].nucleo[0]].nome);
                    }
                }
            }
            // O comeco da run sobe com o nivel, aos poucos: a IA das mesas (0
            // simples, 1 atenta, 2 afiada) e os incomuns de 4 e 6 lados no 1o
            // salao - ate o Nivel 3; dali em diante o 1o salao fica o do Nivel 3
            // (S1_TETO) e a dureza vem dos salaes de cima. No Normal, como sempre foi.
            {
                static const struct { uint8_t nv, andar, tipo, ia, pensa; } IA[] = {
                    { 0, 0, NO_FACIL, 0, 0 }, { 0, 0, NO_DIFICIL, 0, 0 }, { 0, 0, NO_CHEFE, 0, 0 },
                    { 1, 0, NO_CHEFE, 0, 3 }, { 3, 0, NO_CHEFE, 0, 9 }, { 5, 0, NO_CHEFE, 0, 9 }, { 10, 0, NO_CHEFE, 0, 9 },
                    { 1, 0, NO_DIFICIL, 0, 0 }, { 2, 0, NO_DIFICIL, 0, 3 }, { 3, 0, NO_DIFICIL, 0, 6 }, { 10, 0, NO_DIFICIL, 0, 6 },
                    { 3, 0, NO_FACIL, 0, 0 }, { 4, 0, NO_FACIL, 0, 0 }, { 10, 0, NO_FACIL, 0, 0 },
                    { 0, 1, NO_FACIL, 0, 0 }, { 2, 1, NO_FACIL, 0, 0 }, { 3, 1, NO_FACIL, 0, 3 }, { 10, 1, NO_FACIL, 0, 24 },
                    { 1, 1, NO_DIFICIL, 0, 0 }, { 2, 1, NO_DIFICIL, 0, 3 }, { 10, 1, NO_DIFICIL, 0, 27 },
                    { 0, 1, NO_CHEFE, 1, 0 }, { 8, 1, NO_CHEFE, 1, 0 }, { 9, 1, NO_CHEFE, 2, 0 },
                    { 0, 2, NO_FACIL, 1, 0 }, { 10, 2, NO_FACIL, 1, 0 }, { 4, 2, NO_DIFICIL, 1, 0 }, { 5, 2, NO_DIFICIL, 2, 0 },
                    { 0, 2, NO_CHEFE, 2, 0 },
                };
                for (int i = 0; i < (int)(sizeof IA / sizeof IA[0]); i++) {
                    no_t nn = { 0 };
                    nn.tipo = IA[i].tipo;
                    nn.nivel = NIVEL_NO[IA[i].andar][IA[i].tipo];
                    run.dificuldade = IA[i].nv; run.andar = IA[i].andar;
                    CONFERE(nivel_mesa(&nn) == IA[i].ia && pensa_mesa(&nn) == IA[i].pensa,
                            "IA do salao %d mesa %d no nivel %d: %d e %d%% acima, devia %d e %d%%", IA[i].andar + 1, IA[i].tipo,
                            IA[i].nv, nivel_mesa(&nn), pensa_mesa(&nn), IA[i].ia, IA[i].pensa);
                }
                // O Coringa do 5o e do 6o andar (a IA simples) pensa como a atenta em
                // 35% e 70% das decisoes; do 7o em diante, a afiada, e a mestre do 9o.
                for (int nv = CORINGA_DESDE; nv <= CORINGA_SOME; nv++) {
                    no_t nn = { 0 };
                    nn.tipo = NO_CHEFE;
                    nn.nivel = NIVEL_NO[DES_ANDAR_FINAL][3];
                    run.dificuldade = (uint8_t)nv; run.andar = DES_ANDAR_FINAL;
                    int quer = nv == CORINGA_DESDE ? 35 : nv < CORINGA_SOME ? 70 : 0;
                    CONFERE(pensa_mesa(&nn) == quer, "Coringa no nivel %d: pensa %d%%, devia %d%%", nv, pensa_mesa(&nn), quer);
                }
                CONFERE(MESTRE_DESDE[DES_ANDAR_FINAL] == 9 && MESTRE_DESDE[2] == 9 && MESTRE_DESDE[1] == 10,
                        "IA mestre: Coringa e Barao do 9o andar, Dona na Cobertura");
                // A Onda, o Revolver e os Tres Patinhos guardam a carga de uma
                // partida para a outra da run; o Previsivel e a Autofagia recomecam.
                {
                    peca_t cp[5] = { { .tipo = D_ONDA, .fixo = 5 }, { .tipo = D_REVOLVER, .fixo = 2 }, { .tipo = D_PATINHOS, .fixo = 4 },
                                     { .tipo = D_PREVISIVEL, .fixo = 3 }, { .tipo = D_AUTOFAGIA, .fixo = 9 } };
                    zera_acumuladores(cp, 5);
                    CONFERE(cp[0].fixo == 5 && cp[1].fixo == 2 && cp[2].fixo == 4 && cp[3].fixo == 0 && cp[4].fixo == 0,
                            "entre partidas: Onda %d, Revolver %d, Patinhos %d guardam; Previsivel %d, Autofagia %d zeram",
                            cp[0].fixo, cp[1].fixo, cp[2].fixo, cp[3].fixo, cp[4].fixo);
                }
                CONFERE(incomuns_s1(3, 0) == 0 && incomuns_s1(3, 1) == 1 && incomuns_s1(3, 4) == 1 && incomuns_s1(3, 5) == 2
                        && incomuns_s1(3, 10) == 2 && incomuns_s1(2, 1) == 0 && incomuns_s1(2, 2) == 1 && incomuns_s1(2, 6) == 2
                        && incomuns_s1(2, 10) == 2 && incomuns_s1(0, 3) == 0 && incomuns_s1(0, 4) == 1 && incomuns_s1(0, 8) == 2
                        && incomuns_s1(0, 10) == 2, "incomuns do 1o salao por nivel");
                // Na bolsa: o Crupie do Nivel 10 (tudo aberto) com o do Nivel 3, 1 deles; no Normal, nenhum a mais.
                for (int nv = 0; nv <= N_NIVEIS; nv += N_NIVEIS) {
                    perfis[0].nivel = (uint8_t)nv; run.dificuldade = (uint8_t)nv; run.andar = 0;
                    no_t nn = { 0 };
                    nn.tipo = NO_CHEFE; nn.perso = PERSO_CHEFE0; nn.semente = 4242;
                    peca_t col[MAX_COL], col0[MAX_COL];
                    int n = monta_oponente(&nn, 0, col), inc = 0;
                    for (int k = 0; k < n; k++)
                        for (int j = 0; j < (int)sizeof INCOMUM_S1; j++) inc += col[k].tipo == INCOMUM_S1[j];
                    monta_oponente(&nn, 0, col0);
                    CONFERE(!memcmp(col, col0, sizeof(peca_t) * (size_t)n), "a bolsa do oponente sai igual da mesma semente");
                    if (nv) CONFERE(inc >= 1, "o Crupie do Nivel 10 com 1 incomum de 4 e 6 lados (o do Nivel 3: %d)", inc);
                    else CONFERE(inc <= 1, "o Crupie do Normal sem incomuns a mais (%d)", inc);
                }
                perfis[0].nivel = 0; run.dificuldade = 0; run.andar = 0;
            }
            // A tela da dificuldade e um menu: as setas passam o foco pelos
            // tres botoes ("Iniciar a run" embaixo, de comeco; "Desbloqueios" e
            // "Trocar de andar" em cima) sem mexer no andar, e ENTER aperta o
            // que esta em foco.
            {
                int f0 = fase, dc0 = dif_cur, maior = 0;
                perfis[0].nivel = 3; fase = F_RDIFIC; dif_cur = 0; negado_d = -1;
                dif_foco = DIF_INICIAR; dif_foco_cima = DIF_DESBLOQ; dif_escolhe = dif_pop = false;
                t_elev = 0; t_cort = -1;                 // o elevador e a cortina de antes comeriam as primeiras teclas
                manda_tecla(KEY_UP);
                CONFERE(dif_foco == DIF_DESBLOQ && dif_cur == 0, "dificuldade: para cima, do Iniciar vai a Desbloqueios sem trocar o andar (foco %d, andar %d)", dif_foco, dif_cur);
                manda_tecla(KEY_RIGHT);
                CONFERE(dif_foco == DIF_TROCA, "dificuldade: a direita vai a Trocar de andar (foco %d)", dif_foco);
                manda_tecla(KEY_RIGHT); manda_tecla(KEY_UP);
                CONFERE(dif_foco == DIF_TROCA && dif_cur == 0, "dificuldade: na ponta o foco fica (foco %d, andar %d)", dif_foco, dif_cur);
                manda_tecla(KEY_DOWN);
                CONFERE(dif_foco == DIF_INICIAR, "dificuldade: para baixo volta ao Iniciar (foco %d)", dif_foco);
                manda_tecla(KEY_UP);
                CONFERE(dif_foco == DIF_TROCA, "dificuldade: para cima volta ao ultimo de cima (foco %d)", dif_foco);
                // "Trocar de andar": as setas trocam o andar, so ate o ultimo
                // aberto (o de cima nega, com o cadeado); para baixo para no
                // Terreo, sem dar a volta; ENTER confirma e o foco volta ao
                // Iniciar.
                manda_tecla(KEY_ENTER);
                CONFERE(dif_escolhe && fase == F_RDIFIC, "dificuldade: ENTER em Trocar de andar devia acender o predio");
                for (int i = 0; i < 8; i++) { manda_tecla(KEY_UP); if (dif_cur > maior) maior = dif_cur; }
                CONFERE(maior == 3 && dif_cur == 3, "dificuldade: o andar devia ir so ate o aberto (Nivel 3), foi ate %d", maior);
                CONFERE(negado_d == 4, "dificuldade: subir do ultimo aberto nega o de cima (negado %d)", negado_d);
                for (int i = 0; i < 8; i++) manda_tecla(KEY_DOWN);
                CONFERE(dif_cur == 0, "dificuldade: para baixo para no Terreo, sem dar a volta (%d)", dif_cur);
                manda_tecla(KEY_RIGHT);
                CONFERE(dif_cur == 1, "dificuldade: a direita tambem sobe (%d)", dif_cur);
                manda_tecla(KEY_ENTER);
                CONFERE(!dif_escolhe && dif_cur == 1 && dif_foco == DIF_INICIAR && fase == F_RDIFIC,
                        "dificuldade: ENTER confirma o andar e volta ao Iniciar, sem comecar (andar %d, foco %d, fase %d)", dif_cur, dif_foco, fase);
                manda_tecla(KEY_UP);
                CONFERE(dif_foco == DIF_TROCA, "dificuldade: para cima volta ao Trocar de andar, de onde o foco saiu (foco %d)", dif_foco);
                manda_tecla(KEY_DOWN);
                // ESC (e BACKSPACE, o B do controle) desiste: volta ao andar de antes.
                dif_foco = DIF_TROCA; manda_tecla(KEY_ENTER); manda_tecla(KEY_UP); manda_tecla(KEY_ESC);
                CONFERE(!dif_escolhe && dif_cur == 1 && fase == F_RDIFIC, "dificuldade: ESC volta ao andar de antes, sem sair da tela (%d)", dif_cur);
                manda_tecla(KEY_ENTER);
                CONFERE(dif_escolhe, "dificuldade: o foco segue em Trocar de andar depois do ESC");
                manda_tecla(KEY_UP); manda_tecla(KEY_BKSP);
                CONFERE(!dif_escolhe && dif_cur == 1, "dificuldade: BACKSPACE tambem volta ao andar de antes (%d)", dif_cur);
                negado_d = -1;
                manda_tecla(TECLA_TRANCADO + 9);
                CONFERE(dif_cur == 1 && negado_d == 9 && fase == F_RDIFIC, "dificuldade: o clique no 9 trancado so nega");
                // O clique num andar (predio ou botoeira) so vale com "Trocar de
                // andar" aceso, e so escolhe; no trancado nao escolhe. Passar
                // o mouse por cima nao troca o andar.
                manda_tecla(TECLA_ANDAR + 3);
                CONFERE(dif_cur == 1, "dificuldade: sem Trocar de andar, o clique no andar nao vale (%d)", dif_cur);
                dif_foco = DIF_TROCA; manda_tecla(KEY_ENTER); manda_tecla(TECLA_ANDAR + 3);
                CONFERE(dif_cur == 3 && fase == F_RDIFIC && !dif_escolhe && dif_foco == DIF_INICIAR,
                        "dificuldade: o clique no andar 3 so escolhe (andar %d, fase %d, foco %d)", dif_cur, fase, dif_foco);
                dif_foco = DIF_TROCA; manda_tecla(KEY_ENTER); manda_tecla(TECLA_ANDAR + 7);
                CONFERE(dif_cur == 3 && fase == F_RDIFIC, "dificuldade: o andar 7 trancado nao se escolhe pelo clique (%d)", dif_cur);
                dif_escolhe = false;
                dado_desenha();
                dado_mouse(202 + 15, 284, 0);                          // a botoeira (x 202), no botao do Terreo
                dado_desenha();
                CONFERE(dif_cur == 3, "dificuldade: passar o mouse na botoeira nao troca o andar (%d)", dif_cur);
                // Os desbloqueios: ENTER no bau (ou I) abre o pop-up; as setas
                // nao trocam o andar; ENTER, ESC e BACKSPACE so fecham (nao
                // comecam a run nem saem).
                dif_foco = DIF_DESBLOQ; manda_tecla(KEY_ENTER);
                CONFERE(dif_pop, "dificuldade: ENTER em Desbloqueios devia abrir o pop-up");
                manda_tecla(KEY_DOWN); manda_tecla(KEY_UP); manda_tecla(KEY_LEFT);
                CONFERE(dif_pop && dif_cur == 3, "dificuldade: com o pop-up, as setas nao trocam o andar (%d)", dif_cur);
                manda_tecla(KEY_ENTER);
                CONFERE(!dif_pop && fase == F_RDIFIC, "dificuldade: ENTER fecha o pop-up sem comecar a run (fase %d)", fase);
                dif_foco = DIF_INICIAR; manda_tecla('i');
                CONFERE(dif_pop, "dificuldade: I abre os desbloqueios de qualquer foco");
                manda_tecla(KEY_ESC);
                CONFERE(!dif_pop && fase == F_RDIFIC, "dificuldade: ESC fecha o pop-up sem sair da tela (fase %d)", fase);
                manda_tecla('i'); manda_tecla(KEY_BKSP);
                CONFERE(!dif_pop && fase == F_RDIFIC, "dificuldade: BACKSPACE fecha o pop-up sem sair da tela (fase %d)", fase);
                // Fora do pop-up e do "Trocar de andar", o B (BACKSPACE) volta
                // ao menu, como o ESC.
                manda_tecla(KEY_BKSP);
                CONFERE(fase == F_ABERTURA && dif_cur == 3, "dificuldade: BACKSPACE volta ao menu (fase %d)", fase);
                fase = f0; dif_cur = dc0; dif_foco = DIF_INICIAR;
            }
            // A luz do andar escolhido no predio pisca so ao acender; acesa,
            // fica firme (nao volta a tremer quadro a quadro).
            {
                int f0 = fase, dc0 = dif_cur, nv0 = perfis[0].nivel;
                perfis[0].nivel = 3; fase = F_RDIFIC; dif_cur = 2; t_fase = 0;
                for (int q = 0; q < 90; q++) { dado_passo(1 / 60.0f); dado_desenha(); }
                int firme = 0;
                for (int q = 0; q < 60; q++) { dado_passo(1 / 60.0f); dado_desenha(); if (pr_luz[2] >= 1.0f) firme++; }
                CONFERE(firme == 60, "predio: a luz acesa do andar fica firme (%d de 60 quadros)", firme);
                fase = f0; dif_cur = dc0; perfis[0].nivel = nv0;
            }
            // Do Nivel 5, o Barao nao fecha a run: vencido ele, a tela do aviso
            // (sem dizer quem) vem antes do amuleto dele e da loja. Antes dele,
            // a loja nao avisa nada; depois, diz quem vem.
            {
                run_t r0 = run;
                int f0 = fase;
                char s[112];
                run.dificuldade = CORINGA_DESDE; run.andar = DES_ANDARES - 1; gera_andar();
                int chefe = mesas_do_salao() - 1;
                CONFERE(chefe_antes_do_coringa(chefe) && !chefe_antes_do_coringa(0), "Nivel 5: o Barao nao fecha a run");
                run.estado = R_LOJA; run.passo = (uint8_t)(chefe - 1);
                lj_proxima(s, sizeof s);
                CONFERE(!strstr(s, "depois"), "loja antes do Barao, sem aviso: '%s'", s);
                run.passo = (uint8_t)chefe;
                CONFERE(lj_proxima(s, sizeof s) == C_REAL && strstr(s, "CORINGA") != NULL, "loja depois do Barao: '%s'", s);
                run.estado = R_VENCEU;
                des_pos_vitoria();
                CONFERE(fase == F_RAVISO && n_confete == 0, "vencido o Barao no Nivel 5: o aviso (fase %d)", fase);
                manda_tecla(KEY_ENTER);                  // o primeiro ENTER: a frase toda
                CONFERE(fase == F_RAVISO && t_fase >= aviso_pronto(), "aviso: o primeiro ENTER mostra a frase toda");
                manda_tecla(KEY_ENTER);                  // o segundo: o amuleto do Barao
                CONFERE(fase == F_RAMULETO && run.am_volta == AV_CHEFE, "aviso: depois, o amuleto do Barao (fase %d)", fase);
                // A Dona, no Nivel 5: sem aviso, direto ao amuleto.
                run.andar = 1; gera_andar(); run.passo = (uint8_t)(mesas_do_salao() - 1); run.estado = R_VENCEU;
                des_pos_vitoria();
                CONFERE(fase == F_RAMULETO, "a Dona nao avisa nada (fase %d)", fase);
                // No Nivel 4, o Barao fecha a run: nada de aviso.
                run.dificuldade = CORINGA_DESDE - 1; run.andar = DES_ANDARES - 1; gera_andar();
                CONFERE(!chefe_antes_do_coringa(mesas_do_salao() - 1), "Nivel 4: o Barao fecha a run");
                run = r0; fase = f0;
            }
            perfis[0] = p0; perfil_atual = pa0; perfis_lidos = pl0;
            run.dificuldade = (uint8_t)dif0;
            run.andar = (uint8_t)andar0;
        }
        // Fora do Desafiante, nada disso vale.
        modo = M_UM;
        reg_op = REG_ULTIMA;
        CONFERE(!tem_reg(REG_ULTIMA), "Detetive valendo fora do Desafiante");
        reg_op = REG_NERVOSO;
        CONFERE(tam_mao(1) == 7 && !tem_reg(REG_NERVOSO), "trunfo valendo fora do Desafiante");
        reg_op = REG_NADA; op_nervoso = false;
        modo = modo_antes;
    }

    // ---- Seguranca: leva no lugar a anulacao ou o roubo do oponente --------
    {
        desfecho_t d;
        limpa();
        joga(0, D_SEGURANCA, 2); joga(0, D_D8, 7);
        joga(1, D_CARRASCO, 4);
        d = fim();
        CONFERE(d.est[0][0] == V_ANULADO && d.est[0][1] == V_VALIDO && d.total[0] == 7,
                "Seguranca x Carrasco: esperava so o 7 (deu %d)", d.total[0]);
        limpa();
        joga(0, D_D4, 1); joga(0, D_SEGURANCA, 3);
        joga(1, D_CARIDOSO, 3);
        d = fim();
        CONFERE(d.est[0][0] == V_VALIDO && d.est[0][1] == V_ROUBADO, "Seguranca x Caridoso: devia ir o Seguranca");
        // Dois ataques: o primeiro leva o Seguranca, o segundo pega o alvo de sempre.
        limpa();
        joga(0, D_SEGURANCA, 2); joga(0, D_D8, 5); joga(0, D_D12, 9);
        joga(1, D_CARRASCO, 4); joga(1, D_INVEJOSO, 5);
        d = fim();
        CONFERE(d.est[0][0] == V_ANULADO && d.est[0][2] == V_ANULADO && d.est[0][1] == V_VALIDO,
                "Seguranca com dois ataques");
        // A sequencia inteira valendo no fim: o Seguranca ganha +2.
        limpa();
        joga(0, D_D4, 1); joga(0, D_SEGURANCA, 3);
        d = fim();
        CONFERE(d.total[0] == 1 + 3 + 2, "Seguranca valendo: esperava 6, deu %d", d.total[0]);
        CONFERE(poder_armado(0, 1) == 1, "Seguranca com todos valendo: armado");
        // Ele valendo, mas outro dado seu caiu: sem o +2.
        limpa();
        joga(0, D_SEGURANCA, 2); joga(0, D_D4, 3); joga(0, D_D6, 1);
        d = fim();
        CONFERE(d.est[0][0] == V_VALIDO && d.total[0] == 2, "Seguranca com um caido: esperava 2, deu %d", d.total[0]);
        CONFERE(poder_armado(0, 0) == 0, "Seguranca com um caido: desarmado");
        // Sem Seguranca, o Carrasco anula o maior, como sempre.
        limpa();
        joga(0, D_D4, 2); joga(0, D_D8, 7);
        joga(1, D_CARRASCO, 4);
        d = fim();
        CONFERE(d.est[0][1] == V_ANULADO && d.total[0] == 2, "Carrasco sem Seguranca");
    }

    // ---- Fim do turno: o que nao foi lancado sai, fora da bolsa ----------
    {
        int cpu0 = cpu;
        cpu = 0;
        entrada(100, 100, 0);
        int j = vez = primeiro;
        jogador_t *p = &J[j];
        int bolsa0 = na_bolsa(p), mao0 = p->n_mao;
        for (int i = 0; i < 4; i++) poe_na_fila(i);
        int c1 = F[j].idx[1], c3 = F[j].idx[3];
        F[j].lancados = 1;                        // lancou um e parou
        F[j].est[0] = V_VALIDO;
        F[j].valor[0] = F[j].cru[0] = 3;
        termina_turno();
        CONFERE(fase == F_APOSTA, "parou com 3: devia ir para a aposta (fase %d)", fase);
        CONFERE(F[j].n == 1 && na_bolsa(p) == bolsa0 && p->n_mao == mao0 - 3,
                "sobras: fila %d, bolsa %d (era %d), mao %d (era %d)", F[j].n, na_bolsa(p), bolsa0, p->n_mao, mao0);
        CONFERE(p->onde[c1] == FORA && p->onde[c3] == FORA && p->onde[F[j].idx[0]] == NA_MAO,
                "sobras: os nao lancados deviam ficar fora da bolsa, como a mao");
        bool na_mao = false;
        for (int i = 0; i < p->n_mao; i++) na_mao |= p->mao[i] == c1 || p->mao[i] == c3;
        CONFERE(!na_mao, "sobras: os nao lancados ainda na mao");
        cpu = cpu0;
    }
    // ---- O Universo so vai sozinho: nem entra com outros, nem deixa entrar
    {
        int cpu0 = cpu;
        cpu = 0;
        entrada(100, 100, 0);
        int j = vez = primeiro;
        jogador_t *p = &J[j];
        p->col[p->mao[1]].tipo = D_UNIVERSO;
        poe_na_fila(0); poe_na_fila(1);
        CONFERE(F[j].n == 1 && F[j].tipo[0] != D_UNIVERSO, "Universo depois de outro: nao entra (fila %d)", F[j].n);
        poe_na_fila(0);                           // tira o outro
        poe_na_fila(1); poe_na_fila(0);
        CONFERE(F[j].n == 1 && F[j].tipo[0] == D_UNIVERSO, "depois do Universo: nenhum outro entra (fila %d)", F[j].n);
        int nivel0 = ia_nivel;
        ia_nivel = 2;
        cpu = 1 << j;
        plano_rodada = -1;
        F[j].n = 0;
        ia_planeja();                             // contra d6, d4 e moedas, o Universo sozinho vale mais
        CONFERE(plano_n == 1 && p->col[p->mao[plano[0]]].tipo == D_UNIVERSO, "IA: o Universo sozinho (plano de %d)", plano_n);
        t_aviso_universo = 0;
        ia_nivel = nivel0;
        cpu = cpu0;
    }
    // ---- Quem abre e fica com 0 perde na hora: sem aposta e sem o turno do outro
    {
        int cpu0 = cpu;
        cpu = 0;
        entrada(100, 100, 0);
        int j = vez = primeiro, r = outro(j);
        int mao_r = J[r].n_mao, bolsa_r = na_bolsa(&J[r]), pote0 = pote, fichas_r = J[r].fichas;
        for (int i = 0; i < 2; i++) poe_na_fila(i);
        F[j].lancados = 2;                        // 4 e depois 2: os dois caem
        F[j].valor[0] = F[j].cru[0] = 4; F[j].valor[1] = F[j].cru[1] = 2;
        F[j].est[0] = F[j].est[1] = V_ANULADO;
        termina_turno();
        CONFERE(fase == F_RESULTADO && venc_mao == r && zerou == j, "fez 0: %d devia levar direto (fase %d, venc %d)", r, fase, venc_mao);
        CONFERE(J[r].fichas == fichas_r + pote0 && pote == 0, "fez 0: o pote (%d) devia ir para %d", pote0, r);
        CONFERE(F[r].lancados == 0 && na_bolsa(&J[r]) == bolsa_r + mao_r && J[r].n_mao == 0,
                "fez 0: a mao de quem nao jogou devia voltar para a bolsa (bolsa %d, era %d + %d)", na_bolsa(&J[r]), bolsa_r, mao_r);
        CONFERE(strstr(aviso, "fez 0") != NULL, "fez 0: aviso '%s'", aviso);
        // Com um Espelho esperando o outro, o 0 ainda nao e o fim: tem aposta.
        entrada(100, 100, 0);
        j = vez = primeiro;
        for (int i = 0; i < 2; i++) poe_na_fila(i);
        F[j].lancados = 2;
        F[j].est[0] = V_ANULADO; F[j].est[1] = V_VALIDO;
        F[j].tipo[1] = D_ESPELHO; F[j].espera[1] = true;
        termina_turno();
        CONFERE(fase == F_APOSTA && zerou < 0, "Espelho esperando: devia seguir para a aposta (fase %d)", fase);
        cpu = cpu0;
    }

    // ---- Acumulador: o bonus guardado vale so dentro de uma partida da run ---
    {
        int modo_antes = modo;
        salva_limpa_tudo();
        memset(perfis, 0, sizeof perfis);
        snprintf(perfis[0].nome, sizeof perfis[0].nome, "T");
        perfil_atual = 0; perfis_lidos = true;
        des_dif = 0;
        des_nova_run();
        amuleto_escolhido(0);
        run.col[run.n_col++] = (peca_t){ .tipo = D_ACUMULADOR, .fixo = 4 };    // de uma partida antes
        int a = run.n_col - 1;
        des_comeca_partida();
        CONFERE(J[0].col[a].tipo == D_ACUMULADOR && J[0].col[a].fixo == 0,
                "Acumulador comecou a partida com +%d guardado", J[0].col[a].fixo);
        J[0].col[a].fixo = 3;                                   // guardou nesta
        venc_partida = 0;
        des_resultado();
        CONFERE(run.col[a].tipo == D_ACUMULADOR && run.col[a].fixo == 0,
                "Acumulador voltou para a run com +%d", run.col[a].fixo);
        modo = modo_antes;
    }

    // ---- O brilho: o poder armado pelo que o dado tirou ---------------------
    {
        limpa();
        joga(0, D_LASER, 5); joga(0, D_LASER, 6);
        CONFERE(poder_armado(0, 0) == 1 && poder_armado(0, 1) == 1, "Laser 5 e 6 armados");
        limpa();
        joga(0, D_LASER, 4);
        CONFERE(poder_armado(0, 0) == 0, "Laser 4 nao arma");
        limpa();
        joga(0, D_CARRASCO, 1);
        CONFERE(poder_armado(0, 0) == 2, "Carrasco 1: armado contra o dono");
        limpa();
        joga(0, D_MISERICORDIOSO, 2); joga(0, D_D4, 3); joga(0, D_D6, 4); joga(0, D_TRONO, 7);
        CONFERE(poder_armado(0, 0) == 1 && poder_armado(0, 3) == 1, "Misericordioso valendo e Trono em 4o");
        limpa();
        joga(0, D_D4, 3); joga(0, D_TRONO, 7);
        CONFERE(poder_armado(0, 1) == 0, "Trono fora do 4o nao brilha");
        limpa();
        joga(0, D_D8, 6); joga(0, D_FENIX, 2);            // cai com o 6: renasce no fim
        CONFERE(F[0].est[1] == V_ANULADO && poder_armado(0, 1) == 1, "Fenix anulada brilha");
        limpa();
        joga(0, D_CARIDOSO, 2);
        CONFERE(poder_armado(0, 0) == 0, "Caridoso 2 nao arma");
    }

    // ---- Agnus: com 7 (valendo ou nao), no fim os anulados do dono voltam ----
    {
        desfecho_t d;
        int ag;
        // a sequencia derrubou dois (3 < 5: os dois caem); o Agnus com 7 os levanta
        limpa();
        joga(0, D_D6, 5); joga(0, D_D6, 3); joga(0, D_AGNUS, 7);
        CONFERE(F[0].est[0] == V_ANULADO && F[0].est[1] == V_ANULADO && F[0].est[2] == V_VALIDO, "Agnus: a queda antes dele");
        CONFERE(poder_armado(0, 2) == 1, "Agnus com 7 brilha");
        d = fim();
        ag = -1;
        for (int i = 0; i < n_ev; i++) if (ev[i].tipo == EV_RESSUSCITA) ag = i;
        CONFERE(d.est[0][0] == V_VALIDO && d.est[0][1] == V_VALIDO && d.total[0] == 5 + 3 + 7,
                "Agnus: os dois anulados voltam e pontuam (esperava 15, deu %d)", d.total[0]);
        CONFERE(ag >= 0 && ev[ag].mascara == 0x3 && ev[ag].valor == 2 && ev[ag].de_k == 2
                && ev[ag].por_dado[0] == 5 && ev[ag].por_dado[1] == 3 && ev[ag].por_dado[2] == 0,
                "Agnus: um evento so, com os dois na mascara");
        {
            desfecho_t d2;
            calcula_desfecho(&d2, false);
            CONFERE(!memcmp(d.est, d2.est, sizeof d.est) && d2.total[0] == d.total[0], "Agnus: a previa ve o mesmo");
        }
        // anulado junto pela sequencia, ele mesmo se levanta
        limpa();
        joga(0, D_D6, 2); joga(0, D_AGNUS, 7); joga(0, D_D8, 3);
        CONFERE(F[0].est[1] == V_ANULADO && F[0].est[2] == V_ANULADO && poder_armado(0, 1) == 1, "Agnus anulado com 7 brilha");
        d = fim();
        CONFERE(d.est[0][1] == V_VALIDO && d.est[0][2] == V_VALIDO && d.total[0] == 2 + 7 + 3,
                "Agnus anulado: volta com os outros (esperava 12, deu %d)", d.total[0]);
        // sem o 7, nada
        limpa();
        joga(0, D_D6, 5); joga(0, D_D6, 3); joga(0, D_AGNUS, 6);
        CONFERE(poder_armado(0, 2) == 0, "Agnus com 6 nao brilha");
        d = fim();
        ag = -1;
        for (int i = 0; i < n_ev; i++) if (ev[i].tipo == EV_RESSUSCITA) ag = i;
        CONFERE(d.est[0][0] == V_ANULADO && d.est[0][1] == V_ANULADO && d.total[0] == 6 && ag < 0, "Agnus com 6: ninguem volta");
        // o que o ataque do oponente anulou tambem volta (o Laser no ultimo valido)
        limpa();
        joga(1, D_LASER, 6);
        joga(0, D_D6, 2); joga(0, D_D8, 4); joga(0, D_AGNUS, 7); joga(0, D_D12, 9);
        d = fim();
        CONFERE(d.est[0][3] == V_VALIDO && d.total[0] == 2 + 4 + 7 + 9, "Agnus: o anulado pelo Laser volta (deu %d)", d.total[0]);
        limpa();
        joga(1, D_LASER, 6);
        joga(0, D_D6, 2); joga(0, D_AGNUS, 7);           // o Laser no proprio Agnus: ele se levanta
        d = fim();
        CONFERE(d.est[0][1] == V_VALIDO && d.total[0] == 9, "Agnus anulado pelo Laser: volta (deu %d)", d.total[0]);
        // o roubado nao volta; e o Agnus roubado nao levanta ninguem
        limpa();
        joga(1, D_D2, 1); joga(1, D_GATUNO, 3);
        joga(0, D_D6, 2); joga(0, D_AGNUS, 7);
        d = fim();
        CONFERE(d.est[0][0] == V_ROUBADO && d.total[0] == 7, "Agnus: o roubado nao volta (deu %d)", d.total[0]);
        limpa();
        joga(1, D_D2, 1); joga(1, D_GATUNO, 3);
        joga(0, D_D6, 5); joga(0, D_D6, 3); joga(0, D_AGNUS, 7);
        d = fim();
        CONFERE(d.est[0][2] == V_ROUBADO && d.est[0][0] == V_ANULADO && d.est[0][1] == V_ANULADO && d.total[0] == 0,
                "Agnus roubado: os anulados ficam (deu %d)", d.total[0]);
        // o Agnus do oponente nao levanta os seus
        limpa();
        joga(1, D_AGNUS, 7);
        joga(0, D_D6, 5); joga(0, D_D6, 3);
        d = fim();
        CONFERE(d.est[0][0] == V_ANULADO && d.est[0][1] == V_ANULADO && d.total[0] == 0, "Agnus do oponente: os seus ficam");
        // sem ninguem anulado, nem evento
        limpa();
        joga(0, D_D6, 2); joga(0, D_AGNUS, 7);
        d = fim();
        ag = -1;
        for (int i = 0; i < n_ev; i++) if (ev[i].tipo == EV_RESSUSCITA) ag = i;
        CONFERE(ag < 0 && d.total[0] == 9, "Agnus sem anulados: nada acontece");
        // a IA que abre: com o Agnus armado, segue lancando (o que cair volta)
        limpa();
        joga(0, D_AGNUS, 7); joga(0, D_D12, 11);
        F[0].n = 4; F[0].tipo[2] = D_D4; F[0].tipo[3] = D_D4;
        CONFERE(F[0].est[0] == V_VALIDO && F[0].est[1] == V_VALIDO && abre_continua(0),
                "IA: com o Agnus armado, o d4 depois do 11 nao assusta");
        F[0].valor[0] = F[0].cru[0] = 6; refaz_sequencia(0, 2);
        CONFERE(F[0].est[1] == V_VALIDO && !abre_continua(0), "IA: sem o 7, o d4 depois do 11 assusta");
        CONFERE(TIPO[D_AGNUS].lados == 8 && TIPO[D_AGNUS].raridade == RAR_LENDA && nivel_do_dado(D_AGNUS) == 8
                && no_catalogo(D_AGNUS) && !sem_sorteio(D_AGNUS), "Agnus: d8 lendario, no nivel 8, na colecao");
    }

    // ---- Cavalo de Troia: anulado ou roubado pelo oponente, anula os dele ---
    {
        desfecho_t d;
        // O Carrasco anula o Cavalo: caem o Carrasco e o D8 de quem atacou.
        limpa();
        joga(0, D_D4, 2); joga(0, D_CAVALO, 6);
        joga(1, D_CARRASCO, 4); joga(1, D_D8, 7);
        d = fim();
        CONFERE(d.est[0][1] == V_ANULADO && d.est[1][0] == V_ANULADO && d.est[1][1] == V_ANULADO
                && d.total[1] == 0 && d.total[0] == 2, "Cavalo x Carrasco: %d a %d", d.total[0], d.total[1]);
        // Laser e Invejoso tambem abrem o Cavalo.
        limpa();
        joga(0, D_CAVALO, 3);
        joga(1, D_LASER, 6); joga(1, D_D8, 8);
        d = fim();
        CONFERE(d.est[0][0] == V_ANULADO && d.total[1] == 0, "Cavalo x Laser: %d", d.total[1]);
        limpa();
        joga(0, D_CAVALO, 7);
        joga(1, D_INVEJOSO, 5); joga(1, D_D8, 7);
        d = fim();
        CONFERE(d.est[0][0] == V_ANULADO && d.total[1] == 0, "Cavalo x Invejoso: %d", d.total[1]);
        // Escudo e Teimoso resistem.
        limpa();
        joga(0, D_CAVALO, 6);
        joga(1, D_CARRASCO, 4); joga(1, D_ESCUDO, 4); joga(1, D_TEIMOSO, 6);
        d = fim();
        CONFERE(d.est[1][0] == V_ANULADO && d.total[1] == 10, "Cavalo: Escudo e Teimoso deviam ficar (%d)", d.total[1]);
        // Roubado: quem roubou perde os dados e o que roubou na rodada.
        limpa();
        joga(0, D_D4, 1); joga(0, D_CAVALO, 5); joga(0, D_D8, 6);
        joga(1, D_CARIDOSO, 3); joga(1, D_CARIDOSO, 4);
        d = fim();
        CONFERE(d.est[0][0] == V_ROUBADO && d.est[0][1] == V_ROUBADO && d.total[1] == 0 && d.total[0] == 6,
                "Cavalo roubado: %d a %d", d.total[0], d.total[1]);
        // O Seguranca leva o ataque no lugar: o Cavalo nem e tocado.
        limpa();
        joga(0, D_SEGURANCA, 2); joga(0, D_CAVALO, 7);
        joga(1, D_CARRASCO, 4);
        d = fim();
        CONFERE(d.est[0][1] == V_VALIDO && d.total[1] == 4 && d.total[0] == 7, "Cavalo com Seguranca: %d", d.total[1]);
        // Anulado pelo proprio dono (Berserker) ou pela queda: nada.
        limpa();
        joga(0, D_D4, 1); joga(0, D_CAVALO, 3); joga(0, D_BERSERKER, 15);   // o oponente sem dado na casa vizinha
        joga(1, D_D6, 5);
        d = fim();
        CONFERE(d.est[0][1] == V_ANULADO && d.total[1] == 5, "Cavalo anulado pelo Berserker abriu: %d", d.total[1]);
        // Com a Couraca, quem atacou nao perde nada.
        int modo0 = modo;
        modo = M_DESAFIO;
        limpa(); amul[0] = 0; amul[1] = 1 << A_COURACA;
        joga(0, D_CAVALO, 6);
        joga(1, D_CARRASCO, 4); joga(1, D_D8, 7);
        d = fim();
        CONFERE(d.est[0][0] == V_ANULADO && d.total[1] == 11, "Cavalo x Couraca: %d", d.total[1]);
        amul[1] = 0;
        modo = modo0;
        // Os eventos: o ataque, e o Cavalo se abrindo com os dois dados marcados.
        limpa();
        joga(0, D_CAVALO, 6);
        joga(1, D_CARRASCO, 4); joga(1, D_D8, 7);
        d = fim();
        CONFERE(n_ev == 2 && ev[1].tipo == EV_CAVALO && ev[1].mascara == 3 && ev[1].alvo_j == 1,
                "Cavalo: eventos (%d)", n_ev);
    }

    // ---- Previa: o total com os bonus pode ser negativo ------------------
    limpa();
    primeiro = 1;
    joga(1, D_MARTELO, 4);              // Espinhoso do rival: -4
    joga(0, D_D4, 1);
    {
        desfecho_t pv;
        calcula_desfecho(&pv, false);
        CONFERE(pv.bruto[0] == -3 && pv.total[0] == 0, "previa negativa: bruto %d total %d", pv.bruto[0], pv.total[0]);
    }

    // ---- Dobro: so o dado logo depois dele; anulado, o x2 se perde -----
    limpa();
    joga(0, D_DOBRO, 3);
    joga(0, D_D8, 7);
    joga(0, D_D6, 5);                  // 5 < 7: anula o 7 e o 5
    joga(0, D_D12, 9);                 // o 9 nao herda o x2
    d = fim();
    CONFERE(d.total[0] == 3 + 9, "Dobro com o seguinte anulado: esperava 12, deu %d", d.total[0]);
    CONFERE(!F[0].dobra[3], "Dobro: o 9 nao devia ganhar a etiqueta x2");
    limpa();
    joga(0, D_DOBRO, 2);
    joga(0, D_D8, 6);
    d = fim();
    CONFERE(d.total[0] == 2 + 12, "Dobro com o seguinte valendo: esperava 14, deu %d", d.total[0]);

    // ---- Dobro so dobra se tirar de 1 a 3 --------------------------------
    limpa();
    joga(0, D_DOBRO, 5);
    joga(0, D_D8, 6);
    d = fim();
    CONFERE(d.total[0] == 5 + 6, "Dobro com 5: nao devia dobrar (11), deu %d", d.total[0]);

    // ---- Invejoso: 5 ou 6 anula o maior do oponente; 1 ou 2, os seus dois
    // menores (ele incluido); 3 ou 4, nada ---------------------------------
    limpa();
    primeiro = 1;
    joga(1, D_INVEJOSO, 5);
    joga(0, D_D8, 7);
    joga(0, D_D8, 8);
    d = fim();
    CONFERE(d.est[0][1] == V_ANULADO && d.est[0][0] == V_VALIDO, "Invejoso 5 devia anular o 8 do oponente");
    CONFERE(d.est[1][0] == V_VALIDO && d.total[1] == 5 && d.total[0] == 7, "Invejoso 5: %d x %d", d.total[1], d.total[0]);
    limpa();
    joga(1, D_D4, 1); joga(1, D_INVEJOSO, 2); joga(1, D_D6, 3);
    joga(0, D_D6, 5);
    d = fim();
    CONFERE(d.est[1][0] == V_ANULADO && d.est[1][1] == V_ANULADO && d.est[1][2] == V_VALIDO && d.est[0][0] == V_VALIDO,
            "Invejoso 2 devia anular o 1 e a si mesmo");
    CONFERE(poder_armado(1, 1) == 2, "Invejoso 2: armado contra o dono");
    limpa();
    joga(1, D_INVEJOSO, 4);            // com 3 ou 4 nao age
    joga(0, D_D6, 5);
    d = fim();
    CONFERE(d.est[0][0] == V_VALIDO && d.est[1][0] == V_VALIDO, "Invejoso com 4 nao devia anular nada");

    // ---- Carrasco com 1: anula os seus dados que tiraram 1 (ele tambem) ---
    // 3, 5 e o Carrasco com 1: a sequencia faz o mesmo que com um d4 comum
    // no lugar; o Carrasco nao leva mais nenhum (o 3 nao tirou 1).
    limpa();
    joga(0, D_D6, 3); joga(0, D_D6, 5); joga(0, D_D4, 1); joga(1, D_D6, 4);
    d = fim();
    uint8_t comum[3] = { d.est[0][0], d.est[0][1], d.est[0][2] };
    limpa();
    joga(0, D_D6, 3); joga(0, D_D6, 5);
    joga(0, D_CARRASCO, 1);
    joga(1, D_D6, 4);
    d = fim();
    CONFERE(d.est[0][0] == V_VALIDO && d.est[0][2] == V_ANULADO && d.est[1][0] == V_VALIDO
            && d.est[0][0] == comum[0] && d.est[0][1] == comum[1] && d.est[0][2] == comum[2],
            "Carrasco com 1 depois do 5: o 3 fica, como com um d4 comum (est %d %d %d, comum %d %d %d)",
            d.est[0][0], d.est[0][1], d.est[0][2], comum[0], comum[1], comum[2]);
    limpa();
    joga(0, D_CARRASCO, 1); joga(0, D_D6, 2); joga(0, D_D6, 6);
    d = fim();
    CONFERE(d.est[0][0] == V_ANULADO && d.est[0][1] == V_VALIDO && d.est[0][2] == V_VALIDO,
            "Carrasco com 1 valendo, unico 1: devia anular so a si mesmo");

    // ---- Riqueza: comecou a rodada na frente, +4 --------------------------
    limpa(); fichas_ini[0] = 40; fichas_ini[1] = 30;
    joga(0, D_FICHAS, 3);
    d = fim();
    CONFERE(d.total[0] == 7, "Riqueza na frente: esperava 7, deu %d", d.total[0]);
    limpa(); fichas_ini[0] = 30; fichas_ini[1] = 40;
    joga(0, D_FICHAS, 3);
    d = fim();
    CONFERE(d.total[0] == 3, "Riqueza atras: esperava 3, deu %d", d.total[0]);
    fichas_ini[0] = fichas_ini[1] = 0;

    // ---- Ficha de Fogo: +10 e o maior queima ------------------------------
    limpa();
    joga(0, D_FOGO, 2); joga(0, D_D6, 2); joga(0, D_D8, 6);
    d = fim();
    CONFERE(d.total[0] == 2 + 2 + 6 + 10 && d.queima[0][2], "Fogo: esperava 20 e o 6 queimando, deu %d", d.total[0]);
    limpa();
    joga(0, D_FOGO, 1); joga(0, D_D6, 2); joga(0, D_D8, 6);
    d = fim();
    CONFERE(d.total[0] == 1 + 2 + 6 && d.queima[0][2], "Fogo com 1: sem +10, e o 6 queima (deu %d)", d.total[0]);

    // ---- Laser: com 6, anula o ultimo dado anulavel do oponente ----------
    limpa();
    joga(1, D_D6, 2);
    joga(1, D_TEIMOSO, 4);
    joga(1, D_D8, 7);
    joga(0, D_LASER, 6);
    d = fim();
    {
        int anul = 0;
        for (int i = 0; i < 3; i++) anul += d.est[1][i] == V_ANULADO;
        CONFERE(anul == 1 && d.est[1][1] == V_VALIDO && d.est[1][2] == V_ANULADO, "Laser devia anular o ultimo dado (o 7)");
        desfecho_t d2;
        calcula_desfecho(&d2, false);
        CONFERE(!memcmp(d.est, d2.est, sizeof d.est), "Laser: previa e desfecho deviam escolher o mesmo alvo");
    }
    // O ultimo nao pode ser anulado (Teimoso): o Laser pega o de antes dele.
    limpa();
    joga(1, D_D6, 2); joga(1, D_D8, 5); joga(1, D_TEIMOSO, 6);
    joga(0, D_LASER, 6);
    {
        uint8_t m[2];
        miras_agora(m);
        CONFERE(m[1] == 1 << 1 && m[0] == 0, "mira do Laser: no 5 (antes do Teimoso), deu %02x", m[1]);
    }
    d = fim();
    CONFERE(d.est[1][1] == V_ANULADO && d.est[1][0] == V_VALIDO && d.est[1][2] == V_VALIDO, "Laser: pula o Teimoso e pega o 5");
    // O Tsunami pega o primeiro; o Berserker, o vizinho de antes (sem ele, o de depois).
    limpa();
    joga(1, D_D6, 2); joga(1, D_D8, 5); joga(1, D_D8, 7);
    joga(0, D_TSUNAMI, 10);
    d = fim();
    CONFERE(d.est[1][0] == V_ANULADO && d.est[1][1] == V_VALIDO && d.est[1][2] == V_VALIDO, "Tsunami: anula o primeiro");
    limpa();
    joga(0, D_D6, 3); joga(0, D_BERSERKER, 15); joga(0, D_D20, 18);
    {
        uint8_t m[2];
        miras_agora(m);
        CONFERE(m[0] == 1 << 0, "mira do Berserker: no vizinho de antes, deu %02x", m[0]);
    }
    d = fim();
    CONFERE(d.est[0][0] == V_ANULADO && d.est[0][2] == V_VALIDO && d.total[0] == 33, "Berserker: anula o de antes (%d)", d.total[0]);
    limpa();
    joga(0, D_TEIMOSO, 3); joga(0, D_BERSERKER, 15); joga(0, D_D20, 18);
    d = fim();
    CONFERE(d.est[0][0] == V_VALIDO && d.est[0][2] == V_ANULADO && d.total[0] == 18, "Berserker: o de antes resiste, pega o de depois (%d)", d.total[0]);
    // Com dado do oponente na casa vizinha, a furia vai nele (o de antes; sem ele, o de depois).
    limpa();
    joga(0, D_D6, 3); joga(0, D_BERSERKER, 15);
    joga(1, D_D6, 4); joga(1, D_D8, 6);
    CONFERE(poder_armado(0, 1) == 1, "Berserker contra o oponente: brilho normal (%d)", poder_armado(0, 1));
    {
        uint8_t m[2];
        miras_agora(m);
        CONFERE(m[1] == 1 << 0 && m[0] == 0, "mira do Berserker: no vizinho do oponente, deu %02x/%02x", m[0], m[1]);
    }
    d = fim();
    CONFERE(d.est[1][0] == V_ANULADO && d.est[0][0] == V_VALIDO && d.total[0] == 18 && d.total[1] == 6,
            "Berserker: anula o 4 do oponente (%d x %d)", d.total[0], d.total[1]);
    limpa();
    joga(0, D_D6, 3); joga(0, D_BERSERKER, 15);
    joga(1, D_TEIMOSO, 3); joga(1, D_D8, 5); joga(1, D_D8, 7);
    d = fim();
    CONFERE(d.est[1][0] == V_VALIDO && d.est[1][1] == V_VALIDO && d.est[1][2] == V_ANULADO && d.est[0][0] == V_VALIDO
            && d.total[1] == 8, "Berserker: o de antes do oponente resiste, pega o de depois (%d)", d.total[1]);
    // o oponente sem dado na casa vizinha: cai no dono
    limpa();
    joga(0, D_D6, 2); joga(0, D_D8, 5); joga(0, D_BERSERKER, 15);
    joga(1, D_D6, 4);
    CONFERE(poder_armado(0, 2) == 2, "Berserker sem vizinho no oponente: contra o dono (%d)", poder_armado(0, 2));
    d = fim();
    CONFERE(d.est[0][1] == V_ANULADO && d.est[1][0] == V_VALIDO && d.total[0] == 17 && d.total[1] == 4,
            "Berserker sem vizinho no oponente: o seu cai (%d x %d)", d.total[0], d.total[1]);
    // o Seguranca do oponente leva no lugar
    limpa();
    joga(0, D_D6, 3); joga(0, D_BERSERKER, 15);
    joga(1, D_D6, 4); joga(1, D_D8, 6); joga(1, D_SEGURANCA, 7);
    d = fim();
    CONFERE(d.est[1][0] == V_VALIDO && d.est[1][2] == V_ANULADO && d.est[0][0] == V_VALIDO,
            "Berserker: o Seguranca do oponente leva no lugar");
    // Agnus com 8 valendo: a luz anula o maior do oponente.
    limpa();
    joga(0, D_D6, 3); joga(0, D_AGNUS, 8);
    joga(1, D_D6, 2); joga(1, D_D12, 9);
    CONFERE(poder_armado(0, 1) == 1, "Agnus com 8 brilha");
    {
        uint8_t m[2];
        miras_agora(m);
        CONFERE(m[1] == 1 << 1 && m[0] == 0, "mira do Agnus 8: no maior do oponente, deu %02x/%02x", m[0], m[1]);
    }
    d = fim();
    CONFERE(d.est[1][1] == V_ANULADO && d.est[1][0] == V_VALIDO && d.total[0] == 11 && d.total[1] == 2,
            "Agnus 8: a luz anula o 9 (%d x %d)", d.total[0], d.total[1]);
    {
        int an = -1;
        for (int i = 0; i < n_ev; i++) if (ev[i].tipo == EV_ANULA && ev[i].de_j == 0 && ev[i].de_k == 1) an = i;
        CONFERE(an >= 0 && ev[an].alvo_j == 1 && ev[an].alvo_k == 1, "Agnus 8: um evento de anular, do Agnus no 9");
    }
    // anulado com 8 (a sequencia derrubou): a luz nao desce
    limpa();
    joga(0, D_D12, 10); joga(0, D_AGNUS, 8);
    joga(1, D_D12, 9);
    CONFERE(F[0].est[1] == V_ANULADO && poder_armado(0, 1) == 0, "Agnus anulado com 8 nao brilha");
    d = fim();
    CONFERE(d.est[1][0] == V_VALIDO && d.total[1] == 9, "Agnus anulado com 8: nada (%d)", d.total[1]);
    // com 7, so ressuscita; com 8, nao ressuscita
    limpa();
    joga(0, D_D6, 5); joga(0, D_D6, 3); joga(0, D_AGNUS, 8);
    joga(1, D_D8, 6);
    d = fim();
    CONFERE(d.est[0][0] == V_ANULADO && d.est[0][1] == V_ANULADO && d.est[1][0] == V_ANULADO && d.total[0] == 8,
            "Agnus 8: anula o do oponente e nao levanta os seus (%d)", d.total[0]);
    // A causa decisiva: o Laser que tirou o 8 virou a rodada; sem ele, ganharia o outro.
    limpa(); zerou = -1;
    joga(0, D_D8, 8); joga(0, D_D8, 8);
    joga(1, D_D6, 5); joga(1, D_LASER, 6);
    calcula_desfecho(&resolvido, true);
    {
        int dec = acha_decisivo();
        CONFERE(dec >= 0 && ev[dec].de_j == 1 && ev[dec].de_k == 1 && resolvido.total[1] == 11 && resolvido.total[0] == 8,
                "decisivo: o Laser (deu %d)", dec);
        CONFERE(F[1].tipo[1] == D_LASER && tipo_de(1, 1) == D_LASER && F[0].est[1] == V_VALIDO, "decisivo: a mesa volta como estava");
    }
    limpa(); zerou = -1;                         // ganhando de longe: nenhum efeito sozinho decide
    joga(0, D_D8, 2);
    joga(1, D_D20, 18); joga(1, D_LASER, 6);
    calcula_desfecho(&resolvido, true);
    CONFERE(acha_decisivo() < 0, "decisivo: ganhando de longe, nenhum");
    // A mira do Carrasco com 4 vai no maior; sem nada armado, nenhuma mira.
    limpa();
    joga(1, D_D6, 2); joga(1, D_D8, 7);
    joga(0, D_CARRASCO, 4);
    {
        uint8_t m[2];
        miras_agora(m);
        CONFERE(m[1] == 1 << 1, "mira do Carrasco: no maior, deu %02x", m[1]);
        limpa(); joga(1, D_D8, 7); joga(0, D_LASER, 3);
        miras_agora(m);
        CONFERE(!m[0] && !m[1], "Laser com 3: sem mira");
    }
    limpa();
    joga(1, D_D8, 7);
    joga(0, D_LASER, 4);
    d = fim();
    CONFERE(d.est[1][0] == V_VALIDO, "Laser com 4 nao devia anular");
    limpa();
    joga(1, D_D8, 7);
    joga(0, D_LASER, 5);
    d = fim();
    CONFERE(d.est[1][0] == V_ANULADO, "Laser com 5 devia anular");
    limpa();
    joga(1, D_D8, 7);
    joga(0, D_D6, 6);
    joga(0, D_LASER, 5);               // caiu: anulado, nao atira
    d = fim();
    CONFERE(d.est[1][0] == V_VALIDO, "Laser anulado nao devia atirar");

    // ---- Ventania: rola de novo o primeiro dado e refaz a sequencia --------
    limpa();
    joga(0, D_D6, 3); joga(0, D_D8, 6);
    joga_com(0, D_VENTANIA, 7, sempre_dois);
    CONFERE(F[0].valor[0] == 2 && F[0].valor[1] == 6, "Ventania devia rolar o primeiro (e nao o de antes)");
    CONFERE(F[0].valor[2] == 7 && F[0].est[2] == V_VALIDO, "Ventania nao rola a si mesmo");
    d = fim();
    CONFERE(d.total[0] == 2 + 6 + 7, "Ventania: esperava 15, deu %d", d.total[0]);
    // O primeiro rolado de novo pode fazer o par voltar a valer.
    limpa();
    joga(0, D_D6, 5);
    joga(0, D_D8, 3);                  // 3 < 5: caem os dois
    joga_com(0, D_VENTANIA, 8, sempre_dois);
    CONFERE(F[0].valor[0] == 2 && F[0].est[0] == V_VALIDO && F[0].est[1] == V_VALIDO,
            "Ventania: 2 e 3 deviam valer de novo");
    d = fim();
    CONFERE(d.total[0] == 2 + 3 + 8, "Ventania refeita: esperava 13, deu %d", d.total[0]);
    // Refeita, a sequencia pode cair: 6 depois de... o Quebrado nao muda.
    limpa();
    F[0].fixo[0] = 8;
    joga(0, D_QUEBRADO, 8);
    joga_com(0, D_VENTANIA, 3, sempre_dois);    // 3 < 8: cai junto com o Quebrado
    CONFERE(F[0].valor[0] == 8 && F[0].est[0] == V_ANULADO && F[0].est[1] == V_ANULADO,
            "Ventania: Quebrado nao muda; 3 depois de 8 cai");

    // ---- Nao anulaveis (Escudo, Teimoso, Egoista) e nao roubavel (Escudo) --
    limpa();
    joga(0, D_TEIMOSO, 3);
    joga(0, D_EGOISTA, 7);
    CONFERE(F[0].est[0] == V_VALIDO, "Egoista nao devia anular o Teimoso");
    limpa();
    joga(1, D_TEIMOSO, 6);
    joga(1, D_D4, 2);                  // cai: o Teimoso segura, o 2 cai
    joga(0, D_CARRASCO, 4);
    d = fim();
    CONFERE(d.est[1][0] == V_VALIDO, "Carrasco nao devia anular o Teimoso");
    limpa();
    joga(1, D_EGOISTA, 9);
    joga(0, D_INVEJOSO, 5);
    d = fim();
    CONFERE(d.est[1][0] == V_VALIDO, "Invejoso nao devia anular o Egoista (nao anulavel)");
    // Roubar pode: o Egoista e o Teimoso sao roubaveis; o Escudo, nao.
    limpa();
    joga(1, D_EGOISTA, 5);
    joga(0, D_CARIDOSO, 3);
    d = fim();
    CONFERE(d.est[1][0] == V_ROUBADO, "Caridoso devia roubar o Egoista");
    limpa();
    joga(1, D_TEIMOSO, 5);
    joga(0, D_CARIDOSO, 3);
    d = fim();
    CONFERE(d.est[1][0] == V_ROUBADO, "Caridoso devia roubar o Teimoso");
    limpa();
    joga(1, D_TEIMOSO, 5);
    joga(0, D_CARIDOSO, 1);
    d = fim();
    CONFERE(d.est[1][0] == V_VALIDO, "Caridoso com 1 nao devia roubar");
    limpa();
    joga(1, D_ESCUDO, 4);
    joga(0, D_CARIDOSO, 2);
    d = fim();
    CONFERE(d.est[1][0] == V_VALIDO, "Escudo e nao roubavel: nao devia ser roubado");

    // ---- Gatuno: so rouba se terminar valendo ---------------------------
    limpa();
    joga(1, D_D6, 4);
    joga(0, D_D2, 1);
    joga(0, D_GATUNO, 3);
    d = fim();
    CONFERE(d.est[1][0] == V_ROUBADO, "Gatuno valendo com um 1 seu devia roubar");
    limpa();
    joga(1, D_D6, 4);
    joga(0, D_D8, 5);
    joga(0, D_GATUNO, 1);              // 1 < 5: cai junto com o 5
    CONFERE(F[0].est[1] == V_ANULADO, "Gatuno 1 depois de 5 devia cair");
    d = fim();
    CONFERE(d.est[1][0] == V_VALIDO, "Gatuno anulado nao devia roubar");
    // Um roubo por 1 dos outros: dois 1, dois roubos (o menor, depois o seguinte).
    limpa();
    joga(1, D_D6, 4); joga(1, D_D8, 6); joga(1, D_D12, 9);
    joga(0, D_D2, 1); joga(0, D_D4, 1); joga(0, D_GATUNO, 3);
    d = fim();
    CONFERE(d.est[1][0] == V_ROUBADO && d.est[1][1] == V_ROUBADO && d.est[1][2] == V_VALIDO,
            "Gatuno com dois 1: rouba o 4 e o 6 (%d %d %d)", d.est[1][0], d.est[1][1], d.est[1][2]);
    // O 1 anulado nao conta: o 1 depois do 3 cai (e derruba o 3).
    limpa();
    joga(1, D_D6, 4); joga(1, D_D8, 6);
    joga(0, D_D2, 1); joga(0, D_GATUNO, 3); joga(0, D_D4, 1);
    d = fim();
    CONFERE(d.est[0][2] == V_ANULADO && d.est[1][0] == V_VALIDO && d.est[1][1] == V_VALIDO,
            "Gatuno anulado pelo 1 depois dele: nao rouba (%d %d)", d.est[1][0], d.est[1][1]);
    limpa();
    joga(1, D_D6, 4); joga(1, D_D8, 6);
    joga(0, D_D2, 1); joga(0, D_D4, 3); joga(0, D_D6, 1); joga(0, D_GATUNO, 3);
    d = fim();
    CONFERE(d.est[0][2] == V_ANULADO && d.est[1][0] == V_ROUBADO && d.est[1][1] == V_VALIDO,
            "Gatuno: o 1 valendo conta, o anulado nao (%d %d)", d.est[1][0], d.est[1][1]);
    // O 1 do proprio Gatuno nao conta.
    limpa();
    joga(1, D_D6, 4);
    joga(0, D_GATUNO, 1);
    d = fim();
    CONFERE(d.est[1][0] == V_VALIDO, "Gatuno com o 1 dele mesmo nao rouba");

    // ---- Coleira: tirando o lado dela, o oponente que roubar ou anular o
    // dado (por ataque) perde 4; o ataque acontece ----
    {
        peca_t c1 = J[1].col[0], c0 = J[0].col[5];
        J[1].col[0] = (peca_t){ .tipo = D_D6 };
        limpa();                                   // sem a Coleira: o Gatuno rouba, a conta de base
        joga_ad(1, 0, 4);
        joga(0, D_D2, 1); joga(0, D_D6, 2); joga(0, D_GATUNO, 3);
        d = fim();
        int base0 = d.total[0], base1 = d.total[1];
        ad_cola(&J[1].col[0], 4, AD_COLEIRA);
        limpa();
        joga_ad(1, 0, 4);
        joga(0, D_D2, 1); joga(0, D_D6, 2); joga(0, D_GATUNO, 3);
        d = fim();
        bool puxou = false;
        for (int i = 0; i < n_ev; i++) puxou |= ev_tipo_ad(i, AD_COLEIRA) && ev[i].alvo_j == 0 && ev[i].valor == COLEIRA_PERDE;
        CONFERE(d.est[1][0] == V_ROUBADO && puxou, "Coleira: o Gatuno rouba (%d) e perde %d", d.est[1][0], COLEIRA_PERDE);
        CONFERE(d.total[0] == base0 - COLEIRA_PERDE && d.total[1] == base1, "Coleira: o ladrao perde 4 (%d, sem ela %d; o dono %d e %d)",
                d.total[0], base0, d.total[1], base1);
        limpa();                                   // caindo em outro lado, a coleira nao cobra
        joga_ad(1, 0, 5);
        joga(0, D_D2, 1); joga(0, D_D6, 2); joga(0, D_GATUNO, 3);
        d = fim();
        puxou = false;
        for (int i = 0; i < n_ev; i++) puxou |= ev_tipo_ad(i, AD_COLEIRA);
        CONFERE(d.est[1][0] == V_ROUBADO && !puxou, "Coleira em outro lado: o Gatuno rouba sem pagar (%d)", d.est[1][0]);
        limpa();                                   // o Caridoso com 3 tambem paga
        joga_ad(1, 0, 4);
        joga(0, D_CARIDOSO, 3);
        d = fim();
        puxou = false;
        for (int i = 0; i < n_ev; i++) puxou |= ev_tipo_ad(i, AD_COLEIRA) && ev[i].alvo_j == 0;
        CONFERE(d.est[1][0] == V_ROUBADO && puxou, "Coleira: o Caridoso rouba e paga (%d)", d.est[1][0]);
        // E anular: o Laser com 5 anula o ultimo valido do oponente - a Coleira cobra 4.
        J[1].col[0] = (peca_t){ .tipo = D_D6 };
        limpa();
        joga_ad(1, 0, 4);
        joga(0, D_D2, 1); joga(0, D_LASER, 5);
        d = fim();
        base0 = d.total[0];
        ad_cola(&J[1].col[0], 4, AD_COLEIRA);
        limpa();
        joga_ad(1, 0, 4);
        joga(0, D_D2, 1); joga(0, D_LASER, 5);
        d = fim();
        puxou = false;
        for (int i = 0; i < n_ev; i++) puxou |= ev_tipo_ad(i, AD_COLEIRA) && ev[i].alvo_j == 0 && ev[i].valor == COLEIRA_PERDE;
        CONFERE(d.est[1][0] == V_ANULADO && puxou && d.total[0] == base0 - COLEIRA_PERDE,
                "Coleira: o Laser anula (%d) e perde 4 (%d, sem ela %d)", d.est[1][0], d.total[0], base0);
        // ---- Tiquete de Metro: com 4 dados validos na sequencia, +5 ----
        J[0].col[5] = (peca_t){ .tipo = D_D8 };
        ad_cola(&J[0].col[5], 5, AD_TIQUETE);
        limpa();
        joga(0, D_D4, 1); joga(0, D_D6, 2); joga(0, D_D6, 3); joga_ad(0, 5, 5);
        joga(1, D_D4, 3);
        d = fim();
        CONFERE(d.total[0] == 1 + 2 + 3 + 5 + TIQUETE_PONTOS, "Tiquete com 4 validos: esperava 16, deu %d", d.total[0]);
        limpa();
        joga(0, D_D4, 1); joga(0, D_D6, 2); joga_ad(0, 5, 5);
        joga(1, D_D4, 3);
        d = fim();
        CONFERE(d.total[0] == 1 + 2 + 5, "Tiquete com 3 validos: nada, deu %d", d.total[0]);
        J[1].col[0] = c1; J[0].col[5] = c0;
    }

    // ---- Espelho: vira sempre o maior do rival ---------------------------
    limpa();
    primeiro = 1;
    joga(1, D_D8, 7);
    joga(1, D_D4, 1);                  // cai: sobra... nada, os dois caem
    joga(1, D_D12, 9);
    joga(0, D_ESPELHO, 2);
    CONFERE(F[0].valor[0] == 9, "Espelho do segundo devia virar o 9 do rival, virou %d", F[0].valor[0]);
    limpa();
    primeiro = 1;
    joga(1, D_D2, 1);
    joga(0, D_ESPELHO, 2);
    CONFERE(F[0].valor[0] == 1, "Espelho vira sempre o maior do rival, ate menor: devia ser 1, e %d", F[0].valor[0]);
    // Quem abre: o Espelho espera, nao cai, e vira no fim.
    limpa();
    primeiro = 0;
    joga(0, D_D6, 5);
    joga(0, D_ESPELHO, 1);
    CONFERE(F[0].est[1] == V_VALIDO && F[0].espera[1], "Espelho de quem abre devia esperar valendo");
    joga(1, D_D6, 3);
    joga(1, D_D12, 11);
    {
        desfecho_t pv;
        calcula_desfecho(&pv, false);
        CONFERE(pv.total[0] == 5 + 11, "previa com Espelho esperando: esperava 16, deu %d", pv.total[0]);
        CONFERE(F[0].valor[1] == 1 && F[0].espera[1], "a previa nao devia mexer no Espelho");
    }
    d = fim();
    CONFERE(d.total[0] == 16 && F[0].valor[1] == 11 && !F[0].espera[1],
            "Espelho no fim: total %d, valor %d", d.total[0], F[0].valor[1]);
    bool viu_esp = false;
    for (int i = 0; i < n_ev; i++) viu_esp |= ev[i].tipo == EV_ESPELHO;
    CONFERE(viu_esp, "Espelho no fim: faltou o evento");

    // ---- Espelho esperando: so no fim, ja virado, a queda vale -----------
    // 2 -> 3 -> Espelho 1 (espera). Se virar 2, cai com o 3; se virar 5, fica.
    for (int caso = 0; caso < 2; caso++) {
        limpa();
        primeiro = 0;
        joga(0, D_D4, 2);
        joga(0, D_D4, 3);
        joga(0, D_ESPELHO, 1);
        CONFERE(F[0].est[1] == V_VALIDO && F[0].est[2] == V_VALIDO, "Espelho esperando nao anula nem e anulado");
        joga(1, D_D8, caso == 0 ? 2 : 5);
        desfecho_t pv;
        calcula_desfecho(&pv, false);
        CONFERE(F[0].espera[2] && F[0].valor[2] == 1, "a previa nao devia mexer na mesa");
        d = fim();
        if (caso == 0)
            CONFERE(d.est[0][1] == V_ANULADO && d.est[0][2] == V_ANULADO && d.total[0] == 2,
                    "Espelho vira 2: 3 e Espelho caem, fica 2 (deu %d)", d.total[0]);
        else
            CONFERE(d.est[0][1] == V_VALIDO && d.est[0][2] == V_VALIDO && d.total[0] == 10,
                    "Espelho vira 5: nada cai, 2+3+5 (deu %d)", d.total[0]);
        CONFERE(pv.total[0] == d.total[0], "Espelho: previa %d, desfecho %d", pv.total[0], d.total[0]);
    }

    // ---- Premio: quem ganha no correr tambem escolhe; no fim, nao ha ------
    for (int j = 0; j < 2; j++) colecao_inicial(&J[j]);
    J[0].fichas = J[1].fichas = 80;
    rodada = 3;
    aposta_zera(80, 80);
    executa(OP_APOSTAR10);
    executa(OP_CORRER);                // B corre: A leva o pote
    segue_do_resultado();
    CONFERE(fase == F_PREMIO && vez == 0, "quem leva no correr devia escolher premio (fase %d vez %d)", fase, vez);
    rodada = MAX_RODADAS;
    venc_mao = 1;
    J[0].fichas = J[1].fichas = 80;
    fase = F_RESULTADO;
    segue_do_resultado();
    CONFERE(fase == F_FIM, "ultima rodada: sem premio, a partida acaba (fase %d)", fase);
    rodada = 5;
    venc_mao = 0;
    J[0].fichas = 150; J[1].fichas = 3;
    fase = F_RESULTADO;
    segue_do_resultado();
    CONFERE(fase == F_FIM && venc_partida == 0, "rival sem fichas: sem premio, acaba (fase %d)", fase);

    // ---- Premio com adesivos (2 jogadores): 20% por cartao, da raridade da rodada ----
    {
        int modo0 = modo, cpu0 = cpu;
        modo = M_DOIS; cpu = 0;
        for (int j = 0; j < 2; j++) colecao_inicial(&J[j]);
        J[0].fichas = J[1].fichas = 80;
        static const int RODS[3] = { 3, 8, 13 };
        for (int r = 0; r < 3; r++) {
            rodada = RODS[r];
            int cartoes = 0, ads = 0;
            bool fora = false, dourado = false, repetido = false, ordem = true;
            for (int n = 0; n < 3000; n++) {
                abre_premio(0);
                for (int i = 0; i < 3; i++) {
                    cartoes++;
                    if (i && rar_oferta(i) < rar_oferta(i - 1)) ordem = false;
                    int a = oferta_ad[i];
                    if (!a) continue;
                    ads++;
                    fora |= !raridade_da_rodada(RAR_ADESIVO[a], rodada);
                    dourado |= a == AD_DOURADO;
                    for (int k = 0; k < i; k++) repetido |= oferta_ad[k] == a;
                }
            }
            float pct = 100.0f * ads / cartoes;
            CONFERE(pct > 18 && pct < 22 && !fora && !dourado && !repetido && ordem,
                    "premio da rodada %d: %.1f%% adesivos (fora da raridade %d, Dourado %d, repetido %d, ordem %d)",
                    rodada, pct, fora, dourado, repetido, ordem);
        }
        int sem = 0;
        rodada = 3;
        cpu = 1;                                  // a maquina: so dados
        for (int n = 0; n < 500; n++) { abre_premio(0); for (int i = 0; i < 3; i++) sem += oferta_ad[i] != 0; }
        cpu = 0; modo = M_ONLINE;                 // o online: so dados
        for (int n = 0; n < 500; n++) { abre_premio(0); for (int i = 0; i < 3; i++) sem += oferta_ad[i] != 0; }
        CONFERE(sem == 0, "adesivo no premio da maquina ou do online: %d", sem);
        // Levar o adesivo: o dado, o lado, e a partida segue para a proxima rodada.
        modo = M_DOIS;
        int c = -1;
        for (int n = 0; n < 200 && c < 0; n++) {
            abre_premio(0);
            for (int i = 0; i < 3 && c < 0; i++) if (oferta_ad[i]) c = i;
        }
        t_slot = -1;
        int a = oferta_ad[c];
        cursor = c;
        trata_tecla(KEY_ENTER);
        CONFERE(premio_colando() && lj_colando == 1, "premio: levar o adesivo abre a escolha do dado");
        trata_tecla(KEY_BKSP);                    // volta aos cartoes, no do adesivo
        CONFERE(!premio_colando() && fase == F_PREMIO && cursor == c, "premio: voltar da escolha do dado");
        trata_tecla(KEY_ENTER);
        cursor = 1;
        trata_tecla(KEY_ENTER);
        CONFERE(lj_colando == 2, "premio: escolheu o dado, agora o lado");
        int lado = ad_lado_min(J[0].col[1].tipo) + cursor, rod = rodada;
        trata_tecla(KEY_ENTER);
        for (int q = 0; q < 200 && premio_colando(); q++) cola_passo(1 / 60.0f);
        CONFERE(ad_no_lado(&J[0].col[1], lado) == a && ad_quantos(&J[0].col[1]) == 1 && !premio_colando()
                && fase != F_PREMIO && rodada == rod + 1,
                "premio: o %s no lado %d do dado 1 (%d), e a rodada seguinte (fase %d, rodada %d)",
                ADESIVO[a].nome, lado, ad_no_lado(&J[0].col[1], lado), fase, rodada);
        modo = modo0; cpu = cpu0;
    }

    // ---- IA: o Dobro nunca vai por ultimo na sequencia -------------------
    {
        static const int T[7] = { D_DOBRO, D_D6, D_D8, D_D4, D_D2, D_D12, D_D20 };
        for (int j = 0; j < 2; j++) colecao_inicial(&J[j]);
        J[0].n_col = 0;
        for (int i = 0; i < 7; i++) {
            J[0].col[i] = (peca_t){ .tipo = (uint8_t)T[i], .fixo = 0 };
            J[0].onde[i] = NA_MAO;
            J[0].mao[i] = (int8_t)i;
            J[0].n_col++;
        }
        J[0].n_mao = 7;
        memset(F, 0, sizeof F);
        primeiro = vez = 0;
        rodada = 2;
        ia_esforco = 0;
        for (int niv = 1; niv <= 2; niv++) {
            ia_nivel = niv;
            plano_rodada = -1;
            ia_planeja();
            CONFERE(plano_n >= 2 && J[0].col[J[0].mao[plano[plano_n - 1]]].tipo != D_DOBRO,
                    "IA nivel %d pos o Dobro por ultimo", niv);
        }
        peca_t mao[7];
        for (int i = 0; i < 7; i++) mao[i] = J[0].col[i];
        mao[5].tipo = D_D2; mao[6].tipo = D_D2;          // o Dobro entre os de maior media
        int ordem[N_FILA], q = fila_simples(mao, 7, ordem);
        CONFERE(q >= 2 && mao[ordem[q - 1]].tipo != D_DOBRO, "IA facil pos o Dobro por ultimo");
        ia_esforco = 1;
        ia_nivel = 2;
    }

    // ---- IA: dois dados do mesmo tipo, um com adesivo -------------------
    // A IA nao repete filas com os mesmos dados na mesma ordem, mas um d6
    // com adesivo nao e um d6 liso: atras de quatro d6 lisos na mao, o d6
    // com Raspadinha em todos os lados (+10 valendo) tem de entrar na fila.
    // Antes, a fila era reconhecida so pelo tipo e pelo numero guardado, e
    // o quinto d6 nunca era nem testado.
    {
        static const int T[7] = { D_D6, D_D6, D_D6, D_D6, D_D6, D_D4, D_D4 };
        for (int j = 0; j < 2; j++) colecao_inicial(&J[j]);
        J[0].n_col = 0;
        for (int i = 0; i < 7; i++) {
            J[0].col[i] = (peca_t){ .tipo = (uint8_t)T[i] };
            J[0].onde[i] = NA_MAO;
            J[0].mao[i] = (int8_t)i;
            J[0].n_col++;
        }
        for (int l = 1; l <= 6; l++) ad_cola(&J[0].col[4], l, AD_RASPADINHA);
        J[0].n_mao = 7;
        memset(F, 0, sizeof F);
        primeiro = vez = 0;
        rodada = 2;
        ia_esforco = 0;
        for (int niv = 1; niv <= 2; niv++) {
            ia_nivel = niv;
            plano_rodada = -1;
            ia_planeja();
            bool tem = false;
            for (int k = 0; k < plano_n; k++) tem |= plano[k] == 4;
            CONFERE(tem, "IA nivel %d deixou de fora o d6 com Raspadinha, atras de quatro d6 lisos (fila de %d)", niv, plano_n);
        }
        ia_esforco = 1;
        ia_nivel = 2;
    }

    // ---- IA: a media da Tela em Branco e do Bumerangue --------------------
    // A Tela em Branco pontua 0 no lado sem adesivo: vazia, nao vale um d6 (e
    // o nivel facil nao a poe no lugar de um). O Bumerangue rola de novo o 1
    // e o 2: em media 25/6, mais que um d6.
    {
        peca_t t = { .tipo = D_TELA };
        CONFERE(media(t) == 0, "media da Tela vazia: %.2f", media(t));
        ad_cola(&t, 6, AD_CONFETE);
        ad_cola(&t, 3, AD_REMENDO);
        CONFERE(fabsf(media(t) - 11.0f / 6) < 0.001f, "media da Tela com o 6 e o 3 (Remendo, 5): %.3f", media(t));
        peca_t b = { .tipo = D_BUMERANGUE };
        CONFERE(fabsf(media(b) - 25.0f / 6) < 0.001f, "media do Bumerangue: %.3f", media(b));
        peca_t mao[5] = { { .tipo = D_TELA }, { .tipo = D_D6 }, { .tipo = D_D6 }, { .tipo = D_D6 }, { .tipo = D_D6 } };
        int ordem[N_FILA], q = fila_simples(mao, 5, ordem);
        bool tela = false;
        for (int k = 0; k < q; k++) tela |= ordem[k] == 0;
        CONFERE(q == 4 && !tela, "IA facil pos a Tela em Branco vazia no lugar de um d6");
    }

    // ---- IA: quem precisa de um dado antes nao abre a fila -----------------
    // A Sentinela protege o dado de antes e o Par empata com ele: abrindo a
    // fila, o poder nao age. No empate de media com um d4 comum, a IA facil
    // punha o dado de poder na frente. O Puxa-fila so age abrindo.
    {
        static const int QUEM[2] = { D_SENTINELA, D_PAR };
        for (int w = 0; w < 2; w++) {
            peca_t mao[4] = { { .tipo = (uint8_t)QUEM[w] }, { .tipo = D_D4 }, { .tipo = D_D6 }, { .tipo = D_D8 } };
            int ordem[N_FILA], q = fila_simples(mao, 4, ordem);
            CONFERE(q >= 2 && ordem[0] != 0, "IA facil abriu a fila com %s", TIPO[QUEM[w]].nome);
        }
        peca_t mao[4] = { { .tipo = D_D6 }, { .tipo = D_D8 }, { .tipo = D_CHECKPOINT }, { .tipo = D_D4 } };
        int ordem[N_FILA], q = fila_simples(mao, 4, ordem);
        CONFERE(q >= 1 && ordem[0] == 2, "IA facil nao abriu a fila com o Checkpoint");
        // A IA que imagina jogadas, nos dois niveis: nem pensa em abrir com eles.
        for (int w = 0; w < 2; w++)
            for (int niv = 1; niv <= 2; niv++) {
                static const int T[6] = { D_D4, D_D4, D_D6, D_D6, D_D8, D_D4 };
                colecao_inicial(&J[0]);
                J[0].n_col = 0;
                for (int i = 0; i < 6; i++) {
                    J[0].col[i] = (peca_t){ .tipo = (uint8_t)(i == 0 ? QUEM[w] : T[i]) };
                    J[0].onde[i] = NA_MAO;
                    J[0].mao[i] = (int8_t)i;
                    J[0].n_col++;
                }
                J[0].n_mao = 6;
                limpa();
                rodada = 3;
                primeiro = 0;
                vez = 0;
                ia_nivel = niv;
                ia_esforco = 0;
                plano_rodada = -1;
                ia_planeja();
                CONFERE(plano_n >= 1 && J[0].mao[plano[0]] != 0, "IA nivel %d abriu a fila com %s", niv, TIPO[QUEM[w]].nome);
            }
        limpa();
        ia_esforco = 1;
        ia_nivel = 2;
    }

    // ---- IA facil: cada poder no lugar em que age --------------------------
    // Medido jogando as 24 ordens de cada mao (lugar_ia, em ia.inc): a ordem
    // pela media punha estes dados num lugar pior. A mao: o dado de poder com
    // um d6, um d8 e um d4; o lugar dele na fila de quatro.
    {
        static const struct { int tipo, lugar; const char *por; } LUGAR[] = {
            { D_VIUVA, 0, "sozinha valendo dobra: abrindo, da para parar nela" },
            { D_SANGUESSUGA, 0, "anula o seu dado de antes: abrindo, nao ha" },
            { D_DOBRO, 0, "abrindo, vale sempre e dobra o seguinte" },
            { D_GARIMPEIRO, 0, "abrindo, vale sempre" },
            { D_CHECKPOINT, 0, "pontua por quem vem depois dele" },
            { D_PISCA, 0, "aceso, dobra so no fim: na sequencia e um d4" },
            { D_DIGITAL, 1, "sempre vale: logo depois do primeiro, ele joga" },
            { D_MARTIR, 1, "quer cair: logo depois do primeiro" },
            { D_BERSERKER, 2, "na ponta, o vizinho do oponente pode faltar" },
            { D_ESTILINGUE, 2, "com 1, o seguinte tira o maximo: antes do maior" },
            { D_TUDO_NADA, 3, "arriscado: por ultimo, da para parar antes" },
            { D_EGOISTA, 3, "arriscado: por ultimo, da para parar antes" },
            { D_SORTE_REVES, 3, "arriscado: por ultimo, da para parar antes" },
            { D_OCULTO, 3, "fica fora da sequencia ate o fim" },
            { D_ESTRELA, 3, "so age por ultima" },
        };
        for (unsigned i = 0; i < sizeof LUGAR / sizeof LUGAR[0]; i++) {
            peca_t mao[4] = { { .tipo = D_D6 }, { .tipo = (uint8_t)LUGAR[i].tipo }, { .tipo = D_D8 }, { .tipo = D_D4 } };
            int ordem[N_FILA], q = fila_simples(mao, 4, ordem), lugar = -1;
            for (int k = 0; k < q; k++) if (ordem[k] == 1) lugar = k;
            CONFERE(q == 4 && lugar == LUGAR[i].lugar, "IA facil: %s devia ir em %d lugar, foi em %d (%s)",
                    TIPO[LUGAR[i].tipo].nome, LUGAR[i].lugar + 1, lugar + 1, LUGAR[i].por);
        }
        // O Puxa-fila nao abre so por ser ele: os quatro valendo e raro, e o
        // d8 na frente sobe a barra dos outros. Vai pela media, como um d8.
        peca_t pf[4] = { { .tipo = D_D6 }, { .tipo = D_D8 }, { .tipo = D_PUXA_FILA }, { .tipo = D_D4 } };
        int ordem[N_FILA], q = fila_simples(pf, 4, ordem);
        CONFERE(q == 4 && ordem[0] != 2, "IA facil abriu a fila com o Puxa-fila");
        // A Gelatina quica abaixo do de antes: abrindo, nao ha de antes.
        peca_t ge[4] = { { .tipo = D_GELATINA }, { .tipo = D_D4 }, { .tipo = D_D6 }, { .tipo = D_D8 } };
        q = fila_simples(ge, 4, ordem);
        CONFERE(q == 4 && ordem[0] != 0, "IA facil abriu a fila com a Gelatina");
        // O Maldito fica onde estava: abrindo (medido, e o melhor lugar dele).
        peca_t ma[4] = { { .tipo = D_D6 }, { .tipo = D_MALDICAO }, { .tipo = D_D8 }, { .tipo = D_D4 } };
        q = fila_simples(ma, 4, ordem);
        CONFERE(q == 4 && ordem[0] == 1, "IA facil: o Maldito devia abrir a fila");
    }

    // ---- IA: o Chiclete que ainda vai grudar ------------------------------
    // Quem joga depois responde a aposta antes da vez: a IA pesa a fila ja com
    // o grudado na frente, sem mexer na mesa, e na vez de verdade monta a fila
    // com ele no primeiro lugar - sem tentar tira-lo (o que travaria a vez).
    {
        static const int T[7] = { D_D6, D_D8, D_D4, D_D6, D_D12, D_D20, D_D8 };
        for (int j = 0; j < 2; j++) colecao_inicial(&J[j]);
        J[0].n_col = 0;
        for (int i = 0; i < 7; i++) {
            J[0].col[i] = (peca_t){ .tipo = (uint8_t)T[i] };
            J[0].onde[i] = NA_MAO;
            J[0].mao[i] = (int8_t)i;
            J[0].n_col++;
        }
        J[0].n_mao = 7;
        rodada = 2;
        ia_esforco = 0;
        for (int niv = 0; niv <= 2; niv++) {
            limpa();
            primeiro = 1;
            joga(1, D_D6, 4);                            // quem abriu ja jogou
            vez = 0;
            ia_nivel = niv;
            int g = 4;                                   // o que grudou: um que a IA poria no meio da fila
            if (niv) { plano_rodada = -1; ia_planeja(); if (plano_n >= 2) g = plano[1]; }
            J[0].col[g].chiclete = 1; chic_valor[0] = 2; chic_lado[0] = 2;   // grudou com o 2
            plano_rodada = -1;
            float p = niv ? ia_chance() : 0.5f;
            CONFERE(p >= 0 && p <= 1 && F[0].n == 0 && !F[0].grudado && J[0].col[g].chiclete,
                    "IA nivel %d: pesar a aposta nao gruda o Chiclete", niv);
            gruda_chiclete(0);
            int voltas = 0, i;
            while (voltas < 10 && (i = niv ? ia_proximo_da_fila() : facil_proximo_da_fila()) >= 0) { poe_na_fila(i); voltas++; }
            bool rep = false;
            for (int a = 0; a < F[0].n; a++)
                for (int b = a + 1; b < F[0].n; b++) rep |= F[0].idx[a] == F[0].idx[b];
            CONFERE(voltas < 10 && !rep && F[0].grudado && F[0].idx[0] == g && F[0].n >= 2 && F[0].n <= max_fila(0),
                    "IA nivel %d: o grudado abre a fila e o resto entra (fila de %d, %d voltas)", niv, F[0].n, voltas);
            J[0].col[g].chiclete = 0;
        }
        limpa();
        ia_esforco = 1;
        ia_nivel = 2;
    }

    // ---- IA: nao troca empate certo por derrota certa --------------------
    // O rival abriu e fez 6. A IA tem um 6 valendo e o proximo e um Quebrado
    // com 1 gravado: lancar anula o 6 e o 1. Parar empata.
    limpa();
    primeiro = 1;
    joga(1, D_D6, 6);
    joga(0, D_D6, 6);
    F[0].tipo[1] = D_QUEBRADO; F[0].fixo[1] = 1; F[0].n = 2;
    vez = 0;
    CONFERE(!ia_continua(), "IA: com empate na mao, nao devia lancar o Quebrado 1");
    // Perdendo, lanca: parar perde com certeza.
    limpa();
    primeiro = 1;
    joga(1, D_D6, 6);
    joga(0, D_D4, 2);
    F[0].tipo[1] = D_D8; F[0].n = 2;
    vez = 0;
    CONFERE(ia_continua(), "IA: perdendo, devia lancar mais um");
    // Vencendo, para.
    limpa();
    primeiro = 1;
    joga(1, D_D6, 3);
    joga(0, D_D6, 5);
    F[0].tipo[1] = D_D6; F[0].n = 2;
    vez = 0;
    CONFERE(!ia_continua(), "IA: vencendo, devia parar");
    // Pensar nao mexe na mesa nem no sorteio da partida.
    uint32_t sem_antes = semente;
    fila_t f_antes[2];
    memcpy(f_antes, F, sizeof F);
    (void)ia_continua();
    CONFERE(semente == sem_antes, "IA: pensar mexeu no sorteio da partida");
    CONFERE(!memcmp(f_antes, F, sizeof F), "IA: pensar mexeu na mesa");

    // Hora da verdade: o ultimo dado da rodada e decisivo quando a face muda
    // quem leva o pote. Quem joga primeiro, um dado do meio da fila, um jogo
    // ja decidido ou quase certo nao contam. Imaginar as faces nao mexe na
    // mesa nem no sorteio da partida.
    modo = M_UM; rodada = 3; pote = 20; J[0].fichas = J[1].fichas = 50;
    limpa();
    primeiro = 1;
    joga(1, D_D6, 3); joga(1, D_D8, 5); joga(1, D_D8, 6);         // ele: 14
    joga(0, D_D4, 4); joga(0, D_D6, 5);                            // voce: 9; o 6 vence, o 5 empata
    F[0].tipo[2] = D_D6; F[0].n = 3;
    sem_antes = semente;
    memcpy(f_antes, F, sizeof F);
    CONFERE(dado_decisivo(0, 2) == 1, "Hora: o D6 que vence com 6 devia decidir a rodada");
    CONFERE(semente == sem_antes, "Hora: imaginar as faces mexeu no sorteio da partida");
    CONFERE(!memcmp(f_antes, F, sizeof F), "Hora: imaginar as faces mexeu na mesa");
    CONFERE(dado_decisivo(1, 2) == 0, "Hora: quem joga primeiro nao decide a rodada");
    rodada = MAX_RODADAS;                                          // a ultima: decide a partida
    CONFERE(dado_decisivo(0, 2) == 2, "Hora: na ultima rodada devia decidir a partida");
    rodada = 3;
    F[0].tipo[3] = D_D6; F[0].n = 4;
    CONFERE(dado_decisivo(0, 2) == 0, "Hora: um dado do meio da fila nao e o ultimo");
    limpa();
    primeiro = 1;
    joga(1, D_D6, 4); joga(1, D_D6, 5);                            // ele: 9
    joga(0, D_D8, 6); joga(0, D_D12, 7); joga(0, D_D8, 7);        // voce: 20
    F[0].tipo[3] = D_D6; F[0].n = 4;
    CONFERE(dado_decisivo(0, 3) == 0, "Hora: com 20 contra 9 nao ha o que decidir");
    limpa();
    primeiro = 1;
    joga(1, D_D12, 9); joga(1, D_D12, 9); joga(1, D_D12, 10);     // ele: 28
    joga(0, D_D4, 4); joga(0, D_D6, 5);                            // voce: 9; so o 20 vence
    F[0].tipo[2] = D_D20; F[0].n = 3;
    CONFERE(dado_decisivo(0, 2) == 0, "Hora: 1 chance em 20 nao devia prender a mesa");

    // ---- Combinacoes perigosas: Dupla Face, Carimbo, Moldura, Tela, Xerox,
    // Saideira, Espelho e Coringa contra o Universo, e os que nao tinham teste
    // (Moldura, Xerox, Bussola, Mosaico, Pote Gordo) ---------------------------
    {
        jogador_t g0 = J[0], g1 = J[1];
        int modo0 = modo, rodada0 = rodada;
        uint64_t am0 = amul[0];
        desfecho_t d;
        for (int q = 0; q < 2; q++) {
            J[q].n_col = 8;
            for (int i = 0; i < 8; i++) { J[q].col[i] = (peca_t){ .tipo = D_D6 }; J[q].onde[i] = NA_BOLSA; }
        }
        // A Moldura no 4: o Confete do 3 e o do 5 agem tambem (+8).
        ad_cola(&J[0].col[3], 4, AD_MOLDURA); ad_cola(&J[0].col[3], 3, AD_CONFETE); ad_cola(&J[0].col[3], 5, AD_CONFETE);
        limpa(); joga_ad(0, 3, 4); d = fim();
        CONFERE(d.total[0] == 4 + 8, "Moldura: os dois Confetes vizinhos (%d)", d.total[0]);
        // Carimbada (o dado de antes tirou o Carimbo): cada vizinho age duas vezes (+16).
        ad_cola(&J[0].col[2], 2, AD_CARIMBO);
        limpa(); joga_ad(0, 2, 2); joga_ad(0, 3, 4); d = fim();
        CONFERE(d.total[0] == 2 + 4 + 16, "Moldura carimbada: os Confetes duas vezes (%d)", d.total[0]);
        // Nao emoldura o Patinho Feio nem outra Moldura: so o Patinho de fora (+2).
        J[0].col[3] = (peca_t){ .tipo = D_D6 };
        ad_cola(&J[0].col[3], 4, AD_MOLDURA); ad_cola(&J[0].col[3], 3, AD_PATINHO); ad_cola(&J[0].col[3], 5, AD_MOLDURA);
        limpa(); joga_ad(0, 3, 4); d = fim();
        CONFERE(d.total[0] == 4 + PATINHO_PONTOS, "Moldura com Patinho e outra Moldura: so o Patinho de fora (%d)", d.total[0]);
        // A Dupla Face com outra Dupla Face embaixo: nada age, e nada trava.
        J[0].col[3] = (peca_t){ .tipo = D_D6 };
        ad_cola(&J[0].col[3], 1, AD_DUPLA); ad_cola(&J[0].col[3], 6, AD_DUPLA);
        limpa(); joga_ad(0, 3, 1); d = fim();
        CONFERE(d.total[0] == 1, "Dupla Face sobre Dupla Face: nada (%d)", d.total[0]);
        // A Tela em Branco caindo na Dupla Face: o Confete de baixo age duas vezes.
        J[0].col[3] = (peca_t){ .tipo = D_TELA };
        ad_cola(&J[0].col[3], 1, AD_DUPLA); ad_cola(&J[0].col[3], 6, AD_CONFETE);
        limpa(); joga_ad(0, 3, 1); d = fim();
        CONFERE(d.total[0] == 1 + 8, "Tela com Dupla Face: o Confete de baixo duas vezes (%d)", d.total[0]);
        // A Raspadinha que age pela Dupla Face ou pela Moldura: paga e sai ela,
        // nao o adesivo de cima (antes saia a Dupla Face, ou a Moldura, e a
        // Raspadinha ficava para sempre).
        J[0].col[3] = (peca_t){ .tipo = D_D6 };
        ad_cola(&J[0].col[3], 1, AD_DUPLA); ad_cola(&J[0].col[3], 6, AD_RASPADINHA);
        limpa(); joga_ad(0, 3, 1); d = fim();
        adesivos_ficam(0, &d);
        CONFERE(d.total[0] == 1 + 10 && ad_no_lado(&J[0].col[3], 6) == AD_NADA && ad_no_lado(&J[0].col[3], 1) == AD_DUPLA,
                "Raspadinha pela Dupla Face: paga e sai ela (%d; 1: %d, 6: %d)", d.total[0],
                ad_no_lado(&J[0].col[3], 1), ad_no_lado(&J[0].col[3], 6));
        J[0].col[3] = (peca_t){ .tipo = D_D6 };
        ad_cola(&J[0].col[3], 4, AD_MOLDURA); ad_cola(&J[0].col[3], 5, AD_RASPADINHA);
        limpa(); joga_ad(0, 3, 4); d = fim();
        adesivos_ficam(0, &d);
        CONFERE(d.total[0] == 4 + 10 && ad_no_lado(&J[0].col[3], 5) == AD_NADA && ad_no_lado(&J[0].col[3], 4) == AD_MOLDURA,
                "Raspadinha pela Moldura: paga e sai ela (%d; 4: %d, 5: %d)", d.total[0],
                ad_no_lado(&J[0].col[3], 4), ad_no_lado(&J[0].col[3], 5));
        // Carimbada, paga duas vezes e sai uma.
        J[0].col[3] = (peca_t){ .tipo = D_D6 };
        ad_cola(&J[0].col[3], 6, AD_RASPADINHA);
        limpa(); joga_ad(0, 2, 2); joga_ad(0, 3, 6); d = fim();
        adesivos_ficam(0, &d);
        CONFERE(d.total[0] == 2 + 6 + 20 && ad_no_lado(&J[0].col[3], 6) == AD_NADA, "Raspadinha carimbada: +20 e sai (%d)", d.total[0]);
        // O Xerox copia o adesivo do lado oposto num lado livre de outro dado
        // seu; com outro Xerox embaixo, ou nada embaixo, nao copia.
        for (int i = 0; i < 8; i++) J[0].col[i] = (peca_t){ .tipo = D_D6 };
        ad_cola(&J[0].col[0], 1, AD_XEROX); ad_cola(&J[0].col[0], 6, AD_CONFETE);
        limpa(); joga_ad(0, 0, 1);
        pouso_ad_t o[2] = { 0 };
        int n = adesivos_no_pouso(0, 0, o, 2), conf = 0;
        for (int i = 0; i < J[0].n_col; i++) conf += ad_conta(&J[0].col[i], AD_CONFETE);
        CONFERE(n == 1 && conf == 2 && o[0].i != 0, "Xerox: copia o Confete em outro dado (%d, %d)", n, conf);
        ad_cola(&J[0].col[0], 6, AD_XEROX);
        limpa(); joga_ad(0, 0, 1);
        CONFERE(adesivos_no_pouso(0, 0, o, 2) == 0, "Xerox sobre Xerox: nada");
        ad_cola(&J[0].col[0], 6, AD_NADA);
        limpa(); joga_ad(0, 0, 1);
        CONFERE(adesivos_no_pouso(0, 0, o, 2) == 0, "Xerox sem nada embaixo: nada");
        // Pela Dupla Face (caiu na Dupla, o Xerox embaixo), o Xerox age como
        // se estivesse para cima: copia o que esta do outro lado dele - a
        // propria Dupla Face. (Antes olhava o lado de baixo, ele mesmo, e nao
        // copiava nada.)
        for (int i = 0; i < 8; i++) J[0].col[i] = (peca_t){ .tipo = D_D6 };
        ad_cola(&J[0].col[0], 1, AD_DUPLA); ad_cola(&J[0].col[0], 6, AD_XEROX);
        limpa(); joga_ad(0, 0, 1);
        n = adesivos_no_pouso(0, 0, o, 2);
        int duplas = 0;
        for (int i = 0; i < J[0].n_col; i++) duplas += ad_conta(&J[0].col[i], AD_DUPLA);
        CONFERE(n == 1 && duplas == 2 && o[0].i != 0, "Xerox pela Dupla Face: copia a Dupla Face (%d, %d)", n, duplas);
        // ---- A Moldura faz agir no pouso os adesivos de pouso dos lados
        // vizinhos (Massinha, Barro, Chiclete, Xerox, o germe do Infectado), como
        // se o lado deles tivesse saido; e cada Remendo vizinho soma 2 ao numero
        // do lado dela. Os outros do lance, a Dupla Face, o Carimbo, nao.
        {
            pouso_ad_t m[4] = { 0 };
            int nm, menor, lado, antes, x;
#define MOLDURA_D6(i) (J[0].col[i] = (peca_t){ .tipo = D_D6 }, ad_cola(&J[0].col[i], 4, AD_MOLDURA))
            // A Massinha no 5: o lado mais baixo livre (o 1) ganha o Remendo.
            for (int i = 0; i < 8; i++) { J[0].col[i] = (peca_t){ .tipo = D_D6 }; J[1].col[i] = (peca_t){ .tipo = D_D6 }; }
            MOLDURA_D6(0); ad_cola(&J[0].col[0], 5, AD_MASSINHA);
            limpa(); joga_ad(0, 0, 4);
            nm = adesivos_no_pouso(0, 0, m, 4);
            CONFERE(nm == 1 && m[0].ad == AD_MASSINHA && m[0].viz == 5 && m[0].i == 0 && m[0].lados == 1u << 1
                    && ad_no_lado(&J[0].col[0], 1) == AD_REMENDO, "Moldura: a Massinha vizinha molda no pouso (%d)", nm);
            d = fim();
            CONFERE(d.total[0] == 4, "Moldura com Massinha: no fim, nada mais (%d)", d.total[0]);
            // O lance de verdade: a mesa mostra, com o lado vizinho de onde veio.
            MOLDURA_D6(0); ad_cola(&J[0].col[0], 5, AD_MASSINHA);
            limpa(); n_pouso = 0; joga_ad(0, 0, 4);
            adesivos_pousou(0, 0);
            CONFERE(n_pouso == 1 && pouso_q[0].ad == AD_MASSINHA && pouso_q[0].viz == 5 && pouso_q[0].k == 0,
                    "Moldura com Massinha no lance: a mesa mostra (%d)", n_pouso);
            n_pouso = 0;
            CONFERE(fabsf(ia_futuro(0) - 0.5f) < 0.001f, "IA: a Moldura com a Massinha vizinha vale o Remendo que vem (%.2f)", (double)ia_futuro(0));
            // O lado vizinho da Moldura de cima esta em jogo: o Remendo novo nao
            // cai nele (mudaria o numero que o dado ja tirou). Moldura no 2,
            // Massinha no 3: o 1 esta livre, mas o Remendo vai no 4.
            J[0].col[0] = (peca_t){ .tipo = D_D6 };
            ad_cola(&J[0].col[0], 2, AD_MOLDURA); ad_cola(&J[0].col[0], 3, AD_MASSINHA);
            limpa(); joga_ad(0, 0, 2);
            nm = adesivos_no_pouso(0, 0, m, 4);
            CONFERE(nm == 1 && m[0].lados == 1u << 4 && !ad_no_lado(&J[0].col[0], 1) && remenda(&J[0].col[0], 2) == 2,
                    "Moldura com Massinha: o Remendo novo nao cai no lado vizinho dela (%d, lados %x)", nm, (unsigned)m[0].lados);
            // Carimbada (o dado de antes tirou o Carimbo): a Massinha vizinha molda duas vezes.
            MOLDURA_D6(0); ad_cola(&J[0].col[0], 5, AD_MASSINHA);
            ad_cola(&J[0].col[2], 2, AD_CARIMBO);
            limpa(); joga_ad(0, 2, 2); joga_ad(0, 0, 4);
            nm = adesivos_no_pouso(0, 1, m, 4);
            CONFERE(nm == 2 && ad_no_lado(&J[0].col[0], 1) == AD_REMENDO && ad_no_lado(&J[0].col[0], 2) == AD_REMENDO && m[1].viz == 5,
                    "Moldura carimbada: a Massinha vizinha duas vezes (%d)", nm);
            // Carimbada com dois vizinhos de pouso: cada um duas vezes (quatro germes).
            MOLDURA_D6(0); ad_cola(&J[0].col[0], 3, AD_INFECTADO); ad_cola(&J[0].col[0], 5, AD_INFECTADO);
            limpa(); joga_ad(0, 2, 2); joga_ad(0, 0, 4);
            nm = adesivos_no_pouso(0, 1, m, 4);
            int germes = 0;
            for (int i = 0; i < J[0].n_col; i++) germes += ad_conta(&J[0].col[i], AD_INFECTADO);
            CONFERE(nm == 4 && germes == 6 && m[0].viz == 3 && m[1].viz == 3 && m[2].viz == 5 && m[3].viz == 5,
                    "Moldura carimbada com dois Infectados: quatro germes (%d, %d)", nm, germes);
            // O Barro no 3: suja um lado de um dado do oponente.
            for (int i = 0; i < 8; i++) J[0].col[i] = (peca_t){ .tipo = D_D6 };
            MOLDURA_D6(0); ad_cola(&J[0].col[0], 3, AD_BARRO);
            limpa(); joga_ad(0, 0, 4);
            nm = adesivos_no_pouso(0, 0, m, 4);
            int sujos = 0;
            for (int i = 0; i < J[1].n_col; i++) sujos += ad_conta(&J[1].col[i], AD_SUJEIRA);
            CONFERE(nm == 1 && m[0].ad == AD_BARRO && m[0].q == 1 && m[0].viz == 3 && sujos == BARRO_LADOS,
                    "Moldura: o Barro vizinho suja no pouso (%d, %d)", nm, sujos);
            for (int i = 0; i < 8; i++) J[1].col[i] = (peca_t){ .tipo = D_D6 };
            // O Chiclete no 5: o dado gruda, com o lado e o numero da Moldura.
            MOLDURA_D6(0); ad_cola(&J[0].col[0], 5, AD_CHICLETE); ad_cola(&J[0].col[0], 3, AD_CHICLETE);
            limpa(); joga_ad(0, 0, 4);
            nm = adesivos_no_pouso(0, 0, m, 4);
            CONFERE(nm == 1 && m[0].ad == AD_CHICLETE && m[0].viz == 3 && J[0].col[0].chiclete && F[0].chiclete == 1
                    && chic_valor[0] == 4 && chic_lado[0] == 4, "Moldura: o Chiclete vizinho gruda (um so, com dois) (%d)", nm);
            // Com a Purpurina: o Chiclete que grudou e a Moldura que o fez agir contam (o outro Chiclete, nao).
            ad_cola(&J[0].col[1], 6, AD_PURPURINA);
            joga_ad(0, 1, 6); d = fim();
            CONFERE(d.total[0] == 4 + 6 + PURPURINA_CADA * 3, "Moldura com dois Chicletes e Purpurina: +9 (%d)", d.total[0]);
            J[0].col[0].chiclete = 0; F[0].chiclete = 0;
            // O Xerox no 5: copia o adesivo do lado oposto ao dele (o 2), em outro dado.
            for (int i = 0; i < 8; i++) J[0].col[i] = (peca_t){ .tipo = D_D6 };
            MOLDURA_D6(0); ad_cola(&J[0].col[0], 5, AD_XEROX); ad_cola(&J[0].col[0], 2, AD_CONFETE);
            limpa(); joga_ad(0, 0, 4);
            nm = adesivos_no_pouso(0, 0, m, 4);
            int confs = 0;
            for (int i = 0; i < J[0].n_col; i++) confs += ad_conta(&J[0].col[i], AD_CONFETE);
            CONFERE(nm == 1 && m[0].ad == AD_XEROX && m[0].viz == 5 && m[0].i != 0 && confs == 2,
                    "Moldura: o Xerox vizinho copia o oposto dele (%d, %d)", nm, confs);
            // O Infectado no 3: o germe pega no pouso, e os +3 vem no fim, uma vez so.
            for (int i = 0; i < 8; i++) J[0].col[i] = (peca_t){ .tipo = D_D6 };
            MOLDURA_D6(0); ad_cola(&J[0].col[0], 3, AD_INFECTADO);
            limpa(); joga_ad(0, 0, 4);
            nm = adesivos_no_pouso(0, 0, m, 4);
            germes = 0;
            for (int i = 0; i < J[0].n_col; i++) germes += ad_conta(&J[0].col[i], AD_INFECTADO);
            d = fim();
            int inf_ev = 0;
            for (int i = 0; i < n_ev; i++) inf_ev += ev_tipo_ad(i, AD_INFECTADO);
            CONFERE(nm == 1 && m[0].ad == AD_INFECTADO && m[0].viz == 3 && germes == 2 && !ad_no_lado(&J[0].col[0], 5)
                    && d.total[0] == 4 + INFECTADO_PONTOS && inf_ev == 1,
                    "Moldura: o Infectado vizinho espalha no pouso e paga +3 uma vez (%d, %d, %d)", nm, germes, d.total[0]);
            // O Remendo vizinho: +2 no numero do lado da Moldura; os dois, +4.
            peca_t pm = { .tipo = D_D6 };
            ad_cola(&pm, 3, AD_MOLDURA); ad_cola(&pm, 2, AD_REMENDO);
            x = sorteia_peca(D_D6, 0, &pm, sempre_tres, &menor, &lado, &antes);
            CONFERE(x == 5 && lado == 3 && !antes, "Moldura com um Remendo vizinho: o 3 vale 5 (%d, lado %d)", x, lado);
            ad_cola(&pm, 4, AD_REMENDO);
            x = sorteia_peca(D_D6, 0, &pm, sempre_tres, &menor, &lado, &antes);
            CONFERE(x == 7 && lado == 3 && remenda(&pm, 3) == 7 && remenda(&pm, 2) == 4 && remenda(&pm, 5) == 5,
                    "Moldura com dois Remendos vizinhos: o 3 vale 7 (%d, lado %d)", x, lado);
            // Na ponta do dado, um vizinho so: o 1 (so o 2) e o 6 (so o 5).
            pm = (peca_t){ .tipo = D_D6 };
            ad_cola(&pm, 1, AD_MOLDURA); ad_cola(&pm, 2, AD_REMENDO); ad_cola(&pm, 6, AD_REMENDO);
            CONFERE(remenda(&pm, 1) == 3, "Moldura no 1: so o Remendo do 2 (%d)", remenda(&pm, 1));
            pm = (peca_t){ .tipo = D_D6 };
            ad_cola(&pm, 6, AD_MOLDURA); ad_cola(&pm, 5, AD_REMENDO); ad_cola(&pm, 1, AD_REMENDO);
            CONFERE(remenda(&pm, 6) == 8, "Moldura no 6: so o Remendo do 5 (%d)", remenda(&pm, 6));
            pm = (peca_t){ .tipo = D_LASTRO };              // o Lastro vai de 4 a 12: o 4 so tem o 5 de vizinho
            ad_cola(&pm, 4, AD_MOLDURA); ad_cola(&pm, 3, AD_REMENDO); ad_cola(&pm, 5, AD_REMENDO);
            CONFERE(remenda(&pm, 4) == 6, "Moldura no 4 do Lastro: so o Remendo do 5 (%d)", remenda(&pm, 4));
            J[0].col[0] = (peca_t){ .tipo = D_D6 };
            ad_cola(&J[0].col[0], 1, AD_MOLDURA); ad_cola(&J[0].col[0], 2, AD_MASSINHA); ad_cola(&J[0].col[0], 6, AD_BARRO);
            limpa(); joga_ad(0, 0, 1);
            nm = adesivos_no_pouso(0, 0, m, 4);
            CONFERE(nm == 1 && m[0].ad == AD_MASSINHA && m[0].viz == 2 && ad_no_lado(&J[0].col[0], 3) == AD_REMENDO,
                    "Moldura no 1: so o vizinho de cima age (o 6 nao e vizinho) (%d)", nm);
            J[0].col[0] = (peca_t){ .tipo = D_D6 };
            ad_cola(&J[0].col[0], 6, AD_MOLDURA); ad_cola(&J[0].col[0], 5, AD_MASSINHA); ad_cola(&J[0].col[0], 1, AD_BARRO);
            limpa(); joga_ad(0, 0, 6);
            nm = adesivos_no_pouso(0, 0, m, 4);
            CONFERE(nm == 1 && m[0].ad == AD_MASSINHA && m[0].viz == 5 && ad_no_lado(&J[0].col[0], 2) == AD_REMENDO,
                    "Moldura no 6: so o vizinho de baixo age (%d)", nm);
            // O Remendo vizinho conta para a Purpurina, e a Moldura que o fez agir tambem.
            for (int i = 0; i < 8; i++) J[0].col[i] = (peca_t){ .tipo = D_D6 };
            MOLDURA_D6(0); ad_cola(&J[0].col[0], 5, AD_REMENDO);
            ad_cola(&J[0].col[1], 6, AD_PURPURINA);
            limpa(); joga_ad(0, 0, 6); F[0].lado[0] = 4;     // o 4 da Moldura, valendo 6 com o Remendo
            joga_ad(0, 1, 6); d = fim();
            CONFERE(d.total[0] == 6 + 6 + PURPURINA_CADA * 3, "Moldura com Remendo e Purpurina: +9 (%d)", d.total[0]);
            // Os outros que mexem no numero continuam de fora: o Avesso e a Nota
            // Dez vizinhos nao viram o dado.
            pm = (peca_t){ .tipo = D_D6 };
            ad_cola(&pm, 3, AD_MOLDURA); ad_cola(&pm, 2, AD_AVESSO); ad_cola(&pm, 4, AD_NOTA_DEZ);
            x = sorteia_peca(D_D6, 0, &pm, sempre_tres, &menor, &lado, &antes);
            CONFERE(x == 3 && lado == 3 && !antes, "Moldura com Avesso e Nota Dez vizinhos: o 3 fica 3 (%d, lado %d)", x, lado);
            // Reflexivo, Post-it, Papel Bomba, Bussola, Transparente, Corretivo,
            // Papel Carbono, Chumbo: nada no pouso nem no fim; a Dupla Face, o
            // Carimbo, o Holografico, a Purpurina e outra Moldura tambem nao.
            static const uint8_t FORA[][2] = {
                { AD_REFLEXIVO, AD_POSTIT }, { AD_BOMBA, AD_BUSSOLA }, { AD_TRANSPARENTE, AD_CORRETIVO },
                { AD_CARBONO, AD_CHUMBO }, { AD_DUPLA, AD_CARIMBO }, { AD_HOLOGRAFICO, AD_PURPURINA }, { AD_MOLDURA, AD_PATINHO } };
            for (unsigned c = 0; c < sizeof FORA / sizeof FORA[0]; c++) {
                for (int i = 0; i < 8; i++) J[0].col[i] = (peca_t){ .tipo = D_D6 };
                MOLDURA_D6(1); ad_cola(&J[0].col[1], 3, FORA[c][0]); ad_cola(&J[0].col[1], 5, FORA[c][1]);
                limpa(); joga_ad(0, 0, 2); joga_ad(0, 1, 4); joga_ad(0, 2, 5);
                nm = adesivos_no_pouso(0, 1, m, 4);
                d = fim();
                int esperado = 2 + 4 + 5 + (FORA[c][1] == AD_PATINHO ? PATINHO_PONTOS : 0);   // (o Patinho de fora paga os +2 dele)
                CONFERE(nm == 0 && remenda(&J[0].col[1], 4) == 4 && d.total[0] == esperado && d.est[0][1] == V_VALIDO && d.est[0][2] == V_VALIDO,
                        "Moldura: %s e %s vizinhos nao agem (%d, total %d)", ADESIVO[FORA[c][0]].nome, ADESIVO[FORA[c][1]].nome, nm, d.total[0]);
            }
            // A Moldura embaixo da Dupla Face nao faz agir os vizinhos dela.
            for (int i = 0; i < 8; i++) J[0].col[i] = (peca_t){ .tipo = D_D6 };
            ad_cola(&J[0].col[0], 1, AD_DUPLA); ad_cola(&J[0].col[0], 6, AD_MOLDURA); ad_cola(&J[0].col[0], 5, AD_MASSINHA);
            limpa(); joga_ad(0, 0, 1);
            nm = adesivos_no_pouso(0, 0, m, 4);
            CONFERE(nm == 0 && ad_quantos(&J[0].col[0]) == 3, "Dupla Face sobre Moldura: os vizinhos dela nao agem (%d)", nm);
#undef MOLDURA_D6
            for (int i = 0; i < 8; i++) { J[0].col[i] = (peca_t){ .tipo = D_D6 }; J[1].col[i] = (peca_t){ .tipo = D_D6 }; }
            limpa();
        }
        // A Moldura faz agir tambem a Casca de Banana, a Coleira, a armadilha da
        // Ratoeira e a bolha do Impermeavel - esta ja na rodada, como pela Dupla Face.
        {
#define ZERA_COLS() for (int i = 0; i < 8; i++) { J[0].col[i] = (peca_t){ .tipo = D_D6 }; J[1].col[i] = (peca_t){ .tipo = D_D6 }; }
            ZERA_COLS();
            ad_cola(&J[0].col[0], 4, AD_MOLDURA); ad_cola(&J[0].col[0], 5, AD_CASCA);
            limpa(); joga_ad(0, 0, 4);
            CONFERE(cascas_de(0) == 1, "Moldura: a Casca vizinha conta (%d)", cascas_de(0));
            limpa(); joga_ad(0, 0, 5);
            CONFERE(cascas_de(0) == 1, "Casca de cima: conta (%d)", cascas_de(0));
            limpa(); joga_ad(0, 0, 2);
            CONFERE(cascas_de(0) == 0, "caindo longe da Moldura e da Casca: nenhuma (%d)", cascas_de(0));
            // A Coleira vizinha cobra o ladrao.
            ZERA_COLS();
            ad_cola(&J[1].col[0], 4, AD_MOLDURA); ad_cola(&J[1].col[0], 3, AD_COLEIRA);
            limpa();
            joga_ad(1, 0, 4);
            joga(0, D_D2, 1); joga(0, D_D6, 2); joga(0, D_GATUNO, 3);
            d = fim();
            bool cobrou = false;
            for (int i = 0; i < n_ev; i++) cobrou |= ev_tipo_ad(i, AD_COLEIRA) && ev[i].alvo_j == 0 && ev[i].valor == COLEIRA_PERDE;
            CONFERE(d.est[1][0] == V_ROUBADO && cobrou, "Moldura: a Coleira vizinha cobra o Gatuno (%d, %d)", d.est[1][0], cobrou);
            // O Impermeavel vizinho (e o de baixo, pela Dupla Face): a bolha ja segura o roubo.
            ZERA_COLS();
            ad_cola(&J[1].col[0], 4, AD_MOLDURA); ad_cola(&J[1].col[0], 5, AD_IMPERMEAVEL);
            limpa();
            joga_ad(1, 0, 4);
            joga(0, D_D2, 1); joga(0, D_D6, 2); joga(0, D_GATUNO, 3);
            CONFERE(impermeavel(1, 0), "Moldura: o Impermeavel vizinho ja protege na rodada");
            d = fim();
            CONFERE(d.est[1][0] != V_ROUBADO, "Moldura: o Gatuno bate na bolha do Impermeavel vizinho (%d)", d.est[1][0]);
            ZERA_COLS();
            ad_cola(&J[1].col[0], 2, AD_DUPLA); ad_cola(&J[1].col[0], 5, AD_IMPERMEAVEL);
            limpa();
            joga_ad(1, 0, 2);
            joga(0, D_D2, 1); joga(0, D_D6, 2); joga(0, D_GATUNO, 3);
            CONFERE(impermeavel(1, 0), "Dupla Face: o Impermeavel de baixo ja protege na rodada");
            d = fim();
            CONFERE(d.est[1][0] != V_ROUBADO, "Dupla Face: o Gatuno bate na bolha do Impermeavel de baixo (%d)", d.est[1][0]);
            ZERA_COLS();
            J[0].col[0] = (peca_t){ .tipo = D_VIDRO };
            ad_cola(&J[0].col[0], 1, AD_MOLDURA); ad_cola(&J[0].col[0], 2, AD_IMPERMEAVEL);
            limpa(); joga_ad(0, 0, 1);
            CONFERE(!vidro_quebra(0, 0), "Moldura: o Vidro que tirou 1 com o Impermeavel vizinho nao se estilhaca");
            J[0].col[0] = (peca_t){ .tipo = D_VIDRO };
            ad_cola(&J[0].col[0], 1, AD_MOLDURA);
            limpa(); joga_ad(0, 0, 1);
            CONFERE(vidro_quebra(0, 0), "sem o Impermeavel vizinho, o Vidro se estilhaca");
            // A armadilha da Ratoeira vizinha fecha no ataque.
            ZERA_COLS();
            ad_cola(&J[0].col[1], 6, AD_MOLDURA); ad_cola(&J[0].col[1], 5, AD_RATOEIRA);
            limpa();
            joga_ad(0, 0, 5); joga_ad(0, 1, 6);
            joga(1, D_CARRASCO, 4);
            d = fim();
            int rato = 0;
            for (int e = 0; e < n_ev; e++) rato += ev[e].tipo == EV_ADESIVO && ev[e].ad == AD_RATOEIRA && ev[e].alvo_j == 1;
            CONFERE(d.est[0][1] == V_ANULADO && rato == 1, "Moldura: a Ratoeira vizinha fecha no Carrasco (%d, %d)", d.est[0][1], rato);
            // Duas Cascas vizinhas da Moldura contam duas (carimbadas, quatro).
            ZERA_COLS();
            ad_cola(&J[0].col[1], 3, AD_MOLDURA); ad_cola(&J[0].col[1], 2, AD_CASCA); ad_cola(&J[0].col[1], 4, AD_CASCA);
            limpa(); joga_ad(0, 0, 5); joga_ad(0, 1, 3);
            CONFERE(cascas_de(0) == 2 && casca_dado(0, 0) == 1 && casca_dado(0, 1) == 1 && casca_dado(0, 2) == -1,
                    "Moldura: duas Cascas vizinhas contam duas (%d)", cascas_de(0));
            ad_cola(&J[0].col[0], 5, AD_CARIMBO);
            limpa(); joga_ad(0, 0, 5); joga_ad(0, 1, 3);
            CONFERE(cascas_de(0) == 4, "Moldura carimbada: duas Cascas vizinhas contam quatro (%d)", cascas_de(0));
            // Duas Ratoeiras vizinhas: a armadilha fecha uma vez, as duas pagam o
            // queijo e as duas contam como adesivo que agiu.
            int ag1, se1;
            ZERA_COLS();
            ad_cola(&J[0].col[1], 3, AD_MOLDURA); ad_cola(&J[0].col[1], 2, AD_RATOEIRA);
            limpa(); joga_ad(0, 0, 1); joga_ad(0, 1, 3); joga(1, D_CARRASCO, 4);
            d = fim();
            ag1 = d.ad_agiram[0]; se1 = d.semente[0];
            rato = 0;
            for (int e = 0; e < n_ev; e++) rato += ev[e].tipo == EV_ADESIVO && ev[e].ad == AD_RATOEIRA && ev[e].alvo_j == 1;
            CONFERE(d.est[0][1] == V_ANULADO && rato == 1, "uma Ratoeira vizinha: o Carrasco derruba e ela fecha (%d, %d)", d.est[0][1], rato);
            ZERA_COLS();
            ad_cola(&J[0].col[1], 3, AD_MOLDURA); ad_cola(&J[0].col[1], 2, AD_RATOEIRA); ad_cola(&J[0].col[1], 4, AD_RATOEIRA);
            limpa(); joga_ad(0, 0, 1); joga_ad(0, 1, 3); joga(1, D_CARRASCO, 4);
            d = fim();
            rato = 0;
            for (int e = 0; e < n_ev; e++) rato += ev[e].tipo == EV_ADESIVO && ev[e].ad == AD_RATOEIRA && ev[e].alvo_j == 1;
            CONFERE(rato == 1 && d.ad_agiram[0] == ag1 + 1 && d.semente[0] == se1 + RATOEIRA_PONTOS,
                        "duas Ratoeiras vizinhas: fecha uma vez (%d), as duas contam (%d, uma: %d) e pagam (%d, uma: %d)",
                        rato, d.ad_agiram[0], ag1, d.semente[0], se1);
            ZERA_COLS();
#undef ZERA_COLS
            limpa();
        }
        // O Mosaico: +1 por adesivo nos seus dados lancados, ele incluido.
        for (int i = 0; i < 8; i++) J[0].col[i] = (peca_t){ .tipo = D_D6 };
        ad_cola(&J[0].col[0], 1, AD_LOBO); ad_cola(&J[0].col[0], 2, AD_LOBO);
        J[0].col[1] = (peca_t){ .tipo = D_MOSAICO };
        ad_cola(&J[0].col[1], 8, AD_REMENDO);
        limpa(); joga_ad(0, 0, 3); joga_ad(0, 1, 5); d = fim();
        CONFERE(d.total[0] == 3 + 5 + 3, "Mosaico: 3 adesivos nos lancados, +3 (%d)", d.total[0]);
        // A Bussola: o proximo dado, caindo sem adesivo (e tendo algum), rola
        // de novo; fica o 2o se cair no adesivo ou for maior. Com o Confete so
        // no 6, o 6 sai 1/6 + 5/6 x 1/6 = 31% das vezes (sem ela, 17%) - no
        // lance de verdade e no lance que a IA imagina (antes a IA nao via a
        // Bussola).
        for (int i = 0; i < 8; i++) J[0].col[i] = (peca_t){ .tipo = D_D6 };
        ad_cola(&J[0].col[0], 2, AD_BUSSOLA);
        ad_cola(&J[0].col[1], 6, AD_CONFETE);
        for (int ia = 0; ia < 2; ia++) {
            int seis = 0, N2 = 4000;
            for (int i = 0; i < N2; i++) {
                limpa(); vez = 0;
                joga_ad(0, 0, 2);
                F[0].idx[1] = 1; F[0].tipo[1] = D_D6; F[0].n = 2;
                if (ia) sim_lanca(0); else lanca_proximo();
                seis += F[0].lado[1] == 6;
            }
            float p = (float)seis / N2;
            CONFERE(p > 0.27f && p < 0.35f, "Bussola (%s): o 6 com o Confete sai %.2f das vezes", ia ? "IA" : "lance", p);
        }
        n_voo = 0;
        // Saideira (ultima rodada do Desafiante): os poderes de fim dos dados
        // agem duas vezes, os adesivos nao. A Raspadinha paga uma vez e sai.
        modo = M_DESAFIO; amul[0] = AM_BIT(A_SAIDEIRA); rodada = DES_RODADAS;
        for (int i = 0; i < 8; i++) J[0].col[i] = (peca_t){ .tipo = D_D6 };
        ad_cola(&J[0].col[3], 6, AD_RASPADINHA);
        limpa(); joga_ad(0, 3, 6); d = fim();
        adesivos_ficam(0, &d);
        CONFERE(d.total[0] == 6 + 10 && ad_no_lado(&J[0].col[3], 6) == AD_NADA, "Saideira com Raspadinha: +10 uma vez (%d)", d.total[0]);
        // A Medusa vira pedra uma vez so, mesmo com a Saideira.
        limpa(); joga(0, D_D4, 2); joga(0, D_MEDUSA, 9); d = fim();
        int pedras = 0;
        for (int i = 0; i < n_ev; i++) pedras += ev[i].tipo == EV_MEDUSA;
        CONFERE(pedras == 1, "Saideira com Medusa: vira pedra uma vez (%d)", pedras);
        amul[0] = am0; rodada = rodada0; modo = modo0;
        // O Espelho e a Ficha Coringa nao copiam o Universo.
        limpa();
        joga(1, D_UNIVERSO, 87);
        joga(0, D_ESPELHO, 1);
        CONFERE(maior_do_rival(0) == 0, "Espelho: o Universo nao se copia (%d)", maior_do_rival(0));
        peca_t pc;
        CONFERE(!melhor_lance(1, &pc), "Coringa: o Universo nao se copia");
        // O Papagaio valendo repete o ultimo adesivo que agiu (o Confete, +4);
        // a Raspadinha repetida paga, mas nao sai de novo (e copia).
        for (int i = 0; i < 8; i++) J[0].col[i] = (peca_t){ .tipo = D_D6 };
        ad_cola(&J[0].col[0], 6, AD_CONFETE);
        J[0].col[1] = (peca_t){ .tipo = D_PAPAGAIO };
        limpa(); joga_ad(0, 0, 6); joga_ad(0, 1, 7); d = fim();
        CONFERE(d.total[0] == 6 + 4 + 7 + 4, "Papagaio repete o Confete (%d)", d.total[0]);
        ad_cola(&J[0].col[0], 6, AD_RASPADINHA);
        limpa(); joga_ad(0, 0, 6); joga_ad(0, 1, 7); d = fim();
        adesivos_ficam(0, &d);
        CONFERE(d.total[0] == 6 + 10 + 7 + 10 && ad_no_lado(&J[0].col[0], 6) == AD_NADA, "Papagaio repete a Raspadinha (%d)", d.total[0]);
        // O Porta-Retrato valendo: o Eletronico do lado dele dobra o de antes tambem.
        for (int i = 0; i < 8; i++) J[0].col[i] = (peca_t){ .tipo = D_D6 };
        J[0].col[1] = (peca_t){ .tipo = D_RETRATO };
        ad_cola(&J[0].col[1], 5, AD_ELETRONICO);
        limpa(); joga_ad(0, 0, 4); joga_ad(0, 1, 5); d = fim();
        CONFERE(d.total[0] == 8 + 10, "Porta-Retrato com Eletronico: dobra os dois (%d)", d.total[0]);
        // O Leque valendo: +2 por outro dado seu valendo que caiu num adesivo.
        for (int i = 0; i < 8; i++) J[0].col[i] = (peca_t){ .tipo = D_D6 };
        ad_cola(&J[0].col[0], 3, AD_LOBO); ad_cola(&J[0].col[2], 5, AD_LOBO);
        J[0].col[1] = (peca_t){ .tipo = D_LEQUE };
        limpa(); joga_ad(0, 0, 3); joga_ad(0, 2, 5); joga_ad(0, 1, 6); joga(1, D_D6, 6); d = fim();
        CONFERE(d.total[0] == 3 + 5 + 6 + 2 * LEQUE_PTS, "Leque: dois no adesivo, +4 (%d)", d.total[0]);
        // A Estrelinha: +2 por dado seu valendo (ela junto); o Tiquete: 4
        // valendo, +5; a Corrente pela Dupla Face conta o que agiu antes.
        for (int i = 0; i < 8; i++) J[0].col[i] = (peca_t){ .tipo = D_D6 };
        ad_cola(&J[0].col[3], 6, AD_ESTRELINHA);
        limpa(); joga_ad(0, 0, 1); joga_ad(0, 1, 2); joga_ad(0, 3, 6); d = fim();
        CONFERE(d.total[0] == 1 + 2 + 6 + 3 * ESTRELINHA_CADA, "Estrelinha com 3 valendo (%d)", d.total[0]);
        J[0].col[3] = (peca_t){ .tipo = D_D6 };
        ad_cola(&J[0].col[3], 6, AD_TIQUETE);
        limpa(); joga_ad(0, 0, 1); joga_ad(0, 1, 2); joga_ad(0, 2, 3); joga_ad(0, 3, 6); d = fim();
        CONFERE(d.total[0] == 1 + 2 + 3 + 6 + TIQUETE_PONTOS, "Tiquete com 4 valendo (%d)", d.total[0]);
        limpa(); joga_ad(0, 0, 1); joga_ad(0, 1, 2); joga_ad(0, 3, 6); d = fim();
        CONFERE(d.total[0] == 1 + 2 + 6, "Tiquete com 3 valendo: nada (%d)", d.total[0]);
        J[0].col[3] = (peca_t){ .tipo = D_D6 };
        ad_cola(&J[0].col[0], 2, AD_LOBO);
        ad_cola(&J[0].col[3], 6, AD_DUPLA); ad_cola(&J[0].col[3], 1, AD_CORRENTE);
        limpa(); joga_ad(0, 0, 2); joga_ad(0, 3, 6); joga(1, D_D6, 6); d = fim();
        CONFERE(d.total[0] == 2 + 6 + CORRENTE_CADA * 2, "Corrente pela Dupla Face: ela e o Lobo de antes (%d)", d.total[0]);
        // O Pote Gordo: vencendo a rodada, 2 fichas a mais (no Desafiante).
        modo = M_DESAFIO; amul[0] = AM_BIT(A_POTE); reg_op = REG_NADA;
        limpa();
        memset(&resolvido, 0, sizeof resolvido);
        resolvido.total[0] = 9; resolvido.total[1] = 3;
        J[0].fichas = J[1].fichas = 40; pote = 10;
        conclui_rodada();
        CONFERE(venc_mao == 0 && J[0].fichas == 40 + 10 + 2, "Pote Gordo: +2 fichas (%d)", J[0].fichas);
        amul[0] = am0; modo = modo0;
        J[0] = g0; J[1] = g1;
        limpa();
    }

    // ---- O que a varredura achou (tests/varredura.c) ------------------------
    {
        jogador_t g0 = J[0], g1 = J[1];
        int modo0 = modo, rodada0 = rodada;
        uint64_t am0 = amul[0], am1 = amul[1];
        uint8_t reg0 = reg_op;
        modo = M_DOIS; amul[0] = amul[1] = 0; reg_op = REG_NADA; rodada = 1;
        for (int q = 0; q < 2; q++) {
            J[q].n_col = 8;
            for (int i = 0; i < 8; i++) { J[q].col[i] = (peca_t){ .tipo = D_D6 }; J[q].onde[i] = NA_BOLSA; J[q].pavio[i] = 0; }
            J[q].fichas = 100;
        }
        // Os pontos da Corrente e da Dinamite chegam no placar que a mesa
        // mostra durante os efeitos (antes, so no resultado).
        ad_cola(&J[0].col[0], 4, AD_CORRENTE);
        ad_cola(&J[0].col[1], 5, AD_DINAMITE); J[0].pavio[1] = 6;
        limpa(); joga_ad(0, 0, 4); joga_ad(0, 1, 5); joga(1, D_D6, 2);
        pote = 10;
        desfecho();
        for (int i = 0; i < n_ev; i++) aplica_evento(i);
        CONFERE(resolvido.total[0] == 4 + 5 + CORRENTE_CADA + 6, "Corrente e Dinamite: esperava 18, deu %d", resolvido.total[0]);
        CONFERE(total_visivel(0) == resolvido.total[0], "Corrente e Dinamite: os eventos mostram %d, o motor paga %d",
                total_visivel(0), resolvido.total[0]);
        if (fase == F_EFEITOS) conclui_rodada();
        for (int i = 0; i < 8; i++) J[0].col[i] = (peca_t){ .tipo = D_D6 };

        // O Carrossel para no numero que mostrava girando: o Oculto aparece
        // antes (2, 3 e 3 valem, mais ele e o 5 do outro: 5) e so depois o
        // Carrossel entra e derruba o ultimo 3 - a mesa nao mostra isso antes.
        limpa();
        joga_com(0, D_OCULTO, 2, sempre_dois); joga(0, D_D6, 3); joga_com(0, D_CARROSSEL, 1, sempre_dois); joga(0, D_D6, 3);
        joga(1, D_D6, 5);
        J[0].fichas = J[1].fichas = 100; pote = 10;
        desfecho();
        int mostra = -1, para = -1;
        for (int i = 0; i < n_ev; i++) {
            if (ev[i].tipo == EV_CARROSSEL) { mostra = carrossel_vivo(true); para = ev[i].valor; }
            aplica_evento(i);
        }
        CONFERE(para == 5 && mostra == para, "Carrossel depois do Oculto: girava mostrando %d e parou no %d", mostra, para);
        CONFERE(vis_est[0][2] == V_ANULADO && vis_est[0][3] == V_ANULADO && total_visivel(0) == resolvido.total[0],
                "Carrossel depois do Oculto: no fim dos eventos, a mesa do motor (%d, pago %d)", total_visivel(0), resolvido.total[0]);
        if (fase == F_EFEITOS) conclui_rodada();

        // O Espelho que espera vira no fim e refaz a sequencia: o 4o dado de
        // quem abriu, anulado ate ali, volta a valer e a Casca de Banana do
        // outro o pega. O fim depende da sorte (nem "ja venceu", nem previa certa).
        ad_cola(&J[0].col[0], 6, AD_CASCA);
        limpa(); primeiro = 1;
        joga(1, D_D8, 2); joga(1, D_ESPELHO, 1); joga(1, D_D6, 4); joga(1, D_D6, 3);
        CONFERE(F[1].espera[1] && F[1].est[2] == V_ANULADO && F[1].est[3] == V_ANULADO, "Espelho e Casca: a mesa do teste");
        joga_ad(0, 0, 6);
        CONFERE(fim_incerto(), "Espelho esperando com a Casca do outro lado: o fim depende da sorte");
        CONFERE(!ja_vence(0), "Espelho esperando com a Casca do outro lado: a vez nao acaba sozinha");
        CONFERE(F[1].espera[1] && F[1].valor[1] == 1 && F[1].est[3] == V_ANULADO, "fim_incerto nao mexe na mesa");
        J[0].col[0] = (peca_t){ .tipo = D_D6 };
        // O mesmo com o Terremoto: anulado ate o Espelho virar, depois vale com 8.
        limpa(); primeiro = 1;
        joga(1, D_ESPELHO, 2); joga(1, D_D12, 9); joga(1, D_TERREMOTO, 8);
        joga(0, D_D12, 10);
        CONFERE(F[1].est[2] == V_ANULADO && !tremor_na_mesa(), "Espelho e Terremoto: a mesa do teste");
        CONFERE(fim_incerto(), "Espelho esperando com um Terremoto que volta a valer: o fim depende da sorte");
        // Sem Espelho esperando, nada muda: um Terremoto anulado nao treme.
        limpa(); primeiro = 1;
        joga(1, D_D12, 9); joga(1, D_TERREMOTO, 8); joga(0, D_D12, 10);
        CONFERE(!fim_incerto(), "Terremoto anulado, sem Espelho: o fim nao depende da sorte");

        // A previa de quem ainda tem dados por lancar conta a rodada como se
        // parasse agora: a Rede olha o ultimo dado lancado, como o desfecho.
        desfecho_t d, pv;
        modo = M_DESAFIO; amul[0] = AM_BIT(A_REDE);
        limpa(); primeiro = 1;
        joga(1, D_D6, 3);
        joga_com(0, D_FICHA_CORINGA, 1, sempre_dois);   // de fora ate o fim; vira o 3 do oponente
        joga(0, D_D6, 1);                               // vale: a Ficha ainda nao entrou
        F[0].n = 3;                                     // a sequencia montada tinha tres dados
        calcula_desfecho(&pv, false);
        CONFERE(F[0].n == 3 && F[0].curinga[0], "a previa nao mexe na sequencia (n %d)", F[0].n);
        F[0].n = 2;                                     // parou: o que nao foi lancado sai da mesa
        d = fim();
        CONFERE(d.total[0] == 3 && d.est[0][0] == V_VALIDO && d.est[0][1] == V_ANULADO,
                "Rede no fim: a Ficha Coringa virada fica (deu %d)", d.total[0]);
        CONFERE(pv.total[0] == d.total[0], "Rede, parando antes do fim da sequencia: a previa dava %d e o desfecho deu %d",
                pv.total[0], d.total[0]);
        amul[0] = 0; modo = M_DOIS;

        // O Coringa jogando depois, sem nada seu para copiar (voce abriu so com
        // o Universo): nao ha quarto dado - nem uma carta que nunca viraria.
        modo = M_DESAFIO; reg_op = REG_CORINGA;
        limpa(); primeiro = 0;
        joga(0, D_UNIVERSO, 40);
        for (int k = 0; k < 3; k++) { F[1].idx[k] = (int8_t)k; F[1].tipo[k] = D_D6; }
        F[1].n = 3;
        coringa_completa(1);
        CONFERE(!F[1].carta && F[1].n == 3, "Coringa depois do Universo: sem carta (carta %d, n %d)", F[1].carta, F[1].n);
        // Abrindo a rodada, a carta continua: vira depois do seu turno.
        limpa(); primeiro = 1;
        for (int k = 0; k < 3; k++) { F[1].idx[k] = (int8_t)k; F[1].tipo[k] = D_D6; }
        F[1].n = 3;
        coringa_completa(1);
        CONFERE(F[1].carta && F[1].n == 4, "Coringa abrindo: a carta (carta %d, n %d)", F[1].carta, F[1].n);
        // Do Nivel 7, depois da virada, o Coringa destroi os seus dados anulados;
        // com a Couraca, nao.
        {
            int dif0 = run.dificuldade, rod0 = rodada, sobra[2];
            run.dificuldade = CORINGA_SOME; rodada = VIRADA_RODADA;
            for (int c = 0; c < 2; c++) {
                limpa(); amul[0] = c ? 1 << A_COURACA : 0; primeiro = 0;
                colecao_inicial(&J[0]);
                int n0 = J[0].n_col;
                joga(0, D_D6, 5); joga(0, D_D6, 2);         // o 2 cai pela sequencia
                (void)fim();
                recolhe_quebrados();
                sobra[c] = n0 - J[0].n_col;
            }
            CONFERE(sobra[0] > 0 && sobra[1] == 0, "Coringa destroi: sem Couraca saem %d, com Couraca %d", sobra[0], sobra[1]);
            run.dificuldade = (uint8_t)dif0; rodada = rod0; amul[0] = 0;
        }

        // O Papai Noel nao embrulha o dado que o Chiclete grudou: ele ja vai
        // para a mesa sem ser lancado (e nunca seria desembrulhado).
        modo = M_DESAFIO; reg_op = REG_PRESENTE;
        limpa();
        J[0].col[0] = (peca_t){ .tipo = D_D8, .chiclete = 1 };
        J[0].onde[0] = NA_MAO; J[0].mao[0] = 0; J[0].n_mao = 1;
        embrulha_um();
        CONFERE(embrulho < 0 && J[0].col[0].tipo == D_D8, "Presente surpresa: o dado grudado nao e embrulhado (tipo %d)", J[0].col[0].tipo);
        J[0].col[0].chiclete = 0;
        embrulha_um();
        CONFERE(embrulho == 0 && J[0].col[0].tipo == D_PRESENTE, "Presente surpresa: sem o Chiclete, embrulha");
        desfaz_embrulho();

        // O Camaleao atras da Ficha Coringa nao fica de fora da sequencia (so
        // ela fica): entra nela. Enquanto a Ficha espera, o dado logo depois
        // dela nao compara com ninguem: risco 0, e o d8 de antes nao cai.
        modo = M_DOIS; reg_op = REG_NADA;
        limpa();
        joga(0, D_D8, 8); joga_com(0, D_FICHA_CORINGA, 1, sempre_dois);
        F[0].tipo[2] = D_CAMALEAO; F[0].n = 3;
        CONFERE(risco(0) == 0, "Camaleao atras da Ficha Coringa: risco %d, esperado 0", risco(0));
        joga(0, D_CAMALEAO, 3);
        CONFERE(F[0].est[0] == V_VALIDO && F[0].est[2] == V_VALIDO && !F[0].curinga[2],
                "Camaleao atras da Ficha Coringa: entra na sequencia, sem comparar com o d8 de antes");

        // O Terremoto sem a semente do lance (o Camaleao atras de um Terremoto)
        // nao rola sempre o mesmo numero: o tremor sai da mesa, como a Casca.
        uint32_t tirou = 0;
        for (int r = 1; r <= 12; r++) {
            rodada = r;
            limpa();
            joga(1, D_D20, 10);
            joga_com(0, D_TERREMOTO, 5, sempre_dois);   // com 5 nao treme
            joga_com(0, D_CAMALEAO, 8, sempre_dois);    // o Camaleao, como Terremoto, com 8: treme
            CONFERE(tremor_armado(0, 1) && !tremor_armado(0, 0) && !F[0].abalo[1], "Camaleao como Terremoto: a mesa do teste");
            fim();
            if (F[1].valor[0] >= 1 && F[1].valor[0] <= 20) tirou |= 1u << F[1].valor[0];
        }
        CONFERE(tirou & (tirou - 1), "Camaleao como Terremoto: o tremor deu sempre o mesmo numero (%08x)", tirou);

        // A copia do Jingle Bell nao leva a marca do Chiclete: so o dado que
        // grudou abre a proxima sequencia (a copia abriria outra, mais tarde,
        // com o numero de outro dado).
        J[0].n_col = 8;
        J[0].col[0] = (peca_t){ .tipo = D_JINGLE, .chiclete = 1 };
        ad_cola(&J[0].col[0], 1, AD_CHICLETE);
        CONFERE(poe_copia_jingle(0, &J[0].col[0]) && J[0].n_col == 9, "Jingle Bell: a copia entra na bolsa");
        CONFERE(J[0].col[8].tipo == D_JINGLE && J[0].col[8].fixo == 1 && ad_no_lado(&J[0].col[8], 1) == AD_CHICLETE,
                "Jingle Bell: a copia e a mesma peca, com os adesivos");
        CONFERE(!J[0].col[8].chiclete && J[0].col[0].chiclete, "Jingle Bell: a copia nao vem grudada pelo Chiclete");

        // ---- As regras decididas depois da varredura ------------------------
        for (int i = 0; i < 8; i++) { J[0].col[i] = J[1].col[i] = (peca_t){ .tipo = D_D6 }; }
        J[0].n_col = J[1].n_col = 8;
        modo = M_DOIS; reg_op = REG_NADA; amul[0] = amul[1] = 0; rodada = 1;

        // O Espelho que espera e firme: nada o anula ate virar. O dado menor
        // depois dele cai sozinho, como depois de um Teimoso.
        limpa();
        joga(0, D_ESPELHO, 2); joga(0, D_D6, 1);
        CONFERE(F[0].espera[0] && F[0].est[0] == V_VALIDO && F[0].est[1] == V_ANULADO,
                "Espelho esperando e um dado menor: so o menor cai (%d, %d)", F[0].est[0], F[0].est[1]);
        // No fim ele vira o 5 e a sequencia e refeita: o 1 depois do 5 derruba os dois.
        joga(1, D_D6, 5);
        calcula_desfecho(&pv, false);
        d = fim();
        CONFERE(F[0].valor[0] == 5 && !F[0].espera[0] && d.est[0][0] == V_ANULADO && d.est[0][1] == V_ANULADO && d.total[0] == 0,
                "Espelho virou 5 com um 1 depois: caem os dois (deu %d)", d.total[0]);
        CONFERE(pv.total[0] == d.total[0], "Espelho firme: a previa dava %d e o desfecho deu %d", pv.total[0], d.total[0]);
        // Virando 1, o 1 de depois volta a valer.
        limpa();
        joga(0, D_ESPELHO, 2); joga(0, D_D6, 1); joga(1, D_D2, 1);
        d = fim();
        CONFERE(d.est[0][0] == V_VALIDO && d.est[0][1] == V_VALIDO && d.total[0] == 2, "Espelho virou 1: o 1 de depois vale (deu %d)", d.total[0]);
        // Nem o Agouro, nem o Egoista (chegando, ou ja na mesa), nem a
        // Sanguessuga, nem o Vidro que quebra.
        limpa();
        joga(0, D_D6, 4); joga(0, D_ESPELHO, 1); joga(0, D_MALDITO, 3);
        CONFERE(F[0].est[0] == V_ANULADO && F[0].est[1] == V_VALIDO && F[0].espera[1], "Espelho esperando: o Agouro nao o anula");
        limpa();
        joga(0, D_D6, 4); joga(0, D_ESPELHO, 1); joga(0, D_EGOISTA, 7);
        CONFERE(F[0].est[0] == V_ANULADO && F[0].est[1] == V_VALIDO, "Espelho esperando: o Egoista que chega nao o anula");
        limpa();
        joga(0, D_EGOISTA, 7); joga(0, D_ESPELHO, 2);
        CONFERE(F[0].est[1] == V_VALIDO && F[0].espera[1], "Espelho esperando: vale ao lado do Egoista ate virar");
        joga(1, D_D12, 9);
        d = fim();
        CONFERE(d.est[0][1] == V_ANULADO && d.total[0] == 7, "Espelho virado ao lado do Egoista: anulado (deu %d)", d.total[0]);
        limpa();
        joga(0, D_ESPELHO, 2); joga(0, D_SANGUESSUGA, 5);
        CONFERE(F[0].est[0] == V_VALIDO && F[0].est[1] == V_VALIDO, "Espelho esperando: a Sanguessuga nao o suga");
        limpa();
        joga(0, D_ESPELHO, 2); joga(0, D_VIDRO, 1);
        CONFERE(F[0].est[0] == V_VALIDO && F[0].est[1] == V_ANULADO, "Espelho esperando: o Vidro quebra sozinho");
        // Ele nao vira calado quando outra coisa refaz a sequencia (a Ventania
        // da carta do Coringa, o tremor): quem o vira e o fim, com o evento.
        limpa();
        joga(0, D_D6, 1); joga(0, D_ESPELHO, 2); joga(0, D_D6, 1);
        joga(1, D_D6, 5);
        refaz_sequencia(0, F[0].lancados);
        CONFERE(F[0].espera[1] && F[0].valor[1] == 2 && F[0].est[1] == V_VALIDO && F[0].est[2] == V_ANULADO,
                "Espelho esperando, sequencia refeita: segue esperando com o 2 (valor %d)", F[0].valor[1]);
        d = fim();
        int n_esp = 0;
        for (int i = 0; i < n_ev; i++) n_esp += ev[i].tipo == EV_ESPELHO;
        CONFERE(n_esp == 1 && !F[0].espera[1] && F[0].valor[1] == 5, "Espelho: vira no fim, com o evento (%d eventos)", n_esp);

        // Com a Prensa, o 1 dele vira 3 e ele segue esperando, firme: refazer a
        // sequencia da o mesmo que o pouso deu.
        modo = M_DESAFIO; amul[0] = AM_BIT(A_PRENSA);
        limpa();
        joga(0, D_D6, 4); joga(0, D_ESPELHO, 1);
        CONFERE(F[0].espera[1] && F[0].valor[1] == 3 && F[0].est[0] == V_VALIDO && F[0].est[1] == V_VALIDO,
                "Espelho com a Prensa: espera com o 3, sem cair (valor %d)", F[0].valor[1]);
        refaz_sequencia(0, F[0].lancados);
        CONFERE(F[0].espera[1] && F[0].valor[1] == 3 && F[0].est[0] == V_VALIDO && F[0].est[1] == V_VALIDO,
                "Espelho com a Prensa, sequencia refeita: o mesmo (valor %d)", F[0].valor[1]);
        amul[0] = 0; modo = M_DOIS;

        // O Espelho sem alvo na hora de virar (o oponente so com a Ficha
        // Coringa, que ainda vai virar) espera e vira depois dela: a Ficha
        // vira o 4, e o Espelho vira o 4 da Ficha.
        limpa();
        joga(0, D_ESPELHO, 2); joga(0, D_D6, 4);
        joga_com(1, D_FICHA_CORINGA, 1, sempre_dois);
        calcula_desfecho(&pv, false);
        CONFERE(F[0].espera[0] && F[0].valor[0] == 2 && F[1].curinga[0], "Espelho e Ficha Coringa: a previa nao mexe na mesa");
        J[0].fichas = J[1].fichas = 100; pote = 10;
        desfecho();
        int i_cor = -1, i_esp = -1;
        for (int i = 0; i < n_ev; i++) {
            if (ev[i].tipo == EV_CORINGA) i_cor = i;
            if (ev[i].tipo == EV_ESPELHO) {
                i_esp = i;
                CONFERE(vis_espelho[0][0] && ev[i].tem_seq, "Espelho depois da Ficha Coringa: a mesa espera o evento dele");
            }
            aplica_evento(i);
        }
        CONFERE(F[1].valor[0] == 4 && F[0].valor[0] == 4 && !F[0].espera[0], "Espelho depois da Ficha Coringa: vira o 4 (virou %d)", F[0].valor[0]);
        CONFERE(i_cor >= 0 && i_esp > i_cor, "Espelho depois da Ficha Coringa: o evento dele vem depois (%d, %d)", i_cor, i_esp);
        CONFERE(resolvido.total[0] == 8 && total_visivel(0) == 8 && !vis_espelho[0][0],
                "Espelho depois da Ficha Coringa: 4 + 4 (pago %d, na mesa %d)", resolvido.total[0], total_visivel(0));
        CONFERE(pv.total[0] == resolvido.total[0] && pv.total[1] == resolvido.total[1],
                "Espelho depois da Ficha Coringa: a previa dava %d x %d", pv.total[0], pv.total[1]);
        if (fase == F_EFEITOS) conclui_rodada();
        // O mesmo com o Carrossel: para no 2 (ele e o Espelho), e o Espelho vira o 2.
        limpa();
        joga(0, D_ESPELHO, 1);
        joga_com(1, D_CARROSSEL, 1, sempre_dois);
        d = fim();
        CONFERE(F[1].valor[0] == 2 && F[0].valor[0] == 2 && !F[0].espera[0] && d.total[0] == 2,
                "Espelho depois do Carrossel: vira o 2 (virou %d)", F[0].valor[0]);
        // Sem nada para copiar nem assim (o oponente so com o Universo, ou so
        // com o Vazio): o Espelho e anulado no fim, e a marca "=?" sai.
        for (int caso = 0; caso < 2; caso++) {
            limpa();
            joga(0, D_D6, 5); joga(0, D_ESPELHO, 1);
            if (caso == 0) joga(1, D_UNIVERSO, 40); else joga(1, D_VAZIO, 0);
            CONFERE(F[0].espera[1] && !strcmp(F[0].tag_num[1], "=?"), "Espelho sem alvo: a mesa do teste");
            calcula_desfecho(&pv, false);
            d = fim();
            n_esp = 0;
            int i_nada = -1;
            for (int i = 0; i < n_ev; i++)
                if (ev[i].tipo == EV_ESPELHO) { n_esp++; if (ev[i].alvo_k == 0xFF && ev[i].de_k == 1 && ev[i].tem_seq) i_nada = i; }
            CONFERE(!F[0].espera[1] && F[0].espelho_nada[1] && !F[0].tag_num[1][0] && !F[0].tag[1][0] && n_esp == 1 && i_nada >= 0,
                    "Espelho sem alvo (caso %d): anulado, sem a marca, com o evento (marca '%s', eventos %d)", caso, F[0].tag_num[1], n_esp);
            CONFERE(d.est[0][0] == V_VALIDO && d.est[0][1] == V_ANULADO && d.total[0] == 5 && pv.total[0] == 5,
                    "Espelho sem alvo (caso %d): so o 5 (deu %d, a previa %d)", caso, d.total[0], pv.total[0]);
            CONFERE(i_nada < 0 || ev[i_nada].seq[1] == V_ANULADO, "Espelho sem alvo (caso %d): a mesa mostra o anulado", caso);
        }

        // A Ferradura segura uma queda so por rodada, mesmo quando a
        // sequencia e refeita. A Ventania rola o primeiro de novo (5) e os
        // dois 4 passam a cair: ela segura a primeira queda, e na segunda o 5
        // cai junto.
        modo = M_DESAFIO; amul[0] = AM_BIT(A_FERRADURA);
        limpa();
        joga(0, D_D6, 1); joga(0, D_D6, 4); joga(0, D_D6, 4);
        CONFERE(!F[0].ferradura, "Ferradura: sem queda, nada marcado");
        joga_com(0, D_VENTANIA, 8, sempre_cinco);
        CONFERE(F[0].valor[0] == 5 && F[0].ferradura == 2, "Ferradura e Ventania: a queda marcada e a do segundo dado (%d)", F[0].ferradura);
        CONFERE(F[0].est[0] == V_ANULADO && F[0].est[1] == V_ANULADO && F[0].est[2] == V_ANULADO && F[0].est[3] == V_VALIDO,
                "Ferradura e Ventania: uma queda so (%d %d %d %d)", F[0].est[0], F[0].est[1], F[0].est[2], F[0].est[3]);
        // Refeita a sequencia, ela segura a mesma queda - e nao a seguinte.
        limpa();
        joga(0, D_D6, 5); joga(0, D_D4, 2); joga(0, D_D6, 6); joga(0, D_D4, 1);
        for (int vez_ = 0; vez_ < 2; vez_++) {
            CONFERE(F[0].ferradura == 2 && F[0].est[0] == V_VALIDO && F[0].est[1] == V_ANULADO && F[0].est[2] == V_ANULADO
                    && F[0].est[3] == V_ANULADO, "Ferradura, sequencia %s: segura a queda do segundo dado, e so ela",
                    vez_ ? "refeita" : "lancada");
            refaz_sequencia(0, F[0].lancados);
        }
        // Se a queda que ela segurou deixa de existir, nao segura outra: a
        // Ventania rola o primeiro (2), o 2 de depois ja nao cai, e a propria
        // Ventania, com 1, cai e leva o 2.
        limpa();
        joga(0, D_D6, 5); joga(0, D_D4, 2);
        joga_com(0, D_VENTANIA, 1, sempre_dois);
        CONFERE(F[0].valor[0] == 2 && F[0].est[0] == V_VALIDO && F[0].est[1] == V_ANULADO && F[0].est[2] == V_ANULADO,
                "Ferradura ja usada: a queda nova nao e segurada (%d %d %d)", F[0].est[0], F[0].est[1], F[0].est[2]);
        // A previa nao gasta a Ferradura: o Espelho vira 2 no fim e cai depois
        // do 3; ela segura o 3 na previa e no desfecho, e so o desfecho marca.
        limpa();
        joga(0, D_D4, 2); joga(0, D_D4, 3); joga(0, D_ESPELHO, 1);
        joga(1, D_D8, 2);
        calcula_desfecho(&pv, false);
        CONFERE(!F[0].ferradura && pv.total[0] == 5, "Ferradura: a previa nao a gasta (marca %d, total %d)", F[0].ferradura, pv.total[0]);
        d = fim();
        CONFERE(F[0].ferradura == 3 && d.total[0] == 5 && d.est[0][1] == V_VALIDO && d.est[0][2] == V_ANULADO,
                "Ferradura no fim: segura o 3 quando o Espelho cai (deu %d)", d.total[0]);
        amul[0] = 0; modo = M_DOIS;

        // Refazer a sequencia da o mesmo que o pouso deu.
        // A Prensa nao vira o dado: o lado 1 vale 3 e segue para cima, e o
        // adesivo que age e o do lado 1 (o do lado 3 fica quieto).
        // O lado 1 com o Papel Carbono: copia o 5.
        modo = M_DESAFIO; amul[0] = AM_BIT(A_PRENSA);
        ad_cola(&J[0].col[1], 1, AD_CARBONO);
        limpa();
        joga_ad(0, 0, 5); joga_ad(0, 1, 1);
        CONFERE(F[0].valor[1] == 5 && F[0].lado[1] == 1 && F[0].copiou[1] && F[0].est[0] == V_VALIDO && F[0].est[1] == V_VALIDO,
                "Prensa, o lado 1 com o Papel Carbono: copia o 5 (valor %d, lado %d, %d %d)", F[0].valor[1], F[0].lado[1], F[0].est[0], F[0].est[1]);
        CONFERE(refaz_igual(0), "Prensa, o lado 1 com o Papel Carbono: refeita, a sequencia muda (valor %d)", F[0].valor[1]);
        // O primeiro da sequencia nao tem o que copiar: fica com o 3 da Prensa.
        limpa();
        joga_ad(0, 1, 1);
        CONFERE(F[0].valor[0] == 3 && F[0].lado[0] == 1 && !F[0].copiou[0] && refaz_igual(0),
                "Prensa, o lado 1 com o Papel Carbono, o primeiro: fica 3 (%d, lado %d)", F[0].valor[0], F[0].lado[0]);
        // O Papel Carbono no lado 3 nao age mais: o dado nao vira para la.
        J[0].col[1] = (peca_t){ .tipo = D_D6 };
        ad_cola(&J[0].col[1], 3, AD_CARBONO);
        limpa();
        joga_ad(0, 0, 5); joga_ad(0, 1, 1);
        CONFERE(F[0].valor[1] == 3 && F[0].lado[1] == 1 && !F[0].copiou[1] && F[0].est[0] == V_ANULADO && F[0].est[1] == V_ANULADO && refaz_igual(0),
                "Prensa, o Papel Carbono no lado 3: o dado nao vira, nao copia (valor %d, lado %d, %d %d)", F[0].valor[1], F[0].lado[1], F[0].est[0], F[0].est[1]);
        // O lado 1 com o Transparente: a sequencia nao ve o dado, nada cai.
        J[0].col[1] = (peca_t){ .tipo = D_D6 };
        ad_cola(&J[0].col[1], 1, AD_TRANSPARENTE);
        limpa();
        joga_ad(0, 0, 5); joga_ad(0, 1, 1); joga_ad(0, 2, 5);
        CONFERE(F[0].valor[1] == 3 && F[0].est[0] == V_VALIDO && F[0].est[1] == V_VALIDO && F[0].est[2] == V_VALIDO,
                "Prensa, o lado 1 com o Transparente: nao cai nem derruba (%d %d %d)", F[0].est[0], F[0].est[1], F[0].est[2]);
        CONFERE(refaz_igual(0), "Prensa, o lado 1 com o Transparente: refeita, a sequencia muda");
        // O lado 1 com o Corretivo: pontua, mas o 2 de depois compara com o 2 de antes.
        J[0].col[1] = (peca_t){ .tipo = D_D6 };
        ad_cola(&J[0].col[1], 1, AD_CORRETIVO);
        limpa();
        joga_ad(0, 0, 2); joga_ad(0, 1, 1); joga_ad(0, 2, 2);
        CONFERE(F[0].valor[1] == 3 && F[0].est[0] == V_VALIDO && F[0].est[1] == V_VALIDO && F[0].est[2] == V_VALIDO,
                "Prensa, o lado 1 com o Corretivo: nao sobe a regua (%d %d %d)", F[0].est[0], F[0].est[1], F[0].est[2]);
        CONFERE(refaz_igual(0), "Prensa, o lado 1 com o Corretivo: refeita, a sequencia muda");
        amul[0] = 0; modo = M_DOIS;
        // O Espelho vira o 4 do oponente, e o lado do 4 tem o Papel Carbono: copia o 5.
        J[0].col[1] = (peca_t){ .tipo = D_ESPELHO };
        ad_cola(&J[0].col[1], 4, AD_CARBONO);
        limpa(); primeiro = 1;
        joga(1, D_D6, 4);
        joga_ad(0, 0, 5); joga_ad(0, 1, 2);
        CONFERE(F[0].valor[1] == 5 && F[0].lado[1] == 4 && F[0].est[0] == V_VALIDO && F[0].est[1] == V_VALIDO,
                "Espelho para o lado do Papel Carbono: copia o 5 (valor %d, %d %d)", F[0].valor[1], F[0].est[0], F[0].est[1]);
        CONFERE(refaz_igual(0), "Espelho para o lado do Papel Carbono: refeita, a sequencia muda (valor %d)", F[0].valor[1]);
        // Copiando 1 ou 2, o Espelho vira de novo o maior do oponente - no pouso e ao refazer.
        limpa(); primeiro = 1;
        joga(1, D_D6, 4);
        joga_ad(0, 0, 2); joga_ad(0, 1, 1);
        CONFERE(F[0].valor[1] == 4 && F[0].lado[1] == 4 && F[0].est[1] == V_VALIDO && refaz_igual(0),
                "Espelho para o lado do Papel Carbono, copiando 2: vira o 4 de novo (valor %d)", F[0].valor[1]);
        // Esperando, ele vira no fim: o lado do 4 tem o Papel Carbono e ele copia o 5.
        limpa();
        joga_ad(0, 0, 5); joga_ad(0, 1, 2);
        joga(1, D_D6, 4);
        calcula_desfecho(&pv, false);
        d = fim();
        CONFERE(F[0].valor[1] == 5 && d.total[0] == 10 && pv.total[0] == 10, "Espelho que vira no fim para o lado do Papel Carbono: 5 + 5 (deu %d, a previa %d)",
                d.total[0], pv.total[0]);
        // O lado do 4 com o Transparente: o Espelho virado nao cai depois do 5.
        J[0].col[1] = (peca_t){ .tipo = D_ESPELHO };
        ad_cola(&J[0].col[1], 4, AD_TRANSPARENTE);
        limpa(); primeiro = 1;
        joga(1, D_D6, 4);
        joga_ad(0, 0, 5); joga_ad(0, 1, 2);
        CONFERE(F[0].valor[1] == 4 && F[0].est[0] == V_VALIDO && F[0].est[1] == V_VALIDO && refaz_igual(0),
                "Espelho para o lado do Transparente: nao cai (%d %d)", F[0].est[0], F[0].est[1]);
        // O Calibre sobe o 4 para 5, e o lado do 5 tem o Papel Carbono: copia o 3 do Calibre.
        J[0].col[1] = (peca_t){ .tipo = D_D6 };
        ad_cola(&J[0].col[1], 5, AD_CARBONO);
        limpa(); primeiro = 0;
        joga(0, D_CALIBRE, 3); joga_ad_com(0, 1, 4, sempre_dois);
        CONFERE(F[0].valor[1] == 3 && F[0].lado[1] == 5 && F[0].copiou[1] && F[0].est[1] == V_VALIDO && refaz_igual(0),
                "Calibre para o lado do Papel Carbono: copia o 3 (valor %d)", F[0].valor[1]);
        // O lado do 5 com o Corretivo: o 4 de depois compara com o 3 do Calibre.
        J[0].col[1] = (peca_t){ .tipo = D_D6 };
        ad_cola(&J[0].col[1], 5, AD_CORRETIVO);
        limpa();
        joga(0, D_CALIBRE, 3); joga_ad_com(0, 1, 4, sempre_dois); joga_ad(0, 2, 4);
        CONFERE(F[0].valor[1] == 5 && F[0].est[1] == V_VALIDO && F[0].est[2] == V_VALIDO && refaz_igual(0),
                "Calibre para o lado do Corretivo: nao sobe a regua (%d %d)", F[0].est[1], F[0].est[2]);
        // O Eco vira o 2 do primeiro dado, e o lado do 2 tem o Transparente: nao cai depois do 5.
        J[0].col[1] = (peca_t){ .tipo = D_ECO };
        ad_cola(&J[0].col[1], 2, AD_TRANSPARENTE);
        limpa();
        joga_ad(0, 0, 2); joga_ad(0, 2, 5); joga_ad(0, 1, 6);
        CONFERE(F[0].valor[2] == 2 && F[0].est[1] == V_VALIDO && F[0].est[2] == V_VALIDO && refaz_igual(0),
                "Eco para o lado do Transparente: nao cai (%d %d)", F[0].est[1], F[0].est[2]);
        // O Gemeo e o Digital, o mesmo: o lado novo com o Corretivo nao sobe a regua.
        J[0].col[1] = (peca_t){ .tipo = D_GEMEO };
        ad_cola(&J[0].col[1], 4, AD_CORRETIVO);
        limpa();
        joga_ad(0, 0, 4); joga_ad(0, 1, 1); joga_ad(0, 2, 4);
        CONFERE(F[0].valor[1] == 4 && F[0].lado[1] == 4 && F[0].est[2] == V_VALIDO && refaz_igual(0), "Gemeo para o lado do Corretivo (%d)", F[0].est[2]);
        // O Digital tem um lado so (o "- -"), sempre para cima: o adesivo
        // dele age em todo lance, acenda o que acender.
        J[0].col[1] = (peca_t){ .tipo = D_DIGITAL };
        ad_cola(&J[0].col[1], 1, AD_CORRETIVO);
        for (int x = 1; x <= 6; x++) {
            limpa();
            joga_ad(0, 0, 4); joga_ad(0, 1, x); joga_ad(0, 2, 4);
            CONFERE(F[0].valor[1] == 5 && F[0].lado[1] == 1 && F[0].est[1] == V_VALIDO && F[0].est[2] == V_VALIDO && refaz_igual(0),
                    "Digital com o Corretivo no lado unico (lance escondido %d): o 4 de depois vale (%d %d, lado %d)",
                    x, F[0].est[1], F[0].est[2], F[0].lado[1]);
        }
        CONFERE(ad_lado_min(D_DIGITAL) == 1 && ad_lado_max(D_DIGITAL) == 1 && ad_n_lados(D_DIGITAL) == 1
                && !ad_cabe(&J[0].col[1]) && ad_oposto(D_DIGITAL, 1) == 1, "Digital: um lado so para adesivo");
        CONFERE(!strcmp(lado_txt(D_DIGITAL, 1), "- -") && !strcmp(lado_txt(D_VAZIO, 1), "0") && !strcmp(lado_txt(D_D6, 4), "4")
                && !strcmp(lado_txt(-1, 7), "7") && lado_mostra(D_DIGITAL, 1) == LADO_TRACOS,
                "o lado do Digital se le \"- -\" (%s)", lado_txt(D_DIGITAL, 1));
        // O Remendo no lado unico: acende +2 (depois do 4, o 7; primeiro, o 3);
        // o lance escondido nao muda (o 1 segue 1).
        ad_cola(&J[0].col[1], 1, AD_NADA); ad_cola(&J[0].col[1], 1, AD_REMENDO);
        limpa();
        joga_ad(0, 0, 4); joga_ad(0, 1, 1);
        CONFERE(F[0].valor[1] == 7 && F[0].cru[1] == 1 && F[0].est[1] == V_VALIDO,
                "Digital com Remendo depois do 4: acende 7 (%d, escondido %d)", F[0].valor[1], F[0].cru[1]);
        limpa();
        joga_ad(0, 1, 5);
        CONFERE(F[0].valor[0] == 3, "Digital com Remendo abrindo a sequencia: acende 3 (%d)", F[0].valor[0]);
        {   // e no lance de verdade: o escondido e o sorteado (so a Prensa o muda)
            int menor, lado, antes;
            lance_prensa = false;
            int x = sorteia_peca(D_DIGITAL, 0, &J[0].col[1], sempre_um, &menor, &lado, &antes);
            CONFERE(x == 1 && lado == 1, "Digital com Remendo: o lance escondido 1 segue 1 (%d, lado %d)", x, lado);
        }
        // A pane: Reflexivo, Chumbo, Avesso ou Papel Bomba no lado unico. O
        // visor mostra BUG, vale 0, nao cai e a sequencia nao o ve: o 3 de
        // depois compara com o 4 de antes dele (como sem o Digital).
        {
            limpa(); joga_ad(0, 0, 4); joga_ad(0, 2, 3);
            uint8_t e0 = F[0].est[0], e1 = F[0].est[1];
            static const uint8_t BUGA[4] = { AD_REFLEXIVO, AD_CHUMBO, AD_AVESSO, AD_BOMBA };
            for (int b = 0; b < 4; b++) {
                ad_cola(&J[0].col[1], 1, BUGA[b]);
                limpa();
                joga_ad(0, 0, 4); joga_ad(0, 1, 2); joga_ad(0, 2, 3);
                d = fim();
                CONFERE(digital_bugado(0, 1) && F[0].valor[1] == 0 && F[0].cru[1] == 0 && d.est[0][1] == V_VALIDO
                        && F[0].est[0] == e0 && F[0].est[2] == e1 && refaz_igual(0),
                        "Digital com %s: BUG, vale 0 e a sequencia nao o ve (%d %d %d; sem ele %d %d)", ADESIVO[BUGA[b]].nome,
                        F[0].est[0], F[0].est[1], F[0].est[2], e0, e1);
                limpa();
                joga_ad(0, 0, 4); joga_ad(0, 1, 2); joga_ad(0, 2, 5);
                CONFERE(F[0].est[0] == V_VALIDO && F[0].est[2] == V_VALIDO, "Digital com %s: o 5 depois do 4 vale", ADESIVO[BUGA[b]].nome);
                lance_t l = lanca_peca(D_DIGITAL, 0, &J[0].col[1], sempre_um);
                CONFERE(!l.reflete && !l.bomba && l.lado == 1, "Digital com %s: nao rola de novo", ADESIVO[BUGA[b]].nome);
            }
            CONFERE(!digital_com_bug(&(peca_t){ .tipo = D_D6, .ad = { AD_AVESSO } }) && ad_buga_digital(AD_BOMBA)
                    && !ad_buga_digital(AD_REMENDO), "so o Digital da pane, e so com os quatro");
            // Com pane, nao ganha bonus nenhum: o Dado Pesado (+1 nos d6) passa
            // por ele, e o Martir caido da +2 so nos que valem de verdade.
            int modo0 = modo; amul_t am0 = amul[0];
            modo = M_DESAFIO; amul[0] = AM_BIT(A_PESADO);
            limpa(); joga_ad(0, 0, 4); joga_ad(0, 1, 2); d = fim();
            CONFERE(d.total[0] == 5 && F[0].bonus[1] == 0, "Digital com BUG e o Dado Pesado: so o d6 ganha (total %d, bonus %d)",
                    d.total[0], F[0].bonus[1]);
            amul[0] = am0; modo = modo0;
            limpa(); joga_ad(0, 0, 4); joga_ad(0, 1, 2); joga(0, D_MARTIR, 1); d = fim();
            CONFERE(d.est[0][1] == V_VALIDO && d.total[0] == 0, "Digital com BUG e o Martir caido: nada para ele (total %d)", d.total[0]);
            limpa(); joga_ad(0, 0, 4); joga_ad(0, 1, 2); joga(0, D_CAPITAO, 5); d = fim();
            CONFERE(d.total[0] == 4 + 5 + 2, "Digital com BUG e o Capitao: conta 2 dados, nao 3 (total %d)", d.total[0]);
            limpa(); joga_ad(0, 0, 4); joga_ad(0, 1, 2); joga(0, D_D6, 5); joga(0, D_TRENO, 6); d = fim();
            CONFERE(d.bonus[0][0] == 1 && d.bonus[0][1] == 0 && d.bonus[0][2] == 2,
                    "Treno passa pelo Digital com BUG: +1 e +2 (%d %d %d)", d.bonus[0][0], d.bonus[0][1], d.bonus[0][2]);
            limpa(); joga_ad(0, 0, 4); joga_ad(0, 1, 2); joga(0, D_HEXA, 5); d = fim();
            CONFERE(d.total[0] == 4 + 5 + 2, "Hexa nao conta o Digital com BUG (total %d)", d.total[0]);
            // O Eco pula o Digital com pane: sem outro antes, fica com o que rolou.
            limpa(); joga_ad(0, 1, 2); joga(0, D_ECO, 5);
            CONFERE(F[0].valor[1] == 5, "Eco depois do Digital com BUG: fica com o 5 (%d)", F[0].valor[1]);
            limpa(); joga_ad(0, 0, 3); joga_ad(0, 1, 2); joga(0, D_ECO, 5);
            CONFERE(F[0].valor[2] == 3, "Eco depois do 3 e do Digital com BUG: copia o 3 (%d)", F[0].valor[2]);
            // A Ficha Coringa do oponente pula o Digital com pane: vira o 5 de antes dele.
            peca_t c10 = J[1].col[0], c11 = J[1].col[1];
            J[1].col[0] = (peca_t){ .tipo = D_D6 }; J[1].col[1] = (peca_t){ .tipo = D_FICHA_CORINGA };
            limpa();
            joga_ad(0, 0, 5); joga_ad(0, 1, 2);
            joga_ad(1, 0, 4); joga_espera(1, 1, 3);
            d = fim();
            CONFERE(F[1].valor[1] == 5 && d.est[1][0] == V_VALIDO && d.est[1][1] == V_VALIDO,
                    "Ficha Coringa pula o Digital com BUG: vira o 5 (%d; est %d %d)", F[1].valor[1], d.est[1][0], d.est[1][1]);
            J[1].col[0] = c10; J[1].col[1] = c11;
        }
        ad_cola(&J[0].col[1], 1, AD_CORRETIVO);
        {   // a run salva de antes: fica o adesivo do lado mais baixo, no lado unico; os outros somem
            peca_t pd = { .tipo = D_DIGITAL }, p6 = { .tipo = D_D6 };
            ad_cola(&pd, 3, AD_ETIQUETA); ad_cola(&pd, 5, AD_CONFETE);
            ad_cola(&p6, 3, AD_ETIQUETA); ad_cola(&p6, 5, AD_CONFETE);
            aposenta_peca(&pd); aposenta_peca(&p6);
            CONFERE(ad_no_lado(&pd, 1) == AD_ETIQUETA && ad_quantos(&pd) == 1
                    && ad_no_lado(&p6, 3) == AD_ETIQUETA && ad_no_lado(&p6, 5) == AD_CONFETE && ad_quantos(&p6) == 2,
                    "Digital de antes: fica o Etiqueta no lado unico (%d, %d adesivos)", ad_no_lado(&pd, 1), ad_quantos(&pd));
            peca_t pv = { .tipo = D_DIGITAL };
            aposenta_peca(&pv);
            CONFERE(ad_quantos(&pv) == 0, "Digital de antes sem adesivo: continua sem");
        }
        J[0].col[1] = (peca_t){ .tipo = D_D6 };

        // A Rede vale sempre no ultimo dado da sequencia: o 3o de tres, o 5o
        // de cinco (com o Bis) - e nao no 4o de cinco.
        modo = M_DESAFIO; amul[0] = AM_BIT(A_REDE);
        limpa();
        joga(0, D_D6, 3); joga(0, D_D6, 5); joga(0, D_D6, 2);
        CONFERE(F[0].est[1] == V_VALIDO && F[0].est[2] == V_ANULADO, "Rede numa sequencia de tres: vale no 3o (%d %d)", F[0].est[1], F[0].est[2]);
        limpa();
        joga(0, D_D6, 1); joga(0, D_D6, 2); joga(0, D_D6, 3); joga(0, D_D6, 5); joga(0, D_D6, 2);
        CONFERE(F[0].est[3] == V_VALIDO && F[0].est[4] == V_ANULADO, "Rede numa sequencia de cinco: vale no 5o (%d %d)", F[0].est[3], F[0].est[4]);
        // Parando antes de lancar todos, os que sobram saem da mesa e a Rede
        // passa a valer no ultimo lancado: a sequencia e refeita com ela. O
        // pouso (parando ali), a previa e o desfecho dao o mesmo.
        limpa(); primeiro = 1;
        joga(1, D_D6, 6);
        joga(0, D_D6, 5);
        F[0].tipo[1] = D_D6; F[0].cru[1] = F[0].valor[1] = 2;
        F[0].n = 4; F[0].lancados = 2;                  // montou quatro dados; este e o segundo
        aplica_regra(0, 1);
        CONFERE(F[0].est[0] == V_ANULADO && F[0].est[1] == V_ANULADO, "Rede no meio da sequencia: nao vale ainda (%d %d)", F[0].est[0], F[0].est[1]);
        calcula_desfecho(&pv, false);
        CONFERE(F[0].n == 4 && F[0].est[0] == V_ANULADO, "Rede: a previa nao mexe na mesa (n %d)", F[0].n);
        CONFERE(pv.total[0] == 5 && pv.est[0][0] == V_VALIDO, "Rede: a previa de quem para agora ja conta com ela (deu %d)", pv.total[0]);
        vez = 0; J[0].n_mao = 0;
        descarta_sobras(0);
        CONFERE(F[0].n == 2 && F[0].est[0] == V_VALIDO && F[0].est[1] == V_ANULADO && F[0].pontos == 5,
                "Rede, parando antes do fim: vale no ultimo lancado (%d %d, %d pontos)", F[0].est[0], F[0].est[1], F[0].pontos);
        d = fim();
        CONFERE(d.total[0] == 5 && d.est[0][0] == V_VALIDO && d.est[0][1] == V_ANULADO && pv.total[0] == d.total[0],
                "Rede, parando antes do fim: o desfecho da o mesmo (deu %d, a previa %d)", d.total[0], pv.total[0]);
        // Lancando todos, o segundo dado nao era o ultimo: a Rede nao o segura.
        limpa();
        joga(0, D_D6, 5);
        F[0].tipo[1] = D_D6; F[0].cru[1] = F[0].valor[1] = 2;
        F[0].n = 3; F[0].lancados = 2;
        aplica_regra(0, 1);
        F[0].tipo[2] = D_D6; F[0].cru[2] = F[0].valor[2] = 4; F[0].lancados = 3;
        aplica_regra(0, 2);
        vez = 0;
        descarta_sobras(0);
        d = fim();
        CONFERE(d.est[0][0] == V_ANULADO && d.est[0][1] == V_ANULADO && d.total[0] == 4, "Rede, lancando todos: so vale no ultimo (deu %d)", d.total[0]);
        // Um Terremoto anulado no meio da sequencia volta a valer se o dono
        // parar ali (a Rede o segura) e entao treme: o fim depende da sorte.
        limpa(); primeiro = 1;
        joga(1, D_D12, 10);
        joga(0, D_TERREMOTO, 7);
        F[0].tipo[1] = D_D6; F[0].cru[1] = F[0].valor[1] = 4;
        F[0].n = 3; F[0].lancados = 2;
        aplica_regra(0, 1);
        CONFERE(F[0].est[0] == V_ANULADO && !tremor_na_mesa(), "Rede e Terremoto: a mesa do teste");
        CONFERE(fim_incerto() && !ja_vence(0), "Rede e Terremoto que volta a valer ao parar: o fim depende da sorte");
        CONFERE(F[0].n == 3 && F[0].est[0] == V_ANULADO, "Rede e Terremoto: fim_incerto nao mexe na mesa");
        amul[0] = 0; modo = M_DOIS;

        amul[0] = am0; amul[1] = am1; modo = modo0; reg_op = reg0; rodada = rodada0;
        J[0] = g0; J[1] = g1;
        limpa();
    }

    achados_desfecho();
    achados_previa();
    prensa_regras();
    mesa_em_movimento();
    escuro_por_tabela();

    // A carga dos sons sob demanda (sons_precisos.inc): o jogo diz ao PC que
    // sons a cena pode pedir. Os de todo dia, sempre; os de um dado, de um
    // adesivo e de um acabamento, so com ele numa das bolsas ou na fila.
    {
        uint8_t qs[SOM_N], qr[SOM_ROLAS];
        limpa();
        modo = M_DOIS; fase = F_ORDEM;
        J[0].n_col = J[1].n_col = 0;
        n_voo = 0;
        material_j[0] = material_j[1] = MAT_MARFIM;
        int l = dado_sons_precisos(qs, qr);
        CONFERE(qs[SOM_TIQUE] && qs[SOM_POUSA] && qs[SOM_BATE] && qs[SOM_FICHA] && qs[SOM_VALIDO] && qs[SOM_ANULA]
                && qs[SOM_FIM] && qs[SOM_DERROTA] && qs[SOM_MENU_PASSA] && qr[SOM_ROLA_FELTRO],
                "sons precisos: os de todo dia ficam sempre na memoria");
        CONFERE(!qs[SOM_LASER] && !qs[SOM_AD_BIS] && !qs[SOM_AD_COLA] && !qs[SOM_POUSA_METAL] && !qs[SOM_VAMPIRO]
                && !qr[SOM_ROLA_METAL] && !l, "sons precisos: sem dados especiais, nenhum som deles (lacos %d)", l);
        J[1].col[0] = nova_peca(D_LASER);           // o oponente traz um Laser: o raio, a assinatura e o metal
        J[1].n_col = 1;
        l = dado_sons_precisos(qs, qr);
        CONFERE(qs[SOM_LASER] && qs[SOM_AS_RETA] && qs[SOM_POUSA_METAL] && qs[SOM_BATE_METAL] && qs[SOM_BATE_DADO_METAL]
                && qr[SOM_ROLA_METAL], "sons precisos: o Laser do oponente traz o raio, a assinatura e o metal");
        CONFERE(!qs[SOM_POUSA_VIDRO] && !qs[SOM_AD_BIS] && !(l & SONS_LACO_MOEDA), "sons precisos: o Laser nao traz o vidro nem adesivo nem a moeda");
        J[0].col[0] = nova_peca(D_SORTE);           // voce, uma ficha (rola como moeda) com um adesivo num lado
        J[0].col[0].ad[1] = AD_BIS;
        J[0].n_col = 1;
        l = dado_sons_precisos(qs, qr);
        CONFERE(qs[SOM_AD_BIS] && qs[SOM_AD_COLA] && (l & SONS_LACO_MOEDA) && qs[SOM_LASER],
                "sons precisos: a ficha com o Bis traz o som do adesivo e a moeda rolando (lacos %d)", l);
        J[0].n_col = J[1].n_col = 0;                // o que esta na fila conta, mesmo fora das bolsas (mudou de forma)
        F[0].tipo[0] = D_VAMPIRO; F[0].n = 1;
        dado_sons_precisos(qs, qr);
        CONFERE(qs[SOM_VAMPIRO] && qs[SOM_AS_ASAS] && !qs[SOM_LASER], "sons precisos: o Vampiro na fila traz os sons dele");
        // O material dos dados comuns de cada lado.
        limpa();
        J[0].col[0] = nova_peca(D_D6); J[0].n_col = 1;
        for (int m = 0; m < MAT_N; m++) {
            material_j[0] = (uint8_t)m;
            dado_sons_precisos(qs, qr);
            const acabamento_t *ac = &ACAB[ACAB_MAT[m]];
            CONFERE(qs[ac->som_pousa] && qs[ac->som_bate] && qs[ac->som_bate_dado] && (ac->rola == SOM_ROLA_FELTRO || qr[ac->rola]),
                    "sons precisos: o material %d dos dados comuns traz o pouso, as batidas e o laco dele", m);
        }
        material_j[0] = MAT_MARFIM;
        // Todo som sob demanda tem quem o peca: juntando todos os dados, todos
        // os adesivos e a run, nenhum fica de fora (um som novo posto na faixa
        // sob demanda sem regra em sp_dado/sp_adesivo so tocaria com engasgo).
        uint8_t todos[SOM_N] = { 0 }, rolas[SOM_ROLAS] = { 0 };
        int modo_antes = modo;
        for (int t = 0; t < D_N; t++)
            for (int m = 0; m < MAT_N; m += (acab_comum(t) ? 1 : MAT_N)) {
                material_j[0] = (uint8_t)m;
                J[0].col[0] = nova_peca(t);
                dado_sons_precisos(qs, qr);
                for (int s = 0; s < SOM_N; s++) todos[s] |= qs[s];
                for (int q = 0; q < SOM_ROLAS; q++) rolas[q] |= qr[q];
            }
        material_j[0] = MAT_MARFIM;
        for (int a = AD_NADA + 1; a < AD_N; a++) {
            J[0].col[0] = nova_peca(D_D6);
            J[0].col[0].ad[0] = (uint8_t)a;
            dado_sons_precisos(qs, qr);
            for (int s = 0; s < SOM_N; s++) todos[s] |= qs[s];
        }
        J[0].n_col = 0;
        modo = M_DESAFIO;
        l = dado_sons_precisos(qs, qr);
        for (int s = 0; s < SOM_N; s++) todos[s] |= qs[s];
        CONFERE((l & SONS_LACO_MOTOR) && (l & SONS_LACO_GIRO), "sons precisos: na run, o motor do elevador e o giro da roleta (lacos %d)", l);
        modo = modo_antes;
        for (int s = 0; s < SOM_N; s++) CONFERE(todos[s], "sons precisos: o som %d e sob demanda e nenhum dado ou adesivo o pede", s);
        for (int q = 0; q < SOM_ROLAS; q++) CONFERE(rolas[q], "sons precisos: o laco de rolar %d nao e pedido por nenhum dado", q);
        limpa();
    }
    // O medidor de quadros: a linha do painel do som (os lados trocam, como
    // as outras opcoes; o toque e o clique chegam como TECLA_SOM) e fica guardado.
    {
        salva_apaga("medidor");
        medidor_lido = false;
        medidor_le();
        CONFERE(!dado_medidor(), "medidor de quadros: desligado para quem nunca ligou");
        som_abre();
        som_cur = som_linha_de(OP_MEDIDOR);
        som_tecla(KEY_RIGHT);
        char b[8];
        CONFERE(dado_medidor() && salva_le("medidor", b, sizeof b) == 1 && b[0] == '1', "medidor de quadros: o lado direito liga e guarda");
        medidor_lido = false; medidor_on = false;
        medidor_le();
        CONFERE(dado_medidor(), "medidor de quadros: volta ligado na proxima vez");
        som_tecla(TECLA_SOM);                        // o toque (ou o clique) na linha
        CONFERE(!dado_medidor() && salva_le("medidor", b, sizeof b) == 1 && b[0] == '0', "medidor de quadros: o toque na linha desliga e guarda");
        som_aberto = false;
        salva_apaga("medidor");
    }
    // O painel de opcoes: a velocidade e uma linha dele (os lados andam para
    // os dois lados e guardam; o V continua trocando); a tela cheia e o
    // tamanho da mesa so aparecem quando a plataforma os entrega (dado_janela),
    // e a velocidade some numa partida online.
    {
        jt_cheia = false; jt_mesa = 100;
        int modo_antes = modo, fase_antes = fase, vel_antes = velocidade;
        char b[8];
        modo = M_DESAFIO; fase = F_ORDEM;
        dado_janela(NULL);
        CONFERE(som_linha_de(OP_TELA_CHEIA) < 0 && som_linha_de(OP_MESA) < 0, "opcoes: sem a plataforma, a tela cheia e a mesa nao aparecem");
        CONFERE(som_linha_de(OP_VELOCIDADE) == SOM_CANAIS, "opcoes: a velocidade e a primeira depois dos volumes (%d)", som_linha_de(OP_VELOCIDADE));
        dado_janela_t jn = { jt_e_cheia, jt_alterna, jt_mesa_agora, jt_muda };
        dado_janela(&jn);
        CONFERE(som_linha_de(OP_TELA_CHEIA) > 0 && som_linha_de(OP_MESA) == som_linha_de(OP_TELA_CHEIA) + 1, "opcoes: com a plataforma, a tela cheia e a mesa");
        som_abre();
        velocidade = VEL_NORMAL;
        som_cur = som_linha_de(OP_VELOCIDADE);
        som_tecla(KEY_RIGHT);
        CONFERE(velocidade == VEL_MEDIA && salva_le("vel", b, sizeof b) == 1 && b[0] == VEL_GRAVA[VEL_MEDIA], "opcoes: o lado direito passa a velocidade e guarda (%d)", velocidade);
        som_tecla(KEY_LEFT); som_tecla(KEY_LEFT);
        CONFERE(velocidade == VEL_RAPIDA, "opcoes: o lado esquerdo volta a velocidade, dando a volta (%d)", velocidade);
        som_cur = som_linha_de(OP_TELA_CHEIA);
        som_tecla(KEY_RIGHT);
        CONFERE(jt_cheia, "opcoes: a tela cheia liga pelo painel");
        som_tecla(TECLA_SOM);
        CONFERE(!jt_cheia, "opcoes: e desliga pelo clique na linha");
        som_cur = som_linha_de(OP_MESA);
        som_tecla(KEY_LEFT); som_tecla(KEY_LEFT);
        CONFERE(jt_mesa == 90, "opcoes: o lado esquerdo diminui a mesa de 5 em 5 (%d)", jt_mesa);
        som_tecla(KEY_RIGHT);
        CONFERE(jt_mesa == 95, "opcoes: o lado direito aumenta a mesa (%d)", jt_mesa);
        som_tecla(KEY_DOWN); som_tecla(KEY_DOWN); som_tecla(KEY_DOWN); som_tecla(KEY_DOWN);
        CONFERE(som_cur == SOM_CANAIS + som_opcoes((int[OP_N]){ 0 }) - 1, "opcoes: o cursor para na ultima linha (%d)", som_cur);
        modo = M_ONLINE;                             // a partida online: sem a linha da velocidade
        CONFERE(som_linha_de(OP_VELOCIDADE) < 0 && som_linha_de(OP_LETRA) == SOM_CANAIS, "opcoes: no online a velocidade nao aparece");
        dado_desenha();
        CONFERE(som_cur < SOM_CANAIS + som_opcoes((int[OP_N]){ 0 }), "opcoes: o cursor nao fica fora do painel quando uma linha some (%d)", som_cur);
        som_tecla(KEY_BKSP);
        CONFERE(!som_aberto, "opcoes: o BACKSPACE (o B do controle) fecha o painel");
        // O V (o RB do controle) continua trocando, com o aviso.
        modo = M_DESAFIO; velocidade = VEL_NORMAL; t_aviso_vel = 0;
        t_elev = t_virada = t_anuncio = t_misterio = 0; t_cort = -1; bolsa_pop = -1; detalhe = -1;   // (o que os testes de antes deixaram na tela)
        manda_tecla('v');
        CONFERE(velocidade == VEL_MEDIA && t_aviso_vel > 0, "o V continua trocando a velocidade (%d)", velocidade);
        t_aviso_vel = 0;
        velocidade = vel_antes;
        { char g[2] = { VEL_GRAVA[velocidade], 0 }; salva_grava("vel", g); }
        dado_janela(NULL);
        modo = modo_antes; fase = fase_antes;
    }
    // O Porquinho na loja: e um item das setas (o controle chega nele) e
    // quebrar pede sempre a confirmacao, com o foco no "nao" - pelo Q, pelo
    // ENTER nele ou pelo clique.
    {
        salva_apaga("desafio");
        snprintf(perfis[0].nome, sizeof perfis[0].nome, "TESTE"); perfil_atual = 0; perfis_lidos = true;
        perfis[0].bolsas = BOLSAS_TODAS;
        des_dif = 1; des_bolsa = B_PORCO; des_nova_run(); amuleto_escolhido(0);
        run.porco = 6; run.moedas = 5;
        abre_loja_run();
        t_elev = t_virada = t_anuncio = t_misterio = 0; t_cort = -1; t_luz = 0; bolsa_pop = -1; detalhe = -1;
        CONFERE(fase == F_RLOJA && porco_inteiro() && lj_n_itens() == lj_item_porco() + 1, "Porquinho: e o ultimo item da loja (%d de %d)", lj_item_porco(), lj_n_itens());
        dado_desenha();
        cursor = lj_item_tira();
        manda_tecla(KEY_RIGHT);
        CONFERE(cursor == lj_item_porco(), "Porquinho: as setas chegam nele (%d)", cursor);
        manda_tecla(KEY_ENTER);
        CONFERE(porco_perg_aberta() && lj_porco_cur == 1 && run.porco == 6 && !run.porco_quebrou, "Porquinho: ENTER nele so pergunta, com o foco no nao");
        manda_tecla(KEY_ENTER);
        CONFERE(!porco_perg_aberta() && run.porco == 6 && run.moedas == 5 && porco_inteiro(), "Porquinho: responder nao deixa tudo como estava");
        manda_tecla('q');
        CONFERE(porco_perg_aberta() && porco_inteiro(), "Porquinho: o Q tambem so pergunta");
        manda_tecla(KEY_ESC);
        CONFERE(!porco_perg_aberta() && porco_inteiro() && t_sair < 0, "Porquinho: o ESC fecha a pergunta (e nao pede para sair)");
        manda_tecla('q');
        manda_tecla(KEY_TAB);
        CONFERE(!porco_perg_aberta() && porco_inteiro() && fase == F_RLOJA, "Porquinho: o TAB na pergunta e nao (e nao sai da loja)");
        // O clique (e o toque) no porco: a pergunta; o clique no "sim" quebra.
        dado_desenha();
        dado_mouse(MESA_X0 + 108, MESA_Y0 + 24, 3);
        CONFERE(porco_perg_aberta() && porco_inteiro(), "Porquinho: um toque nele so pergunta");
        dado_desenha();
        dado_mouse(MESA_X0 + 108, MESA_Y0 + 24, 3);     // outro toque no mesmo lugar: fora dos botoes, nada
        CONFERE(porco_perg_aberta() && porco_inteiro(), "Porquinho: o toque repetido no porco nao responde");
        manda_tecla(KEY_RIGHT);
        CONFERE(lj_porco_cur == 1, "Porquinho: a direita fica no nao (sem dar a volta)");
        manda_tecla(KEY_LEFT);
        CONFERE(lj_porco_cur == 0, "Porquinho: a esquerda vai ao sim");
        manda_tecla(KEY_LEFT);
        CONFERE(lj_porco_cur == 0, "Porquinho: a esquerda segurada fica no sim");
        manda_tecla(KEY_ENTER);
        CONFERE(!porco_perg_aberta() && run.porco_quebrou && run.moedas == 11 && !run.porco, "Porquinho: o sim quebra (%d moedas)", run.moedas);
        CONFERE(cursor < lj_n_itens() && lj_n_itens() == lj_item_tira() + 1, "Porquinho: quebrado, sai das setas (%d de %d)", cursor, lj_n_itens());
        manda_tecla('q');
        CONFERE(!porco_perg_aberta(), "Porquinho: quebrado, o Q nao pergunta mais");
        // Vazio: avisa, sem perguntar.
        des_bolsa = B_PORCO; des_nova_run(); amuleto_escolhido(0); run.porco = 0; abre_loja_run();
        t_elev = t_virada = t_anuncio = t_misterio = 0; t_cort = -1; t_luz = 0; bolsa_pop = -1; detalhe = -1;
        manda_tecla('q');
        CONFERE(!porco_perg_aberta() && t_lj_aviso > 0 && porco_inteiro(), "Porquinho vazio: so o aviso");
        t_porco = 0;
        salva_apaga("desafio");
        fase = F_ABERTURA; modo = M_UM;
    }
    // A Colecao: cima e baixo pulam a pagina inteira (15 pecas), na mesma
    // casa, dando a volta; a secao troca pelo TAB, pelo V e pelo X (o Y, o RB
    // e o LB do controle), e o V ali nao mexe na velocidade.
    {
        CONFERE(cat_pula_pagina(0, 114, 15, 1) == 15 && cat_pula_pagina(32, 114, 15, 1) == 47, "colecao: a pagina seguinte, na mesma casa");
        CONFERE(cat_pula_pagina(100, 114, 15, 1) == 113, "colecao: a ultima pagina, mais curta, para na ultima peca (%d)", cat_pula_pagina(100, 114, 15, 1));
        CONFERE(cat_pula_pagina(107, 114, 15, 1) == 2 && cat_pula_pagina(2, 114, 15, -1) == 107, "colecao: da a volta nas duas pontas");
        CONFERE(cat_pula_pagina(4, 12, 15, 1) == 4 && cat_pula_pagina(4, 12, 15, -1) == 4, "colecao: com uma pagina so, nao anda");
        int vel_antes = velocidade, fase_antes = fase;
        fase = F_CATALOGO; cat_sec = 0; cat_i = 3; t_sair = -1;
        manda_tecla(KEY_DOWN);
        CONFERE(cat_sec == 0 && cat_i == 3 + FIL_N, "colecao: baixo pula a pagina e fica na secao (%d, secao %d)", cat_i, cat_sec);
        manda_tecla(KEY_UP);
        CONFERE(cat_i == 3, "colecao: cima volta a pagina (%d)", cat_i);
        manda_tecla(KEY_RIGHT);
        CONFERE(cat_i == 4, "colecao: os lados continuam de um em um (%d)", cat_i);
        manda_tecla('v');
        CONFERE(cat_sec == 1 && velocidade == vel_antes, "colecao: o V passa a secao e nao mexe na velocidade (%d)", cat_sec);
        manda_tecla('x');
        manda_tecla('x');
        CONFERE(cat_sec == 3, "colecao: o X volta a secao, dando a volta (%d)", cat_sec);
        manda_tecla(KEY_TAB);
        CONFERE(cat_sec == 0, "colecao: o TAB passa a secao (%d)", cat_sec);
        cat_i = 0; fase = fase_antes;
    }

    // O olhar do oponente: so o retrato dele na faixa da mesa olha em volta; os
    // outros (o mapa, a loja, o fim) olham sempre para a frente. Falando ou
    // reagindo, olha para voce; montando a fila, para baixo; atras do dado que
    // rola; de lado um instante depois de perder a rodada.
    {
        int modo_v = modo, fase_v = fase, vez_v = vez, perso_v = fala_perso, nv_v = n_voo, quem_v = res_quem;
        float tf_v = t_fase;
        modo = M_DESAFIO; fala_perso = 0; t_fala = 0; t_reacao = 0; humor[1] = -1; retrato_ex = -1;
        fase = F_ORDEM; vez = 1;
        CONFERE(olhar_agora() == OL_BAIXO, "olhar: montando a fila dele, para baixo (%d)", olhar_agora());
        vez = 0;
        CONFERE(olhar_agora() == OL_FRENTE, "olhar: na sua vez de montar, para voce (%d)", olhar_agora());
        fase = F_ROLANDO; n_voo = 1; voo[0].x = 500; voo[0].y = 60;
        CONFERE(olhar_agora() == OL_DIR, "olhar: o dado rolando longe, a direita (%d)", olhar_agora());
        voo[0].x = 80; voo[0].y = 200;
        CONFERE(olhar_agora() == OL_BAIXO, "olhar: o dado rolando embaixo dele (%d)", olhar_agora());
        voo[0].x = 300; voo[0].y = 200;
        CONFERE(olhar_agora() == OL_BAIXO_DIR, "olhar: o dado no meio da mesa (%d)", olhar_agora());
        t_reacao = 1;
        CONFERE(olhar_agora() == OL_FRENTE, "olhar: reagindo, para voce (%d)", olhar_agora());
        t_reacao = 0; t_fala = 2;
        CONFERE(olhar_agora() == OL_FRENTE, "olhar: falando, para voce (%d)", olhar_agora());
        t_fala = 0; n_voo = 0;
        fase = F_RESULTADO; res_quem = 0; t_fase = 1;
        CONFERE(olhar_agora() == OL_ESQ, "olhar: perdeu a rodada, desvia (%d)", olhar_agora());
        t_fase = 2.5f;
        CONFERE(olhar_agora() == OL_FRENTE, "olhar: e volta a olhar para voce (%d)", olhar_agora());
        res_quem = 1; t_fase = 1;
        CONFERE(olhar_agora() == OL_FRENTE, "olhar: ganhou a rodada, nao desvia (%d)", olhar_agora());
        // Fora da faixa, o mesmo retrato olha para a frente; na faixa, olha (o
        // Monge, de olhos fechados, nao tem pupila para mexer).
        fase = F_ORDEM; vez = 1;
        retrato(0, 0, 2, 0, 1.0f, false, 0, RT_H);
        CONFERE(rosto_olhar == OL_FRENTE && rosto_olhou == OL_FRENTE, "olhar: fora da faixa, sempre para a frente (%d)", rosto_olhar);
        olhar_na_faixa = true;
        retrato(0, 0, 2, 0, 1.0f, false, 0, RT_H);
        CONFERE(rosto_olhou == OL_BAIXO && olho_baixo() && olho_px(0) == 8 && olho_px(1) == 11, "olhar: na faixa, para baixo (%d)", rosto_olhou);
        fala_perso = 13;
        retrato(0, 0, 2, 13, 0.5f, false, 0, RT_H);
        CONFERE(rosto_olhou == OL_FRENTE, "olhar: o Monge de olhos fechados nao mexe a pupila (%d)", rosto_olhou);
        olhar_na_faixa = false;
        modo = modo_v; fase = fase_v; vez = vez_v; fala_perso = perso_v; n_voo = nv_v; res_quem = quem_v; t_fase = tf_v;
    }
    // Os creditos sobem no tempo de quem le (a velocidade da partida nao os
    // apressa), param no fim e o ENTER sai a qualquer momento.
    {
        int vel_v = velocidade, modo_v = modo;
        modo = M_DESAFIO; velocidade = VEL_RAPIDA;
        fase = F_CREDITOS; t_fase = 0;
        t_elev = t_virada = t_entrada = t_anuncio = t_misterio = 0;
        for (int i = 0; i < 120; i++) dado_passo(1 / 60.0f);
        CONFERE(fase == F_CREDITOS && fabsf(t_fase - 2.0f) < 0.01f, "creditos: 2 s sao 2 s em qualquer velocidade (%.2f)", t_fase);
        dado_desenha();
        t_fase = 20; dado_desenha();                          // o meio da coluna
        gfx_letra_maior(true); dado_desenha(); gfx_letra_maior(false);
        t_fase = 500; dado_desenha();                         // parado no fim
        t_fase = 3;
        manda_tecla(KEY_ENTER);
        CONFERE(fase != F_CREDITOS, "creditos: o ENTER sai no meio da rolagem (fase %d)", fase);
        velocidade = vel_v; modo = modo_v;
        fase = F_ABERTURA; modo = M_UM;
    }
    // A gente do salao: ninguem para na frente de uma peca de pe no chao, nem
    // (em dezembro) do pinheiro junto da porta.
    {
        bool dez_v = dezembro;
        dezembro = false;
        memset(cen_oc, 0, sizeof cen_oc);
        vao_t v = { 200, 280 };
        CONFERE(gente_lugar(&v, 48, false) == 240, "gente: no vao livre, o grupo fica no meio (%d)", gente_lugar(&v, 48, false));
        CONFERE(gente_lugar(&v, 20, true) == 212, "gente: o porteiro, na ponta do vao (%d)", gente_lugar(&v, 20, true));
        for (int x = 230; x < 250; x++) cen_oc[x - CH_X0] = true;      // um abajur no meio
        CONFERE(gente_lugar(&v, 48, false) < 0, "gente: o par nao cabe ao lado da peca (%d)", gente_lugar(&v, 48, false));
        int cx = gente_lugar(&v, 24, false);
        CONFERE(cx >= 0 && (cx + 12 <= 230 || cx - 12 >= 250), "gente: um so, fora da peca (%d)", cx);
        for (int x = 200; x < 280; x++) cen_oc[x - CH_X0] = true;
        CONFERE(gente_lugar(&v, 20, true) < 0, "gente: vao todo tomado, ninguem (%d)", gente_lugar(&v, 20, true));
        memset(cen_oc, 0, sizeof cen_oc);
        vao_t porta = { FR_PX1 + 3, FR_PX1 + 32 };
        CONFERE(gente_lugar(&porta, 20, true) >= 0, "gente: o porteiro cabe junto da porta");
        dezembro = true;
        CONFERE(gente_lugar(&porta, 20, true) < 0, "gente: em dezembro o pinheiro fica no lugar do porteiro");
        dezembro = dez_v;
        cen_chave = -1;                                       // (o cenario e pintado de novo na proxima vez)
    }

    if (falhas) { printf("%d falhas\n", falhas); return 1; }
    puts("regras ok");
    return 0;
}

