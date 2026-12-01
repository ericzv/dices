// ---------------------------------------------------------------------------
// O estilo do perfil: o feltro, a mesa e o material dos seus dados comuns.
// Abre andar a andar no Desafiante (vencer a run naquela dificuldade) e
// fica na chave do perfil ("EST1" + feltro, material e mesa, um caractere
// cada: '0' + o numero, que passa do 9).
// ---------------------------------------------------------------------------
static int estilo_mat = MAT_MARFIM;          // o material dos seus dados comuns

static const char *chave_estilo(int i)
{
    static const char *const K[N_PERFIS] = { "estilo1", "estilo2", "estilo3" };
    return K[i >= 0 && i < N_PERFIS ? i : 0];
}

// Aberto para o perfil i? (andar -1: sempre aberto; ANDAR_NATAL: de 20 de
// outubro a 6 de janeiro, para todos; ANDAR_REVEILLON: de 26 de dezembro a 6
// de janeiro) Quem
// fecha a run do andar o abre.
static bool estilo_aberto(int i, int andar)
{
    if (andar == ANDAR_NATAL) return natal;
    if (andar == ANDAR_REVEILLON) return reveillon;
    if (andar < 0) return true;
    return i >= 0 && i < N_PERFIS && perfis[i].nome[0] && chefe_abriu_de(&perfis[i], andar, chefe_final(andar));
}

// A escolha guardada do perfil i; o que nao estiver aberto volta ao padrao.
// Estragada (ou de uma versao mais nova, com mais feltros): o padrao, uma
// copia a parte e o aviso.
static void estilo_le(int i, int *feltro, int *mat, int *mesa_id)
{
    *feltro = FT_VERDE; *mat = MAT_MARFIM; *mesa_id = MS_NOGUEIRA;
    char b[16] = { 0 };
    int n = i < 0 ? 0 : salva_le(chave_estilo(i), b, (int)sizeof b);
    if (n <= 0) return;
    int f = b[4] - '0', m = b[5] - '0', s = b[6] - '0';
    if (n != 7 || memcmp(b, "EST1", 4) || f < 0 || f >= FT_N || m < 0 || m >= MAT_N || s < 0 || s >= MS_N) {
        salvo_estragado(chave_estilo(i), b, "O estilo salvo deste perfil não abriu: uma cópia ficou guardada à parte.");
        return;
    }
    if (f >= 0 && f < FT_N && estilo_aberto(i, ABRE_FELTRO[f])) *feltro = f;
    if (m >= 0 && m < MAT_N && estilo_aberto(i, ABRE_MATERIAL[m])) *mat = m;
    if (s >= 0 && s < MS_N && estilo_aberto(i, ABRE_MESA[s])) *mesa_id = s;
}

static void estilo_grava(int i, int feltro, int mat, int mesa_id)
{
    char b[8] = { 'E', 'S', 'T', '1', (char)('0' + feltro), (char)('0' + mat), (char)('0' + mesa_id), 0 };
    salva_grava(chave_estilo(i), b);
}

static int estilo_material_seu(void) { return estilo_mat; }

// O perfil escolhido entra na mesa com o estilo dele (sem perfil, o padrao).
static void estilo_do_perfil(void)
{
    perfis_le();
    int f, m, s;
    estilo_le(perfil_atual >= 0 && perfis[perfil_atual].nome[0] ? perfil_atual : -1, &f, &m, &s);
    estilo_mat = m;
    material_j[baixo] = (uint8_t)m;
    if (f != estilo_feltro || s != estilo_mesa || !estilo_versao) aplica_estilo(f, s);
    vistos_carrega();                            // ja ao entrar: o que abrir dali em diante ganha o selo
}

