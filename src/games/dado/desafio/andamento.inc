// ---------------------------------------------------------------------------
// Salvamento: a estrutura da run em hexadecimal
// ---------------------------------------------------------------------------
// A IA da mesa sobe com a dificuldade: os dados fracos do comeco da run nao
// ficam tambem com a cabeca mais simples em todo andar. Ficar atenta de vez
// pesa muito numa mesa (no simulador, de 12 a 30 pontos a menos de vitoria),
// entao o comeco da run sobe aos poucos: a mesa pensa como a atenta numa
// parte das decisoes, 3% a mais a cada nivel (pensa_mesa), e os dados fazem
// o resto (incomuns_s1). [salao][mesa] = o nivel em que essa parte comeca
// (99, nunca): o Crupie no Nivel 1, os dificeis do 1o e do 2o salao no 2, o
// facil do 2o no 3, o do 1o no 4 - no 10, o Crupie pensa como a atenta em
// 30% das decisoes. Os degraus inteiros (IA_SOBE: o nivel em que a mesa fica
// atenta e afiada, NIVEL_IA; 0, desde o Normal, NIVEL_NO): a Dona afiada no
// 9, a dificil do 3o salao no 5. O Coringa: o do salao final.
#define PENSA_CADA 3
static const uint8_t PENSA_DESDE[DES_ANDARES][4] = {
    //  facil (medio) dificil chefe
    {   4,    4,      2,      1 },                       // 1o salao: o Crupie
    {   3,    3,      2,      99 },                      // 2o salao: a Dona
    {   99,   99,     99,     99 },                      // 3o salao: o Barao
};
static const uint8_t IA_SOBE[DES_ANDARES][4][2] = {
    //  facil       (medio)     dificil     chefe
    { { 99, 99 }, { 99, 99 }, { 99, 99 }, { 99, 99 } }, // 1o salao: o Crupie
    { { 99, 99 }, { 99, 99 }, { 99, 99 }, { 0, 9 } },   // 2o salao: a Dona
    { { 0, 99 },  { 0, 99 },  { 0, 5 },   { 0, 0 } },   // 3o salao: o Barao
};
// A IA mestre (ia.inc, nivel 3) nos chefes do alto: o Coringa e o Barao do 9o
// andar para cima, mais a Dona na Cobertura (o Crupie, nunca).
static const uint8_t MESTRE_DESDE[DES_ANDAR_FINAL + 1] = { 99, 10, 9, 9 };   // Crupie, Dona, Barao, Coringa
static int nivel_mesa(const no_t *no)
{
    int ia = no->nivel;
    if (run.andar < DES_ANDARES && no->tipo <= NO_CHEFE)
        for (int k = 0; k < 2; k++)
            if (run.dificuldade >= IA_SOBE[run.andar][no->tipo][k] && ia < k + 1) ia = k + 1;
    if (no->tipo == NO_CHEFE && run.andar <= DES_ANDAR_FINAL && run.dificuldade >= MESTRE_DESDE[run.andar]) ia = 3;
    return ia;
}
// Em quantos % das decisoes a mesa pensa um nivel acima do dela.
static int pensa_mesa(const no_t *no)
{
    // O Coringa do 5 e do 6 (a IA simples): pensa como a atenta em parte das decisoes.
    if (run.andar == DES_ANDAR_FINAL && run.dificuldade < CORINGA_SOME) return run.dificuldade == CORINGA_DESDE ? 35 : 70;
    if (run.andar >= DES_ANDARES || no->tipo > NO_CHEFE || nivel_mesa(no) >= 2) return 0;
    int dif = run.andar == 0 && run.dificuldade > S1_TETO ? S1_TETO : run.dificuldade;   // o 1o salao: ate o Nivel 3
    int k = dif - PENSA_DESDE[run.andar][no->tipo] + 1;
    return k <= 0 ? 0 : k * PENSA_CADA > 99 ? 99 : k * PENSA_CADA;
}

// ---------------------------------------------------------------------------
// Moedas que contam
// ---------------------------------------------------------------------------
// A faixa mostra as moedas contando ate o valor de verdade (comprou, desce;
// ganhou, sobe). Run nova ou carregada: o numero ja nasce certo.
static contador_t moedas_cont;
static bool moedas_ok;
static int moedas_vis(void) { return moedas_ok ? moedas_cont.mostra : run.moedas; }
// A bolsa da faixa: o dado comprado so conta quando chega nela (voando, ainda
// nao), e ela pula ao receber.
static int   bolsa_voando;
static float t_bolsa_pulo;
static int   faixa_bolsa_x = GFX_W - 120, faixa_bolsa_y = FAIXA_H / 2;
static void loja_passo(float dt);
static float t_mapa_anda;                    // > 0: a ficha do jogador anda ate a mesa da vez
#define LUZ_T 2.1f
static float t_luz;                          // > 0: o salao novo acendendo (desenho.inc)
static void luz_sons(float antes, float agora);
// Pular o salao acendendo (qualquer tecla): a luz firma e a ficha entra.
static void luz_pula(void) { t_luz = 0; t_mapa_anda = 0.7f; }
#include "cortina.inc"                      // a cortina entre a loja e o salao novo

// O saque, no fim de uma partida vencida: as moedas entram uma a uma na
// fileira (a da mesa, depois as do Cofre e as da Taca, cada grupo acendendo o
// seu amuleto), com a moeda batendo cada vez mais aguda; a ultima deita.
#define SAQUE_ESPERA 0.55f
#define SAQUE_FIM    0.35f
static int   saque_n;                       // moedas ja na fileira
static float t_saque;
static bool  saque_pronto;
static int saque_total(void) { return run.ganho + run.colar + run.juros + run.taca + run.dourado + run.bolsa_ganho; }
// O intervalo entre uma moeda e a outra: as poucas sem pressa; as 20 do
// Barao, em pouco mais de um segundo e meio.
static float saque_passo(void) { int n = saque_total(); return n <= 6 ? 0.16f : 1.7f / n; }

