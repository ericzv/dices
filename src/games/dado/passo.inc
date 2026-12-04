// ===========================================================================
// Passo de tempo
// ===========================================================================
// Telas de menu, fora de qualquer partida: nelas a velocidade nao muda nada.
static bool menu_sem_partida(void)
{
    return fase == F_ABERTURA || fase == F_CATALOGO || fase == F_TUTORIAL || fase == F_ONLINE
        || fase == F_PERFIS || fase == F_PCRIA || fase == F_RDIFIC || fase == F_HIST || fase == F_ESTILO
        || fase == F_RBOLSAS || fase == F_DOIS;
}

static void menu_passo(float dt);        // as fichas do menu (menus.inc)
static float fim_letreiro_t(void);       // desafio/desenho.inc: quando o DERROTA acaba de assentar
static void foto_clique(float antes, float agora);
static void poeira_passo(float dt);       // o pouso: a poeira e o achatado (mesa.inc)
static bool som_passo(float dt_real);     // o painel do som e a trilha na cadeia (painel_som.inc)
static bool ctrl_passo(float dt_real);    // o quadro dos controles (painel_controles.inc)
static void tempo_passo(float dt_real);   // o tempo de jogo de cada perfil (desafio/perfis.inc)

void dado_passo(float dt)
{
    float dt_real = dt;                  // baloes e avisos: no tempo de quem le
    t_relogio = fmodf(t_relogio + dt_real, 1000.0f);
    tempo_passo(dt_real);
    if (t_trans >= 0) t_trans += dt_real;            // a transicao entre telas (quadro.inc)
    t_detalhe += dt_real;
    bool som_espera = som_passo(dt_real);
    som_espera |= ctrl_passo(dt_real);
    if (t_aperto > 0) t_aperto -= dt_real;
    if (t_devolve >= 0 && (t_devolve += dt) > DEVOLVE_T + 0.07f * N_FILA) t_devolve = -1;
    float vel = modo != M_ONLINE && !menu_sem_partida() ? VEL_FATOR[velocidade] : 1;
    if (fase == F_CREDITOS) vel = 1;     // os creditos sobem no tempo de quem le, em qualquer velocidade
    dt *= vel;
    if (bolsa_pop >= 0) {                // o pop-up da bolsa: fora do online, a partida espera
        t_bolsa_pop += dt_real;
        if (modo != M_ONLINE) dt = 0;
    }
    if (som_espera && modo != M_ONLINE) dt = 0;   // e o painel do som (e o dos controles) tambem
    if (fase == F_EFEITOS) dt *= ritmo_efeitos(vel);   // a cadeia do fim da rodada acelera
    if (t_aviso_vel > 0) t_aviso_vel -= dt_real;
    if (t_aviso_universo > 0) t_aviso_universo -= dt_real;
    if (t_aviso_grudado > 0) t_aviso_grudado -= dt_real;
    if (t_aviso_tremor > 0) t_aviso_tremor -= dt_real;
    if (t_aviso_letra > 0) t_aviso_letra -= dt_real;
    if (t_aviso_salvo > 0) t_aviso_salvo -= dt_real;
    if (t_aviso_adesivo > 0) t_aviso_adesivo -= dt_real;
    if (t_px_pulso >= 0 && (t_px_pulso += dt_real) > PX_PULSO_T) t_px_pulso = -1;
    bool cena_chefe = t_virada > 0 || t_entrada > 0;   // (a cena do chefe na frente da mesa: os avisos dela esperam)
    if (t_aviso_rodada > 0 && !cena_chefe) t_aviso_rodada -= dt_real;
    if (t_aviso_entrada > 0 && !cena_chefe) t_aviso_entrada -= dt_real;
    if (t_sua_vez > 0 && !cena_chefe) t_sua_vez -= dt_real;
    if (fase == F_FIM) {
        // O fim de uma partida perdida (ou empatada) da run: quando a ultima
        // letra do letreiro assenta, a mesa treme (desafio/desenho.inc).
        float antes = t_fim_partida;
        t_fim_partida += dt_real;
        if (modo == M_DESAFIO && venc_partida != 0 && antes < fim_letreiro_t() && t_fim_partida >= fim_letreiro_t()) treme(2, 0.22f);
    }
    for (int j = 0; j < 2; j++) if (t_humor_pisca[j] > 0) t_humor_pisca[j] -= dt_real;
    if (t_fantasma > 0) t_fantasma -= dt_real;
    {
        bool motor = false;                      // o motor do elevador: liga quando o ponteiro sai, para na chegada (ou ao pular)
        if (t_elev > 0) {
            int d = elev_d;
            float antes = elev_dur(d) - t_elev;
            t_elev -= dt_real;
            float agora = elev_dur(d) - t_elev;
            if (antes < ELEV_BOTAO && agora >= ELEV_BOTAO) som_toca(SOM_TIQUE);                    // o botao do andar
            if (agora < elev_chega(d) && (int)elev_ponteiro(agora, d) > (int)elev_ponteiro(antes, d)) som_toca(SOM_CONTA);   // um andar passando
            if (antes < elev_chega(d) && agora >= elev_chega(d)) som_toca(SOM_ELEVADOR);          // o freio e o sino da chegada
            motor = d > 0 && t_elev > 0 && agora >= ELEV_SOBE && agora < elev_chega(d);
        }
        if (motor != elev_motor) { elev_motor = motor; som_motor(motor); }
    }
    if (t_virada > 0) { t_virada -= dt_real; return; }   // o anuncio da virada para a mesa
    if (t_entrada > 0) {                 // e a entrada do oponente (a apresentacao do chefe), depois da troca de tela
        if (t_trans < 0 || t_trans > 1) t_entrada -= dt_real;   // (a troca de tela so anda com o desenho: nunca prende)
        return;
    }
    if (t_misterio > 0) {                // o Dado Misterioso: a pedra se parte, depois a mesa para
        float antes = t_misterio;
        t_misterio += dt_real;
        if (antes <= MIST_ESPERA && t_misterio > MIST_ESPERA) som_toca(SOM_PREMIO);
        if (t_misterio > MIST_MAX) t_misterio = 0;
        else if (t_misterio > MIST_ESPERA) return;
    }
    if (golpe_passo(dt_real)) return;    // o golpe: a mesa parada por um instante
    if (ev_espera) {                     // e so depois dele entra o efeito seguinte
        ev_espera = false;
        if (fase == F_EFEITOS) proximo_evento();
    }
    float t_antes = t_fase;
    t_fase += dt;
    if (fase == F_RFIM) foto_clique(t_antes, t_fase);   // a foto da run campea (desafio/desenho.inc)
    mola_passo(dt_real);
    hora_passo(dt, dt_real);
    vez_luz_passo(dt_real);
    placar_passo(dt, dt_real);
    des_contadores_passo(dt, dt_real);
    bolsas_passo(dt_real);
    if (t_anuncio > 0) t_anuncio -= dt;
    for (int j = 0; j < 2; j++)                       // a etiqueta do lance fica enquanto a aposta durar
        if (t_lance[j] > 0 && !(fase == F_APOSTA && t_lance[j] <= LANCE_FICA)) t_lance[j] -= dt_real;
    flutua_passo(dt);
    poeira_passo(dt);
    evento_no_meio(t_antes, t_fase);
    tiro_passo(dt);
    cosmo_passo(dt);
    pouso_passo(dt);                     // o Infectado, o Barro, a Massinha e o Chiclete agindo no pouso
    passo_slot(dt);
    for (int a = 0; a < A_N; a++) if (am_brilho[a] > 0) am_brilho[a] -= dt;
    if (t_fala > 0) {
        t_fala -= dt_real;
        // (o balao nao fecha no meio de um momento grande: a hora da verdade,
        // o holofote do dado muito bom, o golpe - espera acabar)
        if (t_fala < 0.2f && !fala_e_curta && (t_hora > 0 || t_vinheta >= 0 || t_congela > 0)) t_fala = 0.2f;
    }
    if (fala_dita < 60) fala_dita += dt_real;
    if (t_reacao > 0) t_reacao -= dt_real;
    if (t_curta > 0) t_curta -= dt_real;
    ia_passo(dt);
    rede_passo();
    if (t_sair >= 0 && (t_sair += dt_real) > 2.5f) t_sair = -1;
    if (vence_j >= 0) t_vence += dt_real;
    switch (fase) {
    case F_ABERTURA:
        if (!abertura_pronta) {
            if (fisica(dt) && t_fase > 0.4f) {
                abertura_pronta = true;
                t_fase = 0;
                som_toca(SOM_ABERTURA);
            }
        } else {
            // O crupie afasta os dados para os lados do titulo e abre a mesa as fichas.
            static const float ALVO[2][2] = { { 86, 88 }, { 554, 88 } };
            menu_passo(dt_real);
            float a = dt * 5 > 1 ? 1 : dt * 5;
            if (sacode > 0) sacode -= dt / 0.85f;
            if (sacode < 0) sacode = 0;
            for (int i = 0; i < n_voo && i < 2; i++) {
                voo[i].x += (ALVO[i][0] - voo[i].x) * a;
                voo[i].y += (ALVO[i][1] - voo[i].y) * a;
                voo[i].giro *= 1 - a;
            }
        }
        break;
    case F_CATALOGO:
        break;
    case F_PREMIO:
        if (premio_colando()) cola_passo(dt_real);   // o adesivo ganho descendo no lado
        if (t_tira > 0) {
            t_tira += dt;
            if (t_tira > 0.7f) {
                tira_da_bolsa(vez, tira_i);
                J[vez].n_mao = 0;
                t_tira = 0;
                removendo = false;
                nova_rodada();
            }
        }
        break;
    case F_ROLANDO: {
        // O ultimo dado da sequencia rola devagar: e nele que a rodada se
        // decide. Na vez da IA, os outros andam mais rapido. Na hora da
        // verdade, sai quase parado no ar e rola mais devagar ainda.
        bool ia = (cpu >> voo[0].dono & 1) != 0;
        bool ultimo = voo[0].slot == F[voo[0].dono].n - 1;
        float lento = ultimo ? 0.42f : (ia ? 1.0f : 0.62f);
        if (hora) lento = 0.40f * fminf(1, 0.5f + t_fase / 0.4f);
        bool parou = fisica(dt * lento);
        if (parou) som_rufo(false);          // deitou: o som do dado rolando para ali (nao so quando ele vai para a fila)
        ad_pousou();                         // pousou no Chumbo (o baque) ou no Remendo
        pouso_novos_passo(&voo[0]);          // as bonecas da Matrioska saindo
        if (t_fase >= CASCA_VOA) casca_pisa(&voo[0]);   // a casca do oponente chegou nele: escorrega
        if (parou && t_fase > (ia && !ultimo ? 0.25f : 0.5f) && pouso_pronto(&voo[0])) {
            if (ad_etapa_passo(dt)) break;       // o adesivo age no pouso (Avesso, Reflexivo)
            if (hora) som_rufo(false);           // o som segura: silencio ate o veredito
            for (int i = 0; i < n_voo; i++) { voo[i].ox = voo[i].x; voo[i].oy = voo[i].y; }
            casca_pisa(&voo[0]);
            t_fase = 0;
            fase = F_ARRUMA;
        }
        break;
    }
    case F_ARRUMA: {
        bool ia_arr = (cpu >> voo[0].dono & 1) && voo[0].slot != F[voo[0].dono].n - 1;
        float jt = junta_t();                    // o Sorte/Reves se junta antes de ir
        if (jt && t_fase >= jt && t_fase - dt < jt) som_toca(SOM_BATE_DADO);
        float t = (t_fase - jt) / (ia_arr ? 0.28f : 0.45f);
        if (t < 0) t = 0;
        if (t > 1) t = 1;
        float e = t * t * (3 - 2 * t);
        voo_t *v = &voo[0];
        v->x = v->ox + (SLOT_X(v->slot) - v->ox) * e;
        v->y = v->oy + (zona(v->dono) - v->oy) * e;
        v->giro *= (1 - e);
        if (t >= 1) {
            int j = v->dono, k = v->slot;
            F[j].lancados = k + 1;
            n_voo = 0;
            som_rufo(false);
            am_disparou = 0;
            pousa(j, k, rola);
            adesivos_pousou(j, k);                // o Infectado, o Barro, a Massinha e o Chiclete agem na hora, mesmo se alguem correr
            veredito_incerto(j);                  // anulado que o Oculto ainda pode levantar: "?" e nao o X
            vinheta_pouso(j, k);                  // o dado muito bom: o holofote (hora.inc)
            // O Acumulador que pousou valendo guarda +1 para as proximas vezes.
            if (F[j].tipo[k] == D_ACUMULADOR && F[j].est[k] == V_VALIDO && F[j].idx[k] >= 0
                && F[j].idx[k] < J[j].n_col && J[j].col[F[j].idx[k]].fixo < ACUM_MAX)
                J[j].col[F[j].idx[k]].fixo++;
            for (int a = 0; a < A_N; a++) if (am_disparou >> a & 1) am_acende(a);
            reg_lance(j, k);                      // o registro das partidas (registro.inc)
            cq_pousou();                          // os "tire" da sua sequencia: a conquista na hora
            // A Ventania tem o som dela quando rola o primeiro dado.
            if (sequencia_nao_ve(j, k) && !digital_bugado(j, k)) som_toca(som_adesivo(AD_TRANSPARENTE));   // o Transparente: a sequencia nao o ve
            // O Revolver com a sexta bala dispara ao pousar, valendo ou nao.
            if (F[j].tipo[k] == D_REVOLVER && revolver_dispara(F[j].fixo[k])) dispara_revolver(j, k);
            cosmo_pousa(j, k);                    // o Universo pousando: o Big Bang
            if (k > 0 && F[j].tipo[k] == D_VENTANIA) som_toca(SOM_VENTO);
            else if (vidro_quebra(j, k)) {
                som_toca(SOM_VIDRO);
                solta_cacos(SLOT_X(k), zona(j));
            } else if (ver_tipo == 0 || ver_tipo == 5) {   // valendo (ou esperando o Oculto): uma nota acima a cada posicao
                static const int SOM_POS[N_FILA] = { SOM_VALIDO, SOM_VALIDO2, SOM_VALIDO3, SOM_VALIDO4, SOM_VALIDO4 };
                som_toca(SOM_POS[k < N_FILA ? k : N_FILA - 1]);
                px_pulsa(SLOT_X(k), zona(j));          // o modo Pixel: a luz pulsa embaixo dele
            } else som_toca(SOM_ANULA);
            if (F[j].tipo[k] == D_DIGITAL) som_toca(SOM_AD_ELETRONICO);       // o visor liga
            else if (F[j].tipo[k] == D_RELOGIO) som_toca_tom(SOM_CARREGA, 5); // o tique do relogio
            if (j == 0 && ver_tipo == 1) fala_evento(FA_CAI);
            flutua_pouso(j, k);
            reage_lance(j, k);
            rival_lance(j, k);
            t_fase = 0;
            fase = F_VEREDITO;
            if (ja_vence(j)) {                     // passou do alvo: o placar acende e a vez acaba
                vence_j = j;
                t_vence = 0;
                som_toca_tom(SOM_VALIDO4, 5);
            }
        }
        break;
    }
    case F_VEREDITO:
        // Na vez da IA o veredito passa mais rapido (menos no ultimo dado).
        bool ia_v = (cpu >> vez & 1) && F[vez].lancados < F[vez].n;
        if (t_fase > (ver_tipo == 0 ? (ia_v ? 0.35f : 0.6f) : (ia_v ? 0.8f : 1.3f)) + (hora ? 0.35f : 0)
                     + (vence_j == vez ? 0.5f : 0) && !cosmo_segura() && !n_pouso
            && t_vinheta < 0) {                   // (o holofote do dado muito bom: a luz volta antes)
            if (F[vez].lancados >= F[vez].n || vence_j == vez) termina_turno();
            else { cursor = 0; fase = F_JOGA; }
        }
        break;
    case F_EFEITOS:
        if (t_respiro >= 0) {                      // o respiro: o resultado deste fica a vista, e so entao o seguinte
            if ((t_respiro += dt_real) > EV_RESPIRO) proximo_evento();
            break;
        }
        if (t_fase > duracao_evento(ev_i)) {
            aplica_evento(ev_i);
            golpe_evento(&ev[ev_i]);
            if (t_congela > 0) ev_espera = true;   // a mesa para mostrando este; o seguinte espera
            else t_respiro = 0;
        }
        break;
    default:
        break;
    }
}
