// ===========================================================================
// Telas da partida: ordem, jogada, aposta, resultado, premio, loja
// e fim
// ===========================================================================
// Uma linha: "VOCÊ joga  ·  Moeda [comum]", e embaixo o que o dado faz. Se
// o que ele faz vai em duas linhas, a de cima sobe meia linha, para a
// primeira nao passar por cima da etiqueta.
static void quem_e_dado(int y, const char *quem, uint16_t cor, int tipo)
{
    int yd = y + TXT_H - 2;
    if (txt_quebra(TIPO[tipo].desc, LARG_TEXTO)) y -= txt_passo() / 2;
    char c[32];
    classe(tipo, c, sizeof c);
    int wq = gfx_largura(quem, 1), wn = gfx_largura(TIPO[tipo].nome, 1), wc = gfx_largura(c, 1) + 10;
    int x = GFX_W / 2 - (wq + 20 + wn + 12 + wc) / 2;
    gfx_texto(x, y, quem, cor, 1, true);
    txt_c(x + wq + 10, y, "·", C_TEXTO_M, false);
    x += wq + 20;
    gfx_texto(x, y, TIPO[tipo].nome, cor_dado(tipo), 1, true);
    int xc = x + wn + 12;
    ui_etiqueta(xc, y + 2, wc, TXT_H - 2, cor_rar(tipo));
    gfx_texto(xc + 5, y, c, cor_rar(tipo), 1, false);
    txt_c_duas(GFX_W / 2, yd, TIPO[tipo].desc, C_MARFIM_S, LARG_TEXTO);
}

static void dado_e_poder(int y, int tipo, bool medio)
{
    // Nome e, ao lado, a etiqueta "D8 · raro" na cor da raridade (meia linha
    // acima se o texto embaixo vai em duas).
    const char *d = medio ? TEXTO_MEDIO[tipo] : TIPO[tipo].desc;
    int yd = y + TXT_H - 1;
    if (txt_quebra(d, LARG_TEXTO)) y -= txt_passo() / 2;
    char c[32];
    classe(tipo, c, sizeof c);
    int wn = gfx_largura(TIPO[tipo].nome, 1), wc = gfx_largura(c, 1) + 10;
    int x = GFX_W / 2 - (wn + 12 + wc) / 2;
    gfx_texto(x, y, TIPO[tipo].nome, cor_dado(tipo), 1, true);
    int xc = x + wn + 12;
    ui_etiqueta(xc, y + 2, wc, TXT_H - 2, cor_rar(tipo));
    gfx_texto(xc + 5, y, c, cor_rar(tipo), 1, false);
    txt_c_duas(GFX_W / 2, yd, d, C_MARFIM_S, LARG_TEXTO);
}

// Tracinho discreto na cor da raridade, embaixo de um dado.
static void marca_rar(int x, int y, int tipo)
{
    gfx_rect(x - 7, y, 14, 2, cor_rar(tipo));
}

// Uma fileira de botoes. Com tinta, cada um tem a sua cor (a aposta em
// vermelho, correr em preto...), para reconhecer sem ler; o escolhido acende
// e ganha a moldura branca. Sem tinta, o escolhido fica na cor do jogador.
#define BOTAO_H 24
static int larg_botoes(const char **rot, int n)
{
    int larg = -12;
    for (int i = 0; i < n; i++) larg += gfx_largura(rot[i], 1) + 24 + 12;
    return larg;
}

// So as zonas de clique dos botoes, sem desenhar (o menu que espera um instante).
static void botoes_zonas(int y, const char **rot, const bool *ativo, int n)
{
    int x = GFX_W / 2 - larg_botoes(rot, n) / 2;
    for (int i = 0; i < n; i++) {
        int w = gfx_largura(rot[i], 1) + 24;
        if (ativo[i]) zona_clique(x, y, w, BOTAO_H, &cursor, i, KEY_ENTER);
        x += w + 12;
    }
}
static void botoes(int y, const char **rot, const bool *ativo, int n, const uint16_t *tinta)
{
    int x = GFX_W / 2 - larg_botoes(rot, n) / 2;
    for (int i = 0; i < n; i++) {
        int w = gfx_largura(rot[i], 1) + 24;
        bool cur = i == cursor && ativo[i];
        ui_botao(x, y, w, BOTAO_H, rot[i], tinta ? tinta[i] : 0, !ativo[i] ? UI_DESLIGADO : cur ? UI_FOCO : 0);
        if (ativo[i]) zona_clique(x, y, w, BOTAO_H, &cursor, i, KEY_ENTER);
        x += w + 12;
    }
}

// Os botoes de decisao (aposta, pronto): altura e icones, em sprite_em.
#define BOTAO_AP_H 28
static const char *const IC_FICHAS[] = { ".#######.", "#+++++++#", ".#######.", "#o#o#o#o#", ".#######.", "#o#o#o#o#", ".#######." };
static const char *const IC_SETA[] = { "...#...", "..###..", ".#####.", "###.###", "##...##" };
static const char *const IC_X[] = { "##...##", "###.###", ".#####.", "..###..", ".#####.", "###.###", "##...##" };
static const char *const IC_VISTO[] = { "......##", ".....##.", "##..##..", ".####...", "..##...." };

// A posicao na sequencia, numa plaquinha de metal com o algarismo gravado: a
// mesma embaixo dos lugares do painel e em cima do dado da mao que ja tem
// lugar. cx, cy e o meio; grande: 15 px, senao 13.
static void plaqueta_num(int cx, int cy, int k, uint16_t cor, uint16_t letra, bool grande)
{
    uint16_t r[4];
    rampa_de(cor, r);
    int s = grande ? 15 : 13, x = cx - s / 2, y = cy - s / 2;
    gfx_rect(x + 1, y + 1, s - 2, s - 2, r[2]);
    gfx_rect(x + 2, y + 1, s - 4, 1, r[3]);              // a luz na beira de cima
    gfx_rect(x + 1, y + s - 2, s - 2, 1, r[1]);          // e a sombra na de baixo
    ui_contorno(x, y, s, s, C_BARRA);
    char o[2] = { (char)('1' + k), 0 };
    numero_em(x + s / 2.0f, y + s / 2.0f, 13, o, letra, false);
}

// SUA VEZ: a plaquinha de ouro que desce na beira de cima do painel da
// sequencia quando chega a vez de uma pessoa (com um pulinho), fica um pouco
// e sai virando de lado, como placa que gira no prego. Com duas pessoas na
// mesa, diz de quem e a vez.
static float sai_mola(float q);          // desafio/desenho.inc
static int dois_perfil_de(int j);        // desafio/telas.inc: o perfil de quem joga em cada lugar (-1: visitante)
static void plaqueta_sua_vez(int cx, int y_beira)
{
    if (t_sua_vez <= 0 || fase != F_ORDEM) return;
    float e = SUA_VEZ_T - t_sua_vez - 0.12f;            // espera a mao chegar
    if (e < 0) return;
    char s[40];
    if (modo == M_DOIS) snprintf(s, sizeof s, dois_perfil_de(vez) >= 0 ? "VEZ DE %s" : "VEZ DO %s", J[vez].nome);   // o nome do perfil, ou VISITANTE
    else snprintf(s, sizeof s, "SUA VEZ");
    int f = fonte_de(true), W = gfx_largura(s, f) + 22, h = UI_PLAQUETA_H + 2;
    float q = t_sua_vez < 0.22f ? t_sua_vez / 0.22f : 1;
    int w = (int)(W * q);
    if (w < 4) return;
    int dy = e < 0.3f ? (int)((1 - sai_mola(e / 0.3f)) * -14) : 0;
    int x = cx - w / 2, y = y_beira - h / 2 - 2 + dy;
    uint16_t r[4];
    rampa_de(modo == M_DOIS ? J[vez].cor : C_OURO, r);   // com dois na mesa, na cor de quem joga
    ui_sombra(x, y, w, h);
    gfx_rect(x + 1, y + 1, w - 2, h - 2, r[2]);
    gfx_rect(x + 2, y + 1, w - 4, 1, r[3]);              // a luz na beira de cima
    gfx_rect(x + 1, y + h - 2, w - 2, 1, r[1]);          // e a sombra na de baixo
    ui_contorno(x, y, w, h, C_BARRA);
    if (q < 1) return;
    gfx_rect(x + 4, y + h / 2 - 1, 2, 2, r[0]);          // os pregos
    gfx_rect(x + w - 6, y + h / 2 - 1, 2, 2, r[0]);
    gfx_texto(x + 11, y - 1, s, C_BARRA, f, true);
}

// O lugar de um dado que ainda nao chegou: a silhueta dele pontilhada, com a
// beira cheia.
static void silhueta_dado(float cx, float cy, float r, int lados, uint16_t cor, float dens)
{
    float vx[16], vy[16];
    int n = forma(lados == 2 ? 100 : lados, cx, cy, r, 0, vx, vy);
    poligono_dens(vx, vy, n, cor, dens);
    for (int i = 0; i < n; i++) {
        int j = (i + 1) % n;
        gfx_linha((int)lroundf(vx[i]), (int)lroundf(vy[i]), (int)lroundf(vx[j]), (int)lroundf(vy[j]), cor);
    }
}