static void nov_passo(void);             // as novidades (novidades.inc)
static void nov_monta_run(void);
static void nov_abre_chefe(void);
static bool nov_tem_chefe(void);
static void nov_abre_conquistas(int depois);
// Depois dos cards de novidades: os creditos (fim da run), a run segue (o
// chefe), o fim da run perdida (as conquistas da partida perdida) ou o mapa
// (as conquistas da loja).
enum { NOVD_RUN, NOVD_CHEFE, NOVD_DERROTA, NOVD_LOJA };

static void des_contadores_passo(float dt, float dt_real)
{
    cort_passo(dt_real);                        // a cortina anda em qualquer tela (ela some sozinha)
    if (modo != M_DESAFIO) { moedas_ok = false; return; }
    if (!moedas_ok) { contador_fixa(&moedas_cont, run.moedas); moedas_ok = true; }
    contador_passo(&moedas_cont, run.moedas, dt_real, dt_real, 6, 12);
    if (t_bolsa_pulo > 0) t_bolsa_pulo -= dt_real / 0.35f;
    if (t_mapa_anda > 0 && fase == F_MAPA && (t_mapa_anda -= dt_real) <= 0) som_toca(SOM_FICHA);   // a ficha assenta
    if (t_luz > 0 && fase == F_MAPA && !cort_segura()) {   // o salao novo acendendo (depois que a cortina abre); aceso, a ficha entra pela porta
        float antes = LUZ_T - t_luz;
        t_luz -= dt_real;
        luz_sons(antes, LUZ_T - fmaxf(t_luz, 0));
        if (t_luz <= 0) luz_pula();
    }
    loja_passo(dt_real);
    nov_passo();

    if (fase != F_FIM || venc_partida != 0) {
        saque_n = 0;
        t_saque = 0;
        saque_pronto = false;
        return;
    }
    t_saque += dt;
    if (saque_pronto) return;
    if (saque_n == 0 && t_saque < SAQUE_ESPERA) return;     // o letreiro entra; depois, as moedas
    if (saque_n < saque_total()) {
        if (saque_n && t_saque < saque_passo()) return;
        t_saque = 0;
        if (saque_n == run.ganho && run.colar) am_acende(A_COLAR);
        if (saque_n == run.ganho + run.colar && run.juros) am_acende(A_COFRE);
        if (saque_n == run.ganho + run.colar + run.juros && run.taca) am_acende(A_TACA);
        saque_n++;
        som_toca_tom(SOM_MOEDA_BATE, saque_n / 2 < 9 ? saque_n / 2 : 9);
        return;
    }
    if (t_saque >= SAQUE_FIM) {                 // contou: uma pausa e a ultima deita
        saque_pronto = true;
        t_saque = 0;
        som_toca(SOM_MOEDA_POUSA);
    }
}

static void des_salva(void)
{
    bolsas_confere();                            // os adesivos e os amuletos que abrem bolsas
    static char buf[2 * sizeof(run_t) + 1];
    hex_de(&run, sizeof run, buf);
    salva_grava(chave_run(), buf);
}

// A run de antes dos adesivos de um byte (run13_t) na de agora, campo a campo.
static void run_de_13(run_t *r, const run13_t *v)
{
    memcpy(r->marca, v->marca, 4);
    r->andar = v->andar; r->passo = v->passo; r->estado = v->estado; r->vitorias = v->vitorias;
    r->moedas = v->moedas; r->semente = v->semente; r->n_col = v->n_col; r->dificuldade = v->dificuldade;
    for (int i = 0; i < MAX_COL; i++) r->col[i] = peca_de_13(&v->col[i]);
    memcpy(r->no, v->no, sizeof r->no);
    r->amuletos = v->amuletos; r->amuletos_hi = v->amuletos_hi;
    memcpy(r->am_oferta, v->am_oferta, sizeof r->am_oferta);
    r->am_volta = v->am_volta; r->am_selo = v->am_selo; r->am_novo = v->am_novo;
    r->ganho = v->ganho; r->juros = v->juros; r->taca = v->taca;
    for (int i = 0; i < VITRINE_MAX; i++) r->vitrine[i] = peca_de_13(&v->vitrine[i]);
    memcpy(r->levou, v->levou, sizeof r->levou);
    r->trocas = v->trocas; r->remocoes = v->remocoes; r->lojas = v->lojas;
    r->pacote = v->pacote; r->pac_estado = v->pac_estado;
    for (int i = 0; i < PAC_OPCOES; i++) r->pac_op[i] = peca_de_13(&v->pac_op[i]);
    r->adesivo = v->adesivo; r->ad_vendido = v->ad_vendido; r->dourado = v->dourado;
    r->amuletos_x = v->amuletos_x; r->colar = v->colar; r->presente = v->presente;
}

// O que saiu do jogo, numa run salva de antes: o dado vira o liso do mesmo
// tamanho (o Pincel, um d4) e o adesivo da loja, um Confete (os colados nos
// dados ja somem pelo ad_no_lado).
// O Digital passou a ter um lado so (v1.67): o de uma run salva de antes, com
// adesivos em varios lados, fica so com o do lado mais baixo (no lado unico);
// os outros somem.
static void digital_um_lado(peca_t *p)
{
    if (p->tipo != D_DIGITAL) return;
    uint8_t fica = AD_NADA;
    for (int l = 1; l <= AD_LADOS && !fica; l++) if (ad_no_lado(p, l)) fica = p->ad[l - 1];
    memset(p->ad, 0, sizeof p->ad);
    p->ad[0] = fica;
}
static void aposenta_peca(peca_t *p)
{
    if (p->tipo < D_N && aposentado(p->tipo)) p->tipo = D_D4;
    digital_um_lado(p);
}
static void aposenta_run(run_t *r)
{
    for (int i = 0; i < MAX_COL; i++) aposenta_peca(&r->col[i]);
    for (int i = 0; i < VITRINE_MAX; i++) aposenta_peca(&r->vitrine[i]);
    for (int i = 0; i < PAC_OPCOES; i++) {
        aposenta_peca(&r->pac_op[i]);
        if (ad_aposentado(r->pac_op[i].ad[0])) r->pac_op[i].ad[0] = AD_CONFETE;
    }
    for (int i = 0; i < PAC_MAX - PAC_OPCOES; i++) {
        aposenta_peca(&r->pac_op_mais[i]);
        if (ad_aposentado(r->pac_op_mais[i].ad[0])) r->pac_op_mais[i].ad[0] = AD_CONFETE;
    }
    if (ad_aposentado(r->adesivo)) r->adesivo = AD_CONFETE;
    if (ad_aposentado(r->adesivo2)) r->adesivo2 = AD_CONFETE;
}

