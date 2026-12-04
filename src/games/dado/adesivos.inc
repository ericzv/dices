// ===========================================================================
// Adesivos (Modo Desafiante)
// ===========================================================================
// Um adesivo vai num lado de um dado da bolsa e age quando o dado termina a
// rodada com esse lado para cima. Um dado pode ter varios, um por lado. A
// loja vende um por visita; escolhe-se o dado e depois o lado.
enum { AD_NADA, AD_CHUMBO, AD_REFLEXIVO, AD_CONFETE, AD_ELETRONICO, AD_TRANSPARENTE, AD_DOURADO,
       AD_LOBO, AD_REMENDO, AD_RASPADINHA, AD_FERMENTO, AD_BIS, AD_MIRA, AD_AVESSO, AD_GORJETA,
       AD_SELO, AD_FRAGIL, AD_ESTRELINHA, AD_CORRETIVO, AD_IMANTADO, AD_POSTIT, AD_HOLOGRAFICO,
       AD_PURPURINA, AD_VELCRO, AD_RATOEIRA, AD_FIGURINHA, AD_PATINHO, AD_ETIQUETA, AD_BILHETE,
       AD_NOTA_DEZ, AD_CARBONO, AD_BOMBA, AD_IMPERMEAVEL, AD_LENTICULAR, AD_NEON,
       AD_INFECTADO, AD_BARRO, AD_SUJEIRA,      // a Sujeira nao se vende: e o Barro do oponente
       AD_CHICLETE,
       AD_MASSINHA, AD_CARIMBO, AD_DUPLA, AD_CASCA,
       // os que combam: com a ordem da fila, os numeros, o dado coberto e a bolsa
       AD_CORRENTE, AD_DINAMITE, AD_ESCADINHA, AD_BUSSOLA, AD_MOLDURA, AD_ALBUM, AD_XEROX,
       AD_COLEIRA, AD_TIQUETE,                  // contra o roubo; e a sequencia cheia
       AD_N };                                   // um byte por lado (peca_t.ad)
#define AD_BIT_VELHO 0x80                       // o bit de cima (de uma versao de teste): ignorado

#define AD_SEM_FUNDO 1                          // o Transparente: so o contorno de vidro
#define FERMENTO_MAX 20
#define FERMENTO_CADA 1                         // o Fermento: +1, +2, +3... a cada vez (a run inteira)
#define FIGURINHA_MAX 31                        // as figurinhas que um dado junta (peca_t.figurinha; uma por rodada)
#define PATINHO_PONTOS 2                        // o Patinho Feio: -2 no lado dele, +2 em outro
#define SELO_PONTOS 5                           // o que o lacre do Selo paga no proximo lance valendo
#define FRAGIL_PONTOS 6                         // o Fragil valendo
#define ESTRELINHA_CADA 2                       // a Estrelinha: por dado valido seu (ele incluido)
#define PURPURINA_CADA 3                        // a Purpurina, por adesivo que agiu
#define LENTICULAR_PERDE 4                      // o Lenticular anulado: -4 no seu placar
#define NEON_CADA 2                             // o Neon: +2 por adesivo no dado
#define COLEIRA_PERDE 4                         // a Coleira: quem rouba ou anula o dado perde 4
#define GORJETA_FICHAS 4                        // a Gorjeta: o que o oponente te paga
#define TIQUETE_VALIDOS 4                       // o Tiquete de Metro: com 4 dados validos na sequencia,
#define TIQUETE_PONTOS 5                        // +5
#define INFECTADO_PONTOS 3                      // o Infectado valendo: +3 no fim (e, ao cair, valendo ou nao, passa para outro lado da sua bolsa)
#define BARRO_LADOS 1                           // o Barro: os lados do dado do oponente que ficam sujos (para sempre)
#define SUJEIRA_PONTOS 2                        // a Sujeira: -2 no placar de quem tirar o lado sujo
#define RATOEIRA_PONTOS 2                       // a Ratoeira anulada (ate pela sequencia): o queijo fica
#define MASSINHA_REMENDA 1                      // a Massinha: os lados que ganham Remendo por vez
#define CORRENTE_CADA 3                         // a Corrente: por elo (ela e cada adesivo que agiu antes dela)
#define DINAMITE_CADA 2                         // a Dinamite: o que o pavio guarda a cada lance que nao cai nela
#define DINAMITE_MAX 30

// A regra em duas linhas (o cartao da loja), o preco, o nivel que abre e as
// cores: o vinil, a borda clara e a tinta do simbolo. O simbolo, 7x7 ("#": a
// tinta; "o": o vidro da bolha do Impermeavel, so no simbolo colorido).
typedef struct {
    const char *nome, *l1, *l2;
    uint8_t preco, nivel;
    uint16_t fundo, luz, tinta;
    const char *ic[7];
} adesivo_t;