// ---- A tela ---------------------------------------------------------------
// Quatro linhas (feltro, seus dados, mesa e a moldura do retrato); setas
// escolhem. Cada linha so mostra o que esta aberto agora para o perfil (o que
// um andar ainda prende, o de fora da epoca e a moldura que nao foi ganha
// nao aparecem), e diz quantas sao: "5 de 14 desbloqueados". O escolhido vai
// para a mesa na hora - a mesa atras e a previa. A moldura (molduras.inc)
// fica no perfil. es_foco: linha * ES_LIN + opcao (o numero dela, nao o lugar
// na fila).
#define ES_LINHAS 4
#define ES_MOLDURA 3                             // a linha da moldura do retrato
#define ES_LIN 16
#define ES_VE  11                                // quantas opcoes cabem numa linha
static int es_foco;

static void estilo_abre(int i)
{
    perfil_atual = i;                            // ajeitar um perfil e entrar nele
    perfis_salva();
    estilo_do_perfil();
    es_foco = estilo_feltro;
    t_fase = 0;
    fase = F_ESTILO;
}

static const int ES_N[ES_LINHAS] = { FT_N, MAT_N, MS_N, MOL_N };
static int es_andar(int lin, int k)
{
    return lin == 0 ? ABRE_FELTRO[k] : lin == 1 ? ABRE_MATERIAL[k] : lin == 2 ? ABRE_MESA[k] : -1;
}
// A opcao k da linha lin esta aberta para o perfil em uso?
static bool es_aberto(int lin, int k)
{
    if (lin == ES_MOLDURA) return moldura_ganha_de(perfil(), k);
    return estilo_aberto(perfil_atual, es_andar(lin, k));
}
// As opcoes abertas da linha lin, na ordem de sempre: quantas sao (ao menos a
// padrao, sempre aberta).
static int es_abertas(int lin, uint8_t ab[ES_LIN])
{
    int n = 0;
    for (int k = 0; k < ES_N[lin]; k++) if (es_aberto(lin, k)) ab[n++] = (uint8_t)k;
    return n;
}
// O lugar da opcao k na fila ab (a que nao esta nela: o lugar ou).
static int es_lugar(const uint8_t *ab, int n, int k, int ou)
{
    for (int i = 0; i < n; i++) if (ab[i] == k) return i;
    return ou;
}
// A opcao em uso na linha lin.
static int es_em_uso(int lin)
{
    return lin == 0 ? estilo_feltro : lin == 1 ? estilo_mat : lin == 2 ? estilo_mesa : moldura_atual();
}

