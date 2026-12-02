// ===========================================================================
// Estado
// ===========================================================================
// Uma peca da bolsa: o tipo, e para o Quebrado o numero gravado nele. No
// Desafiante, os adesivos (adesivos.inc): um por lado (ad[0] e o lado 1), o
// que o Fermento dela ja cresceu e duas marcas: o lacre do Selo (o proximo
// lance dela, valendo, pontua mais) e o Velcro (ela volta para a mao na
// rodada seguinte). A run salva de antes, com os adesivos em meio byte
// (peca13_t), abre convertida (des_carrega). A capa: o Impermeavel ja agiu
// nesta partida (no bit de cima do Fermento, que nunca passa de 20).
#define AD_LADOS 20
// chiclete: o dado grudou (o Chiclete) e abre a proxima sequencia (o bit era o de cima das
// figurinhas, sempre 0 na run salva: elas so valem dentro da partida).
typedef struct { uint8_t tipo, fixo; uint8_t ad[AD_LADOS]; uint8_t fermento : 7, capa : 1; uint8_t selo : 1, velcro : 1, figurinha : 5, chiclete : 1; } peca_t;
typedef struct { uint8_t tipo, fixo; uint8_t ad[AD_LADOS / 2]; uint8_t fermento : 7, selo : 1; } peca13_t;
_Static_assert(sizeof(peca_t) == 4 + AD_LADOS && sizeof(peca13_t) == 13, "a peca vai assim para a run salva");

// Cada dado do jogador esta num de tres lugares.
enum { NA_BOLSA, NA_MAO, FORA, COMIDO };    // COMIDO: a Autofagia o comeu; volta na proxima partida

typedef struct {
    const char *nome;
    uint16_t cor;
    int fichas;
    peca_t col[MAX_COL];         // todos os dados que ele tem
    uint8_t onde[MAX_COL];
    int n_col;
    int8_t mao[MAO];             // a mao desta rodada: indices em col
    int n_mao;
    bool embaralhou;             // a bolsa esvaziou e tudo voltou nesta compra
    int perdidas;                // rodadas que ele perdeu nesta partida (Rancor)
    bool perdeu_ultima;          // e se perdeu a ultima (Desforra, Azarao, a Revanche do Rival)
    uint8_t pavio[MAX_COL];      // a Dinamite: o que o pavio de cada dado guardou nesta partida
    uint8_t de_copia[MAX_COL];   // era copia de um Jingle Bell e mudou de forma (o Fragil, a Medusa): some no fim da partida, como ela
} jogador_t;

enum { V_ESPERA, V_VALIDO, V_ANULADO, V_ROUBADO };

#define IDX_SAIU (-2)            // idx do dado que saiu da bolsa no fim da rodada (-1: a carta do Coringa, que nao e da bolsa)
typedef struct {
    int8_t  idx[N_FILA];         // posicoes em col, na ordem escolhida
    uint8_t tipo[N_FILA], fixo[N_FILA];
    int     n;
    int     lancados;
    int     cru[N_FILA];
    int     valor[N_FILA];
    uint8_t lado[N_FILA];        // o lado que ficou para cima (o dos adesivos); 0: nenhum
    uint8_t est[N_FILA];
    uint8_t dobra[N_FILA];       // so para a etiqueta: o x2 vale no fim
    int8_t  bonus[N_FILA];
    bool    quebra[N_FILA];
    bool    cinza[N_FILA];           // queimado pela Ficha de Fogo
    uint8_t descarte[N_FILA];        // Viciado: o menor dos dois lances
    bool    espera[N_FILA];          // Espelho que so vira no fim (o rival nao tinha jogado)
    bool    ancora[N_FILA];          // preso pela Ancora de antes: nao cai nem e roubado
    bool    grudado;                 // o primeiro veio grudado pelo Chiclete: ja na mesa, sem rolar
    uint8_t chiclete;                // o dado que grudou nesta rodada pelo Chiclete, no pouso (a posicao + 1; 0: nenhum)
    bool    calibre[N_FILA];         // o Calibre de antes somou 1 no que ele tirou
    bool    bomba[N_FILA];           // o Papel Bomba explodiu: o numero e a soma de dois lances
    int8_t  bomba1[N_FILA];          // e o primeiro deles
    bool    copiou[N_FILA];          // o Papel Carbono copiou o ultimo valido
    bool    carta;                   // Coringa: o 4o e a carta em suspensao ("?"), que so vira depois do seu turno
    bool    escondido[N_FILA];       // Oculto lancado: o numero so aparece no fim da rodada
    uint8_t fruta[N_FILA];           // Panetone: as frutas desta fatia (+0 a +3)
    uint8_t presente[N_FILA];        // saiu de um Presente desembrulhado no lance (2: e fica de vez)
    bool    faixa[N_FILA];           // o ciclo cosmico tirou a faixa de cima: o bonus (e o Buraco Negro engole os vizinhos)
    bool    curinga[N_FILA];         // Ficha Coringa lancada: fica com o "?", fora da sequencia, ate virar no fim
    bool    curinga_nada[N_FILA];    // e a que virou sem nenhum dado valido do oponente para copiar: anulada
    bool    espelho_nada[N_FILA];    // o Espelho que nem no fim achou o que copiar: anulado
    bool    gira[N_FILA];            // Carrossel lancado: gira fora da sequencia ate parar no fim (nos validos da mesa)
    uint32_t abalo[N_FILA];          // Terremoto: a semente do lance de novo que o tremor da no fim
    uint8_t guarda[N_FILA];          // a Sentinela caiu protegendo este dado (a posicao + 1; 0: nenhum)
    uint8_t ferradura;               // a queda que a Ferradura segurou nesta rodada: o dado que caiu (a posicao + 1; 0: nenhuma)
    uint16_t bonecas[N_FILA];        // a Matrioska: as bonecas que abriu (BONECAS_N, BONECA_V)
    char    tag[N_FILA][14];         // a ultima etiqueta do dado (fila.inc, poe_tag)
    char    tag_num[N_FILA][14];     // a ultima que diz o numero ("=5", "4+5")
    char    tag_mais[N_FILA][14];    // a ultima dos pontos a mais dele ("+6", "+4")
    int     pontos;
    int     total;
} fila_t;

