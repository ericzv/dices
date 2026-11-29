// ===========================================================================
// MODO DESAFIANTE: uma run pelo cassino, de salao em salao.
//
// Incluido pelo dado.c, como os outros arquivos de dado/ (usa as mesmas regras,
// dados e desenho); nao se compila sozinho. Nada daqui muda as 2 pessoas na
// mesma mesa nem o online.
//
// A run: 3 saloes, cada um com dois oponentes (o mais facil primeiro) e o
// chefe, sempre nessa ordem, todos a vista desde o comeco; do Nivel 5, depois
// do Barao, o salao do Coringa. Cada partida tem 8 rodadas e 50 fichas de
// cada lado; vencer paga umas poucas moedas (mais a cada mesa e a cada salao)
// e abre a loja: dados, adesivos e um pacote na vitrine, trocar a vitrine e
// tirar um dado da bolsa. Perder encerra a run. Nada passa de uma run para
// outra, a nao ser o que o perfil abre (chefes e conquistas).
// ===========================================================================

// As partes, na ordem em que uma usa a outra.
#include "desafio/run.inc"        // saloes, mesas e os oponentes
#include "desafio/falas.inc"      // o balao do oponente
#include "desafio/retratos.inc"   // os bustos em pixels
#include "desafio/amuletos.inc"   // os amuletos da run
#include "desafio/perfis.inc"     // ate 3 perfis por aparelho
#include "desafio/molduras.inc"   // as molduras de retrato que os chefes dao
#include "desafio/conquistas.inc" // os itens que abrem por um feito, e nao por um chefe
#include "desafio/mapa.inc"       // o sorteio, a loja, as mesas de cada salao e os oponentes
#include "desafio/vistos.inc"     // o selo "novo" no que abriu, ate ser visto
#include "desafio/bolsas.inc"     // as bolsas do comeco da run: regra, icone e o que abre cada uma
#include "desafio/andamento.inc"  // salvamento e andamento da run
#include "desafio/desenho.inc"    // o salao, a bolsa, a vitoria e o fim de run
#include "desafio/loja.inc"       // a loja depois de cada mesa
#include "desafio/amuleto_escolha.inc" // a escolha e a troca de amuleto
#include "desafio/telas.inc"      // perfis e dificuldades
#include "desafio/dois.inc"       // 2 jogadores: cada um escolhe o seu perfil (ou visitante)
#include "desafio/predio_salas.inc" // as salas de cada andar do cassino
#include "desafio/predio.inc"     // o predio e a botoeira da tela de Dificuldade
#include "desafio/bolsa_escolha.inc" // a escolha da bolsa, em fichas, no comeco da run
#include "desafio/historico.inc"  // o que cada perfil ja jogou
#include "desafio/estilo_perfil.inc" // o feltro, a mesa e os dados do perfil
#include "desafio/novidades.inc"  // o que abriu, um card de cada vez
#include "desafio/colecao.inc"    // o que esta aberto e o que esta fechado
#include "desafio/teclas.inc"     // as teclas das telas do Desafiante