// A amostra de cada opcao, centrada em (cx, cy).
static void es_amostra(int lin, int k, int cx, int cy)
{
    if (lin == 0) {                              // o feltro, com o pontilhado da mesa
        const uint16_t *t = FELTROS[k].tons;
        gfx_rect(cx - 25, cy - 15, 50, 30, C_BARRA);
        for (int y = 0; y < 28; y++)
            for (int x = 0; x < 48; x++) {
                float dx = (x - 23.5f) / 24, dy = (y - 13.5f) / 14, v = (dx * dx * 0.6f + dy * dy) * 1.5f;
                int i = v > 1.1f ? 1 : v > 0.55f ? 2 : 3;
                if (ruido_xy(x + k * 50, y) % 23 == 0) i = 4;
                gfx_pixel(cx - 24 + x, cy - 14 + y, t[i]);
            }
        retalho_enfeite(k, cx - 24, cy - 14, 48, 28);
    } else if (lin == ES_MOLDURA) {              // o retrato do perfil na moldura
        moldura_amostra(k, cx, cy, 1, perfil()->avatar, false);
    } else if (lin == 1) {                       // um D6 no material
        uint8_t antes = material_j[0];
        material_j[0] = (uint8_t)k;
        desenha_dado((float)cx, (float)cy, 15, D_D6, 0, 0.18f, 5, 2, false);
        material_j[0] = antes;
    } else {                                     // a madeira com a moldura
        bool n0 = k == MS_NOGUEIRA;
        uint16_t mad = n0 ? C_MADEIRA : MESAS[k].madeira[1], veio = n0 ? C_MADEIRA_ESC : MESAS[k].madeira[0];
        uint16_t metal = n0 ? C_OURO : MESAS[k].metal;
        gfx_rect(cx - 25, cy - 15, 50, 30, mad);
        for (int y = 0; y < 30; y += 2)
            for (int x = 0; x < 50; x++) if (ruido_xy(x / 7 + k * 9, y) % 5 == 0) gfx_pixel(cx - 25 + x, cy - 15 + y, veio);
        if (k == MS_LAREIRA) {                   // o tijolinho e a brasa
            for (int y = 0; y < 30; y++)
                for (int x = 0; x < 50; x++) {
                    int fiada = y / 5, bx = x + (fiada & 1) * 6;
                    uint16_t c = y % 5 == 4 || bx % 12 == 11 ? MESAS[k].madeira[0]
                               : ruido_xy(bx / 12 + 2, fiada) % 4 == 0 ? MESAS[k].madeira[2] : MESAS[k].madeira[1];
                    gfx_pixel(cx - 25 + x, cy - 15 + y, c);
                }
            gfx_moldura(cx - 16, cy - 8, 32, 24, 1, BRASA_TOM[1]);
            gfx_moldura(cx - 15, cy - 7, 30, 22, 2, BRASA_TOM[3]);
            for (int i = 0; i < 30; i += 3) { gfx_pixel(cx - 15 + i, cy - 7, BRASA_TOM[5]); gfx_pixel(cx - 14 + i, cy + 14, BRASA_TOM[5]); }
            gfx_rect(cx - 13, cy - 5, 26, 18, feltro_tons[3]);
        } else if (k == MS_PINHO) {              // a fita vermelha, com o laco
            gfx_moldura(cx - 15, cy - 7, 30, 22, 1, FITA_VERM[2]);
            gfx_moldura(cx - 14, cy - 6, 28, 20, 1, FITA_VERM[1]);
            gfx_rect(cx - 13, cy - 5, 26, 18, feltro_tons[3]);
            gfx_rect(cx - 5, cy - 10, 4, 4, FITA_VERM[1]); gfx_rect(cx + 2, cy - 10, 4, 4, FITA_VERM[1]);
            gfx_rect(cx - 1, cy - 9, 3, 3, FITA_VERM[2]);
        } else if (k == MS_LED) {                // a fita acesa no lugar da moldura
            gfx_moldura(cx - 16, cy - 8, 32, 24, 1, LED_HALO[4]);
            gfx_moldura(cx - 15, cy - 7, 30, 22, 1, LED_TOM[3]);
            gfx_moldura(cx - 14, cy - 6, 28, 20, 1, LED_TOM[5]);
            gfx_rect(cx - 13, cy - 5, 26, 18, feltro_tons[3]);
            gfx_moldura(cx - 13, cy - 5, 26, 18, 1, LED_HALO[3]);
        } else {
            gfx_moldura(cx - 15, cy - 7, 30, 22, 2, metal);
            gfx_rect(cx - 13, cy - 5, 26, 18, feltro_tons[3]);
            tacha(cx - 15, cy - 7, metal); tacha(cx + 14, cy - 7, metal);
        }
    }
}

static const char *es_nome(int lin, int k)
{
    return lin == 0 ? FELTROS[k].nome : lin == 1 ? MATERIAL[k].nome : lin == 2 ? MESAS[k].nome : NOME_MOLDURA[k];
}