// A run salva so abre se for desta estrutura (RUN_MARCA): as de antes ficam
// para tras. A de antes dos adesivos de um byte abre convertida, a de antes
// do Presente (sem o ultimo byte) abre com ele em 0, a de antes das bolsas
// com o Saco de Pano, a de antes da loja sem repeticao, sem nada visto, e a
// de antes da loja de dois adesivos, com a loja dela (1 adesivo).
static bool des_carrega_de(const char *buf, int n, run_t *r);
static bool des_carrega(run_t *r)
{
    static char buf[2 * sizeof(run_t) + 8];
    int n = salva_le(chave_run(), buf, (int)sizeof buf);
    if (des_carrega_de(buf, n, r)) return true;
    memset(r, 0, sizeof *r);                     // nada do meio da leitura fica
    if (n > 0) salvo_estragado(chave_run(), buf, "A run salva deste perfil não abriu: uma cópia ficou guardada à parte.");
    return false;
}
static bool des_carrega_de(const char *buf, int n, run_t *r)
{
    static run13_t v;
    memset(r, 0, sizeof *r);
    memset(&v, 0, sizeof v);
    if (n == (int)(2 * sizeof v) || n == (int)(2 * offsetof(run13_t, presente))) {
        if (!de_hex(buf, &v, (size_t)n / 2)) return false;
        run_de_13(r, &v);
    } else {
        size_t tam = n == (int)(2 * offsetof(run_t, presente)) ? offsetof(run_t, presente)
                   : n == (int)(2 * RUN_TAM_SEM_BOLSA) ? RUN_TAM_SEM_BOLSA
                   : n == (int)(2 * RUN_TAM_SEM_VISTOS) ? RUN_TAM_SEM_VISTOS
                   : n == (int)(2 * RUN_TAM_SEM_LOJA2) ? RUN_TAM_SEM_LOJA2
                   : n == (int)(2 * RUN_TAM_SEM_VISTOS2) ? RUN_TAM_SEM_VISTOS2
                   : n == (int)(2 * RUN_TAM_SEM_BOLSAS2) ? RUN_TAM_SEM_BOLSAS2
                   : n == (int)(2 * RUN_TAM_SEM_DADOS2) ? RUN_TAM_SEM_DADOS2 : sizeof *r;
        if (n != (int)(2 * tam) || !de_hex(buf, r, tam)) return false;
        if (tam <= RUN_TAM_SEM_BOLSA) r->bolsa = r->porco = r->porco_quebrou = 0;   // de antes das bolsas: o Saco de Pano
        if (tam < RUN_TAM_SEM_LOJA2) { memset(r->vistos, 0, sizeof r->vistos); memset(r->ad_vistos, 0, sizeof r->ad_vistos); }
        if (tam < RUN_TAM_SEM_VISTOS2) r->dois_adesivos = r->adesivo2 = r->ad_vendido2 = 0;   // a loja de 1 adesivo
        if (tam < RUN_TAM_SEM_BOLSAS2) memset(r->ad_vistos2, 0, sizeof r->ad_vistos2);
        if (tam < RUN_TAM_SEM_DADOS2) {          // de antes das bolsas da loja: nada contado ainda
            r->gasto = 0;
            r->pacotes = r->tirados = r->tirou_gratis = r->bolsa_ganho = 0;
            memset(r->pac_op_mais, 0, sizeof r->pac_op_mais);
        }
        if (tam < sizeof *r) memset(r->vistos2, 0, sizeof r->vistos2);   // de antes do 128o dado: nenhum deles visto
    }
    if (memcmp(r->marca, RUN_MARCA, 4) || r->andar > DES_ANDAR_FINAL
        || (r->andar == DES_ANDAR_FINAL && r->dificuldade < CORINGA_DESDE)
        || r->passo >= DES_PASSOS || r->no[r->passo].tipo == NO_VAZIO
        || r->estado > R_AMULETO || r->n_col < 1 || r->n_col > MAX_COL) return false;
    for (int i = 0; i < r->n_col; i++) if (r->col[i].tipo >= D_N) return false;
    aposenta_run(r);
    for (int i = 0; i < PAC_OPCOES; i++) if (r->pac_op[i].tipo >= D_N || r->pac_op[i].ad[0] >= AD_N) return false;
    for (int i = 0; i < PAC_MAX - PAC_OPCOES; i++)
        if (r->pac_op_mais[i].tipo >= D_N || r->pac_op_mais[i].ad[0] >= AD_N) return false;
    if ((r->pacote > PAC_ADESIVOS && r->pacote != PAC_NENHUM) || r->pac_estado > PAC_USADO) return false;
    if (r->adesivo >= AD_N || r->adesivo2 >= AD_N) return false;
    if (r->dois_adesivos > 1) r->dois_adesivos = 0;
    if (r->dificuldade > N_NIVEIS) return false;
    if (r->bolsa >= B_N) r->bolsa = B_PANO;
    if (r->porco_quebrou > 1) r->porco_quebrou = 1;
    if (r->tirou_gratis > 1) r->tirou_gratis = 1;
    if (r->am_novo > A_N || r->estado != R_AMULETO) r->am_novo = 0;   // so a troca usa
    r->amuletos_x &= (uint8_t)((1u << (A_N - 32)) - 1);
    if (r->colar > COLAR_MOEDAS) r->colar = 0;
    r->presente = 0;                             // sem uso (todo Presente fica agora)
    if (r->amuletos >> A_IMA & 1) {              // o Ima virou parte da Couraca: a run de antes troca um pelo outro
        r->amuletos &= (uint16_t)~(1u << A_IMA);
        r->amuletos |= (uint16_t)(1u << A_COURACA);
    }
    for (int i = 0; i < (int)(sizeof r->am_oferta / sizeof r->am_oferta[0]); i++)
        if (r->am_oferta[i] == A_IMA) r->am_oferta[i] = A_COURACA;
    return true;
}