static const adesivo_t ADESIVO[AD_N] = {
    [AD_CHUMBO]       = { "Chumbo", "sai neste lado", "um terço das vezes", 6, 7,
                          RGB(70, 76, 88), RGB(140, 150, 164), C_BRANCO,
                          { ".......", "######.", ".######", "..###..", "..###..", ".#####.", "#######" } },
    [AD_REFLEXIVO]    = { "Reflexivo", "tirando este lado,", "rola de novo (1 vez)", 4, 0,
                          RGB(184, 194, 208), RGB(252, 248, 236), RGB(26, 34, 62),
                          { "..###..", ".#...#.", "#...###", "#....#.", "#......", ".#...#.", "..###.." } },
    [AD_CONFETE]      = { "Confete", "tirando este lado,", "se terminar válido: +4", 4, 0,
                          RGB(226, 164, 168), RGB(252, 248, 236), RGB(118, 30, 38), { 0 } },
    [AD_ELETRONICO]   = { "Eletrônico", "tirando este lado,", "se terminar válido: x2", 5, 0,
                          RGB(96, 182, 198), RGB(168, 204, 230), RGB(26, 34, 62),
                          { "....##.", "...##..", "..##...", ".#####.", "...##..", "..##...", ".##...." } },
    [AD_TRANSPARENTE] = { "Transparente", "tirando este lado, a", "sequência não vê o dado", 5, 3,
                          AD_SEM_FUNDO, RGB(168, 204, 230), RGB(168, 204, 230),
                          { "#######", "#....##", "#...#.#", "#..#..#", "#.#...#", "##....#", "#######" } },
    [AD_DOURADO]      = { "Dourado", "tirando este lado:", "+1 moeda", 5, 5,
                          RGB(228, 194, 106), RGB(246, 222, 132), RGB(106, 86, 44),
                          { ".#####.", "#.....#", "#.###.#", "#.#.#.#", "#.###.#", "#.....#", ".#####." } },
    [AD_LOBO]         = { "Lobo", "tirando este lado:", "-2 para o oponente", 3, 0,
                          RGB(190, 56, 60), RGB(226, 164, 168), C_BRANCO,
                          { "#.....#", "##...##", "#######", "#.###.#", "#######", ".#####.", "..###.." } },
    [AD_REMENDO]      = { "Remendo", "este lado", "tem 2 a mais", 4, 0,
                          RGB(88, 152, 84), RGB(130, 204, 112), C_BRANCO,
                          { "#.#.#.#", ".......", "#..#..#", "..###..", "#..#..#", ".......", "#.#.#.#" } },
    [AD_RASPADINHA]   = { "Raspadinha", "tirando este lado, se terminar", "válido: +10, e o adesivo sai", 2, 0,
                          RGB(206, 180, 218), RGB(252, 248, 236), RGB(54, 36, 74),
                          { "#######", "#..#..#", "#.###.#", "#..#..#", "#.#.#.#", "#######", "......." } },
    [AD_FERMENTO]     = { "Fermento", "tirando este lado, se válido:", "+1, +2, +3... crescendo a cada vez", 5, 6,
                          RGB(238, 162, 74), RGB(246, 222, 132), RGB(56, 32, 20),
                          { "...#...", "..###..", ".#####.", "...#...", "..###..", ".#####.", "#######" } },
    [AD_BIS]          = { "Bis", "tirando este lado: a próxima", "rodada leva +1 dado na sequência", 4, 2,
                          RGB(102, 74, 138), RGB(150, 112, 160), C_BRANCO,
                          { "####...", "#..#...", "#..####", "####..#", "...#..#", "...####", "......." } },
    [AD_MIRA]         = { "Mira", "tirando este lado, se terminar", "válido: anula o menor do oponente", 6, 8,
                          RGB(66, 18, 24), RGB(208, 98, 108), RGB(226, 164, 168),
                          { "...#...", ".#####.", ".#.#.#.", "###.###", ".#.#.#.", ".#####.", "...#..." } },
    [AD_AVESSO]       = { "Avesso", "tirando este lado:", "vira o lado oposto", 4, 4,
                          RGB(72, 150, 138), RGB(96, 182, 198), C_BRANCO,
                          { ".#.....", "###....", ".#.....", ".#...#.", ".#...#.", "....###", ".....#." } },
    [AD_GORJETA]      = { "Gorjeta", "tirando este lado: o oponente", "te paga 4 fichas", 3, 1,
                          RGB(56, 86, 150), RGB(96, 134, 196), RGB(168, 204, 230),
                          { ".#####.", "#.#.#.#", "#######", ".#####.", "#.#.#.#", "#######", "......." } },
    [AD_SELO]         = { "Selo", "tirando este lado: no próximo", "lance, se terminar válido, +5", 3, 0,
                          RGB(118, 30, 38), RGB(190, 56, 60), RGB(226, 164, 168),
                          { "..###..", ".#####.", "###.###", "##...##", "###.###", ".#####.", "..#.##." } },
    [AD_FRAGIL]       = { "Frágil", "tirando este lado: válido, +6;", "anulado, o dado quebra", 3, 1,
                          RGB(214, 112, 44), RGB(238, 162, 74), RGB(252, 248, 236),
                          { "#######", "#.....#", ".#.#.#.", "..###..", "...#...", "...#...", "..###.." } },
    [AD_ESTRELINHA]   = { "Estrelinha", "tirando este lado: +2 por", "dado válido seu, ele incluído", 3, 3,
                          RGB(96, 134, 196), RGB(168, 204, 230), RGB(246, 222, 132),
                          { "...#...", "..###..", "#######", ".#####.", "..###..", ".##.##.", ".#...#." } },
    [AD_CORRETIVO]    = { "Corretivo", "tirando este lado, o dado", "não sobe a régua da sequência", 4, 5,
                          RGB(252, 248, 236), RGB(184, 194, 208), RGB(70, 76, 88),
                          { "..###..", "..###..", "...#...", ".#####.", "##...##", "##...##", ".#####." } },
    [AD_IMANTADO]     = { "Imantado", "tirando este lado: vizinho que", "tirar igual, os dois x2", 3, 4,
                          RGB(26, 34, 62), RGB(96, 134, 196), RGB(190, 56, 60),
                          { "##...##", "##...##", "#.....#", "#.....#", "#.....#", ".#...#.", "..###.." } },
    [AD_POSTIT]       = { "Post-it", "tirando este lado: o próximo", "rola 2 vezes e fica o maior", 4, 6,
                          RGB(246, 222, 132), RGB(252, 248, 236), RGB(150, 122, 62),
                          { "#######", "#.....#", "#.###.#", "#.....#", "#.###.#", "#....#.", "#####.." } },
    [AD_HOLOGRAFICO]  = { "Holográfico", "tirando este lado: copia os", "adesivos que agiram na rodada", 6, 9,
                          RGB(184, 194, 208), RGB(252, 248, 236), RGB(102, 74, 138),
                          { "...#...", "..###..", ".#####.", "#######", ".#####.", "..###..", "...#..." } },
    [AD_PURPURINA]    = { "Purpurina", "tirando este lado, se válido:", "+3 por adesivo que agiu", 5, 7,
                          RGB(150, 62, 80), RGB(208, 98, 108), RGB(246, 222, 132),
                          { ".#.....", "###..#.", ".#..###", ".....#.", "..#....", ".###.#.", "..#...." } },
    [AD_VELCRO]       = { "Velcro", "tirando este lado: o dado volta", "para a mão na próxima rodada", 3, 2,
                          RGB(36, 32, 29), RGB(96, 88, 80), RGB(166, 154, 132),
                          { "#.#.#.#", "#.#.#.#", "#######", ".......", "#######", ".#.#.#.", ".#.#.#." } },
    [AD_RATOEIRA]     = { "Ratoeira", "tirando este lado: anulado, +2;", "por ataque, o maior dele cai", 4, 8,
                          RGB(120, 78, 50), RGB(156, 106, 64), RGB(204, 194, 172),
                          { ".......", "....##.", "..####.", ".##.###", "#######", ".......", "#######" } },
    [AD_FIGURINHA]    = { "Figurinha", "tirando este lado, se válido: +1 por", "figurinha, e junta mais 1: +1, +2, +3...", 5, 9,
                          RGB(130, 204, 112), RGB(252, 248, 236), RGB(56, 86, 150),
                          { ".#####.", "#.....#", "#..#..#", "#.###.#", "#.###.#", "#.....#", ".#####." } },
    [AD_PATINHO]      = { "Patinho Feio", "se válido: tirando este lado, -2;", "tirando outro lado, +2", 5, 4,
                          RGB(168, 204, 230), RGB(252, 248, 236), RGB(128, 120, 112),
                          { "...##..", "..#.##.", "######.", "...##..", ".######", "#######", ".#####." } },
    [AD_ETIQUETA]     = { "Etiqueta", "tirando este lado, se válido: +1", "por Etiqueta na sua bolsa", 2, 6,
                          RGB(150, 122, 62), RGB(190, 156, 86), RGB(252, 248, 236),
                          { ".......", "..#####", ".######", "##.####", ".######", "..#####", "......." } },
    [AD_BILHETE]      = { "Bilhete Premiado", "tirando este lado, se válido: o", "bônus dos seus dados em dobro", 6, 10,
                          RGB(54, 36, 74), RGB(150, 112, 160), RGB(246, 222, 132),
                          { "#######", "#..#..#", ".#####.", "..###..", ".##.##.", "#.....#", "#######" } },
    // Os de papel, plastico e tinta que vieram depois: a estrelinha de nota
    // da escola, a folha de copia, a etiqueta explosiva, a bolha de plastico, o
    // cromo 3D que muda com o angulo e o tubo de luz.
    [AD_NOTA_DEZ]     = { "Nota Dez", "tirando este lado:", "vira o lado mais alto", 6, 8,
                          RGB(208, 98, 108), RGB(246, 222, 132), C_BRANCO,
                          { ".#..###", "##..#.#", ".#..#.#", ".#..#.#", ".#..#.#", ".#..#.#", "###.###" } },
    [AD_CARBONO]      = { "Papel Carbono", "tirando este lado: copia o", "número do último válido", 5, 5,
                          RGB(26, 34, 62), RGB(96, 134, 196), RGB(168, 204, 230),
                          { "#####..", "#...#..", "#.#####", "#.#...#", "###...#", "..#...#", "..#####" } },
    [AD_BOMBA]        = { "Papel Bomba", "tirando este lado: rola", "de novo e soma os dois", 4, 1,
                          RGB(204, 194, 172), RGB(252, 248, 236), RGB(36, 32, 29),
                          { "#..#..#", ".#.#.#.", "..###..", "###.###", "..###..", ".#.#.#.", "#..#..#" } },
    [AD_IMPERMEAVEL]  = { "Impermeável", "tirando este lado: até o fim da partida,", "nada o anula, rouba ou destrói", 7, 2,
                          RGB(246, 222, 132), RGB(96, 134, 196), RGB(56, 86, 150),
                          { "..###..", ".#ooo#.", "#o#ooo#", "#o#ooo#", "#ooooo#", ".#ooo#.", "..###.." } },
    [AD_LENTICULAR]   = { "Lenticular", "tirando este lado: válido, x2;", "anulado, -4 no seu placar", 3, 3,
                          RGB(150, 112, 160), RGB(206, 180, 218), C_BRANCO,
                          { ".......", "..###..", ".#...#.", "#.###.#", ".#...#.", "..###..", "......." } },
    [AD_NEON]         = { "Neon", "tirando este lado, se válido:", "+2 por adesivo neste dado", 5, 7,
                          RGB(24, 22, 20), RGB(208, 98, 108), RGB(226, 164, 168),
                          { ".##.##.", "#..#..#", "#.....#", "#.....#", ".#...#.", "..#.#..", "...#..." } },
    // Os que passam de dado em dado: o germe que se espalha na sua bolsa, e o
    // barro que voce joga nos dados do oponente (la, o respingo vira uma
    // Sujeira, para sempre). O germe e uma bolinha de espinhos com
    // dois olhos; "w": o branco do olho, so no colorido.
    [AD_INFECTADO]    = { "Infectado", "tirando este lado: infecta outro", "lado seu; se válido, +3", 6, 6,
                          RGB(130, 204, 112), RGB(206, 180, 218), RGB(102, 74, 138),
                          { "#..#..#", "..###..", ".#####.", "##w#w##", ".#####.", "..###..", "#..#..#" } },
    [AD_BARRO]        = { "Barro", "tirando este lado: suja 1 lado", "de um dado do oponente (-2 lá)", 3, 3,
                          RGB(156, 106, 64), RGB(190, 156, 86), RGB(78, 46, 30),
                          { "#...#..", "..###.#", ".#####.", "######.", ".#####.", "#.###..", "...#..#" } },
    [AD_SUJEIRA]      = { "Sujeira", "tirando este lado: -2 no seu", "placar; não sai mais", 0, 3,
                          RGB(120, 78, 50), RGB(156, 106, 64), RGB(56, 32, 20),
                          { ".#####.", "#######", "#######", "##.###.", ".#.#.#.", ".#...#.", ".....#." } },
    // O Chiclete: o dado gruda na mesa e abre a proxima sequencia com o mesmo
    // numero. A bola de chiclete com o brilho ("w") e o fio pendurado.
    [AD_CHICLETE]     = { "Chiclete", "tirando este lado: o dado gruda e", "abre a próxima com esse número", 3, 4,
                          RGB(226, 164, 168), RGB(226, 164, 168), RGB(150, 62, 80),
                          { "..###..", ".#####.", "#ww####", "#w#####", "#######", ".#####.", "...#..." } },
    // Os que mexem no dado e na fila: a massinha de modelar que molda o
    // proprio dado (o lado mais baixo sem adesivo ganha um Remendo; a bolota
    // torcida de tres cores, "w": o brilho), o carimbo de borracha que faz o
    // adesivo do proximo dado agir duas vezes (o cabo de madeira, a borracha e
    // a marca de tinta), a Dupla Face que faz agir o adesivo do lado oposto
    // (o 1 e o 6 lado a lado, como num domino; no colorido o vinil tambem e de
    // duas cores) e a casca de banana em que o dado do oponente escorrega.
    [AD_MASSINHA]     = { "Massinha", "tirando este lado: o menor lado", "livre do dado ganha um Remendo", 4, 4,
                          RGB(206, 180, 218), RGB(252, 248, 236), RGB(54, 36, 74),
                          { "..##...", ".####..", "##w###.", "#######", "#######", ".#####.", "......." } },
    [AD_CARIMBO]      = { "Carimbo", "tirando este lado: o adesivo do", "próximo dado age duas vezes", 6, 9,
                          RGB(190, 156, 86), RGB(246, 222, 132), RGB(118, 30, 38),
                          { "..###..", "..###..", "...#...", ".#####.", "#######", ".......", "#.#.#.#" } },
    [AD_DUPLA]        = { "Dupla Face", "tirando este lado: o adesivo do", "lado oposto também age", 5, 6,
                          RGB(36, 32, 29), RGB(204, 194, 172), RGB(238, 230, 212),
                          { "###....", "###.#.#", "###....", "#.#.#.#", "###....", "###.#.#", "###...." } },
    [AD_CASCA]        = { "Casca de Banana", "tirando este lado: o 4º dado do", "oponente escorrega e fica o menor", 4, 5,
                          RGB(72, 150, 138), RGB(96, 182, 198), RGB(246, 222, 132),
                          { "...#...", "..###..", ".##w##.", ".#w#w#.", "##.#.##", "#..#..#", "#.....#" } },
    [AD_CORRENTE]     = { "Corrente", "tirando este lado, se válido: +3,", "+3 por adesivo que agiu antes dela", 4, 1,
                          RGB(120, 128, 140), RGB(184, 194, 208), RGB(36, 32, 29),
                          { "##.....", "#.#....", ".###...", "..#.#..", "...###.", "....#.#", ".....##" } },
    [AD_DINAMITE]     = { "Dinamite", "lance sem cair aqui: +2 no pavio;", "tirando este lado, válido: paga", 3, 2,
                          RGB(190, 56, 60), RGB(226, 164, 168), RGB(246, 222, 132),
                          { "......#", ".....#.", "....#..", ".####..", ".#..#..", ".####..", ".####.." } },
    [AD_ESCADINHA]    = { "Escadinha", "tirando este lado, se válido:", "+2 por degrau na escada de 1 em 1", 4, 3,
                          RGB(156, 106, 64), RGB(214, 158, 102), RGB(66, 40, 24),
                          { "#.....#", "#######", "#.....#", "#######", "#.....#", "#######", "#.....#" } },
    [AD_BUSSOLA]      = { "Bússola", "tirando este lado: se o próximo dado", "cair sem adesivo, rola mais uma vez", 4, 4,
                          RGB(226, 186, 70), RGB(246, 222, 132), RGB(118, 30, 38),
                          { "...#...", "..#.#..", ".#...#.", "##.#.##", ".#...#.", "..#.#..", "...#..." } },
    [AD_MOLDURA]      = { "Moldura", "tirando este lado: os adesivos dos", "lados vizinhos agem (Remendo: +2)", 6, 5,
                          RGB(190, 156, 86), RGB(246, 222, 132), RGB(120, 78, 50),
                          { "#######", "#.....#", "#.###.#", "#.#.#.#", "#.###.#", "#.....#", "#######" } },
    [AD_ALBUM]        = { "Álbum Completo", "tirando este lado, se válido: x2", "com adesivo em todos os lados", 6, 6,
                          RGB(88, 152, 84), RGB(130, 204, 112), RGB(36, 32, 29),
                          { ".#####.", "#.#.#.#", "#######", "#.#.#.#", "#######", "#.#.#.#", ".#####." } },
    [AD_XEROX]        = { "Xerox", "tirando este lado: copia o adesivo", "do lado oposto em outro dado seu", 6, 7,
                          RGB(238, 230, 212), RGB(252, 248, 236), RGB(36, 32, 29),
                          { "####...", "#..#...", "#.####.", "#.#..#.", "###..#.", "..#..#.", "..####." } },
    [AD_COLEIRA]      = { "Coleira", "tirando este lado: quem roubar ou", "anular este dado perde 4", 4, 6,
                          RGB(176, 52, 48), RGB(226, 120, 108), RGB(246, 222, 132),
                          { ".#####.", "#.....#", "#.....#", ".#...#.", "..###..", "..#.#..", "..###.." } },
    [AD_TIQUETE]      = { "Tíquete de Metrô", "tirando este lado: com 4 dados", "válidos na sequência, +5", 3, 3,
                          RGB(236, 214, 140), RGB(250, 238, 186), RGB(36, 32, 29),
                          { ".......", "#######", "#.....#", "#######", "#.#.#.#", "#######", "......." } },
};