// O nome curto de uma amostra, para a legenda: "Mogno e cobre" cabe so
// "Mogno"; "Moldura do Crupiê", so "Crupiê".
static void es_curto(int lin, int k, char *s, int n)
{
    const char *nome = es_nome(lin, k);
    if (lin == ES_MOLDURA && !strncmp(nome, "Moldura d", 9) && strlen(nome) > 11) nome += 11;   // "Moldura do " / "Moldura da "
    snprintf(s, (size_t)n, "%s", nome);
    char *e = strstr(s, " e ");
    if (e) *e = 0;
}
// As vitorias que faltam para as molduras dos chefes, na linha do titulo
// delas: "vitórias: Crupiê 3/5 · Dona 0/7" (as ja ganhas saem da
// conta), encostado na beira direita do painel, na maior letra que couber.
static void es_vitorias(int x, int y)
{
    static const char *const CURTO[MOL_N] = { "", "Crupiê", "Dona", "Barão", "Coringa", "" };
    char s[120] = "vitórias:";
    int n = 0;
    for (int m = MOL_CRUPIE; m < MOL_N; m++) {
        if (m == MOL_NOEL || !MOL_VEZES[m] || moldura_ganha_de(perfil(), m)) continue;   // (o Papai Noel: sem dica)
        int v = moldura_vitorias_de(perfil(), m);
        size_t l = strlen(s);
        snprintf(s + l, sizeof s - l, "%s%s %d/%d", n++ ? " · " : " ", CURTO[m], v < MOL_VEZES[m] ? v : MOL_VEZES[m], MOL_VEZES[m]);
    }
    if (!n) return;
    static const int8_t FONTE[4] = { GFX_FINO, GFX_FINO_FIXO, GFX_MIUDO, GFX_MIUDO_FIXO };   // a maior que couber
    for (int i = 0; i < 4; i++) {
        int f = FONTE[i], w = gfx_largura(s, f);
        if (w > GFX_W - 40 - x) continue;
        gfx_texto(GFX_W - 40 - w, y + (f == GFX_MIUDO || f == GFX_MIUDO_FIXO ? 2 : 0), s, C_TEXTO_M, f, false);
        return;
    }
}
static void desenha_estilo(void)
{
    faixa_madeira(0);
    int ty = (FAIXA_H - TXT_H) / 2 - 2;
    int tx = botao_voltar(KEY_ESC);
    txt(tx, ty, "ESTILO", C_LATAO, true);
    txt(tx + gfx_largura("ESTILO", 1) + 12, ty, perfil()->nome, C_MARFIM, true);
    txt(GFX_W - 18 - gfx_largura("a mesa atrás mostra a escolha", GFX_FINO), ty + 3,
        "a mesa atrás mostra a escolha", C_TEXTO_M, false);
    static const char *const TIT[ES_LINHAS] = { "Feltro", "Seus dados", "Mesa", "Moldura do retrato" };
    for (int lin = 0; lin < ES_LINHAS; lin++) {
        // O titulo em cima e as opcoes abertas em fila, na largura toda
        // (cabem 11). Quatro linhas na altura da mesa: cada painel com 58 de
        // altura.
        uint8_t ab[ES_LIN];
        int y = 47 + lin * 60, n = es_abertas(lin, ab), uso = es_lugar(ab, n, es_em_uso(lin), 0);
        ui_painel(26, y, GFX_W - 52, 58);
        int wt = gfx_texto(40, y - 1, TIT[lin], lin == es_foco / ES_LIN ? C_OURO : C_LATAO, 1, true);
        if (lin == 1) wt += 8 + gfx_texto(40 + wt + 8, y, "os comuns", C_TEXTO_M, GFX_FINO, false);
        // Mais de ES_VE abertas: uma janela de ES_VE que so anda quando o foco
        // (ou a que esta em uso) sai dela; as setas mostram (e passam) o resto.
        static int es_ini[ES_LINHAS];
        int ve = n < ES_VE ? n : ES_VE, foco = lin == es_foco / ES_LIN ? es_lugar(ab, n, es_foco % ES_LIN, uso) : uso;
        int ini = es_ini[lin];
        if (foco < ini) ini = foco;
        if (foco >= ini + ve) ini = foco - ve + 1;
        ini = ini < 0 ? 0 : ini > n - ve ? n - ve : ini;
        es_ini[lin] = ini;
        char conta[40];                          // quantas ja abriram, das que a linha tem: "5 de 14 desbloqueados"
        snprintf(conta, sizeof conta, "%d de %d %s", n, ES_N[lin], lin >= 2 ? "desbloqueadas" : "desbloqueados");
        int wc = gfx_texto(40 + wt + 12, y, conta, C_TEXTO_M, GFX_FINO, false);
        if (lin == ES_MOLDURA) es_vitorias(40 + wt + 12 + wc + 14, y);
        int vao = (GFX_W - 72) / ve > 92 ? 92 : (GFX_W - 72) / ve;
        int x0 = GFX_W / 2 - (ve * vao) / 2 + vao / 2, sw = vao - 2 < 64 ? vao - 2 : 64;
        if (ini > 0) {
            txt(31, y + 28, "<", C_OURO, true);
            zona_clique(28, y + 15, 14, 42, &es_foco, lin * ES_LIN + ab[ini - 1], 'u');
        }
        if (ini + ve < n) {
            txt(GFX_W - 31 - gfx_largura(">", 1), y + 28, ">", C_OURO, true);
            zona_clique(GFX_W - 42, y + 15, 14, 42, &es_foco, lin * ES_LIN + ab[ini + ve], 'u');
        }
        // A legenda miuda fica so na que esta em uso (o nome da em foco vai
        // embaixo, na letra grande): com a letra maior, se nao couber no vao,
        // no tamanho de antes.
        for (int i = ini; i < ini + ve; i++) {
            // (A moldura, mais alta que as outras amostras, fica no meio do
            // quadro, e a legenda dela na beira de baixo.)
            bool mol = lin == ES_MOLDURA;
            int k = ab[i], cx = x0 + (i - ini) * vao, cy = y + (mol ? 35 : 31);
            if (i == uso) ui_marca(cx - sw / 2, y + 15, sw, 42, C_LATAO_ESC);
            if (lin * ES_LIN + k == es_foco) ui_selecao(cx - sw / 2, y + 15, sw, 42, C_OURO);
            es_amostra(lin, k, cx, cy);
            if (i == uso && !mol) {
                char curto[20];
                es_curto(lin, k, curto, sizeof curto);
                int fl = fonte_que_cabe(curto, GFX_MIUDO, vao - 4);
                gfx_texto(cx - gfx_largura(curto, fl) / 2, y + 45, curto, C_OURO, fl, false);
            }
            zona_clique(cx - sw / 2, y + 15, sw, 42, &es_foco, lin * ES_LIN + k, 'u');
        }
    }
    // O que esta em foco: o nome inteiro.
    txt_c(GFX_W / 2, 290, es_nome(es_foco / ES_LIN, es_foco % ES_LIN), C_MARFIM, true);
    rodape_run("setas escolhem  ·  ENTER ou ESC volta");
}