static bool des_tem_run(void)
{
    run_t r;
    return des_carrega(&r);
}

// "Salão Vermelho · mesa 2 de 4 · 14 dados · 7 moedas"
static void des_resumo(char *s, int n)
{
    run_t r;
    if (!des_carrega(&r)) { s[0] = 0; return; }
    if (r.estado == R_AMULETO && r.vitorias == 0) snprintf(s, (size_t)n, "escolhendo o primeiro amuleto");
    else if (r.estado == R_LOJA_INI) snprintf(s, (size_t)n, "na loja da entrada · %d moedas", r.moedas);
    else if (r.estado == R_LOJA) snprintf(s, (size_t)n, "%s · na loja · %d dados · %d moedas",
                                          SALAO[r.andar], r.n_col, r.moedas);
    else {
        int m = 0;
        while (m < DES_PASSOS && r.no[m].tipo != NO_VAZIO) m++;
        snprintf(s, (size_t)n, "%s · mesa %d de %d · %d dados · %d moedas",
                 SALAO[r.andar], r.passo + 1, m, r.n_col, r.moedas);
    }
}

// ---------------------------------------------------------------------------
// Andamento da run
// ---------------------------------------------------------------------------
static void abre_mapa(void)
{
    modo = M_DESAFIO;
    cpu = remoto = 0;
    run.estado = R_MAPA;
    des_cur = run.passo;
    t_fase = 0;
    t_luz = 0;
    fase = F_MAPA;
}

static void loja_abriu(void);
static void abre_loja_run(void)
{
    modo = M_DESAFIO;
    cpu = remoto = 0;
    cursor = 0;
    t_fase = 0;
    fase = F_RLOJA;
    loja_abriu();
}

static void encerra_run(bool venceu)
{
    reg_run_fim(venceu);
    des_venceu_run = venceu;
    des_liberou = -1;
    if (!venceu) des_chefe_novo = false;
    if (venceu && perfil_atual >= 0) {          // venceu a run: a proxima dificuldade abre
        abre_bolsa(B_FOSFORO);
        perfil_t *p = &perfis[perfil_atual];
        int d = run.dificuldade;
        if (run.bolsa < B_N && p->bolsa_rec[run.bolsa] < d + 1) p->bolsa_rec[run.bolsa] = (uint8_t)(d + 1);   // o recorde da bolsa
        if (p->venceu[d] < 255) p->venceu[d]++;
        if (d == p->nivel && p->nivel < N_NIVEIS) { p->nivel++; des_liberou = p->nivel; }
        perfis_salva();
        hist_run_venceu();
    }
    if (venceu) nov_monta_run();                 // o que abriu, para mostrar card a card
    salva_apaga(chave_run());
    t_fase = 0;
    fase = F_RFIM;
    if (venceu) chove_confete(run.andar >= DES_ANDAR_FINAL);
}

// A mesa vencida fecha a run? O Barao, antes do Nivel 5; e o Coringa.
static bool fim_da_run(void)
{
    if (run.andar == DES_ANDAR_FINAL) return true;
    return run.andar == DES_ANDARES - 1 && run.passo == mesas_do_salao() - 1 && !com_coringa();
}

// Loja deixada: a proxima mesa do salao; depois do chefe, o salao de cima
// (e, depois do Barao, do Nivel 5 em diante, o do Coringa).
static void avanca_passo(void)
{
    run.passo++;
    if (run.passo >= mesas_do_salao()) {
        run.andar++;
        run.passo = 0;
        if (run.andar == DES_ANDAR_FINAL && com_coringa()) gera_salao_final();
        else if (run.andar >= DES_ANDARES) { run.andar = DES_ANDARES - 1; encerra_run(true); return; }
        else gera_andar();
    }
    run.estado = R_MAPA;
    des_salva();
    abre_mapa();
    t_mapa_anda = run.passo ? 0.7f : 0;          // o marcador sai da mesa vencida
    if (!run.passo) { t_luz = LUZ_T; cortina_comeca(); }   // o salao novo: a cortina, e ele acende
}

// De onde veio o amuleto da tela de escolha (run.am_volta), e para onde ela segue.
enum { AV_INICIO,                                // o primeiro: depois, a loja da entrada
       AV_CHEFE,                                 // o do chefe: depois (e do Selo), a loja
       AV_SELO };                                // o segundo do chefe, do Selo de Divida

static void abre_amuleto(void)
{
    modo = M_DESAFIO;
    cpu = remoto = 0;
    cursor = 0;
    if (!run.am_novo) while (cursor < 2 && run.am_oferta[cursor] >= A_N) cursor++;
    t_fase = 0;
    fase = F_RAMULETO;
}

// Os chefes que deixam amuleto: o do primeiro e o do segundo salao; o Barao,
// quando o Coringa vem depois (antes do Nivel 5 a run acaba nele).
static bool chefe_deixa_amuleto(void)
{
    return run.no[run.passo].tipo == NO_CHEFE
        && (run.andar < DES_ANDARES - 1 || (run.andar == DES_ANDARES - 1 && com_coringa()));
}

// A loja depois de uma mesa vencida.
static void abre_loja_pos(void)
{
    run.estado = R_LOJA;
    monta_loja_run();
    des_salva();
    abre_loja_run();
}

static void amuleto_segue(void);