// A raridade de cada um, na mesma escala dos dados: pesa no adesivo da loja
// do Desafiante (como na vitrine, pelo salao) e no premio do modo de 2
// jogadores (pela rodada).
static const uint8_t RAR_ADESIVO[AD_N] = {
    [AD_RASPADINHA] = RAR_COMUM, [AD_CONFETE] = RAR_INCOMUM, [AD_LOBO] = RAR_COMUM, [AD_GORJETA] = RAR_COMUM,
    [AD_FRAGIL] = RAR_COMUM, [AD_VELCRO] = RAR_COMUM,
    [AD_REFLEXIVO] = RAR_INCOMUM, [AD_REMENDO] = RAR_INCOMUM, [AD_BIS] = RAR_INCOMUM, [AD_AVESSO] = RAR_INCOMUM,
    [AD_CORRETIVO] = RAR_INCOMUM, [AD_POSTIT] = RAR_INCOMUM, [AD_RATOEIRA] = RAR_INCOMUM, [AD_FIGURINHA] = RAR_RARO,
    [AD_PATINHO] = RAR_RARO, [AD_ETIQUETA] = RAR_RARO, [AD_BILHETE] = RAR_LENDA,
    [AD_SELO] = RAR_INCOMUM, [AD_ESTRELINHA] = RAR_INCOMUM, [AD_IMANTADO] = RAR_INCOMUM,
    [AD_ELETRONICO] = RAR_RARO, [AD_TRANSPARENTE] = RAR_RARO, [AD_DOURADO] = RAR_RARO, [AD_FERMENTO] = RAR_RARO,
    [AD_PURPURINA] = RAR_RARO,
    [AD_CHUMBO] = RAR_LENDA, [AD_MIRA] = RAR_LENDA, [AD_HOLOGRAFICO] = RAR_LENDA,
    [AD_BOMBA] = RAR_INCOMUM, [AD_LENTICULAR] = RAR_INCOMUM,
    [AD_CARBONO] = RAR_RARO, [AD_NEON] = RAR_RARO, [AD_IMPERMEAVEL] = RAR_RARO, [AD_NOTA_DEZ] = RAR_LENDA,
    [AD_BARRO] = RAR_COMUM, [AD_INFECTADO] = RAR_RARO, [AD_SUJEIRA] = RAR_COMUM, [AD_CHICLETE] = RAR_COMUM,
    [AD_MASSINHA] = RAR_INCOMUM, [AD_CASCA] = RAR_INCOMUM, [AD_DUPLA] = RAR_RARO, [AD_CARIMBO] = RAR_LENDA,
    [AD_CORRENTE] = RAR_INCOMUM, [AD_DINAMITE] = RAR_COMUM, [AD_ESCADINHA] = RAR_INCOMUM, [AD_BUSSOLA] = RAR_INCOMUM,
    [AD_MOLDURA] = RAR_RARO, [AD_ALBUM] = RAR_RARO, [AD_XEROX] = RAR_RARO,
    [AD_COLEIRA] = RAR_INCOMUM, [AD_TIQUETE] = RAR_COMUM,
};
// A Sujeira nao se vende nem se ganha: so chega pelo Barro do oponente.
// Os que sairam do jogo: o numero fica reservado (o salvamento guarda o adesivo
// pelo numero), mas nao se vendem, nao aparecem na colecao e, num dado de uma
// run salva de antes, o lado fica vazio.
static bool ad_aposentado(int a) { return a == AD_ESCADINHA || a == AD_ALBUM; }
#define AD_APOSENTADOS 2
#define N_AD_COLECAO (AD_N - 1 - AD_APOSENTADOS)   // os da colecao (a Sujeira entra, com o Barro)
static bool ad_a_venda(int a) { return a > AD_NADA && a < AD_N && a != AD_SUJEIRA && !ad_aposentado(a); }
// Fora do Desafiante nao ha moedas: o Dourado nao sai no premio.
static bool ad_no_premio(int a) { return ad_a_venda(a) && a != AD_DOURADO; }

