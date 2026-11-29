// ---------------------------------------------------------------------------
// 2 jogadores: antes da partida, cada um escolhe o seu perfil - primeiro o
// JOGADOR 1, depois o 2 - ou entra como visitante. O mesmo perfil nao vale
// para os dois; visitante, os dois podem ser. O que a escolha muda: o nome e
// o retrato de cada um na mesa (o visitante e uma silhueta) e o tempo de jogo
// do perfil. As cores de cada lugar (azul e rosa) ficam como sempre. A ultima
// escolha fica guardada ("dois") e volta escolhida na proxima vez.
// ---------------------------------------------------------------------------
static int dois_vez;                     // quem escolhe agora: 0 ou 1
static int dois_cur;                     // o card em foco
static float dois_troca_t;                // quando o JOGADOR 2 passou a escolher (t_fase)

// Os cards: os perfis que existem, na ordem, e o visitante (-1) no fim.
static int dois_opcoes(int *op)
{
    int n = 0;
    for (int i = 0; i < N_PERFIS; i++) if (perfis[i].nome[0]) op[n++] = i;
    op[n++] = -1;
    return n;
}
static int dois_card_de(int p)
{
    int op[N_PERFIS + 1], n = dois_opcoes(op);
    for (int i = 0; i < n; i++) if (op[i] == p) return i;
    return n - 1;
}
// O nome de cada um na mesa: o do perfil, ou VISITANTE (dois visitantes: 1 e 2).
static const char *dois_nome(int j)
{
    int p = dois_perfil_de(j);
    if (p >= 0) return perfis[p].nome;
    return dois_perfil_de(j ^ 1) >= 0 ? "VISITANTE" : j ? "VISITANTE 2" : "VISITANTE 1";
}
// O JOGADOR 2 nao pode ficar com o perfil do 1.
static bool dois_livre(int p) { return p < 0 || dois_vez == 0 || p != dois_perfil[0]; }

// A ultima escolha: uma letra por lugar ('0' a '2': o perfil; 'v': visitante).
static void dois_grava(void)
{
    char b[3] = { 0 };
    for (int j = 0; j < 2; j++) b[j] = dois_perfil[j] >= 0 ? (char)('0' + dois_perfil[j]) : 'v';
    salva_grava("dois", b);
}
static void dois_abre(void)
{
    perfis_le();
    char b[4];
    if (salva_le("dois", b, (int)sizeof b) == 2) {
        for (int j = 0; j < 2; j++) dois_perfil[j] = b[j] >= '0' && b[j] < '0' + N_PERFIS ? b[j] - '0' : -1;
    } else {
        // Nunca escolheram: o JOGADOR 1 no perfil em uso (ou no primeiro), o
        // 2 no perfil seguinte, se houver; sem perfil nenhum, visitantes.
        int op[N_PERFIS + 1];
        dois_opcoes(op);
        int p = perfil_atual >= 0 && perfil_atual < N_PERFIS && perfis[perfil_atual].nome[0] ? perfil_atual : op[0];
        dois_perfil[0] = p;
        dois_perfil[1] = -1;
        for (int i = N_PERFIS - 1; i >= 0; i--) if (i != p && perfis[i].nome[0]) dois_perfil[1] = i;
    }
    for (int j = 0; j < 2; j++) dois_perfil[j] = dois_perfil_de(j);   // o perfil apagado vira visitante
    if (dois_perfil[1] >= 0 && dois_perfil[1] == dois_perfil[0]) dois_perfil[1] = -1;
    dois_vez = 0;
    dois_cur = dois_card_de(dois_perfil[0]);
    t_fase = 0;
    fase = F_DOIS;
}

// ESC (ou o B): do JOGADOR 2 de volta ao 1; do 1, ao menu.
static void dois_volta(void)
{
    if (dois_vez == 1) {
        dois_vez = 0;
        dois_cur = dois_card_de(dois_perfil[0]);
        som_toca(SOM_TIQUE);
        return;
    }
    menu_tela = MT_PRINCIPAL;
    menu_cur = MN_DOIS;
    t_fase = 1.0f;
    fase = F_ABERTURA;
}

static bool dois_tecla(int k, int e)
{
    int op[N_PERFIS + 1], n = dois_opcoes(op);
    if (dois_cur >= n) dois_cur = n - 1;
    if (e) {                                     // as setas pulam o card que o JOGADOR 1 ja pegou
        for (int i = 1; i < n; i++) {
            int c = ((dois_cur + e * i) % n + n) % n;
            if (dois_livre(op[c])) { dois_cur = c; som_toca(SOM_TIQUE); break; }
        }
        return true;
    }
    if (k >= '1' && k < '1' + n && dois_livre(op[k - '1'])) { dois_cur = k - '1'; k = KEY_ENTER; }
    if (k == KEY_BKSP) { dois_volta(); return true; }
    if (k != KEY_ENTER || !dois_livre(op[dois_cur])) return true;
    if (dois_vez == 1 && t_fase - dois_troca_t < 0.3f) return true;   // (o toque duplo do JOGADOR 1 nao escolhe pelo 2)
    som_toca(SOM_FICHA);
    dois_perfil[dois_vez] = op[dois_cur];
    if (dois_vez == 0 && n > 1) {                // agora o JOGADOR 2, no que ele escolheu da ultima vez
        if (dois_perfil[1] >= 0 && dois_perfil[1] == dois_perfil[0]) dois_perfil[1] = -1;
        dois_vez = 1;
        dois_troca_t = t_fase;
        dois_cur = dois_card_de(dois_perfil[1]);
        return true;
    }
    if (dois_vez == 0) dois_perfil[1] = -1;      // sem perfil nenhum: os dois visitantes, com um ENTER so
    dois_grava();
    modo = M_DOIS;
    cpu = 0;
    remoto = 0;
    baixo = 0;
    poe_nomes();
    abre_loja();
    return true;
}