// O Selo de Divida cobra: o chefe deixa mais um, sorteado entre os comuns e
// os incomuns (nao se escolhe).
static void selo_segundo(void)
{
    run.am_selo = 1;
    run.am_volta = AV_SELO;
    rs = run.semente ^ (0x5E10D1u * (uint32_t)(run.andar * 8 + run.passo + 1));
    rnd_r();
    uint8_t a;
    sorteia_amuletos(&a, 1, AMR(AMR_COMUM) | AMR(AMR_INCOMUM));
    if (a >= A_N) { amuleto_segue(); return; }
    run.am_oferta[0] = run.am_oferta[2] = 0xFF;
    run.am_oferta[1] = a;
    run.estado = R_AMULETO;
    des_salva();
    abre_amuleto();
}

// Depois do amuleto (levado, trocado ou deixado de lado): segue de onde veio.
static void amuleto_segue(void)
{
    run.am_novo = 0;
    switch (run.am_volta) {
    case AV_INICIO:
        if (run.bolsa == B_BAU && am_conta(run_amuletos()) < 2) {   // o Bauzinho: mais um dos tres
            uint8_t sobra[3];
            int ns = 0;
            for (int i = 0; i < 3; i++)
                if (run.am_oferta[i] < A_N && !(run_amuletos() >> run.am_oferta[i] & 1)) sobra[ns++] = run.am_oferta[i];
            if (ns) {                            // os que sobraram, centrados
                run.am_oferta[0] = run.am_oferta[1] = run.am_oferta[2] = 0xFF;
                if (ns == 1) run.am_oferta[1] = sobra[0];
                else { run.am_oferta[0] = sobra[0]; run.am_oferta[2] = sobra[1]; }
                run.estado = R_AMULETO;
                des_salva();
                abre_amuleto();
                break;
            }
        }
        run.estado = R_LOJA_INI;
        monta_loja_run();
        des_salva();
        abre_loja_run();
        break;
    case AV_CHEFE:
        if ((run_amuletos() >> A_SELO & 1) && !run.am_selo) { selo_segundo(); break; }
        run.am_selo = 0;
        abre_loja_pos();
        break;
    default:                                     // o do Selo
        run.am_selo = 0;
        abre_loja_pos();
        break;
    }
}

// O amuleto a chega. Com lugar, entra e a run segue; com os 5 cheios, espera
// na tela da troca (sai um dos seus, ou ele fica de fora).
static void ganha_amuleto(int a, int volta)
{
    reg_amuleto(a);
    run.am_volta = (uint8_t)volta;
    if (!am_lugar()) {
        run.am_novo = (uint8_t)(a + 1);
        run.estado = R_AMULETO;
        des_salva();
        abre_amuleto();
        return;
    }
    run_poe_amuleto(a);
    som_toca(SOM_PREMIO);
    solta_confete(60);
    amuleto_segue();
}

// Na troca: sai o amuleto tirar (ou nenhum, -1: o novo fica de fora).
static void amuleto_troca(int tirar)
{
    int a = run.am_novo - 1;
    if (a < 0 || a >= A_N) { amuleto_segue(); return; }
    if (tirar >= 0 && (run_amuletos() >> tirar & 1)) {
        run_tira_amuleto(tirar);
        run_poe_amuleto(a);
        som_toca(SOM_PREMIO);
        solta_confete(40);
    } else som_toca(SOM_FICHA);
    amuleto_segue();
}

// Desiste da troca: volta para a escolha dos tres. O do Selo, que nao se
// escolhe, fica na tela.
static void amuleto_desiste(void)
{
    if (run.am_volta != AV_INICIO && run.am_volta != AV_CHEFE) return;
    int a = run.am_novo - 1;
    run.am_novo = 0;
    des_salva();
    abre_amuleto();
    for (int i = 0; i < 3; i++) if (run.am_oferta[i] == a) cursor = i;
}

// Escolha de amuleto do comeco (os comuns) e de cada chefe (o primeiro deixa
// incomuns; o segundo e o Barao, quando o Coringa vem depois, raros).
static void oferece_amuleto(int volta)
{
    rs = run.semente ^ (0xA3E1u * (uint32_t)(run.andar * 8 + run.passo + 1 + volta * 64));
    rnd_r();
    unsigned rar = volta == AV_INICIO ? AMR(AMR_COMUM) : AMR(run.andar == 0 ? AMR_INCOMUM : AMR_RARO);
    sorteia_amuletos(run.am_oferta, 3, rar);
    run.am_volta = (uint8_t)volta;
    run.am_novo = 0;
    if (run.am_oferta[0] == 0xFF) { amuleto_segue(); return; }   // ja tem todos
    run.estado = R_AMULETO;
    des_salva();
    abre_amuleto();
}

static void amuleto_escolhido(int i)
{
    if (run.am_novo) return;                     // na troca, as teclas sao outras
    if (i < 0 || i >= 3 || run.am_oferta[i] >= A_N) return;
    ganha_amuleto(run.am_oferta[i], run.am_volta);
}

static int moedas_iniciais(int dif) { return DES_MOEDAS + dif; }

static void des_nova_run(void)
{
    cq_esquece();
    memset(&run, 0, sizeof run);
    memcpy(run.marca, RUN_MARCA, 4);
    run.semente = ((uint32_t)esp_timer_get_time() * 2654435761u) ^ 0x5bd1e995u;
    if (!run.semente) run.semente = 1;
    run.dificuldade = (uint8_t)des_dif;
    run.moedas = moedas_iniciais(run.dificuldade);
    if (des_bolsa < 0 || des_bolsa >= B_N || !bolsa_aberta(des_bolsa)) des_bolsa = B_PANO;
    if (perfil_atual >= 0) {
        perfil_t *p = &perfis[perfil_atual];
        if (p->runs < 65535) p->runs++;
        p->bolsa_ult = (uint8_t)des_bolsa;
        perfis_salva();
        if (p->runs >= CQ_BUMERANGUE_RUNS) cq_abre_m(CQ_BUMERANGUE, 0, "começou a sua %dª run", p->runs);   // a 3a run: o Bumerangue (o card, na saida da loja)
    }
    // A bolsa do comeco: dados simples, muitos fracos (tirar os fracos, na
    // loja, e parte da run), e o que a bolsa escolhida traz.
    bolsa_monta_run(des_bolsa);
    if (des_bolsa == B_CARTEIRA)                 // a Carteira: comeca com menos (nunca abaixo de zero)
        run.moedas = run.moedas > CARTEIRA_MENOS ? run.moedas - CARTEIRA_MENOS : 0;
    gera_andar();
    reg_run_comeca();
    if (des_bolsa == B_PRESENTE) {               // a Sacola de Presente: sem amuleto, direto a loja da entrada
        run.estado = R_LOJA_INI;
        monta_loja_run();
        des_salva();
        abre_loja_run();
    } else oferece_amuleto(AV_INICIO);           // a run comeca com um amuleto
    elev_d = run.dificuldade;
    t_elev = elev_dur(elev_d);                   // e o elevador sobe ate o andar
    moedas_ok = false;                           // as moedas da faixa nascem certas
}