// Os lugares da fila de j no meio da mesa, 1 » 2 » 3 » 4: o dado que ja tem
// lugar, ou a silhueta pontilhada do que falta - o da vez em ouro, com a
// forma do dado em foco (lados_cur; 0: um D6) -, e embaixo de cada um a
// plaquinha com a posicao. Devolve onde o ultimo lugar termina, a direita.
#define LUGAR_PASSO 44
#define LUGAR_R     12
static int lugar_x(int cabe, int k) { return GFX_W / 2 + (2 * k - (cabe - 1)) * LUGAR_PASSO / 2; }
static int linha_lugares(int j) { return j == baixo ? CENTRO + 6 : CENTRO - 14; }
static unsigned lugar_voando;                // os lugares (bit k) cujo dado ainda voa da mao para la
static int lugares_fila(int j, int ry, int lados_cur)
{
    const fila_t *f = &F[j];
    int cabe = max_fila(j);
    for (int k = 0; k < cabe; k++) {
        int x = lugar_x(cabe, k);
        if (k) txt_c(x - LUGAR_PASSO / 2, ry - 11, "»", C_FELTRO2, false);
        bool feito = k < f->n, proximo = k == f->n;
        if (feito && k == 0 && f->grudado) {         // grudado pelo Chiclete: ja pousado, com o numero e a goma
            ad_face = ad_fila(j, 0);
            marca_nivel = f->tipo[0] == D_JINGLE ? f->fixo[0] : -1;   // a copia do Jingle leva o laco verde
            desenha_dado((float)x, (float)ry, LUGAR_R, f->tipo[0], j, 0, f->valor[0], 2, false);
            marca_nivel = -1;
            chiclete_goma(x, ry, LUGAR_R, 1);
        } else if (feito && (lugar_voando >> k & 1)) {   // o dado ainda vem da mao (desenha_ordem): o lugar espera por ele
            silhueta_dado((float)x, (float)ry, LUGAR_R, 6, C_OURO, 0.22f);
        } else if (feito) {
            const peca_t *pf = peca_fila(j, k);      // a da bolsa (com os adesivos); a carta do Coringa nao tem
            peca_t pc = pf ? *pf : (peca_t){ .tipo = f->tipo[k], .fixo = f->fixo[k] };
            pc.fixo = f->fixo[k];
            peca_parada((float)x, (float)ry, LUGAR_R, pc, j);
        } else if (proximo && lados_cur) {
            float pulsa = 0.3f + 0.12f * sinf(t_fase * 5);
            silhueta_dado((float)x, (float)ry, LUGAR_R, lados_cur, C_OURO, pulsa);
        } else silhueta_dado((float)x, (float)ry, LUGAR_R, 6, proximo ? C_OURO : C_FELTRO2, 0.22f);
        plaqueta_num(x, ry + LUGAR_R + 12, k, feito ? C_LATAO : proximo ? C_OURO : C_EBANO_B,
                     feito || proximo ? C_BARRA : C_TEXTO_M, false);
    }
    return lugar_x(cabe, cabe - 1) + LUGAR_R;
}

// Montagem da fila: a mao comprada aparece na linha do jogador, um dado de
// cada vez saindo da bolsa. A plaquinha dourada e a posicao na fila.
// O dado da mao com o poder desligado agora (poder_desligado) fica apagado:
// so o desenho dele perde a cor, nao o feltro em volta. Acinzentado mas com
// o claro e o escuro de sempre (o numero se le: o dado ainda pontua), e de
// vez em quando a cor volta um pouco, devagar, e some de novo. apagado_guarda
// guarda o quadrado antes de desenhar o dado; apagado_aplica tira a cor do que mudou.
#define APAGADO_R 30
static uint16_t apagado_antes[(2 * APAGADO_R) * (2 * APAGADO_R)];
static void apagado_guarda(int cx, int cy)
{
    uint16_t *fb = gfx_alvo() ? gfx_alvo() : display_fb();
    for (int y = 0; y < 2 * APAGADO_R; y++)
        for (int x = 0; x < 2 * APAGADO_R; x++) {
            int px = cx - APAGADO_R + x, py = cy - APAGADO_R + y;
            if (px >= 0 && py >= 0 && px < GFX_W && py < GFX_H) apagado_antes[y * 2 * APAGADO_R + x] = fb[py * GFX_W + px];
        }
}
static void apagado_aplica(int cx, int cy, int i)
{
    // A volta da cor: uma vez a cada 6 a 9 s (cada dado no seu tempo), por 1,6 s.
    float per = 6.0f + (float)(i % 3) * 1.4f, t = fmodf(t_relogio + (float)i * 2.3f, per);
    float volta = t < 1.6f ? sinf(t / 1.6f * 3.1416f) : 0;
    int cinza = 68 - (int)(volta * 40);                      // % de cinza: 68 parado, 28 no auge da volta
    uint16_t *fb = gfx_alvo() ? gfx_alvo() : display_fb();
    for (int y = 0; y < 2 * APAGADO_R; y++)
        for (int x = 0; x < 2 * APAGADO_R; x++) {
            int px = cx - APAGADO_R + x, py = cy - APAGADO_R + y;
            if (px < 0 || py < 0 || px >= GFX_W || py >= GFX_H) continue;
            uint16_t *c = &fb[py * GFX_W + px];
            if (*c == apagado_antes[y * 2 * APAGADO_R + x]) continue;
            int r = (*c >> 11 & 31) * 255 / 31, g = (*c >> 5 & 63) * 255 / 63, b = (*c & 31) * 255 / 31;
            int l = (r * 77 + g * 150 + b * 29) >> 8;             // o mesmo claro, sem a cor
            l = l * 88 / 100 + 10;
            *c = gfx_mistura(*c, RGB(l, l, l + 4 > 255 ? 255 : l + 4), cinza);
        }
}

// A previa do poder (P3): o dado escolhido na mao de quem joga aqui (o do
// cursor; no online, tambem o do mouse) mostra, um de cada vez, os lados que
// ligam o poder dele - com o brilho e a animacao do poder - e depois os que
// ligam contra o dono. Cada lado e um lance de mentira: o dado cai nele como
// o primeiro de uma sequencia, com os adesivos (o Avesso vira, a Nota Dez
// sobe, o Remendo soma) e as regras do pouso, numa copia da mesa que volta
// como estava. O lado que ainda depende do acaso depois de cair (o Explosivo
// no 8, a Matrioska que abre, o Bumerangue, o Reflexivo) fica de fora; o
// Chumbo so puxa o lance, nao muda o que cada lado faz. So ha previa quando
// os lados nao fazem todos a mesma coisa (o Tudo ou Nada: o 2 liga, o 1 e
// contra o dono).
static int pv_lado, pv_chamadas;
static bool pv_incerto;
static int pv_sorteio(int n)                 // o 1o sorteio e o lado; depois disso, o lado depende do acaso
{
    (void)n;
    if (pv_chamadas++) pv_incerto = true;
    return pv_chamadas == 1 ? pv_lado : 1;
}
static int pv_semente(int n) { (void)n; return 1; }   // a semente do tremor do Terremoto: nao muda o lance
static bool previa_lados(int j, int i, uint32_t *bom, uint32_t *mau)
{
    *bom = *mau = 0;
    if (i < 0 || i >= J[j].n_col) return false;
    const peca_t *pc = &J[j].col[i];
    int t = pc->tipo, lados = TIPO[t].lados > 31 ? 31 : TIPO[t].lados, ef = TIPO[t].efeito;
    peca_t q = *pc;                              // sem o Chumbo: ele so puxa o lance
    for (int l = 0; l < AD_LADOS; l++) if (q.ad[l] == AD_CHUMBO) q.ad[l] = AD_NADA;
    mesa_t m;
    guarda_mesa(&m);
    amul_t am = am_disparou;
    uint16_t bon = bonecas_ult;
    bool maxi = lance_no_maximo, prensa0 = lance_prensa;
    lance_no_maximo = false;
    lance_prensa = prensa_vale(j, t);
    uint32_t certo = 0;
    for (int s = 1; s <= lados; s++) {
        memset(F, 0, sizeof F);
        for (int a = 0; a < 2; a++) for (int k = 0; k < N_FILA; k++) F[a].idx[k] = -1;
        fila_t *f = &F[j];
        f->tipo[0] = (uint8_t)t;
        f->fixo[0] = pc->fixo;
        f->idx[0] = (int8_t)i;
        f->n = 2;                                // o primeiro, com mais depois dele (o Estilingue arma)
        pv_lado = s; pv_chamadas = 0; pv_incerto = false;
        lance_t l = lanca_peca(t, pc->fixo, &q, pv_sorteio);
        f->cru[0] = f->valor[0] = l.x;
        f->lado[0] = (uint8_t)l.lado;
        f->bonecas[0] = l.bonecas;
        f->bomba[0] = l.bomba;
        f->bomba1[0] = (int8_t)l.x1;
        f->descarte[0] = (uint8_t)l.menor;
        f->lancados = 1;
        pousa(j, 0, ef == EF_TERREMOTO ? pv_semente : pv_sorteio);
        if (pv_incerto) continue;
        int a = poder_armado(j, 0);
        if (!a && f->est[0] == V_ANULADO) a = 2;   // o Vidro que quebra, o Agouro que zera: contra o dono
        certo |= 1u << s;
        if (a == 1) *bom |= 1u << s;
        else if (a == 2) *mau |= 1u << s;
    }
    volta_mesa(&m);
    am_disparou = am;
    bonecas_ult = bon;
    lance_no_maximo = maxi;
    lance_prensa = prensa0;
    if (*bom == certo || *mau == certo || !(*bom | *mau)) *bom = *mau = 0;   // todos iguais: nada para mostrar
    return *bom || *mau;
}
// O lado da previa no tempo t: os que ligam, depois os contra o dono, 1,1 s
// cada. O do cursor comeca do primeiro quando o cursor chega nele.
static int pv_cur = -1;                      // o dado do cursor com previa (vez * 64 + i; -1: nenhum)
static float pv_desde, pv_visto = -1;
static float previa_t(int quem)
{
    float d = t_relogio - pv_visto;              // (o t_relogio volta a 0 a cada 1000 s: d negativo recomeca)
    if (quem != pv_cur || d < 0 || d > 0.2f) { pv_cur = quem; pv_desde = t_relogio; }
    pv_visto = t_relogio;
    float t = t_relogio - pv_desde;
    return t > 0 ? t : 0;
}
static int previa_face(uint32_t bom, uint32_t mau, float t, bool *bem)
{
    int faces[32], n = 0;
    for (int s = 1; s < 32; s++) if (bom >> s & 1) faces[n++] = s;
    for (int s = 1; s < 32; s++) if (mau >> s & 1) faces[n++] = s;
    int q = t > 0 ? (int)(t / 1.1f) % n : 0;
    int s = faces[q];
    *bem = bom >> s & 1;
    return s;
}
// O dado da mao mostrando o lado s da previa: caido nele (o adesivo do lado
// na face, o selinho dele aceso), com o brilho e a animacao do poder.
static void peca_previa(float x, float y, float r, peca_t p, int dono, int s, bool bem)
{
    brilho_poder(x, y, r, p.tipo, 0, bem);
    ad_face = ad_no_lado(&p, s);
    marca_nivel = p.fixo;
    desenha_dado(x, y, r, p.tipo, dono, 0, lado_mostra(p.tipo, s), 2, false);
    marca_nivel = -1;
    ad_selos(x, y, r, &p, s);
    if (p.selo) lacre_cera((int)(x + r * 0.72f), (int)(y - r * 0.72f), r >= 16 ? 4 : 3, 0);
    if (p.capa) capa_aura((int)x, (int)y, r, 1, 0, 0);
    marca_protecao(x, y, r, nao_anulavel_t(p.tipo), nao_roubavel_t(p.tipo));
    anima_poder((int)x, (int)y, (int)r, p.tipo, 0);
}

