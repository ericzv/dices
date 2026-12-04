// ===========================================================================
// ADESIVOS DO FIM: o que cada adesivo faz no fim da rodada (ad_age), a ordem
// em que agem (adesivos_de: o Selo, os de cada dado, o Porta-Retrato, o
// Papagaio, o Holografico, a Purpurina) e o Bilhete Premiado (bilhete_de).
// Le: F, d e J[] (a bolsa, so para ler: os adesivos de cada dado, o pavio,
// as figurinhas e etiquetas; o nome).
// Grava: d (os pontos e o que fica para depois da rodada: o que sai, cresce,
// quebra, lacra), ev[] e os tres avisos daqui (age_modo, age_lado,
// corrente_antes); com gera, acende a Couraca. Nao grava F nem a bolsa.
// Quem chama: calcula_desfecho (orquestra.inc). ad_do_pouso: tambem a fila.
// ===========================================================================

// Os adesivos que agem no pouso, antes da fila (o Chumbo, o Reflexivo, o
// Avesso, o Remendo, o Post-it, a Nota Dez, o Papel Bomba, a Bussola), ou na
// regra da fila (o Transparente, o Corretivo, o Papel Carbono): no fim da
// rodada so contam para a Purpurina.
static bool ad_do_pouso(int a)
{
    return a == AD_CHUMBO || a == AD_REFLEXIVO || a == AD_AVESSO || a == AD_REMENDO || a == AD_TRANSPARENTE
        || a == AD_CORRETIVO || a == AD_POSTIT || a == AD_NOTA_DEZ || a == AD_BOMBA || a == AD_CARBONO
        || a == AD_BUSSOLA;
}

// As figurinhas juntadas nos dados de j com Figurinha (cada um comeca com 1),
// e as Etiquetas coladas nos dados dele: o que a Figurinha e a Etiqueta pagam.
static int figurinhas_de(int j) { return conta_figurinhas(J[j].col, J[j].onde, J[j].n_col); }
static int etiquetas_de(int j)   { return conta_etiquetas(J[j].col, J[j].onde, J[j].n_col); }