// As bonecas que a Matrioska abriu: quantas (0 a 3) e o que cada uma tirou (o
// d6, o d4 e o d2), empacotadas em 2 + 3 + 3 + 2 bits.
#define BONECAS_N(b)    ((b) & 3)
#define BONECA_V(b, i)  ((i) == 0 ? ((b) >> 2) & 7 : (i) == 1 ? ((b) >> 5) & 7 : ((b) >> 8) & 3)
typedef struct {
    float x, y, vx, vy, giro, spin;
    float ox, oy;
    uint8_t dono, slot, tipo;
    int valor, face;
    float t_face, pouso;
    float t_assenta;                 // desde que assentou no feltro (0: ainda no ar): a poeira, o numero
    bool parado;
    bool fantasma;                   // o segundo lance do Viciado, que e descartado
    uint8_t casca;                   // escorregou na Casca do oponente (1: rolou duas vezes; 2: a bolha segurou;
                                     // 3: o Post-it dele e a casca se anularam)
    bool casca_caiu;                 // e ele ja pisou nela: em (casca_x, casca_y), e ela saiu deslizando para
    float casca_x, casca_y;          // (casca_vx, casca_vy), para tras dele
    float casca_vx, casca_vy;
    uint8_t lado;                    // o lado que fica para cima (os adesivos)
    int8_t etapa;                    // adesivo agindo no pouso: 1 o Avesso (ou a Nota Dez) vira; 2 o Reflexivo
                                     // (ou o Papel Bomba) rola de novo; 3 o Papel Carbono copia; 5 o Piao
                                     // gira (a Gelatina quica) de novo
    bool virou;                      // o Avesso ja virou
    bool reflete;                    // depois (ou sem) o Avesso, o Reflexivo
    uint8_t ad_vira, ad_rola;        // quem vira (Avesso, Nota Dez) e quem rola de novo (Reflexivo, Papel Bomba)
    bool copia;                      // e no fim o Papel Carbono copia: o numero vira valor_c
    int valor_c;
    bool chumbou;                    // ja deu o baque do Chumbo
    float t_etapa;
    int valor_v; uint8_t lado_v;     // depois de virar do avesso
    int valor2, menor2; uint8_t lado2;   // o segundo lance, do Reflexivo
    float hesita, giro_h;            // hora da verdade: quanto ainda hesita na quina, e o angulo dela
    uint8_t giros;                   // o Piao: quantas vezes girou de novo (o rastro em espiral no pouso)
    // O Piao e a Gelatina rolando de novo (etapa 5): os lances que ainda vem
    // (rr_v, rr_l; rr_i ja mostrados) e a etapa dos adesivos do ultimo.
    uint8_t rr_n, rr_i; int rr_v[3]; uint8_t rr_l[3]; int8_t rr_etapa;
    bool quicou;                     // a Gelatina quicou (treme mais no pouso)
    uint16_t bonecas;                // a Matrioska: as bonecas que saem dela no pouso
    uint8_t bonecas_vistas;          // e quantas ja sairam (o som de cada uma)
    uint8_t bonecas_pousadas;        // e quantas ja pousaram com o numero
    bool estilingue;                 // o Estilingue de antes atirou: este sai no maximo (a pedra vem nele)
    // O acabamento rolando: o vento da Ventania (perpendicular ao
    // lancamento), o lado da curva do Bumerangue, o ultimo lampejo; o caminho
    // andado (a Onda serpenteia por ele, o reflexo corre com ele e o Piao
    // so cai depois de um tanto) e a ultima direcao em que rolava (o rastro do gelo).
    float vento_x, vento_y;
    int8_t curva;
    float t_lampejo;
    float andou, dir_x, dir_y;
    float girou;                     // o quanto o Bumerangue ja virou
    float t_voa;                     // o tempo do lance na fisica (a rajada e o guizo: o mesmo em todo lance, lento ou nao)
    uint8_t assina_som;              // o que a assinatura ja fez neste lance (1: o sopro, 4: o tranco, 8: o estrondo, 16: o tremor, 32: as asas, 64: o arrasto)
    uint8_t passo_as;                // a Rena: os saltos ja dados (o casco de cada um); o Treno: as vezes que o guizo tocou
    float t_tique;                   // o Ourico e o Revolver: o ultimo estalo; a Viuva: o ultimo passo (um por vez)
    float t_bate;                    // a Gelatina: o tempo desde a ultima batida na borda (0: nenhuma)
    uint8_t eixo_bate;               // e em que borda (0: dos lados, 1: de cima ou de baixo)
    float sulco_x, sulco_y;          // a Ancora: onde deixou o ultimo ponto do sulco
} voo_t;

// Eventos do desfecho, tocados um a um.
enum { EV_ANULA, EV_ROUBA, EV_TIRA, EV_PIRATA, EV_BONUS, EV_MULT, EV_FOGO, EV_SEMENTE,
       EV_JACKPOT, EV_ESPELHO,
       EV_EXTRA,                     // bonus fixo do fim (Misericordioso, Solitario, Desafiante, Capitao)
       EV_RENASCE,                   // a Fenix volta a valer
       EV_RESSUSCITA,                // o Agnus tirou 7: os anulados dele voltam (mascara: quais)
       EV_CHEFE,                     // pontos direto no placar (virada do Barao, Crisantemo, Velorio)
       EV_CAVALO,                    // o Cavalo de Troia se abre: anula os dados de quem o atingiu
       EV_CORTA,                     // o Sabotador: o maior do rival passa a valer metade
       EV_AGIOTA,                    // o Agiota: fichas do rival para o dono, fora do pote
       EV_MEDUSA,                    // a Medusa: a fila vira pedra (Quebrados)
       EV_GARIMPO,                   // o Garimpeiro: os outros validos voltam para a bolsa
       EV_REVELA,                    // o Oculto mostra o que tirou
       EV_VAMPIRO,                   // o Vampiro: -1 em cada dado do oponente que vale
       EV_AVISO,                     // so o texto (a Saideira avisa que tudo vai de novo)
       EV_ADESIVO,                   // um adesivo do lado que ficou para cima (ad: qual)
       EV_ONDA,                      // a Onda juntou 9: vira Tsunami
       EV_CORINGA,                   // a Ficha Coringa vira o ultimo dado do oponente
       EV_TREMOR,                    // o Terremoto: o ultimo dado do oponente rola de novo
       EV_CARROSSEL,                 // o Carrossel para no numero de dados validos da mesa
       EV_COME };                    // a Autofagia come o seu menor dado (que ja pontuou): guarda o numero dele