static bool estilo_tecla(int k)
{
    int lin = es_foco / ES_LIN, col = es_foco % ES_LIN;
    uint8_t ab[ES_LIN];
    int n = es_abertas(lin, ab), i = es_lugar(ab, n, col, -1);
    if (i < 0) i = es_lugar(ab, n, es_em_uso(lin), 0);   // (o foco numa que fechou: volta a em uso)
    bool sobe = k == KEY_UP || k == 'w', desce = k == KEY_DOWN || k == 's';
    if (sobe || desce) {                         // trocar de linha so move o foco: o mesmo lugar na fila da outra
        lin = (lin + (sobe ? ES_LINHAS - 1 : 1)) % ES_LINHAS;
        n = es_abertas(lin, ab);
        es_foco = lin * ES_LIN + ab[i < n ? i : n - 1];
        som_toca(SOM_TIQUE);
        return true;
    }
    if (k == KEY_LEFT || k == 'a') col = ab[(i + n - 1) % n];      // as setas so passam pelas abertas
    else if (k == KEY_RIGHT || k == 'd') col = ab[(i + 1) % n];
    else if (k == KEY_ENTER) { t_fase = 0; fase = F_PERFIS; return true; }
    else if (k != 'u') return true;              // 'u': o clique numa opcao
    if (!es_aberto(lin, col)) return true;       // (so as abertas tem onde clicar)
    es_foco = lin * ES_LIN + col;
    som_toca(SOM_TIQUE);
    // Vai para a mesa na hora, e fica guardado.
    if (lin == ES_MOLDURA) { moldura_usa(perfil_atual, col); return true; }   // a moldura do retrato fica no perfil
    int f = estilo_feltro, m = estilo_mat, s = estilo_mesa;
    if (lin == 0) f = col; else if (lin == 1) m = col; else s = col;
    estilo_grava(perfil_atual, f, m, s);
    estilo_do_perfil();
    return true;
}