// A escolha tem movimento, e o dado nunca esta em dois lugares: o escolhido
// salta da mao para o lugar dele na sequencia (e volta pelo mesmo arco ao
// ser tirado); na mao fica a silhueta pontilhada dele, com a plaquinha da
// posicao. ordv_*: a posicao de cada dado da mao no quadro de antes e desde
// quando ele voa (so desenho: a regra ja mudou na hora da tecla).
#define ORD_VOO_T 0.16f
static int8_t ordv_ord[MAO];                 // -1: na mao
static float  ordv_desde[MAO];               // t_relogio da ultima troca (< 0: parado)
static int    ordv_vez = -1, ordv_rodada = -1, ordv_n = -1;
static unsigned ordv_partida;
static float  ordv_fase;
// Quanto o dado i da mao esta fora dela: 0 na mao, 1 no lugar dele; no meio,
// voando. 'de' recebe o lugar de onde (ou para onde) ele voa.
static float ordem_voo(int i, int ordem, int *de)
{
    int antes = ordv_ord[i] <= -2 ? -1 : ordv_ord[i];        // (<= -2: ja voltando para a mao, do lugar -2 - k)
    if (antes != ordem) {
        bool voa = (antes < 0) != (ordem < 0);                // entrou ou saiu (so mudar de lugar nao voa)
        ordv_desde[i] = voa ? t_relogio : -1;
        ordv_ord[i] = (int8_t)(voa && ordem < 0 ? -2 - antes : ordem);
    }
    int ant = ordv_ord[i];
    *de = ant <= -2 ? -2 - ant : ordem;
    float e = ordv_desde[i] < 0 ? ORD_VOO_T : t_relogio - ordv_desde[i];
    if (e < 0 || e >= ORD_VOO_T) {                           // chegou (ou o relogio deu a volta)
        ordv_desde[i] = -1;
        if (ant <= -2) ordv_ord[i] = -1;
        return ordem >= 0 ? 1 : 0;
    }
    float q = e / ORD_VOO_T;
    if (q < 0.01f) q = 0.01f;                                // (ja no ar desde o primeiro quadro)
    return ordem >= 0 ? q : 1 - q;
}
static void desenha_ordem(void)
{
    jogador_t *p = &J[vez];
    fila_t *f = &F[vez];
    int y = zona(vez), n = p->n_mao;
    int cabe = max_fila(vez), ry = linha_lugares(vez);
    // Outra montagem (outra vez, outra rodada, outra mao): ninguem voa.
    if (ordv_vez != vez || ordv_rodada != rodada || ordv_n != n || ordv_partida != partida_num || t_fase < ordv_fase) {
        for (int i = 0; i < MAO; i++) {
            ordv_ord[i] = -1;
            ordv_desde[i] = -1;
            for (int k = 0; k < f->n && i < n; k++) if (f->idx[k] == p->mao[i]) ordv_ord[i] = (int8_t)k;
        }
        ordv_vez = vez; ordv_rodada = rodada; ordv_n = n; ordv_partida = partida_num;
    }
    ordv_fase = t_fase;
    lugar_voando = 0;
    int voa_i[MAO], voa_k[MAO], n_voa = 0;       // os que estao no ar: desenhados no fim, por cima
    float voa_q[MAO];
    for (int i = 0; i < n; i++) {
        float chega = i * 0.07f;
        if (t_fase < chega) continue;
        float q = (t_fase - chega) / 0.18f;
        if (q > 1) q = 1;
        int dy = (int)((1 - q) * (vez == baixo ? 40 : -40));   // vem do lado da bolsa
        int x = GFX_W / 2 + (int)((i - (n - 1) / 2.0f) * 54);
        int ordem = -1;
        for (int k = 0; k < f->n; k++) if (f->idx[k] == p->mao[i]) ordem = k;
        bool cur = i == cursor && q >= 1;
        if (cur) ui_selecao(x - 25, y - 25, 50, 50, p->cor);
        int rs = respira(i);                     // esperando na mao: respira
        caixa_fechada = p == &J[0] && p->mao[i] == embrulho;
        int de = -1;
        float fora = ordem_voo(i, ordem, &de);   // 0: na mao; 1: no lugar dele; no meio: voando
        if (fora > 0) {
            // Fora da mao: aqui fica a silhueta dele (o embrulho nao entrega
            // a forma), com a plaquinha da posicao.
            int lados = caixa_fechada ? 6 : TIPO[p->col[p->mao[i]].tipo].lados;
            silhueta_dado((float)x, (float)(y + dy), 17, lados, cur ? p->cor : gfx_mistura(C_FELTRO2, C_LATAO, 45), 0.22f);
            if (fora < 1 && de >= 0 && n_voa < MAO) {
                voa_i[n_voa] = i; voa_k[n_voa] = de; voa_q[n_voa++] = fora;
                if (ordem >= 0) lugar_voando |= 1u << ordem;
            }
            if (ordem >= 0) plaqueta_num(x + 16, y - 17, ordem, C_OURO, C_BARRA, true);
            if (cur) gfx_rect(x - 16, y + 23, 32, 3, p->cor);
            zona_clique(x - 25, y - 25, 50, 50, &cursor, i, KEY_ENTER);
            if (p == &J[0] && p->mao[i] == embrulho) dica_zona(x - 25, y - 25, 50, 50, DICA_DADO, DICA_EMBRULHO);
            else if (vez_daqui()) dica_peca_mao(x - 25, y - 25, 50, 50, &p->col[p->mao[i]], vez);
            else dica_peca(x - 25, y - 25, 50, 50, &p->col[p->mao[i]]);
            caixa_fechada = false;
            continue;
        }
        if (cur) brilho_passa = mola_brilho();          // pulou: o brilho passa junto
        bool apaga = !caixa_fechada && vez_daqui() && poder_desligado(vez, p->col[p->mao[i]].tipo);   // nao rende agora: apagado
        if (apaga) apagado_guarda(x, y + dy + rs);
        uint32_t pb, pm;                         // a previa do poder: no escolhido (no online, tambem no do mouse)
        bool previa = q >= 1 && vez_daqui() && !caixa_fechada && !apaga
                   && (cur || (modo == M_ONLINE && mouse_em(x - 25, y - 25, 50, 50)))
                   && previa_lados(vez, p->mao[i], &pb, &pm);
        float py = (float)(y + dy - (cur ? 3 + mola_px() : 0) + rs);
        if (previa) {
            bool bem;
            int s = previa_face(pb, pm, cur ? previa_t(vez * 64 + i) : t_relogio, &bem);
            peca_previa((float)x, py, 17, p->col[p->mao[i]], vez, s, bem);
        } else peca_parada((float)x, py, 17, p->col[p->mao[i]], vez);
        if (apaga) apagado_aplica(x, y + dy + rs, i);
        if (!cur && q >= 1) marca_rar(x, y + 24, p->col[p->mao[i]].tipo);
        if (cur) gfx_rect(x - 16, y + 23, 32, 3, p->cor);
        if (cosmo_recem[vez][p->mao[i]]) cosmo_chegou(x, y + dy + rs, p->col[p->mao[i]].tipo, t_fase - cosmo_chega(p, i));   // evoluiu: o nome novo
        zona_clique(x - 25, y - 25, 50, 50, &cursor, i, KEY_ENTER);
        if (p == &J[0] && p->mao[i] == embrulho) dica_zona(x - 25, y - 25, 50, 50, DICA_DADO, DICA_EMBRULHO);
        else if (vez_daqui()) dica_peca_mao(x - 25, y - 25, 50, 50, &p->col[p->mao[i]], vez);
        else dica_peca(x - 25, y - 25, 50, 50, &p->col[p->mao[i]]);
    }

    // No meio da mesa, so a fila: os lugares sendo preenchidos e o pronto.
    // O que o dado em foco faz fica na dica do mouse (ou no I).
    int no_cur = n && cursor < n ? p->mao[cursor] : -1;
    for (int k = 0; k < f->n; k++) if (f->idx[k] == no_cur) no_cur = -1;   // ja na fila: o ENTER tira
    int lados_cur = no_cur < 0 ? 0 : p == &J[0] && no_cur == embrulho ? 6   // o embrulho nao entrega a forma
                  : TIPO[p->col[no_cur].tipo].lados;
    int fim = lugares_fila(vez, ry, lados_cur);
    lugar_voando = 0;
    for (int v = 0; v < n_voa; v++) {            // os que voam entre a mao e o lugar: num arco, mudando de tamanho
        int i = voa_i[v];
        float q = voa_q[v], e = q * q * (3 - 2 * q);
        float hx = GFX_W / 2 + (i - (n - 1) / 2.0f) * 54, lx = (float)lugar_x(cabe, voa_k[v]);
        float fx = hx + (lx - hx) * e, fy = y + (ry - y) * e - sinf(q * 3.1416f) * 12;
        caixa_fechada = p == &J[0] && p->mao[i] == embrulho;
        peca_parada(fx, fy, 17 + (LUGAR_R - 17) * e, p->col[p->mao[i]], vez);
    }
    caixa_fechada = false;
    for (int k = 0; k < f->n; k++)               // clicar num dado da sequencia tira ele dela
        for (int i = 0; i < n; i++)
            if (p->mao[i] == f->idx[k]) zona_clique(lugar_x(cabe, k) - 16, ry - 16, 32, 32, &cursor, i, KEY_ENTER);
    if (f->n) {                                  // o pronto, logo depois do ultimo lugar
        const char *pr = "pronto";
        int wp = 10 + 8 + 6 + gfx_largura(pr, 1) + 12, bx = fim + 22, by = ry - BOTAO_H / 2 - 1, d;
        bool em = mouse_em(bx, by, wp, BOTAO_H), cheia = f->n >= cabe;
        uint16_t c = ui_botao_face(bx, by, wp, BOTAO_H, C_VERDE, em || cheia ? UI_FOCO : 0, &d);
        if (cheia && !em) ui_cantos_em(bx, by, wp, BOTAO_H + 1, C_OURO, 3 + ui_respira());   // cheia: so falta confirmar
        sprite_em(bx + 10 + 4, by + d + (BOTAO_H - 4) / 2, IC_VISTO, 5, C_MARFIM, C_BRANCO, C_MARFIM, false, 0);
        gfx_texto(bx + 10 + 8 + 6, by + d + (BOTAO_H - 4 - TXT_H) / 2 + 1, pr, c, 1, false);
        zona_clique(bx, by, wp, BOTAO_H, NULL, 0, KEY_TAB);
    }
    plaqueta_sua_vez(GFX_W / 2, vez == baixo ? ry - 34 : ry + LUGAR_R + 36);   // do lado de longe da mao
    // Entre a fila e a mao de quem joga aqui: com o cursor (teclado ou
    // controle) num dado apagado, por que ele nao rende; senao, nas tres
    // primeiras rodadas, as teclas de montar a sequencia (com controle, os botoes dele).
    if (vez_daqui() && t_fase > 0.5f) {
        int ly = vez == baixo ? (ry + LUGAR_R + 18 + y - 20) / 2 - TECLA_H / 2
                              : (y + 26 + ry - LUGAR_R - 2) / 2 - TECLA_H / 2;
        const char *desl = NULL;
        if (cursor >= 0 && cursor < p->n_mao && !(p == &J[0] && p->mao[cursor] == embrulho))
            desl = poder_desligado(vez, p->col[p->mao[cursor]].tipo);
        if (desl) {
            const char *a = "Poder desativado: ";
            int wa = gfx_largura(a, fonte_de(true)), x0 = GFX_W / 2 - (wa + gfx_largura(desl, fonte_de(false))) / 2;
            int ty = ly + (TECLA_H - TXT_H) / 2 - 3;
            txt(x0, ty, a, C_VINHO_CLR, true);
            txt(x0 + wa, ty, desl, C_MARFIM_S, false);
        } else if (rodada <= 3) teclas_c(GFX_W / 2, ly, "ENTER escolhe  ·  TAB joga  ·  BACKSPACE tira", C_TEXTO_M);
    }
}