// Como o adesivo age agora (adesivos_de): EVM_CARIMBO, a segunda vez dele,
// carimbado pelo dado de antes - o que multiplica sobe so um degrau (x2 vira
// x3), e o que so marca o dado (Bis, Selo, Velcro, Chiclete, Impermeavel, o
// Fragil que quebra) nao repete; EVM_DUPLA, o do lado oposto, pela Dupla Face.
static int age_modo;
static int age_lado;                             // o lado do adesivo que esta agindo (o de cima, o de baixo, o vizinho)
static int corrente_antes;                       // a Corrente: os adesivos que agiram nos dados antes deste
// A copia da Corrente (o Holografico, o Papagaio, o Porta-Retrato) paga o que
// a Corrente copiada pagou: os elos de cada uma que agiu, pela posicao em
// fonte[] (corrente_elos) - e os que a copia que esta agindo usa.
static int corrente_pagou, corrente_copia;
static uint8_t corrente_elos[N_FILA * AD_LADOS];
// A fase das Miras (miras_de, antes dos outros adesivos): as Miras dos dois
// jogadores agem logo depois dos poderes, e o dado que uma Mira derruba nessa
// fase ainda dispara a sua (como o dado que ataca antes de cair) - quem abriu
// a rodada nao leva vantagem. Na passada dos adesivos cada Mira ja feita so
// conta (para a Purpurina, a Corrente e o Holografico), sem agir de novo.
static int age_vez;                              // a vez do adesivo no dado: lado (0 cima, 1 Dupla, 2-3 Moldura) x 2 + Carimbo
static bool na_fase_mira;
static uint8_t mira_feita[2][N_FILA], mira_deu[2][N_FILA];   // um bit por vez: ja agiu na fase / e pegou
static uint8_t mira_caiu[2];                     // os dados que uma Mira derrubou na fase
static void miras_zera(void)
{
    memset(mira_feita, 0, sizeof mira_feita);
    memset(mira_deu, 0, sizeof mira_deu);
    mira_caiu[0] = mira_caiu[1] = 0;
    na_fase_mira = false;
}
// O que o Papagaio e o Porta-Retrato podem repetir em outro dado: os do fim
// da rodada (os do pouso, os que agem depois - o Holografico, a Purpurina, o
// Bilhete -, os que so fazem outro agir e a Sujeira, o barro do oponente,
// que nao e adesivo do dono, nao).
static bool copia_pode(int a)
{
    return a && a != AD_SUJEIRA && a != AD_HOLOGRAFICO && a != AD_PURPURINA && a != AD_CARIMBO && a != AD_DUPLA && a != AD_MOLDURA
        && a != AD_BILHETE && a != AD_BARRO && a != AD_MASSINHA && a != AD_CHICLETE && a != AD_XEROX && !ad_do_pouso(a);
}
// O dado k de j foi carimbado: o dado de antes dele (que nao foi roubado)
// tirou o Carimbo, ou a Dupla Face com o Carimbo do outro lado. Na Tela em
// Branco carimbada, a segunda vez e do Carimbo; sem ele, e dela.
static bool carimbado(const desfecho_t *d, int j, int k)
{
    return k > 0 && k < N_FILA && d->est[j][k - 1] != V_ROUBADO && ad_fila_tem(j, k - 1, AD_CARIMBO);
}
// O comeco do texto de um adesivo do dado k de j, pelo modo em que ele age
// (age_modo) e se e copia: quem o fez agir ("Papagaio, como ", "Carimbo » ",
// "Holográfico, como ", "Dupla Face » "...). "" quando age sozinho.
static const char *ad_prefixo(const desfecho_t *d, int modo, bool copia, int j, int k)
{
    bool de_novo = modo & EVM_CARIMBO, tela = F[j].tipo[k] == D_TELA && !carimbado(d, j, k);   // a 2a vez e da Tela
    return modo & EVM_PAPAGAIO ? "Papagaio, como " : modo & EVM_RETRATO ? "Porta-Retrato » "
         : copia && de_novo ? (tela ? "Tela em Branco » Holográfico, como " : "Carimbo » Holográfico, como ")
         : copia ? "Holográfico, como "
         : de_novo ? (tela ? "Tela em Branco » " : "Carimbo » ")
         : modo & EVM_DUPLA ? "Dupla Face » "
         : modo & EVM_MOLDURA ? "Moldura » " : "";
}
// No evento: qual adesivo agiu, se e copia (o Holografico, o Papagaio, o
// Porta-Retrato) e o modo - a mesa desenha por eles.
static void ad_marca(evento_t *e, int a, bool copia, int modo)
{
    if (!e) return;
    e->ad = (uint8_t)a;
    e->copia = copia;
    e->modo = (uint8_t)modo;
}
// O que o adesivo a faz no fim da rodada, pelo dado k de j: e dele, ou e o
// Holografico (no dado k; ou o Papagaio, ou o Porta-Retrato) copiando o do
// dado ko (copia: nada sai nem cresce no dado de la; o Fermento paga o que
// pagou la). Devolve se agiu.
static bool ad_age(desfecho_t *d, int j, int k, int ko, int a, bool gera, bool copia)
{
    int r = outro(j);
    bool vale = d->est[j][k] == V_VALIDO, de_novo = age_modo & EVM_CARIMBO;
    uint8_t bit = (uint8_t)(1 << k);
    int8_t mx = de_novo ? 1 : 2;                 // o x2 carimbado: so mais um degrau (para o aviso)
    char fica[64];                               // "(fica x3)": o multiplicador que somou com outro
    const char *pre = ad_prefixo(d, age_modo, copia, j, k);
    evento_t *e = NULL;
    switch (a) {
    case AD_CONFETE:
        if (!vale) return false;
        d->semente[j] += 4;
        e = evento(gera, EV_ADESIVO, j, k, j, k, 4, "%sConfete: +4", pre);
        break;
    case AD_RASPADINHA:
        if (!vale) return false;
        d->semente[j] += 10;
        if (!copia) { d->raspa[j] |= bit; d->raspa_lados[j][k] |= 1u << age_lado; }
        e = evento(gera, EV_ADESIVO, j, k, j, k, 10, copia ? "%sRaspadinha: +10" : "%sRaspadinha: +10, e o adesivo sai", pre);
        break;
    case AD_FERMENTO: {
        const peca_t *po = peca_fila(j, ko);
        if (!vale || !po) return false;
        int n = FERMENTO_CADA * (po->fermento + 1 + (de_novo ? 1 : 0));   // carimbado: ja o degrau seguinte
        d->semente[j] += n;
        if (!copia) { if (de_novo) d->fermento2[j] |= bit; else d->fermento[j] |= bit; }
        e = evento(gera, EV_ADESIVO, j, k, j, k, n, copia ? "%sFermento: +%d" : "%sFermento: +%d, e cresce", pre, n);
        break;
    }
    case AD_ELETRONICO:
        if (!vale) return false;
        mult_soma(&d->mult[j][k], 2);
        texto_fica(fica, sizeof fica, j, d->mult[j], bit, d->mult[j][k] != (de_novo ? 3 : 2) ? bit : 0);
        e = evento(gera, EV_ADESIVO, j, k, j, k, mx, de_novo ? "%sEletrônico: x3 no %d%s" : "%sEletrônico: x2 no %d%s", pre, F[j].valor[k], fica);
        if (e) { e->mascara = bit; memcpy(e->por_dado, d->mult[j], N_FILA); }
        break;
    case AD_LOBO:
        d->delta[r] -= 2;
        d->atacados[r]++;
        e = evento(gera, EV_ADESIVO, j, k, r, 0, 2, "%sLobo: -2 para %s", pre, J[r].nome);
        break;
    case AD_GORJETA:
        d->gorjeta[j] += GORJETA_FICHAS;
        e = evento(gera, EV_ADESIVO, j, k, r, 0, GORJETA_FICHAS, "%sGorjeta: %s paga %d fichas", pre, J[r].nome, GORJETA_FICHAS);
        break;
    case AD_DOURADO:
        d->moedas[j]++;
        e = evento(gera, EV_ADESIVO, j, k, j, k, 1, "%sDourado: +1 moeda", pre);
        break;
    case AD_BIS:
        if (de_novo) return false;
        d->bis[j] = 1;                           // dois Bis na mesma rodada: ainda 1 lugar so
        e = evento(gera, EV_ADESIVO, j, k, j, k, 1, "%sBis: +1 dado na sequência da próxima rodada", pre);
        break;
    case AD_SELO:
        if (de_novo) return false;
        d->selo_lacra[j] |= bit;
        e = evento(gera, EV_ADESIVO, j, k, j, k, 0, "%sSelo: lacrado até o próximo lance", pre);
        break;
    case AD_VELCRO:
        if (de_novo) return false;
        d->velcro[j] |= bit;
        e = evento(gera, EV_ADESIVO, j, k, j, k, 0, "%sVelcro: volta para a mão", pre);
        break;
    case AD_FRAGIL:                              // valendo, +6; anulado, quebra (com a capa, nao)
        if (vale) {
            d->semente[j] += FRAGIL_PONTOS;
            e = evento(gera, EV_ADESIVO, j, k, j, k, FRAGIL_PONTOS, "%sFrágil: +%d", pre, FRAGIL_PONTOS);
        } else if (de_novo || copia) return false;   // quebrar, quebra uma vez so, e so o dele (a copia nao marca o dado)
        else if (d->est[j][k] == V_ANULADO && peca_fila(j, k) && impermeavel(j, k)) {
            e = evento(gera, EV_ADESIVO, j, k, j, k, 0, "%sFrágil: anulado, mas o dado está protegido", pre);
            if (e) e->bloqueado = bit;
        } else if (d->est[j][k] == V_ANULADO && peca_fila(j, k)) {
            d->fragil[j] |= bit;
            e = evento(gera, EV_ADESIVO, j, k, j, k, 0, "%sFrágil: anulado, o dado quebra", pre);
        } else return false;
        break;
    case AD_ESTRELINHA: {                        // +2 por dado valendo da sequencia, ele incluido
        int n = 0;
        uint8_t m = 0;
        for (int i = 0; i < F[j].lancados && i < N_FILA; i++)
            if (d->est[j][i] == V_VALIDO && !digital_bugado(j, i)) { n++; m |= (uint8_t)(1 << i); }   // (o Digital com pane, nao)
        if (!n) return false;
        d->semente[j] += ESTRELINHA_CADA * n;
        e = evento(gera, EV_ADESIVO, j, k, j, k, ESTRELINHA_CADA * n, "%sEstrelinha: %d válido%s, +%d", pre, n, n > 1 ? "s" : "",
                   ESTRELINHA_CADA * n);
        if (e) { e->mascara = m; for (int i = 0; i < N_FILA; i++) e->por_dado[i] = (int8_t)(m >> i & 1 ? ESTRELINHA_CADA : 0); }
        break;
    }
    case AD_IMANTADO: {                          // o vizinho (o seguinte ou o anterior) tirou o mesmo numero: x2 nos dois
        bool agiu = false, ele = false;          // ele: o x2 do proprio dado entra uma vez so
        for (int lado = 0; lado < 2; lado++) {
            int p = lado ? k - 1 : k + 1;
            if (p < 0 || p >= F[j].lancados || p >= N_FILA || F[j].valor[p] != F[j].valor[k]) continue;
            bool vale2 = d->est[j][p] == V_VALIDO && !digital_bugado(j, p);
            if (!vale2 && (!vale || ele)) continue;
            uint8_t m = 0;
            if (vale && !ele) { mult_soma(&d->mult[j][k], 2); m |= bit; ele = true; }
            if (vale2) { mult_soma(&d->mult[j][p], 2); m |= (uint8_t)(1 << p); }
            uint8_t passou = 0;
            for (int q = 0; q < N_FILA; q++) if (m >> q & 1 && d->mult[j][q] != (de_novo ? 3 : 2)) passou |= (uint8_t)(1 << q);
            texto_fica(fica, sizeof fica, j, d->mult[j], m, passou);
            e = evento(gera, EV_ADESIVO, j, k, j, p, mx, de_novo ? "%sImantado: dois %d, x3%s" : "%sImantado: dois %d, x2%s", pre, F[j].valor[k], fica);
            if (e) { e->mascara = m; memcpy(e->por_dado, d->mult[j], N_FILA); }
            ad_marca(e, a, copia, age_modo);
            agiu = true;
        }
        if (!agiu) return false;
        break;
    }
    case AD_FIGURINHA: {                         // ativa todas as figurinhas juntadas nos seus dados
        if (!vale) return false;
        int n = figurinhas_de(j);
        d->semente[j] += n;
        if (!copia) { if (de_novo) d->fig_cresce2[j] |= bit; else d->fig_cresce[j] |= bit; }
        e = evento(gera, EV_ADESIVO, j, k, j, k, n, copia ? "%sFigurinha: %d figurinhas, +%d"
                                                         : "%sFigurinha: %d figurinhas, +%d, e junta mais uma", pre, n, n);
        break;
    }
    case AD_ETIQUETA: {                          // +1 por Etiqueta na sua bolsa
        if (!vale) return false;
        int n = etiquetas_de(j);
        d->semente[j] += n;
        e = evento(gera, EV_ADESIVO, j, k, j, k, n, "%sEtiqueta: %d na bolsa, +%d", pre, n, n);
        break;
    }
    case AD_LENTICULAR:                          // valendo, x2; anulado, -4 no seu placar
        if (vale) {
            mult_soma(&d->mult[j][k], 2);
            texto_fica(fica, sizeof fica, j, d->mult[j], bit, d->mult[j][k] != (de_novo ? 3 : 2) ? bit : 0);
            e = evento(gera, EV_ADESIVO, j, k, j, k, mx, de_novo ? "%sLenticular: x3 no %d%s" : "%sLenticular: x2 no %d%s", pre, F[j].valor[k], fica);
            if (e) { e->mascara = bit; memcpy(e->por_dado, d->mult[j], N_FILA); }
        } else if (d->est[j][k] == V_ANULADO) {
            d->delta[j] -= LENTICULAR_PERDE;
            e = evento(gera, EV_ADESIVO, j, k, j, k, -LENTICULAR_PERDE, "%sLenticular: anulado, -%d", pre, LENTICULAR_PERDE);
        } else return false;
        break;
    case AD_NEON: {                              // valendo: +2 por adesivo no dado (o deste lado junto, e a Sujeira tambem)
        const peca_t *pn = peca_fila(j, k);
        if (!vale || !pn) return false;
        int n = ad_quantos(pn);
        d->semente[j] += NEON_CADA * n;
        e = evento(gera, EV_ADESIVO, j, k, j, k, NEON_CADA * n, "%sNeon: %d adesivo%s, +%d", pre, n, n > 1 ? "s" : "", NEON_CADA * n);
        break;
    }
    case AD_INFECTADO:                           // valendo, +3 (o germe ja pegou na bolsa no pouso: adesivos_no_pouso)
        if (!vale) return false;
        d->semente[j] += INFECTADO_PONTOS;
        e = evento(gera, EV_ADESIVO, j, k, j, k, INFECTADO_PONTOS, "%sInfectado: +%d", pre, INFECTADO_PONTOS);
        if (e) e->bolsa_i = 0xFF;
        break;
    case AD_BARRO:                               // o Barro, a Massinha e o Chiclete ja agiram no pouso (adesivos_no_pouso)
    case AD_MASSINHA:
    case AD_CHICLETE:
        return false;
    case AD_RATOEIRA:                            // anulado, ate pela sequencia: o queijo fica (o ataque fecha a armadilha: ratoeira_desarma)
        if (vale) return false;
        d->semente[j] += RATOEIRA_PONTOS;
        e = evento(gera, EV_ADESIVO, j, k, j, k, RATOEIRA_PONTOS, "%sRatoeira: anulado, o queijo fica: +%d", pre, RATOEIRA_PONTOS);
        break;
    case AD_TIQUETE: {                           // a sequencia cheia: 4 dados seus valendo
        int nv = 0;
        for (int i = 0; i < F[j].lancados && i < N_FILA; i++) nv += d->est[j][i] == V_VALIDO;
        if (nv < TIQUETE_VALIDOS) return false;
        d->semente[j] += TIQUETE_PONTOS;
        e = evento(gera, EV_ADESIVO, j, k, j, k, TIQUETE_PONTOS, "%sTíquete de Metrô: %d válidos, +%d", pre, nv, TIQUETE_PONTOS);
        break;
    }
    case AD_SUJEIRA:                             // o barro do oponente: -2 no seu placar
        d->delta[j] -= SUJEIRA_PONTOS;
        d->atacados[j]++;                        // o barro veio do oponente
        e = evento(gera, EV_ADESIVO, j, k, j, k, -SUJEIRA_PONTOS, "%sSujeira: -%d no placar", pre, SUJEIRA_PONTOS);
        break;
    case AD_IMPERMEAVEL: {                       // a capa, ate o fim da partida (nem anulado ele fica)
        const peca_t *pc = peca_fila(j, k);
        if (!pc || pc->capa || de_novo || (d->capa[j] & bit)) return false;   // ja estava com a capa
        d->capa[j] |= bit;
        e = evento(gera, EV_ADESIVO, j, k, j, k, 0, "%sImpermeável: nada o anula, rouba ou destrói", pre);
        break;
    }
    case AD_PATINHO: {                           // valendo: no lado dele, -2; caindo em outro, +2
        if (!vale) return false;
        bool cima = !copia && ko == k;           // (ko < 0: um Patinho de outro lado do dado)
        int pts = cima ? -PATINHO_PONTOS : PATINHO_PONTOS;
        d->semente[j] += pts;
        e = evento(gera, EV_ADESIVO, j, k, j, k, pts, cima ? "%sPatinho Feio: caiu nele, %d" : "%sPatinho Feio: +%d", pre, pts);
        break;
    }
    case AD_CORRENTE: {                          // +CORRENTE_CADA (3) por elo: ela e cada adesivo seu que agiu antes
        if (!vale) return false;
        int elos = copia ? corrente_copia : corrente_antes + 1, n = CORRENTE_CADA * elos;
        if (!copia) corrente_pagou = elos;
        d->semente[j] += n;
        if (elos > 1)
            e = evento(gera, EV_ADESIVO, j, k, j, k, n, "%sCorrente: %d elos, +%d", pre, elos, n);
        else
            e = evento(gera, EV_ADESIVO, j, k, j, k, n, "%sCorrente: um elo, +%d", pre, n);
        break;
    }
    case AD_DINAMITE: {                          // valendo, paga o pavio; anulado, o pavio apaga
        int i = F[j].idx[k];
        if (de_novo || copia || i < 0 || i >= J[j].n_col || (d->dinamite[j] & bit)) return false;
        int n = J[j].pavio[i];
        if (vale && n > 0) {
            d->semente[j] += n;
            d->dinamite[j] |= bit;
            e = evento(gera, EV_ADESIVO, j, k, j, k, n, "%sDinamite: o pavio estoura, +%d", pre, n);
        } else if (d->est[j][k] == V_ANULADO && n > 0) {
            d->dinamite[j] |= bit;
            e = evento(gera, EV_ADESIVO, j, k, j, k, 0, "%sDinamite: anulada, o pavio apaga (%d)", pre, n);
        } else return false;
        break;
    }
    case AD_MIRA: {                              // o menor dado do oponente que vale (e que cai)
        if (!copia && !na_fase_mira && (mira_feita[j][k] >> age_vez & 1))
            return mira_deu[j][k] >> age_vez & 1;  // ja agiu na fase das Miras: aqui so conta
        if (!vale && !(na_fase_mira && !copia && (mira_caiu[j] >> k & 1))) return false;
        bool couraca = tem_am(r, A_COURACA);
        if (couraca && gera) am_acende(A_COURACA);
        int a0 = couraca ? -1 : menor_valido(d->est[r], r, 0);
        int alvo = desvia_seguranca(d->est[r], r, a0);
        if (alvo < 0) return false;
        char quem[64];                           // o texto da capa, com quem a fez agir (pre)
        snprintf(quem, sizeof quem, "%sMira", pre);
        if (bloqueia_desvio(d, gera, j, k, r, alvo, a0, quem, AD_MIRA)) {
            ad_marca(capa_ev, AD_MIRA, copia, age_modo);
            return true;
        }
        d->est[r][alvo] = V_ANULADO;
        if (na_fase_mira) mira_caiu[r] |= (uint8_t)(1 << alvo);   // a Mira dele ainda dispara
        d->atacados[r]++;
        if (alvo != a0) e = evento(gera, EV_ADESIVO, j, k, r, alvo, F[r].valor[alvo], "%sMira: o Segurança de %s leva no lugar", pre, J[r].nome);
        else e = evento(gera, EV_ADESIVO, j, k, r, alvo, F[r].valor[alvo], "%sMira: anula o %d de %s", pre, F[r].valor[alvo], J[r].nome);
        ad_marca(e, a, copia, age_modo);
        apos_ataque(d, j, k, r, alvo, gera);
        return true;
    }
    default: return false;
    }
    ad_marca(e, a, copia, age_modo);
    return true;
}