// Mascara de amuletos: bit a, o amuleto a (sao mais de 32).
typedef uint64_t amul_t;
#define AM_BIT(a) ((amul_t)1 << (a))
#define EVM_CARIMBO 1
#define EVM_DUPLA   2
#define EVM_MOLDURA 4                    // o do lado vizinho, pela Moldura
#define EVM_PAPAGAIO 8                   // o Papagaio repetindo o ultimo adesivo que agiu
#define EVM_RETRATO 16                   // o adesivo do Porta-Retrato agindo no dado de antes
typedef struct {
    uint8_t tipo, de_j, de_k, alvo_j, alvo_k;
    int valor;
    uint8_t mascara;                 // dados da fila atingidos (BONUS, MULT, Capitao, Cavalo)
    int8_t  por_dado[N_FILA];        // bonus ou multiplicador de cada um
    amul_t  am;                      // amuletos que acendem quando ele toca
    uint8_t ad;                      // EV_ADESIVO: o adesivo
    uint8_t copia;                   // EV_ADESIVO: o Holografico copiando o 'ad' (o dado e o dele)
    uint8_t modo;                    // EV_ADESIVO: EVM_CARIMBO (o 'ad' agindo a segunda vez, carimbado
                                     // pelo dado de antes) e EVM_DUPLA (o 'ad' do lado oposto, pela Dupla Face)
    uint8_t bloqueado;               // dados do alvo (bit k: alvo_j, k) com a capa do Impermeavel: o
                                     // efeito chega, mas nao pega (nem passa para outro dado)
    int     antes;                   // EV_TREMOR: o que o dado sacudido tinha tirado
    bool    tem_seq;                 // os que refazem uma sequencia no comeco do desfecho (o Oculto, o Espelho, o
    uint8_t seq[N_FILA];             // tremor, a Ficha Coringa, o Carrossel): como ela ficou logo depois deste
    uint8_t bolsa_i;                 // EV_ADESIVO do Infectado e do Barro: o dado da bolsa que pegou (0xFF: nenhum)
    uint32_t bolsa_lados;            // e os lados dele (bit l: o lado l)
    bool    bolsa_capa;              // o Barro: o dado sorteado estava com a bolha do Impermeavel (nao sujou)
    char txt[96];                    // o aviso: cabe o prefixo da copia ("Tela em Branco » Holográfico,
                                     // como ...") com o "(fica xN)" no fim
} evento_t;
// O pior caso medido (fila de 6, Telas com Moldura, Holograficos, Selo e a
// Saideira dos dois) da 76 eventos; 192 deixa folga. Se encher, o evento se
// perde (o placar em d sai certo) e ev_perdidos conta: os testes conferem.
#define MAX_EV 192

typedef struct { uint8_t tipo, fixo, de_j, anulado; int valor; } roubado_t;   // anulado: pelo Cavalo

enum { F_ORDEM, F_APOSTA, F_ROLANDO, F_ARRUMA, F_RESULTADO, F_PREMIO, F_FIM,
       F_LOJA, F_ABERTURA, F_JOGA, F_VEREDITO, F_EFEITOS, F_CATALOGO,
       F_ONLINE, F_TUTORIAL,
       F_MAPA, F_RLOJA, F_RBOLSA, F_RFIM, F_RAMULETO,       // Modo Desafiante
       F_PERFIS, F_PCRIA, F_RDIFIC, F_CREDITOS, F_HIST, F_ESTILO, F_NOVIDADES,
       F_RBOLSAS,                                            // a escolha da bolsa, no comeco da run
       F_RAVISO,                                             // vencido o Barao, do Nivel 5: ainda falta um
       F_DOIS };                                             // 2 jogadores: cada um escolhe o seu perfil (desafio/dois.inc)