// Chance (%) de o proximo dado de j derrubar alguma coisa: ele mesmo ou o
// que valia antes. Joga o lance muitas vezes numa copia da mesa, com as
// regras de verdade (Gemeo, Bumerangue, Teimoso, Sentinela, Vidro...); o
// sorteio e o da IA, guardado e devolvido, para nada do jogo mudar.
static int chance_cair(int j)
{
    static fila_t c_fila;                       // a mesa da ultima conta: so refaz se mudou
    static int c_vez = -1, c_valor = 0;
    fila_t *f = &F[j];
    int k = f->lancados;
    if (k >= f->n) return 0;
    if (c_vez == j && !memcmp(&c_fila, f, sizeof c_fila)) return c_valor;
    memcpy(&c_fila, f, sizeof c_fila);
    uint8_t antes[N_FILA];
    memcpy(antes, f->est, sizeof antes);
    bool ego = f->tipo[k] == D_EGOISTA;          // o Egoista derruba os outros de proposito
    mesa_t m;
    guarda_mesa(&m);
    uint32_t sem = semente_ia;
    const int N = 2000;
    int caiu = 0;
    for (int a = 0; a < N; a++) {
        semeia_ia(0xC4A1u + (uint32_t)rodada * 31u + (uint32_t)k, a);
        sim_lanca(j);
        bool c = f->est[k] != V_VALIDO || (f->tipo[k] == D_TUDO_NADA && f->cru[k] == 1);
        for (int i = 0; i < k && !c && !ego; i++) c = antes[i] == V_VALIDO && f->est[i] != V_VALIDO;
        caiu += c;
        volta_mesa(&m);
    }
    semente_ia = sem;
    c_vez = j;
    c_valor = (caiu * 100 + N / 2) / N;
    return c_valor;
}


// O risco do proximo dado (no botao "jogar" e na luz atras dele): sempre,
// em toda dificuldade, para quem joga - na vez do computador nem ha botao.
static bool mostra_chance(void) { return !(cpu >> vez & 1); }

// O que o botao "parar" diz a quem joga em segundo: com a mesa certa, a
// previa do fim (vence, empata ou perde, e por quanto). Se algo ainda vira
// sozinho no fim (a carta do Coringa, um Oculto, um Terremoto, um Espelho
// esperando, uma Ficha Coringa), e so "parar". (Vencendo de vez, a vez ja
// acaba sozinha: ja_vence.)
static void rotulo_parar(char *s, int n)
{
    if (fim_em_aberto()) { snprintf(s, (size_t)n, "parar"); return; }
    desfecho_t d;
    calcula_desfecho(&d, false);
    int dif = d.total[vez] - d.total[outro(vez)];
    if (dif > 0)      snprintf(s, (size_t)n, "parar: vence por %d", dif);
    else if (dif < 0) snprintf(s, (size_t)n, "parar: perde por %d", -dif);
    else              snprintf(s, (size_t)n, "parar: empata");
}

// Com dois na mesma mesa, o menu do meio chega um pouco para o lado de quem
// decide: mais para baixo na vez de quem senta embaixo, mais para cima na de
// quem senta em cima (ali cabe menos, entre a fila de cima e o meio). Anda
// junto com a luz da vez (hora.inc), quando ela atravessa a mesa.
static int menu_da_vez(void)
{
    if (modo != M_DOIS) return 0;
    float t = vez_luz_y < 0 ? (vez == baixo ? 0.0f : 1.0f)
            : (vez_luz_y - zona(baixo)) / (float)(zona(outro(baixo)) - zona(baixo));   // 0 embaixo, 1 em cima
    if (t < 0) t = 0;
    if (t > 1) t = 1;
    return (int)lroundf(10 - 22 * t);
}

static void desenha_joga(void)
{
    jogador_t *p = &J[vez];
    fila_t *f = &F[vez];
    char t[64];
    snprintf(t, sizeof t, "%s joga", p->nome);
    int y1 = CENTRO - 40 + menu_da_vez();

    // Os botoes primeiro: a largura do painel depende deles.
    char parar[40] = "parar", jogar[40] = "jogar";
    const char *rot[2] = { jogar, parar };
    if (fase == F_JOGA) {
        // Para quem joga em segundo, o botao ja diz o que parar significa.
        if (vez != primeiro && f->lancados) rotulo_parar(parar, sizeof parar);
        if (f->lancados == 0) snprintf(parar, sizeof parar, "voltar à sequência");
        if (f->lancados && f->lancados < f->n && mostra_chance()) {
            int c = chance_cair(vez);
            if (c <= 0) snprintf(jogar, sizeof jogar, "jogar: sem risco");
            else        snprintf(jogar, sizeof jogar, "jogar: %d%% de risco", c);
        }
    }
    // Rolando, o dado que voa fala sozinho. No veredito do dia a dia (vale 5,
    // caiu) fala o numero que sobe do dado; o painel so aparece para o que
    // e especial, numa linha.
    if (fase == F_ROLANDO || fase == F_ARRUMA || (fase == F_VEREDITO && ver_comum)) { pote_mesa(); return; }
    // A maquina joga com a mesa limpa: nem o nome nem o dado da vez, so os
    // dados caindo (o que for especial ainda aparece no veredito).
    if (fase == F_JOGA && anuncia_maquina()) { pote_mesa(); return; }
    if (fase == F_VEREDITO) {
        uint16_t c = ver_tipo == 0 || ver_tipo == 5 ? C_OURO : ver_tipo == 2 ? C_ACO
                   : ver_tipo == 4 ? gfx_mistura(C_EGO, C_BRANCO, 25) : C_VINHO_CLR;
        int larg = larg_painel(gfx_largura(veredito, 1), 160);
        pote_mesa();
        // (o numero que ainda sobe do dado nao fica por baixo da placa)
        if (!flutua_reserva(FR_VEREDITO, GFX_W / 2 - larg / 2, GFX_W / 2 + larg / 2, y1 - 5, y1 + TXT_H + 3, true)) return;
        painel(y1 - 5, TXT_H + 8, larg);
        txt_c(GFX_W / 2, y1 - 1, veredito, c, false);
        return;
    }
    // Sem quadro, como a aposta: quem joga, o dado da vez e os botoes, direto
    // sobre o feltro.
    bool prox = fase == F_JOGA && f->lancados < f->n;     // o proximo dado da fila, junto do nome
    bool menu = fase == F_JOGA && !anuncia_maquina();     // a maquina joga sem botoes

    // O numero que ainda sobe do dado que acabou de pousar nao entra no
    // menu: para antes dele ou, se nao couber, o menu espera um instante.
    pote_mesa();
    bool ativo[2] = { f->lancados < f->n, true };
    if (menu) {
        int by = y1 + (prox ? 2 * TXT_H : TXT_H) + 1, larg = larg_botoes(rot, 2), lt = gfx_largura(t, 1);
        if (prox) {
            char c[32];
            classe(tipo_de(vez, f->lancados), c, sizeof c);
            int ld = gfx_largura(TIPO[tipo_de(vez, f->lancados)].desc, fonte_de(false));
            lt += 20 + gfx_largura(TIPO[tipo_de(vez, f->lancados)].nome, 1) + 12 + gfx_largura(c, 1) + 10;
            if (ld > LARG_TEXTO) ld = LARG_TEXTO;
            if (ld > lt) lt = ld;
        }
        if (lt > larg) larg = lt;
        int alto = y1 + 3 - (prox && txt_quebra(TIPO[tipo_de(vez, f->lancados)].desc, LARG_TEXTO) ? txt_passo() / 2 : 0);
        // (esperando, os botoes ja atendem o toque, como o ENTER atende)
        if (!flutua_reserva(FR_MENU, GFX_W / 2 - larg / 2 - 4, GFX_W / 2 + larg / 2 + 4, alto, by + BOTAO_H + 3, true)) { botoes_zonas(by, rot, ativo, 2); return; }
    }
    if (prox) quem_e_dado(y1, t, p->cor, tipo_de(vez, f->lancados));
    else txt_c(GFX_W / 2, y1, t, p->cor, true);

    if (menu) {
        static const uint16_t TINTA_JOGA[2] = { RGB(38, 96, 64), RGB(40, 62, 104) };   // jogar, parar
        botoes(y1 + (prox ? 2 * TXT_H : TXT_H) + 1, rot, ativo, 2, TINTA_JOGA);
    }
}