static void desenha_dois(void)
{
    static const uint16_t COR[2] = { C_CELESTE, C_ROSA };
    int op[N_PERFIS + 1], n = dois_opcoes(op);
    bool so_visita = n == 1;                     // sem perfil nenhum: nada a escolher
    if (dois_cur >= n) dois_cur = n - 1;
    ui_escurece(MESA_X0, MESA_Y0, MESA_X1 - MESA_X0, MESA_Y1 - MESA_Y0, 110);
    faixa_madeira(0);
    int ty = (FAIXA_H - TXT_H) / 2 - 2;
    txt(botao_voltar(KEY_ESC), ty, "2 JOGADORES", C_LATAO, true);
    char s[64];
    if (so_visita) txt_c(GFX_W / 2, ty, "Quem vai jogar?", C_MARFIM, true);
    else {
        snprintf(s, sizeof s, "Jogador %d, quem é você?", dois_vez + 1);
        txt_c(GFX_W / 2, ty, s, COR[dois_vez], true);
    }
    // Os cards: os perfis e o visitante. O que o JOGADOR 1 pegou fica
    // marcado; se for um perfil, apagado para o 2.
    int w = 128, h = 136, vao = 14, x0 = (GFX_W - n * w - (n - 1) * vao) / 2, y = 58;
    for (int i = 0; i < n; i++) {
        int p = op[i], x = x0 + i * (w + vao), esc = 3, rx = x + (w - RT_W * esc) / 2, ry = y + 14;
        bool livre = dois_livre(p), cur = i == dois_cur && livre;
        ui_cartao(x, y, w, h, cur, 0);
        moldura_retrato(rx, ry, esc, p < 0 ? -1 : perfis[p].avatar, t_fase + i * 2.1f, cur, moldura_de(p));
        nome_no_cartao(x + w / 2, ry + RT_H * esc + 8, p < 0 ? "VISITANTE" : perfis[p].nome, cur ? C_OURO : C_MARFIM, w - 10);
        if (!livre) acinzenta(x + 2, y + 2, w - 4, h - 4, 70);
        else zona_clique(x, y, w, h, &dois_cur, i, KEY_ENTER);
        if (dois_vez == 1 && p == dois_perfil[0]) ui_selo_c(x + w / 2, y + h + 4, "JOGADOR 1", COR[0], GFX_MIUDO);
    }
    // Os dois lugares: quem ja escolheu, quem escolhe agora (o card em foco)
    // e quem espera.
    int lw = 196, lh = 44, ly = 222;
    for (int j = 0; j < 2; j++) {
        int x = GFX_W / 2 + (j ? 8 : -8 - lw);
        bool agora = j == dois_vez && !so_visita, feito = j < dois_vez || so_visita;
        int p = so_visita ? -1 : agora ? op[dois_cur] : feito ? dois_perfil[j] : -2;
        ui_cartao_aceso(x, ly, lw, lh, agora, COR[j]);
        if (agora) ui_cantos_em(x, ly, lw, lh, COR[j], ui_respira());
        int px = x + 9, py = ly + (lh - RT_H) / 2;
        gfx_rect(px - 1, py - 1, RT_W + 2, RT_H + 2, C_BARRA);
        gfx_rect(px, py, RT_W, RT_H, gfx_mistura(C_FELTRO_ESC, C_BARRA, 30));
        if (p >= 0) retrato(px, py, 1, RETRATO_AVATAR + perfis[p].avatar, 0, false, 0, RT_H);
        else if (p == -1) silhueta_visitante(px, py, 1);
        moldura_fio(moldura_de(p), px - 1, py - 1, RT_W + 2, RT_H + 2);   // a moldura do perfil, num fio
        snprintf(s, sizeof s, "JOGADOR %d", j + 1);
        gfx_texto(x + 40, ly + 3, s, COR[j], 1, true);
        const char *nome = p >= 0 ? perfis[p].nome : p == -2 ? "espera a vez" : so_visita ? (j ? "VISITANTE 2" : "VISITANTE 1") : "VISITANTE";
        gfx_texto(x + 40, ly + lh / 2 + 1, nome, p == -2 ? C_TEXTO_M : C_MARFIM, GFX_FINO, false);
        if (dois_vez == 1 && j == 0) zona_clique(x, ly, lw, lh, NULL, 0, KEY_BKSP);   // o JOGADOR 1 escolhe de novo
    }
    if (so_visita) {
        txt_c(GFX_W / 2, 276, "Crie um perfil em \"1 jogador\" para jogar com seu nome e retrato.", C_TEXTO_M, false);
        rodape_run("ENTER começa  ·  ESC volta");
    } else rodape_run(dois_vez ? "setas escolhem  ·  ENTER começa  ·  ESC volta ao jogador 1"
                               : "setas escolhem  ·  ENTER confirma  ·  ESC volta");
}