static jogador_t J[2];
static fila_t F[2];
#define N_VOO 4                                  // o dado no ar e os fantasmas (o Viciado com o Post-it: quatro)
static voo_t voo[N_VOO];
static int  n_voo;
static int  fase, vez, primeiro, rodada, pote, cursor, partidas;
static int  a_pagar, passes;
static bool aumentou;
static float t_fase, t_som;
// Dados da sequencia que nao foram lancados: no fim do turno saem da mesa
// (t_devolve: tempo desde que sairam; -1: nenhum saindo).
#define DEVOLVE_T 0.6f
typedef struct { float x, y; uint8_t tipo, dono, fixo; } devolvido_t;
static devolvido_t devolvidos[N_FILA];
static int   n_devolvidos;
static float t_devolve = -1;
static int   log_base[2];                 // pontos de cada um quando os efeitos do fim comecam
// O relogio que corre sempre (os brilhos que nao recomecam a cada fase). Quem
// o le deixa a marca em dc_tempo_lido: e assim que o cache dos dados pousados
// (desenho_dado.inc) descobre sozinho que um dado se mexe parado - o
// holografico, as luzes piscando, o ceu girando - e nao o guarda.
static float t_relogio_real;
static bool  dc_tempo_lido;
static inline float *dc_tempo(void) { dc_tempo_lido = true; return &t_relogio_real; }
#define t_relogio (*dc_tempo())
// A hora da verdade (hora.inc): o ultimo dado da rodada, quando quem leva o
// pote depende da face dele. hora: 0 nada, 1 decide a rodada, 2 a partida.
#define HESITA_T 0.26f                   // o dado hesita na quina antes de deitar (tempo do lance)
static int   hora;
static float t_hora;                     // 0..1: o quanto a mesa ja escureceu em volta dele
static float hora_x, hora_y;             // onde esta a luz
// A vinheta do dado muito bom (hora.inc): o holofote no dado que pousou
// valendo VINHETA_PONTOS ou mais, ou na face maxima de um dado grande.
#define VINHETA_PONTOS 10
#define VINHETA_ENTRA  0.12f             // a mesa escurece em volta dele
#define VINHETA_SEGURA 0.85f             // fica assim ate aqui
#define VINHETA_T      1.7f              // e a luz ja voltou (tempo do lance)
static float t_vinheta = -1;             // tempo do lance desde o pouso (-1: parada)
static float vinheta_x, vinheta_y;       // onde esta o dado
static int   vinheta_j = -1, vinheta_k = -1;
static int  dado_decisivo(int j, int k);
static void hora_comeca(int grau);
// O crescendo: a mesa reage a sequencias longas e a combos. A onda faz os
// dados de onda_j pularem um depois do outro (e as fichas do pote); o
// tremor sacode o quadro todo, a menos que a pessoa o desligue (tecla T).
static float t_onda = -1;
static int   onda_j, onda_n, onda_nivel;
static float t_tremor, tremor_dur, tremor_px;
static bool  tremor_off, tremor_lido;
static float t_aviso_tremor;
static float t_aviso_letra;              // > 0: o aviso da letra maior (tecla L) esta na mesa
static float t_aviso_salvo;              // > 0: um salvamento nao abriu (aviso_salvo diz qual)
static char aviso_salvo[96];
static void salvo_estragado(const char *chave, const char *texto, const char *msg);   // desafio/perfis.inc
static bool  letra_lida;
static void crescendo(int j, int nivel);
static void reage_evento(const evento_t *e);
// O golpe: nos lances grandes a mesa para alguns quadros, com um clarao em
// quem acertou, e so depois treme (t_congela corre no tempo real).
static float t_congela, congela_dur, golpe_px, golpe_dur;
static int8_t congela_j = -1;
static uint8_t congela_masc;             // dados de congela_j que clareiam; bit N_FILA: o placar
static void golpe(int j, unsigned masc);
static uint8_t festejou[2];               // os dados que ja comemoraram nesta rodada (golpe_evento): de novo, maior
static bool ev_espera;                   // o golpe segurou o comeco do efeito seguinte
static float t_respiro = -1;             // a pausa entre um efeito e o seguinte (>= 0: correndo)
#define EV_RESPIRO 0.4f                  // segundos de verdade: o resultado de um efeito fica a vista
// Um numero que conta ate o valor de verdade em vez de pular (hora.inc): o
// placar de cada fila e, no Desafiante, as moedas.
typedef struct { float vis, pulo; int mostra, sinal, n_som; } contador_t;
static contador_t placar_c[2];
static contador_t pote_c, faixa_c[2];   // o pote e as fichas de cada faixa, contando tambem
static float t_tique_placar;             // os tiques da contagem nao se amontoam
#define RODADA_GRANDE 30                 // pontos de quem leva para a mesa vibrar no fim
static int  venc_mao, venc_partida;
static int  correu_venc = -1;        // quem levou o pote porque o outro correu
// O Chiclete: o numero (e o lado) com que o dado grudou, para abrir a
// sequencia seguinte de cada um.
static int chic_valor[2];
static uint8_t chic_lado[2];
static int  zerou = -1;              // quem abriu a rodada e ficou com 0: perdeu na hora
static int  vence_j = -1;            // quem joga em segundo e ja passou do alvo: a vez acabou
static float t_vence;                // desde quando (o placar dele acende)
static peca_t oferta[3];
static uint8_t oferta_ad[3];            // o cartao i e um adesivo (0: e o dado de oferta[i])
static char aviso[96], veredito[96], nota[48];
// A vez da maquina contra uma pessoa: os menus dela nao aparecem; o que ela
// decidiu (parou, passou, apostou...) aparece numa linha curta no lugar.
static char anuncio[64];
static uint16_t anuncio_cor;
static float t_anuncio, anuncio_dur;   // o anuncio da maquina: quanto falta, e quanto dura
// O lance de aposta de cada um (passou, apostou 10, pagou 10, dobrou): uma
// etiqueta presa na beira do placar dele (mesa.inc, desenha_lances). Fica
// enquanto a aposta durar: o relogio dela para em LANCE_FICA ate a fase mudar.
#define LANCE_T 1.6f
#define LANCE_FICA 0.6f                  // o que sobra dela depois que a aposta acaba
static char  lance_txt[2][24];
static int   lance_op[2];                // o botao que ele apertou (OP_*): o desenho da etiqueta
static float t_lance[2];
// Na loja e no premio, o anuncio mostra tambem os dados que ela levou.
static peca_t anuncio_peca[5];
static int n_anuncio_peca, anuncio_dono;
static int  ver_tipo;
static bool ver_comum;               // veredito do dia a dia (vale 5, caiu): so o numero fala
static int  anulou_a, anulou_b;
static int  fichas_ini[2];           // fichas de cada um quando a rodada comecou (Riqueza, Pobreza)
static int  resistiu;                // dado que segurou a queda (treme)
static uint8_t anulou_masc;          // dados que o Egoista acabou de anular
static uint32_t semente;

static evento_t ev[MAX_EV];
static int  n_ev, ev_i;
static int  ev_perdidos;             // eventos que nao couberam na lista (deve ficar 0)
static uint8_t vis_est[2][N_FILA];
static roubado_t vis_roubo[2][4];
static int  vis_nroubo[2], vis_delta[2];
static int8_t vis_bonus[2][N_FILA], vis_mult[2][N_FILA];
static uint8_t vis_queima[2][N_FILA];
static uint8_t vis_corte[2][N_FILA];            // cortado pelo Sabotador: vale metade
static uint8_t vis_pedra[2][N_FILA];            // petrificado pela Medusa: vira Quebrado no fim
static float vis_capa_t[2][N_FILA];             // quando o Impermeavel bloqueou um efeito neste dado (a bolha apaga)
static uint8_t vis_gelo[2][N_FILA];             // congelado pelo Boneco de Neve
// Anulado por um ataque no desfecho (e nao pela sequencia): racha, com as
// trincas na cor de quem atacou (0: nao foi ataque) e desde quando (t_relogio).
static uint16_t vis_golpe_cor[2][N_FILA];
static float vis_golpe_t[2][N_FILA];
static uint8_t vis_selo[2][2];                   // posicoes na fila: [0] o lacre do Selo ja rompeu; [1] ja lacrou
static uint8_t vis_fragil[2];            // o Fragil anulado ja rachou (quebra no fim da rodada)
static uint8_t vis_tsunami[2][N_FILA];          // a Onda que ja virou Tsunami
static uint8_t jingle_copias[2];                // Jingle Bells lancados que ja puseram a copia na bolsa (fim da rodada)
static uint8_t vis_espelho[2][N_FILA];
static uint8_t vis_incerto[2];                // os anulados com "?" (anulados_incertos), ate o Oculto deles mostrar
static uint8_t vis_oculto[2][N_FILA];        // Oculto que ja apareceu na conta, mas ainda com "?" na mesa
static uint8_t vis_curinga[2][N_FILA];       // Ficha Coringa que ja virou na conta, mas ainda com "?" na mesa
static uint8_t vis_carrossel[2][N_FILA];     // Carrossel que ja parou na conta, mas ainda girando na mesa
// O Carrossel girando na mesa (mesa.inc, carrossel_roda): o numero que ele
// mostra (0: ainda nao girou nesta rodada) e a roda, de que angulo para qual
// e desde quando (t_relogio).
static uint8_t vis_car_n[2][N_FILA];
static float vis_car_de[2][N_FILA], vis_car_ate[2][N_FILA], vis_car_t[2][N_FILA];
static uint8_t vis_tremor[2][N_FILA];        // dado que o Terremoto ja sacudiu na conta, mas ainda parado na mesa
static int vis_tremor_de[2][N_FILA];         // e o que ele tinha tirado, que a mesa mostra ate la
// A sequencia antes do Espelho, do Oculto, do Terremoto e da Ficha Coringa a
// refazerem no comeco do desfecho (para a animacao).
static uint8_t est_pre_espelho[2][N_FILA];
static int  vis_semente[2];