// O adesivo do lado 'lado' (0: nenhum).
static int ad_no_lado(const peca_t *p, int lado)
{
    if (!p || lado < 1 || lado > AD_LADOS) return AD_NADA;
    int a = p->ad[lado - 1] & ~AD_BIT_VELHO;
    return a < AD_N && !ad_aposentado(a) ? a : AD_NADA;
}
// O numero que o lado tira: o Remendo soma 2, e e esse o numero que conta,
// na sequencia e nos poderes do dado (o Trevo com Remendo no 2 tira 4). No
// lado da Moldura, cada Remendo dos lados vizinhos (o numero de baixo e o de
// cima) soma os 2 dele: com os dois, 4 a mais.
static int ad_lado_min(int t);
static int ad_lado_max(int t);
static int remenda(const peca_t *p, int lado)
{
    int a = ad_no_lado(p, lado), v = lado;
    if (a == AD_REMENDO) return lado + 2;
    if (a != AD_MOLDURA) return lado;
    for (int q = 0; q < 2; q++) {
        int l = lado + (q ? 1 : -1);
        if (l >= ad_lado_min(p->tipo) && l <= ad_lado_max(p->tipo) && ad_no_lado(p, l) == AD_REMENDO) v += 2;
    }
    return v;
}
// A Prensa (amuleto): o lado 1 de cada dado de quem a tem vale 3, como se
// tivesse um Remendo ali. O dado fica no lado 1 (nao vira): o adesivo desse
// lado age como sempre, e o numero que a sequencia e os poderes leem e o 3 -
// nada do que age "tirando 1" acontece. Um Remendo de verdade no lado 1 nao
// soma de novo (o lado ja vale 3); a Moldura ali parte do 3 e soma os 2 do
// Remendo vizinho (o do lado 2). No Universo nada interfere, e o Vazio so tem
// o lado do 0: nos dois ela nao age.
static bool prensa_vale(int j, int t)
{
    return tem_am(j, A_PRENSA) && TIPO[t].efeito != EF_UNIVERSO && TIPO[t].efeito != EF_VAZIO;
}
static int remenda_prensa(const peca_t *p, int lado, bool prensa)
{
    if (!prensa || lado != 1) return remenda(p, lado);
    bool vizinho = p && ad_no_lado(p, 1) == AD_MOLDURA && ad_lado_max(p->tipo) >= 2 && ad_no_lado(p, 2) == AD_REMENDO;
    return vizinho ? 5 : 3;
}
// O numero que o lado tira no dado de tipo t do jogador j (com a Prensa dele).
static int remenda_de(int j, int t, const peca_t *p, int lado) { return remenda_prensa(p, lado, prensa_vale(j, t)); }
// O lance em curso e de um dado de quem tem a Prensa: quem rola (lanca_do_dado
// e os outros que chamam o sorteio) liga e desliga, como o lance_no_maximo.
static bool lance_prensa;
static int remenda_lance(const peca_t *p, int lado) { return remenda_prensa(p, lado, lance_prensa); }
static void ad_cola(peca_t *p, int lado, int a)
{
    if (lado >= 1 && lado <= AD_LADOS) p->ad[lado - 1] = (uint8_t)a;
}
// A peca da run salva de antes (adesivos em meio byte: o lado 1 no meio
// byte baixo de ad[0]) na de agora.
static peca_t peca_de_13(const peca13_t *v)
{
    peca_t p = { .tipo = v->tipo, .fixo = v->fixo, .fermento = v->fermento, .selo = v->selo };
    for (int l = 1; l <= AD_LADOS; l++) {
        uint8_t b = v->ad[(l - 1) / 2];
        p.ad[l - 1] = (uint8_t)((l - 1) & 1 ? b >> 4 : b & 15);
    }
    return p;
}
static int ad_quantos(const peca_t *p)
{
    int n = 0;
    for (int l = 1; l <= AD_LADOS; l++) n += ad_no_lado(p, l) != AD_NADA;
    return n;
}
// Os lados que um tipo mostra: o Lastro so de 4 a 12; o Sorte/Reves, os 12
// da Sorte.
// O Vazio tem um lado so (o do 0): cai sempre nele, e e o unico que leva adesivo.
// O Digital tambem: o numero dele vem do visor, nao do lado; o lado unico, sem
// numero ("- -", o visor apagado), fica sempre para cima.
static int ad_lado_min(int t) { return TIPO[t].efeito == EF_LASTRO ? 4 : 1; }
static int ad_lado_max(int t) { return t == D_VAZIO || t == D_DIGITAL ? 1 : TIPO[t].lados; }
// O numero que o lado l mostra ao jogador: o do Vazio e o 0; o do Digital,
// nenhum (LADO_TRACOS: "- -"). t < 0: um dado qualquer (o proprio l).
#define LADO_TRACOS (-1)
static int lado_mostra(int t, int l) { return t == D_VAZIO ? 0 : t == D_DIGITAL ? LADO_TRACOS : l; }
// O mesmo, em texto ("3", "0", "- -"), para os rotulos.
static const char *lado_txt(int t, int l)
{
    static char buf[4][8];
    static int vez;
    int v = lado_mostra(t, l);
    if (v == LADO_TRACOS) return "- -";
    char *s = buf[vez++ & 3];
    snprintf(s, sizeof buf[0], "%d", v);
    return s;
}
static int ad_n_lados(int t) { return ad_lado_max(t) - ad_lado_min(t) + 1; }
// O Digital nao rola: o Reflexivo, o Chumbo, o Avesso e o Papel Bomba no lado
// unico dele dao pane - o visor mostra "BUG", ele vale 0 e a sequencia nao o
// ve (o proximo compara com o de antes dele). Sempre, chegue o adesivo como
// chegar (a loja, o Xerox, o Camelo, o pacote).
static bool ad_buga_digital(int a) { return a == AD_REFLEXIVO || a == AD_CHUMBO || a == AD_AVESSO || a == AD_BOMBA; }
static bool digital_com_bug(const peca_t *p) { return p && p->tipo == D_DIGITAL && ad_buga_digital(ad_no_lado(p, 1)); }
// O lado do avesso: o 1 do d6 e o 6; o 4 do Lastro, o 12.
static int ad_oposto(int t, int lado) { return ad_lado_min(t) + ad_lado_max(t) - lado; }
// O lado l dele chega a ficar para cima? O Quebrado nao rola: mostra sempre
// o numero gravado, e so esse lado leva adesivo (a pedra negativa, ou acima
// de 8, nenhum).
static bool ad_lado_serve(const peca_t *p, int l)
{
    return p->tipo != D_QUEBRADO || l == (int8_t)p->fixo;
}
// Os lados dele que ainda levam adesivo.
static int ad_livres(const peca_t *p)
{
    int n = 0;
    for (int l = ad_lado_min(p->tipo); l <= ad_lado_max(p->tipo); l++) n += ad_lado_serve(p, l) && !ad_no_lado(p, l);
    return n;
}
// Ainda cabe adesivo nele? (um por lado) Do ciclo cosmico, so na Estrela:
// o que ela vira so existe dentro da partida (e nem o premio de 2 jogadores
// cola nele).
static bool ad_cabe(const peca_t *p)
{
    return !cosmo_oculto(p->tipo) && ad_livres(p) > 0;
}
// Quantos lados dele tem o adesivo a.
static int ad_conta(const peca_t *p, int a)
{
    int n = 0;
    for (int l = 1; l <= AD_LADOS; l++) n += ad_no_lado(p, l) == a;
    return n;
}
// Numa bolsa (onde: o lugar de cada dado na partida; NULL fora dela), as
// figurinhas juntadas nos dados com Figurinha (cada um comeca com 1) e as
// Etiquetas coladas: o que a Figurinha e a Etiqueta pagam. O dado comido
// pela Autofagia nao conta.
static int conta_figurinhas(const peca_t *col, const uint8_t *onde, int n)
{
    int s = 0;
    for (int i = 0; i < n; i++)
        if ((!onde || onde[i] != COMIDO) && ad_conta(&col[i], AD_FIGURINHA)) s += 1 + col[i].figurinha;
    return s;
}
static int conta_etiquetas(const peca_t *col, const uint8_t *onde, int n)
{
    int s = 0;
    for (int i = 0; i < n; i++) if (!onde || onde[i] != COMIDO) s += ad_conta(&col[i], AD_ETIQUETA);
    return s;
}
// O quanto vale agora um adesivo que cresce, para quem olha antes de lancar:
// o Fermento (o quanto este dado ja cresceu), a Figurinha e a Etiqueta (o que
// a bolsa col junta; col NULL: a bolsa e desconhecida). -1: nao cresce, ou
// nao se sabe.
static int ad_vale_agora(int a, const peca_t *p, const peca_t *col, const uint8_t *onde, int n)
{
    if (a == AD_FERMENTO) return FERMENTO_CADA * (p->fermento + 1);
    if (!col) return -1;
    if (a == AD_FIGURINHA) return conta_figurinhas(col, onde, n);
    if (a == AD_ETIQUETA) return conta_etiquetas(col, onde, n);
    return -1;
}
// Cabe o adesivo a nele? Um por lado, e no maximo dois Chumbos por dado.
#define CHUMBO_MAX 2
static bool ad_cabe_o(const peca_t *p, int a)
{
    return ad_cabe(p) && (a != AD_CHUMBO || ad_conta(p, AD_CHUMBO) < CHUMBO_MAX);
}

// O Adesivado ja vem com ADESIVADO_N adesivos diferentes, sorteados pela
// raridade (com os pesos do premio), em lados sorteados. No Desafiante, so
// os ja abertos (o Dourado entre eles); fora dele, os que saem no premio. r
// sorteia de 1 a n: o da partida ou o da run.
static bool adesivo_liberado(int a);
static bool adesivado_pode(int a, const uint8_t *ja, int n, bool desafio)
{
    for (int i = 0; i < n; i++) if (ja[i] == a) return false;
    return desafio ? adesivo_liberado(a) : ad_no_premio(a);
}
// O Mais Adesivado: um adesivo em cada um dos 8 lados, sempre os mesmos.
static const uint8_t MAIS_ADESIVADO[8] = { AD_AVESSO, AD_TRANSPARENTE, AD_PATINHO, AD_ETIQUETA,
                                           AD_SELO, AD_REMENDO, AD_CONFETE, AD_ELETRONICO };
// A Colcha de Retalhos vem com um Remendo em cada um dos tres lados baixos.
static void colcha_remenda(peca_t *p)
{
    for (int l = 1; l <= 3; l++) ad_cola(p, l, AD_REMENDO);
}
// O Camelo fora do Desafiante (o modo 2 jogadores): a partida e uma so, entao
// ele ja chega com a banca armada - cada lado vazio com um adesivo sorteado
// entre os que saem no premio, todos com a mesma chance. r sorteia de 1 a n.
static void camelo_enche(peca_t *p, int (*r)(int))
{
    int total = 0;
    for (int a = AD_NADA + 1; a < AD_N; a++) total += ad_no_premio(a);
    if (!total) return;
    for (int l = ad_lado_min(p->tipo); l <= ad_lado_max(p->tipo); l++) {
        if (ad_no_lado(p, l) != AD_NADA) continue;
        int x = r(total) - 1, a = AD_NADA + 1;
        for (; a < AD_N; a++) if (ad_no_premio(a) && x-- == 0) break;
        if (a < AD_N) ad_cola(p, l, a);
    }
}
static void adesiva(peca_t *p, int (*r)(int), bool desafio)
{
    if (p->tipo == D_MAIS_ADESIVADO) {
        for (int l = 1; l <= 8; l++) ad_cola(p, l, MAIS_ADESIVADO[l - 1]);
        return;
    }
    static const int PESO[4] = { 8, 4, 2, 1 };
    uint8_t ja[ADESIVADO_N] = { 0 };
    for (int n = 0; n < ADESIVADO_N; n++) {
        int total = 0;
        for (int a = AD_NADA + 1; a < AD_N; a++) total += adesivado_pode(a, ja, n, desafio) ? PESO[RAR_ADESIVO[a]] : 0;
        int livres[AD_LADOS], nl = 0;
        for (int l = ad_lado_min(p->tipo); l <= ad_lado_max(p->tipo) && l <= AD_LADOS; l++)
            if (!ad_no_lado(p, l)) livres[nl++] = l;
        if (!total || !nl) return;
        int x = r(total) - 1, a = AD_NADA + 1;
        for (; a < AD_N; a++) {
            if (!adesivado_pode(a, ja, n, desafio)) continue;
            if ((x -= PESO[RAR_ADESIVO[a]]) < 0) break;
        }
        if (a >= AD_N) return;
        ad_cola(p, livres[r(nl) - 1], a);
        ja[n] = (uint8_t)a;
    }
}

// O segredo do Adesivado: com os seis lados cheios (a colagem que encheu o
// ultimo), ele vira o Mais Adesivado - um d8 novo, com os oito adesivos dele
// no lugar dos que tinha. Devolve se virou.
static bool adesivado_cheio(const peca_t *p)
{
    if (p->tipo != D_ADESIVADO) return false;
    for (int l = 1; l <= 6; l++) if (!ad_no_lado(p, l)) return false;
    return true;
}
static bool vira_mais_adesivado(peca_t *p)
{
    if (!adesivado_cheio(p)) return false;
    peca_t n = { .tipo = D_MAIS_ADESIVADO };
    adesiva(&n, NULL, false);
    *p = n;
    return true;
}

// O Adesivado de amostra, para a colecao e o detalhe (la nao se sorteia).
static peca_t adesivado_amostra(void)
{
    peca_t p = { .tipo = D_ADESIVADO };
    ad_cola(&p, 2, AD_CONFETE);
    ad_cola(&p, 4, AD_ELETRONICO);
    ad_cola(&p, 5, AD_LOBO);
    return p;
}