// Os botoes da aposta: maiores que os outros, cada um com o seu desenho e a
// sua cor, para nao errar no clique ligeiro. Passar: o visto. Pagar: as
// fichas. Apostar 10 e dobrar: as fichas e uma seta. Apostar 25: as fichas e
// tres setas. Correr: o X vermelho no ebano, afastado dos outros.
#define AP_VAO     14                    // entre um botao e outro
#define AP_LONGE   34                    // e do correr para o vizinho
static int icone_aposta_w(int op)
{
    return op == OP_PASSAR ? 8 : op == OP_CORRER ? 7 : op == OP_PAGAR ? 9 : 9 + 2 + 7;
}
static void icone_aposta(int op, int x, int cy)
{
    if (op == OP_PASSAR) { sprite_em(x + 4, cy, IC_VISTO, 5, C_MARFIM, C_BRANCO, C_MARFIM, false, 0); return; }
    if (op == OP_CORRER) { sprite_em(x + 3, cy, IC_X, 7, C_VERMELHO, C_ROSA, C_VERMELHO, false, 0); return; }
    sprite_em(x + 4, cy + 1, IC_FICHAS, 7, C_MARFIM, C_BRANCO, C_VERMELHO, false, 0);   // a pilha de fichas, de lado
    if (op == OP_APOSTAR10 || op == OP_AUMENTAR) sprite_em(x + 14, cy - 1, IC_SETA, 5, C_AMARELO, C_BRANCO, C_AMARELO, false, 0);
    if (op == OP_APOSTAR25)                                  // tres setas, uma em cima da outra
        for (int i = 0; i < 3; i++) sprite_em(x + 14, cy - 4 + i * 4, IC_SETA, 5, C_AMARELO, C_BRANCO, C_AMARELO, false, 0);
}
static int larg_aposta(const int *op, int n, char rot[][24], int *w)
{
    int tot = 0;
    for (int i = 0; i < n; i++) {
        w[i] = 10 + icone_aposta_w(op[i]) + 6 + gfx_largura(rot[i], 1) + 12;
        tot += w[i] + (i ? (op[i] == OP_CORRER || op[i - 1] == OP_CORRER ? AP_LONGE : AP_VAO) : 0);
    }
    return tot;
}
static void botoes_aposta(int y, const int *op, int n, char rot[][24], bool desenha)
{
    int w[4], x = GFX_W / 2 - larg_aposta(op, n, rot, w) / 2;
    for (int i = 0; i < n; i++) {
        if (i) x += op[i] == OP_CORRER || op[i - 1] == OP_CORRER ? AP_LONGE : AP_VAO;
        if (!desenha) {                          // (esperando o numero: so a zona do clique)
            zona_clique(x, y, w[i], BOTAO_AP_H, &cursor, i, KEY_ENTER);
            x += w[i];
            continue;
        }
        int d;
        uint16_t c = ui_botao_face(x, y, w[i], BOTAO_AP_H, tinta_op(op[i]), i == cursor ? UI_FOCO : 0, &d);
        if (op[i] == OP_CORRER) c = C_ROSA;                  // o correr fala em vermelho
        icone_aposta(op[i], x + 10, y + d + (BOTAO_AP_H - 4) / 2);
        gfx_texto(x + 10 + icone_aposta_w(op[i]) + 6, y + d + (BOTAO_AP_H - 4 - TXT_H) / 2 + 1, rot[i], c, 1, false);
        zona_clique(x, y, w[i], BOTAO_AP_H, &cursor, i, KEY_ENTER);
        x += w[i];
    }
}

// A aposta sem quadro: so a pergunta, grande, sobre o feltro, com uma linha
// curta do que aconteceu em cima dela e os botoes embaixo. A maquina decide
// sem nada na mesa: o lance dela aparece junto do placar (desenha_lances).
static void desenha_aposta(void)
{
    if (anuncia_maquina()) { pote_mesa(); return; }
    char ctx[96], q[48];
    int y1 = CENTRO - 30 + ui_entra(t_fase, 0, UI_ENTRA_PLACA) + menu_da_vez();   // entra como as placas (interface.inc)
    // O contexto: quem fez quantos pontos e o lance que esta na mesa.
    int n = snprintf(ctx, sizeof ctx, "%s fez %d %s", J[primeiro].nome, F[primeiro].pontos,
                     F[primeiro].pontos == 1 || F[primeiro].pontos == -1 ? "ponto" : "pontos");
    int quem = outro(vez);                        // quem fez o lance que esta valendo
    if (a_pagar) {
        if (quem == primeiro) snprintf(ctx + n, sizeof ctx - (size_t)n, aumentou ? " e dobrou" : " e apostou %d", a_pagar);
        else snprintf(ctx + n, sizeof ctx - (size_t)n, aumentou ? "  ·  %s dobrou" : "  ·  %s apostou %d", J[quem].nome, a_pagar);
    } else if (vez != primeiro) snprintf(ctx + n, sizeof ctx - (size_t)n, " e passou");
    // Com dois na mesa, a pergunta diz a quem e (na cor dele).
    if (modo == M_DOIS) {
        if (a_pagar) snprintf(q, sizeof q, "%s, pagar %d para ver?", J[vez].nome, a_pagar);
        else snprintf(q, sizeof q, "%s, apostar?", J[vez].nome);
    } else if (a_pagar) snprintf(q, sizeof q, "Pagar %d para ver?", a_pagar);
    else snprintf(q, sizeof q, "Apostar?");
    int op[4], no = opcoes(op), w[4];
    char r[4][24];
    for (int i = 0; i < no; i++) rotulo_op(op[i], r[i], sizeof r[i]);
    pote_mesa();
    // (como o menu de jogar: o numero do ultimo dado nao fica por baixo)
    int larg = larg_aposta(op, no, r, w), lc = gfx_largura(ctx, fonte_de(false));
    if (lc > larg) larg = lc;
    if (!flutua_reserva(FR_APOSTA, GFX_W / 2 - larg / 2 - 4, GFX_W / 2 + larg / 2 + 4, y1 - 13, y1 + TXT_H + 6 + BOTAO_AP_H + 3, true)) {
        botoes_aposta(y1 + TXT_H + 6, op, no, r, false);
        return;
    }
    txt_c(GFX_W / 2, y1 - 16, ctx, C_MARFIM_S, false);
    txt_sombra_c(GFX_W / 2, y1, q, J[vez].cor, 1);
    botoes_aposta(y1 + TXT_H + 6, op, no, r, true);
}

static void desenha_efeitos(void)
{
    if (pote > 0) pote_mesa();                   // o pote continua na mesa ate alguem levar
    if (ev_i >= n_ev) return;
    const evento_t *e = &ev[ev_i];
    uint16_t c = e->tipo == EV_ADESIVO ? ADESIVO[e->ad].luz
               : e->tipo == EV_FOGO ? C_FOGO
               : e->tipo == EV_SEMENTE ? C_VERDE
               : e->tipo == EV_JACKPOT || e->tipo == EV_RESSUSCITA ? C_AMARELO
               : e->tipo == EV_BONUS && e->por_dado[0] + e->por_dado[1] + e->por_dado[2] + e->por_dado[3] < 0 ? C_VINHO_CLR
               : (e->tipo == EV_ROUBA || e->tipo == EV_BONUS || e->tipo == EV_MULT || e->tipo == EV_EXTRA
                  || e->tipo == EV_AVISO || (e->tipo == EV_CHEFE && e->de_j == 0)) ? C_OURO
               : C_VINHO_CLR;
    // Fundo atras do texto: o dado roubado passa por baixo, sem embaralhar.
    // Uma linha so: o efeito, na cor do que ele faz, e na frente o desenho do
    // poder do dado que age (o mesmo que anima em cima dele). De quem e,
    // mostram os dados que se mexem e os numeros que sobem deles. Fica a vista
    // tambem no respiro, depois que o efeito se aplica.
    int tipo = e->tipo != EV_ADESIVO && e->de_j < 2 && e->de_k < N_FILA ? F[e->de_j].tipo[e->de_k] : -1;
    int f = gfx_largura(e->txt, 1) > 300 ? GFX_FINO : 1;   // o texto comprido fica no fino
    int wt = gfx_largura(e->txt, f), wi = tipo >= 0 && TIPO[tipo].efeito ? 20 : 0;
    desenha_falha();                                     // a falha do Terremoto corre por baixo do letreiro
    painel(CENTRO - 15, TXT_H + 8, larg_painel(wt + wi, 160));
    int x = GFX_W / 2 - (wt + wi) / 2;
    if (wi && !icone_poder(x + 6, CENTRO - 15 + (TXT_H + 8) / 2, tipo)) x += wi / 2, wi = 0;
    gfx_texto(x + wi, CENTRO - 11 - (f == 1), e->txt, c, f, f == 1);
    desenha_evento();
}

// O registro do fim da rodada, a esquerda das filas: uma fita de eventos
// para reler o que aconteceu. Em cima e embaixo, os pontos de cada um (no
// comeco e no fim); cada efeito numa linha, a medida que acontece, com o
// desenho de quem agiu (o poder do dado, o adesivo), o nome dele em negrito
// na cor do dono, os ganhos em ouro, as perdas em vinho e os nomes dos
// jogadores na cor deles. O que acabou de entrar desliza e fica claro; no
// fim, a linha que decidiu a rodada ganha a estrela e o filete de latao.
#define LOG_X0  (MESA_X0 + 8)
#define LOG_X1  (SLOT_X(0) - R_DADO - 12)  // ate as filas
#define LOG_Y0  (MESA_Y0 + 50)             // abaixo do retrato e do balao de cima (de uma linha)
#define LOG_Y1  (MESA_Y1 - 12)             // acima do retrato de baixo
#define LOG_LIN (gfx_letra_e_maior() ? 16 : 11)   // a linha da fonte fina, apertada (a letra maior pede mais)
#define LOG_TXT (LOG_X0 + 16)              // o texto, depois do icone
#define LOG_GAP 5                          // o respiro entre dois efeitos
#define LOG_ICO (gfx_letra_e_maior() ? 2 : 4)   // o meio do icone, abaixo do alto da linha