#define N_LOJA 5
static peca_t loja[N_LOJA];
static bool levou[2][N_LOJA];
static int  loja_primeiro;
static bool abertura_pronta;
static int  menu_cur;                // opcao do menu de abertura
// A primeira vez no jogo: nenhum perfil e o tutorial nunca aberto. O menu
// abre com o cursor no Tutorial e uma linha sugerindo ve-lo; abrir o
// tutorial grava "tutorial" e a linha some.
static bool primeira_vez;
// Qual lista o menu mostra: a principal ou a escolha da run do Modo
// Desafiante (continuar ou comecar outra).
enum { MT_PRINCIPAL, MT_DESAFIO };
static int  menu_tela;
static float sacode;                 // 1 quando o cursor do menu anda: os dados chacoalham
enum { MN_UM, MN_DOIS, MN_ONLINE, MN_DADOS, MN_TUTORIAL, MN_N };
// As fichas do menu: o quanto cada uma esta erguida (o cursor ergue), o giro
// das listras da borda e a escolhida assentando (a acao vem no fim).
static float menu_sobe[MN_N], menu_giro[MN_N];
static float t_menu_clique = -1;
static int   menu_escolhida, menu_ant = -1, menu_tela_ant = -1;
// O pop-up da bolsa (bolsa.inc): de quem (0, 1; BOLSA_RUN: a sua, nas telas
// da run; -1: fechado) e desde quando esta aberto. bolsas_vistas: as bolsas
// que as faixas mostraram no ultimo quadro (bit j; bit BOLSA_RUN).
#define BOLSA_RUN   2
#define TECLA_BOLSA 0x200                // a zona de clique de uma bolsa (val: de quem)
static int     bolsa_pop = -1;
static float   t_bolsa_pop;
static uint8_t bolsas_vistas;

// Modos: contra o computador, dois no mesmo teclado, ou online.
enum { M_UM, M_DOIS, M_ONLINE, M_DESAFIO };
static int  modo;
// Quantos dados cabem na colecao: em qualquer modo, so o espaco da
// estrutura (128, bem longe do que uma run junta); nao ha limite de jogo.
static int lim_col(void) { return MAX_COL; }

// Amuletos: so no Modo Desafiante, so de quem joga (o oponente nunca tem).
// A run guarda quais tem; a partida copia para amul[0].
enum { A_LUVA, A_REDE, A_BOLSA, A_OURO, A_PENA, A_CONTRATO, A_IMA, A_COURACA,
       A_COFRE, A_RESERVA, A_POTE, A_FURADO,
       // Liberados pelas dificuldades (dois por nivel).
       A_FERRADURA, A_PESADO, A_RELOGIO, A_CARTOLA, A_COROA, A_CUPOM,
       A_PRENSA, A_TACA, A_CORINGA, A_DUPLA, A_SELO, A_PEDAGIO,
       // Vindos dos trunfos do Rival, da Bruxa e do Coveiro (abertos desde o comeco).
       A_DESFORRA, A_MAU_OLHADO, A_CRISANTEMO,
       // Os das raridades: dois incomuns e tres raros (abertos desde o comeco).
       A_TRINCA, A_PIRAMIDE, A_ABRE_ALAS, A_SAIDEIRA, A_CORRIMAO,
       // Comum, aberto desde o comeco.
       A_COLAR, A_N };
#define AM_LUGARES 5                 // amuletos que cabem na run; o sexto pede troca (4 com o Bauzinho)
static int am_lugares(void);         // os de agora (desafio/bolsas.inc)
#define A_BASICOS A_FERRADURA
static amul_t amul[2];
static int   op_amul_extra = -1;         // Diamante: o amuleto que o oponente ganhou (o resto de amul[1] e o trunfo)
static amul_t am_disparou;           // amuletos que acabaram de agir (a faixa acende)
static int des_rod_vencidas;         // rodadas que voce venceu na partida (Taca)
static int des_rod_cheias;           // as vencidas com 4 dados validos (abre o Estojo de Lapis)
static bool des_atras7;              // comecou a 7a rodada atras em fichas (abre o Saco de Sementes)
static void des_rodada_vencida(int pote_levado);   // desafio/bolsas.inc
static void cq_rodada(int w, int pote_levado, bool correu);   // desafio/conquistas.inc: o fim de uma rodada
static void cq_misterioso(void);                  // e a pedra negativa que se partiu
static float am_brilho[A_N];
static bool tem_am(int j, int a) { return modo == M_DESAFIO && (amul[j & 1] >> a & 1); }
// Trunfos dos oponentes do Desafiante que nao sao amuletos (o resto deles
// usa amul[1]): Nervoso (Novato), Batedor de carteira (Ladrao), A casa
// sempre ganha (Crupie).
enum { REG_NADA, REG_NERVOSO, REG_BATEDOR, REG_CASA, REG_ULTIMA, REG_FOLEGO, REG_SAQUE,
       REG_MALUCO, REG_JUROS, REG_CORINGA,
       REG_PRESENTE,                     // o Papai Noel: um dado da sua mao vem embrulhado
       REG_RANZINZA,                     // o Ranzinza: da 5a rodada, o seu maior que pontua vale metade
       REG_DUENDE };                     // o Duende: +1 por dado igual na sequencia dele