// ---------------------------------------------------------------------------
// O desenho: o simbolo, o adesivo solto e os selinhos da borda
// ---------------------------------------------------------------------------
// O que o adesivo faz, curto: na colecao (na fonte do texto), na dica do
// mouse e no card de novidade.
static const char *const AD_TEXTO[AD_N] = {
    [AD_CHUMBO]       = "O dado tira o lado do Chumbo um terço das vezes.",
    [AD_REFLEXIVO]    = "Tirando este lado, o dado rola de novo e pontua o segundo lance.",
    [AD_CONFETE]      = "Tirando este lado, se o dado terminar válido: +4 pontos.",
    [AD_ELETRONICO]   = "Tirando este lado, se o dado terminar válido: pontua x2.",
    [AD_TRANSPARENTE] = "Tirando este lado, a sequência não vê o dado: ele não cai e o próximo compara com o de antes dele.",
    [AD_DOURADO]      = "Tirando este lado: +1 moeda.",
    [AD_LOBO]         = "Tirando este lado: -2 pontos para o oponente.",
    [AD_REMENDO]      = "Este lado tira 2 a mais: um 3 vira 5.",
    [AD_RASPADINHA]   = "Tirando este lado, se o dado terminar válido: +10 pontos, e o adesivo sai do dado.",
    [AD_FERMENTO]     = "Tirando este lado, se o dado terminar válido: +1, e a cada vez ele cresce (+2, +3...).",
    [AD_BIS]          = "Tirando este lado: na próxima rodada, a sua sequência leva 1 dado a mais.",
    [AD_MIRA]         = "Tirando este lado, se o dado terminar válido: anula o menor dado válido do oponente.",
    [AD_AVESSO]       = "Tirando este lado, o dado vira para o lado oposto.",
    [AD_GORJETA]      = "Tirando este lado: o oponente te paga 4 fichas, fora do pote.",
    [AD_SELO]         = "Tirando este lado, o dado fica lacrado: no próximo lance, se terminar válido, +5 pontos.",
    [AD_FRAGIL]       = "Tirando este lado: válido, +6 pontos; anulado, o dado quebra.",
    [AD_ESTRELINHA]   = "Tirando este lado: +2 pontos por dado válido da sua sequência.",
    [AD_CORRETIVO]    = "Tirando este lado, o dado pontua mas não sobe a régua da sequência.",
    [AD_IMANTADO]     = "Tirando este lado: se um vizinho na sequência tirar o mesmo número, os dois pontuam x2.",
    [AD_POSTIT]       = "Tirando este lado, o próximo dado rola duas vezes e fica com o maior.",
    [AD_HOLOGRAFICO]  = "Tirando este lado, copia os adesivos dos seus outros dados que agiram na rodada.",
    [AD_PURPURINA]    = "Tirando este lado, se o dado terminar válido: +3 pontos por adesivo seu que agiu na rodada.",
    [AD_VELCRO]       = "Tirando este lado, o dado volta para a sua mão na rodada seguinte.",
    [AD_RATOEIRA]     = "Tirando este lado, se o dado terminar anulado: +2 pontos.",
    [AD_FIGURINHA]    = "Tirando este lado, se o dado terminar válido: +1 por figurinha juntada nesta partida. O dado começa com 1 figurinha e junta mais 1 a cada vez que paga: +1, +2, +3...",
    [AD_PATINHO]      = "Se o dado terminar válido: neste lado, -2 pontos; em qualquer outro, +2.",
    [AD_ETIQUETA]     = "Tirando este lado, se o dado terminar válido: +1 por Etiqueta colada nos dados da sua bolsa (ela também conta). Não cresce na partida: só com mais Etiquetas.",
    [AD_BILHETE]      = "Tirando este lado, se o dado terminar válido: os bônus dos seus dados válidos valem em dobro.",
    [AD_NOTA_DEZ]     = "Tirando este lado, o dado vira para o lado mais alto.",
    [AD_CARBONO]      = "Tirando este lado, o dado copia o número do seu último dado válido.",
    [AD_BOMBA]        = "Tirando este lado, o dado rola de novo e pontua a soma dos dois lances.",
    [AD_IMPERMEAVEL]  = "Tirando este lado, o dado ganha uma bolha: não pode ser anulado, roubado nem destruído.",
    [AD_LENTICULAR]   = "Tirando este lado: válido, pontua x2; anulado, -4 no seu placar.",
    [AD_NEON]         = "Tirando este lado, se o dado terminar válido: +2 pontos por adesivo colado neste dado.",
    [AD_INFECTADO]    = "Tirando este lado, o Infectado se espalha para um dado da sua bolsa. Válido: +3 pontos.",
    [AD_BARRO]        = "Tirando este lado, suja um dado do oponente: o lado sujo tira 2 pontos dele.",
    [AD_SUJEIRA]      = "O barro do oponente: tirando este lado, -2 no seu placar.",
    [AD_CHICLETE]     = "Tirando este lado, o dado gruda: na próxima rodada, abre a sua sequência com esse número.",
    [AD_MASSINHA]     = "Tirando este lado, o lado mais baixo do dado sem adesivo ganha um Remendo, para sempre.",
    [AD_CARIMBO]      = "Tirando este lado, o adesivo do próximo dado da sequência age duas vezes.",
    [AD_DUPLA]        = "Tirando este lado, o adesivo do lado oposto do dado também age.",
    [AD_CASCA]        = "Tirando este lado, o 4º dado do oponente escorrega: rola duas vezes e fica o menor.",
    [AD_CORRENTE]     = "Tirando este lado, se válido: +3, e mais +3 por adesivo seu que agiu antes dela.",
    [AD_DINAMITE]     = "Cada lance que não cai aqui põe +2 no pavio. Tirando este lado, se terminar válido: paga o pavio.",
    [AD_BUSSOLA]      = "Tirando este lado, o próximo dado sem adesivo rola de novo: fica o 2º se cair em adesivo ou for maior.",
    [AD_MOLDURA]      = "Tirando este lado, os adesivos dos lados vizinhos (o número de baixo e o de cima) também agem. Remendo vizinho: +2 neste lado.",
    [AD_XEROX]        = "Tirando este lado, o adesivo do lado oposto ganha uma cópia, para sempre, em outro dado seu.",
    [AD_COLEIRA]      = "Tirando este lado: se o oponente roubar ou anular este dado, ele perde 4 no placar.",
    [AD_TIQUETE]      = "Tirando este lado, se a sua sequência tiver 4 dados válidos: +5.",
};
// Os detalhes, as excecoes e os casos especiais: na colecao, embaixo do
// texto, na fonte miuda e apagada (NULL: nada a mais).
static const char *const AD_DETALHE[AD_N] = {
    [AD_CHUMBO]       = "Nos outros dois terços, rola normal (e ainda pode tirar esse lado). No máximo dois Chumbos por dado: com dois, cada um sai um terço das vezes.",
    [AD_REFLEXIVO]    = "Rola de novo uma vez só.",
    [AD_ELETRONICO]   = "Soma com os outros multiplicadores.",
    [AD_TRANSPARENTE] = "Como a Ponte: não cai pela sequência nem derruba o de antes. Outro dado ainda pode anular ou roubar.",
    [AD_DOURADO]      = "Válido ou anulado. A moeda entra com o saque da mesa vencida.",
    [AD_LOBO]         = "Válido ou anulado.",
    [AD_REMENDO]      = "O número novo conta na sequência e nos poderes do dado: no Explosivo, o 6 vira 8 e explode.",
    [AD_FERMENTO]     = "O dado guarda o quanto cresceu, a run inteira.",
    [AD_BIS]          = "Válido ou anulado. Com o Estojo de Lápis, 6 dados. Dois Bis na mesma rodada ainda dão 1 só.",
    [AD_AVESSO]       = "No d6, o 1 vira 6; no d20, o 1 vira 20.",
    [AD_GORJETA]      = "Válido ou anulado.",
    [AD_SELO]         = "Lacra válido ou anulado. No próximo lance, vale cair em qualquer lado; o lacre se rompe valendo ou não, e tirando o Selo de novo, lacra outra vez.",
    [AD_FRAGIL]       = "Quebrado, vira um Quebrado com o número que tirou: pontua esse número uma vez e sai da bolsa. Com a bolha do Impermeável, não quebra.",
    [AD_ESTRELINHA]   = "Contando ele mesmo.",
    [AD_CORRETIVO]    = "O próximo só precisa ser igual ou maior que o dado válido de antes dele. Como a Ponte, mas o dado com o Corretivo ainda cai se sair menor.",
    [AD_IMANTADO]     = "Com os dois vizinhos iguais, os três pontuam x2. Soma com os outros multiplicadores.",
    [AD_POSTIT]       = "O Viciado rola os dois dados duas vezes e fica com o maior de todos. Com a Casca de Banana do oponente no mesmo dado, os dois se anulam.",
    [AD_HOLOGRAFICO]  = "Como se fossem dele: o Confete dá +4, o Eletrônico dobra este dado. Anulado, a Ratoeira dá o queijo. Não copia o que age quando o dado cai (Chumbo, Reflexivo, Avesso, Remendo, Post-it, Barro, Massinha, o germe do Infectado...). Não quebra pelo Frágil dos outros.",
    [AD_PURPURINA]    = "Ela junto. Os que agem no pouso também contam.",
    [AD_VELCRO]       = "Válido ou anulado. Ele entra como um dos dados da compra, em vez de ir para fora.",
    [AD_RATOEIRA]     = "Vale até anulado pela sequência. Se foi o oponente que o anulou com um poder, a ratoeira fecha: o maior dado válido dele é anulado.",
    [AD_FIGURINHA]    = "As figurinhas de todos os seus dados com Figurinha somam: qualquer um deles paga o total. Duas Figurinhas no mesmo dado contam como uma. Na partida seguinte, cada dado volta a 1 figurinha.",
    [AD_ETIQUETA]     = "Com uma na bolsa, todo pacote de adesivos traz também uma Etiqueta.",
    [AD_BILHETE]      = "Os pontos de bônus dos poderes e dos adesivos, não o número que os dados tiraram.",
    [AD_NOTA_DEZ]     = "No d6, o 6; no d20, o 20 (com o Remendo lá, 2 a mais). Vira uma vez só: o adesivo do lado mais alto age no fim da rodada, mas não faz virar de novo.",
    [AD_CARBONO]      = "Igual não cai: a sequência não o anula (um poder ainda pode). O primeiro da sequência não tem o que copiar e fica com o que tirou.",
    [AD_BOMBA]        = "Explode uma vez só: o adesivo do lado do segundo lance age no fim da rodada, mas não faz rolar de novo.",
    [AD_IMPERMEAVEL]  = "A bolha fica até o fim da partida. Nem pela sequência. Um ataque que mire nele bate na bolha e não passa para outro dado; o Barro e a Casca de Banana do oponente não pegam nele. Nem roubado: o roubo bate na bolha, e o Segurança não vai no lugar.",
    [AD_LENTICULAR]   = "O x2 soma com os outros multiplicadores.",
    [AD_NEON]         = "Ele junto: com 6 adesivos, +12. A Sujeira também conta.",
    [AD_INFECTADO]    = "Espalha assim que o dado cai, válido ou anulado, mesmo se o oponente correr: um Infectado novo gruda num lado livre de um dado sorteado (pode ser este). Os novos ficam para sempre e também se espalham. Os +3 vêm no fim da rodada.",
    [AD_BARRO]        = "Suja assim que o dado cai, válido ou anulado, mesmo se o oponente correr: um lado livre de um dado sorteado da bolsa dele vira Sujeira, para sempre. Com a bolha do Impermeável, o barro não gruda.",
    [AD_SUJEIRA]      = "Válido ou anulado. Não sai mais do dado. O Neon conta a Sujeira como adesivo do dado; a Purpurina e o Holográfico, não.",
    [AD_CHICLETE]     = "Gruda assim que o dado cai, válido ou anulado, mesmo se alguém correr; na próxima, entra sem rolar e é sempre válido. Depois desgruda, volta a rolar normal e pode grudar de novo. Só um dado gruda por rodada. Número baixo é começo seguro; alto vale mais, mas sobe a régua.",
    [AD_MASSINHA]     = "Molda assim que o dado cai, válido ou anulado, mesmo se o oponente correr: um 1 passa a tirar 3. Com todos os lados cheios, não faz nada.",
    [AD_CARIMBO]      = "Cada vez com a regra dele: o Confete dá +8 se o dado terminar válido; o Barro suja 2 lados; o Eletrônico conta duas vezes. Os que mexem no lance (Chumbo, Avesso, Post-it...) não repetem.",
    [AD_DUPLA]        = "Age como se estivesse para cima (no d6: o 1 e o 6, o 2 e o 5, o 3 e o 4). Os que mexem no lance (Chumbo, Avesso, Remendo, Post-it...) e o Patinho Feio, não.",
    [AD_CORRENTE]     = "Cada adesivo é um elo: com 3 agindo antes dela, +12. Ponha no fim da fila: no 4º dado, conta tudo o que agiu nos três de antes. O que o Carimbo e a Dupla Face fizeram agir de novo também conta. Copiada, paga o que ela pagou.",
    [AD_DINAMITE]     = "O pavio vale a partida (até +30) e é um por dado. Tirando este lado e anulado, o pavio apaga sem pagar. No d2 explode quase sempre, com pouco; no d20, raramente, com muito.",
    [AD_BUSSOLA]      = "Qualquer adesivo serve, mesmo com número menor. Se o 2º lance cair sem adesivo e for menor, fica o 1º. Só age se o próximo dado tiver adesivo em algum lado. O lance que não fica cai ao lado. A Casca de Banana do oponente vence a Bússola.",
    [AD_MOLDURA]      = "Massinha, Barro, Chiclete, Xerox e o contágio do Infectado agem assim que o dado cai. Dois Remendos vizinhos: +4; duas Cascas, duas. Não agem: os que mexem no lance (Chumbo, Avesso, Post-it...), Patinho Feio, Dupla Face, Holográfico, Purpurina, Carimbo, outra Moldura.",
    [AD_XEROX]        = "Copia assim que o dado cai, válido ou anulado. Copia o que houver lá, até a Sujeira do oponente. Sem adesivo do outro lado, ou sem lado livre na bolsa, nada. Não copia outro Xerox.",
    [AD_COLEIRA]      = "Vale contra os ataques do oponente (Caridoso, Gatuno, Laser, Carrasco, Mira...): o ataque acontece, e quem fez perde 4 no placar. Cair pela sequência não conta.",
    [AD_TIQUETE]      = "Conta todos os seus dados válidos no fim da rodada, este incluído. Com o Bis (5 dados), bastam 4 valendo.",
    [AD_CASCA]        = "Válido ou anulado. Com duas cascas, o 3º também; com três, o 2º; com quatro, o 1º. Se ele ainda vai jogar, escorrega no lance (o Post-it dele anula a casca); se já jogou, rola de novo no fim da rodada. Sem o 4º dado, nada. A bolha do Impermeável segura a casca.",
};