// Monta a mesa de uma partida da run e comeca a primeira rodada. A mesma mesa,
// recomecada (quem saiu no meio e voltou), sorteia do mesmo jeito.
// O Acumulador (e a Furia, a Autofagia, o Previsivel e o Balao) guarda o bonus so dentro de uma partida: a cada
// partida da run ele recomeca do zero; o ciclo cosmico recomeca da Estrela. A Onda e os Tres Patinhos levam a
// contagem de uma partida para a outra. O Adesivado que se encheu na partida
// (o Infectado e o Barro tambem colam nele) vira o Mais Adesivado, como na
// loja.
// O Camelo arma a banca no comeco da partida: cada lado vazio ganha um
// adesivo sorteado entre os abertos, todos com a mesma chance (um lendario
// sai tanto quanto um comum; os ruins tambem). Cada Camelo armado guarda no
// fixo a vaga dele (1 a CAMELO_MAX) em camelo_lados, os lados que ele encheu
// - a bolsa pode mudar de posicao no meio da partida, o fixo vai junto. No
// fim da partida, esses lados esvaziam; os adesivos colados de verdade ficam.
#define CAMELO_MAX 8
static uint32_t camelo_lados[2][CAMELO_MAX];
static void camelo_arma(int j)
{
    int total = 0, vaga = 0;
    for (int a = AD_NADA + 1; a < AD_N; a++) if (ad_a_venda(a) && adesivo_liberado(a)) total++;
    for (int i = 0; i < J[j].n_col; i++) {
        peca_t *p = &J[j].col[i];
        if (p->tipo != D_CAMELO) continue;
        p->fixo = 0;
        if (!total || vaga >= CAMELO_MAX) continue;
        camelo_lados[j][vaga] = 0;
        for (int l = ad_lado_min(p->tipo); l <= ad_lado_max(p->tipo); l++) {
            if (ad_no_lado(p, l)) continue;
            int x = sorte(total), a = AD_NADA + 1;
            for (; a < AD_N; a++) {
                if (!ad_a_venda(a) || !adesivo_liberado(a)) continue;
                if (x-- == 0) break;
            }
            if (a >= AD_N) continue;
            ad_cola(p, l, a);
            camelo_lados[j][vaga] |= 1u << l;
        }
        p->fixo = (uint8_t)(++vaga);
    }
}
static void camelo_desarma(peca_t *col, int n, int j)
{
    for (int i = 0; i < n; i++) {
        peca_t *p = &col[i];
        if (p->tipo != D_CAMELO || p->fixo < 1 || p->fixo > CAMELO_MAX) continue;
        uint32_t m = camelo_lados[j][p->fixo - 1];
        for (int l = 1; l < 32; l++) if (m >> l & 1) ad_cola(p, l, AD_NADA);
        p->fixo = 0;
    }
}
static void zera_acumuladores(peca_t *col, int n)
{
    for (int i = 0; i < n; i++) {
        if (col[i].tipo == D_ACUMULADOR || col[i].tipo == D_AUTOFAGIA || col[i].tipo == D_PREVISIVEL
            || col[i].tipo == D_FURIA || col[i].tipo == D_BALAO) col[i].fixo = 0;
        col[i].figurinha = 0;                    // as figurinhas juntadas so valem na partida
        col[i].capa = 0;                         // e a capa do Impermeavel tambem
        col[i].chiclete = 0;                     // e o Chiclete: so gruda de uma rodada para a outra
        vira_mais_adesivado(&col[i]);            // o Adesivado que o Infectado (ou o Barro) encheu
        if (cosmico(col[i].tipo) && col[i].tipo != D_ASTRO) cosmo_vira(&col[i], D_ASTRO, false);   // o ciclo cosmico recomeca
        if (col[i].tipo == D_ONDA && col[i].fixo >= ONDA_VIRA) { col[i].tipo = D_TSUNAMI; col[i].fixo = 0; }   // (a que ficou com 9 sem virar)
    }
}