// O Presente surpresa do Papai Noel: o dado da sua mao (indice na bolsa) que
// veio embrulhado nesta rodada, e o que ele e de verdade (-1: nenhum).
static int16_t embrulho = -1;
static uint8_t embrulho_tipo;
static uint8_t reg_op;
static uint8_t estilo_op;                // o jeito de apostar do oponente (ES_*, desafio/run.inc)
static int8_t maluco_lado;               // a moeda do Maluco nesta rodada: +2 (cara) ou -1 (coroa)
static int juros_rodada;                 // a entrada a mais que a Banqueira cobrou nesta rodada
static float t_fantasma;                 // > 0: um Fantasma voando para uma bolsa...
static int8_t fantasma_para;             // ...a de quem (Bruxaria da Bruxa, ou o seu Mau-Olhado)
static bool carta_virando;               // a carta do Coringa virou e esta sendo lancada agora
static bool op_nervoso;              // o Novato perdeu a ultima rodada
static bool tem_reg(int r) { return modo == M_DESAFIO && reg_op == r; }
// Falas do oponente (desafio.inc): o que acabou de acontecer.
enum { FA_INICIO, FA_CAI, FA_GANHA_R, FA_PERDE_R, FA_GANHA_P, FA_PERDE_P, FA_N };
static void fala_evento(int cat);
static char  fala_txt[64];
static float t_fala;                     // > 0: o balao do oponente esta na mesa
static float fala_dur, fala_dita;        // quanto a fala dura, e ha quanto tempo comecou (sai letra por letra)
static void fala_comeca(float dur) { t_fala = fala_dur = dur; fala_dita = 0; }
// Quanto uma fala fica na mesa: pelo tamanho dela (em letras, nao em bytes) -
// FALA_BASE mais FALA_LETRA por letra, ate FALA_TETO.
#define FALA_BASE  1.8f
#define FALA_LETRA 0.06f
#define FALA_TETO  5.0f
static float fala_tempo(const char *s)
{
    int n = 0;
    for (; *s; s++) n += (*s & 0xC0) != 0x80;
    float t = FALA_BASE + FALA_LETRA * n;
    return t > FALA_TETO ? FALA_TETO : t;
}
// Reacoes do oponente (falas.inc): o rosto muda por um instante quando algo
// acontece na mesa e, as vezes, sai uma palavra num balao curto.
enum { RM_PASSOU, RM_ELE_PASSOU, RM_CAI_DELE, RM_CAI_SEU, RM_COMBO, RM_ATACOU, RM_HORA,
       RM_APOSTA, RM_CORREU, RM_GANHA_R, RM_PERDE_R, RM_N };
static void rival_reage(int momento);
// O historico do perfil (desafio/historico.inc): o que se conta na partida.
static void hist_lance(int j, bool cheia, int hora_res);
static void hist_jackpot(void);
static void hist_rodada(int pote_seu);
static void hist_partida(int vencedor);
// O registro das partidas (registro.inc): cada coisa que aconteceu vira uma linha.
static void reg_rodada_comeca(void);
static void reg_decide(bool lanca);
static void reg_lance(int j, int k);
static void reg_aposta(int op);
static void reg_rodada_fim(bool correu);
static void reg_partida_fim(int vencedor);
static void reg_run_comeca(void);
static void reg_run_fim(bool venceu);
static void reg_loja_abre(void);
static void reg_loja(const char *acao, const peca_t *p, int adesivo, int preco);
static void reg_amuleto(int a);
static void reg_conquista(const char *item, const char *criterio, const char *motivo);
// As conquistas da rodada (desafio/conquistas.inc): a mesa avisa quando
// comeca, quando um dado pousa e o que brilha.
static void cq_rodada_limpa(void);
static void cq_rodada_abre(void);
static void cq_pousou(void);
static uint8_t cq_brilho_agora(void);
static bool cq_cartao_visivel(void);
static bool hist_uma_derrota(void);      // desafio/historico.inc
static void hist_run_venceu(void);
static void estilo_do_perfil(void);
static int nivel_jog[2];                // o nivel da IA de cada lado (ia.inc)      // le o estilo do perfil escolhido e monta a paleta (desafio/estilo.inc)
static void rival_lance(int j, int k);
static int   reacao_expr;                // a expressao por cima da de sempre (EX_*)
static float t_reacao;                   // > 0: o rosto ainda reage
static float t_curta;                    // > 0: espera antes de outra palavra
static bool  fala_e_curta;               // o balao da vez e so uma palavra
static int   placar_antes[2];            // os totais antes do lance: quem passou quem
// Velocidade: normal, media (uma vez e meia) ou rapida (em dobro), nas
// animacoes e na vez do computador (menos no online, onde os dois lados
// precisam andar juntos). Fica guardada: "0" normal, "2" media, "1" rapida
// (o "1" e o rapido de antes).
enum { VEL_NORMAL, VEL_MEDIA, VEL_RAPIDA, VEL_N };
static const float VEL_FATOR[VEL_N] = { 1.0f, 1.5f, 2.0f };
static const char VEL_GRAVA[VEL_N] = { '0', '2', '1' };
static int velocidade = VEL_MEDIA;
static bool rapido_lido;
static float t_aviso_vel;                // > 0: o aviso da velocidade esta na mesa
static float t_aviso_universo;           // > 0: o aviso de que o Universo so vai sozinho
static float t_aviso_grudado;            // > 0: o aviso de que o dado do Chiclete nao sai da sequencia
static bool cosmo_recem[2][MAX_COL];     // o ciclo cosmico que evoluiu na rodada passada: chega na mao com o nome novo
// Elevador do Desafiante: ao comecar a run, um mostrador sobe ate o andar
// da dificuldade (> 0: quanto falta da animacao).
// O elevador do comeco da run (desafio/elevador.inc): o botao afunda, o
// ponteiro sai, sobe (mais andares, mais demora), chega e a placa desce.
#define ELEV_BOTAO 0.30f
#define ELEV_SOBE  0.42f
static float elev_viagem(int d) { return d > 0 ? 0.4f + 0.08f * d : 0.12f; }
static float elev_chega(int d) { return ELEV_SOBE + elev_viagem(d); }
static float elev_dur(int d) { return elev_chega(d) + 0.85f; }
// Onde esta o ponteiro (em andares): sai devagar, corre, freia, passa um
// tico do andar e volta.
static float elev_ponteiro(float e, int d)
{
    float q = (e - ELEV_SOBE) / elev_viagem(d);
    if (q <= 0) return 0;
    if (q < 1) return d * (q < 0.5f ? 4 * q * q * q : 1 - powf(-2 * q + 2, 3) / 2);
    float a = e - elev_chega(d);
    return d + (d > 0 && a < 0.3f ? sinf(a / 0.3f * 3.14159265f) * 0.07f : 0);
}
static float t_elev;
static int elev_d;                       // o andar para onde o elevador sobe
static bool elev_motor;                  // o motor do elevador ligado (som_motor)
static int   fala_perso = -1;            // o oponente da partida do Desafiante
// A virada dos chefes: da 5a rodada em diante, o chefe muda o jogo. Cada um
// tem a sua, que aparece num andar e fica mais forte num andar acima:
//   Crupie (1o andar): +1 em cada dado dele; do 4o, voce compra 1 a menos.
//   Dona do Salao (2o): o aluguel, 3 fichas suas no fim de cada rodada; 5 do 4o.
//   Barao (3o): +3 para ele por dado seu anulado e x2 no primeiro dado dele;
//   na Cobertura, x2 tambem no segundo.
#define PERSO_CHEFE0  8                  // os chefes, na lista dos oponentes
// Os de dezembro (veja run.inc): o Papai Noel, no lugar do Barao, e tres comuns.
#define PERSO_NOEL     22
#define PERSO_RANZINZA 23
#define PERSO_DUENDE   24
#define PERSO_RENA     25
// Qual chefe o oponente p e (0 Crupie, 1 Dona, 2 Barao - ou o Papai Noel, que
// senta no lugar dele); -1: nao e chefe.
static int chefe_idx(int p)
{
    if (p == PERSO_NOEL) return 2;
    int c = p - PERSO_CHEFE0;
    return c >= 0 && c < 3 ? c : -1;
}
#ifndef VIRADA_BARAO
#define VIRADA_BARAO  3                  // pontos do Barao virado por dado seu anulado
#endif
#ifndef VIRADA_RODADA
#define VIRADA_RODADA 5                  // (os testes de balanco desligam com 99)
#endif
// O Coringa: o salao dele, depois do Barao, do Nivel 5 em diante; a cada
// nivel a bolsa dele melhora; do 7 ele pensa mais, o recheio da bolsa fica
// forte e o seu dado anulado some (da 5a rodada); na Cobertura ele traz o que
// quiser e ganha um amuleto, como todos.
#define CORINGA_DESDE 5
#define CORINGA_SOME  7
static int   perso_virado = -1;          // o chefe que ja virou nesta partida
static float t_virada;                   // > 0: o anuncio da virada na tela
#define VIRADA_DUR 3.4f                  // o anuncio: a faixa entra, o chefe espera, vira e a regra fica a vista
#define VIRADA_TV  1.3f                  // o instante em que ele vira, dentro do anuncio
// O chefe ja mostra a cara virada? (durante o anuncio, so depois do instante da virada)
static bool virada_a_vista(void) { return !(t_virada > 0 && VIRADA_DUR - t_virada < VIRADA_TV); }
// A entrada na mesa (desafio/colecao.inc): o retrato do oponente voa do mapa
// para o canto de cima; o chefe tem antes a apresentacao dele (o retrato
// grande, o nome, o trunfo e a fala de abertura). Qualquer tecla pula.
#define ENTRADA_CHEFE 1.5f               // a apresentacao inteira do chefe, com o voo no fim
#define ENTRADA_VOO   0.4f               // o voo do retrato para o canto (os outros so tem isso)
static float t_entrada, entrada_dur;     // > 0: correndo (a mesa espera)
static int   entrada_x, entrada_y, entrada_esc;   // de onde o retrato sai, no mapa
// A vinheta do Dado Misterioso: > 0 enquanto corre (primeiro a pedra se parte
// na mesa; depois de MIST_ESPERA, a luz e o dado, com a mesa parada).
#define MIST_ESPERA 1.0f
#define MIST_MIN    1.4f                 // so depois disso uma tecla fecha
#define MIST_MAX    20.0f
static float t_misterio;
static int des_dificuldade(void);
// A virada que o oponente perso traz na dificuldade da run: 0 nenhuma, 1, 2.
static int virada_de(int perso)
{
    int c = chefe_idx(perso);
    if (c < 0) return 0;
    static const int8_t ABRE[3] = { 3, 2, 4 }, FORTE[3] = { 8, 7, 10 };   // os niveis em que vira, e forte
    int d = des_dificuldade();
    return d >= FORTE[c] ? 2 : d >= ABRE[c] ? 1 : 0;
}
// Com que forca o chefe c (0 Crupie, 1 Dona, 2 Barao) esta virado agora.
static int virada_forca(int c)
{
    if (modo != M_DESAFIO || chefe_idx(fala_perso) != c || rodada < VIRADA_RODADA) return 0;
    return virada_de(fala_perso);
}
static void am_acende(int a) { am_brilho[a] = 1.2f; }