// Os adesivos do fim da rodada, pelo lado que ficou para cima de cada dado.
// Os de "caiu aqui" agem valendo ou nao (Dourado, Lobo, Bis, Gorjeta, Selo,
// Velcro; o Fragil anulado quebra); os outros, so com o dado valendo.
// Roubado, o dado e do outro: o adesivo nao age. A Saideira nao os repete
// (sao do dado, nao poderes dele). Antes de tudo, o lacre que um Selo deixou
// num lance de antes: este lance o rompe, e valendo paga. Depois dos outros,
// o Holografico (repete cada um que agiu, como se fosse dele) e por ultimo a
// Purpurina (+3 por adesivo que agiu, ela junto; a Ratoeira conta se
// desarmou nos ataques). A Dupla Face faz agir tambem o adesivo do lado
// oposto do dado; o Carimbo faz o adesivo do dado seguinte agir duas vezes
// (os dois contam uma vez cada para a Purpurina, quando fazem agir).

// Um adesivo a do dado k de j agindo no fim (primeira: nao e a repeticao do
// Carimbo; so a primeira conta para a Purpurina e serve ao Holografico).
// Ha uma Ratoeira agindo no dado k de j antes da vez q (0: a de cima, 1: a de
// baixo pela Dupla Face, 2-3: as vizinhas da Moldura)?
static bool rato_antes(int j, int k, int q)
{
    for (int i = 0; i < q && i < 4; i++) {
        int x = i == 0 ? ad_fila(j, k) : i == 1 ? ad_oposto_fila(j, k) : ad_moldura_fila(j, k, i - 2);
        if (x == AD_RATOEIRA) return true;
    }
    return false;
}
static bool age_um(desfecho_t *d, int j, int k, int a, bool gera, bool primeira,
                   int *fonte, int *qual, int *n_fonte, int *agiram)
{
    uint8_t bit = (uint8_t)(1 << k);
    if (a == AD_HOLOGRAFICO || a == AD_PURPURINA || a == AD_CARIMBO || a == AD_DUPLA) return false;   // agem depois (ou por outro)
    if (a == AD_SUJEIRA) return ad_age(d, j, k, k, a, gera, false);   // o barro do oponente: nao e adesivo seu
    if (ad_do_pouso(a)) { if (primeira) (*agiram)++; return false; }
    // O Barro, a Massinha e o germe do Infectado ja agiram no pouso
    // (adesivos_no_pouso), valendo ou nao: aqui so contam - para a Purpurina,
    // e o Carimbo e a Dupla Face que os fizeram agir tambem. O Infectado
    // valendo ainda paga os +INFECTADO_PONTOS (3) (ad_age).
    if (a == AD_BARRO || a == AD_MASSINHA || (a == AD_INFECTADO && d->est[j][k] != V_VALIDO)) {
        if (primeira) (*agiram)++;
        return true;
    }
    // O Chiclete que grudou no pouso conta tambem (uma vez: carimbado, ele
    // nao gruda duas); o que nao grudou (outro ja tinha grudado), nao.
    if (a == AD_CHICLETE) {
        if (F[j].chiclete != k + 1 || (age_modo & EVM_CARIMBO)) return false;
        // Dois Chicletes vizinhos da Moldura: so o primeiro (o de baixo) grudou.
        if ((age_modo & EVM_MOLDURA) && age_lado > F[j].lado[k]
            && ad_no_lado(peca_fila(j, k), F[j].lado[k] - 1) == AD_CHICLETE) return false;
        if (primeira) (*agiram)++;
        return true;
    }
    if (a == AD_BILHETE) {                       // o Bilhete age no fim de tudo (bilhete_de)
        if (d->est[j][k] != V_VALIDO) return false;
        // anotado aqui; bilhete_de reconfere no fim se o dado ainda vale (a Mira do rival pode anular depois)
        if (primeira) { d->bilhete[j] |= bit; (*agiram)++; }
        else d->bil_carimbo[j] |= bit;
        return true;
    }
    if (!ad_age(d, j, k, k, a, gera, false)) return false;
    if (primeira) {
        // A Ratoeira que desarmou ja contou (a primeira do dado); a outra
        // vizinha da Moldura pagou o queijo dela e conta tambem.
        if (a != AD_RATOEIRA || !(d->rato_bits[j] >> k & 1) || rato_antes(j, k, age_vez / 2)) (*agiram)++;
        corrente_elos[*n_fonte] = (uint8_t)(a == AD_CORRENTE ? corrente_pagou : 0);
        fonte[*n_fonte] = k; qual[(*n_fonte)++] = a;
    }
    return true;
}
// A Moldura no lado de cima do dado k de j: os adesivos dos lados de numero
// vizinho (o de baixo e o de cima) tambem agem - menos os do lance, o Patinho
// Feio, a Dupla Face e outra Moldura (nada emoldura de novo). Dos do lance, so
// o Remendo vizinho age (os +2 dele ja entraram no numero, no pouso: remenda);
// aqui ele so conta, como o de cima. Os que agem no pouso (o Barro, a
// Massinha, o Chiclete, o Xerox e o germe do Infectado) ja agiram la, tambem
// pela Moldura (adesivos_no_pouso).
static void moldura_fila(int j, int k, int *viz)
{
    for (int q = 0; q < 2; q++) viz[q] = ad_moldura_fila(j, k, q);   // (fila.inc)
}
// As Miras de j (as do lado de cima, as da Dupla Face e da Moldura, e a
// repeticao do Carimbo e da Tela), pela mesma ordem da passada dos adesivos.
static void miras_de(desfecho_t *d, int j, bool gera)
{
    na_fase_mira = true;
    for (int k = 0; k < F[j].lancados && k < N_FILA; k++) {
        int a = ad_fila(j, k);
        if (!a || d->est[j][k] == V_ROUBADO) continue;
        const peca_t *pc = peca_fila(j, k);
        bool carimbo = carimbado(d, j, k) || F[j].tipo[k] == D_TELA;
        int b = a == AD_DUPLA ? ad_oposto_fila(j, k) : AD_NADA;
        int viz[2];
        moldura_fila(j, k, viz);
        for (int q = 0; q < 4; q++) {
            int x = q == 0 ? a : q == 1 ? b : viz[q - 2];
            if (x != AD_MIRA) continue;
            int lc = F[j].lado[k];
            age_lado = q == 0 ? lc : q == 1 ? ad_oposto(pc->tipo, lc) : q == 2 ? lc - 1 : lc + 1;
            for (int c = 0; c < (carimbo ? 2 : 1); c++) {
                age_modo = (q == 1 ? EVM_DUPLA : q >= 2 ? EVM_MOLDURA : 0) | (c ? EVM_CARIMBO : 0);
                age_vez = q * 2 + c;
                bool deu = ad_age(d, j, k, k, AD_MIRA, gera, false);
                mira_feita[j][k] |= (uint8_t)(1 << age_vez);
                if (deu) mira_deu[j][k] |= (uint8_t)(1 << age_vez);
            }
        }
    }
    age_modo = 0;
    na_fase_mira = false;
}
static void adesivos_de(desfecho_t *d, int j, bool gera)
{
    // As Ratoeiras que desarmaram ja contam para a Purpurina aqui; a de cada
    // dado conta uma vez so (rato_bits), e a que nao pegou ninguem tambem
    // agiu: anulada, ela paga o queijo de todo jeito.
    int agiram = d->ratoeira[j];
    int fonte[N_FILA * AD_LADOS], qual[N_FILA * AD_LADOS], n_fonte = 0;   // o que o Holografico copia: o dado e o adesivo
    for (int k = 0; k < F[j].lancados && k < N_FILA; k++) {
        const peca_t *pc = peca_fila(j, k);
        if (!pc || !pc->selo) continue;
        d->selo_rompe[j] |= (uint8_t)(1 << k);
        if (d->est[j][k] != V_VALIDO) continue;
        d->semente[j] += SELO_PONTOS;
        agiram++;
        evento_t *e = evento(gera, EV_ADESIVO, j, k, j, k, SELO_PONTOS, "Selo: o lacre se rompe, +%d", SELO_PONTOS);
        ad_marca(e, AD_SELO, false, 0);
    }
    for (int k = 0; k < F[j].lancados && k < N_FILA; k++) {
        int a = ad_fila(j, k);
        if (!a || d->est[j][k] == V_ROUBADO) continue;
        const peca_t *pc = peca_fila(j, k);      // (com adesivo, ha peca)
        bool carimbo = carimbado(d, j, k) || F[j].tipo[k] == D_TELA, duplo = false, carimbou = false;   // a Tela: duas vezes
        int b = a == AD_DUPLA ? ad_oposto_fila(j, k) : AD_NADA;
        int viz[2];                              // a Moldura: os dos lados vizinhos
        moldura_fila(j, k, viz);
        corrente_antes = agiram;
        for (int q = 0; q < 4; q++) {            // o de cima, pela Dupla Face o de baixo, pela Moldura os vizinhos
            int x = q == 0 ? a : q == 1 ? b : viz[q - 2];
            if (!x) continue;
            int lc = F[j].lado[k];
            age_lado = q == 0 ? lc : q == 1 ? ad_oposto(pc->tipo, lc) : q == 2 ? lc - 1 : lc + 1;
            for (int c = 0; c < (carimbo ? 2 : 1); c++) {   // e carimbado, outra vez
                age_modo = (q == 1 ? EVM_DUPLA : q >= 2 ? EVM_MOLDURA : 0) | (c ? EVM_CARIMBO : 0);
                age_vez = q * 2 + c;
                bool agiu = age_um(d, j, k, x, gera, c == 0, fonte, qual, &n_fonte, &agiram);
                duplo |= (agiu || (q >= 2 && x == AD_REMENDO)) && q;   // (o Remendo vizinho da Moldura agiu no pouso)
                carimbou |= agiu && c;
            }
        }
        age_modo = 0;
        agiram += duplo + carimbou;              // a Dupla Face e o Carimbo de antes, quando fizeram agir
        // O Porta-Retrato valendo: o adesivo do lado dele age tambem no dado de
        // antes, se ele valer, como se fosse dele.
        if (TIPO[tipo_de(j, k)].efeito == EF_RETRATO && d->est[j][k] == V_VALIDO && k > 0
            && d->est[j][k - 1] == V_VALIDO && copia_pode(a)) {
            age_modo = EVM_RETRATO;
            corrente_copia = corrente_pagou;     // a Corrente dele acabou de pagar
            if (ad_age(d, j, k - 1, k, a, gera, true)) agiram++;
            age_modo = 0;
        }
    }
    // O Patinho Feio dos outros lados do dado: caiu em outro lado, +2.
    for (int k = 0; k < F[j].lancados && k < N_FILA; k++) {
        const peca_t *pc = peca_fila(j, k);
        if (!pc || d->est[j][k] == V_ROUBADO) continue;
        int n = ad_conta(pc, AD_PATINHO) - (ad_fila(j, k) == AD_PATINHO);
        for (int i = 0; i < n && n_fonte < N_FILA * AD_LADOS; i++)
            if (ad_age(d, j, k, -1, AD_PATINHO, gera, false)) { agiram++; fonte[n_fonte] = k; qual[n_fonte++] = AD_PATINHO; }
    }
    // O Papagaio valendo: o ultimo adesivo seu que agiu na rodada age de novo nele.
    for (int k = 0; k < F[j].lancados && k < N_FILA && n_fonte; k++) {
        if (TIPO[tipo_de(j, k)].efeito != EF_PAPAGAIO || d->est[j][k] != V_VALIDO) continue;
        int ul = n_fonte - 1;
        if (!copia_pode(qual[ul])) continue;
        age_modo = EVM_PAPAGAIO;
        corrente_copia = corrente_elos[ul];
        if (ad_age(d, j, k, fonte[ul], qual[ul], gera, true)) agiram++;
        age_modo = 0;
    }
    int holo[N_FILA], n_holo = 0;
    for (int k = 0; k < F[j].lancados && k < N_FILA; k++) {
        if (!ad_fila_tem(j, k, AD_HOLOGRAFICO) || d->est[j][k] == V_ROUBADO) continue;
        bool carimbo = carimbado(d, j, k) || F[j].tipo[k] == D_TELA, algum = false;   // a Tela: duas vezes
        int md = ad_fila(j, k) == AD_HOLOGRAFICO ? 0 : EVM_DUPLA;
        holo[n_holo++] = k;
        for (int c = 0; c < (carimbo ? 2 : 1); c++) {
            age_modo = md | (c ? EVM_CARIMBO : 0);
            bool esta = false;
            for (int f = 0; f < n_fonte; f++) {
                corrente_copia = corrente_elos[f];
                esta |= ad_age(d, j, k, fonte[f], qual[f], gera, true);
            }
            if (d->bilhete[j] && d->est[j][k] == V_VALIDO) {     // o Bilhete, copiado no fim de tudo
                if (c) d->bil_holo_c[j][k]++;    // carimbada: a copia sobe so um degrau
                else d->bil_holo[j][k]++;        // uma passada a mais: no fim, uma copia por Bilhete que valeu
                esta = true;
            }
            if (esta && c) agiram++;             // o Carimbo de antes
            algum |= esta;
        }
        age_modo = 0;
        if (algum) agiram += 1 + (md != 0);      // ele, e a Dupla Face que o fez agir
    }
    int purp[2 * N_FILA], n_purp = 0, n_purp_ad = 0;
    uint8_t purp_md[2 * N_FILA];
    for (int k = 0; k < F[j].lancados && k < N_FILA; k++) {
        if (!ad_fila_tem(j, k, AD_PURPURINA) || d->est[j][k] != V_VALIDO) continue;
        int md = ad_fila(j, k) == AD_PURPURINA ? 0 : EVM_DUPLA;
        purp_md[n_purp] = (uint8_t)md; purp[n_purp++] = k; n_purp_ad += 1 + (md != 0);
        if (carimbado(d, j, k) || F[j].tipo[k] == D_TELA) {     // carimbada (ou na Tela): outra vez
            purp_md[n_purp] = (uint8_t)(md | EVM_CARIMBO); purp[n_purp++] = k; n_purp_ad++;
        }
    }
    int cada = PURPURINA_CADA * (agiram + n_purp_ad);
    d->ad_agiram[j] = (uint8_t)(agiram + n_purp_ad > 250 ? 250 : agiram + n_purp_ad);
    for (int i = 0; i < n_purp; i++) {
        d->semente[j] += cada;
        const char *pre = ad_prefixo(d, purp_md[i], false, j, purp[i]);
        evento_t *e = evento(gera, EV_ADESIVO, j, purp[i], j, purp[i], cada, "%sPurpurina: %d adesivo%s, +%d", pre,
                             agiram + n_purp_ad, agiram + n_purp_ad > 1 ? "s" : "", cada);
        ad_marca(e, AD_PURPURINA, false, purp_md[i]);
    }
    for (int h = 0; h < n_holo && n_purp; h++) {       // o Holografico valendo copia a Purpurina tambem
        if (d->est[j][holo[h]] != V_VALIDO) continue;
        for (int i = 0; i < n_purp; i++) {
            d->semente[j] += cada;
            evento_t *e = evento(gera, EV_ADESIVO, j, holo[h], j, holo[h], cada, "Holográfico, como Purpurina: +%d", cada);
            ad_marca(e, AD_PURPURINA, true, 0);
        }
    }
}