// Quando o adesivo age, na etiqueta da dica e de quem o escolhe (a loja, o
// pacote, a Colecao e a lista de adesivos ao passar o mouse num dado): na
// queda do dado; so se o dado terminar valido com o lado dele; caindo no
// lado dele, e o que faz muda se o dado terminar valido ou anulado; ou
// caindo no lado dele, mas agindo em todo lance (o Patinho Feio e a
// Dinamite). Conferido em desfecho/adesivos_fim.inc e adesivos_pouso.inc.
// O Tiquete de Metro fica sem etiqueta (AQ_SEM): paga ate com o proprio
// dado anulado, com 5 ou 6 dados, e nenhuma das quatro diz isso.
enum { AQ_QUEDA, AQ_VALIDO, AQ_LADO, AQ_TODOS, AQ_SEM };
static int ad_quando(int a)
{
    switch (a) {
    case AD_PATINHO: case AD_DINAMITE:
        return AQ_TODOS;
    case AD_FRAGIL: case AD_LENTICULAR: case AD_RATOEIRA: case AD_INFECTADO: case AD_IMANTADO:
        return AQ_LADO;
    case AD_CONFETE: case AD_ELETRONICO: case AD_RASPADINHA: case AD_FERMENTO: case AD_MIRA: case AD_PURPURINA:
    case AD_FIGURINHA: case AD_ETIQUETA: case AD_BILHETE: case AD_NEON: case AD_CORRENTE:
        return AQ_VALIDO;
    case AD_TIQUETE:
        return AQ_SEM;
    default:
        return AQ_QUEDA;
    }
}
static const char *const AD_QUANDO[5] = {
    [AQ_QUEDA]  = "Atua na queda do dado",
    [AQ_VALIDO] = "Ativa se o dado terminar válido com este lado",
    [AQ_LADO]   = "Ativa se cair neste lado",
    [AQ_TODOS]  = "Ativa se cair neste lado, mas atua em todos os lados",
    [AQ_SEM]    = "",
};
static const char *ad_quando_txt(int a) { return a > AD_NADA && a < AD_N ? AD_QUANDO[ad_quando(a)] : ""; }
static bool ad_tem_quando(int a) { return *ad_quando_txt(a) != 0; }
// A etiqueta do quando, em (x, y) (o alto da linha) ou centrada em cx; devolve
// a largura. Sem etiqueta (o Tiquete), nao desenha nada e nao ocupa lugar.
#define AD_QUANDO_H 14                           // a altura da linha da etiqueta
static int ad_quando_h(int a) { return ad_tem_quando(a) ? AD_QUANDO_H : 0; }
static int ad_quando_w(int a) { return ad_tem_quando(a) ? gfx_largura(ad_quando_txt(a), GFX_MIUDO) + 8 : 0; }
static int ad_quando_selo(int x, int y, int a) { return ad_tem_quando(a) ? ui_selo(x, y, ad_quando_txt(a), C_LATAO, GFX_MIUDO) : 0; }
static int ad_quando_selo_c(int cx, int y, int a) { return ad_tem_quando(a) ? ui_selo_c(cx, y, ad_quando_txt(a), C_LATAO, GFX_MIUDO) : 0; }

// As tres massinhas de modelar da Massinha (o simbolo, a face e a bolota
// que voa): o vermelho, o amarelo e o azul, cada um com o tom escuro.
static const uint16_t MASSA[3][2] = { { RGB(190, 56, 60), RGB(118, 30, 38) }, { RGB(246, 222, 132), RGB(228, 194, 106) },
                                      { RGB(96, 134, 196), RGB(56, 86, 150) } };

// O simbolo em pixels de s x s; o Confete sao pontinhos de cores.
static void ad_icone(int x, int y, int a, int s, uint16_t c)
{
    if (a == AD_CONFETE) {
        static const int8_t P[7][2] = { {1,0}, {5,1}, {3,2}, {0,4}, {6,4}, {2,6}, {5,6} };
        static const uint16_t K[7] = { RGB(228, 194, 106), RGB(96, 134, 196), RGB(118, 30, 38), RGB(88, 152, 84),
                                       RGB(190, 56, 60), RGB(102, 74, 138), RGB(56, 86, 150) };
        for (int i = 0; i < 7; i++) gfx_rect(x + P[i][0] * s, y + P[i][1] * s, s, s, K[i]);
        return;
    }
    if (a <= AD_NADA || a >= AD_N) return;
    // Os de varias cores (fora do cinza da mao): o Holografico muda de cor em
    // faixas; a Purpurina, um brilho de cada cor; o Imantado, as pontas de
    // metal; a Ratoeira, o queijo sobre a tabua; a Figurinha, o jogador no
    // cromo; o Patinho Feio, o bico.
    static const uint16_t ARCO[6] = { RGB(208, 98, 108), RGB(246, 222, 132), RGB(88, 152, 84),
                                      RGB(96, 182, 198), RGB(96, 134, 196), RGB(150, 112, 160) };
    bool cores = c == ADESIVO[a].tinta;
    // O Neon grande brilha: um halo do tubo em volta de cada ponto, antes, que
    // respira - cresce e acende, encolhe e escurece.
    float neon = cores && a == AD_NEON ? 0.5f + 0.5f * sinf(t_relogio * 4.2f) : 0;   // (so o Neon le o relogio)
    if (cores && a == AD_NEON && s >= 2) {
        int e = neon > 0.45f ? 2 : 1;
        for (int j = 0; j < 7; j++)
            for (int i = 0; i < 7; i++)
                if (ADESIVO[a].ic[j][i] == '#') gfx_rect(x + i * s - e, y + j * s - e, s + 2 * e, s + 2 * e, neon > 0.7f ? C_VINHO_CLR : C_VINHO);
    }
    for (int j = 0; j < 7; j++)
        for (int i = 0; i < 7; i++) {
            if (ADESIVO[a].ic[j][i] != '#') {
                if (cores && ADESIVO[a].ic[j][i] == 'o') gfx_rect(x + i * s, y + j * s, s, s, C_VENTO);   // o vidro da bolha
                if (cores && ADESIVO[a].ic[j][i] == 'w') gfx_rect(x + i * s, y + j * s, s, s, C_BRANCO);  // o olho do germe
                if (cores && a == AD_DUPLA && i <= 2 && ADESIVO[a].ic[j][i] == '.') gfx_rect(x + i * s, y + j * s, s, s, C_MARFIM);   // o pip do 1
                continue;
            }
            uint16_t k = c;
            if (cores && a == AD_HOLOGRAFICO) k = ARCO[(i + j) % 6];
            else if (cores && a == AD_PURPURINA) k = j <= 2 && i <= 2 ? RGB(246, 222, 132) : j <= 3 ? C_BRANCO : i <= 3 ? RGB(226, 164, 168) : RGB(246, 222, 132);
            else if (cores && a == AD_IMANTADO && j < 2) k = RGB(204, 194, 172);
            else if (cores && a == AD_RATOEIRA && j < 5) k = RGB(246, 222, 132);
            else if (cores && a == AD_FIGURINHA && j >= 2 && j <= 4 && i >= 2 && i <= 4) k = RGB(190, 56, 60);
            else if (cores && a == AD_PATINHO && j == 2 && i < 2) k = RGB(238, 162, 74);     // o bico
            else if (cores && a == AD_BOMBA && abs(i - 3) <= 1 && abs(j - 3) <= 1) k = C_FOGO;   // o estouro
            else if (cores && a == AD_IMPERMEAVEL && i == 2 && j >= 2 && j <= 3) k = C_BRANCO;   // o brilho da bolha
            else if (cores && a == AD_LENTICULAR && j == 3 && i >= 2 && i <= 4) k = i == 3 ? C_EBANO : C_AZUL;   // a iris
            else if (cores && a == AD_NOTA_DEZ && i >= 4) k = C_AMARELO;                       // o zero, de ouro
            else if (cores && a == AD_NEON && neon < 0.25f) k = C_VINHO_CLR;                  // o tubo no fundo do pulso
            else if (cores && a == AD_INFECTADO && (i % 6 == 0 || j % 6 == 0)) k = C_REAL;    // as pontas dos espinhos, mais claras
            else if (cores && a == AD_BARRO && ((i == 2 && j == 2) || (i == 3 && j == 3))) k = RGB(190, 156, 86);   // o barro molhado brilha
            else if (cores && a == AD_SUJEIRA && j >= 4) k = RGB(78, 46, 30);                 // os pingos escorrendo
            else if (cores && a == AD_MASSINHA) k = MASSA[((i + j + 1) / 2) % 3][i + j > 7];  // a massinha torcida
            else if (cores && a == AD_CASCA && (j == 0 || j == 6 || (j == 5 && i == 3))) k = RGB(106, 86, 44);   // o cabinho e as pontas
            else if (cores && a == AD_CASCA && j >= 4) k = RGB(228, 194, 106);                  // as tiras, na sombra
            else if (cores && a == AD_CARIMBO && j <= 2) k = RGB(120, 78, 50);                  // o cabo de madeira
            else if (cores && a == AD_DUPLA) {                // o 1 no preto e o 6 no marfim
                if (i <= 2) continue;
                k = C_EBANO;
            }
            gfx_rect(x + i * s, y + j * s, s, s, k);
            if (cores && a == AD_NEON && s >= 3 && neon > 0.3f) gfx_rect(x + i * s + s / 2, y + j * s + s / 2 - 1, 1, 1, C_BRANCO);   // o filamento
        }
}