// As bolsas do comeco da run (desafio/bolsas.inc): a que voce escolhe traz
// os dados de saida e uma regra que melhora uma coisa e piora outra. Sempre
// no fim da lista: o numero de cada uma vai no salvamento.
enum { B_PANO, B_COPO, B_LATA, B_PORCO, B_SEMENTES, B_LAPIS, B_BAU, B_FOSFORO,
       B_CARTEIRA, B_FERRAMENTAS, B_PAPELAO, B_FEIRA, B_MALETA, B_PRESENTE, B_LIXO, B_N };
#define B_MAX 32                         // o lugar das bolsas no perfil: as novas cabem sem mudar o salvamento
typedef char bolsas_cabem[B_N <= B_MAX ? 1 : -1];
#define BOLSAS_TODAS ((uint32_t)((1ull << B_N) - 1))   // os bits de todas as bolsas
static bool tem_bolsa(int j, int b);     // so voce, so no Desafiante
// Estojo de Lapis: toda rodada comeca com -2.
#define LAPIS_PENA 2
static int lapis_pena(int j) { return tem_bolsa(j, B_LAPIS) ? LAPIS_PENA : 0; }
#define DES_RODADAS 8                // rodadas de cada partida da run
// Saco de Sementes: seus dados pontuam -1 nas duas primeiras rodadas e +1 nas duas ultimas.
static int sementes_bonus(int j) { return !tem_bolsa(j, B_SEMENTES) ? 0 : rodada <= 2 ? -1 : rodada >= DES_RODADAS - 1 ? 1 : 0; }
// Caixa de Fosforos e Maleta do Apostador: cada partida comeca com 5 fichas a menos.
#define FOSFORO_FICHAS 5

// O Contrato Sujo: o lugar da sequencia que ganha o bonus (o terceiro) e quanto.
#define CONTRATO_LUGAR 2
#define CONTRATO_PTS   4
// O Bis: o lado dele, tirado numa rodada, poe 1 lugar a mais na sequencia da
// rodada seguinte (bis_vem: ganho nesta rodada; bis_fila: valendo nesta).
static int bis_fila[2], bis_vem[2];
// Quantos dados cabem na sequencia de j: 4; o Contrato Sujo tira 1, o Bis poe 1 e o
// Estojo de Lapis poe 1. O Coringa monta 3: o quarto e a copia do seu dado
// que mais tirou (partida.inc).
static int max_fila(int j)
{
    if (j == 1 && tem_reg(REG_CORINGA)) return 3;
    int n = FILA_NORMAL - tem_am(j, A_CONTRATO) + tem_bolsa(j, B_LAPIS) + (bis_fila[j & 1] ? 1 : 0);
    return n > N_FILA ? N_FILA : n;
}
// Onde fica o lugar k da fila na mesa. Com uma fila de 5 (o Estojo de
// Lapis ou o Bis) os lugares chegam mais perto, e com 6 (os dois) mais
// ainda, para caber antes do placar.
static int slot_x(int k)
{
    int n = max_fila(0) > max_fila(1) ? max_fila(0) : max_fila(1);
    return n >= 6 ? 202 + 52 * k : n == 5 ? 210 + 60 * k : 218 + 68 * k;
}