static void des_comeca_partida(void)
{
    const no_t *no = &run.no[run.passo];
    run.estado = R_PARTIDA;
    des_salva();
    modo = M_DESAFIO;
    cpu = 2;
    remoto = 0;
    baixo = 0;
    semente = (no->semente * 2654435761u) | 1;
    for (int i = 0; i < 8; i++) rnd();
    som_rufo(false);
    memset(J, 0, sizeof J);
    memset(F, 0, sizeof F);
    partida_num++;
    t_vinheta = -1;
    J[0].nome = perfil()->nome;
    J[0].cor = C_LATAO;
    amul[0] = run_amuletos();
    memset(am_brilho, 0, sizeof am_brilho);
    amul[1] = trunfo_ativo(no->perso) ? PERSO[no->perso].amul : 0;   // o trunfo do oponente, se ja vale
    op_amul_extra = -1;
    // Na Cobertura, mais um amuleto para ele (o Barao, nao: ele ja vira forte).
    if (run.dificuldade >= N_NIVEIS && chefe_idx(no->perso) != 2) {
        static const uint8_t EXTRA[] = { A_LUVA, A_REDE, A_BOLSA, A_OURO, A_PENA,
                                         A_COURACA, A_RESERVA, A_POTE, A_FURADO };
        uint32_t h = no->semente * 2246822519u;
        for (int i = 0; i < 4; i++) {
            int a = EXTRA[(h >> (i * 8)) % sizeof EXTRA];
            if (!(amul[1] >> a & 1)) { amul[1] |= AM_BIT(a); op_amul_extra = a; break; }
        }
    }
    des_rod_vencidas = des_rod_cheias = 0;
    cq_partida_comeca();
    reg_op = trunfo_ativo(no->perso) ? PERSO[no->perso].reg : REG_NADA;
    estilo_op = PERSO[no->perso].estilo;
    op_nervoso = false;
    fala_perso = no->perso;
    perso_virado = -1;
    t_virada = 0;
    t_entrada = 0;
    t_fala = 0;
    t_reacao = t_curta = 0;
    fala_e_curta = false;
    J[0].fichas = DES_FICHAS + (tem_am(0, A_RESERVA) ? 10 : 0)
                - (tem_bolsa(0, B_FOSFORO) || tem_bolsa(0, B_MALETA) ? FOSFORO_FICHAS : 0);
    J[0].n_col = run.n_col;
    memcpy(J[0].col, run.col, sizeof run.col);
    for (int i = 0; i < J[0].n_col; i++) J[0].col[i].velcro = 0;   // o Velcro so segura de uma rodada para a outra
    zera_acumuladores(J[0].col, J[0].n_col);
    J[1].nome = PERSO[no->perso].nome;
    J[1].cor = C_ROSA;
    J[1].fichas = DES_FICHAS + (tem_am(1, A_RESERVA) ? 10 : 0);
    if (no->tipo == NO_CHEFE && tem_am(0, A_PEDAGIO)) J[1].fichas -= 10;         // Pedagio
    J[1].n_col = monta_oponente(no, run.andar, J[1].col);
    for (int j = 0; j < 2; j++) {
        for (int i = 0; i < J[j].n_col; i++) J[j].onde[i] = NA_BOLSA;
        memset(J[j].pavio, 0, sizeof J[j].pavio);   // a Dinamite: o pavio comeca apagado a cada partida
        camelo_arma(j);                              // e o Camelo arma a banca
    }
    nivel_jog[1] = nivel_mesa(no);
    pensa_jog[0] = 0; pensa_jog[1] = pensa_mesa(no);    // parte das decisoes um nivel acima
    ia_conta = no->semente;
    // O material do oponente, pelo nivel da mesa: a maioria de marfim; osso
    // nas dificeis do 2o salao e no 3o; jade nas dificeis do 3o; os chefes,
    // de obsidiana.
    bool dificil = no->tipo == NO_DIFICIL;
    materiais_da_partida(no->tipo == NO_CHEFE ? MAT_OBSIDIANA
                         : run.andar == 2 ? (dificil ? MAT_JADE : MAT_OSSO)
                         : run.andar == 1 && dificil ? MAT_OSSO : MAT_MARFIM);
    ousadia_jog[1] = PERSO[no->perso].ousadia;
    rodada = 0;
    memset(bis_fila, 0, sizeof bis_fila);
    memset(bis_vem, 0, sizeof bis_vem);
    memset(ad_moedas, 0, sizeof ad_moedas);
    pote = 0;
    primeiro = (int)(rnd() & 1);
    venc_partida = -1;
    correu_venc = -1;
    n_voo = 0;
    t_sair = -1;
    des_saiu = false;
    des_primeira_derrota = false;
    detalhe = -1;
    nova_rodada();
    fala_evento(FA_INICIO);
}

// A Sacola de Presente: o chefe vencido (que nao fecha a run) deixa um dado
// raro ou especial (o D20, que nao se vende) na bolsa, sorteado entre os
// abertos pela semente da run, todos com a mesma chance.
static bool do_presente_do_chefe(int t)
{
    return t == D_D20 ? dado_liberado(t) : no_pacote(t) && TIPO[t].raridade == RAR_RARO;
}
static void presente_do_chefe(void)
{
    if (run.n_col >= MAX_COL) return;
    rs = run.semente ^ (0x9E5E77u * (uint32_t)(run.andar * 8 + run.passo + 1));
    rnd_r();
    int n = 0;
    for (int t = 0; t < D_N; t++) n += do_presente_do_chefe(t);
    if (!n) return;
    int q = sorte_r(n);
    for (int t = 0; t < D_N; t++)
        if (do_presente_do_chefe(t) && q-- == 0) {
            run.col[run.n_col++] = peca_r(t);
            des_presente = t;
            return;
        }
}