// O Bilhete Premiado (adesivos_de anotou os que valeram), no fim de tudo: o
// bonus dos dados validos de j vale em dobro - o que os poderes e amuletos
// somaram em cada dado e os pontos a parte (a semente: os dos adesivos e dos
// poderes que pontuam por fora). O numero que cada dado tirou, nao. Como os
// multiplicadores, os Bilhetes se somam pelo que passa de x1: cada um (e a
// segunda vez do carimbado, e cada copia do Holografico) soma de novo o bonus
// de antes do primeiro Bilhete. Dois dao x3, nao x4.
typedef struct { int b[N_FILA], sem, vezes; } bilhete_base_t;
static void dobra_bonus(desfecho_t *d, int j, int k, bool gera, bool copia, bool carimbo, bilhete_base_t *bb)
{
    int8_t por[N_FILA] = { 0 };
    uint8_t m = 0;
    int extra = 0;
    for (int i = 0; i < F[j].lancados && i < N_FILA; i++) {
        if (d->est[j][i] != V_VALIDO) continue;
        int b = bb->b[i];
        if (b <= 0) continue;
        if (d->bonus[j][i] + b > 127) b = 127 - d->bonus[j][i];
        d->bonus[j][i] = (int8_t)(d->bonus[j][i] + b);
        por[i] = (int8_t)b;
        m |= (uint8_t)(1 << i);
        extra += b * (d->mult[j][i] > 0 ? d->mult[j][i] : 1);
    }
    int sem = bb->sem;
    d->semente[j] += sem;
    extra += sem;
    if (extra) bb->vezes++;
    char nome[48];                               // curto: o aviso cabe na mesa
    snprintf(nome, sizeof nome, "%s%s", ad_prefixo(d, carimbo ? EVM_CARIMBO : 0, copia, j, k),
             copia || carimbo ? "Bilhete" : "Bilhete Premiado");
    evento_t *e = !extra ? evento(gera, EV_ADESIVO, j, k, j, k, sem, "%s: nenhum bônus para dobrar", nome)
                : bb->vezes > 1 ? evento(gera, EV_ADESIVO, j, k, j, k, sem, "%s: bônus em dobro, +%d (fica x%d)", nome, extra, bb->vezes + 1)
                : evento(gera, EV_ADESIVO, j, k, j, k, sem, "%s: bônus em dobro, +%d", nome, extra);
    ad_marca(e, AD_BILHETE, copia, carimbo ? EVM_CARIMBO : 0);
    if (e) { e->mascara = m; memcpy(e->por_dado, por, N_FILA); }
}