// Modo Desafiante: o resto mora em desafio.inc, incluido mais abaixo.
#define DES_EXTRAS  3                // rodadas extras se terminar empatado

// A entrada sobe ao longo da partida, para que abrir vantagem e so correr de
// tudo nao baste: na partida de 15 rodadas, 5 fichas da 1a a 5a, 10 da 6a a
// 10a e 15 da 11a em diante; no Desafiante (8 rodadas), 5 da 1a a 4a, 10 da
// 5a a 7a e 15 da 8a em diante (as extras tambem).
static int ante_da(int r)
{
#ifdef ENTRADA_FIXA
    (void)r; return ANTE;                // (os testes de balanco comparam com a antiga)
#else
    if (modo == M_DESAFIO) return r <= 4 ? ANTE : r <= 7 ? 2 * ANTE : 3 * ANTE;
    return r <= 5 ? ANTE : r <= 10 ? 2 * ANTE : 3 * ANTE;
#endif
}
static float t_aviso_entrada;            // > 0: o aviso de que a entrada subiu
static float t_aviso_rodada;             // > 0: o aviso da ultima rodada (ou da rodada extra), na faixa do da entrada
static float t_sua_vez;                  // > 0: a plaquinha SUA VEZ no painel da sequencia
static unsigned partida_num;            // conta as partidas desta sessao (o desenho que guarda estado zera quando muda)
static float t_fim_partida;              // ha quanto tempo a partida acabou (o t_fase nao recomeca no F_FIM): a cena do fim
static int   humor[2] = { -1, -1 };      // o rosto que dura a rodada (EX_*; -1: o de sempre), seu e do oponente
static float t_humor_pisca[2];           // > 0: piscando, que o humor acabou de mudar
static float t_detalhe;                  // desde que o cartao do detalhe (I) abriu
static float t_trans = -1;               // >= 0: a transicao entre telas varrendo (quadro.inc)
#define SUA_VEZ_T 2.0f
#define ENTRADA_AVISO_T 2.6f
#define RODADA_AVISO_T ENTRADA_AVISO_T
// A rodada r e a ultima da partida (pela conta das rodadas)? E uma extra do
// Desafiante (empatou no fim)?
static int  rodadas_da_partida(void) { return modo == M_DESAFIO ? DES_RODADAS : MAX_RODADAS; }
static bool rodada_e_ultima(int r) { return r == rodadas_da_partida(); }
static bool rodada_e_extra(int r) { return r > rodadas_da_partida(); }
static void des_resultado(void);
static void des_contadores_passo(float dt, float dt_real);
static void bolsas_passo(float dt);      // as bolsas do comeco da run (desafio/bolsas.inc)
static void fosforo_ve(void);            // Caixa de Fosforos: a mao que o oponente comprou
static int  des_foco(void);
static bool dado_liberado(int t);
static bool do_andar(int t);            // o que o oponente pode trazer (desafio/mapa.inc)
static void des_resumo(char *s, int n);
static void des_esc(void);
static void dois_abre(void);             // desafio/dois.inc: 2 jogadores, a escolha dos perfis
static int  remoto;                  // bit j: jogador j joga do outro computador
static uint32_t semente_online;
#define FILA_REDE 256
static uint16_t rede_q[FILA_REDE];   // teclas do rival ainda nao aplicadas
static int  rede_ini, rede_fim;
static bool digitando;               // lobby online: digitando o codigo da sala
static char codigo_dig[8];
static int  online_cur;
static float t_sair = -1;            // ESC apertado uma vez: confirma com outro
static bool des_saiu;                // Desafiante: saiu no meio da partida (conta como derrota)
// Por que a partida acabou (a tela da 1a derrota explica): as rodadas
// acabaram, ou faltaram fichas para a entrada da rodada fim_rodada.
enum { FM_RODADAS, FM_FICHAS };
static int  fim_motivo, fim_rodada;
static bool des_primeira_derrota;    // a 1a derrota do perfil: a tela diz o motivo e da uma dica
static void des_abandona(void);
static bool des_abandono(void);
static int  tut_pag;                 // pagina do tutorial
static int  cpu;                     // bit j: jogador j e do aparelho
static float t_ia;                   // espera da IA antes de cada gesto
static int  ia_fase = -1, ia_vez = -1;
static int8_t plano[N_FILA];         // a fila que a IA decidiu montar (posicoes na mao)
static int  plano_n, plano_rodada = -1, plano_vez = -1;
static float plano_p;                // chance de vencer com o plano
static int  detalhe = -1, detalhe_fase;   // dado aberto pela tecla I (-1: nenhum)
static int  cat_i, cat_a;         // dado e amuleto em exibicao na colecao
static int  cat_sec;              // secao da colecao: 0 dados, 1 amuletos, 2 adesivos, 3 conquistas
static int  cat_cq;               // a conquista (ou a bolsa) em foco na lista
static int  cat_ad;               // o adesivo em foco na colecao
static bool removendo;               // premio trocado por tirar um dado
static float t_tira;                 // animacao do dado saindo (0 = parado)
static int  tira_i;
// Roleta do premio: os tres rolos giram e travam um a um no dado que ja
// foi sorteado. t_slot: tempo desde que abriu (-1: sem roleta).
static float t_slot = -1, slot_t0, slot_dt;
// Confete e cacos: papel de duas faces (frente e verso, um tom abaixo) que
// fica na tela onde apareceu primeiro (tela -1: ainda nao viu nenhuma) e cai
// por baixo dos paineis; os cacos de vidro voam por cima de tudo.
typedef struct { float x, y, vx, vy, giro, vg; uint16_t cor, verso; uint8_t w, h, caco; int8_t tela; } confete_t;
#define MAX_CONFETE 240                  // (a chuva da run campea usa todos)
static confete_t confete[MAX_CONFETE];
static int n_confete;