// Retangulo de cantos aparados, cheio e so a borda.
static void ad_caixa(int x, int y, int w, int h, uint16_t c)
{
    gfx_rect(x + 1, y, w - 2, h, c);
    gfx_rect(x, y + 1, w, h - 2, c);
}
static void ad_caixa_borda(int x, int y, int w, int h, uint16_t c)
{
    gfx_rect(x + 1, y, w - 2, 1, c); gfx_rect(x + 1, y + h - 1, w - 2, 1, c);
    gfx_rect(x, y + 1, 1, h - 2, c); gfx_rect(x + w - 1, y + 1, 1, h - 2, c);
}

// O adesivo solto (loja, tela do lado, voando), no mesmo acabamento dos
// dados: o vinil em rampa da cor dele, claro em cima a esquerda e escuro
// embaixo a direita, com a passagem pontilhada; a borda branca do recorte
// tambem em rampa; contorno escuro, sombra pontilhada na mesa e o simbolo
// com uma sombra de um pixel no vinil. A ponta de baixo descola e mostra o
// verso. s: o tamanho de cada pixel do simbolo; descola (0..1): o quanto a
// ponta levanta.
static float bayer(int x, int y);
static void rampa_de(uint16_t c, uint16_t *r);
static uint16_t tom_rampa(const uint16_t *r, float l, int x, int y);
static bool ad_solto_novo(int cx, int cy, int a, int s, float descola);   // o recorte do estilo novo (adesivo_novo.inc)
static void ad_solto_d(int cx, int cy, int a, int s, float descola)
{
    if (ad_solto_novo(cx, cy, a, s, descola)) return;
    const adesivo_t *d = &ADESIVO[a];
    int w = 7 * s + 6 * (s > 1 ? 2 : 1), X = cx - w / 2 - 1, Y = cy - w / 2 - 1, W = w + 2;
    int p = s + 3 + (int)(descola * (2 * s + 3));    // a ponta descolando
    bool vidro = d->fundo == AD_SEM_FUNDO;
    uint16_t rb[4], rf[4], rf2[4];
    rampa_de(C_MARFIM, rb);
    rampa_de(vidro ? d->luz : d->fundo, rf);
    rampa_de(C_MARFIM_S, rf2);                          // a Dupla Face: a outra metade
    ui_sombra(X, Y, W, W);
    for (int j = 0; j < W; j++)
        for (int i = 0; i < W; i++) {
            bool canto = (i == 0 || i == W - 1) && (j == 0 || j == W - 1);
            if (canto || (W - 1 - i) + (W - 1 - j) < p) continue;   // o canto aparado e a ponta solta
            float l = 0.8f - 0.7f * (i + j) / (2.0f * (W - 1));      // a luz de cima, a esquerda
            int px = X + i, py = Y + j;
            uint16_t c;
            if (i < 2 || j < 2 || i >= W - 2 || j >= W - 2) c = tom_rampa(rb, l * 0.5f + 0.45f, px, py);   // a borda
            else if (vidro) c = i == 2 || j == 2 || i == W - 3 || j == W - 3 ? d->luz : C_FELTRO_ESC;
            else c = tom_rampa(a == AD_DUPLA && i >= W / 2 ? rf2 : rf, a == AD_DUPLA && i >= W / 2 ? l + 0.25f : l, px, py);
            gfx_pixel(px, py, c);
        }
    // O contorno escuro em volta do recorte, e na dobra da ponta.
    gfx_rect(X + 1, Y - 1, W - 2, 1, C_BARRA);
    gfx_rect(X - 1, Y + 1, 1, W - 2, C_BARRA);
    gfx_rect(X + 1, Y + W, W - 1 - p, 1, C_BARRA);       // ate onde a ponta solta comeca
    gfx_rect(X + W, Y + 1, 1, W - 1 - p, C_BARRA);
    gfx_pixel(X, Y, C_BARRA); gfx_pixel(X + W - 1, Y, C_BARRA); gfx_pixel(X, Y + W - 1, C_BARRA);
    // O simbolo, com a sombra de um pixel no vinil (o desenho impresso).
    int ix = cx - 7 * s / 2, iy = cy - 7 * s / 2;
    if (!vidro) ad_icone(ix + 1, iy + 1, a, s, rf[0]);
    ad_icone(ix, iy, a, s, d->tinta);
    // A ponta solta, dobrada sobre o proprio adesivo: o verso do vinil (a
    // ponta, em cima a esquerda do canto), a dobra clara e, do lado de fora
    // da dobra, a beira escura sobre a mesa.
    for (int j = W - p; j < W; j++)
        for (int i = W - p; i < W; i++) {
            int t = (i - (W - p)) + (j - (W - p)), px = X + i, py = Y + j;
            if (t < p - 1) gfx_pixel(px, py, i == W - p || j == W - p ? C_BARRA : tom_rampa(rb, -0.1f - 0.8f * t / p, px, py));
            else if (t == p - 1) gfx_pixel(px, py, descola > 0 ? C_BRANCO : rb[2]);
            else if (t == p) gfx_pixel(px, py, C_BARRA);
        }
}

// Um selinho da borda: a pilula na cor do adesivo com o numero do lado.
// O texto da pilula: o numero do lado ("- -" no lado sem numero do Digital).
static void ad_pilula_txt(char s[4], int lado)
{
    if (lado == LADO_TRACOS) snprintf(s, 4, "- -");
    else snprintf(s, 4, "%d", lado);
}
static int ad_pilula_w(int lado)
{
    char s[4];
    ad_pilula_txt(s, lado);
    return gfx_largura(s, GFX_MIUDO) + 5;
}
static bool ad_pilula_nova(int a, uint16_t *borda, uint16_t *fundo, uint16_t *tinta);   // adesivo_novo.inc
static void ad_pilula(int cx, int cy, int a, int lado, bool aceso)
{
    const adesivo_t *d = &ADESIVO[a];
    char s[4];
    ad_pilula_txt(s, lado);
    int w = ad_pilula_w(lado), h = 9, x = cx - w / 2, y = cy - h / 2;
    uint16_t borda = d->luz, fundo = d->fundo == AD_SEM_FUNDO ? C_FELTRO_ESC : d->fundo, tinta = d->tinta;
    ad_pilula_nova(a, &borda, &fundo, &tinta);
    gfx_rect(x + 1, y + 2, w, h, C_SOMBRA);
    if (aceso) ad_caixa(x - 1, y - 1, w + 2, h + 2, C_BRANCO);
    ad_caixa(x, y, w, h, borda);
    ad_caixa(x + 1, y + 1, w - 2, h - 2, fundo);
    gfx_texto(x + 3, y - 2, s, tinta, GFX_MIUDO, false);
}

// Os selinhos de um dado parado (mao, bolsa, loja): em fila na beira de
// baixo, cada um com o numero do seu lado; mais de 4, "+N". Pequeno demais
// para numero, so pontinhos da cor. 'aceso': o lado que pisca (0: nenhum).
static void ad_selos(float cx, float cy, float r, const peca_t *p, int aceso)
{
    int lados[AD_LADOS], n = 0;
    for (int l = 1; l <= AD_LADOS; l++) if (ad_no_lado(p, l)) lados[n++] = l;
    if (!n) return;
    if (r < 12) {                                // miudo: um ponto por adesivo
        int x = (int)cx - (n * 4 - 1) / 2, y = (int)(cy + r * 0.8f);
        for (int i = 0; i < n && i < 5; i++, x += 4) {
            gfx_rect(x, y, 3, 3, ADESIVO[ad_no_lado(p, lados[i])].luz);
            gfx_pixel(x + 1, y + 1, ADESIVO[ad_no_lado(p, lados[i])].fundo == AD_SEM_FUNDO ? C_FELTRO_ESC
                                                                                         : ADESIVO[ad_no_lado(p, lados[i])].fundo);
        }
        return;
    }
    int m = n > 4 ? 3 : n, tot = 0, ws[4];
    for (int i = 0; i < m; i++) { ws[i] = ad_pilula_w(lado_mostra(p->tipo, lados[i])); tot += ws[i] + 1; }
    char mais[12] = "";
    if (n > m) { snprintf(mais, sizeof mais, "+%d", n - m); tot += gfx_largura(mais, GFX_MIUDO) + 2; }
    int x = (int)cx - tot / 2, y = (int)(cy + r * 0.85f);
    for (int i = 0; i < m; i++) {
        ad_pilula(x + ws[i] / 2, y, ad_no_lado(p, lados[i]), lado_mostra(p->tipo, lados[i]), lados[i] == aceso);
        x += ws[i] + 1;
    }
    if (mais[0]) {
        gfx_texto(x + 2, y - 5, mais, C_SOMBRA, GFX_MIUDO, false);
        gfx_texto(x + 1, y - 6, mais, C_MARFIM, GFX_MIUDO, false);
    }
}