// O nome no comeco do texto: ate os dois-pontos (se vierem cedo) ou a
// primeira palavra. Devolve quantos caracteres.
static int log_nome(const char *s)
{
    const char *dp = strchr(s, ':');
    if (dp && dp - s <= 24) return (int)(dp - s);
    const char *sp = strchr(s, ' ');
    return sp ? (int)(sp - s) : (int)strlen(s);
}
// O texto de um efeito, palavra por palavra, quebrando em w pixels a partir
// de x (as linhas seguintes tambem em x). Devolve quantas linhas; com
// desenha, escreve em (x, y) com as cores de cada pedaco.
static int log_fita(const char *s, int x, int y, int w, int dono, uint16_t resto, bool desenha)
{
    int nome = log_nome(s), esp = gfx_largura(" ", GFX_FINO), cx = x, n = 1;
    const char *p = s;
    while (*p) {
        while (*p == ' ') p++;
        if (!*p) break;
        // A palavra (ou o nome de um jogador inteiro, que pode ter espaco).
        int len = 0, quem = -1;
        for (int j = 0; j < 2 && quem < 0; j++) {
            int nl = (int)strlen(J[j].nome);
            if (nl && !strncmp(p, J[j].nome, (size_t)nl) && (p[nl] == 0 || p[nl] == ' ' || p[nl] == ':' || p[nl] == ',' || p[nl] == '.')) { len = nl; quem = j; }
        }
        if (quem < 0) while (p[len] && p[len] != ' ') len++;
        char pal[48];
        int m = len < (int)sizeof pal - 1 ? len : (int)sizeof pal - 1;
        memcpy(pal, p, (size_t)m);
        pal[m] = 0;
        int pw = gfx_largura(pal, GFX_FINO);
        if (cx > x && cx + pw > x + w) { cx = x; n++; }
        if (desenha) {
            bool no_nome = p - s < nome;
            uint16_t c = resto;
            if (no_nome) c = J[dono].cor;
            else if (quem >= 0) c = J[quem].cor;
            else if ((pal[0] == '+' || pal[0] == '-') && pal[1] >= '0' && pal[1] <= '9') c = pal[0] == '+' ? C_OURO : C_VINHO_CLR;
            gfx_texto(cx, y + (n - 1) * LOG_LIN - 8, pal, c, GFX_FINO, no_nome);
        }
        cx += pw + esp;
        p += len;
    }
    return n;
}
// O desenho de quem agiu, centrado em (cx, cy): o adesivo, o simbolo do
// poder ou o proprio dado, miudinho; sem nada disso, a cor do dono.
static bool icone_poder(int cx, int cy, int tipo);
static void log_icone(const evento_t *e, int cx, int cy)
{
    if (e->tipo == EV_ADESIVO && e->ad) { ad_solto_d(cx, cy, e->ad, 1, 0); return; }
    if (e->de_j < 2 && e->de_k < N_FILA) {
        int t = F[e->de_j].tipo[e->de_k];
        int ef = TIPO[t].efeito;
        if (ef > 0 && ef < EF_N && (PODER_ANIMA[ef].sp || ef == EF_ESPELHO || ef == EF_DOBRO)) { icone_poder(cx, cy, t); return; }
        uint16_t r[4];                                          // sem simbolo: uma pastilha na cor do dado
        rampa_de(cor_dado(t), r);
        gfx_rect(cx - 3, cy - 4, 7, 9, C_BARRA);
        gfx_rect(cx - 4, cy - 3, 9, 7, C_BARRA);
        gfx_rect(cx - 2, cy - 3, 5, 7, r[2]);
        gfx_rect(cx - 3, cy - 2, 7, 5, r[2]);
        gfx_rect(cx - 2, cy - 2, 2, 1, r[3]);
        gfx_rect(cx - 1, cy + 2, 4, 1, r[1]);
        return;
    }
    gfx_rect(cx - 2, cy - 2, 5, 5, C_BARRA);
    gfx_rect(cx - 1, cy - 1, 3, 3, J[e->de_j < 2 ? e->de_j : 0].cor);
}
// "inicio  [] 17  [] 14": os pontos de cada um, o de cima primeiro, cada um
// com a ficha na cor dele.
static void log_placar(int y, const char *rot, const int *pts, int vence)
{
    int x = LOG_X0;
    x += gfx_texto(x, y - 8, rot, C_TEXTO_M, GFX_FINO, false) + 8;
    for (int o = 0; o < 2; o++) {
        int j = o == 0 ? outro(baixo) : baixo;
        char s[16];
        snprintf(s, sizeof s, "%d", pts[j]);
        gfx_rect(x, y + LOG_ICO - 3, 6, 6, C_BARRA);
        gfx_rect(x + 1, y + LOG_ICO - 2, 4, 4, J[j].cor);
        x += 10 + gfx_texto(x + 10, y - 8, s, j == vence ? C_OURO : C_MARFIM_S, GFX_FINO, j == vence) + 10;
    }
}
static int log_linhas(const evento_t *e) { return log_fita(e->txt, LOG_TXT, 0, LOG_X1 - LOG_TXT, e->de_j < 2 ? e->de_j : 0, 0, false); }

static int balao_oponente_fundo(void);      // desafio/retratos.inc
static void desenha_log(void)
{
    if (!n_ev || (fase != F_EFEITOS && fase != F_RESULTADO)) return;
    int ate = fase == F_EFEITOS ? ev_i : n_ev - 1;             // o ultimo que ja aparece
    bool fim = fase == F_RESULTADO;
    // Quanto cada efeito ocupa; se nao couberem todos, ficam os ultimos, com
    // "..." no lugar dos de antes (e, se a decisiva ficou la, ela e repetida
    // embaixo).
    // O balao do oponente, quando abre com mais de uma linha, desce ate a
    // fita: ela comeca abaixo dele enquanto ele fala.
    int y0 = LOG_Y0, bal = balao_oponente_fundo();
    if (bal && bal + 12 > y0) y0 = bal + 12;
    int de = ate, livre = LOG_Y1 - y0 - 2 * (LOG_LIN + 6);
    for (int reserva = 0; reserva <= 2 * LOG_LIN + LOG_GAP; reserva += 2 * LOG_LIN + LOG_GAP) {
        int usado = 0;
        de = ate;
        for (int i = ate; i >= 0; i--) {
            int h = log_linhas(&ev[i]) * LOG_LIN + LOG_GAP;
            if (usado + h > livre - reserva - (i > 0 ? LOG_LIN : 0)) break;
            usado += h;
            de = i;
        }
        if (!(fim && ev_decisivo >= 0 && ev_decisivo < de)) break;
    }
    int y = y0;
    log_placar(y, "início", log_base, -1);
    y += LOG_LIN + 6;
    if (de > 0) {
        gfx_texto(LOG_TXT, y - 8, "...", C_TEXTO_M, GFX_FINO, false);
        y += LOG_LIN;
    }
    for (int i = de; i <= ate; i++) {
        const evento_t *e = &ev[i];
        int dono = e->de_j < 2 ? e->de_j : 0;
        bool decide = fim && i == ev_decisivo;
        bool novo = !fim && i == ate;                           // o que acabou de entrar
        int dx = 0;
        if (novo && t_fase < 0.18f) dx = -(int)((1 - t_fase / 0.18f) * (1 - t_fase / 0.18f) * 10);
        int n = log_linhas(e);
        if (decide) {                                           // a que decidiu: o filete e a estrela
            gfx_rect(LOG_X0 - 4, y - 1, 2, n * LOG_LIN + 1, C_LATAO);
            estrela4(LOG_X0 + 5, y + LOG_ICO, 2, C_BRANCO, C_OURO, C_LATAO);
        } else log_icone(e, LOG_X0 + 5 + dx, y + LOG_ICO);
        uint16_t resto = decide ? C_OURO : novo ? C_MARFIM : fim ? C_MARFIM_S : C_TEXTO_M;
        log_fita(e->txt, LOG_TXT + dx, y, LOG_X1 - LOG_TXT, dono, resto, true);
        y += n * LOG_LIN;
        if (i < ate)                                            // o pontilhado entre um e outro
            for (int x = LOG_TXT; x < LOG_X1; x += 3) gfx_pixel(x, y + LOG_GAP / 2, C_FELTRO2);
        y += LOG_GAP;
    }
    if (fim) {
        int tot[2] = { F[0].total, F[1].total };
        int vence = venc_mao == 0 || venc_mao == 1 ? venc_mao : -1;
        log_placar(y + 2, "final", tot, vence);
        if (ev_decisivo >= 0 && ev_decisivo < de) {          // a decisiva ficou no "...": repete embaixo
            const evento_t *e = &ev[ev_decisivo];
            int yy = y + LOG_LIN + 10;
            gfx_rect(LOG_X0 - 4, yy - 1, 2, log_linhas(e) * LOG_LIN + 1, C_LATAO);
            estrela4(LOG_X0 + 5, yy + LOG_ICO, 2, C_BRANCO, C_OURO, C_LATAO);
            log_fita(e->txt, LOG_TXT, yy, LOG_X1 - LOG_TXT, e->de_j < 2 ? e->de_j : 0, C_OURO, true);
        }
    }
}

// O placar final numa plaquinha de latao, no feltro logo acima do painel
// (y_beira, a beira de cima dele): as fichas de cada um, cada nome do lado.
static void placa_placar(int y_beira)
{
    char s[24];
    int a = J[baixo].fichas, b = J[outro(baixo)].fichas;
    snprintf(s, sizeof s, "%d  ×  %d", a, b);
    int f = fonte_de(true), w = gfx_largura(s, f) + 28, h = 22, x = GFX_W / 2 - w / 2, y = y_beira - h - 6;
    uint16_t r[4];
    rampa_de(C_LATAO, r);
    ui_sombra(x, y, w, h);
    gfx_rect(x + 1, y + 1, w - 2, h - 2, r[2]);
    gfx_rect(x + 2, y + 1, w - 4, 1, r[3]);
    gfx_rect(x + 1, y + h - 2, w - 2, 1, r[1]);
    ui_contorno(x, y, w, h, C_BARRA);
    gfx_rect(x + 5, y + h / 2 - 1, 2, 2, r[0]);                      // os pregos
    gfx_rect(x + w - 7, y + h / 2 - 1, 2, 2, r[0]);
    gfx_texto(x + 14, y + 1, s, C_BARRA, f, true);
    gfx_texto(x - 10 - gfx_largura(J[baixo].nome, f), y + 1, J[baixo].nome, J[baixo].cor, f, true);
    gfx_texto(x + w + 10, y + 1, J[outro(baixo)].nome, J[outro(baixo)].cor, f, true);
}