// Fim de uma partida da run (chamado assim que ela acaba, para que sair na
// tela final nao deixe jogar de novo): vitoria vira moedas; derrota ou empate
// encerram a run.
static void des_resultado(void)
{
    const no_t *no = &run.no[run.passo];
    // A bolsa volta para a run como terminou: o Quebrado e o que o Fogo
    // queimou nao voltam (e o embrulho do Papai Noel, desfeito).
    desfaz_embrulho();
    camelo_desarma(J[0].col, J[0].n_col, 0);     // os adesivos da banca do Camelo saem
    run.n_col = (uint8_t)J[0].n_col;
    memcpy(run.col, J[0].col, sizeof run.col);
    zera_acumuladores(run.col, run.n_col);
    if (perfil_atual >= 0 && perfis[perfil_atual].partidas < 65535) {
        perfis[perfil_atual].partidas++;
        perfis_salva();
    }
    cq_partida_fim(no, venc_partida == 0);       // as conquistas da partida e os contadores
    if (venc_partida != 0) {
        // A 1a derrota do perfil (o historico ja contou esta): a tela explica.
        des_primeira_derrota = venc_partida == 1 && !des_saiu && hist_uma_derrota();
        des_perdeu_para = no->perso;
        des_perdeu_andar = run.andar;
        salva_apaga(chave_run());
        return;
    }
    run.vitorias++;
    if (des_atras7) abre_bolsa(B_SEMENTES);      // virou: comecou a 7a rodada atras
    des_marco = -1;
    des_chefe_novo = false;
    if (no->tipo == NO_CHEFE && perfil_atual >= 0) {
        perfil_t *p = &perfis[perfil_atual];
        if (run.andar == 0) abre_bolsa(B_COPO);   // o Crupie caiu
        if (run.andar < 2 && !(p->marcos >> run.andar & 1)) {
            p->marcos |= (uint8_t)(1u << run.andar);                  // abre o D20 ou o Lastro
            des_marco = run.andar == 0 ? D_D20 : D_LASTRO;
        }
        // O chefe abre o pedaco dele nesta dificuldade (o salao do chefe e o
        // indice dele: o Coringa e o do salao final). A dificuldade
        // seguinte, se for dele, so no fim da run.
        int c = run.andar, d = run.dificuldade;
        if (!chefe_abriu(d, c)) {
            novidade_t pd[PEDACO_MAX];
            int n = pedaco(d, c, pd);
            for (int i = 0; i < n; i++) des_chefe_novo |= pd[i].k != NV_DIF && !novidade_do_legado(&pd[i]);
        }
        p->chefes[d] |= (uint8_t)(1u << c);
        des_chefe_c = c;
        perfis_salva();
    }
    // As moedas da mesa (o fim da run nao paga: nao ha mais loja), o Colar
    // (2), o Cofre (1 a cada 3 que voce ja tinha, sem limite), a Taca (1 a cada 3
    // rodadas vencidas na partida) e o que a bolsa paga a mais (a Carteira, 10
    // por chefe; a Maleta do Apostador, 2 por mesa).
    run.ganho = run.colar = run.juros = run.taca = run.dourado = run.bolsa_ganho = 0;
    des_presente = -1;
    if (!fim_da_run()) {
        run.ganho = (uint8_t)moedas_mesa(run.passo);
        if (porco_inteiro()) {                   // o Porquinho: 1 a menos na mao, 2 nele
            if (run.ganho) run.ganho--;
            run.porco = (uint8_t)(run.porco + PORCO_GUARDA < 250 ? run.porco + PORCO_GUARDA : 250);
        }
        if (run.bolsa == B_FERRAMENTAS && run.ganho) run.ganho--;   // a Caixa de Ferramentas: 1 a menos
        if (run.bolsa == B_CARTEIRA && no->tipo == NO_CHEFE) run.bolsa_ganho = CARTEIRA_CHEFE;
        if (run.bolsa == B_MALETA) run.bolsa_ganho = MALETA_MESA;
        if (run.bolsa == B_PRESENTE && no->tipo == NO_CHEFE) presente_do_chefe();
        if (run_amuletos() >> A_COLAR & 1) run.colar = COLAR_MOEDAS;
        run.dourado = (uint8_t)(ad_moedas[0] < 255 ? ad_moedas[0] : 255);   // o adesivo Dourado, na partida
        if (run_amuletos() >> A_COFRE & 1) run.juros = (uint8_t)(run.moedas / COFRE_CADA < 255 ? run.moedas / COFRE_CADA : 255);
        if (run_amuletos() >> A_TACA & 1) run.taca = (uint8_t)(des_rod_vencidas / 3);
    }
    run.moedas += saque_total();
    run.estado = R_VENCEU;
    des_salva();
}

// Depois da mesa vencida: o fim da run, o amuleto do chefe ou a loja.
// Depois da vitoria (e do aviso): o amuleto do chefe, ou direto a loja.
static void des_pos_aviso(void)
{
    run.am_selo = 0;
    if (chefe_deixa_amuleto()) oferece_amuleto(AV_CHEFE);
    else abre_loja_pos();
}
static void des_pos_vitoria(void)
{
    if (fim_da_run()) { encerra_run(true); return; }
    // Do Nivel 5, o Barao nao fecha a run: antes do amuleto dele e da loja, a
    // tela do aviso - um ultimo oponente espera (sem dizer quem).
    if (chefe_antes_do_coringa(run.passo)) {
        t_fase = 0;
        fase = F_RAVISO;
        n_confete = 0;                           // a festa acaba de repente
        som_toca(SOM_SUSPENSE);
        return;
    }
    des_pos_aviso();
}

// Sair no meio de uma partida da run (ESC duas vezes) conta como derrota:
// senao, continuar recomecaria a mesma mesa do zero, e dava para tentar de
// novo sem limite. Na tela do fim da ultima rodada a partida ja esta
// decidida: termina com o resultado de verdade.
static bool des_abandono(void)
{
    return modo == M_DESAFIO && fase != F_FIM && fase != F_RAMULETO && fase != F_NOVIDADES && fase != F_RAVISO;
}

static void segue_do_resultado(void);
static void des_abandona(void)
{
    t_sair = -1;
    if (fase == F_RESULTADO && partida_se(2) >= 0) { segue_do_resultado(); return; }   // o pote ja foi: o fim de verdade
    des_saiu = true;
    n_voo = 0;                                   // os dados no ar ficam onde estao
    som_rufo(false);
    encerra(1);
}

// ENTER na tela do fim da partida.
static void des_apos_fim(void)
{
    if (venc_partida == 0 && nov_tem_chefe() && !fim_da_run()) nov_abre_chefe();   // o chefe abriu coisas: os cards antes
    else if (venc_partida == 0) des_pos_vitoria();
    else if (n_cq_cards) nov_abre_conquistas(NOVD_DERROTA);   // perdeu: as conquistas da partida antes do fim
    else encerra_run(false);
}

static void des_continua(void)
{
    cq_esquece();
    if (!des_carrega(&run)) { des_nova_run(); return; }
    moedas_ok = false;
    switch (run.estado) {
    case R_LOJA_INI: case R_LOJA: abre_loja_run(); break;
    case R_PARTIDA:               des_comeca_partida(); break;
    case R_VENCEU:                des_pos_vitoria(); break;
    case R_AMULETO:               abre_amuleto(); break;
    default:                      abre_mapa(); break;
    }
}