// O lacre de cera que o Selo deixa no dado, de raio r, centrado em (x, y):
// a cera escorrida em volta, o carimbo afundado no meio e um brilho. lado:
// so uma metade (-1 a esquerda, 1 a direita: o lacre rompendo); 0, inteiro.
static const uint16_t CERA[3] = { RGB(118, 30, 38), RGB(190, 56, 60), RGB(226, 164, 168) };
static void lacre_cera(int x, int y, int r, int lado)
{
    for (int dy = -r - 1; dy <= r + 1; dy++)
        for (int dx = -r - 1; dx <= r + 1; dx++) {
            if ((lado < 0 && dx > 0) || (lado > 0 && dx < 0)) continue;
            int d2 = dx * dx + dy * dy;
            bool gota = d2 <= (r + 1) * (r + 1) && ((dx * 7 + dy * 3 + 64) % 5 == 0);   // a beira escorrida, torta
            if (d2 > r * r && !gota) continue;
            uint16_t c = d2 > (r - 1) * (r - 1) ? CERA[0] : CERA[1];
            if (r >= 4 && ((dx == 0 && dy * dy <= 2) || (dy == 0 && dx * dx <= 2))) c = CERA[0];   // o carimbo, em cruz
            if (dx == -r / 2 && dy == -r / 2 && r >= 3) c = CERA[2];                            // o brilho
            gfx_pixel(x + dx + 1, y + dy + 1, C_SOMBRA);
            gfx_pixel(x + dx, y + dy, c);
        }
}

// A capa do Impermeavel: uma bolha de protecao em volta do dado de raio r,
// nas cores do adesivo - o aro amarelo (o vinil) com a borda azul pontilhada
// por fora (a borda dele), o vidro azul pontilhado por dentro, mais cheio
// junto do aro e com os pontinhos claros do vidro, os dois brilhos de bolha
// (um arco em cima a esquerda, um risco embaixo a direita) e um reflexo que
// da a volta devagar. cresce (0..1): a bolha se formando, do tamanho do dado
// ate o dela, pontilhada no comeco; forte (0..1): segurando um golpe agora -
// o aro engrossa e fica branco, o vidro acende em amarelo; onda (0..1): a
// onda do golpe abrindo para fora.
static float capa_raio(float r) { return r + (r >= 15 ? 7.0f : 3.5f); }   // a bolha cheia, do meio do dado
static void capa_aura(int cx, int cy, float r, float cresce, float forte, float onda)
{
    if (cresce <= 0) return;
    const uint16_t AZUL_CAPA = RGB(96, 134, 196);
    float q = fminf(1, cresce), sobe = 1 - (1 - q) * (1 - q);
    float cheio = capa_raio(r), rr = r + 1 + (cheio - r - 1) * sobe;
    float aro = 0.55f + 0.9f * forte, hr = rr - (r >= 15 ? 2.4f : 1.6f);
    float corre = t_relogio * 1.3f, respira = 0.85f + 0.15f * sinf(t_relogio * 2.1f);
    int lim = (int)(rr + 3 + (onda > 0 ? 14 : 0));
    for (int y = -lim; y <= lim; y++)
        for (int x = -lim; x <= lim; x++) {
            float d = sqrtf((float)(x * x + y * y)), fora = d - rr;
            int px = cx + x, py = cy + y;
            float b = bayer(px, py);
            uint16_t c = 0;
            if (fabsf(fora) < aro) {                              // o aro
                if (b < 0.3f + 0.7f * q) {
                    float an = atan2f((float)y, (float)x), dc = an - corre;
                    dc -= 6.2832f * floorf((dc + 3.1416f) / 6.2832f);   // ate o reflexo que corre
                    c = forte > 0.45f || fabsf(dc) < 0.22f ? C_BRANCO : C_AMARELO;
                }
            } else if (fora > 0 && fora < aro + 1) {               // a borda de fora, azul e pontilhada
                if (b < 0.5f * q) c = forte > 0.45f ? C_AMARELO : AZUL_CAPA;
            } else if (fora < 0 && d > r + 1.2f) {                 // o vidro, so fora do dado
                float an = atan2f((float)y, (float)x);
                bool arco = fabsf(d - hr) < (r >= 15 ? 1.0f : 0.6f) && an > -2.8f && an < -1.9f;   // o brilho de cima
                bool risco = fabsf(d - hr) < 0.6f && an > 0.6f && an < 0.92f;                      // e o de baixo
                if (q > 0.7f && (arco || risco)) {
                    bool ponta = arco && (an < -2.62f || an > -2.08f);
                    if (!ponta || ((px + py) & 1) == 0) c = C_BRANCO;
                } else {
                    float dens = (0.55f * expf((fora + aro) * 0.5f) * respira + 0.55f * forte) * q;
                    if (b < dens) c = forte > 0.3f ? C_AMARELO : AZUL_CAPA;
                    else if (b > 1 - 0.05f * q) c = C_VENTO;           // os pontinhos claros do vidro
                }
            }
            if (c) gfx_pixel(px, py, c);
            else if (onda > 0 && onda < 1 && fabsf(d - (rr + 2 + onda * 12)) < 0.6f && ((px + py) & 1) == 0)
                gfx_pixel(px, py, onda < 0.5f ? C_AMARELO : C_OURO);   // a onda do golpe
        }
}

// O som de colar um adesivo na loja, e o de cada um quando age.
static int som_cola(void) { return SOM_AD_COLA; }
static int som_adesivo(int a)
{
    static const uint8_t SOM[AD_N] = {
        [AD_CHUMBO] = SOM_AD_CHUMBO, [AD_REFLEXIVO] = SOM_AD_REFLEXIVO, [AD_CONFETE] = SOM_AD_CONFETE,
        [AD_ELETRONICO] = SOM_AD_ELETRONICO, [AD_TRANSPARENTE] = SOM_AD_TRANSPARENTE, [AD_DOURADO] = SOM_AD_DOURADO,
        [AD_LOBO] = SOM_AD_LOBO, [AD_REMENDO] = SOM_AD_REMENDO, [AD_RASPADINHA] = SOM_AD_RASPADINHA,
        [AD_FERMENTO] = SOM_AD_FERMENTO, [AD_BIS] = SOM_AD_BIS, [AD_MIRA] = SOM_AD_MIRA,
        [AD_AVESSO] = SOM_AD_AVESSO, [AD_GORJETA] = SOM_AD_GORJETA, [AD_SELO] = SOM_AD_SELO,
        [AD_FRAGIL] = SOM_AD_FRAGIL, [AD_ESTRELINHA] = SOM_AD_ESTRELINHA, [AD_CORRETIVO] = SOM_AD_CORRETIVO,
        [AD_IMANTADO] = SOM_AD_IMANTADO, [AD_POSTIT] = SOM_AD_POSTIT, [AD_HOLOGRAFICO] = SOM_AD_HOLOGRAFICO,
        [AD_PURPURINA] = SOM_AD_PURPURINA, [AD_VELCRO] = SOM_AD_VELCRO, [AD_RATOEIRA] = SOM_AD_RATOEIRA,
        [AD_FIGURINHA] = SOM_AD_FIGURINHA, [AD_PATINHO] = SOM_AD_PATINHO, [AD_ETIQUETA] = SOM_AD_ETIQUETA,
        [AD_BILHETE] = SOM_AD_BILHETE, [AD_NOTA_DEZ] = SOM_AD_NOTA_DEZ, [AD_CARBONO] = SOM_AD_CARBONO,
        [AD_BOMBA] = SOM_AD_BOMBA, [AD_IMPERMEAVEL] = SOM_AD_IMPERMEAVEL, [AD_LENTICULAR] = SOM_AD_LENTICULAR,
        [AD_NEON] = SOM_AD_NEON, [AD_INFECTADO] = SOM_AD_INFECTADO, [AD_BARRO] = SOM_AD_BARRO,
        [AD_SUJEIRA] = SOM_AD_SUJEIRA, [AD_CHICLETE] = SOM_AD_CHICLETE,
        [AD_MASSINHA] = SOM_AD_MASSINHA, [AD_CARIMBO] = SOM_AD_CARIMBO, [AD_DUPLA] = SOM_AD_DUPLA, [AD_CASCA] = SOM_AD_CASCA,
        [AD_CORRENTE] = SOM_AD_CORRENTE, [AD_DINAMITE] = SOM_AD_DINAMITE,
        [AD_BUSSOLA] = SOM_AD_BUSSOLA, [AD_MOLDURA] = SOM_AD_MOLDURA, [AD_XEROX] = SOM_AD_XEROX,
        [AD_COLEIRA] = SOM_AD_COLEIRA, [AD_TIQUETE] = SOM_AD_TIQUETE,
    };
    return a > AD_NADA && a < AD_N ? SOM[a] : SOM_EFEITO;
}

// Os adesivos de um dado numa linha so (a tela da bolsa): o selinho de cada
// lado e o nome; os que crescem (Fermento, Figurinha, Etiqueta) com o quanto
// valem agora, na bolsa col. Nao cabendo, "+N".
static void ad_linha(int cx, int y, const peca_t *p, const peca_t *col, int n_col)
{
    int lados[AD_LADOS], n = 0, ws[AD_LADOS], tot = 0, m = 0;
    char nomes[AD_LADOS][24];
    for (int l = 1; l <= AD_LADOS; l++) if (ad_no_lado(p, l)) lados[n++] = l;
    for (int i = 0; i < n; i++) {
        int a = ad_no_lado(p, lados[i]), v = ad_vale_agora(a, p, col, NULL, n_col);
        if (v >= 0) snprintf(nomes[i], sizeof nomes[i], "%s +%d", ADESIVO[a].nome, v);
        else if (a == AD_SELO && p->selo) snprintf(nomes[i], sizeof nomes[i], "%s lacrado", ADESIVO[a].nome);
        else snprintf(nomes[i], sizeof nomes[i], "%s", ADESIVO[a].nome);
        ws[i] = ad_pilula_w(lado_mostra(p->tipo, lados[i])) + 3 + gfx_largura(nomes[i], GFX_MIUDO);
        if (tot + ws[i] > 520) break;
        tot += ws[i] + (m ? 10 : 0);
        m++;
    }
    if (!m) return;
    char mais[12] = "";
    if (m < n) { snprintf(mais, sizeof mais, "+%d", n - m); tot += 8 + gfx_largura(mais, GFX_MIUDO); }
    int x = cx - tot / 2;
    for (int i = 0; i < m; i++) {
        int a = ad_no_lado(p, lados[i]), pw = ad_pilula_w(lado_mostra(p->tipo, lados[i]));
        ad_pilula(x + pw / 2, y + 5, a, lado_mostra(p->tipo, lados[i]), false);
        gfx_texto(x + pw + 3, y - 1, nomes[i], ADESIVO[a].luz, GFX_MIUDO, false);
        x += ws[i] + 10;
    }
    if (mais[0]) gfx_texto(x - 2, y - 1, mais, C_MARFIM_S, GFX_MIUDO, false);
}