// O resultado sem caixa de texto: o placar ja diz quem levou (mesa.inc) e o
// pote voa, ficha a ficha, ate a faixa de quem levou, cujo placar sobe
// enquanto elas chegam; quem perdeu fichas alem do pote (Gorjeta, Agiota,
// aluguel...) ve o "-N" na faixa dele. No empate o pote fica na mesa e pula.
// So no fim, discreto, o ENTER para seguir.
static int res_fim_voo(void)
{
    int w = res_quem;
    if (w < 0) return 0;
    int n = (J[w].fichas - res_antes[w]) / 8 + 3;
    return n > 10 ? 10 : n;
}
static void res_numero(int j, const char *s, uint16_t c, float q)
{
    int sobe = (int)((q < 0 ? 0 : q) * 10);           // no feltro, junto da faixa
    bool cima = ficha_py[j] < CENTRO;
    int ty = cima ? MESA_Y0 + 6 + sobe : MESA_Y1 - TXT_H - 8 - sobe;
    txt_sombra_c(ficha_px[j] + 16, ty, s, c, 1);
}
// A placa do resultado, no meio da mesa, igual a dos efeitos: quem levou (na
// cor dele) e quanto, com a ficha; em cima, miudo, o motivo quando nao foram
// os pontos (o outro correu, fez 0, a casa leva o empate).
static void res_letreiro(int w)
{
    if (cq_cartao_visivel()) return;             // o cartao das conquistas ocupa o meio
    char motivo[48] = "", n[16];
    int l = outro(w), leva = J[w].fichas - res_antes[w];
    if (correu_venc == w) snprintf(motivo, sizeof motivo, "%s correu", J[l].nome);
    else if (zerou >= 0) snprintf(motivo, sizeof motivo, "%s fez 0", J[zerou].nome);
    else if (F[0].total == F[1].total) snprintf(motivo, sizeof motivo, "empate: a casa leva");
    // (quem levou o pote e pagou mais que ele - o Agiota, a Gorjeta - nao tem numero a mostrar)
    const char *verbo = leva > 0 ? " leva " : " leva o pote";
    snprintf(n, sizeof n, "%d", leva);
    int wn = gfx_largura(J[w].nome, 1), wl = gfx_largura(verbo, 1), wv = leva > 0 ? 17 + gfx_largura(n, 1) : 0;
    int wm = motivo[0] ? gfx_largura(motivo, GFX_FINO) : 0, wt = wn + wl + wv;
    int h = TXT_H + 8 + (motivo[0] ? 11 : 0), larg = larg_painel(wt > wm ? wt : wm, 160);
    int y = CENTRO - 22 - h + ui_entra(t_fase, 0, UI_ENTRA_PLACA);
    flutua_reserva(FR_RESULTADO, GFX_W / 2 - larg / 2, GFX_W / 2 + larg / 2, y, y + h, false);   // o numero que sobrou dos efeitos para antes dela
    painel(y, h, larg);
    if (motivo[0]) {
        gfx_texto(GFX_W / 2 - wm / 2, y + 1, motivo, correu_venc == w || zerou >= 0 ? J[l].cor : C_MARFIM_S, GFX_FINO, false);
        y += 11;
    }
    int x = GFX_W / 2 - wt / 2;
    gfx_texto(x, y + 3, J[w].nome, J[w].cor, 1, true);
    gfx_texto(x + wn, y + 3, verbo, C_MARFIM, 1, false);
    if (leva <= 0) return;
    ficha(x + wn + wl + 7, y + (TXT_H + 8) / 2, C_OURO);
    gfx_texto(x + wn + wl + 17, y + 3, n, C_OURO, 1, true);
}
static void desenha_resultado(void)
{
    int w = res_quem, n = res_fim_voo();
    float fim = 0.05f + n * 0.07f + 0.55f;
    if (venc_mao == 2) {                                   // empate: o pote fica e pula no lugar
        float q = t_fase < 0.6f ? t_fase / 0.6f : 0;
        int pulo = (int)(sinf(q * 3.1416f * 2) * 4 * (1 - q));
        int y = CENTRO + 38 - pulo;
        pote_mesa();
        ui_plaqueta(POTE_X, y, "EMPATE", C_MARFIM_S);
        fim = 0.6f;
    }
    if (w >= 0) {
        float x0 = POTE_X, y0 = CENTRO + 10;
        // A pilha do pote continua no lugar e esvazia enquanto as fichas
        // voam para quem levou.
        int saiu = (int)((t_fase - 0.05f) / 0.07f) + 1, leva = J[w].fichas - res_antes[w];
        int pilha = leva / 10 + 1;
        if (pilha > 9) pilha = 9;
        if (saiu < 0) saiu = 0;
        pilha = saiu >= n ? 0 : pilha - pilha * saiu / n;
        for (int i = 0; i < pilha; i++) ficha(POTE_X, CENTRO + 10 - i * 4, (i % 3 == 0) ? C_LATAO : (i % 3 == 1 ? C_VINHO : C_MARFIM_S));
        res_letreiro(w);
        for (int i = 0; i < n; i++) {
            float q = (t_fase - 0.05f - i * 0.07f) / 0.55f;
            if (q <= 0 || q >= 1) continue;
            float e = q * q * (3 - 2 * q);                    // sai devagar, acelera, pousa
            float fx = x0 + (ficha_px[w] - x0) * e, fy = y0 + (ficha_py[w] - y0) * e - sinf(q * 3.1416f) * 46;
            ficha((int)fx, (int)fy, i % 3 == 0 ? C_LATAO : (i % 3 == 1 ? C_VINHO : C_MARFIM_S));
        }
    }
    float q = (t_fase - fim) / 0.9f;
    if (q > -0.15f && q < 1)                               // o "+N" de quem ganhou, o "-N" de quem perdeu
        for (int j = 0; j < 2; j++) {
            int d = J[j].fichas - res_antes[j];
            if (!d) continue;
            char t[16];
            snprintf(t, sizeof t, "%+d", d);
            res_numero(j, t, d > 0 ? C_OURO : C_VINHO_CLR, q);
        }
    if (t_fase > fim + 0.35f && !cq_cartao_visivel()) teclas_c(GFX_W / 2, w >= 0 ? CENTRO + 6 : CENTRO - 10, "ENTER segue", C_TEXTO_M);   // (com o cartao das conquistas, a tecla vai nele)
}

// As fichas da faixa: no resultado, sobem (ou descem) enquanto o pote voa.
static int fichas_vis(int j)
{
    if (fase != F_RESULTADO || res_quem < 0) return J[j].fichas;
    int n = res_fim_voo();
    float fim = 0.05f + n * 0.07f + 0.55f, q = (t_fase - 0.3f) / (fim - 0.3f);
    if (q >= 1) return J[j].fichas;
    if (q < 0) q = 0;
    return res_antes[j] + (int)((J[j].fichas - res_antes[j]) * q);
}

// A bolsa nao tem limite de dados: uma grade de n dados que, se nao couber
// na altura alt com o tamanho cheio, poe mais dados por linha e encolhe
// todos por igual (f: a escala; a largura da grade fica a mesma).
typedef struct { int por; float f; } grade_t;
static grade_t grade_cabe(int n, int por, int passo_y, int alt)
{
    grade_t g = { por, 1.0f };
    while (g.f > 0.25f && (n + g.por - 1) / g.por * passo_y * g.f > alt) {
        g.por++;
        g.f = (float)por / g.por;
    }
    return g;
}

// A escolha do que sai: 12 por linha, duas linhas e meia antes de encolher.
#define TIRA_Y 108                   // o alto da grade
static grade_t grade_tira(int n) { return grade_cabe(n, 12, 52, 130); }