// So os Bilhetes cujo dado terminou valendo: a Mira (ou a segunda passada da
// Saideira) pode ter anulado o dado depois de ele ser anotado.
static void bilhete_de(desfecho_t *d, int j, bool gera)
{
    bilhete_base_t bb = { .vezes = 0 };          // o bonus de antes do primeiro Bilhete: cada um soma ele de novo
    for (int i = 0; i < F[j].lancados && i < N_FILA; i++)
        if (d->est[j][i] == V_VALIDO) bb.b[i] = F[j].bonus[i] + d->bonus[j][i];
    bb.sem = d->semente[j] > 0 ? d->semente[j] : 0;
    uint8_t vale = 0;
    for (int k = 0; k < F[j].lancados && k < N_FILA; k++)
        if (d->bilhete[j] >> k & 1 && d->est[j][k] == V_VALIDO) {
            vale |= (uint8_t)(1 << k);
            dobra_bonus(d, j, k, gera, false, false, &bb);
            if (d->bil_carimbo[j] >> k & 1) dobra_bonus(d, j, k, gera, false, true, &bb);
        }
    int n = 0;                                   // os Bilhetes que o Holografico copia
    for (int k = 0; k < N_FILA; k++) n += vale >> k & 1;
    for (int k = 0; k < F[j].lancados && k < N_FILA; k++) {
        if (d->est[j][k] != V_VALIDO) continue;  // o Holografico tambem precisa terminar valendo
        for (int c = 0; c < d->bil_holo[j][k] * n; c++) dobra_bonus(d, j, k, gera, true, false, &bb);
        for (int c = 0; c < d->bil_holo_c[j][k] * n; c++) dobra_bonus(d, j, k, gera, true, true, &bb);
    }
}