static void desenha_premio(void)
{
    jogador_t *p = &J[vez];
    char t[64];
    ui_escurece(MESA_X0, MESA_Y0, MESA_X1 - MESA_X0, MESA_Y1 - MESA_Y0, 110);
    if (premio_colando()) { premio_cola_desenha(); return; }   // o adesivo ganho: o dado e o lado

    if (removendo) {
        // Escolha de qual dado sai da colecao: a colecao inteira em duas linhas.
        snprintf(t, sizeof t, "%s: qual dos %d dados sai?", p->nome, p->n_col);
        txt_c(GFX_W / 2, MESA_Y0 + 14, t, p->cor, true);
        teclas_c(GFX_W / 2, MESA_Y0 + 40, "ENTER tira para sempre  ·  BACKSPACE volta", C_TEXTO_M);
        grade_t g = grade_tira(p->n_col);
        float f = g.f;
        int sel = (int)(22 * f), meio = (int)(16 * f);
        for (int i = 0; i < p->n_col; i++) {
            int lin = i / g.por, col = i % g.por;
            int na_linha = (p->n_col - lin * g.por) < g.por ? p->n_col - lin * g.por : g.por;
            int x = GFX_W / 2 + (int)((col - (na_linha - 1) / 2.0f) * 46 * f);
            int y = TIRA_Y + (int)((lin + 0.5f) * 52 * f);
            if (t_tira > 0 && i == tira_i) {
                // O escolhido encolhe e cai, deixando um rastro de po.
                float q = t_tira / 0.7f;
                float r = 17 * f * (1 - q);
                if (r > 2) peca_parada((float)x, y + q * 24 * f, r, p->col[i], vez);
                for (int k = 0; k < 7; k++)
                    gfx_rect(x - (int)(14 * f) + (int)(k * 4 * f), y + (int)(q * 34 * f) + (k % 2) * 6, 3, 3, C_TEXTO_M);
                continue;
            }
            if (i == cursor) ui_selecao(x - sel, y - sel, 2 * sel, 2 * sel, C_VINHO_CLR);
            if (i == cursor) brilho_passa = mola_brilho();
            peca_parada((float)x, (float)(y - (i == cursor ? mola_px() : 0)), 17 * f, p->col[i], vez);
            if (i != cursor) marca_rar(x, y + (int)(23 * f), p->col[i].tipo);
            if (i == cursor) gfx_rect(x - meio, y + (int)(23 * f), 2 * meio, 3, C_VINHO_CLR);
            zona_clique(x - sel, y - sel, 2 * sel, 2 * sel, &cursor, i, KEY_ENTER);
        }
        botao_clique(MESA_X1 - 10, MESA_Y0 + 8, "voltar", KEY_BKSP);
        int tc = p->col[cursor < p->n_col ? cursor : 0].tipo;
        int linhas = (p->n_col + g.por - 1) / g.por, ty = TIRA_Y + (int)(linhas * 52 * f) + 24;
        if (ty < 236) ty = 236;              // o nome do dado logo abaixo da grade
        txt_c(GFX_W / 2, ty, TIPO[tc].nome, cor_dado(tc), true);
        txt_c_duas(GFX_W / 2, ty + 22, t_tira > 0 ? "some para sempre" : TEXTO_MEDIO[tc],   // (a comprida, em duas linhas)
                   t_tira > 0 ? C_VINHO_CLR : C_MARFIM_S, LARG_TEXTO);
        return;
    }

    snprintf(t, sizeof t, "%s levou a rodada e escolhe um prêmio", p->nome);
    txt_c(GFX_W / 2, MESA_Y0 + 14, t, p->cor, true);
    bool girando = slot_girando();
    for (int i = 0; i < 3; i++) {
        int x = GFX_W / 2 + (i - 1) * 150;
        if (ui_entra_q(t_fase, i) <= 0) continue;           // os cartoes entram em cascata
        int cy = 90 + ui_entra(t_fase, i, UI_ENTRA_CARTAO);
        int t2 = oferta[i].tipo, ad = oferta_ad[i];
        float para = slot_para(i);
        bool parado = t_slot < 0 || t_slot >= para;
        bool cur = i == cursor && !girando;
        uint16_t cr = COR_RAR[rar_oferta(i)];
        ui_cartao(x - 64, cy, 128, 110, cur, cr);
        if (!parado) {
            // O rolo: dados passando de cima para baixo, cada vez mais devagar,
            // ate o ultimo (o premio) chegar ao centro. Os de passagem encolhem
            // perto das bordas, como num cilindro.
            // O rolo e desenhado num rascunho e so a janela volta para a tela:
            // os dados de passagem nao vazam para fora (nem os numeros deles).
            const int wx = x - 60, wy = cy + 4, ww = 120, wh = 64;
            uint16_t *tela = display_fb();
            gfx_desvia(rascunho);
            gfx_rect(wx, wy, ww, wh, C_FELTRO_ESC);
            float r = para - t_slot, o = 9.4f * r * sqrtf(r);
            int k0 = (int)o;
            for (int k = k0 - 1; k <= k0 + 1; k++) {
                if (k < 0) continue;
                float dy = (o - k) * 34;
                float q = 1 - fabsf(dy) / 40;
                if (q <= 0.35f) continue;
                peca_t pc = oferta[i];
                uint32_t h = (uint32_t)(k * 2654435761u) ^ (uint32_t)(i * 40503u + 17);
                if (ad) {                                // o rolo de adesivos: passam outros
                    int a = k > 0 ? 1 + (int)(h % (uint32_t)(AD_N - 1)) : ad;
                    if (!ad_no_premio(a)) a = AD_CONFETE;          // (o Dourado nao sai aqui)
                    ad_solto_d(x, cy + 36 + (int)dy, a, q > 0.75f ? 5 : 4, 0);
                    continue;
                }
                if (k > 0) {
                    // So os tipos que podem sair aqui: os basicos.
                    pc.tipo = (uint8_t)basico((int)(h % (uint32_t)n_basicos()));
                    pc.fixo = (uint8_t)(1 + (h >> 8) % 8);
                }
                peca_parada((float)x, cy + 36 + dy, 24 * q, pc, vez);
            }
            for (int b2 = 0; b2 < 8; b2++) {             // sombra nas bordas: um cilindro
                gfx_rect_alfa(wx, wy + b2, ww, 1, C_BARRA, 150 - b2 * 18);
                gfx_rect_alfa(wx, wy + wh - 1 - b2, ww, 1, C_BARRA, 150 - b2 * 18);
            }
            gfx_desvia(NULL);
            for (int yy = wy; yy < wy + wh; yy++)
                memcpy(tela + yy * GFX_W + wx, rascunho + yy * GFX_W + wx, (size_t)ww * 2);
            txt_c(x, cy + 72, "?", C_TEXTO_M, true);
            continue;
        }
        // Acabou de travar: um pulo e a moldura acende.
        float q = t_slot >= 0 ? (t_slot - para) / 0.3f : 1;
        bool acende = q < 1;
        if (acende) ui_cartao_aceso(x - 64, cy, 128, 110, true, gfx_mistura(cr, C_BRANCO, (int)(60 * (1 - q))));
        float pulo = acende ? sinf(q * 3.14159f) * -8 : 0;
        float bob = cur ? sinf(t_fase * 4) * 3 - mola_px() : 0;
        if (cur) brilho_passa = mola_brilho();
        char c2[40];
        if (ad) {                                    // o adesivo: solto, a ponta levantando na vez dele
            float descola = cur ? 0.25f + 0.15f * sinf(t_fase * 4) : 0;
            ad_solto_d(x, cy + 38 + (int)(bob + pulo), ad, acende && q < 0.5f ? 6 : 5, descola);
            txt_c(x, cy + 72, ADESIVO[ad].nome, cur || acende ? ADESIVO[ad].luz : C_MARFIM_S, true);
            snprintf(c2, sizeof c2, "adesivo · %s", RARIDADE[RAR_ADESIVO[ad]]);
        } else {
            peca_parada((float)x, cy + 40 + bob + pulo, 26 * (acende ? 1 + 0.12f * (1 - q) : 1), oferta[i], vez);
            txt_c(x, cy + 72, TIPO[t2].nome, cur || acende ? cor_dado(t2) : C_MARFIM_S, true);
            classe(t2, c2, sizeof c2);
        }
        ui_selo_c(x, cy + 90, c2, cr, GFX_FINO);
        zona_clique(x - 64, cy, 128, 110, &cursor, i, KEY_ENTER);
    }
    bool pode = p->n_col > FILA_NORMAL;
    if (girando) {
        txt_c(GFX_W / 2, 212, "sorteando...", C_OURO, true);
    } else if (cursor < 3 && oferta_ad[cursor]) {   // o adesivo: o que faz, e que vai num lado de um dado seu
        const adesivo_t *d = &ADESIVO[oferta_ad[cursor]];
        if (premio_cabe(oferta_ad[cursor])) {
            char l[112];
            snprintf(l, sizeof l, "%s %s", d->l1, d->l2);
            txt_c_duas(GFX_W / 2, 212, l, C_MARFIM, LARG_TEXTO);
        } else txt_c(GFX_W / 2, 212, "nenhum dado seu tem lado livre", C_VINHO_CLR, false);
    } else if (cursor < 3) {
        txt_c_duas(GFX_W / 2, 212, TEXTO_MEDIO[oferta[cursor].tipo], C_MARFIM, LARG_TEXTO);
    } else {
        txt_c(GFX_W / 2, 212, pode ? "troca o prêmio por tirar um dos seus, para sempre"
                                   : "com 4 dados, nenhum pode sair", C_MARFIM, false);
    }

    // Quarta opcao: trocar o premio por afinar a bolsa.
    const char *rot = "remover um dado";
    int w = gfx_largura(rot, 1) + 28;
    bool cur = cursor == 3;
    ui_botao(GFX_W / 2 - w / 2, 240, w, 26, rot, C_VINHO, !pode ? UI_DESLIGADO : cur ? UI_FOCO : 0);
    zona_clique(GFX_W / 2 - w / 2, 240, w, 26, &cursor, 3, KEY_ENTER);
    botao_clique(MESA_X1 - 10, MESA_Y0 + 8, "recusar", 'x');
    teclas_c(GFX_W / 2, 280, "setas escolhem  ·  ENTER leva  ·  X recusa", C_TEXTO_M);
}

// Uma quantia de fichas com o icone da ficha na frente, centrada em cx.
static void fichas_c(int cx, int y, int valor, const char *sufixo, uint16_t c)
{
    char t[80];
    snprintf(t, sizeof t, "%d%s", valor, sufixo);
    int w = gfx_largura(t, 1) + 20, x = cx - w / 2;
    ficha(x + 7, y + 11, C_LATAO);
    txt(x + 20, y, t, c, true);
}

static void desenha_loja(void)
{
    jogador_t *p = &J[vez];
    ui_escurece(MESA_X0, MESA_Y0, MESA_X1 - MESA_X0, MESA_Y1 - MESA_Y0, 90);
    txt_c2(GFX_W / 2, MESA_Y0 + 2, "LOJA DA CASA", C_LATAO);
    char t[64];
    snprintf(t, sizeof t, " fichas  ·  %s compra", p->nome);
    fichas_c(GFX_W / 2, MESA_Y0 + 54, p->fichas, t, p->cor);

    for (int i = 0; i < N_LOJA; i++) {
        if (ui_entra_q(t_fase, i) <= 0) continue;           // os cartoes entram em cascata
        int x = GFX_W / 2 + (i - 2) * 108, yb = 142 + ui_entra(t_fase, i, UI_ENTRA_CARTAO);
        int tp = loja[i].tipo, pr = TIPO[tp].preco;
        bool ja = levou[vez][i], cur = i == cursor, da = p->fichas >= pr;
        uint16_t cr = cor_rar(tp);
        ui_cartao(x - 48, yb, 96, 92, cur, cr);
        float bob = cur && !ja ? sinf(t_fase * 4) * 3 - mola_px() : 0;
        if (cur && !ja) brilho_passa = mola_brilho();
        peca_parada((float)x, yb + 32 + bob, 22, loja[i], vez);
        if (ja) {
            txt_c(x, yb + 64, "comprado", C_TEXTO_M, false);
            ui_escurece(x - 47, yb + 1, 94, 90, 120);
        } else {
            fichas_c(x, yb + 64, pr, "", da ? C_OURO : C_VINHO_CLR);
        }
        if (levou[outro(vez)][i] && (cpu >> outro(vez) & 1))    // a maquina comprou este
            ficha(x + 36, yb + 11, J[outro(vez)].cor);
        zona_clique(x - 48, yb, 96, 92, &cursor, i, KEY_ENTER);
    }
    botao_clique(MESA_X1 - 10, MESA_Y0 + 8, "terminar", KEY_TAB);
    dado_e_poder(240, loja[cursor].tipo, true);
    char rival[48];
    snprintf(rival, sizeof rival, "%s também comprou este", J[outro(vez)].nome);
    if (!levou[vez][cursor] && p->fichas < TIPO[loja[cursor].tipo].preco)
        txt_c(GFX_W / 2, 286, "fichas insuficientes", C_VINHO_CLR, true);
    else if (levou[outro(vez)][cursor] && (cpu >> outro(vez) & 1))
        txt_c(GFX_W / 2, 286, rival, J[outro(vez)].cor, true);
    else
        teclas_c(GFX_W / 2, 288, "setas escolhem  ·  ENTER compra  ·  I detalhes  ·  TAB termina", C_TEXTO_M);
}

static void desenha_fim(void)
{
    int C0 = CENTRO + ui_entra(t_fase, 0, 2 * UI_ENTRA_PLACA);   // a placa entra (interface.inc)
    painel(C0 - 70, 150, 440);
    if (venc_partida == 2) {
        txt_sombra_c(GFX_W / 2, C0 - 52, "EMPATE", C_MARFIM, 3);
    } else {
        jogador_t *p = &J[venc_partida];
        txt_sombra_c(GFX_W / 2, C0 - 52, p->nome, p->cor, 3);
        txt_c(GFX_W / 2, C0 + 12, "leva a mesa", C_MARFIM, true);
    }
    placa_placar(C0 - 70);                                          // o placar final, acima do painel
    teclas_c(GFX_W / 2, C0 + 52, "ENTER nova partida", C_MARFIM_S);
}


// Moeda girando no catalogo: a mesma arte da mesa, virando devagar.
