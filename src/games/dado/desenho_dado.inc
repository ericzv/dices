// ===========================================================================
// Desenho de dados: poligono por numero de lados
// ===========================================================================
// dens < 1: pontilhado, so os pixels com bayer abaixo de dens pegam a cor (a
// silhueta de um dado que ainda nao esta ali).
static float bayer(int x, int y);
static void poligono_dens(const float *vx, const float *vy, int n, uint16_t cor, float dens)
{
    float ymin = vy[0], ymax = vy[0];
    for (int i = 1; i < n; i++) {
        if (vy[i] < ymin) ymin = vy[i];
        if (vy[i] > ymax) ymax = vy[i];
    }
    for (int y = (int)ceilf(ymin); y <= (int)floorf(ymax); y++) {
        float xs[16];
        int nx = 0;
        for (int i = 0; i < n && nx < 16; i++) {
            int j = (i + 1) % n;
            float ya = vy[i], yb = vy[j];
            if ((ya <= y && yb > y) || (yb <= y && ya > y))
                xs[nx++] = vx[i] + (y - ya) / (yb - ya) * (vx[j] - vx[i]);
        }
        for (int a = 1; a < nx; a++)
            for (int b = a; b > 0 && xs[b] < xs[b - 1]; b--) {
                float t = xs[b]; xs[b] = xs[b - 1]; xs[b - 1] = t;
            }
        for (int k = 0; k + 1 < nx; k += 2) {
            int x0 = (int)ceilf(xs[k]), x1 = (int)floorf(xs[k + 1]);
            if (dens >= 1) { if (x1 >= x0) gfx_rect(x0, y, x1 - x0 + 1, 1, cor); }
            else for (int x = x0; x <= x1; x++) if (bayer(x, y) < dens) gfx_pixel(x, y, cor);
        }
    }
}
static void poligono(const float *vx, const float *vy, int n, uint16_t cor) { poligono_dens(vx, vy, n, cor, 1); }

// Embaralha dois inteiros: um acaso que so depende da mesa (o alvo do
// Laser, do Berserker...).
static uint32_t hash2(int x, int y)
{
    uint32_t h = (uint32_t)x * 73856093u ^ (uint32_t)y * 19349663u;
    h ^= h >> 13; h *= 0x5bd1e995u; h ^= h >> 15;
    return h;
}

// ---------------------------------------------------------------------------
// O pontilhado: todo degrade dos dados e da luz da mesa escolhe, pixel a
// pixel, entre dois tons vizinhos de uma rampa da paleta pelo limiar de uma
// matriz de Bayer 4x4 presa a tela. Nada de misturar cores e deixar a
// quantizacao decidir: isso desfaria o pontilhado.
// ---------------------------------------------------------------------------
static const uint8_t BAYER4[4][4] = { { 0, 8, 2, 10 }, { 12, 4, 14, 6 }, { 3, 11, 1, 9 }, { 15, 7, 13, 5 } };
static float bayer(int x, int y) { return (BAYER4[y & 3][x & 3] + 0.5f) / 16; }

// As familias da paleta (cores.inc): o aro em rampa sai da familia da cor
// dele, do escuro ao claro, dois tons abaixo e um acima; faltando tom, entra
// a familia mais perto (os escuros quentes embaixo, o marfim em cima).
static const uint8_t PX_FAMILIA[][2] = { { 0, 6 }, { 6, 10 }, { 10, 14 }, { 21, 23 }, { 23, 27 }, { 27, 32 },
                                         { 32, 38 }, { 38, 40 }, { 40, 44 }, { 44, 46 }, { 46, 50 }, { 50, 52 } };
static uint16_t cor_de_dado(uint16_t c);
static int brilho_de(uint16_t c);
static void rampa_de(uint16_t c, uint16_t *r)
{
    int n = (int)(sizeof PALETA / sizeof PALETA[0]), i = 0;
    while (i < n && PALETA[i] != c) i++;
    if (i == n) { c = cor_de_dado(c); for (i = 0; i < n && PALETA[i] != c; i++) {} }
    if (i == n) { r[0] = r[1] = r[2] = r[3] = c; return; }
    int a = i, b = i + 1;
    for (unsigned f = 0; f < sizeof PX_FAMILIA / sizeof PX_FAMILIA[0]; f++)
        if (i >= PX_FAMILIA[f][0] && i < PX_FAMILIA[f][1]) { a = PX_FAMILIA[f][0]; b = PX_FAMILIA[f][1]; }
    uint16_t L[12] = { 0 };
    int nl = 0;
    if (a > 0) {                                  // os escuros embaixo (o marfim desce ao pardo)
        L[nl++] = PALETA[a == 10 ? 4 : 2];
        L[nl++] = PALETA[a == 10 ? 5 : 3];
    }
    int f0 = nl;
    for (int k = a; k < b; k++) L[nl++] = PALETA[k];
    for (int p = f0 + 1; p < nl; p++)             // a familia do escuro ao claro
        for (int q = p; q > f0 && brilho_de(L[q]) < brilho_de(L[q - 1]); q--) { uint16_t t = L[q]; L[q] = L[q - 1]; L[q - 1] = t; }
    if (a != 10) L[nl++] = PALETA[a == 27 ? 10 : 11];   // e o marfim em cima
    int j = 0;
    while (j < nl && L[j] != PALETA[i]) j++;
    r[0] = L[j - 2 >= 0 ? j - 2 : 0];
    r[1] = L[j - 1 >= 0 ? j - 1 : 0];
    r[2] = L[j];
    r[3] = L[j + 1 < nl ? j + 1 : nl - 1];
}

// O fundo escuro tingido de uma cor (etiquetas, selos): o tom escuro da
// familia dela na paleta, para a tinta nao se perder no arredondamento. As
// familias sem um escuro com tinta (pardos, cinzas, marfim) ficam na placa.
static uint16_t tinta_escura(uint16_t c)
{
    int n = (int)(sizeof PALETA / sizeof PALETA[0]), i = 0;
    uint16_t q = gfx_na_paleta(c);
    while (i < n && PALETA[i] != c && PALETA[i] != q) i++;
    if (i < 14 || i >= n) return RGB(36, 32, 29);        // escuros, cinzas e marfim: a placa clara
    if (i < 23) return feltro_tons[2];                   // feltro e verdes
    if (i < 32 || (i >= 38 && i < 40) || i >= 50) return RGB(56, 32, 20);   // madeira, latao, fogo e pele
    if (i < 38) return RGB(66, 18, 24);                  // vinho e vermelho
    if (i < 46) return RGB(26, 34, 62);                  // azuis e agua
    return RGB(54, 36, 74);                              // roxos
}

// Um tom da rampa de 4 pela luz l (-1 de costas, 1 de frente para a luz de
// cima, a esquerda): faixas cheias, com o pontilhado so na passagem.
static uint16_t tom_rampa(const uint16_t *r, float l, int x, int y)
{
    float f = (l + 1) * 1.5f;                     // 0..3
    int k = (int)floorf(f);
    float fr_ = f - k;
    fr_ = (fr_ - 0.5f) * 2.4f + 0.5f;            // a passagem, mais estreita
    if (fr_ > 0 && (fr_ >= 1 || bayer(x, y) < fr_)) k++;
    return r[k < 0 ? 0 : k > 3 ? 3 : k];
}
static float luz_de(float dx, float dy)
{
    float d = sqrtf(dx * dx + dy * dy);
    return d < 0.5f ? 0 : -(dx + dy) / (d * 1.4142f);
}

// O aro do modo Pixel: o poligono (n > 0) ou o disco (n == 0, raio R) cheio,
// cada pixel no tom da rampa pela direcao em que a borda olha.
static void aro_rampa(const float *vx, const float *vy, int n, float cx, float cy, int R, uint16_t aro)
{
    uint16_t r[4];
    rampa_de(aro, r);
    int y0, y1;
    if (n) {
        float ymin = vy[0], ymax = vy[0];
        for (int i = 1; i < n; i++) { if (vy[i] < ymin) ymin = vy[i]; if (vy[i] > ymax) ymax = vy[i]; }
        y0 = (int)ceilf(ymin); y1 = (int)floorf(ymax);
    } else { y0 = (int)cy - R; y1 = (int)cy + R; }
    for (int y = y0; y <= y1; y++) {
        float xs[16];
        int nx = 0;
        if (n) {
            for (int i = 0; i < n && nx < 16; i++) {
                int j = (i + 1) % n;
                float ya = vy[i], yb = vy[j];
                if ((ya <= y && yb > y) || (yb <= y && ya > y)) xs[nx++] = vx[i] + (y - ya) / (yb - ya) * (vx[j] - vx[i]);
            }
            for (int a = 1; a < nx; a++)
                for (int b = a; b > 0 && xs[b] < xs[b - 1]; b--) { float t = xs[b]; xs[b] = xs[b - 1]; xs[b - 1] = t; }
        } else {                                  // o mesmo disco de gfx_disco
            int dy = y - (int)cy, w = 0;
            if (dy * dy > R * R + R) continue;
            while ((w + 1) * (w + 1) + dy * dy <= R * R + R) w++;
            xs[0] = (float)((int)cx - w); xs[1] = (float)((int)cx + w); nx = 2;
        }
        for (int k = 0; k + 1 < nx; k += 2)
            for (int x = (int)ceilf(xs[k]); x <= (int)floorf(xs[k + 1]); x++)
                gfx_pixel(x, y, tom_rampa(r, luz_de(x - cx, y - cy), x, y));
    }
}

// A forma diz quantos lados o dado tem antes de qualquer numero:
// moeda redonda, d4 triangulo, d6 quadrado de canto aparado, d8 losango,
// d12 pentagono, d20 hexagono, d100 a esfera.
static int forma(int lados, float cx, float cy, float r, float ang,
                 float *vx, float *vy)
{
    int n = 0;
    switch (lados) {
    case 4:
        for (int i = 0; i < 3; i++) {
            float a = ang - 1.5708f + i * 2.0944f;
            vx[n] = cx + cosf(a) * r * 1.2f; vy[n] = cy + sinf(a) * r * 1.2f + r * 0.2f; n++;
        }
        break;
    case 6:
        for (int i = 0; i < 4; i++) {
            float a = ang + 0.7854f + i * 1.5708f;
            for (int k = -1; k <= 1; k += 2) {
                float b = a + k * 0.24f;
                vx[n] = cx + cosf(b) * r * 1.08f; vy[n] = cy + sinf(b) * r * 1.08f; n++;
            }
        }
        break;
    case 8:
        for (int i = 0; i < 4; i++) {
            float a = ang + i * 1.5708f;
            vx[n] = cx + cosf(a) * r * 1.18f; vy[n] = cy + sinf(a) * r * 1.18f; n++;
        }
        break;
    case 12:
        for (int i = 0; i < 5; i++) {
            float a = ang - 1.5708f + i * 1.2566f;
            vx[n] = cx + cosf(a) * r * 1.08f; vy[n] = cy + sinf(a) * r * 1.08f; n++;
        }
        break;
    case 100:  // a esfera do Universo: um circulo
        for (int i = 0; i < 12; i++) {
            float a = ang + i * 0.5236f;
            vx[n] = cx + cosf(a) * r * 1.04f; vy[n] = cy + sinf(a) * r * 1.04f; n++;
        }
        break;
    default:   // 20
        for (int i = 0; i < 6; i++) {
            float a = ang + i * 1.0472f;
            vx[n] = cx + cosf(a) * r * 1.08f; vy[n] = cy + sinf(a) * r * 1.08f; n++;
        }
        break;
    }
    return n;
}

// A forma do dado de raio r com as bordas afastadas d pixels (d < 0: para
// dentro), paralelas as de fora: o aro, o bisel e o corpo saem todos da mesma
// forma e do mesmo centro, sem escalar (escalar engrossava o aro do d4 nas
// pontas e o tirava do centro).
static int forma_d(int lados, float cx, float cy, float r, float ang, float d, float *vx, float *vy)
{
    int n = forma(lados, cx, cy, r, ang, vx, vy);
    if (n < 3 || d == 0) return n;
    float gx = 0, gy = 0, nx[16], ny[16], c[16];
    for (int i = 0; i < n; i++) { gx += vx[i]; gy += vy[i]; }
    gx /= n; gy /= n;
    for (int i = 0; i < n; i++) {                 // cada aresta: a reta n.p = c, com a normal para fora
        int k = (i + 1) % n;
        float ex = vx[k] - vx[i], ey = vy[k] - vy[i], l = sqrtf(ex * ex + ey * ey);
        if (l < 1e-4f) l = 1e-4f;
        float a = ey / l, b = -ex / l;
        if ((vx[i] - gx) * a + (vy[i] - gy) * b < 0) { a = -a; b = -b; }
        nx[i] = a; ny[i] = b; c[i] = vx[i] * a + vy[i] * b + d;
    }
    for (int i = 0; i < n; i++) {                 // o vertice novo: o encontro das duas arestas afastadas
        int h = (i + n - 1) % n;
        float det = nx[h] * ny[i] - nx[i] * ny[h];
        if (fabsf(det) < 1e-5f) { vx[i] += nx[i] * d; vy[i] += ny[i] * d; continue; }
        vx[i] = (c[h] * ny[i] - c[i] * ny[h]) / det;
        vy[i] = (nx[h] * c[i] - nx[i] * c[h]) / det;
    }
    return n;
}

// O centro da forma: onde vao o numero e o desenho de dentro (no d4, o
// meio do triangulo, abaixo do centro do dado).
static float forma_cy(int lados, float cy, float r) { return lados == 4 ? cy + r * 0.2f : cy; }

// O bisel: o poligono (n > 0) ou o disco (raio R) em dois tons pela direcao
// em que a beira olha, o claro do lado da luz (de cima, a esquerda).
static void poligono_bisel(const float *vx, const float *vy, int n, float cx, float cy, int R,
                           uint16_t claro, uint16_t escuro)
{
    int y0, y1;
    if (n) {
        float ymin = vy[0], ymax = vy[0];
        for (int i = 1; i < n; i++) { if (vy[i] < ymin) ymin = vy[i]; if (vy[i] > ymax) ymax = vy[i]; }
        y0 = (int)ceilf(ymin); y1 = (int)floorf(ymax);
    } else { y0 = (int)cy - R; y1 = (int)cy + R; }
    for (int y = y0; y <= y1; y++) {
        float xs[16];
        int nx = 0;
        if (n) {
            for (int i = 0; i < n && nx < 16; i++) {
                int j = (i + 1) % n;
                float ya = vy[i], yb = vy[j];
                if ((ya <= y && yb > y) || (yb <= y && ya > y)) xs[nx++] = vx[i] + (y - ya) / (yb - ya) * (vx[j] - vx[i]);
            }
            for (int a = 1; a < nx; a++)
                for (int b = a; b > 0 && xs[b] < xs[b - 1]; b--) { float t = xs[b]; xs[b] = xs[b - 1]; xs[b - 1] = t; }
        } else {
            int dy = y - (int)cy, w = 0;
            if (dy * dy > R * R + R) continue;
            while ((w + 1) * (w + 1) + dy * dy <= R * R + R) w++;
            xs[0] = (float)((int)cx - w); xs[1] = (float)((int)cx + w); nx = 2;
        }
        for (int k = 0; k + 1 < nx; k += 2)
            for (int x = (int)ceilf(xs[k]); x <= (int)floorf(xs[k + 1]); x++)
                gfx_pixel(x, y, (x - cx) + (y - cy) <= 0 ? claro : escuro);
    }
}

// luz: o tom da beira do furo, no modo Pixel (0: o furo liso de sempre).
static uint16_t pips_aro;                // != 0: cada ponto com um aro dessa cor (o numero sobre o adesivo recortado)
static bool aro_cruz;
static uint16_t pips_copia;               // != 0: a copia de carbono de cada ponto, deslocada (o Copiador)                    // o aro dos pontos e o contorno do numero so em cruz: mais finos
static void pips_luz(int cx, int cy, int v, int r, uint16_t c, uint16_t luz)
{
    int o = r * 5 / 11;
    static const int8_t P[7][6][2] = {
        {{0}}, {{0,0}}, {{-1,-1},{1,1}}, {{-1,-1},{0,0},{1,1}},
        {{-1,-1},{1,-1},{-1,1},{1,1}}, {{-1,-1},{1,-1},{0,0},{-1,1},{1,1}},
        {{-1,-1},{1,-1},{-1,0},{1,0},{-1,1},{1,1}},
    };
    if (v < 1 || v > 6) return;
    int pr = r / 7 > 1 ? r / 7 : 1;
    if (pips_copia) {
        int d = r / 9 > 1 ? r / 9 : 1;
        for (int i = 0; i < v; i++) {
            int x = cx + P[v][i][0] * o + d, y = cy + P[v][i][1] * o - d;
            if (r < 12) gfx_rect(x - 1, y - 1, 3, 3, pips_copia); else gfx_disco(x, y, pr, pips_copia);
        }
    }
    for (int i = 0; i < v; i++) {
        int x = cx + P[v][i][0] * o, y = cy + P[v][i][1] * o;
        if (r < 12) { gfx_rect(x - 1, y - 1, 3, 3, c); continue; }
        if (pips_aro && aro_cruz)                 // fino: o proprio ponto um pixel para cada lado, sem as quinas
            for (int d = 0; d < 4; d++) gfx_disco(x + (d == 0) - (d == 1), y + (d == 2) - (d == 3), pr, pips_aro);
        else if (pips_aro) gfx_disco(x, y, pr + 1, pips_aro);
        gfx_disco(x, y, pr, c);
        if (luz) {                                // o furo com relevo: a luz bate na beira de baixo, a direita
            gfx_pixel(x + pr - 1, y + pr - 1, luz);
            if (pr >= 3) { gfx_pixel(x + pr - 2, y + pr - 1, luz); gfx_pixel(x + pr - 1, y + pr - 2, luz); }
        }
    }
}

// ---------------------------------------------------------------------------
// O desenho dos dados. Cada dado se le assim:
//
//   FORMA    quantos lados tem (forma(), acima). Nada sai do contorno.
//   CORPO    de quem e: marfim para quem joga embaixo, ebano para quem joga
//            em cima, com um brilho na aresta de cima e um grao miudo (ou as
//            linhas, ou os pontos, em alguns). O especial pode vir tingido
//            na cor dele (o Vidro azulado, o Pirata de madeira).
//   ARO      a cor do dado (VISUAL); o dado comum tem o aro de latao.
//   DESENHO  so nos especiais: um padrao discreto por dentro do corpo, ligado
//            ao nome e ao poder (desenho_interno): os espinhos do Espinhoso,
//            o coracao do Caridoso, as listras do Gatuno. Gira com o dado.
//
// A Ficha de Fogo e o Tudo ou Nada sao fichas de verdade, desenhadas a
// parte; o Jackpot, o Acumulador e o Quebrado levam uma peca por cima
// (marca_por_cima). O valor vai sempre no meio, por cima de tudo.
// ---------------------------------------------------------------------------

// Quanto o Acumulador mostra de carga: quem desenha a peca avisa o bonus
// guardado (-1: nao sabe). E o mesmo para quem guarda alguma coisa: o bonus da
// Furia, a agua da Onda, os patinhos acesos dos Tres Patinhos.
static int marca_nivel = -1;
// Os Tres Patinhos pousados na mesa, valendo ou nao: esta vez ja conta (um
// patinho a mais aceso; os tres acesos, x3).
static bool patos_pousou;
// Quantos patinhos acesos: os da contagem e, pousado, mais um.
static int patos_acesos(void)
{
    if (marca_nivel < 0) return 2;                 // so o desenho (a colecao): dois de tres
    return marca_nivel % PATINHOS_CADA + (patos_pousou ? 1 : 0);
}
// O Revolver lancado (no ar ou ja na mesa): este lance ja carregou a bala dele.
static bool bala_lancada;
// Quantas balas no tambor: as de antes e, lancado, mais uma (com o tambor
// cheio, ele dispara). Na colecao, meio tambor.
static int balas_desta(void)
{
    if (marca_nivel < 0) return REVOLVER_BALAS / 2;
    int n = marca_nivel + (bala_lancada ? 1 : 0);
    return n > REVOLVER_BALAS ? REVOLVER_BALAS : n;
}
// O dado em curso e o embrulho do Papai Noel: a caixa mostra "?", nao os
// lados do Presente. Quem desenha avisa; o desenho consome.
static bool caixa_fechada;
// As frutas do Panetone na fatia desta vez (-1: na mao, ainda nao cortada;
// mostra as tres).
static int frutas_desta = -1;
// O Relogio: as horas que o mostrador marca (o arco enche ate elas).
static int relogio_desta = 1;
// O Carrossel: quanto a cobertura girou (radianos, no sentido do relogio).
// Quem desenha o que gira avisa (a mesa); o resto fica parado em 0.
static float carrossel_giro;
// O Pisca-pisca aceso? Na mao, como vem no proximo lance; na fila, como veio.
static bool pisca_desta(void) { return marca_nivel < 0 || pisca_aceso(marca_nivel); }
// A Meia na Lareira: o que ela guardou (na colecao, um pouco).
static int meia_desta(void) { return marca_nivel < 0 ? 4 : marca_nivel; }
// A distancia do ponto (u, v) ao segmento de (ax, ay) a (bx, by).
static float dist_seg(float u, float v, float ax, float ay, float bx, float by)
{
    float dx = bx - ax, dy = by - ay, tt = ((u - ax) * dx + (v - ay) * dy) / (dx * dx + dy * dy);
    tt = tt < 0 ? 0 : tt > 1 ? 1 : tt;
    float ex = u - ax - tt * dx, ey = v - ay - tt * dy;
    return sqrtf(ex * ex + ey * ey);
}
// A agua da Onda, de 0 a 1 (o que ela guardou, de 9).
static float onda_cheia(void)
{
    if (marca_nivel < 0) return 0.45f;
    float q = marca_nivel / (float)ONDA_VIRA;
    return q < 0.08f ? 0.08f : q > 1 ? 1 : q;
}
// O pico da Onda, de 0 a 1, em x (do centro do d4): a frente da onda, a
// direita, mais em pe que as costas.
static float onda_pico(float x)
{
    float d = (x - 0.18f) / (x < 0.18f ? 0.45f : 0.17f);
    return expf(-d * d);
}
// A superficie da Onda em x: sobe com o que ela guardou, e o pico cresce
// junto (uma marola no comeco, um vagalhao quase cheia).
static float onda_sup(float x, float cheia)
{
    return 0.80f - cheia * 1.50f - (0.03f + 0.17f * cheia) * onda_pico(x) + 0.02f * sinf(x * 14.0f + 0.8f);
}

static float sombra_alt;                 // altura do dado no ar, em pixels
static bool sem_sombra;                  // o Vampiro e o Buraco Negro: sem sombra no feltro
static bool pq_dentro;                   // pinta_corpo_pequeno em curso (a bolsa)
// O Sorte/Reves no ar sao dois dados: 1 o d12 da Sorte (marfim, aro de ouro,
// "+"), 2 o d8 do Reves (ebano, aro vinho, "-"). 0: o dado inteiro, na fila.
static int sr_lado;
// As bonecas de dentro da Matrioska (mesa.inc): o desenho dela num d6, num d4
// ou na moeda. 0: a Matrioska inteira, o d8.
static int boneca_lados;
// O Camaleao na fila toma a cor do dado de antes, o que ele copia (mesa.inc).
static int camaleao_de;
static void balao_no(float cx, float cy, float r, float ang, bool zerado);   // o no e o brilho do Balao
static void balao_brilho(float cx, float cy, float r, float ang);
static void estilingue_elastico(float cx, float cy, float r, float ang, bool zerado);   // o elastico saindo do couro

// Numero centrado no dado: grande nos dados grandes.
// Os algarismos sao os da Jersey (a fonte dos titulos), com traco de dois
// pixels e a sombra escura embaixo, mas o 6 e o 9 abertos - o 6 sem o gancho
// em cima, o 9 sem o de baixo - para nao se confundirem com o 8. A caixa do
// algarismo (7x10, o dobro nos dados grandes) fica no centro da forma.
static const char ALG_CARS[] = "0123456789?+-";
static const char *const ALG[13][10] = {
    { ".####..", "######.", "##..##.", "##..##.", "##..##.", "##..##.", "##..##.", "##..##.", "######.", ".####.." },
    { "###....", "###....", ".##....", ".##....", ".##....", ".##....", ".##....", ".##....", ".##....", ".##...." },
    { ".#####.", "#######", "##...##", "....###", "...###.", "..###..", ".###...", "###....", "#######", "#######" },
    { ".#####.", "#######", "##...##", ".....##", "..####.", "..####.", ".....##", "##...##", "#######", ".#####." },
    { "....##.", "...###.", "..####.", ".##.##.", "##..##.", "##..##.", "######.", "######.", "....##.", "....##." },
    { "######.", "######.", "##.....", "##.....", "#####..", ".#####.", "....##.", "##..##.", "######.", ".####.." },
    { "..#####", ".######", "##.....", "##.....", "######.", "#######", "##...##", "##...##", "#######", ".#####." },
    { "######.", "######.", "....##.", "....##.", "...###.", "..###..", "..###..", "..##...", "..##...", "..##..." },
    { ".#####.", "#######", "##...##", "##...##", ".#####.", "#######", "##...##", "##...##", "#######", ".#####." },
    { ".#####.", "#######", "##...##", "##...##", "#######", ".######", ".....##", ".....##", "######.", "#####.." },
    { ".####..", "######.", "##..##.", "...###.", "..###..", "..##...", "..##...", ".......", "..##...", "..##..." },
    { ".......", ".......", "..##...", "..##...", "######.", "######.", "..##...", "..##...", ".......", "......." },
    { ".......", ".......", ".......", ".......", "######.", "######.", ".......", ".......", ".......", "......." }
};
#define ALG_H 10
static int num_cresce;                     // o "pop" do numero no pouso: uma escala a mais
static void numero_em(float cx, float cy, float r, const char *s, uint16_t c, bool sombra)
{
    int e = (r >= 34 ? 2 : 1) + num_cresce, n = 0, g[8], a[8], w[8], W = 0;
    for (const char *p = s; *p; p++) {            // mede: cada algarismo so nas colunas que usa
        const char *q = strchr(ALG_CARS, *p);
        if (!q || n >= 8) {                       // fora dos algarismos: a letra da fonte
            gfx_texto((int)cx - gfx_largura(s, e) / 2, (int)cy - 12 * e, s, c, e, sombra);
            return;
        }
        int k = (int)(q - ALG_CARS), lo = 7, hi = -1;
        for (int y = 0; y < ALG_H; y++)
            for (int x = 0; x < 7; x++)
                if (ALG[k][y][x] == '#') { if (x < lo) lo = x; if (x > hi) hi = x; }
        if (hi < lo) lo = hi = 0;
        g[n] = k; a[n] = lo; w[n] = hi - lo + 1; W += w[n] + (n ? 1 : 0); n++;
    }
    // Centrado no pixel do meio da forma: um algarismo de largura impar cai
    // com tantos pixels de um lado quanto do outro.
    int x0 = (int)floorf(cx - W * e / 2.0f + 0.5f), y0 = (int)floorf(cy - ALG_H * e / 2.0f + 0.5f);
    for (int camada = sombra ? 0 : 1; camada < 2; camada++) {   // a sombra primeiro, um pixel abaixo
        int x = x0, dy = camada ? 0 : e;
        uint16_t cc = camada ? c : C_BARRA;
        for (int i = 0; i < n; i++) {
            for (int y = 0; y < ALG_H; y++)
                for (int k = 0; k < w[i]; k++)
                    if (ALG[g[i]][y][a[i] + k] == '#') gfx_rect(x + k * e, y0 + y * e + dy, e, e, cc);
            x += (w[i] + 1) * e;
        }
    }
}
static void numero(float cx, float cy, float r, const char *s, uint16_t c) { numero_em(cx, cy, r, s, c, true); }

// As duas protecoes, sempre com o mesmo desenho, em todo lugar: o escudo de
// aco (nao anulavel) e o cadeado de ouro (nao roubavel), lado a lado a partir
// de (x, y), cada um com 7x8 pixels e o contorno escuro. Devolve a largura.
static int icone_protecao(int x, int y, bool anula, bool rouba)
{
    static const char *const ESCUDO[8] = { ".XXXXX.", "XPAAAAX", "XPAAAAX", "XPAAAAX", "XAAAAAX", ".XAAAX.", "..XAX..", "...X..." };
    static const char *const CADEADO[8] = { "..XXX..", ".XP.PX.", ".XP.PX.", "XXXXXXX", "XOOOOOX", "XOOXOOX", "XOOXOOX", "XXXXXXX" };
    int w = 0;
    for (int q = 0; q < 2; q++) {
        if (!(q ? rouba : anula)) continue;
        const char *const *m = q ? CADEADO : ESCUDO;
        for (int yy = 0; yy < 8; yy++)
            for (int xx = 0; xx < 7; xx++) {
                char c = m[yy][xx];
                if (c == '.') continue;
                gfx_pixel(x + w + xx, y + yy, c == 'X' ? C_BARRA : c == 'P' ? C_PRATA : c == 'A' ? C_ACO : C_OURO);
            }
        w += 8;
    }
    return w ? w - 1 : 0;
}
// O cadeado, o mesmo em todo lugar (bolsa fechada, dado e estilo ainda
// fechados): 9 x 11 pixels em escala e, centrado em (cx, cy), com o contorno
// escuro, a alca de aco e o corpo na cor, com a luz de cima a esquerda.
static void icone_cadeado(int cx, int cy, int e, uint16_t cor)
{
    static const char *const M[11] = { "..KKKKK..", ".KSSSSsK.", ".KSK.KsK.", ".KSK.KsK.", "KKKKKKKKK", "KYYYYYYDK",
                                       "KYyyKyyDK", "KYyyKyyDK", "KYyyyyyDK", "KDDDDDDDK", "KKKKKKKKK" };
    uint16_t r[4];
    rampa_de(gfx_na_paleta(cor), r);
    for (int y = 0; y < 11; y++)
        for (int x = 0; x < 9; x++) {
            char c = M[y][x];
            if (c == '.') continue;
            uint16_t k = c == 'K' ? C_BARRA : c == 'S' ? C_PRATA : c == 's' ? C_ACO : c == 'Y' ? r[3] : c == 'y' ? r[2] : r[1];
            gfx_rect(cx + (x - 4) * e, cy + (y - 5) * e, e, e, k);
        }
}

// No canto de cima, a esquerda, de um dado de raio r em (cx, cy).
static void marca_protecao(float cx, float cy, float r, bool anula, bool rouba)
{
    if (r < 12 || (!anula && !rouba)) return;
    icone_protecao((int)(cx - r * 0.95f) - 2, (int)(cy - r * 0.95f) - 2, anula, rouba);
}

// O numero com um contorno de um pixel em volta (0: sem contorno).
static void numero_contorno(float cx, float cy, float r, const char *s, uint16_t c, uint16_t contorno)
{
    static const int8_t D[8][2] = { {-1,0}, {1,0}, {0,-1}, {0,1}, {-1,-1}, {1,-1}, {-1,1}, {1,1} };
    if (contorno)                                 // fino (aro_cruz): so em cruz, sem as quinas
        for (int i = 0; i < (aro_cruz ? 4 : 8); i++) numero_em(cx + D[i][0], cy + D[i][1], r, s, contorno, false);
    numero_em(cx, cy, r, s, c, !contorno);
}

// Fechado no catalogo: o dado fica apagado como o anulado, mas sem o X.
static bool so_apagado;

// X grosso em vinho sobre o dado anulado.
// O X do dado anulado: dois tracos de tinta vinho, cada um com o contorno
// escuro e tres tons - a beira de cima clara (a luz vem de cima), o meio e a
// de baixo escura. O segundo passa por cima do primeiro. Entrando (risca_q de
// 0 a 2), cada traco cresce da ponta de cima, um depois do outro; quando
// fecha, da um estalo (risca_pop: o traco engrossa e acende, 1 -> 0).
static float risca_q = 2, risca_pop;
static bool sem_risca;                     // anulado por ataque: a trinca no lugar do X
static void risca_anima(float t)           // t: desde que caiu (9: ja estava)
{
    risca_q = fminf(2, fmaxf(0, (t - 0.08f) / 0.12f));
    risca_pop = t >= 0.32f && t < 0.46f ? 1 - (t - 0.32f) / 0.14f : 0;
}
static void risca_traco(float ax, float ay, float bx, float by, float q, float hw, bool pop)
{
    if (q <= 0) return;
    float dx = bx - ax, dy = by - ay, len = sqrtf(dx * dx + dy * dy), ux = dx / len, uy = dy / len;
    float nx = -uy, ny = ux;                     // a normal que aponta para cima
    if (ny > 0) { nx = -nx; ny = -ny; }
    float ate = len * fminf(1, q);
    uint16_t claro = pop ? C_ROSA : C_VINHO_CLR, meio = pop ? C_VINHO_CLR : C_VERMELHO, escuro = RGB(118, 30, 38);
    int x0 = (int)floorf(fminf(ax, bx) - hw - 2), x1 = (int)ceilf(fmaxf(ax, bx) + hw + 2);
    int y0 = (int)floorf(fminf(ay, by) - hw - 2), y1 = (int)ceilf(fmaxf(ay, by) + hw + 2);
    for (int y = y0; y <= y1; y++)
        for (int x = x0; x <= x1; x++) {
            float px = x + 0.5f - ax, py = y + 0.5f - ay, t = px * ux + py * uy;
            float tc = t < 0 ? 0 : t > ate ? ate : t;            // o ponto mais perto no traco (pontas redondas)
            float ex = px - ux * tc, ey = py - uy * tc, d = sqrtf(ex * ex + ey * ey);
            if (d > hw + 1) continue;
            if (d > hw) { gfx_pixel(x, y, C_BARRA); continue; }     // o contorno
            float lado = ex * nx + ey * ny;                         // > 0: a beira de cima
            gfx_pixel(x, y, lado > hw * 0.4f ? claro : lado < -hw * 0.4f ? escuro : meio);
        }
}
static void risca(float cx, float cy, float r)
{
    if (so_apagado || sem_risca) return;
    float L = r * 0.8f, hw = (r < 12 ? 1.1f : r / 11) + risca_pop * 0.7f;
    bool pop = risca_pop > 0;
    risca_traco(cx - L, cy - L, cx + L, cy + L, risca_q, hw, pop);          // de cima a esquerda para baixo
    risca_traco(cx + L, cy - L, cx - L, cy + L, risca_q - 1, hw, pop);      // de cima a direita para baixo
}

// O corpo de um dado sempre numa cor da paleta, escolhida entre as que servem
// a um dado: nem pele (dos retratos) nem feltro (da mesa).
static uint16_t cor_de_dado(uint16_t c)
{
    int r = ((c >> 11) & 31) * 255 / 31, g = ((c >> 5) & 63) * 255 / 63, b = (c & 31) * 255 / 31;
    uint16_t melhor = c;
    long dmin = -1;
    for (unsigned i = 0; i < sizeof PALETA / sizeof PALETA[0]; i++) {
        uint16_t p = PALETA[i];
        if (i >= PAL_PELE || (i >= PAL_FELTRO && i < PAL_FELTRO + 7)) continue;
        int pr = ((p >> 11) & 31) * 255 / 31, pg = ((p >> 5) & 63) * 255 / 63, pb = (p & 31) * 255 / 31;
        int rm = (r + pr) / 2, dr = r - pr, dg = g - pg, db = b - pb;
        long d = (long)(512 + rm) * dr * dr / 256 + 4L * dg * dg + (long)(767 - rm) * db * db / 256;
        if (dmin < 0 || d < dmin) { dmin = d; melhor = p; }
    }
    return melhor;
}

static int brilho_de(uint16_t c)
{
    return (((c >> 11) << 3) * 3 + (((c >> 5) & 63) << 2) * 6 + ((c & 31) << 3)) / 10;
}

// Um tom do desenho: a cor c entrando p% no corpo; se nao aparecer, entra a
// mesma cor, clareada.
static uint16_t tom_desenho(uint16_t corpo, uint16_t c, int p)
{
    if (!c) return corpo;
    uint16_t t = cor_de_dado(gfx_mistura(corpo, c, p));
    if (t == corpo) t = cor_de_dado(gfx_mistura(corpo, gfx_mistura(c, C_MARFIM, 40), 70));
    return t;
}

static float fr(float x) { return x - floorf(x); }
static float tri(float x) { return 1 - fabsf(2 * fr(x) - 1); }         // 0..1..0 a cada 1

// Alguns dados tem ainda um padrao miudo no corpo, como sempre tiveram.
enum { T_LISO, T_LINHAS, T_PONTOS, T_SARJA };

static int textura_de(int tipo)
{
    switch (tipo) {
    case D_MARTELO:                    return T_PONTOS;
    case D_CAPITAO:                    return T_SARJA;   // a farda
    default:                           return T_LISO;
    }
}

// 1 onde o padrao escurece, 0 onde deixa: no ponto (u, v) do dado, em
// pixels, com s = escala (1 num dado da mesa).
static int padrao(int tex, float u, float v, float s)
{
    switch (tex) {
    case T_LINHAS:  return ((int)floorf((u + v) / (3 * s)) & 3) == 0;
    case T_PONTOS: {
        float a = fmodf(u / s + 100, 5), b = fmodf(v / s + 100, 5);
        return a < 1.2f && b < 1.2f;
    }
    case T_SARJA: {                    // fios em diagonal, desencontrados a cada faixa, como a trama da sarja
        float a = (u - v * 0.5f) / s + 300, b = floorf((v / s + 300) / 4);
        return fmodf(a + b * 1.5f, 3.2f) < 1.0f;
    }
    default:        return 0;
    }
}

// Ruido suave, de -1 a 1: manchas largas que se fundem umas nas outras.
static float ruido(float x, float y)
{
    int ix = (int)floorf(x), iy = (int)floorf(y);
    float fx = x - ix, fy = y - iy;
    fx = fx * fx * (3 - 2 * fx);
    fy = fy * fy * (3 - 2 * fy);
    float a = (hash2(ix, iy) & 1023) / 511.5f - 1, b = (hash2(ix + 1, iy) & 1023) / 511.5f - 1;
    float c = (hash2(ix, iy + 1) & 1023) / 511.5f - 1, d = (hash2(ix + 1, iy + 1) & 1023) / 511.5f - 1;
    return (a + (b - a) * fx) * (1 - fy) + (c + (d - c) * fx) * fy;
}

// Os cinco tons do corpo de um dado especial, da sombra ao reflexo. No
// marfim, os do material; num corpo tingido, o que a paleta tiver perto.
static void tons_do_corpo(uint16_t corpo, uint16_t *t)
{
    if (corpo == MATERIAL[MAT_MARFIM].tons[2]) { memcpy(t, MATERIAL[MAT_MARFIM].tons, 5 * sizeof *t); return; }
    // Num corpo tingido os vizinhos da paleta ficam longe: so a sombra do
    // canto e o reflexo mudam de tom, e so se a paleta tiver um da mesma cor,
    // um pouco mais escuro ou mais claro. Se nao tiver, fica o proprio corpo.
    int cr = (corpo >> 11) << 3, cg = ((corpo >> 5) & 63) << 2, cb = (corpo & 31) << 3;
    for (int k = 0; k < 5; k++) t[k] = corpo;
    for (int k = -1; k <= 1; k += 2) {
        uint16_t c = cor_de_dado(gfx_mistura(corpo, k < 0 ? C_SOMBRA : C_BRANCO, 28));
        int r = (c >> 11) << 3, g = ((c >> 5) & 63) << 2, b = (c & 31) << 3;
        int dr = r - cr, dg = g - cg, db = b - cb;
        bool perto = abs(dr) <= 48 && abs(dg) <= 48 && abs(db) <= 48 && abs(dr - dg) <= 24 && abs(dg - db) <= 24;
        bool rumo = k < 0 ? brilho_de(c) < brilho_de(corpo) : brilho_de(c) > brilho_de(corpo);
        if (perto && rumo) t[k < 0 ? 0 : 4] = c;
    }
}

// Distancia do ponto (u, v) ao segmento a-b.
static float ate_seg(float u, float v, float ax, float ay, float bx, float by)
{
    float ex = bx - ax, ey = by - ay;
    float q = ((u - ax) * ex + (v - ay) * ey) / (ex * ex + ey * ey);
    q = q < 0 ? 0 : q > 1 ? 1 : q;
    float dx = u - ax - q * ex, dy = v - ay - q * ey;
    return sqrtf(dx * dx + dy * dy);
}

// Bitola de um poligono regular de n lados com apotema a, centrado em
// (cu, cv) e girado de rot: 1 na borda, menos por dentro.
static float bitola(float u, float v, int n, float a, float cu, float cv, float rot)
{
    float g = -1;
    for (int i = 0; i < n; i++) {
        float t = rot + i * 6.2832f / n;
        float d = ((u - cu) * cosf(t) + (v - cv) * sinf(t)) / a;
        if (d > g) g = d;
    }
    return g;
}

// A bitola do corpo do d4 (1 na borda) e, em t, onde o ponto cai ao longo
// da borda mais proxima: de -1 a 1, de uma ponta a outra.
static float borda_d4(float u, float v, float *t)
{
    const float cu = 0.07f, cv = 0.24f, a = 0.5f;  // o centro do corpo (com o brilho) e o apotema
    float g = -1;
    for (int i = 0; i < 3; i++) {
        float an = 1.5708f + i * 2.0944f, nx = cosf(an), ny = sinf(an);
        float d = ((u - cu) * nx + (v - cv) * ny) / a;
        if (d > g) { g = d; *t = ((u - cu) * -ny + (v - cv) * nx) / (a * 1.732f); }
    }
    return g;
}

// ---------------------------------------------------------------------------
// O Agnus e a propria la de cordeiro, com dois chifres de carneiro. A la:
// tufos miudos e fofos, uns por cima dos outros (cada celula de uma grade
// torta, um tufo redondo, de raio e altura sorteados: o mais alto cobre o
// vizinho e faz sombra nele, embaixo a direita). Os chifres: saem do alto,
// de baixo do topete de la, descem rente as beiras de cima com os aneis do
// chifre e se enrolam nas pontas do lado, por cima do aro. Tudo nas
// coordenadas do corpo (0 no meio do dado, onde fica o numero), em raios.
// ---------------------------------------------------------------------------
static float arte_du, arte_dv;           // onde o corpo cai nas coordenadas do desenho (pinta_corpo)
#define LA_CEL 0.22f                     // o espaco entre dois tufos, em raios
// O tufo de cima no ponto (u, v): devolve 0 se nenhum cobre (o vao fundo
// entre eles); senao, em (du, dv), onde o ponto esta no tufo (1 na beira);
// em h, o sorteio do tufo; em sombra, o quanto um tufo mais alto, logo acima
// a esquerda, faz sombra aqui.
static bool la_tufo(float u, float v, float *du, float *dv, uint32_t *h, float *sombra)
{
    float gu = u / LA_CEL, gv = v / LA_CEL, bz = -1;
    int iv = (int)floorf(gv);
    float cu[9], cv[9], cr[9], cz[9];
    int n = 0;
    for (int j = iv - 1; j <= iv + 1; j++) {
        float desl = (j & 1) ? 0.5f : 0;                     // as fileiras alternadas, meio tufo para o lado
        int iu = (int)floorf(gu - desl);
        for (int i = iu - 1; i <= iu + 1; i++, n++) {
            uint32_t q = hash2(i + 401, j + 977);
            cu[n] = i + desl + 0.5f + ((q & 255) / 255.0f - 0.5f) * 0.40f;
            cv[n] = j + 0.5f + ((q >> 8 & 255) / 255.0f - 0.5f) * 0.40f;
            cr[n] = 0.60f + (q >> 16 & 63) / 63.0f * 0.22f;
            cz[n] = (q >> 22 & 1023) / 1023.0f;
            float x = (gu - cu[n]) / cr[n], y = (gv - cv[n]) / cr[n];
            if (x * x + y * y < 1 && cz[n] > bz) { bz = cz[n]; *du = x; *dv = y; *h = q; }
        }
    }
    *sombra = 0;
    if (bz < 0) return false;
    for (int k = 0; k < n; k++) {                            // um mais alto, logo acima a esquerda: a sombra dele
        if (cz[k] <= bz) continue;
        float x = (gu - 0.16f - cu[k]) / cr[k], y = (gv - 0.16f - cv[k]) / cr[k];
        if (x * x + y * y < 1) { *sombra = 1; break; }
    }
    return true;
}
// A linha do meio do chifre da direita (o da esquerda e o espelho), da base
// ate a ponta: os pontos de controle, suavizados (Catmull-Rom) em
// CHIFRE_PTS segmentos; ch_a, o comprimento ate cada ponto.
#define CHIFRE_PTS 60
static float ch_u[CHIFRE_PTS + 1], ch_v[CHIFRE_PTS + 1], ch_a[CHIFRE_PTS + 1], ch_len;
static void chifre_monta(void)
{
    if (ch_len > 0) return;
    static const float P[13][2] = { {0.05f,-0.70f}, {0.20f,-0.61f}, {0.38f,-0.47f}, {0.54f,-0.31f}, {0.67f,-0.105f},
                                    {0.917f,-0.083f}, {1.01f,0.12f}, {0.893f,0.28f}, {0.72f,0.258f}, {0.665f,0.12f},
                                    {0.745f,0.025f}, {0.845f,0.042f}, {0.869f,0.08f} };
    const int np = 13;
    for (int i = 0; i <= CHIFRE_PTS; i++) {
        float f = (float)i / CHIFRE_PTS * (np - 1);
        int k = (int)f;
        if (k > np - 2) k = np - 2;
        float t = f - k, t2 = t * t, t3 = t2 * t;
        const float *p0 = P[k ? k - 1 : 0], *p1 = P[k], *p2 = P[k + 1], *p3 = P[k + 2 < np ? k + 2 : np - 1];
        for (int c = 0; c < 2; c++) {
            float x = 0.5f * (2 * p1[c] + (p2[c] - p0[c]) * t + (2 * p0[c] - 5 * p1[c] + 4 * p2[c] - p3[c]) * t2
                              + (3 * p1[c] - p0[c] - 3 * p2[c] + p3[c]) * t3);
            if (c) ch_v[i] = x; else ch_u[i] = x;
        }
        ch_a[i] = i ? ch_a[i - 1] + hypotf(ch_u[i] - ch_u[i - 1], ch_v[i] - ch_v[i - 1]) : 0;
    }
    ch_len = ch_a[CHIFRE_PTS];
}
// O ponto (u, v) num dos chifres: devolve quanto falta ate a beira dele
// (negativo: dentro); em t, o quanto do chifre ja andou (0 na base, 1 na
// ponta); em a, o comprimento ate ali; em w, a meia largura; e (nu, nv), a
// normal (da linha do meio para o ponto).
static float chifre_agnus(float u, float v, float *t, float *a, float *w, float *nu, float *nv)
{
    float au = fabsf(u);
    if (au > 1.16f || v < -0.86f || v > 0.44f) return 9;
    if (v < -0.16f && fabsf(au - v - 0.80f) > 0.34f) return 9;   // longe da faixa rente a beira
    if (v >= -0.16f && au < 0.50f) return 9;
    chifre_monta();
    float best = 9, bq = 0, bx = 0, by = -1;
    int bi = 0;
    for (int i = 0; i < CHIFRE_PTS; i++) {
        float ex = ch_u[i + 1] - ch_u[i], ey = ch_v[i + 1] - ch_v[i];
        float q = ((au - ch_u[i]) * ex + (v - ch_v[i]) * ey) / (ex * ex + ey * ey);
        q = q < 0 ? 0 : q > 1 ? 1 : q;
        float dx = au - ch_u[i] - q * ex, dy = v - ch_v[i] - q * ey, d = dx * dx + dy * dy;
        if (d < best) { best = d; bi = i; bq = q; bx = dx; by = dy; }
    }
    float d = sqrtf(best);
    *a = ch_a[bi] + bq * (ch_a[bi + 1] - ch_a[bi]);
    *t = *a / ch_len;
    *w = 0.034f + 0.085f * powf(1 - *t, 0.85f);
    if (d > 1e-4f) { bx /= d; by /= d; } else { bx = 0; by = -1; }
    *nu = u < 0 ? -bx : bx;                  // o da esquerda: o espelho
    *nv = by;
    return d - *w;
}
// O topete: tres tufos grandes de la no alto, por cima da base dos chifres.
// Devolve o quanto o ponto (u, v) esta dentro (0: fora; 1: no meio do tufo
// mais alto), e em (du, dv), onde ele esta nesse tufo (1 na beira).
static float topete(float u, float v, float *du, float *dv)
{
    static const float T[3][3] = { { 0.0f, -0.72f, 0.17f }, { -0.15f, -0.63f, 0.125f }, { 0.15f, -0.63f, 0.125f } };
    float melhor = 0;
    for (int i = 0; i < 3; i++) {
        float x = (u - T[i][0]) / T[i][2], y = (v - T[i][1]) / T[i][2], q = 1 - (x * x + y * y);
        if (q > melhor) { melhor = q; *du = x; *dv = y; }
    }
    return melhor;
}
// O topete cobre o ponto (u, v) do chifre?
static bool chifre_coberto(float u, float v, float t)
{
    if (t > 0.2f) return false;
    float du, dv;
    return t < 0.08f || topete(u, v, &du, &dv) > 0;     // a ponta da base, sempre por baixo
}

// O desenho de dentro de cada dado especial, no ponto (u, v) do dado em
// raios (o centro e 0; a borda do corpo fica perto de 0.84), ja girado com
// ele. s e o tamanho de um pixel em raios. Devolve 0 (o corpo) ou o tom
// do desenho: 1, 2 ou 3.
// Um tom com luz no desenho de dentro: a cor c (1 a 3) do desenho sob a luz
// l (-1 de costas, 1 de frente para a luz de cima a esquerda). O corpo pinta
// pela rampa da cor na paleta, com o pontilhado so na passagem, como os aros;
// anulado, chapado. Os outros valores (1 a 3) seguem chapados.
#define LUZ(c, l) (1000 * (c) + 100 + (int)(100 * ((l) < -1 ? -1 : (l) > 1 ? 1 : (l))))
static uint16_t rampas_desta[4][4];
static bool rampas_ok;
// Luz de um chanfro: o pixel na beira de uma forma, com a normal (nx, ny)
// para fora, pega a luz de cima a esquerda ou fica na sombra.
static float luz_beira(float nx, float ny) { return -(nx + ny) * 0.7071f; }

// ---------------------------------------------------------------------------
// Ajudas dos desenhos de material e de borda (docs/estilo.md, "Os grupos").
// Nas coordenadas do desenho, o centro da face (onde o numero fica) e a
// bitola da face: 0 no centro, 1 na beira de dentro do aro; em *t, onde o
// ponto cai ao longo da beira mais perto (de -1 a 1).
static int valor_desta;                   // o numero que este dado mostra (0: nenhum, na mao ou no ar); o Trevo desenha um trevo por ele
static float face_cu(int lados) { return lados == 2 ? 0.06f : 0.08f; }
static float face_cv(int lados) { return lados == 4 ? 0.25f : lados == 2 ? 0.06f : 0.08f; }
static float face_g(int lados, float u, float v, float *t)
{
    float x = u - face_cu(lados), y = v - face_cv(lados), tt = 0, g;
    switch (lados) {
    case 4: g = borda_d4(u, v, &tt); break;
    case 6:
        g = fmaxf(fmaxf(fabsf(x), fabsf(y)) / 0.80f, (fabsf(x) + fabsf(y)) / 1.30f);
        tt = fabsf(x) > fabsf(y) ? y / 0.80f : x / 0.80f;
        break;
    case 8: g = (fabsf(x) + fabsf(y)) / 0.98f; tt = ((x > 0) == (y > 0) ? x - y : x + y) / 0.98f; break;
    case 12: g = bitola(x, y, 5, 0.76f, 0, 0, -1.5708f + 0.6283f); tt = atan2f(y, x) * 0.7958f; break;
    case 20: g = bitola(x, y, 6, 0.80f, 0, 0, 0.5236f); tt = atan2f(y, x) * 0.9549f; break;
    default: g = sqrtf(x * x + y * y) / 0.86f; tt = atan2f(y, x) * 0.3183f; break;
    }
    if (t) *t = tt;
    return g;
}
// As celulas de um mosaico torto de lado c (Voronoi): devolve a distancia ao
// centro mais perto; em *f2, a do segundo (f2 - f1 pequeno: a fronteira), e em
// *id o sorteio da celula.
static float celulas(float u, float v, float c, float *f2, uint32_t *id)
{
    int ci = (int)floorf(u / c + 200), cj = (int)floorf(v / c + 200);
    float b1 = 9, b2 = 9;
    uint32_t bid = 0;
    for (int a = -1; a <= 1; a++)
        for (int b = -1; b <= 1; b++) {
            uint32_t h = hash2(ci + a, cj + b);
            float px = (ci + a + 0.15f + 0.7f * (h % 101) / 101.0f - 200) * c;
            float py = (cj + b + 0.15f + 0.7f * (h / 101 % 103) / 103.0f - 200) * c;
            float d = sqrtf((u - px) * (u - px) + (v - py) * (v - py));
            if (d < b1) { b2 = b1; b1 = d; bid = h; } else if (d < b2) b2 = d;
        }
    if (f2) *f2 = b2;
    if (id) *id = bid;
    return b1;
}
// O mesmo mosaico, devolvendo em (*dx, *dy) o caminho do centro da celula mais
// perto ate o ponto (para dar volume a cada celula: a covinha, o gomo).
static float celula_vet(float u, float v, float c, float *dx, float *dy, float *f2)
{
    int ci = (int)floorf(u / c + 200), cj = (int)floorf(v / c + 200);
    float b1 = 9, b2 = 9;
    for (int a = -1; a <= 1; a++)
        for (int b = -1; b <= 1; b++) {
            uint32_t h = hash2(ci + a, cj + b);
            float px = (ci + a + 0.15f + 0.7f * (h % 101) / 101.0f - 200) * c;
            float py = (cj + b + 0.15f + 0.7f * (h / 101 % 103) / 103.0f - 200) * c;
            float d = sqrtf((u - px) * (u - px) + (v - py) * (v - py));
            if (d < b1) { b2 = b1; b1 = d; *dx = u - px; *dy = v - py; } else if (d < b2) b2 = d;
        }
    if (f2) *f2 = b2;
    return b1;
}
// Um grao de um pixel (de tamanho k pixels), de -1 a 1, preso ao desenho.
static float grao(float u, float v, float s, float k, int sem)
{
    return (hash2((int)floorf(u / (k * s) + 900) + sem * 131, (int)floorf(v / (k * s) + 900)) % 1000) / 500.0f - 1;
}

static int desenho_interno(int tipo, float u, float v, float s)
{
    float ro = sqrtf(u * u + v * v), l = s * 0.6f;          // l: meio traco de um pixel
    switch (tipo) {
    case D_JACKPOT: {                             // a placa de ouro da maquina: os raios de sol em dois ouros, o miolo liso para o numero
        float x = u - 0.07f, y = v - 0.25f, g = face_g(4, u, v, NULL);
        float luz = 0.10f - (x + y) * 0.35f;
        if (g < 0.36f) return LUZ(1, luz + 0.10f);
        float a = atan2f(y, x) / 6.2832f * 24;
        return fr(a) < 0.5f ? LUZ(1, luz) : LUZ(2, luz - 0.05f);
    }
    case D_ACUMULADOR: {                          // latao martelado: as covinhas do martelo na face toda, o miolo polido para o numero (as oito cargas vem por cima)
        float x = u - 0.08f, y = v - 0.08f, g = face_g(8, u, v, NULL);
        float base = 0.20f - (x + y) * 0.40f, amp = fminf(1, fmaxf(0, (g - 0.26f) / 0.16f));
        if (amp <= 0) return LUZ(1, base + 0.05f);
        float dx = 0, dy = 0;
        celula_vet(u, v, 0.15f, &dx, &dy, NULL);
        return LUZ(1, base + amp * (dx + dy) / 0.15f * 0.40f);              // a covinha e funda: clara do lado de baixo a direita
    }
    case D_QUEBRADO: {                            // porcelana craquelada: a rede fina de rachaduras, a rachadura grande atravessando e uma lasca na ponta de baixo
        float x = u - 0.08f, y = v - 0.08f, g = (fabsf(x) + fabsf(y)) / 0.98f;
        // a lasca: o esmalte saltou da ponta de baixo e mostra o biscoito por baixo
        float lx = x - 0.05f, ly = y - 0.98f;
        float lasca = 0.27f + 0.025f * sinf(atan2f(ly, lx) * 9.0f) - sqrtf(lx * lx + ly * ly);
        if (lasca > 0) return lasca < 1.6f * s ? LUZ(3, -0.7f) : LUZ(3, 0.25f - (x + y) * 0.3f);
        if (lasca > -1.4f * s) return LUZ(1, 0.95f);                         // a beira viva do esmalte, clara
        // a rachadura grande: da ponta de cima ate a de direita, torta, passando longe do numero, com um galho
        static const float R[9][2] = { {0.02f,-0.95f}, {0.09f,-0.78f}, {0.03f,-0.64f}, {0.17f,-0.50f}, {0.31f,-0.47f},
                                       {0.37f,-0.30f}, {0.52f,-0.22f}, {0.60f,-0.07f}, {0.95f,0.02f} };
        static const float G[3][2] = { {0.31f,-0.47f}, {0.42f,-0.58f}, {0.47f,-0.52f} };
        float lado = 0, d = 9;
        for (int i = 0; i < 8; i++) {
            float q = ate_seg(x, y, R[i][0], R[i][1], R[i + 1][0], R[i + 1][1]);
            if (q < d) { d = q; float nx = -(R[i + 1][1] - R[i][1]), ny = R[i + 1][0] - R[i][0];
                         lado = ((x - R[i][0]) * nx + (y - R[i][1]) * ny) * -(nx + ny); }
        }
        float dg = fminf(ate_seg(x, y, G[0][0], G[0][1], G[1][0], G[1][1]), ate_seg(x, y, G[1][0], G[1][1], G[2][0], G[2][1]));
        float w = 0.012f + 0.6f * s;
        if (d < w || dg < w * 0.6f) return LUZ(2, -0.9f);                     // o fundo da rachadura
        if (d < w + 1.2f * s) return lado > 0 ? LUZ(2, -0.3f) : LUZ(1, 0.95f);  // a parede na sombra e a que pega a luz
        float hx = x + 0.34f, hy = y + 0.34f;                                 // o brilho do esmalte
        if (hx * hx + hy * hy < 0.012f) return LUZ(1, 0.95f);
        float base = 0.30f - (x + y) * 0.45f;
        if (g < 0.34f) return LUZ(1, base);                                   // o campo do numero, liso
        float f2;
        uint32_t id;
        float f1 = celulas(u, v, 0.24f, &f2, &id);
        if (f2 - f1 < 2.2f * s) return LUZ(2, 0.05f);                         // a rachadura miuda, de um pixel
        return LUZ(1, base + ((int)(id % 5) - 2) * 0.035f);                    // cada caco num tom um pouco diferente
    }
    case D_PIAO: {                                // o piao de madeira bem clarinha, torneada: o veio e as marcas do torno quase sumindo, e dois aneis pintados bem leves
        float x = u - 0.08f, y = v - 0.08f;
        float yy = y - 0.14f * x * x;                                         // as marcas fazem curva: o corpo e redondo
        float luz = 0.10f - x * 0.15f - y * 0.06f;                            // o cilindro, com pouca sombra
        static const float A[2] = { -0.68f, 0.68f };
        for (int i = 0; i < 2; i++)
            if (fabsf(yy - A[i]) < 0.022f + 0.4f * s) return i == 0 ? LUZ(2, 0.55f) : LUZ(3, 0.55f);   // os aneis: rosa e azul, bem claros
        float veio = 0.22f * ruido(x / 0.40f + 2, yy / 0.03f) + (fr(yy / 0.09f) < 0.8f * s / 0.09f ? -0.25f : 0);   // o veio e as marcas do torno
        return LUZ(1, luz + veio);
    }
    case D_CAMELO: {                              // a banca do camelo: a lona listrada na beira e uma volta de adesivos a venda, cada um com a margem branca; o meio liso para o numero
        float x = u - 0.08f, y = v - 0.08f, t, g = face_g(12, u, v, &t);
        float an_t = atan2f(y, x), gomo = fr(an_t / 6.2832f * 16);           // a lona da tenda vista de cima: dezesseis gomos saindo do meio
        bool lona = gomo < 0.5f && g > 0.34f;
        float aba = 0.90f + 0.05f * sinf(fr(an_t / 6.2832f * 16) * 3.1416f);   // a barra recortada da tenda, rente a beira
        const float P = 6.2832f / 8;                                          // oito adesivos numa volta
        float an = atan2f(y, x), a0 = (floorf(an / P) + 0.5f) * P, cm = -1, rot = -1.5708f + 0.6283f;
        for (int i = 0; i < 5; i++) { float c = cosf(a0 - rot - i * 1.2566f); if (c > cm) cm = c; }
        int ki = (int)floorf(an / P + 16);
        float r0 = 0.66f * 0.76f / cm, cx0 = r0 * cosf(a0), cy0 = r0 * sinf(a0), gi = (ki & 1 ? 0.30f : -0.25f);
        float px = (x - cx0) * cosf(gi) + (y - cy0) * sinf(gi), py = -(x - cx0) * sinf(gi) + (y - cy0) * cosf(gi);
        float m = fmaxf(fabsf(px), fabsf(py));
        if (m < 0.10f) {
            int k = ki % 3;
            if (m > 0.10f - 1.3f * s) return LUZ(1 + k, -0.55f);              // a beira do recorte
            return LUZ(1 + k, 0.35f - (px + py) * 3);
        }
        int px_i = (int)floorf(u / s + 400), py_i = (int)floorf(v / s + 400);
        bool trama = (px_i + py_i) % 3 == 0, trama2 = (px_i + py_i) % 2 == 0;  // a trama da lona: so parte dos pontos, para ficar discreta
        if (g > aba) return (lona ? trama2 : trama) ? LUZ(1, 0.85f) : 0;      // a barra recortada, um pouco mais cheia
        if (lona && trama) return LUZ(1, 0.95f);                              // o gomo: pontinhos de azul claro sobre o marfim
        return 0;
    }
    case D_LEQUE: {                               // o dado todo e o papel do leque: os gomos, a barra pintada e o pino
        // Os gomos saem do pino (na ponta de baixo) e se abrem para cima;
        // a beira de cima e a do leque aberto, com a barra pintada (um fio
        // de ouro e as florzinhas); as de baixo sao as varetas de fora.
        float x = u - 0.08f, y = v - 0.08f, borda = 0.98f - (fabsf(x) + fabsf(y));
        float px = x, py = y - 0.80f, rp = sqrtf(px * px + py * py), an = atan2f(px, -py);
        if (rp < 0.075f) return rp < 0.04f ? LUZ(3, 0.8f) : LUZ(3, -0.6f);   // o pino
        if (y > 0.10f && borda < 0.085f) return LUZ(3, -0.3f - (x + y) * 0.4f);   // as varetas de fora, embaixo
        if (y < 0.10f && borda < 0.22f) {                                         // a barra pintada, em cima
            if (borda > 0.17f && borda < 0.17f + 2 * l) return LUZ(3, 0.5f);      // o fio de ouro
            if (borda < 0.15f && borda > 0.035f) {
                float t = (x - y) * (x < 0 ? -1 : 1);                             // ao longo da beira
                float fx = fr(t / 0.19f) - 0.5f, fy = (borda - 0.092f) / 0.19f;
                if (fx * fx + fy * fy < 0.055f) return LUZ(1, 0.9f);              // a florzinha
            }
        }
        float g = an / 0.196f + 20.5f;                                            // os gomos: oito sobre o quarto de volta
        int k = (int)floorf(g);
        float fg = g - k, dn = sqrtf(x * x + y * y);
        bool calmo = dn < 0.42f || rp < 0.30f;                                    // atras do numero e junto do pino, so os tons
        if (!calmo && fabsf(fg - 0.5f) * 0.196f * rp > 0.5f * 0.196f * rp - l) return LUZ(2, 0.5f);   // o vinco entre os gomos
        return k & 1 ? LUZ(1, (calmo ? 0.05f : 0.30f) - (x + y) * 0.3f) : 0;      // um gomo de cada tom
    }
    case D_RETRATO: {                             // a moldura de prata, as cantoneiras e a foto em sepia
        float m = fmaxf(fabsf(u), fabsf(v));
        if (m > 0.60f && m < 0.70f) return 1;
        if (m >= 0.70f && m < 0.70f + 2 * l) return 3;
        if (fabsf(u) > 0.50f && fabsf(v) > 0.50f && m <= 0.60f) return 1;   // as cantoneiras
        if (m < 0.58f && m > 0.46f && fr((u + v) / (3 * s)) < 0.5f) return 2;   // a sepia, longe do numero
        return 0;
    }
    case D_ESTILINGUE: {                          // o dado todo e o couro do estilingue: a costura e os ilhoses do elastico
        // O couro da bolsinha que segura a pedra, com o grao miudo; a
        // costura em volta, perto da beira; e, no meio de cima e de baixo
        // (onde nenhum ponto cai), os ilhoses com o elastico vermelho saindo.
        float x = u - 0.08f, y = v - 0.08f, ax = fabsf(x), ay = fabsf(y);
        float ix = x, iy = ay - 0.66f, ri = sqrtf(ix * ix + iy * iy);
        if (ay > 0.66f && ax < 0.075f) return LUZ(2, 0.4f - ax * 6);          // o elastico, ate a beira
        if (ri < 0.085f) return ri < 0.045f ? LUZ(1, -1) : LUZ(3, 0.6f - (ix + iy) * 4);   // o ilhos: o aro e o furo
        float d = fmaxf(fmaxf(ax, ay), (ax + ay) * 0.60f);                    // a costura: um quadrado de cantos cortados
        if (fabsf(d - 0.66f) < 1.1f * l && fr(atan2f(y, x) * 4.4f) < 0.55f) return LUZ(3, 0.9f);
        if (fabsf(d - 0.66f - 2.2f * l) < 0.9f * l && fr(atan2f(y, x) * 4.4f) < 0.55f) return LUZ(1, -0.8f);   // a sombra do fio
        uint32_t h = hash2((int)floorf(u / (2 * s) + 500), (int)floorf(v / (2 * s) + 500)) % 11;
        if (h == 0) return LUZ(1, 0.3f);                                      // o grao do couro
        if (d > 0.74f) return LUZ(1, -0.1f - (x + y) * 0.4f);                  // a beira do couro, mais gasta
        return 0;
    }
    case D_CAMALEAO: {                            // as escamas em losango, a cor que muda na beira e o olho
        float ex = u - 0.50f, ey = v + 0.50f, e2 = ex * ex + ey * ey;
        if (e2 < 0.15f * 0.15f) return e2 < 0.06f * 0.06f ? 1 : 3;
        if (ro < 0.40f) return 0;
        float a = (u + v) / 0.28f, b = (u - v) / 0.28f;
        if (fabsf(fr(a) - 0.5f) > 0.40f || fabsf(fr(b) - 0.5f) > 0.40f) return 1;   // o vao entre as escamas
        if (ro > 0.46f && (((int)floorf(a) + (int)floorf(b)) & 1)) return LUZ(1, 0.55f - (u + v) * 0.25f);   // a beira mudando de cor
        return 0;
    }
    case D_BALAO: {                               // o dado todo e a bexiga: o latex lustroso, o brilho e as pregas do no
        // ar: o que ele guardou (0 a 1). Mais ar, mais esticado: o latex
        // clareia e o brilho cresce. A luz (L) vai de -2 a 2, redonda em volta
        // de um ponto em cima a esquerda: o corpo parece cheio, nao facetado.
        float ar = marca_nivel > 0 ? (float)marca_nivel / BALAO_CHEIO : 0;
        if (ar > 1) ar = 1;
        float x = u - 0.08f, y = v - 0.08f;
        float hx = x + 0.36f, hy = y + 0.36f;                     // o brilho: o risco curvo, em cima a esquerda
        float a = (hx - hy) * 0.7071f, b = (hx + hy) * 0.7071f + 1.1f * a * a;
        float A = 0.21f + 0.08f * ar, B = 0.06f + 0.025f * ar;
        float e = a * a / (A * A) + b * b / (B * B);
        if (e < 0.40f) return 3;
        if (e < 1) return LUZ(2, 0.75f);
        float sobe = 0.98f - y;                                   // as pregas do no, na ponta de baixo
        if (sobe > 0.05f && sobe < 0.32f - 0.12f * ar && fabsf(x) < sobe * 0.7f
            && fabsf(fr(x / sobe * 1.6f + 0.5f) - 0.5f) < 0.12f) return LUZ(1, -0.4f);
        float lx = x + 0.22f, ly = y + 0.22f;
        float L = 0.50f + 0.55f * ar - 1.1f * (lx * lx + ly * ly)
                + 0.8f * fmaxf(0, 1 - (e - 1) / 1.8f);           // o halo em volta do brilho
        return L < 0 ? LUZ(1, L + 1) : LUZ(2, L - 1);
    }
    case D_PAPAGAIO: {                            // as penas em escama (verde, a ponta amarela) e o bico curvo no canto
        float bx = u + 0.48f, by = v + 0.52f;
        if (bx * bx + by * by < 0.17f * 0.17f && bx + by > -0.08f) return 3;   // o bico
        {                                                                     // a beira de cima a direita, amarela e curva como o bico
            float x = u - 0.08f, y = v - 0.08f, e = x + y;                    // e: ao longo da beira, de -0.98 (em cima) a 0.98 (direita)
            if (x > -0.05f && y < 0.05f && fabsf(e) < 0.98f) {
                float a = e / 0.98f, w = 0.20f * powf(1 - a * a, 0.6f) * (1 - 0.25f * a);   // mais grosso no meio e em cima, a ponta descendo
                float d = 0.98f - (x - y);                                    // a distancia ate a beira
                if (d < w) {
                    if (d > w - 1.3f * s * 1.414f) return LUZ(2, -0.7f);  // a linha que separa o bico das penas
                    return LUZ(2, -0.25f + 0.6f * (d / fmaxf(w, 1e-3f)) - 0.15f * a);
                }
            }
        }
        if (ro < 0.40f) return 0;
        float row = floorf(v / 0.30f), du = fr((u + (fmodf(fabsf(row), 2) ? 0.15f : 0)) / 0.30f) - 0.5f;
        float dv = fr(v / 0.30f), d = sqrtf(du * du + (dv - 0.12f) * (dv - 0.12f));
        if (d > 0.40f && d < 0.50f) return 1;                      // a beira de cada pena
        if (dv > 0.64f && d < 0.40f) return 2;                     // a ponta amarela
        return 0;
    }
    case D_MATRIOSKA: {                           // o dado todo e a madeira laqueada da boneca: o verniz e o friso de ouro
        // A laca vermelha, com o brilho do verniz em cima a esquerda; perto
        // da beira, o friso preto com as contas e as folhinhas de ouro (como
        // na khokhloma) e um fio de ouro por dentro. Vale para as bonecas de
        // dentro tambem (d6, d4 e a moeda): a beira segue a forma de cada uma.
        int lados = boneca_lados ? boneca_lados : 8;
        float x = u - 0.08f, y = v - 0.08f, ax = fabsf(x), ay = fabsf(y), g, t = 0;
        if (lados == 4) { g = borda_d4(u, v, &t); t = (t + 1) * 1.5f; }
        else {
            g = lados == 6 ? fmaxf(fmaxf(ax, ay) / 0.78f, (ax + ay) / 1.284f)
              : lados == 2 ? sqrtf(x * x + y * y) / 0.86f : (ax + ay) / 0.98f;
            t = (atan2f(y, x) / 6.2832f + 1) * (lados == 2 ? 14 : 16);
        }
        float largo = 0.20f, gb = 1 - largo;                                    // o friso: de gb ate a beira
        if (g > gb) {
            float q = (g - gb) / largo, ft = fr(t) - 0.5f;                       // q: 0 por dentro, 1 na beira
            int k = (int)floorf(t);
            float dq = q - 0.5f;
            if (k & 1) {                                                         // a folhinha, deitada no friso
                float a = (ft * 0.9f + dq * 0.5f) / 0.42f, b = (dq - ft * 0.7f) / 0.20f;
                if (a * a + b * b < 1) return LUZ(2, 0.6f - a * 0.5f);
            } else if (ft * ft + dq * dq * 0.7f < 0.055f) return LUZ(2, 0.8f - (ft + dq) * 1.5f);   // a conta de ouro
            return LUZ(3, -0.75f);                                               // a laca preta do friso
        }
        if (g > gb - 2.2f * l / 0.5f * (lados == 4 ? 0.5f : 1) && g <= gb) return LUZ(2, 0.3f);   // o fio de ouro por dentro
        float hx = x + 0.34f, hy = y + 0.34f;                                    // o brilho do verniz
        float a = (hx - hy) * 0.7071f, b = (hx + hy) * 0.7071f;
        if (a * a / 0.040f + b * b / 0.0022f < 1) return LUZ(1, 0.9f);
        return 0;                                                                // a laca vermelha
    }
    case D_COLCHA: {                              // os retalhos (xadrez, bolinha e listra) e o pesponto entre eles
        float c = 0.52f, gu = fr(u / c + 0.5f), gv = fr(v / c + 0.5f);
        if ((gu < 0.05f || gv < 0.05f) && fr((u + v) / (4 * s)) < 0.5f) return 3;   // o pesponto, tracejado
        if (ro < 0.34f) return 0;                // o meio limpo, para o numero
        int iu = (int)floorf(u / c + 0.5f) + 4, iv = (int)floorf(v / c + 0.5f) + 4, q = (iu * 2 + iv) % 3;
        if (q == 0) return (((int)floorf(u / (3 * s)) + (int)floorf(v / (3 * s))) & 1) ? 1 : 0;
        if (q == 1) { float du = fr(u / 0.17f) - 0.5f, dv = fr(v / 0.17f) - 0.5f; return du * du + dv * dv < 0.07f ? 2 : 0; }
        return fr((u - v) / 0.15f) < 0.4f ? 1 : 0;
    }
    case D_GELATINA: {                            // o brilho de cima, a esquerda, e as bolhinhas presas
        float hx = u + 0.40f, hy = v + 0.44f, al = hx * 0.8f - hy * 0.6f, tr = hx * 0.6f + hy * 0.8f;
        if (fabsf(tr) < 0.065f && fabsf(al) < 0.24f) return 1;
        static const float BX[3] = { 0.44f, -0.36f, 0.30f }, BY[3] = { 0.40f, 0.52f, -0.50f }, BR[3] = { 0.07f, 0.05f, 0.045f };
        for (int i = 0; i < 3; i++) {
            float dx = u - BX[i], dy = v - BY[i];
            if (dx * dx + dy * dy < BR[i] * BR[i]) return dx + dy < 0 ? 1 : 2;
        }
        return 0;
    }
    case D_TELA:                                  // a trama do linho: os fios de 4 em 4 pixels, de leve
        return fr(u / (4 * s) + 0.5f) < 0.25f || fr(v / (4 * s) + 0.5f) < 0.25f;
    case D_MOSAICO: {                             // os azulejos, com o rejunte claro entre eles
        float c = 0.34f;
        float gu = fr(u / c + 0.5f), gv = fr(v / c + 0.5f);
        if (gu < 0.14f || gv < 0.14f) return 0;
        int iu = (int)floorf(u / c + 0.5f) + 8, iv = (int)floorf(v / c + 0.5f) + 8;
        return 1 + (int)(((unsigned)(iu * 7 + iv * 13)) % 3u);
    }
    case D_DOBRO: {                               // latao escovado com o >> em relevo, da beira de um lado a outra: passa o dobro ao seguinte
        float x = u - 0.08f, y = v - 0.08f;
        float luz = 0.15f - (x + y) * 0.45f + 0.10f * grao(u, v, s, 1, 3) * (fr(v / (2 * s)) < 0.5f);   // o escovado
        if (fabsf(y) < 0.62f) {
            float d = x + 0.62f * fabsf(y);
            for (int k = 0; k < 2; k++) {                                     // os dois chevrons
                float e = d - (-0.30f + k * 0.42f), w = 0.085f + 0.5f * s;
                if (fabsf(e) < w) {
                    if (e < -w + 1.6f * s) return LUZ(2, 0.9f);                // a beira que pega a luz
                    if (e > w - 1.6f * s) return LUZ(3, -0.3f);                // a beira na sombra
                    return LUZ(1, luz + 0.25f);
                }
            }
        }
        return LUZ(1, luz);
    }
    case D_VICIADO: {                             // acrilico vermelho de cassino: translucido e a beira acesa (o brilho e o ponto da laca)
        float x = u - 0.08f, y = v - 0.08f, g = face_g(6, u, v, NULL);
        return LUZ(1, -0.05f - (x + y) * 0.35f + 0.55f * fmaxf(0, g - 0.72f) / 0.28f);       // a beira translucida clareia
    }
    case D_LASTRO:                                // metal escovado
        return fr(v / (3 * s)) < 0.34f;
    case D_PAR:                                   // =
        return fabsf(v + 0.45f) < s || fabsf(v - 0.47f) < s;
    case D_ESCUDO: {                              // o aco escovado do escudo, com o brasao em relevo por tras do numero
        float x = u - 0.07f, y = v - 0.24f, ax = fabsf(x), w = 0.36f;
        float luz = 0.05f - (x + y) * 0.40f + 0.06f * grao(u, v, s, 1, 8) * (fr(v / (2 * s)) < 0.5f);
        // o brasao: topo reto e a ponta embaixo; so a beira em relevo, clara de um lado e escura do outro
        float q = (y - 0.06f) / 0.42f, larg = y < 0.06f ? w : w * (1 - q * q);
        bool dentro = y > -0.40f && y < 0.48f && ax < larg;
        bool fora = y > -0.40f - 1.4f * s && y < 0.48f + 1.4f * s && ax < larg + 1.4f * s;
        if (fora && !dentro) return LUZ(1, (x + y < 0) ? 0.75f : -0.55f);
        if (dentro && (ax > larg - 1.4f * s || y < -0.40f + 1.4f * s)) return LUZ(1, (x + y < 0) ? -0.45f : 0.65f);
        return LUZ(1, luz + (dentro ? 0.08f : 0));
    }
    case D_CARRASCO: {                            // o capuz: o terco de cima em breu, descendo pela borda dos dois lados, com os dois furos dos olhos
        float tt, g = borda_d4(u, v, &tt), x = u - 0.07f;
        bool base = (v - 0.24f) / 0.5f > g - 0.01f;                           // a borda de baixo fica limpa
        for (int k = -1; k <= 1; k += 2) {                                    // os olhos, bravos: a ponta de fora mais alta
            float ex = (x * k - 0.105f) / 0.062f, ey = (v + 0.30f + (x * k - 0.105f) * 0.35f) / 0.042f;
            if (ex * ex + ey * ey < 1) return 0;
        }
        if (v < -0.16f + 1.2f * x * x) return 1;                              // o capuz, com a barra em arco
        if (!base && g > 0.70f + 0.27f * fmaxf(0, (v + 0.16f) / 0.80f)) return 1;   // e as abas, afinando para baixo
        return 0;
    }
    case D_EXPLOSIVO: {                           // oito raios saindo do meio
        if (ro < 0.36f) return 0;
        float a = atan2f(v, u) / 6.2832f * 8;
        return fabsf(fr(a + 0.5f) - 0.5f) < 0.11f;
    }
    case D_MARTELO: {                             // Espinhoso: tres espinhos em cada borda, para dentro
        float t = 0, g = borda_d4(u, v, &t);
        float tk = roundf(t * 2) / 2;
        tk = tk < -0.5f ? -0.5f : tk > 0.5f ? 0.5f : tk;
        float d = fabsf(t - tk) / 0.15f;
        return d < 1 && g > 1 - 0.6f * (1 - d);
    }
    case D_PIRATA: {                              // o conves: tabuas escuras em diagonal, o breu nas juntas e a corda de canhamo na beira
        float t, g = face_g(8, u, v, &t), x = u - 0.08f, y = v - 0.08f;
        if (g > 0.80f && g < 0.95f) {                                        // a corda torcida
            float q = (g - 0.80f) / 0.15f, f = fr(t * 8 + q * 1.4f);
            if (f < 0.14f) return LUZ(3, -0.5f);
            return LUZ(2, 0.45f - fabsf(q - 0.4f) * 1.2f - (x + y) * 0.25f);
        }
        float a = (x + y) * 0.7071f, b = (x - y) * 0.7071f;                  // as tabuas correm ao longo de uma beira
        const float L = 0.24f;
        float p = a / L + 0.5f, f = p - floorf(p);
        int k = (int)floorf(p + 100) - 100;
        if (f < 1.3f * s / L) return LUZ(1, -0.9f);                          // o breu na junta
        float luz = -0.10f - (x + y) * 0.35f + ((int)(hash2(k + 60, 3) % 5) - 2) * 0.06f;
        luz += 0.16f * ruido(b / 0.30f + k * 2.3f, a / 0.025f);
        return LUZ(1, luz);
    }
    case D_ESPELHO:                               // as duas metades e o eixo
        if (fabsf(u) < l) return 2;
        return u > 0;
    case D_FICHAS: {                              // a beira de ficha de cassino: o vermelho com os trechos brancos, em volta do d4
        float t = 0, g = borda_d4(u, v, &t);
        const float FAIXA = 0.70f;                                           // onde comeca a faixa da beira (1 na borda)
        if (g < FAIXA - s * 1.2f / 0.5f) return 0;                           // o miolo, liso, com o numero
        if (g < FAIXA) return 3;                                             // o friso de dentro, escuro
        bool branco = fr((t + 1) * 2.5f) < 0.28f;                            // os trechos brancos, como nas fichas
        return branco ? LUZ(2, 0.6f - (u + v) * 0.5f) : LUZ(1, 0.35f - (u + v) * 0.6f);
    }
    case D_MALDITO: {                             // Agouro: a noite carregada - nuvens pesadas em duas camadas, a beirada delas acesa pela lua, e poucas estrelas palidas, longe do numero
        float x = u - 0.08f, y = v - 0.08f, g = face_g(20, u, v, NULL);
        if (g > 0.46f) {                                                     // as estrelas, esparsas
            uint32_t h = hash2((int)floorf(u / (2.0f * s) + 500), (int)floorf(v / (2.0f * s) + 500));
            if (h % 1000 < 12) return LUZ(2, 0.5f + (h % 7) * 0.07f);
        }
        float n = ruido(u * 2.0f + 3.1f, v * 2.6f + 7.3f) + 0.55f * ruido(u * 4.3f + 1.7f, v * 5.1f + 0.4f);
        float corte = -0.25f + (g < 0.34f ? 1.2f : g < 0.50f ? (0.50f - g) * 7.5f : 0);  // o campo do numero fica no ceu limpo
        if (n > corte + 0.30f) return LUZ(1, 0.05f - (x + y) * 0.25f);       // a nuvem de cima, mais clara
        if (n > corte + 0.24f) return LUZ(3, -0.10f - (x + y) * 0.25f);      // a beirada acesa
        if (n > corte) return LUZ(1, -0.45f - (x + y) * 0.20f);              // a nuvem de baixo, escura
        return 0;
    }
    case D_GATUNO: {                              // a camisa listrada do ladrao: listras largas de carvao e cinza, o pano levemente ondulado
        float x = u - 0.08f, y = v - 0.08f;
        float onda = y + 0.008f * sinf(x * 6.0f + 1.0f), f = fr(onda / 0.30f);
        float luz = 0.10f - (x + y) * 0.40f + 0.04f * grao(u, v, s, 1, 5);
        if (fabsf(f - 0.5f) < 0.6f * s / 0.30f || f < 0.6f * s / 0.30f) return LUZ(1, luz - 0.3f);   // a costura entre as listras
        return f < 0.5f ? LUZ(1, luz) : LUZ(2, luz);
    }
    case D_INVEJOSO: {                            // a malaquita: faixas verdes em ondas, a pedra polida, clara em cima a esquerda
        float x = u - 0.08f, y = v - 0.08f;
        float cx = x + 0.95f, cy = y + 0.75f, d = sqrtf(cx * cx + cy * cy) + 0.07f * ruido(u * 2.2f + 5, v * 2.2f + 1);
        float f = fr(d / 0.13f), luz = -0.05f - (x + y) * 0.35f;
        if (fabsf(x) < 0.30f && fabsf(y) < 0.34f) return LUZ(1, luz - 0.10f);   // o campo calmo do numero: a pedra lisa
        if (f < 1.1f * s / 0.13f) return LUZ(1, luz - 0.40f);              // o veio fino e escuro
        return f < 0.45f ? LUZ(1, luz) : LUZ(2, luz);
    }
    case D_CARIDOSO: {                            // um coracao por tras do numero
        float x = u / 0.34f, y = -(v - 0.22f) / 0.34f;
        float q = x * x + y * y - 1;
        return q * q * q - x * x * y * y * y <= 0;
    }
    case D_FARTURA: {                             // o monte de graos de milho, claros e macios; o miolo liso para o numero
        float g = face_g(4, u, v, NULL);
        if (g < 0.42f) return 0;
        float dx = 0, dy = 0, f2, f1 = celula_vet(u, v, 0.18f, &dx, &dy, &f2);
        if (f2 - f1 < 1.2f * s + 0.004f) return LUZ(2, 0.50f);               // o vao entre os graos, so um pouco mais escuro
        return LUZ(1, 0.42f - (dx + dy) / 0.18f * 0.18f);
    }
    case D_SORTE: {                               // o aro de uma ficha de cassino, azul e vermelho
        if (ro < 0.6f || ro > 0.76f) return 0;
        return ((int)floorf(fr(atan2f(v, u) / 6.2832f + 0.0625f) * 8) & 1) ? 2 : 1;
    }
    case D_TEIMOSO:                               // um X por tras dos pontos: nao cai
        if (fabsf(u) > 0.6f || fabsf(v) > 0.6f) return 0;
        return fabsf(u - v) < 0.2f || fabsf(u + v) < 0.2f;
    case D_SEMENTE: {                             // a semente verde-clara e lustrosa, as rajas suaves ao comprido e o olho da semente na beira
        float x = u - 0.06f, y = v - 0.06f, rr = sqrtf(x * x + y * y);
        float hx = (x - 0.64f) / 0.055f, hy = (y - 0.02f) / 0.15f, h = hx * hx + hy * hy;   // o olho (o hilo), comprido, na beira da direita
        if (h < 1) return h > 0.55f ? LUZ(1, 0.15f) : LUZ(1, 0.95f);
        float luz = 0.67f - (x + y) * 0.06f - fmaxf(0, rr - 0.65f) * 0.4f;   // clara, quase sem sombra
        float a = (x * 0.8f - y * 0.6f), b = (x * 0.6f + y * 0.8f);         // as rajas correm ao comprido, na diagonal
        float w = ruido(a / 0.08f + 3.0f, b / 0.32f + 1.0f) + 0.35f * ruido(x / 0.05f + 7, y / 0.05f);
        if (rr < 0.30f) w -= 0.9f * (1 - rr / 0.30f);                         // o campo do numero, mais limpo
        if (w > 0.42f) return LUZ(1, luz - 0.06f);                            // a raja, so um pouco mais verde
        return LUZ(1, luz);
    }
    case D_MALDICAO: {                            // Maldito: a espiral de um feitico, em volta do numero, sem passar por ele
        float x = u - 0.05f, y = v - 0.22f, rr = sqrtf(x * x + y * y);
        if (rr > 0.50f || rr < 0.29f) return 0;
        float k = rr / 0.11f - atan2f(y, x) / 6.2832f;
        return fabsf(k - roundf(k)) * 0.11f < l * 1.2f;
    }
    case D_TREVO: {                               // 1 a 3: um trevo so, com uma folha por ponto; 4: o tecido estampado de trevinhos de quatro folhas
        float x = u - 0.07f, y = v - 0.25f;
        int n = valor_desta >= 1 && valor_desta <= 3 ? valor_desta : 0;
        if (n) {
            // as folhas abrem para as pontas do dado (onde ha espaco); o numero fica no coracao do trevo
            static const float ANG[4][3] = { {0, 0, 0}, {-2.2689f, 0, 0}, {-2.3562f, -0.7854f, 0}, {-1.5708f, 0.5236f, 2.6180f} };
            static const float K[4] = { 0, 1.10f, 0.80f, 0.95f };
            float k = K[n];
            if (n != 3 && ate_seg(x, y, 0.05f, 0.08f, 0.26f, 0.34f) < 0.018f + 0.5f * s) return LUZ(3, 0.25f - (x + y) * 0.5f);   // o cabinho, de lado
            for (int i = 0; i < n; i++) {
                float ca = cosf(ANG[n][i]), sa = sinf(ANG[n][i]);
                float la = (x * ca + y * sa) / k, lb = (-x * sa + y * ca) / k;   // ao longo da folha e de lado, na escala da folha
                float d1 = (la - 0.36f) * (la - 0.36f) + (lb - 0.13f) * (lb - 0.13f);
                float d2 = (la - 0.36f) * (la - 0.36f) + (lb + 0.13f) * (lb + 0.13f);
                const float RL = 0.165f;
                bool lobo = d1 < RL * RL || d2 < RL * RL;
                bool cunha = la > 0.03f && la < 0.40f && fabsf(lb) < (la - 0.03f) * 0.95f;
                if (!lobo && !cunha) continue;
                float dl = sqrtf(fminf(d1, d2));
                float luz = 0.35f - (x + y) * 0.45f - dl * 1.1f;               // cada lobo e um domo: claro em cima a esquerda
                float e = 1.6f * s / k;                                        // a borda, de um pixel e meio
                bool beira = !(d1 < (RL - e) * (RL - e) || d2 < (RL - e) * (RL - e)) && !(la > 0.03f + e * 1.5f && fabsf(lb) < (la - 0.03f) * 0.95f - e);
                if (beira) return LUZ(1, luz - 0.50f);                         // a borda da folha, na sombra
                if (fabsf(lb) < 0.5f * s / k + 0.004f && la > 0.06f && la < 0.44f) return LUZ(1, luz - 0.30f);   // a nervura do meio
                if (fabsf(la - 0.20f - fabsf(lb) * 0.9f) < 0.6f * s / k + 0.008f && fabsf(lb) < 0.12f) return LUZ(2, 0.85f);   // o V claro da folha
                return LUZ(1, luz);
            }
            return 0;
        }
        if (x * x + y * y < 0.30f * 0.30f) return 0;
        const float C = 0.30f;
        float fila = floorf(v / (C * 0.866f));
        float cu = u / C + (((int)fila) & 1 ? 0.5f : 0), cv = v / (C * 0.866f);
        float px = (fr(cu) - 0.5f) * C, py = (fr(cv) - 0.5f) * C * 0.866f;
        int tom = (((int)floorf(cu) + (int)fila) & 1) ? 1 : 2;
        static const float F[4][2] = { {-1, -1}, {1, -1}, {-1, 1}, {1, 1} };
        for (int i = 0; i < 4; i++) {
            float dx = px - F[i][0] * 0.040f, dy = py - F[i][1] * 0.040f;
            if (dx * dx + dy * dy < 0.046f * 0.046f) return LUZ(tom, 0.35f - (dx + dy) * 6.0f);
        }
        if (px > 0 && px < 0.06f && fabsf(py - px * 0.9f) < 0.9f * s) return LUZ(3, 0);   // o cabinho
        return 0;
    }
    case D_COPIADOR:                              // a copia: os pontos saem duas vezes, a de carbono deslocada (pips_luz)
        return 0;
    case D_EGOISTA: {                             // o veludo real: o pelo roxo, o galao dourado na beira e a coroa em relevo, so no alto
        float t, g = face_g(12, u, v, &t), x = u - 0.08f, y = v - 0.08f;
        if (g > 0.82f && g < 0.96f) {                                         // o galao: o cordao torcido de ouro
            float q = (g - 0.82f) / 0.14f, f = fr(t * 9.0f + q * 1.2f);
            return f < 0.55f ? LUZ(2, 0.8f - q * 0.6f - (x + y) * 0.3f) : LUZ(3, 0.1f - q * 0.4f);
        }
        float cx = x, cy = y + 0.50f;                                         // a coroa bordada de ouro, presa ao galao no alto
        float topo = -0.075f + 0.075f * tri(cx / 0.11f + 0.5f);
        if (fabsf(cx) < 0.17f && cy < 0.045f && cy > topo) {
            if (cy > 0.045f - 1.4f * s) return LUZ(3, 0.1f);                  // a base da coroa, na sombra
            return LUZ(2, 0.75f - (cx + cy) * 3.0f);
        }
        float rr = sqrtf(x * x + y * y), calmo = rr < 0.32f ? 0.35f : 1;
        float pelo = 0.28f * calmo * ruido(u / 0.05f + 3.1f, v / 0.05f) + 0.12f * calmo * grao(u, v, s, 1, 7);
        float lustro = 0.7f * fmaxf(0, g - 0.62f) / 0.20f;                    // o veludo clareia rente a beira
        return LUZ(1, -0.15f - (x + y) * 0.45f + pelo + lustro);
    }
    case D_LASER: {                               // o metal escuro do aparelho, escovado, as cantoneiras verde-lima do visor e a mira no centro
        float x = u - 0.08f, y = v - 0.08f, w = 0.018f + 0.5f * s;
        float px = fabsf(x), py = fabsf(y), dd = sqrtf(x * x + y * y);
        if ((fabsf(py - 0.64f) < w && px > 0.40f && px < 0.64f + w) || (fabsf(px - 0.64f) < w && py > 0.40f && py < 0.64f + w))
            return LUZ(2, 0.55f);
        if (fabsf(dd - 0.28f) < w * 0.8f) return LUZ(2, 0.40f);              // a mira: o anel
        if ((px < w * 0.8f && py > 0.16f && py < 0.34f) || (py < w * 0.8f && px > 0.16f && px < 0.32f)) return LUZ(2, 0.40f);   // e os quatro tracos
        float luz = -0.35f - (x + y) * 0.35f + 0.06f * grao(u, v, s, 1, 3) * (fr(u / (2 * s)) < 0.5f);
        return LUZ(1, luz);
    }
    case D_VENTANIA: {                            // o ceu de vento: o azul claro e as rajadas brancas, compridas, que enrolam na ponta
        float x = u - 0.08f, y = v - 0.08f;
        static const float RY[4] = { -0.50f, -0.22f, 0.24f, 0.52f }, RA[4] = { -0.38f, -0.74f, 0.16f, -0.30f }, RB[4] = { 0.26f, -0.22f, 0.62f, 0.34f };
        for (int i = 0; i < 4; i++) {
            float yy = y - RY[i] - 0.035f * sinf(x * 6 + i * 1.7f);
            float w = 0.016f + 0.5f * s;
            if (fabsf(yy) < w && x > RA[i] && x < RB[i]) return LUZ(2, 0.6f - (x - RA[i]) * 0.4f);
            float cx = x - RB[i], cy = yy + 0.055f, rr = sqrtf(cx * cx + cy * cy);    // o caracol da ponta, por cima
            if (fabsf(rr - 0.055f) < w && (cx > 0 || cy < 0)) return LUZ(2, 0.5f);
        }
        return LUZ(1, 0.30f - (x + y) * 0.35f);
    }
    case D_MISERICORDIOSO: {                      // o vitral claro da capela: os vidros, os fios de chumbo e a aureola de ouro
        float x = u - 0.07f, y = v - 0.24f, rr = sqrtf(x * x + y * y);
        if (rr < 0.24f) return 0;                                             // o miolo: o numero
        if (rr < 0.33f) return rr < 0.24f + 1.2f * s || rr > 0.33f - 1.2f * s ? LUZ(2, -0.3f) : LUZ(2, 0.9f - (x + y));   // a aureola
        float an = atan2f(y, x) / 6.2832f * 6 + 20.25f;                       // seis vidros por volta
        int fatia = (int)floorf(an);
        float fa = an - fatia;
        int anel = rr < 0.56f ? 0 : 1;
        float dan = fminf(fa, 1 - fa) * 6.2832f / 6 * rr;
        if (dan < 0.8f * s || fabsf(rr - 0.56f) < 0.8f * s) return LUZ(3, 0.35f);   // o chumbo, fino e claro
        float luz = 0.70f - (x + y) * 0.35f;
        int k = (fatia + anel * 3) % 3;
        return k == 0 ? LUZ(1, luz) : k == 1 ? LUZ(2, luz) : LUZ(1, luz - 0.35f);
    }
    case D_SOLITARIO: {                           // a arvore sozinha no morro, a lua e uma estrela
        float morro = 0.64f - 0.12f * expf(-((u - 0.42f) / 0.30f) * ((u - 0.42f) / 0.30f));
        if (v > morro) return v < morro + s * 1.2f ? LUZ(3, 0.4f) : 3;     // o morro, escuro, com a beira na luz da lua
        float tx = u - 0.47f;
        if (fabsf(tx) < s * 0.7f && v > 0.36f && v <= morro + s) return 3;    // o tronco
        float cx2 = tx / 0.10f, cy2 = (v - 0.31f) / 0.085f;
        if (cx2 * cx2 + cy2 * cy2 < 1) return 3;                             // a copa
        float lx = u - 0.03f, ly = v + 0.38f, mx = u - 0.09f, my = v + 0.42f;
        if (lx * lx + ly * ly < 0.125f * 0.125f && mx * mx + my * my > 0.105f * 0.105f) return LUZ(1, 0.7f);   // a lua, minguante
        float ex = u + 0.13f, ey = v + 0.17f;                                // a estrela, uma so
        if ((fabsf(ex) < s * 0.6f && fabsf(ey) < s * 2.2f) || (fabsf(ey) < s * 0.6f && fabsf(ex) < s * 2.2f)) return 1;
        return 0;
    }
    case D_SENTINELA: {                           // a muralha de pedra; atras do numero, uma vinheta clara (o numero escuro se le)
        float x = u - 0.07f, y = v - 0.24f, rr = sqrtf(x * x * 0.85f + y * y);
        const float R0 = 0.25f, R1 = 0.36f;                                  // a vinheta: inteira ate R0, pontilhada ate R1
        if (rr < R1) {
            float q = (rr - R0) / (R1 - R0);
            if (q < 0 || bayer((int)floorf(u / s + 100), (int)floorf(v / s + 100)) > q)
                return LUZ(2, 0.9f - (x + y) * 0.4f);
        }
        // as pedras, em fiadas desencontradas, com a aresta de cima clara e a de baixo escura
        float alt = 0.17f, larg = 0.30f;
        float b = v / alt + 100;
        int fiada = (int)floorf(b);
        float a = u / larg + (fiada & 1) * 0.5f + 100;
        int pedra = (int)floorf(a);
        float fa = (a - pedra) * larg, fb = (b - fiada) * alt;
        if (fb < 1.3f * s || fa < 1.3f * s) return LUZ(1, -0.75f);               // a argamassa
        if (fb < 2.6f * s || fa < 2.6f * s) return LUZ(1, 0.85f);                // a aresta na luz
        if (fb > alt - 1.4f * s || fa > larg - 1.4f * s) return LUZ(1, 0.05f);  // a aresta na sombra
        uint32_t h = hash2(pedra, fiada);
        return h % 3 == 0 ? LUZ(1, 0.55f) : 0;
    }
    case D_FERREIRO: {                            // o ferro batido no fogo: as marcas do martelo e a ponta em brasa
        float x = u - 0.07f;
        float calor = (v - 0.30f) / 0.50f + 0.08f * sinf(x * 9.0f);          // a brasa 3 px mais baixa, na faixa da base
        uint32_t hf = hash2((int)floorf(u / s), (int)floorf(v / s));
        if (calor > 0.62f) return LUZ(3, 0.2f + (calor - 0.62f) * 2.0f);      // a brasa, amarela na ponta
        if (calor > 0.25f) {                                                  // o rubro, pontilhado na passagem
            float q = (calor - 0.25f) / 0.37f;
            if ((hf % 100) / 100.0f < q * 1.2f - 0.1f) return LUZ(2, -0.3f + q * 0.9f);
        }
        // as faiscas, saindo da brasa
        for (int k = 0; k < 5; k++) {
            float fx = -0.45f + k * 0.24f + 0.05f * sinf(k * 2.1f), fy = 0.05f - 0.16f * fabsf(sinf(k * 1.7f + 0.4f));
            if (fabsf(fx - 0.07f) > 0.30f && fabsf(u - fx) < s * 0.8f + 0.012f && fabsf(v - fy) < s * 0.8f + 0.012f) return LUZ(3, 0.9f);   // nenhuma em cima do numero
        }
        // as marcas do martelo: covinhas redondas, a luz por dentro ao contrario
        const float C = 0.22f;
        int ci = (int)floorf(u / C + 100), cj = (int)floorf(v / C + 100);
        for (int da = -1; da <= 1; da++)
            for (int db = -1; db <= 1; db++) {
                uint32_t h = hash2(ci + da + 7, cj + db + 3);
                float bx = (ci + da + 0.25f + 0.5f * (h % 97) / 97.0f - 100) * C;
                float by = (cj + db + 0.25f + 0.5f * (h / 97 % 89) / 89.0f - 100) * C;
                float rb = 0.07f + 0.03f * (h / 8633 % 100) / 100.0f;
                float dx = u - bx, dy = v - by, d = sqrtf(dx * dx + dy * dy);
                if (d < rb) return LUZ(1, (dx + dy) / rb * 0.55f - 0.05f);   // a covinha: escura em cima, clara embaixo
            }
        return LUZ(1, 0.15f - (u + v) * 0.30f);
    }
    case D_COBRADOR: {                            // papel-moeda: o guilhoche de cedula, a cartela lisa do numero, a moldura e o picote na base
        float x = u - 0.07f, y = v - 0.25f, t, g = borda_d4(u, v, &t);
        float c = x * x / (0.30f * 0.30f) + y * y / (0.24f * 0.24f);         // a cartela oval do numero
        if (c < 1) return c > 1 - 2.4f * s / 0.24f ? LUZ(1, 0.3f) : 0;
        if (g > 0.86f) {                                                      // a moldura da cedula, e o picote na base
            if (y > 0.30f && fr(x / (3 * s)) < 0.4f) return 0;
            return LUZ(2, -0.05f - (x + y) * 0.3f);
        }
        if (g > 0.86f - 1.6f * s / 0.5f) return LUZ(2, -0.6f);               // o fio de dentro da moldura
        float a = (v + 0.04f * sinf(u * 13.0f)) / 0.21f, b = (v - 0.04f * sinf(u * 13.0f + 1.8f)) / 0.21f;
        if (fr(a) < 1.15f * s / 0.21f || fr(b) < 1.15f * s / 0.21f) return LUZ(1, 0.40f - (x + y) * 0.30f);   // as ondas cruzadas
        return 0;
    }
    case D_DESAFIANTE: {                          // o cinturao de campeao: a placa de ouro com o numero, na correia vermelha
        float x = u - 0.08f, y = v - 0.08f;
        float px = x / 0.36f, py = y / 0.30f, q = px * px + py * py;
        if (q < 1) {                                                         // a placa
            float borda = 1 - 2.2f * s / 0.30f;
            if (q > borda * borda) return 3;
            float anel = 1 - 4.0f * s / 0.30f;
            if (q > anel * anel) return LUZ(1, 0.2f - (px + py) * 0.8f);   // o friso da placa
            return LUZ(1, 0.75f - (px + py) * 0.55f);
        }
        if (fabsf(y) < 0.17f) {                                              // a correia de couro
            if (fabsf(y) > 0.17f - s * 1.2f) return 3;
            if (fabsf(fabsf(y) - 0.10f) < s * 0.6f && fr(x / s / 3) < 0.5f) return LUZ(2, 0.9f);   // a costura
            for (int i = -1; i <= 1; i += 2)                                 // os rebites de ouro
                if (fabsf(x - i * 0.52f) < 0.05f && fabsf(y) < 0.05f) return LUZ(1, 0.6f);
            return LUZ(2, 0.1f - y * 2.5f);
        }
        float sx = x, sy = y + 0.46f;                                        // a estrela do campeao, em cima
        if (sqrtf(fabsf(sx)) + sqrtf(fabsf(sy)) < 0.33f) return LUZ(1, 0.6f - (sx + sy) * 3);
        return 0;
    }
    case D_VIDRO:                                 // dois reflexos
        return ate_seg(u, v, -0.62f, -0.12f, -0.12f, -0.62f) < l * 1.3f
            || ate_seg(u, v, -0.62f, 0.12f, -0.42f, -0.08f) < l * 1.3f;
    case D_SEGURANCA:                             // as barras de uma grade
        return fr((u + 0.11f) / 0.22f) < s / 0.22f * 1.2f;
    case D_BUMERANGUE: {                          // madeira laminada dobrada em V, como o cotovelo de um bumerangue: as laminas aninhadas cobrem a face
        float x = u - 0.08f, y = v - 0.08f;
        float X = (x + y) * 0.7071f, Y = (y - x) * 0.7071f;                   // na diagonal: o V abre para baixo e a direita
        float t = X - 0.9f * sqrtf(Y * Y + 0.18f * 0.18f);                    // a distancia ao longo das laminas
        float w = fmaxf(0.22f, 4.2f * s), q = t / w + 100;
        int lam = (int)floorf(q);
        float f = q - lam;
        if (f * w < 1.1f * s) return 3;                                       // a cola entre as laminas, um dourado so um pouco mais escuro
        if (!(lam & 1)) return 1;                                             // uma lamina na madeira clara, chapada
        int px = (int)floorf(u / s + 1000), py = (int)floorf(v / s + 1000);   // a outra, ainda mais clara: meio a meio com o creme
        return (px + py) & 1 ? 1 : 2;
    }
    case D_GEMEO: {                               // dois perfis de rosto, um em cada borda, olhando um para o outro (sombras, sem detalhe)
        // o quanto o rosto entra na face, de cima para baixo: o alto da cabeca, a testa, a sobrancelha, o
        // fundo do olho, o nariz, a boca, o queixo e o pescoco; o numero fica no vao entre os dois
        static const float PY[] = { -0.90f, -0.60f, -0.42f, -0.31f, -0.13f, -0.07f, -0.02f, 0.07f, 0.12f,
                                    0.19f, 0.27f, 0.39f, 0.47f, 0.56f, 0.90f };
        static const float PD[] = { 0.20f, 0.27f, 0.30f, 0.25f, 0.42f, 0.41f, 0.30f, 0.34f, 0.29f,
                                    0.33f, 0.27f, 0.34f, 0.31f, 0.18f, 0.16f };
        float x = fabsf(u - 0.08f), y = v - 0.08f, fundo = 0;
        for (int i = 0; i + 1 < (int)(sizeof PY / sizeof PY[0]); i++)
            if (y >= PY[i] && y < PY[i + 1]) { float t = (y - PY[i]) / (PY[i + 1] - PY[i]); fundo = PD[i] + (PD[i + 1] - PD[i]) * t; break; }
        return x > 0.80f - fundo ? LUZ(1, -0.2f) : 0;                         // a sombra, chapada
    }
    case D_PRISMA: {                              // o cristal lapidado: o arco-iris em faixas e as facetas brilhando
        float x = u - 0.08f, y = v - 0.08f, rr = sqrtf(x * x + y * y);
        float borda = fabsf(x) + fabsf(y);
        // as facetas: os fios de luz do meio ate as pontas
        if (borda > 0.30f && (fabsf(x) < 1.0f * s || fabsf(y) < 1.0f * s || fabsf(fabsf(x) - fabsf(y)) < 1.2f * s)) return LUZ(2, 0.95f);
        if (rr < 0.30f) return 0;                                             // o miolo claro: o numero
        float t = (x - y) * 0.5f / 0.98f + 0.5f;                              // ao longo da diagonal: o espectro
        int b = (int)floorf(t * 6);
        b = b < 0 ? 0 : b > 5 ? 5 : b;
        float luz = 0.25f - (x + y) * 0.35f;
        switch (b) {
        case 0: return LUZ(1, luz - 0.35f);       // vermelho
        case 1: return LUZ(1, luz + 0.35f);       // rosa
        case 2: return LUZ(2, luz + 0.25f);       // amarelo
        case 3: return LUZ(2, luz - 0.35f);       // laranja-ouro
        case 4: return LUZ(3, luz + 0.40f);       // azul claro
        default: return LUZ(3, luz - 0.30f);      // anil
        }
    }
    case D_FENIX: {                               // um sol nascendo da beira de baixo
        float y = v - 0.86f, rr = sqrtf(u * u + y * y);
        if (rr < 0.32f) return 1;
        if (rr < 0.40f || rr > 0.66f || y > 0) return 0;
        float a = atan2f(u, -y) / 0.5236f;
        return fabsf(fr(a + 0.5f) - 0.5f) < 0.16f ? 2 : 0;
    }
    case D_TRONO: {                               // o veludo do trono: o capitone em losangos com os botoes, o campo liso do numero e a volta de tachas de ouro rente a beira
        float x = u - 0.08f, y = v - 0.08f, g = face_g(12, u, v, NULL);
        float base = -0.05f - (x + y) * 0.30f, pelo = 0.05f * grao(u, v, s, 1, 3);
        {                                                                    // as tachas: vinte cabecas de ouro numa volta
            const float P = 6.2832f / 20, rot = -1.5708f + 0.6283f;
            float an = atan2f(y, x), a0 = roundf(an / P) * P, cm = -1;
            for (int i = 0; i < 5; i++) { float c = cosf(a0 - rot - i * 1.2566f); if (c > cm) cm = c; }
            float r0 = 0.885f * 0.76f / cm, tx = x - r0 * cosf(a0), ty = y - r0 * sinf(a0), rr = 0.048f + 0.5f * s;
            if (tx * tx + ty * ty < rr * rr) return LUZ(3, 0.55f - (tx + ty) * 9);
        }
        if (g > 0.80f) return g < 0.80f + 1.3f * s / 0.76f ? LUZ(2, -0.45f) : LUZ(1, base - 0.12f + pelo);   // o debrum e a faixa das tachas
        if (g < 0.40f) return LUZ(1, base + 0.18f + pelo);                    // o campo liso do numero
        const float C = 0.25f;                                                // o capitone: losangos estofados
        float a = (x + y) * 0.7071f / C + 0.5f, b = (x - y) * 0.7071f / C + 0.5f, fa = fr(a) - 0.5f, fb = fr(b) - 0.5f;
        float ea = (0.5f - fabsf(fa)) * C, eb = (0.5f - fabsf(fb)) * C;      // ate o vinco de cada lado
        if (ea * ea + eb * eb < (0.030f + 0.5f * s) * (0.030f + 0.5f * s)) return LUZ(2, -0.2f - (fa + fb) * 0.8f);   // o botao
        if (ea < 0.8f * s || eb < 0.8f * s) return LUZ(2, -0.35f);            // o vinco
        float m = fmaxf(fabsf(fa), fabsf(fb)) * 2;
        return LUZ(1, base + 0.10f - fa * 0.55f - m * m * 0.30f + pelo);      // a almofada, clara do lado de cima a esquerda
    }
    case D_CAVALO: {                              // as tabuas pregadas do cavalo de madeira: o veio, as juntas e os pregos nas pontas
        float x = u - 0.08f, y = v - 0.08f;
        const float L = 0.34f;
        float p = x / L + 0.5f, f = p - floorf(p);
        int k = (int)floorf(p + 100) - 100;
        if (f < 1.3f * s / L) return LUZ(2, -0.6f);                           // a junta entre as tabuas
        float luz = 0.12f - (x + y) * 0.30f + ((int)(hash2(k + 40, 7) % 5) - 2) * 0.06f;
        luz += 0.12f * ruido(u / 0.035f + k * 3.1f, v / 0.40f);               // o veio, comprido de cima a baixo
        if (f < 2.6f * s / L) luz += 0.20f;                                   // a quina da tabua que pega a luz
        else if (f > 1 - 1.4f * s / L) luz -= 0.25f;                          // e a do outro lado, na sombra
        float kx = k * L, ky = 0.98f - fabsf(kx) - 0.15f;                     // os pregos: um em cada ponta da tabua, rente a beira
        for (int e = -1; e <= 1; e += 2) {
            float nx = x - kx, ny = y - e * ky, nd = nx * nx + ny * ny;
            if (ky > 0.30f && nd < (0.028f + 0.5f * s) * (0.028f + 0.5f * s)) return LUZ(3, 0.5f - (nx + ny) * 12);
        }
        return LUZ(1, luz);
    }
    case D_BERSERKER: {                           // o escudo viking: tabuas pintadas de vermelho, a tinta gasta na beira, os rebites e tres lanhos de garra
        float t, g = face_g(20, u, v, &t), x = u - 0.08f, y = v - 0.08f;
        for (int k = 0; k < 12; k++) {                                      // os rebites, numa volta perto da beira
            float a = k * 0.5236f + 0.2618f, rx = x - 0.66f * cosf(a), ry = y - 0.66f * sinf(a), rd = rx * rx + ry * ry;
            if (rd < (0.030f + 0.5f * s) * (0.030f + 0.5f * s)) return LUZ(3, 0.5f - (rx + ry) * 12);
        }
        for (int k = 0; k < 3; k++) {                                       // os lanhos: a garra arrancou a tinta e mostra a madeira
            float d = (x + 0.42f) * 0.80f - (y + 0.30f) * 0.60f - (k - 1) * 0.09f, ao = (x + 0.42f) * 0.60f + (y + 0.30f) * 0.80f;
            float w = (0.030f + 0.5f * s) * (1 - ao * ao / 0.05f);
            if (fabsf(ao) < 0.21f && fabsf(d) < w) return d < -w * 0.3f ? LUZ(2, -0.7f) : LUZ(2, 0.1f);   // o fundo do lanho e a beira da madeira
        }
        const float L = 0.30f;
        float p = x / L + 0.5f, f = p - floorf(p);
        int k = (int)floorf(p + 100) - 100;
        float luz = 0.0f - (x + y) * 0.35f + ((int)(hash2(k + 80, 5) % 5) - 2) * 0.05f;
        if (f < 1.2f * s / L) return LUZ(1, luz - 0.55f);                   // a junta das tabuas, por baixo da tinta
        float gasto = g + 0.10f * ruido(u / 0.06f + 4, v / 0.06f) + 0.05f * grao(u, v, s, 1, 6);
        if (gasto > 0.95f) return LUZ(2, 0.10f - (x + y) * 0.3f);            // a tinta gasta na beira: a madeira
        return LUZ(1, luz + 0.10f * ruido(u / 0.03f + k * 2.0f, v / 0.30f));
    }
    case D_CAPITAO: {                             // o quepe de capitao, grande, em cima do numero: a copa branca, a fita, a pala e a ancora
        float x = u - 0.08f, y = v - 0.08f;
        float pala = -0.31f + 0.06f * (x / 0.44f) * (x / 0.44f);
        if (fabsf(x) < 0.44f && y > pala - 0.04f && y < pala + 0.04f) return LUZ(3, 0.5f - x * 1.5f);   // a pala, brilhando
        if (fabsf(x) < 0.37f && y > -0.44f && y <= pala - 0.04f) {         // a fita preta, com o cordao de ouro
            if (y > -0.41f && y < -0.38f) return LUZ(2, 0.3f - x * 2);
            return 3;
        }
        float cx2 = x / 0.40f, cy2 = (y + 0.44f) / 0.27f, q = cx2 * cx2 + cy2 * cy2;   // a copa branca, abaulada
        if (y <= -0.44f && q < 1) {
            if (q > (1 - 1.1f * s / 0.27f) * (1 - 1.1f * s / 0.27f)) return 3;         // o contorno de cima, fino
            float ax = x, ay = y + 0.56f;                                    // a ancora, no meio da frente
            if ((fabsf(ax) < s * 0.7f && fabsf(ay) < 0.075f) || (fabsf(ay + 0.045f) < s * 0.7f && fabsf(ax) < 0.055f)
                || (fabsf(sqrtf(ax * ax + (ay + 0.01f) * (ay + 0.01f)) - 0.07f) < s * 0.7f && ay > 0.02f)) return LUZ(2, 0.5f);
            return LUZ(1, 0.7f - cx2 * 0.5f + cy2 * 0.3f);
        }
        return 0;
    }
    case D_VIUVA: {                               // a teia
        float a = atan2f(v, u);
        if (fabsf(sinf(4 * a)) * ro < l) return 1;
        return fabsf(ro - 0.28f) < l || fabsf(ro - 0.52f) < l || fabsf(ro - 0.76f) < l;
    }
    case D_CHECKPOINT: {                          // a bandeira de chegada na face toda, num xadrez bem discreto de verde claro
        float x = u - 0.08f, y = v - 0.08f;
        float a = (x + y) * 0.7071f, b = (x - y) * 0.7071f;                 // os quadros alinhados com as beiras
        int i = (int)floorf(a / 0.16f + 50), j = (int)floorf(b / 0.16f + 50);
        if (fabsf(x) + fabsf(y) < 0.30f) return 0;                          // em volta do numero, liso
        return (i + j) & 1 ? LUZ(1, 0.62f - (x + y) * 0.15f) : 0;
    }
    case D_AUTOFAGIA: {                           // o ouroboros: a cobra da a volta no numero e morde o proprio rabo, no alto a esquerda
        float x = u - 0.08f, y = v - 0.08f, rr = sqrtf(x * x + y * y);
        const float R0 = 0.50f;
        float t = atan2f(x, -y) / 6.2832f;                                    // 0 em cima, no sentido do relogio
        if (t < 0) t += 1;
        {                                                                     // a cabeca: no alto a esquerda, o focinho no rabo
            const float th = 0.935f * 6.2832f;
            float hx = R0 * sinf(th), hy = -R0 * cosf(th), dx = cosf(th), dy = sinf(th);
            float a = (x - hx) * dx + (y - hy) * dy, b = -(x - hx) * dy + (y - hy) * dx;   // ao longo e de lado (b < 0: por fora)
            float lb = 0.105f * (a > 0 ? 1 - 0.45f * a / 0.16f : 1);
            float q = (a / 0.16f) * (a / 0.16f) + (b / lb) * (b / lb);
            if (q < 1) {
                float ex = a - 0.015f, ey = b + 0.045f;                       // o olho, do lado de fora
                if (ex * ex + ey * ey < (0.030f + 0.5f * s) * (0.030f + 0.5f * s))
                    return ex * ex + ey * ey < 0.012f * 0.012f && ex < 0 && ey < 0 ? LUZ(1, 0.9f) : 2;
                if (a > 0.05f && fabsf(b - 0.012f) < 0.8f * s) return 3;     // a boca
                if (q > 0.80f) return 3;                                      // o contorno
                return LUZ(1, 0.25f - b * 2.5f - a * 0.8f);
            }
        }
        if (t < 0.015f || t > 0.92f) return 0;                                // o rabo entra na boca
        float w = 0.020f + 0.072f * fminf(1, (t - 0.015f) / 0.80f), d = rr - R0;
        if (fabsf(d) > w + l * 0.5f) return 0;
        float e = d / w;
        if (fabsf(e) > 1 - 1.1f * s / w) return 3;                            // o contorno
        if (fabsf(fr(t * 26) - 0.5f) < 0.16f && fabsf(e) < 0.55f) return 3;   // as escamas no dorso
        return LUZ(1, 0.30f - e * 0.35f * ((x + y) / (rr + 0.01f)) - e * e * 0.25f);   // o corpo roliço, com a luz de cima a esquerda
    }
    case D_ECO: {                                 // o eco: a forma do dado se repete da beira ate o centro, em faixas de lilas e roxo bem fracos, mais apagadas para dentro
        float g = face_g(6, u, v, NULL);
        float f = g / 0.105f;
        int k = (int)floorf(f);
        if (k & 1) return 0;                                                  // a faixa do proprio lilas
        float apaga = 0.70f - g * 0.40f;                                      // mais clara perto do centro
        return LUZ(3, apaga - (u + v) * 0.10f);
    }
    case D_DOMINO:                                // a pedra de domino: a linha do meio e o pino
        if (u * u + v * v < 0.075f * 0.075f) return 2;
        return fabsf(v) < l * 1.4f && fabsf(u) < 0.74f;
    case D_ANCORA: {                              // a ancora, por tras do numero
        float y = v - 0.20f;                      // o meio do corpo do d4
        float w = 0.045f + l * 0.5f;
        if (fabsf(sqrtf(u * u + (y + 0.38f) * (y + 0.38f)) - 0.075f) < w * 0.8f) return 1;     // a argola
        if (fabsf(u) < w && y > -0.31f && y < 0.33f) return 1;                                   // a haste
        if (fabsf(y + 0.19f) < w * 0.85f && fabsf(u) < 0.19f) return 2;                          // o cepo
        float dd = sqrtf(u * u + (y + 0.02f) * (y + 0.02f));
        if (y > 0.08f && fabsf(dd - 0.33f) < w) return 1;                                        // os bracos
        float px = fabsf(u) - 0.31f, py = y - 0.12f;                                             // as pontas
        if (py < 0 && py > -0.12f && fabsf(px + py * 0.5f) < w * 0.9f) return 1;
        return 0;
    }
    case D_MARTIR: {                              // a coroa de espinhos na beira -- um ramo seco e torto, os espinhos para dentro -- e o sangue em quatro espinhos, pingando; o miolo liso para o numero
        const float cu = 0.07f, cv = 0.24f, a = 0.5f;
        float g = -1, t = 0; int lado = 0;
        for (int i = 0; i < 3; i++) {                              // a beira mais perto (como na borda_d4), e qual e: 0 embaixo, 1 em cima a esquerda, 2 em cima a direita
            float an = 1.5708f + i * 2.0944f, nx = cosf(an), ny = sinf(an);
            float d = ((u - cu) * nx + (v - cv) * ny) / a;
            if (d > g) { g = d; t = ((u - cu) * -ny + (v - cv) * nx) / (a * 1.732f); lado = i; }
        }
        const float K = 26.0f, LT = 0.11f;                         // um espinho a cada ~5 px de beira; o comprimento dele, em raios
        float hw = fmaxf(0.085f, l * 2.4f) * (1 + 0.25f * sinf(t * 11 + lado * 2.1f));   // o ramo, um pouco mais grosso aqui e ali
        float gc = 0.845f + 0.035f * sinf(t * 7 + lado), dg = g - gc;   // e torto
        float k = roundf(t * K / 6.2832f), tk = k * 6.2832f / K;
        bool sangra = (lado == 1 && (k == -1 || k == 2)) || (lado == 2 && k == 1) || (lado == 0 && k == -2);   // os quatro espinhos com sangue
        float ao = (t - tk) * a * 1.732f;
        if (fabsf(dg) < hw) {
            if (sangra && dg < 0 && fabsf(ao) < 0.07f) return LUZ(1, 0.05f - (u + v) * 0.2f);   // o sangue escorrendo pelo ramo
            return LUZ(2, 0.20f - dg / hw * 0.30f * (lado ? 1 : -1) - (u + v) * 0.20f);
        }
        float g0 = gc - hw * 0.7f, n = (g0 - g) * a, inc = ((int)k & 1) ? 0.55f : -0.55f;   // o espinho sai inclinado, um para cada lado
        float m = ao - n * inc;
        if (fabsf(tk) < 0.8f && n > -0.02f && n < LT && fabsf(m) < 0.036f * (1 - n / LT) + l * 0.35f) {
            if (sangra && n > LT * 0.35f) return m < 0 ? 3 : LUZ(1, 0.1f);      // a ponta molhada de sangue
            return LUZ(2, m < 0 ? -0.25f : -0.75f);
        }
        if (sangra && lado) {                                      // a gota pingando da ponta (nas beiras de cima), caindo reto para baixo
            float an = 1.5708f + lado * 2.0944f, nx = cosf(an), ny = sinf(an);
            float al = tk * a * 1.732f + LT * inc, gb = (gc - hw * 0.7f) * a - LT;   // a ponta do espinho: ao longo da beira e para dentro
            float px = cu + nx * gb - ny * al, py = cv + ny * gb + nx * al;
            float gx = u - px, gy = v - (py + 0.09f), rg = 0.055f + l * 0.3f;
            float rr = gy < 0 ? rg * (1 + gy / (rg * 2.0f)) : rg;          // a gota, afinando para cima
            if (gy > -rg * 2.0f && gx * gx + fmaxf(0, gy) * fmaxf(0, gy) < rr * rr)
                return gx + gy < -0.02f ? 3 : LUZ(1, 0.15f - (gx + gy) * 6);
        }
        return 0;
    }
    case D_PUXA_FILA: {                           // a faixa de desfile na beira, listrada para a frente, e o miolo de setinhas para a direita: tudo quase branco
        float g = face_g(8, u, v, NULL), x = u - 0.08f, y = v - 0.08f;
        if (g > 0.70f && g < 0.94f) {                                        // a faixa: as divisas apontando para a direita
            float f = fr((x + 0.55f * fabsf(y)) / 0.14f);
            return f < 0.34f ? 0 : LUZ(1, 0.62f - (x + y) * 0.08f);
        }
        if (g > 0.70f - 1.2f * s / 0.69f && g <= 0.70f) return LUZ(1, 0.40f);   // o fio de dentro
        // o miolo: fileiras de setinhas ">", alternando dois rosas bem claros
        const float C = 0.15f;
        float cx = floorf(x / C + 50) - 50, cy = floorf(y / C + 50) - 50;
        float lx = x - (cx + 0.5f) * C, ly = y - (cy + 0.5f) * C;
        float d = lx + 0.9f * fabsf(ly) - 0.02f;
        if (fabsf(ly) < 0.045f && fabsf(d) < 0.014f + 0.4f * s)
            return ((int)(cx + cy) & 1) ? LUZ(1, 0.62f) : LUZ(1, 0.80f);
        return 0;
    }
    case D_COVEIRO: {                             // a lapide com a cruz, fincada no monte de terra, e a pa ao lado
        // O monte de terra, de lado a lado embaixo, por cima do pe da lapide e da lamina da pa.
        float monte = 0.47f + 0.10f * (u * u / 0.64f);
        if (v > monte) {
            if (v < monte + s * 1.3f) return LUZ(2, 0.75f);                                 // a beira de cima, na luz
            uint32_t h = hash2((int)floorf(u / (1.6f * s) + 500), (int)floorf(v / (1.6f * s) + 500));
            float l = -0.15f - 1.2f * (v - monte) - 0.25f * u;
            return LUZ(2, h % 7 == 0 ? l + 0.55f : h % 11 == 0 ? l - 0.6f : l);              // torroes e pedrinhas
        }
        // A lapide: o arco em cima, o retangulo ate o chao.
        const float LW = 0.37f, LT = -0.12f;
        float dy = v - LT;
        bool arco = v < LT;
        float dd = arco ? sqrtf(u * u + dy * dy) : fabsf(u);
        if (dd < LW + s * 1.1f) {
            if (dd > LW) return 3;                                                          // o contorno
            float nx = arco ? u / (dd + 1e-4f) : (u > 0 ? 1 : -1), ny = arco ? dy / (dd + 1e-4f) : 0;
            if (dd > LW - s * 1.6f) return LUZ(1, 0.15f + 0.85f * luz_beira(nx, ny));       // o chanfro da pedra
            // a cruz gravada no alto: o sulco escuro e a beira de baixo, clara
            float cy0 = LT - 0.20f, t = s * 0.55f + 0.012f;
            bool cruz = (fabsf(u) < t && v > cy0 - 0.13f && v < cy0 + 0.10f) || (fabsf(v - cy0 + 0.04f) < t && fabsf(u) < 0.085f);
            if (s < 0.075f && cruz) return LUZ(1, -1);
            bool luz_cruz = (fabsf(u - s) < t && v > cy0 - 0.13f + s && v < cy0 + 0.10f + s) || (fabsf(v - cy0 + 0.04f - s) < t && fabsf(u - s) < 0.085f);
            if (s < 0.075f && luz_cruz) return LUZ(1, 0.9f);
            // o granito: manchas largas e pintas
            float l = 0.20f - 0.35f * (u + v) + 0.22f * ruido(u / 0.22f + 7, v / 0.22f);
            uint32_t h = hash2((int)floorf(u / (1.4f * s) + 300), (int)floorf(v / (1.4f * s) + 300));
            if (h % 17 == 0) l -= 0.5f;
            return LUZ(1, l);
        }
        // A pa, a direita: a lamina de aco fincada na terra, o cabo de madeira e a empunhadura em T.
        float lx = u - 0.585f, ly = v - 0.36f;                                              // a lamina: o meio dela
        bool lamina = fabsf(lx) < 0.15f && ly > -0.17f && (ly < 0.02f || lx * lx / 0.0225f + (ly - 0.02f) * (ly - 0.02f) / 0.04f < 1);
        if (lamina) {
            bool beira = fabsf(lx) > 0.15f - s * 1.1f || ly < -0.17f + s * 1.1f
                      || (ly > 0.02f && lx * lx / 0.0225f + (ly - 0.02f) * (ly - 0.02f) / 0.04f > 0.78f);
            if (beira) return 3;
            if (ly < -0.17f + s * 2.2f) return LUZ(1, 0.95f);                              // o friso de cima, na luz
            return LUZ(1, 0.75f - 1.5f * (lx + 0.15f) / 0.30f);                            // o aco: claro a esquerda
        }
        float ax = 0.66f, ay = -0.52f, bx = 0.595f, by = 0.19f;                             // o cabo, da empunhadura a lamina
        float cabo = ate_seg(u, v, ax, ay, bx, by), w = 0.04f + s * 0.5f;
        if (cabo < w + s) {
            if (cabo > w) return 3;
            float lado = (u - ax) - (v - ay) * (bx - ax) / (by - ay);                        // de -w a w, atravessando o cabo
            return LUZ(2, 0.75f - 1.5f * (lado + w) / (2 * w));
        }
        if (fabsf(v - ay) < 0.035f + s && fabsf(u - ax) < 0.11f + s)                       // a empunhadura
            return fabsf(v - ay) > 0.035f || fabsf(u - ax) > 0.11f ? 3 : LUZ(2, 0.4f);
        {                                                                                   // o fundo: a nevoa da noite sobre o muro, escura e calma
            float l = -0.45f - 0.30f * (u + v) + 0.12f * ruido(u / 0.30f + 2, v / 0.30f + 5);
            return LUZ(1, l);
        }
    }
    case D_HEXA: {                                // o favo de mel: os alveolos de seis lados, a cera clara nas paredes, o mel ambar e alguns tampados
        const float W = 0.36f, H = W * 0.866f;
        int j0 = (int)floorf(v / H + 200) - 200;
        float best = 9, bx = 0, by = 0;
        int bi = 0, bj = 0;
        for (int j = j0 - 1; j <= j0 + 1; j++) {
            float desl = (j & 1) ? W * 0.5f : 0;
            int i0 = (int)floorf((u - desl) / W + 200) - 200;
            for (int i = i0 - 1; i <= i0 + 1; i++) {
                float cx = i * W + desl, cy = j * H, d = (u - cx) * (u - cx) + (v - cy) * (v - cy);
                if (d < best) { best = d; bx = u - cx; by = v - cy; bi = i; bj = j; }
            }
        }
        float hd = bitola(bx, by, 6, W * 0.5f, 0, 0, 0.5236f);                 // 1 na parede do alveolo
        if (hd > 1 - 1.5f * s / (W * 0.5f)) return LUZ(2, 0.55f - (bx + by) * 1.2f);   // a parede de cera
        bool tampado = hash2(bi + 50, bj + 50) % 7 == 0;
        float luz = 0.05f - (u + v) * 0.22f + (bx + by) * 1.1f;                // o mel: mais escuro em cima a esquerda do alveolo, que e fundo
        return tampado ? LUZ(2, 0.30f - (bx + by) * 1.2f) : LUZ(1, luz);
    }
    case D_OURICO: {                              // os espinhos em volta, para dentro
        float x = u - 0.08f, y = v - 0.08f;       // o meio do corpo
        float e = fabsf(x) > fabsf(y) ? fabsf(x) : fabsf(y);
        float along = fabsf(x) > fabsf(y) ? y : x;
        return e > 0.66f - 0.18f * tri(along / 0.22f + 0.5f);
    }
    case D_CALIBRE: {                             // o aluminio anodizado verde-lima, escovado, a escala do paquimetro nas beiras e a mirinha em volta do numero
        float t = 0, g = borda_d4(u, v, &t), x = u - 0.07f, y = v - 0.25f;
        float dd = sqrtf(x * x + y * y);
        if (fabsf(dd - 0.30f) < l * 1.2f) return LUZ(3, 0.1f);              // a mira: o anel
        if (dd > 0.22f && dd < 0.40f && (fabsf(x) < l * 1.2f || fabsf(y) < l * 1.2f)) return LUZ(3, 0.1f);   // e a cruz
        float luz = 0.0f - (x + y) * 0.40f + 0.06f * grao(u, v, s, 1, 2) * (fr(v / (2 * s)) < 0.5f);
        if (g > 0.74f) {
            float q = t * 10 + 50, fq = q - floorf(q);
            bool longo = ((int)floorf(q) % 5) == 0, curto = fq < 1.1f * s / 0.087f;
            if (curto && (g > 0.86f || (longo && g > 0.74f))) return LUZ(2, -0.1f);   // os tracos da escala
        }
        if (fabsf(g - 0.70f) < 0.6f * s / 0.5f) return LUZ(1, luz - 0.35f);  // o friso da escala
        return LUZ(1, luz);
    }
    case D_SABOTADOR: {                           // a engrenagem de aco com um dente quebrado e a chave de latao travada nela
        float d = sqrtf(u * u + v * v), an = atan2f(v, u);
        const float RI = 0.43f, RO = 0.56f, RT = 0.71f;           // o furo (o numero), o anel e a ponta dos dentes
        // A chave de boca, na diagonal: o cabo embaixo a esquerda (por tras da
        // engrenagem) e a cabeca em cima a direita, por cima dela, com a boca
        // em C mordendo um dente.
        float t = (u - v) * 0.7071f, w = (u + v) * 0.7071f;      // ao longo da diagonal (para cima a direita) e de lado
        int chave = 0;
        float bt = t - 0.60f, bd = sqrtf(bt * bt + w * w), ba = atan2f(w, -bt);   // a cabeca; ba = 0 na direcao do meio
        const float CR = 0.21f, CI = 0.10f;
        bool boca = fabsf(ba) < 0.62f && bd > 0;                  // a abertura, virada para o meio
        if (bd < CR + s * 1.1f && !(boca && bd < CR + s * 1.1f && bt < 0) && bd > CI - s * 1.1f) {
            chave = bd > CR || bd < CI ? 3 : 1;
        } else if (bd < CR + s * 1.1f && boca && bt < 0 && bd > CI - s * 1.1f) chave = 0;
        if (t > -1.05f && t < -0.52f && fabsf(w) < 0.085f + s) chave = fabsf(w) > 0.085f || t < -1.0f ? 3 : 1;   // o cabo
        if (chave && t > 0.30f) {                                  // a cabeca vai por cima de tudo
            if (chave == 3) return 3;
            return LUZ(2, 0.15f - 0.85f * w / (bd + 1e-4f));      // o latao: claro do lado de cima a esquerda
        }
        // A engrenagem: os oito dentes, um deles partido, e a rachadura.
        float fa = fr(an / 6.2832f * 8 + 0.5f) - 0.5f;            // -0.5..0.5 entre dois dentes
        int dente = (int)floorf(an / 6.2832f * 8 + 0.5f + 8) % 8;
        bool partido = dente == 5;                                 // o dente em cima a esquerda: quebrado
        float alto = fabsf(fa) < 0.20f ? RT - (partido ? 0.10f : 0) : RO;
        if (d > RI - s * 1.1f && d < alto + s * 1.1f) {
            if (d < RI || d > alto) return 3;                     // os contornos
            if (fabsf(fa) < 0.21f && fabsf(fa) > 0.20f - s * 1.4f / (d * 6.2832f / 8) && d > RO) return 3;   // os lados do dente
            // a rachadura: do dente partido ate o furo, em zigue-zague
            float ca = -2.356f + 0.10f * sinf(d * 38), dr = fabsf(an - ca) * d;
            if (dr < s * 0.9f && d < RT - 0.08f) return 3;
            float nx = u / (d + 1e-4f), ny = v / (d + 1e-4f), l;
            if (d < RI + s * 1.6f) l = luz_beira(nx, ny) * 0.35f;   // o colar do furo, em relevo: claro em cima a esquerda
            else if (d > alto - s * 1.6f) l = luz_beira(nx, ny) * 0.85f;   // a beira de fora
            else l = 0.10f - (0.55f + 0.60f * fminf(1, (d - RI) / (RT - RI))) * (u + v) / 0.7f + 0.10f * ruido(u / 0.15f, v / 0.15f + 3);   // mais luz nos dentes, menos rente ao numero
            return LUZ(1, l);
        }
        if (chave == 3) return 3;
        if (chave) return LUZ(2, 0.45f - 0.55f * w / 0.085f);     // o cabo: claro de um lado
        return 0;
    }
    case D_AZARAO: {                              // as setinhas verdes, todas subindo para o mesmo lado (a virada de quem esta atras)
        static const char *SETA5[5] = { "..###", "...##", "..#.#", ".#...", "#...." };
        static const char *SETA4[4] = { ".###", "..##", ".#.#", "#..." };
        bool miudo = s > 1 / 30.0f;                                           // no dado pequeno, a seta de 4 pixels
        int N = miudo ? 7 : 9, M = miudo ? 4 : 5, o = (N - M) / 2;            // N: o passo da grade, em pixels
        int py = (int)floorf(v / s + 1000), fila = py / N, des = (fila & 1) * (N / 2 + 1);   // as fileiras desencontradas
        int px = (int)floorf(u / s + 1000) + des, col = px / N;
        int i = px % N - o, k = py % N - o;
        if (i < 0 || k < 0 || i >= M || k >= M) return 0;
        // so a seta inteira: o meio da casa longe do numero e dentro do triangulo, sem encostar no aro
        float nx = (col * N + N * 0.5f - des - 1000) * s - 0.07f, ny = (fila * N + N * 0.5f - 1000) * s - 0.24f;
        float limpo = fmaxf(0.25f, 5.5f * s), m = 0.60f - 3.0f * s;           // m: ate onde vai a casa, nos dois lados de cima
        if (nx * nx * 0.8f + ny * ny < limpo * limpo) return 0;
        if (ny > m - 0.12f || -0.866f * nx - 0.5f * ny > m || 0.866f * nx - 0.5f * ny > m) return 0;
        return (miudo ? SETA4[k][i] : SETA5[k][i]) == '#';
    }
    case D_AMPULHETA: {                           // dois triangulos pelo apice, as bases nas bordas
        float a = fabsf(v) - fabsf(u);
        if (fabsf(a) < l * 0.8f) return 3;
        if (a < 0) return 0;
        return v < 0 ? 1 : 2;                     // a areia de cima, mais clara, e a que ja caiu
    }
    case D_AGIOTA: {                              // o agiota de terno risca-de-giz: o colarinho em cima, a gravata e o paleto abotoado
        float x = u - 0.07f, gx = fabsf(x);
        // O V do paleto: aberto em cima (a camisa e a gravata), fechando no botao, embaixo do numero.
        const float BOTAO = 0.60f, VA = 0.0f, WA = 0.44f;
        float w = v < VA ? 9 : WA * (BOTAO - v) / (BOTAO - VA);
        if (v < BOTAO && gx < w) {
            if (v > -0.48f && v < -0.36f && gx < 0.058f - (v + 0.48f) * 0.15f) {          // o no da gravata
                return gx > 0.058f - (v + 0.48f) * 0.15f - s * 1.1f ? LUZ(2, -0.9f) : LUZ(2, 0.5f - x * 4);
            }
            if (v >= -0.36f && v < 0.54f) {                                              // a gravata: larga, listrada, em ponta
                float gw = 0.045f + (v + 0.36f) * 0.10f, ponta = (v - 0.40f) / 0.14f;
                if (ponta > 0) gw *= 1 - ponta;
                if (gx < gw) {
                    if (v > -0.20f && v < -0.16f) return LUZ(3, 0.6f);                  // o prendedor de ouro
                    if (gx > gw - s * 1.1f) return LUZ(2, -0.9f);
                    if (fabsf(fr((v - x * 1.2f) / 0.10f) - 0.5f) < 0.10f) return LUZ(2, -0.4f);   // as listras da gravata
                    return LUZ(2, 0.45f - x * 3 - (v + 0.2f) * 0.5f);
                }
            }
            for (int i = -1; i <= 1; i += 2) {                                           // as pontas do colarinho, abrindo do no
                float cx2 = x - i * 0.055f, cy2 = v + 0.44f, t = cy2 / 0.24f;
                if (t > 0 && t < 1 && fabsf(cx2 - i * t * 0.17f) < s * 0.7f) return LUZ(1, -0.8f);
                if (t > 0 && t < 1 && fabsf(cx2 - i * t * 0.17f - i * s * 1.2f) < s * 0.6f) return LUZ(1, 0.9f);   // a sombra da ponta
            }
            if (v >= VA && gx > w - s * 1.2f) return LUZ(1, -1);                        // a beira da lapela
            return 0;                                                                    // a camisa: o corpo, com o numero
        }
        if (v >= VA && v < BOTAO && gx < w + 0.07f) return gx > w + 0.07f - s * 1.1f ? LUZ(1, -1) : LUZ(1, 0.55f);   // a lapela
        float bx = x, by = v - BOTAO - 0.02f;                                            // o botao fechado
        if (bx * bx + by * by < 0.045f * 0.045f) return LUZ(3, 0.5f - (bx + by) * 8);
        if (v > BOTAO + 0.06f && fabsf(x - (v - BOTAO) * 0.15f) < s * 0.6f) return LUZ(1, -1);   // a abertura embaixo do botao
        float mx = u + 0.42f, my = v - 0.46f;                                            // a moeda de ouro no bolso do paleto
        if (mx * mx + my * my < 0.075f * 0.075f) return LUZ(3, 0.7f - (mx + my) * 6);
        if (fabsf(my + 0.07f) < s * 0.6f && fabsf(mx) < 0.12f) return LUZ(1, -1);       // a boca do bolso
        if (fr((u + 3) / (4 * s)) < 0.26f) return LUZ(1, 0.9f);                          // a risca de giz
        return LUZ(1, 0.15f - (u + v) * 0.6f);                                           // o paleto, na luz de cima
    }
    case D_MEDUSA: {                              // a tranca de duas cobras dando a volta inteira rente a beira, uma por cima da outra a cada cruzamento; o meio de pedra lisa para o numero
        float x = u - 0.08f, y = v - 0.08f, g = face_g(12, u, v, NULL);
        if (g < 0.55f) return 0;
        float an = atan2f(y, x), o = sinf(an * 7), ap = 0.085f, w = 0.085f;
        float d[2] = { g - (0.80f + ap * o), g - (0.80f - ap * o) };
        int cima = cosf(an * 7) > 0 ? 0 : 1;                                  // quem passa por cima neste cruzamento
        for (int k = 0; k < 2; k++) {
            int c = k == 0 ? cima : 1 - cima;
            float e = d[c] / w;
            if (fabsf(e) > 1) continue;
            if (fabsf(e) > 1 - 1.3f * s / (w * 0.76f)) return 2;              // o contorno
            float q = fabsf(fr(an * 7 / 3.1416f * 3 + c * 0.5f) - 0.5f) * 2;  // os losangos do dorso
            if (q + fabsf(e) * 0.9f < 0.42f) return LUZ(3, 0.2f - e * 0.4f);
            return LUZ(1, 0.30f - e * 0.55f - (x + y) * 0.2f);
        }
        return 0;
    }
    case D_RANCOR: {                              // os arranhoes em diagonal na faixa da borda dos tres lados, de tres em tres (a garra)
        float tt, g = borda_d4(u, v, &tt);
        if (g < 0.58f || g > 0.97f) return 0;
        float ao = (tt + 1) * 20.8f, fundo = (1 - g) * 12;                    // ao longo da borda e para dentro, em pixels do dado da mesa
        float m = fmodf(ao + fundo + 400, 13.0f);
        int risco = m < 1.2f ? 1 : m >= 2.6f && m < 3.8f ? 2 : m >= 5.2f && m < 6.4f ? 3 : 0;
        if (!risco) return 0;
        return risco != 2 && (fundo < 1.2f || fundo > 4.0f) ? 0 : 2;          // o do meio, mais comprido
    }
    case D_ESPERANCA: {                           // a luz que sobe do ponto mais baixo, em leque
        const float hu = 0.08f, hv = 0.84f;      // a ponta de baixo do losango
        float dx = u - hu, dy = v - hv, dd = sqrtf(dx * dx + dy * dy);
        if (dd < 0.20f) return 2;                                            // a luz
        if (dd < 0.28f) return 0;
        float an = atan2f(-dy, dx) / 3.1416f * 11;                           // onze raios no meio circulo
        float w = fabsf(fr(an) - 0.5f) * 3.1416f / 11 * dd;                  // distancia ao raio, em raios
        if (w > 0.018f + dd * 0.03f + l * 0.4f) return 0;
        return (int)floorf(an) % 2 ? 1 : 3;                                  // raios em dois tons
    }
    case D_PONTE: {                               // um salto: o arco tracejado entre dois pontos
        const float cu = 0.07f, cv = 0.62f, ra = 0.48f;
        for (int m = -1; m <= 1; m += 2) {
            float x = u - cu - m * ra, y = v - cv;
            if (x * x + y * y < 0.075f * 0.075f) return 2;                   // os pontos das pontas
        }
        float dx = u - cu, dy = v - cv, dd = sqrtf(dx * dx + dy * dy);
        if (dy > 0) return 0;
        if (fabsf(dd - ra) < 0.035f + l * 0.5f)
            return fr(atan2f(-dy, dx) / 3.1416f * 7 + 0.25f) < 0.6f ? 1 : 0;   // o arco, em tracos
        return dd < ra - 0.07f ? 3 : 0;                                      // o vao por baixo
    }
    case D_GARIMPEIRO: {                          // o barranco da mina: camadas de terra em tons vizinhos, onduladas, e as pepitas de ouro presas entre os pontos
        float x = u - 0.08f, y = v - 0.08f;
        static const float P[6][2] = { { 0.02f, -0.66f }, { -0.66f, -0.18f }, { 0.68f, 0.20f },
                                       { -0.20f, 0.66f }, { 0.24f, -0.22f }, { -0.24f, 0.24f } };
        for (int i = 0; i < 6; i++) {                                         // as pepitas, tortas, com o brilho de cima
            float px = x - P[i][0], py = y - P[i][1], an = atan2f(py, px);
            float rr = (0.060f + 0.012f * sinf(an * 3 + i)) * (i > 3 ? 0.8f : 1);
            float pd = sqrtf(px * px + py * py);
            if (pd < rr) return pd > rr - 1.2f * s ? LUZ(2, -0.4f) : LUZ(3, 0.6f - (px + py) * 8);   // a pepita, com a beira de terra escura
        }
        float f = (y + 0.06f * sinf(x * 3.4f + 1.0f) + 0.03f * ruido(u * 3, v * 3)) / 0.22f + 20.5f;
        int c = (int)floorf(f), k = c % 3;
        float fc = f - c, luz = 0.55f - (x + y) * 0.15f + (fc < 0.15f ? -0.10f : 0) + 0.04f * grao(u, v, s, 1, 9);
        static const float CAMADA[3] = { 0.0f, 0.16f, -0.12f };
        return LUZ(1, luz + CAMADA[k]);                                       // tres camadas de areia clara, so a luz muda de uma para a outra
    }
    case D_FANTASMA: {                            // o lencol: os olhos em cima do ponto (a boca), e a barra ondulada embaixo
        float x = u - 0.08f;
        for (int i = -1; i <= 1; i += 2) {                                   // os olhos ocos, ovais
            float ex = (x - i * 0.17f) / 0.07f, ey = (v + 0.18f) / 0.10f;
            if (ex * ex + ey * ey < 1) return ex * ex + ey * ey < 0.3f && ex < 0 && ey < 0 ? 1 : 3;
        }
        float barra = 0.58f + 0.06f * sinf(u * 14 + 0.6f);
        if (v > barra) return v < barra + s * 1.3f ? 2 : LUZ(3, -0.6f);    // a barra do lencol, e o escuro por baixo dele
        if (v > barra - 0.08f) return LUZ(2, 0.6f);                          // a sombra da dobra, junto da barra
        return 0;
    }
    case D_POTE_QUENTE: {                         // o calor do pote: ondas em losango pela face toda, mais quentes perto do meio; o numero no campo calmo
        float dd = (fabsf(u - 0.08f) + fabsf(v - 0.08f)) / 0.99f;
        if (dd < 0.30f) return 0;
        float f = fr((dd - 0.30f) / 0.115f);
        if (f > 0.30f) return 0;
        return dd < 0.55f ? 2 : 1;
    }
    case D_PREVISIVEL: {                          // o papel quadriculado: a grade azul clara e a escadinha que sobe, um degrau por lance, na beira de baixo
        float x = u - 0.08f, y = v - 0.08f;
        if (x > -0.48f && x < 0.48f) {
            float q = (x + 0.48f) / 0.16f;
            int k = (int)q;
            float yk = 0.52f - k * 0.06f, w = 1.0f * s + 0.010f;
            if (fabsf(y - yk) < w) return LUZ(2, 0.1f);                     // o piso do degrau
            if (k > 0 && q - k < (2 * w) / 0.16f && y < yk + 0.06f + w && y > yk - w) return LUZ(2, 0.1f);   // o espelho
        }
        if (fabsf(x) < 0.34f && fabsf(y) < 0.30f) return 0;                // o campo calmo do numero
        float gx = fr(u / 0.12f), gy = fr(v / 0.12f), lw = 0.9f * s / 0.12f;
        if (gx < lw || gy < lw) return LUZ(1, 0.65f - (x + y) * 0.2f);     // a grade
        return 0;
    }
    case D_OCULTO: {                              // o veu: tracos em diagonal, e um losango vazio no meio
        float dd = fabsf(u) + fabsf(v);
        if (dd < 0.40f) return 0;
        if (dd < 0.40f + l * 2.2f) return 3;                                  // a borda do que nao se ve
        return fr((u - v) / 0.17f) < 0.32f ? 1 : 0;
    }
    case D_SACRIFICIO: {                          // a oferta: um triangulo invertido dentro do corpo, aceso
        float cu = 0.07f, cv = 0.40f;                                         // o meio dele, mais para baixo
        float g = -1;
        for (int i = 0; i < 3; i++) {                                        // o d4 de ponta-cabeca, apotema 0.30
            float an = -1.5708f + i * 2.0944f, nx = cosf(an), ny = sinf(an);
            float d = ((u - cu) * nx + (v - cv) * ny) / 0.30f;
            if (d > g) g = d;
        }
        if (g < 1 && g > 1 - 1.1f * s / 0.30f) return 3;                     // o filete de ouro, de 1 px
        if (g < 1) return 2;                                                 // dentro, o sangue escuro (o numero de marfim se le)
        float t, gb = borda_d4(u, v, &t);
        return gb > 0.86f ? 1 : 0;                                           // a borda escura do corpo
    }
    case D_VAZIO: {                               // nada: um anel aberto em volta do zero
        float x = u - 0.08f, y = v - 0.08f, rr = sqrtf(x * x + y * y);
        if (fabsf(rr - 0.56f) > 0.035f + l) return 0;
        float an = atan2f(y, x);
        return an > -2.2f && an < -1.3f ? 0 : 1;                             // a abertura, em cima
    }
    case D_MEDIA: {                               // barras desiguais, e a linha da media cortando todas
        static const float X[4] = { -0.22f, -0.03f, 0.17f, 0.36f }, H[4] = { 0.16f, 0.36f, 0.22f, 0.42f };
        const float base = 0.70f, media = base - 0.29f;
        if (fabsf(v - media) < 0.022f + l && u > -0.34f && u < 0.48f) return 2;   // a media
        for (int i = 0; i < 4; i++)
            if (fabsf(u - X[i]) < 0.06f && v < base && v > base - H[i]) return v < media ? 3 : 1;
        return 0;
    }
    case D_VAMPIRO: {                             // a capa: o cetim preto em pregas que descem do colarinho e o forro vermelho aparecendo na beira
        float t = 0, g = borda_d4(u, v, &t), x = u - 0.07f, y = v - 0.25f;
        float ax = x, ay = y + 1.05f, an = atan2f(ax, ay);                     // as pregas abrem do bico de cima
        float prega = sinf(an * 16 + 0.6f * ruido(u * 2, v * 2));
        if (g > 0.84f) return LUZ(2, 0.35f - (x + y) * 0.4f + 0.25f * prega);   // o forro de cetim vermelho
        if (g > 0.84f - 1.2f * s / 0.5f) return LUZ(3, -0.6f);
        return LUZ(1, -0.55f - (x + y) * 0.25f + 0.50f * fmaxf(0, prega) * fmaxf(0, prega));
    }
    case D_COLECIONADOR: {                        // a figurinha colada no album: a beira picotada, a moldura azul e as quatro cantoneiras de ouro; o meio liso para os pontos
        float x = u - 0.08f, y = v - 0.08f, g = face_g(6, u, v, NULL);
        float ax = fabsf(x), ay = fabsf(y);
        if (ax + ay > 1.02f - 0.10f && ax > 0.40f && ay > 0.40f) {           // as cantoneiras: um triangulo em cada canto
            float c = ax + ay - 0.92f;
            return c < 1.3f * s ? LUZ(3, -0.4f) : LUZ(3, 0.55f - (x + y) * 0.35f);
        }
        if (g > 0.86f) {                                                      // o picote: os furinhos ao longo da beira
            float t, gg = face_g(6, u, v, &t);
            float f = fr(t / 0.13f) - 0.5f, e = (gg - 0.95f) / 0.13f;
            if (f * f + e * e < 0.12f) return LUZ(2, -0.35f);
            return 0;
        }
        if (g > 0.74f) return g > 0.86f - 1.2f * s / 0.8f ? LUZ(2, -0.2f) : LUZ(1, 0.35f - (x + y) * 0.25f);   // a moldura
        {                                                                     // o papel do album: losangos miudos, azuis e dourados, bem claros
            float a = (x + y) * 0.7071f / 0.17f, b = (x - y) * 0.7071f / 0.17f;
            int ia = (int)floorf(a + 50), ib = (int)floorf(b + 50);
            float fa = fr(a) - 0.5f, fb = fr(b) - 0.5f;
            if (fabsf(fa) + fabsf(fb) < 0.22f) return (ia + ib) & 1 ? LUZ(3, 0.72f) : LUZ(1, 0.72f);
        }
        return 0;
    }
    case D_PACTO: {                               // o pergaminho do contrato: o papel manchado, as linhas escritas e o lacre de cera vermelha na ponta de baixo
        float x = u - 0.08f, y = v - 0.08f, g = face_g(12, u, v, NULL);
        float lx = x - 0.37f, ly = y - 0.50f, la = atan2f(ly, lx), lr = sqrtf(lx * lx + ly * ly);   // o lacre
        float borda = 0.15f + 0.012f * sinf(la * 7 + 1) + 0.008f * sinf(la * 13);
        if (lr < borda) {
            if (fabsf(lr - 0.09f) < 0.8f * s + 0.006f) return LUZ(3, -0.3f);   // o anel do sinete
            return LUZ(2, 0.35f - (lx + ly) * 3.0f - lr * 1.5f);
        }
        float luz = 0.0f - (x + y) * 0.30f + 0.12f * ruido(u * 3 + 2, v * 3 + 9) - fmaxf(0, g - 0.80f) * 2.0f;   // a beira tostada
        if (g > 0.40f && fabsf(fr(y / 0.13f) - 0.5f) < 0.6f * s / 0.13f && ruido(u / 0.05f, floorf(y / 0.13f) * 3.7f) > -0.2f)
            return LUZ(1, luz - 0.35f);                                     // as linhas escritas, apagadas
        return LUZ(1, luz);
    }
    case D_ASSOMBRACAO: {                         // o lilas que assombra: dois olhos no alto, quase da cor dele, e a nevoa subindo
        float x = u - 0.08f;
        for (int i = -1; i <= 1; i += 2) {                                   // os olhos, puxados para fora, num lilas so um pouco mais claro
            float dx = x - i * 0.13f, dy = v + 0.40f;
            float ry = dy + dx * i * 0.35f;                                  // a inclinacao: bravo
            float ex = dx / 0.085f, ey = ry / 0.045f, q = ex * ex + ey * ey;
            if (q < 1) return LUZ(1, 0.4f - ey * 0.3f);
        }
        for (int i = 0; i < 2; i++) {                                        // os fiapos de nevoa, entre os pontos de baixo
            float x0 = -0.01f + i * 0.18f, w = 0.022f + 0.04f * (v - 0.40f);
            if (v > 0.38f && fabsf(u - x0 - 0.05f * sinf(v * 16 + i * 2.1f)) < w) return LUZ(2, 0.3f - (v - 0.4f) * 2);
        }
        float n = sinf(u * 9.1f + 1.3f) * sinf(v * 7.3f) + 0.5f * sinf((u - v) * 13.7f);
        if (v > 0.52f && n > 0.35f - (v - 0.52f) * 2.4f) return 3;          // a nevoa baixa, no pe do dado
        return 0;
    }
    case D_FICHA_VELHA: {                         // uma ficha de cassino gasta: listras apagadas, lasca e rachadura
        float an = atan2f(v, u);
        // a lasca: uma cunha que se foi da beira, mostrando o miolo escuro
        float dl = an + 0.70f;
        if (ro > 0.62f && fabsf(dl) < (ro - 0.62f) * 1.3f) return 3;
        // a rachadura, saindo da lasca, em ziguezague, pela direita do numero
        static const float CR[5][2] = { { 0.50f, -0.42f }, { 0.36f, -0.24f }, { 0.47f, -0.08f }, { 0.37f, 0.10f }, { 0.44f, 0.24f } };
        for (int i = 0; i < 4; i++) {
            float ax = CR[i][0], ay = CR[i][1], bx = CR[i + 1][0] - ax, by = CR[i + 1][1] - ay;
            float tt = ((u - ax) * bx + (v - ay) * by) / (bx * bx + by * by);
            tt = tt < 0 ? 0 : tt > 1 ? 1 : tt;
            float ex = u - ax - tt * bx, ey = v - ay - tt * by;
            if (ex * ex + ey * ey < (l * 1.1f) * (l * 1.1f)) return 3;
        }
        // as seis listras da beira, ate a borda, desbotadas; duas ja quase sumiram
        if (ro > 0.62f) {
            float a = fr(an / 6.2832f * 6 + 0.25f);
            int qual = (int)floorf(an / 6.2832f * 6 + 0.25f + 6) % 6;
            if (fabsf(a - 0.5f) < 0.20f) return (qual == 1 || qual == 4) ? (ro > 0.78f ? 2 : 0) : 1;
            return 0;
        }
        // o filete de dentro, gasto aos pedacos
        if (fabsf(ro - 0.56f) < l && fr(an / 6.2832f * 9) < 0.62f) return 2;
        // manchas de patina
        static const float PT[3][3] = { { -0.46f, 0.32f, 0.06f }, { -0.26f, 0.50f, 0.045f }, { 0.08f, 0.50f, 0.05f } };
        for (int i = 0; i < 3; i++) {
            float x = u - PT[i][0], y = v - PT[i][1];
            if (x * x + y * y < PT[i][2] * PT[i][2]) return 2;
        }
        return 0;
    }
    case D_SANGUESSUGA: {                         // a pele da sanguessuga: gomos em arco, verde-oliva claro e molhado, as pintas ambar discretas no dorso
        float x = u - 0.08f, y = v - 0.08f;
        const float P = 0.17f;
        float yy = y - 0.22f * x * x, p = yy / P + 0.5f, f = p - floorf(p);
        float luz = 0.45f - (x + y) * 0.25f + (0.5f - f) * 0.25f;            // cada gomo e roliço: claro em cima
        if (f < 1.2f * s / P) return LUZ(1, luz - 0.25f);                    // o vinco entre os gomos
        if (fabsf(f - 0.26f) < 0.8f * s / P && x < 0.10f && x > -0.60f) return LUZ(1, luz + 0.30f);   // o brilho molhado
        float px = fabsf(x) - 0.42f, py = (f - 0.5f) * P;
        if (px * px + py * py < 0.030f * 0.030f) return LUZ(2, 0.55f - (px + py) * 3);   // as pintas
        return LUZ(1, luz);
    }
    case D_TRENO: {                               // a laca vermelha do treno, o friso de ouro so embaixo (os patins, com a voluta nas pontas do lado) e o azevinho na ponta de cima
        float g = face_g(8, u, v, NULL), x = u - 0.08f, y = v - 0.08f;
        if (y > 0.03f) {
            if (fabsf(g - 0.86f) < 1.1f * s / 0.69f) return LUZ(2, 0.55f - (x + y) * 0.4f);   // o filete largo
            if (fabsf(g - 0.76f) < 0.6f * s / 0.69f) return LUZ(2, 0.10f - (x + y) * 0.4f);   // o fino
        }
        for (int i = -1; i <= 1; i += 2) {                                  // as volutas: o caracol de ouro na ponta de cada patim
            float cx = x - i * 0.62f, cy = y, rr = sqrtf(cx * cx + cy * cy);
            if (rr > 0.12f) continue;
            float an = atan2f(cy, cx) / 6.2832f + 0.5f, alvo = 0.03f + 0.075f * an;
            if (fabsf(rr - alvo) < 0.6f * s + 0.008f) return LUZ(2, 0.5f - (cx + cy) * 3);
        }
        float hy = y + 0.64f;                                               // o azevinho: tres bagas de ouro e duas folhas
        static const float BX[3] = { 0, -0.055f, 0.055f }, BY[3] = { -0.10f, -0.02f, -0.02f };
        for (int i = 0; i < 3; i++) {
            float bx = x - BX[i], by = hy - BY[i];
            if (bx * bx + by * by < 0.045f * 0.045f) return LUZ(2, 0.75f - (bx + by) * 5);
        }
        for (int k = -1; k <= 1; k += 2) {
            float lx = x * k - 0.13f, ly = hy - 0.08f;
            float a = (lx * 0.80f + ly * 0.60f) / 0.14f, b = (-lx * 0.60f + ly * 0.80f) / 0.060f;
            if (a * a + b * b < 1) return fabsf(b) < 0.22f ? LUZ(3, 1.0f) : LUZ(3, 0.34f);   // a folha e a nervura clara
        }
        return LUZ(1, -0.05f - (x + y) * 0.45f + 0.05f * grao(u, v, s, 1, 4));
    }
    case D_JINGLE: {                              // o dado e o proprio guizo: a esfera de ouro e o laco vermelho em cima
        float x = u - 0.08f, y = v - 0.08f;
        // o laco: duas alcas largas, cheias para os lados, o no no meio e as duas pontas da fita,
        // em tons de vermelho proximos (discreto sobre o ouro)
        float lx = x, ly = y + 0.65f, ax = fabsf(lx);
        float ea = (ax - 0.24f) / 0.21f, eb = (ly + 0.01f) / 0.12f;
        if (ea * ea + eb * eb < 1) {
            float d = sqrtf(ea * ea + eb * eb);
            if (d > 1 - 1.4f * s / 0.12f) return LUZ(3, 0.05f);                 // a beira da alca, sem contorno escuro
            if (fabsf(ly + 0.01f) < 0.8f * s && ax > 0.10f && ax < 0.36f) return LUZ(3, 0.2f);   // a dobra do meio
            return LUZ(3, 0.55f - eb * 0.3f - (lx > 0 ? 0.08f : 0) - d * 0.1f);
        }
        if (ax < 0.07f && fabsf(ly) < 0.08f) return LUZ(3, ax < 0.06f && fabsf(ly) < 0.07f ? 0.35f : 0.05f);   // o no
        for (int k = -1; k <= 1; k += 2) {                                     // as pontas da fita, caindo dos lados do no
            float px = lx * k - 0.05f, py = ly - 0.05f;
            if (px > 0 && px < 0.17f && fabsf(py - px * 0.9f) < 0.035f + px * 0.12f && py < 0.22f) return LUZ(3, 0.30f - px * 0.5f);
        }
        // a esfera de ouro, vista por fora: a luz de cima a esquerda caindo na
        // curva (clara no alto, escurecendo para a beira de baixo), o brilho
        // do metal e, na beira de baixo a direita, o reflexo da mesa
        const float R = 1.05f;
        float rr = sqrtf(x * x + y * y), q = fminf(rr / R, 0.995f);
        float nx = x / R, ny = y / R, nz = sqrtf(1 - q * q);
        float dif = -0.45f * nx - 0.55f * ny + 0.70f * nz;                    // a luz (ja normalizada) contra a normal
        float hz = nx * -0.24f + ny * -0.30f + nz * 0.92f;                    // o meio caminho entre a luz e o olho
        if (hz > 0.98f) return LUZ(1, 1.0f);                                  // o brilho do metal
        float volta = fmaxf(0, q - 0.72f) / 0.28f * fmaxf(0, (x + y) / fmaxf(rr, 1e-3f));   // o reflexo da mesa na beira de baixo
        return LUZ(1, -1.05f + 1.85f * dif + 0.5f * volta);
    }
    case D_FURIA: {                               // as chamas subindo da base e as sobrancelhas bravas
        // as sobrancelhas, em V, por cima do numero (so no dado grande: no
        // pequeno o numero as cobre)
        for (int k = -1; k <= 1 && s < 1 / 30.0f; k += 2) {
            float t = (u * k - 0.07f) / 0.26f;
            if (t > 0 && t < 1 && fabsf(v - (-0.24f - t * 0.13f)) < 0.04f + l * 0.7f) return 3;
        }
        // as chamas: linguas que sobem da base do d4, mais altas no meio
        float base = 0.80f, alto = 0.20f + 0.16f * fabsf(sinf(u * 7.0f + 0.6f)) + 0.12f * (1 - fabsf(u));
        float y = base - v;
        if (y < 0 || y > alto) return 0;
        return y < alto * 0.55f ? 2 : 1;
    }
    case D_ONDA: {                                // a agua da Tsunami subindo com o que ela guardou: a crista espumando em bolhas
        float cheia = onda_cheia(), x = u - 0.07f;
        float fundo = v - onda_sup(x, cheia);                                 // o quanto o ponto esta abaixo da agua
        if (fundo < 0) return 0;                                              // o ceu: o corpo do dado
        float pico = onda_pico(x);
        if (fundo < 0.035f + 0.025f * pico * cheia + 0.015f * sinf(x * 31.0f)) return LUZ(3, 0.5f - x * 0.5f);   // o labio da crista
        float lim = (0.06f + 0.22f * cheia) * (0.45f + 0.55f * pico);         // a espuma: mais alta no pico e na onda cheia
        bool numero = fabsf(x) < 0.22f && fabsf(v - 0.24f) < 0.25f;           // a espuma nao cobre o numero
        if (fundo < lim && !numero) {                                         // as bolhas: grandes junto do labio, miudas mais abaixo
            const float C = 0.10f;
            int ci = (int)floorf(u / C + 100), cj = (int)floorf(v / C + 100);
            for (int a = -1; a <= 1; a++)
                for (int b = -1; b <= 1; b++) {
                    uint32_t hh = hash2(ci + a, cj + b);
                    float bx = (ci + a + 0.2f + 0.6f * (hh % 97) / 97.0f - 100) * C;
                    float by = (cj + b + 0.2f + 0.6f * (hh / 97 % 89) / 89.0f - 100) * C;
                    float bf = by - onda_sup(bx - 0.07f, cheia);
                    if (bf < 0 || bf > lim) continue;
                    float rb = (0.035f + 0.035f * (hh / 8633 % 100) / 100.0f) * (1 - 0.6f * bf / lim);
                    float dx = u - bx, dy = v - by, d = sqrtf(dx * dx + dy * dy);
                    if (d < rb) return d > rb - s * 1.1f && rb > s * 2.5f ? LUZ(2, 0.6f) : LUZ(3, 0.7f - (dx + dy) / rb * 0.5f);
                }
        }
        // a agua: as correntes curvas da Tsunami, cristas claras e vales escuros
        // sobre o azul dela (o tom do meio da rampa, chapado)
        float fase = x * 3.4f + 1.4f * sinf(v * 5.5f + x * 2.0f) - v * 2.2f;
        float f = fr(fase);
        if (f < 0.09f) return LUZ(2, 0.5f - v * 0.4f);
        if (f > 0.50f && f < 0.57f) return LUZ(1, -0.25f);
        return LUZ(1, 0.42f);
    }
    case D_TSUNAMI: {                             // o dado todo de agua revolta; na beira de cima, a crista espumando em bolhas
        float x = u - 0.08f;
        float beira = -0.76f + 0.725f * fabsf(x), fundo = v - beira;            // o quanto o ponto esta abaixo da beira de cima
        if (fundo < 0.035f + 0.02f * sinf(x * 31.0f)) return LUZ(3, 0.5f - x * 0.5f);   // o labio da crista, irregular
        float lim = fabsf(x) < 0.46f ? fminf(0.30f, -0.22f - beira) : 0.30f;    // a espuma nao chega no numero
        if (fundo < lim) {                                                    // as bolhas: grandes junto da beira, miudas e raras mais abaixo
            const float C = 0.11f;
            int ci = (int)floorf(u / C + 100), cj = (int)floorf(v / C + 100);
            for (int a = -1; a <= 1; a++)
                for (int b = -1; b <= 1; b++) {
                    uint32_t hh = hash2(ci + a, cj + b);
                    float bx = (ci + a + 0.2f + 0.6f * (hh % 97) / 97.0f - 100) * C;
                    float by = (cj + b + 0.2f + 0.6f * (hh / 97 % 89) / 89.0f - 100) * C;
                    float bf = by - (-0.76f + 0.725f * fabsf(bx - 0.08f));
                    if (bf < 0 || bf > lim) continue;
                    float rb = (0.040f + 0.040f * (hh / 8633 % 100) / 100.0f) * (1 - bf / 0.40f);
                    float dx = u - bx, dy = v - by, d = sqrtf(dx * dx + dy * dy);
                    if (d < rb) return d > rb - s * 1.1f && rb > s * 2.5f ? LUZ(2, 0.6f) : LUZ(3, 0.7f - (dx + dy) / rb * 0.5f);
                }
        }
        // a agua: correntes curvas que descem em diagonal, cristas claras e vales escuros
        float fase = x * 3.4f + 1.4f * sinf(v * 5.5f + x * 2.0f) - v * 2.2f;
        float f = fr(fase);
        if (f < 0.09f) return LUZ(2, 0.5f - v * 0.4f);
        if (f > 0.50f && f < 0.57f) return LUZ(1, -0.5f);
        return 0;
    }
    case D_PATINHOS: {                            // tres patinhos em fila na beira da agua: os acesos contam
        int acesos = patos_acesos();
        if (fabsf(v - 0.75f) < l * 1.2f && fabsf(u) < 0.86f) return 3;                     // a linha d'agua
        for (int i = 0; i < 3; i++) {
            float x = u - (-0.50f + i * 0.50f), y = v - 0.62f;
            bool aceso = i < acesos;
            float bx = (x + 0.02f) / 0.18f, by = y / 0.10f;
            float hx = x - 0.09f, hy = y + 0.12f;
            if (hx > 0.05f && hx < 0.15f && fabsf(hy + 0.005f) < 0.03f + l * 0.5f) return aceso ? 2 : 3;   // o bico
            bool corpo = (bx * bx + by * by < 1 && y > -0.05f) || hx * hx + hy * hy < 0.075f * 0.075f
                         || (x < -0.13f && x > -0.22f && y < -0.01f && y > -0.09f);       // o rabinho
            if (corpo) return aceso ? 1 : 3;
        }
        return 0;
    }
    case D_REVOLVER: {                            // o tambor: as camaras em volta do numero, as carregadas com a bala
        float rt = 0.74f;
        if (ro > rt + l) return 0;
        int balas = balas_desta();
        for (int i = 0; i < REVOLVER_BALAS; i++) {
            const float passo = 6.2832f / REVOLVER_BALAS;                          // nas diagonais: nenhuma em cima nem embaixo do numero
            float a = passo * (i + 0.5f) + 3.1416f, cx = cosf(a) * 0.5f, cy = sinf(a) * 0.5f;   // a primeira bala em cima, a esquerda
            float d = sqrtf((u - cx) * (u - cx) + (v - cy) * (v - cy));
            if (d < 0.155f) {
                if (i >= balas) return d < 0.115f ? 3 : 1;                    // vazia: o buraco, com a beira
                return d < 0.03f + l ? 1 : 2;                                 // a bala: o latao, e a espoleta
            }
            float fa = a + passo / 2, fx = cosf(fa) * rt, fy = sinf(fa) * rt;  // o sulco entre duas camaras, na beira
            if ((u - fx) * (u - fx) + (v - fy) * (v - fy) < 0.11f * 0.11f) return 0;
        }
        if (ro > rt - 0.05f - l) return 3;                                     // a beira do tambor
        return LUZ(1, 0.30f - (u + v) * 0.50f);                                // o aco: claro em cima a esquerda
    }
    case D_PRESENTE: {                            // o papel de presente: listras finas na diagonal, e o laco na beira de cima
        for (int k = -1; k <= 1; k += 2) {                                                   // o laco: duas alcas, com o furo, e o no
            float bx = u - k * 0.13f, by = v + 0.60f;
            float e = bx * bx / (0.12f * 0.12f) + by * by / (0.075f * 0.075f);
            if (e < 1) return e < 0.25f ? 0 : 2;
        }
        if (u * u + (v + 0.60f) * (v + 0.60f) < 0.05f * 0.05f) return 2;
        return fr((u + v) / 0.22f) < 0.22f ? 1 : 0;
    }
    case D_PISCA: {                               // o fio de luzinhas atravessando a base: acesas ou apagadas
        bool aceso = pisca_desta();
        float fio = 0.30f + 0.14f * (1 - (u / 0.80f) * (u / 0.80f));                        // o fio, caido no meio
        if (fabsf(v - fio) < l * 1.3f + 0.015f && fabsf(u) < 0.84f) return 3;
        for (int i = 0; i < 4; i++) {
            float bx = -0.54f + i * 0.36f;
            float by = 0.30f + 0.14f * (1 - (bx / 0.80f) * (bx / 0.80f));
            float x = u - bx, y = v - by;
            if (fabsf(x) < 0.05f && y > 0 && y < 0.08f) return 3;                              // o soquete
            float e = x * x / (0.085f * 0.085f) + (y - 0.18f) * (y - 0.18f) / (0.12f * 0.12f);
            if (e < 1) {
                if (!aceso) return 3;                                                        // apagada: so o vidro escuro
                bool pisca = (int)(t_relogio * 2.4f + i * 1.5f) % 3 != 0;                      // acesas, piscando em roda
                return e < 0.25f && pisca ? 0 : (i % 2 ? 2 : 1);
            }
        }
        return 0;
    }
    case D_MEIA: {                                // o trico da meia, em carreiras de zigue-zague, e na beira de baixo as moedas que ela guardou
        int g = meia_desta();
        int moedas = g <= 0 ? 0 : g < 4 ? 1 : g < 8 ? 2 : 3;
        for (int i = 0; i < moedas; i++) {
            float x = u - (-0.21f + i * 0.28f), y = v - 0.54f, d = x * x + y * y;
            if (d < 0.085f * 0.085f) return d > 0.05f * 0.05f ? 2 : 3;
        }
        float t = v / 0.14f + tri(u / 0.16f) * 0.5f;
        return fr(t) < s * 1.1f / 0.14f;
    }
    case D_ESTRELA: {                             // a noite azul e so a estrela de Belem, amarela, de quatro pontas, com a cauda, na ponta de cima
        float x = u - 0.08f, y = v + 0.56f, ax = fabsf(x), ay = fabsf(y);
        float g = pq_dentro ? 1.7f : 1;                                                    // na bolsa, mais grossas: a cauda aparece
        if (ax < 0.07f * g * (1 - ay / 0.22f) && ay < 0.22f) return ay < 0.06f ? 2 : 1;   // as pontas, finas: o miolo claro
        if (ay < 0.07f * g * (1 - ax / 0.18f) && ax < 0.18f) return ax < 0.06f ? 2 : 1;
        float ta = (y - x) * 0.7071f, tb = (x + y) * 0.7071f;                              // a cauda: para baixo, a esquerda, afinando
        if (ta > 0.10f && ta < 0.50f && fabsf(tb) < 0.05f * g * (1 - (ta - 0.10f) / 0.40f) + 0.5f * s) return ta < 0.30f ? 1 : LUZ(1, -0.45f);
        return 0;
    }
    case D_RENA: {                                // o pelo da rena: curto, em fios para baixo, e as galhadas pequenas no alto, entre os pontos
        float x = u - 0.08f, y = v - 0.08f;
        for (int k = -1; k <= 1; k += 2) {                                    // as galhadas: a haste abrindo para fora e duas pontas
            float ax = x * k - 0.04f, ay = y + 0.50f;
            float h = ate_seg(ax, ay, 0, 0, 0.13f, -0.20f);
            float p1 = ate_seg(ax, ay, 0.05f, -0.08f, -0.01f, -0.17f), p2 = ate_seg(ax, ay, 0.10f, -0.15f, 0.19f, -0.15f);
            if (fminf(h, fminf(p1, p2)) < 0.022f + 0.5f * s) return LUZ(2, 0.35f - (ax + ay) * 1.2f);   // o osso
        }
        float pelo = 0.30f * ruido(u / 0.045f + 7.0f, v / 0.14f) + 0.10f * grao(u, v, s, 1, 9);
        return LUZ(1, 0.05f - (x + y) * 0.40f + pelo);
    }
    case D_CARROSSEL: {                           // a cobertura do carrossel vista de cima: os gomos de lona vermelha e marfim na beira, com o babado; o anel de ouro com as lampadas; o miolo liso para o numero
        float g = face_g(8, u, v, NULL), x = u - face_cu(8), y = v - face_cv(8);
        float gomo = (atan2f(y, x) - carrossel_giro) / 6.2832f * 12;         // doze gomos, seis vermelhos (girando: carrossel_giro)
        float fg = fr(gomo), luz = 0.20f - (x + y) * 0.40f;
        bool verm = ((int)floorf(gomo + 120) & 1) == 0;
        float babado = 0.62f + 0.05f * sinf(fg * 3.1416f);                    // a beira de dentro da lona: uma onda por gomo
        if (g > babado + 1.6f * s) return verm ? LUZ(1, luz + (g - babado) * 0.5f) : 0;   // a lona (o marfim e o corpo)
        if (g > babado) return 3;                                             // a costura do babado
        if (g > 0.50f && g < 0.57f) {                                         // o anel de ouro e seis lampadas, onde cada gomo vermelho comeca
            float f6 = fr(gomo / 2), lamp = fminf(f6, 1 - f6) * 0.47f;        // a distancia a lampada mais perto, ao longo do anel
            if (lamp < 0.03f + s && fabsf(g - 0.535f) < 0.025f + s) return LUZ(2, 0.95f);
            return LUZ(2, luz);
        }
        return 0;
    }
    case D_FICHA_CORINGA: {                       // a ficha de cassino: seis listras de marfim na beira, o anel de ouro, o miolo liso
        if (ro > 0.60f) {
            if (fabsf(fr(atan2f(v, u) / 6.2832f * 6 + 0.25f) - 0.5f) < 0.15f) return 1;
            return ro > 0.86f - l ? 3 : 0;                                    // a beira escura entre as listras
        }
        return fabsf(ro - 0.54f) < l * 1.3f + 0.015f ? 2 : 0;
    }
    case D_TERREMOTO: {                           // a pedra rachada: uma falha com lava embaixo a esquerda, outra seca no alto a direita
        static const float LAVA[6][2] = { {-0.94f,0.02f}, {-0.64f,0.14f}, {-0.58f,0.36f}, {-0.32f,0.44f}, {-0.24f,0.66f}, {0.02f,0.94f} };
        static const float SECA[5][2] = { {0.02f,-0.94f}, {0.20f,-0.70f}, {0.42f,-0.66f}, {0.50f,-0.44f}, {0.80f,-0.22f} };
        float d = 9, g = 9;
        for (int i = 0; i < 5; i++) { float q = dist_seg(u, v, LAVA[i][0], LAVA[i][1], LAVA[i + 1][0], LAVA[i + 1][1]); if (q < d) d = q; }
        for (int i = 0; i < 4; i++) { float q = dist_seg(u, v, SECA[i][0], SECA[i][1], SECA[i + 1][0], SECA[i + 1][1]); if (q < g) g = q; }
        float w = 0.05f + l;
        if (d < w * 0.5f) return 3;                                           // o miolo aceso da lava
        if (d < w) return 2;                                                  // a lava
        if (d < w + s * 1.2f || g < s * 0.8f + 0.012f) return 1;              // a beira da falha, e a falha seca
        float pu = u - 0.46f, pv = v - 0.52f;                                 // duas pedrinhas soltas embaixo a direita
        if (pu * pu + pv * pv < 0.06f * 0.06f || (u + 0.48f) * (u + 0.48f) + (v + 0.40f) * (v + 0.40f) < 0.045f * 0.045f) return 1;
        {                                                                     // a pedra: o grao escuro, mais cerrado rente a beira
            float bd = (fabsf(u - 0.08f) + fabsf(v - 0.08f)) / 0.98f;
            uint32_t h = hash2((int)floorf(u / (1.4f * s) + 400), (int)floorf(v / (1.4f * s) + 400));
            if (bd > 0.50f && (int)(h % 100) < (int)(8 + 40 * (bd - 0.50f))) return 1;
        }
        {                                                                     // as manchas da pedra, largas e claras, longe do numero
            float bd = (fabsf(u - 0.08f) + fabsf(v - 0.08f)) / 0.98f;
            if (bd > 0.36f && ruido(u * 3.2f + 4, v * 3.2f + 1) > 0.10f) return LUZ(1, 0.80f - (u + v) * 0.15f);
        }
        return 0;
    }
    case D_DIGITAL: {                             // o aparelho: o visor de cristal com a moldura, dois botoes e a luz de ligado
        float au = fabsf(u), av = fabsf(v + 0.06f);
        if (au < 0.60f && av < 0.40f) return au > 0.60f - s * 1.4f || av > 0.40f - s * 1.4f ? 2 : 1;
        float bu = au - 0.22f, bv = v - 0.58f;
        if (bu * bu + bv * bv < 0.075f * 0.075f) return 2;                    // os botoes
        float lu = u + 0.52f, lv = v + 0.62f;
        if (lu * lu + lv * lv < 0.045f * 0.045f) return 3;                    // a luz de ligado
        return 0;
    }
    case D_RELOGIO: {                             // o mostrador: os tracos das horas, o aro, o arco das rodadas e o ponteiro
        float an = atan2f(u, -v);                                             // 0 no meio-dia, no sentido do relogio
        if (an < 0) an += 6.2832f;
        int h = (relogio_desta - 1) % 12 + 1;
        float fim = h * 0.5236f;
        if (ro > 0.76f && ro < 0.86f && an <= fim + 0.02f) return 3;          // o arco que enche a cada rodada
        if (fabsf(ro - 0.72f) < l + 0.008f) return 2;                         // o aro do mostrador
        float hm = an / 0.5236f, dh = fabsf(hm - roundf(hm)) * 0.5236f * ro;  // a distancia ao traco da hora mais perto
        bool grande = ((int)roundf(hm) % 3) == 0;
        if (ro > (grande ? 0.52f : 0.58f) && ro < 0.68f && dh < (grande ? 0.04f : 0.022f) + l * 0.6f) return 1;
        float pa = (h % 12) * 0.5236f, px = sinf(pa), py = -cosf(pa);          // o ponteiro, para fora do numero
        if (dist_seg(u, v, px * 0.40f, py * 0.40f, px * 0.62f, py * 0.62f) < 0.035f + l * 0.6f) return 3;
        return 0;
    }
    case D_ADESIVADO: {                           // pedacos de adesivo tortos nos cantos, em volta do numero
        static const float A[5][5] = { {-0.50f,-0.50f,0.20f,0.13f,0.50f}, {0.52f,-0.46f,0.17f,0.12f,-0.60f},
                                       {-0.48f,0.52f,0.16f,0.13f,-0.30f}, {0.50f,0.52f,0.21f,0.12f,0.35f},
                                       {0.04f,-0.68f,0.12f,0.07f,0.10f} };
        for (int i = 0; i < 5; i++) {
            float c = cosf(A[i][4]), sn = sinf(A[i][4]);
            float x = (u - A[i][0]) * c + (v - A[i][1]) * sn, y = -(u - A[i][0]) * sn + (v - A[i][1]) * c;
            if (fabsf(x) >= A[i][2] || fabsf(y) >= A[i][3]) continue;
            if (x + y > A[i][2] + A[i][3] - 0.09f) return 0;                  // o canto que descolou
            return 1 + i % 3;
        }
        return 0;
    }
    case D_MAIS_ADESIVADO: {                      // o losango quase todo coberto: oito pedacos tortos, uns por cima dos outros
        static const float A[8][5] = { {0.00f,-0.66f,0.17f,0.11f,0.30f}, {0.40f,-0.38f,0.18f,0.12f,-0.70f},
                                       {0.66f,0.02f,0.16f,0.12f,0.20f},  {0.40f,0.42f,0.19f,0.11f,0.75f},
                                       {0.02f,0.68f,0.17f,0.12f,-0.25f}, {-0.40f,0.40f,0.18f,0.12f,-0.80f},
                                       {-0.66f,-0.02f,0.16f,0.12f,-0.15f}, {-0.38f,-0.40f,0.19f,0.11f,0.65f} };
        for (int i = 0; i < 8; i++) {
            float c = cosf(A[i][4]), sn = sinf(A[i][4]);
            float x = (u - A[i][0]) * c + (v - A[i][1]) * sn, y = -(u - A[i][0]) * sn + (v - A[i][1]) * c;
            if (fabsf(x) >= A[i][2] || fabsf(y) >= A[i][3]) continue;
            if (x - y > A[i][2] + A[i][3] - 0.08f) return 0;                  // o canto que descolou
            return 1 + i % 3;
        }
        return 0;
    }
    case D_SORTE_REVES: {                         // as duas metades: a sorte de marfim, o reves de ebano, a costura de ouro e o meio livre
        float x = u - 0.08f, y = v - 0.08f, g = face_g(12, u, v, NULL), d = (x + y) * 0.7071f;
        if (fabsf(g - 0.44f) < 0.9f * s / 0.6f) return LUZ(3, 0.4f - (x + y) * 0.3f);   // o aro de ouro do meio
        if (g < 0.44f) return 0;
        if (fabsf(d) < 0.8f * s + 0.012f) return LUZ(3, 0.6f);                   // a costura de ouro
        return d > 0 ? LUZ(1, -0.4f - (x + y) * 0.2f) : LUZ(2, 0.45f - (x + y) * 0.3f);
    }
    default:
        return 0;
    }
}

// O brilho dos lendarios: de tempos em tempos (BRILHO_CADA s) uma faixa de
// luz fina, com um fio mais fino atras, atravessa o dado na diagonal, de cima
// a esquerda para baixo a direita (o lado de onde vem a luz), em BRILHO_DUR s.
// Devolve onde a faixa esta agora, na diagonal (dx + dy) / r do dado, ou um
// valor fora do dado quando ela nao passa.
#define BRILHO_CADA 3.4f
#define BRILHO_DUR  0.5f
static bool brilho_apagado;              // o dado em curso esta anulado: sem brilho
// O brilho de passagem, mais leve, em qualquer dado: uma vez so, quando ele
// se move (pousou valendo, o cursor o escolheu). Quem desenha poe aqui o
// quanto a faixa ja andou (0..1) logo antes de desenhar o dado; o desenho
// consome (volta a -1), entao nao passa para o dado seguinte.
static float brilho_passa = -1;
static float brilho_desta = -1;          // o de passagem do dado em curso
// O material do corpo comum deste dado (veio da madeira, furta-cor da
// perola); -1: os outros, sem textura propria.
static int mat_desta = -1;
// O acabamento deste dado (acabamento.inc); -1: sem (o dado anulado).
static int acab_desta = -1;
// As beiras do corpo: a normal de cada aresta, para fora, e a distancia dela
// ate a origem. Com elas cada pixel sabe quanto esta da beira e para onde a
// beira mais perto olha (o arco do vidro e a luz que atravessa ele).
static float beira_nx[12], beira_ny[12], beira_c[12];
static int beira_n;
static void beira_prepara(const float *vx, const float *vy, int n)
{
    beira_n = 0;
    if (!n) return;
    float mx = 0, my = 0;
    for (int i = 0; i < n; i++) { mx += vx[i]; my += vy[i]; }
    mx /= n; my /= n;
    for (int i = 0; i < n && beira_n < 12; i++) {
        int j = (i + 1) % n;
        float ex = vx[j] - vx[i], ey = vy[j] - vy[i], L = sqrtf(ex * ex + ey * ey);
        if (L < 0.5f) continue;
        float nx = ey / L, ny = -ex / L;
        if ((vx[i] - mx) * nx + (vy[i] - my) * ny < 0) { nx = -nx; ny = -ny; }
        beira_nx[beira_n] = nx; beira_ny[beira_n] = ny; beira_c[beira_n] = nx * vx[i] + ny * vy[i];
        beira_n++;
    }
}
// Quanto o pixel (x, y) esta da beira do corpo (o poligono preparado, ou o
// disco dcx, dcy, dr quando n == 0) e a direcao em que a beira mais perto olha.
static float beira_de(int n, float dcx, float dcy, int dr, int x, int y, float *nx, float *ny)
{
    if (!n) {
        float dx = x - dcx, dy = y - dcy, d = sqrtf(dx * dx + dy * dy);
        if (d < 0.01f) { *nx = 0; *ny = 1; return (float)dr; }
        *nx = dx / d; *ny = dy / d;
        return dr + 0.5f - d;
    }
    float best = 1e9f;
    *nx = 0; *ny = 1;
    for (int b = 0; b < beira_n; b++) {
        float d = beira_c[b] - (beira_nx[b] * x + beira_ny[b] * y);
        if (d < best) { best = d; *nx = beira_nx[b]; *ny = beira_ny[b]; }
    }
    return best;
}
// O reflexo do acabamento ac no pixel (q, w): q e w em pixels de um dado de
// raio 24, a partir do centro, na tela (a luz e da mesa: nao gira com o
// dado); (a, b), o mesmo a partir do centro do reflexo; prof, a distancia ate
// a beira (pixels de verdade) e (nx, ny), para onde ela olha; ang, o giro do
// dado (a banda do metal desliza com ele). Devolve 0 (nada), 1 (sobe um tom),
// 2 (o reflexo: o tom mais claro), 3 (uma estrelinha: a noite) ou 5 (o
// miolo do brilho: o branco; no vidro escuro, a prata); dens, o pontilhado
// (1: cheio). Nunca no numero nem a 1 pixel dele (os pontos do d6:
// pinta_corpo). So os brilhantes tem forma propria, e ela entra por cima do
// reflexo de sempre (laca: o ponto duro; vidro: o arco na beira que olha
// para a luz, o ponto e a luz que atravessa; metal: o ponto e a banda;
// borracha: os dois pontos, molhado; noite: as estrelinhas).
// Rolando, o reflexo vai e volta pela face no passo do caminho (uma ida a
// cada 40 px andados) e volta ao lugar quando o dado para: varre, o quanto
// (0 parado, 1 rapido); fase, onde a passada esta (0..1, ida e volta).
// desenha_lance acerta.
static float acab_varre, acab_fase;
static float acab_s24 = 1;       // o dado em relacao ao de raio 24
static float acab_rx, acab_ry;   // o centro do reflexo (pixels de um dado de raio 24)
// O ponto duro, em pixels de tela a partir do centro do reflexo: o miolo
// 2x2 no branco e 1 pixel do tom claro em volta, sem as quinas.
static int ponto_duro(int A, int B)
{
    if (A >= 0 && A <= 1 && B >= 0 && B <= 1) return 5;
    if (A >= -1 && A <= 2 && B >= -1 && B <= 2 && !((A == -1 || A == 2) && (B == -1 || B == 2))) return 2;
    return 0;
}
static int acab_forma(int ac, float q, float w, float a, float b, float prof, float nx, float ny,
                      float ang, float *dens)
{
    *dens = 1;
    bool numero_perto = fabsf(q) <= 8 && fabsf(w) <= 7;
    int A = (int)floorf(a * acab_s24 + 0.5f), B = (int)floorf(b * acab_s24 + 0.5f);   // em pixels de tela
    float luz = -0.7071f * (nx + ny);              // a beira olhando para a luz (1) ou de costas (-1)
    switch (ac) {
    case AC_LACA:                                   // o ponto duro, junto da beira de cima
        return numero_perto ? 0 : ponto_duro(A, B);
    case AC_VIDRO: {                                // o arco de luz na beira (so a que olha para a luz), o ponto e a luz que atravessa
        float pos = atan2f(w, q), sombra = -luz;        // onde o pixel esta, em volta do centro
        if (!numero_perto) {
            float p0 = atan2f(acab_ry, acab_rx), dp = fabsf(remainderf(pos - p0, 6.2832f));
            float s = acab_s24, in = prof / s;            // a fundura na escala do dado de raio 24
            if (luz > 0.6f && dp < 0.28f && in >= 1.6f && in < 2.8f) return 5;      // o miolo do arco
            if (luz > 0.6f && dp < 0.62f && in >= 1.2f && in < 3.4f) { *dens = dp < 0.45f ? 1 : 0.55f; return 2; }
            int pd = ponto_duro(A - 3, B - 3);            // o ponto, mais para dentro
            if (pd) return pd;
        }
        bool volta = prof >= 1.5f && prof < 3.5f && sombra > 0.75f && fabsf(pos - 0.785f) < 0.6f;
        if (volta || (prof >= 3.5f && prof < 5 && sombra > 0.85f && fabsf(pos - 0.785f) < 0.4f)) { *dens = 0.5f; return 1; }
        return 0;
    }
    case AC_METAL: {                                // o ponto duro e a banda que atravessa a face (deslizando com o giro)
        if (numero_perto) return 0;
        int pd = ponto_duro(A, B);
        if (pd) return pd;
        float d = fabsf((q - w) * 0.7f / 24 + (q + w) * 0.25f / 24 + 0.05f + sinf(ang * 2) * 0.04f
                        + acab_varre * (acab_fase - 0.5f) * 1.1f);
        if (d < 0.07f) return 1;
        if (d < 0.14f) { *dens = 0.6f; return 1; }
        return 0;
    }
    case AC_BORRACHA: {                             // molhado: o ponto duro e, embaixo a direita, um ponto menor
        if (numero_perto) return 0;
        int pd = ponto_duro(A, B);
        if (pd) return pd;
        if (fabsf(q + acab_rx * 0.85f) <= 1 && fabsf(w + acab_ry * 0.85f) <= 1) { *dens = 0.5f; return 1; }
        return 0;
    }
    case AC_NOITE: {                                // tres estrelinhas paradas, longe do numero
        static const float E[3][2] = { { -12, -5 }, { -5, -13 }, { 10, -11 } };
        for (int i = 0; i < 3; i++) if (fabsf(q - E[i][0]) < 0.5f && fabsf(w - E[i][1]) < 0.5f) return 3;
        return 0;
    }
    default:
        return 0;
    }
}
// A faixa de um lendario: quanto ja passou dela (0 a BRILHO_DUR), ou -1
// fora dela. Le o relogio sem deixar a marca (dc_tempo_lido): entre uma
// faixa e outra o lendario fica parado, e o cache dos dados pousados (mais
// abaixo) pergunta aqui antes de usar o recorte guardado.
static float lenda_faixa(int tipo)
{
    float f = fmodf(t_relogio_real + tipo * 0.77f, BRILHO_CADA);   // cada lendario no seu tempo
    return f < BRILHO_DUR ? f : -1;
}
static float brilho_lenda(int tipo, bool *forte)
{
    *forte = false;
    if (brilho_apagado) return -9;
    if (brilho_desta >= 0 && brilho_desta <= 1) {
        *forte = TIPO[tipo].raridade == RAR_LENDA;
        return -1.7f + 3.4f * brilho_desta;
    }
    if (TIPO[tipo].raridade != RAR_LENDA) return -9;
    *forte = true;
    float f = lenda_faixa(tipo);
    if (f < 0) return -9;
    dc_tempo_lido = true;                                       // a faixa passando: este quadro nao vai para o cache
    return -1.7f + 3.4f * f / BRILHO_DUR;
}

// Dois dados de Natal sao o proprio material, nao um desenho no meio: o
// Panetone e o miolo dele, o Boneco de Neve e a neve, com o cachecol e a
// cartola nas pontas. corpo_desta diz qual (0: nenhum); apagado, so o que e
// desenho (passas, frutas, cartola, cachecol) fica, num cinza so.
static int corpo_desta;
static bool corpo_apagado;

// O miolo do Panetone no ponto (u, v) do dado, em raios, girando com ele: a
// massa creme com os alveolos compridos (a massa sobe e estica), mais raros
// no meio, umas passas na beira e, nos cantos, as frutas cristalizadas da
// fatia (frutas_desta; na mao, as tres). nivel: a luz do corpo ali (-2 a 2).
// Devolve a cor, ou c (o corpo) onde nao muda.
static const uint16_t MIOLO[] = {
    RGB(246, 222, 132), RGB(228, 194, 106),                               // o alveolo e o fundo dele (a massa: MIOLO_MASSA)
    RGB(156, 106, 64),                                                    // a passa
    RGB(238, 162, 74), RGB(214, 112, 44),                                 // a laranja cristalizada
    RGB(208, 98, 108), RGB(190, 56, 60),                                  // a cereja
    RGB(130, 204, 112), RGB(88, 152, 84),                                 // a cidra
};
static uint16_t miolo_panetone(float u, float v, float s, int nivel, uint16_t c, uint16_t cinza)
{
    // as frutas da fatia, nos cantos: cubinhos tortos, a beira de cima mais
    // clara (o giro de cada um ja em cosseno e seno; so perto se faz a conta)
    static const float FX[3] = { -0.48f, 0.47f, 0.02f }, FY[3] = { 0.02f, -0.04f, 0.52f };
    static const float FC[3] = { 0.921f, 0.955f, 0.622f }, FS[3] = { 0.389f, -0.296f, 0.783f };
    int n = frutas_desta < 0 ? 3 : frutas_desta;
    for (int i = 0; i < n && i < 3; i++) {
        float x = u - FX[i], y = v - FY[i];
        if (x * x + y * y > 0.13f * 0.13f) continue;
        float a = x * FC[i] - y * FS[i], b = x * FS[i] + y * FC[i], lado = 0.072f + 0.01f * ruido(a * 30 + i, b * 30);
        if (fabsf(a) < lado && fabsf(b) < lado * 0.85f) {
            if (corpo_apagado) return cinza;
            bool luz = a < -lado + 0.03f || b < -lado * 0.85f + 0.03f;
            return MIOLO[3 + i * 2 + (luz ? 0 : 1)];
        }
    }
    // umas passas, so perto da beira
    static const float PX[5] = { -0.10f, 0.30f, -0.36f, 0.22f, -0.20f }, PY[5] = { -0.58f, -0.40f, -0.36f, 0.40f, 0.44f };
    for (int i = 0; i < 5; i++) {
        float x = u - PX[i], y = v - PY[i];
        if (x * x + y * y < 0.045f * 0.045f * (1 + 0.5f * ruido(x * 40 + i * 7, y * 40))) return corpo_apagado ? cinza : MIOLO[2];
    }
    if (corpo_apagado) return c;
    // a massa creme: alveolos tortos e compridos, dourados (a massa sobe e
    // estica), mais raros perto do meio, onde fica o numero
    float ro = sqrtf(u * u + v * v), meio = ro < 0.5f ? (0.5f - ro) * 0.9f : 0;
    float w1 = ruido(u * 3 + 11, v * 3 + 3), w2 = ruido(u * 3 + 5, v * 3 + 17);
    float m = ruido((u + 0.12f * w1) * 10 + 3, (v + 0.12f * w2) * 4.2f + 7) + 0.5f * ruido(u * 21 + 9, v * 9 + 1);
    if (m > 0.95f + meio) return MIOLO[1];
    if (m > 0.52f + meio || nivel <= -2) return MIOLO[0];                 // o alveolo e a sombra do canto
    return MIOLO_MASSA;
}

// A neve do Boneco no ponto (u, v) do dado, em raios, girando com ele: lisa,
// com um grao miudo e uns brilhos que piscam longe do numero; o cachecol de
// trico na ponta de baixo e a cartola na de cima.
static const uint16_t NEVE[] = {
    RGB(184, 194, 208), RGB(168, 204, 230),                               // o grao e o brilho
    RGB(36, 32, 29),                                                      // a cartola
    RGB(190, 56, 60), RGB(118, 30, 38), RGB(252, 248, 236),              // o cachecol (e a fita): o vermelho, o ponto e a listra
};
static uint16_t neve_boneco(float u, float v, float s, int nivel, uint16_t c, uint16_t cinza)
{
    // o cachecol de trico atravessando a ponta de baixo: as nervuras, a listra branca e a franja
    if (v > 0.40f && v < 0.62f) {
        if (corpo_apagado) return cinza;
        float y = v - 0.40f;
        if (fabsf(y - 0.11f) < 0.014f + s * 0.4f) return NEVE[5];
        if (y < s * 1.2f || y > 0.22f - s * 1.2f) return NEVE[4];
        if (s < 0.05f) {                                                     // grande: os pontos do trico, em V
            float sx = fr(u / 0.07f), sy = fr(y / 0.05f);
            if (fabsf(fabsf(sx - 0.5f) - (1 - sy) * 0.5f) < 0.06f) return NEVE[4];
        }
        return NEVE[3];
    }
    if (v >= 0.62f && v < 0.76f && u > 0.12f && u < 0.34f) {                // a franja, pendurada de um lado
        if (corpo_apagado) return cinza;
        if (fr(u / 0.045f) < 0.5f) return v > 0.76f - s * 1.2f ? NEVE[4] : NEVE[3];
    }
    if (corpo_apagado) return c;
    // a neve: o grao miudo, mais raro perto do meio, e os brilhos que acendem e apagam
    float ro = sqrtf(u * u + v * v);
    uint32_t h = hash2((int)floorf(u / s) + 700, (int)floorf(v / s) + 700);
    if (ro > 0.32f && h % 61 == 0 && (h >> 8) % 4 == ((int)(t_relogio * 2) & 3)) return NEVE[1];
    if (ro > 0.32f && h % 23 == 1) return NEVE[0];
    if (nivel <= -2) return NEVE[0];                                      // a sombra do canto
    float sombra = (u + v) * 0.7071f - 0.30f;                             // a neve e redonda: azulada embaixo a direita
    if (sombra > 0 && (h >> 4) % 100 < sombra * 260) return NEVE[1];
    return c;
}

// A la do Agnus no ponto (u, v) do dado, em raios, girando com ele (x, y: o
// pixel, para o pontilhado). Os sete tons vao do vao mais fundo ao alto do
// tufo, todos do marfim (o corpo dos dados e a paleta). Cada tufo e um domo,
// claro em cima a esquerda e mais escuro na beira de baixo; o de cima faz
// sombra no de baixo; entre eles, o vao fundo; perto do numero, mais rasos.
// Grande, cada tufo mostra a volta do fio, um cachinho. Rente aos chifres,
// embaixo a direita deles, a sombra que eles fazem. Apagado, so os vaos,
// num cinza so.
static const uint16_t LA_TOM[7] = { RGB(166, 154, 132), RGB(204, 194, 172), RGB(218, 208, 186), RGB(229, 220, 199),
                                    RGB(238, 230, 212), RGB(245, 239, 223), RGB(252, 248, 236) };
// A Gelatina: o corpo translucido - o tom da luz tingido de morango, com o
// feltro de baixo aparecendo (mais no meio, onde a gelatina e fina; menos na
// beira, mais funda e escura). Anulada, fica no cinza de sempre.
static uint16_t gelatina_fundo(int x, int y)
{
    uint16_t *b = gfx_alvo();
    if (!b) b = display_fb();
    if (x < 0 || y < 0 || x >= GFX_W || y >= GFX_H) return C_FELTRO;
    return b[y * GFX_W + x];
}
static uint16_t gelatina_corpo(float u, float v, int x, int y, uint16_t c, uint16_t cinza)
{
    float ro = sqrtf(u * u + v * v);
    if (corpo_apagado) return ro > 0.80f ? cinza : c;
    // pequena (a bolsa), nada de misturar com o fundo, que caia no cinza:
    // os tons do rosa - o claro onde a luz entra, o rosa, o vinho na beira.
    if (pq_dentro) return ro > 0.80f ? RGB(150, 62, 80) : u + v < -0.45f ? RGB(226, 164, 168) : RGB(208, 98, 108);
    uint16_t g = gfx_mistura(c, RGB(208, 98, 108), 72);
    if (ro > 0.76f) g = gfx_mistura(g, RGB(118, 30, 38), 40 + (int)((ro - 0.76f) * 120));   // a beira, funda
    else if (u + v < -0.5f) g = gfx_mistura(g, RGB(246, 196, 190), 30);                       // a luz entrando em cima
    int pct = ro < 0.45f ? 36 : ro < 0.70f ? 24 : 10;                                          // quanto do feltro aparece
    if (bayer(x, y) < 0.5f) pct += 6;
    return gfx_mistura(g, gelatina_fundo(x, y), pct);
}
static uint16_t la_agnus(float u, float v, float s, int x, int y, uint16_t c, uint16_t cinza)
{
    float U = u - arte_du * s, V = v - arte_dv * s;       // no corpo (o numero no meio)
    float du = 0, dv = 0, sombra;
    uint32_t h = 0;
    float tp = topete(U, V, &du, &dv);
    if (tp > 0) {                                         // o topete, no alto: tres tufos grandes, bem claros
        if (corpo_apagado) return tp < 0.12f ? cinza : c;
        float luz = 5.0f - (du + dv) * 1.3f - (tp < 0.14f ? (s < 0.05f ? 1.6f : 0.8f) : 0);   // a beira (pequeno, mais leve)
        int k = (int)floorf(luz + bayer(x, y) - 0.5f);
        return LA_TOM[k < 0 ? 0 : k > 6 ? 6 : k];
    }
    bool tufo = la_tufo(U, V, &du, &dv, &h, &sombra);
    if (corpo_apagado) return !tufo || sombra > 0 ? cinza : c;
    float ro = sqrtf(U * U + V * V), calmo = ro < 0.44f ? 1 - ro / 0.44f : 0;
    float relevo = 1 - 0.6f * calmo;                      // perto do numero, mais raso
    float luz = 4.2f - (U + V) * 1.8f;                    // a luz de cima a esquerda, no dado todo
    if (!tufo) luz -= 2.8f * relevo;                      // o vao entre os tufos
    else {
        float b2 = du * du + dv * dv;
        luz -= (du + dv) * 1.45f * relevo;                // o domo: claro em cima a esquerda
        if (b2 > 0.62f && du + dv > -0.3f) luz -= (b2 - 0.62f) * 3.2f * relevo;   // a beira que foge da luz
        luz -= sombra * 1.5f * relevo;                    // a sombra do tufo de cima
        if (LA_CEL * 0.7f / s > 4.2f) {                   // grande: o cachinho do fio, um C aberto para a luz
            float an = atan2f(dv, du), rr = sqrtf(b2);
            if (rr > 0.34f && rr < 0.54f && an > -0.6f && an < 2.9f) luz -= 1.0f * relevo;
        }
    }
    float t, a, w, nu, nv;                                // a sombra dos chifres, embaixo a direita deles
    float e = chifre_agnus(U, V, &t, &a, &w, &nu, &nv);
    if (e > -0.02f && e < 0.09f && nu + nv > 0.15f && !chifre_coberto(U, V, t)) luz -= 1.6f * (1 - e / 0.09f);
    {                                                     // e a do topete, logo abaixo dele
        float tu, tv;
        if (topete(U - 0.05f, V - 0.07f, &tu, &tv) > 0) luz -= 1.3f;
    }
    int k = (int)floorf(luz + bayer(x, y) - 0.5f);
    return LA_TOM[k < 0 ? 0 : k > 6 ? 6 : k];
}

// Os chifres do Agnus, por cima do corpo e do aro (eles se enrolam nas pontas
// do lado, por cima do aro): cada pixel perto da forma, pela linha do meio
// do chifre. O chifre e um tubo de couro com a luz de cima a esquerda, os
// aneis (sulcos escuros, e a crista clara logo depois), a ponta mais clara,
// um fio de brilho de latao no lado da luz e o contorno escuro do lado da
// sombra. Na base, o topete de la por cima. Apagado, num tom so.
static void chifres_agnus(float cx, float cy, float r, float ang, const uint16_t *cores, bool zerado)
{
    if (r < 9) return;
    float ca = cosf(-ang), sa = sinf(-ang), s = 1 / r;
    int m = (int)(r * 1.3f) + 2;
    for (int y = (int)cy - m; y <= (int)cy + m; y++)
        for (int x = (int)cx - m; x <= (int)cx + m; x++) {
            float dx = x - cx, dy = y - cy, U = (dx * ca - dy * sa) * s, V = (dx * sa + dy * ca) * s;
            float t, a, w, nu, nv;
            float e = chifre_agnus(U, V, &t, &a, &w, &nu, &nv);
            if (e > s * 0.35f || chifre_coberto(U, V, t)) continue;
            if (zerado) { gfx_pixel(x, y, cores[1]); continue; }
            float lado = -(nu + nv) * 0.7071f;            // 1: a beira que olha para a luz (de cima, a esquerda)
            float c = fmaxf(0, (e + w) / w);              // 0 na linha do meio, 1 na beira
            float P = fmaxf(0.10f, 3.4f * s), g = fr(a / P);   // os aneis, da base a ponta (pequeno, mais espacados)
            bool sulco = g < 0.30f && t < 0.94f && (r >= 24 || c < 0.75f);
            float tu, tv, sob = topete(U - 0.04f, V - 0.06f, &tu, &tv) > 0 ? 0.55f : 0;   // a sombra do topete
            float l;
            int ci = 1;
            if (-e < s * 1.0f && lado < 0.3f) l = -1;     // o contorno, do lado da sombra
            else if (!sulco && !sob && lado > 0.35f && c > 0.25f && c < 0.75f) { ci = 3; l = 0.35f; }   // o brilho de latao
            else l = 0.12f + lado * 0.85f * c - (sulco ? (r >= 24 ? 0.45f : 0.32f) : 0) + (g < 0.55f && !sulco ? 0.18f : 0)
                     + (t > 0.86f ? 0.25f : 0) - sob;
            gfx_pixel(x, y, rampas_ok ? tom_rampa(rampas_desta[ci], l, x, y) : cores[ci]);
        }
}

// O ciclo cosmico e o proprio ceu, pintado ponto a ponto no corpo de noite
// (girando com o dado): a Estrela, um ponto de luz grande no meio, com o halo
// e os raios; a Constelacao, estrelas ligadas por fios; a Galaxia, dois
// bracos em espiral girando devagar; o Buraco Negro, o escuro com o anel de
// luz e o disco de fogo em volta; o Universo, uma esfera de nebulosas e
// estrelas, com a luz de cima (nivel) e a beira mais escura. (u, v) em raios;
// devolve a cor, ou c (o corpo) onde nao muda. Apagado, so a luz principal
// fica, num cinza so.
static const uint16_t COSMO[] = {
    RGB(26, 34, 62), RGB(56, 86, 150), RGB(96, 134, 196), RGB(168, 204, 230),       // 0-3 o azul da noite ao gelo
    RGB(252, 248, 236), RGB(246, 222, 132), RGB(228, 194, 106),                    // 4-6 o branco e os ouros
    RGB(54, 36, 74), RGB(102, 74, 138), RGB(150, 112, 160), RGB(206, 180, 218),    // 7-10 os roxos
    RGB(14, 14, 12), RGB(214, 112, 44), RGB(238, 162, 74), RGB(150, 62, 80),       // 11-14 o breu, o fogo e o vinho
};
enum { CO_NOITE, CO_AZUL, CO_CEU, CO_GELO, CO_BRANCO, CO_TRIGO, CO_OURO,
       CO_ROXO_E, CO_ROXO, CO_AMEIXA, CO_LILAS, CO_BREU, CO_FOGO, CO_AMBAR, CO_VINHO };
// Estrelinhas soltas: uma ou nenhuma por celula, longe do meio (o numero).
static int cosmo_estrelinha(float u, float v, float s, float cel, int semente, int chance, float longe)
{
    if (u * u + v * v < longe * longe) return 0;
    int gx = (int)floorf(u / cel), gy = (int)floorf(v / cel);
    uint32_t h = hash2(gx + semente, gy + 31);
    if ((int)(h % 100) >= chance) return 0;
    float ox = (gx + 0.25f + (h >> 8 & 255) / 255.0f * 0.5f) * cel, oy = (gy + 0.25f + (h >> 16 & 255) / 255.0f * 0.5f) * cel;
    float dx = fabsf(u - ox), dy = fabsf(v - oy);
    if ((int)(t_relogio * 1.4f + (h >> 4) % 9) % 6 == 0) return 0;                  // umas piscando
    if ((h >> 24) % 3 == 0 && ((dx < s * 0.6f && dy < s * 1.6f) || (dy < s * 0.6f && dx < s * 1.6f))) return 2;   // em cruz
    return dx < s * 0.7f && dy < s * 0.7f ? 1 : 0;
}
static uint16_t ceu_cosmico(int tipo, float u, float v, float s, int nivel, uint16_t c, uint16_t cinza)
{
    float ro = sqrtf(u * u + v * v), ax = fabsf(u), ay = fabsf(v);
    bool xadrez = ((int)floorf(u / s) + (int)floorf(v / s)) & 1;                     // o pontilhado das bordas de luz
    switch (tipo) {
    case D_ASTRO: {                               // o ponto de luz: o miolo branco, o halo de ouro e quatro raios
        if (ro < 0.27f) return corpo_apagado ? cinza : COSMO[CO_BRANCO];
        if (ro < 0.37f) return corpo_apagado ? cinza : COSMO[CO_TRIGO];
        float fino = s * 0.55f;
        bool raio = (ax < fino + 0.035f * (1 - ay / 0.74f) && ay < 0.74f) || (ay < fino + 0.035f * (1 - ax / 0.74f) && ax < 0.74f);
        if (raio) return corpo_apagado ? cinza : (ro < 0.5f ? COSMO[CO_TRIGO] : COSMO[CO_OURO]);
        float d1 = fabsf(u - v) * 0.7071f, d2 = fabsf(u + v) * 0.7071f;
        if ((d1 < fino || d2 < fino) && ro < 0.52f) return corpo_apagado ? cinza : COSMO[CO_OURO];
        if (corpo_apagado) return c;
        if (ro < 0.43f) return COSMO[CO_OURO];
        if (ro < 0.50f && xadrez) return COSMO[CO_OURO];                             // o halo se desfazendo no ceu
        if (ro < 0.58f && xadrez && ((int)floorf(v / s) & 1)) return COSMO[CO_AZUL];
        int e = cosmo_estrelinha(u, v, s, 0.17f, 7, 38, 0.62f);
        return e == 2 ? COSMO[CO_BRANCO] : e ? COSMO[CO_CEU] : c;
    }
    case D_CONSTELACAO: {                         // estrelas ligadas por fios: o W em cima, a cauda embaixo
        static const float P[7][2] = { { -0.52f, -0.16f }, { -0.30f, -0.48f }, { -0.02f, -0.30f }, { 0.26f, -0.54f },
                                       { 0.52f, -0.20f }, { 0.20f, 0.48f }, { -0.14f, 0.62f } };
        for (int i = 0; i < 7; i++) {
            float x = u - P[i][0], y = v - P[i][1], d = x * x + y * y;
            bool apaga = (int)(t_relogio * 1.3f + i * 1.7f) % 7 == 0;                // uma de cada vez pisca
            if (d < 0.065f * 0.065f) return corpo_apagado ? cinza : COSMO[apaga ? CO_TRIGO : CO_BRANCO];
            if (d < 0.12f * 0.12f && (fabsf(x) < s * 0.6f || fabsf(y) < s * 0.6f)) return corpo_apagado ? cinza : COSMO[CO_TRIGO];
        }
        if (corpo_apagado) return c;
        for (int i = 0; i < 6; i++)
            if (dist_seg(u, v, P[i][0], P[i][1], P[i + 1][0], P[i + 1][1]) < s * 0.55f) return COSMO[CO_CEU];
        int e = cosmo_estrelinha(u, v, s, 0.15f, 41, 30, 0.0f);
        return e ? COSMO[CO_AZUL] : c;
    }
    case D_GALAXIA: {                             // dois bracos em espiral, girando devagar, e o miolo claro
        if (ro < 0.10f) return corpo_apagado ? cinza : COSMO[CO_BRANCO];
        if (ro < 0.17f) return corpo_apagado ? cinza : COSMO[CO_LILAS];
        if (ro < 0.25f) return corpo_apagado ? cinza : (xadrez ? COSMO[CO_LILAS] : COSMO[CO_AMEIXA]);
        if (corpo_apagado) return c;
        float a = atan2f(v, u);
        float b = fr((a + t_relogio * 0.45f - 2.6f * logf(ro + 0.04f)) / 3.14159f);  // 0 no meio de um braco
        float w = 0.13f + 0.12f * (1 - ro);
        uint32_t h = hash2((int)floorf(u / s) + 500, (int)floorf(v / s) + 500);
        if (ro < 0.90f && b < w * 0.55f) return h % 9 == 0 ? COSMO[CO_LILAS] : h % 23 == 1 ? COSMO[CO_BRANCO] : COSMO[CO_AMEIXA];
        if (ro < 0.90f && b < w) return h % 3 ? COSMO[CO_ROXO] : c;
        if (ro < 0.90f && b > 1 - w * 0.4f) return h % 2 ? COSMO[CO_ROXO] : c;       // a poeira atras do braco
        int e = cosmo_estrelinha(u, v, s, 0.16f, 77, 26, 0.0f);
        return e == 2 ? COSMO[CO_LILAS] : e ? COSMO[CO_AMEIXA] : c;
    }
    case D_BURACO: {                              // o escuro, o anel de luz e o disco de fogo girando em volta
        const float hor = 0.34f;
        float el = (u / 0.88f) * (u / 0.88f) + (v / 0.27f) * (v / 0.27f);
        bool disco = el > 0.50f && el < 1.0f && (v > 0 || ro > hor + 0.05f);         // a metade da frente passa por cima do escuro
        if (disco) {
            if (corpo_apagado) return cinza;
            float a = atan2f(v * 3.2f, u) - t_relogio * 1.6f;                         // o redemoinho
            uint32_t h = hash2((int)floorf(a * 5.0f) + 900, (int)floorf(el * 9.0f));
            if (el < 0.64f) return h % 4 ? COSMO[CO_TRIGO] : COSMO[CO_AMBAR];
            if (el < 0.82f) return h % 3 ? COSMO[CO_AMBAR] : COSMO[CO_FOGO];
            return h % 3 ? COSMO[CO_FOGO] : COSMO[CO_VINHO];
        }
        if (fabsf(ro - hor) < s * 0.7f + 0.025f) return corpo_apagado ? cinza : COSMO[v < 0 ? CO_TRIGO : CO_AMBAR];   // o anel de luz curvada
        if (ro < hor) return corpo_apagado ? c : COSMO[CO_BREU];
        if (corpo_apagado) return c;
        if (ro < hor + 0.12f && v < 0 && xadrez) return COSMO[CO_FOGO];               // o disco de tras, dobrado por cima
        int e = cosmo_estrelinha(u, v, s, 0.17f, 13, 22, 0.55f);
        return e ? COSMO[CO_VINHO] : c;
    }
    case D_UNIVERSO: {                            // a esfera: nebulosas, estrelas, a luz de cima e a beira escura
        if (corpo_apagado) {
            uint32_t h = hash2((int)floorf(u / s) + 300, (int)floorf(v / s) + 300);
            return h % 29 == 0 ? cinza : c;
        }
        float tt = t_relogio * 0.05f;
        float neb = ruido(u * 2.3f + 3 + tt, v * 2.3f + 1) + 0.5f * ruido(u * 5.0f + 9, v * 5.0f + 2 - tt);
        float rubor = ruido(u * 2.8f + 21 - tt, v * 2.8f + 12);
        static const uint8_t ESCALA[] = { CO_BREU, CO_NOITE, CO_ROXO_E, CO_ROXO, CO_AMEIXA, CO_LILAS, CO_BRANCO };
        int i = neb > 0.85f ? 5 : neb > 0.5f ? 4 : neb > 0.2f ? 3 : neb > -0.1f ? 2 : 1;
        i += nivel >= 2 ? 1 : nivel <= -2 ? -1 : 0;                                   // a luz da esfera
        if (ro > 0.86f) i--;                                                          // a beira, mais escura
        i = i < 0 ? 0 : i > 6 ? 6 : i;
        uint16_t cor = COSMO[ESCALA[i]];
        if (rubor > 0.62f && i >= 2 && i <= 4) cor = COSMO[CO_VINHO];                  // o vinho das nebulosas, aqui e ali
        uint32_t h = hash2((int)floorf(u / s) + 300, (int)floorf(v / s) + 300);
        bool pisca = (int)(t_relogio * 1.7f + (h >> 6) % 11) % 7 == 0;
        if (h % 37 == 0 && !pisca) return COSMO[(h >> 9) % 3 ? CO_BRANCO : CO_TRIGO];
        if (h % 53 == 1) return COSMO[CO_GELO];
        if (nivel >= 2 && xadrez && ro < 0.7f) return COSMO[CO_CEU];                  // o reflexo, pontilhado
        return cor;
    }
    default:
        return c;
    }
}

// O corpo com a luz e o desenho de dentro: o poligono (ou o disco da moeda,
// quando n == 0) pintado ponto a ponto. (cx, cy) e o centro do dado, r o
// raio. tons: os cinco tons do corpo, da sombra ao reflexo; cores: os tres
// tons do desenho (cores[1..3]).
//
// A luz vem de cima, a esquerda, sempre da tela: o corpo escurece aos poucos
// para baixo e para a direita, e tem um reflexo suave no alto. Por cima,
// manchas largas e discretas, do proprio material, que giram com o dado.
// As linhas do corpo, de cima a baixo: o poligono (vx, vy, n) ou, sem ele
// (n = 0), o mesmo disco de gfx_disco em (dcx, dcy), raio dr. corpo_linha
// poe em xs as beiras da linha y, aos pares, e diz quantas.
static void corpo_altura(const float *vy, int n, float dcy, int dr, int *y0, int *y1)
{
    if (n) {
        float ymin = vy[0], ymax = vy[0];
        for (int i = 1; i < n; i++) { if (vy[i] < ymin) ymin = vy[i]; if (vy[i] > ymax) ymax = vy[i]; }
        *y0 = (int)ceilf(ymin); *y1 = (int)floorf(ymax);
    } else {
        *y0 = (int)dcy - dr; *y1 = (int)dcy + dr;
    }
}
static int corpo_linha(const float *vx, const float *vy, int n, float dcx, float dcy, int dr, int y, float *xs)
{
    int nx = 0;
    if (n) {
        for (int i = 0; i < n && nx < 16; i++) {
            int j = (i + 1) % n;
            float ya = vy[i], yb = vy[j];
            if ((ya <= y && yb > y) || (yb <= y && ya > y))
                xs[nx++] = vx[i] + (y - ya) / (yb - ya) * (vx[j] - vx[i]);
        }
        for (int a = 1; a < nx; a++)
            for (int b = a; b > 0 && xs[b] < xs[b - 1]; b--) { float t = xs[b]; xs[b] = xs[b - 1]; xs[b - 1] = t; }
    } else {                                      // o mesmo disco de gfx_disco
        int dy = y - (int)dcy, w = 0;
        while ((w + 1) * (w + 1) + dy * dy <= dr * dr + dr) w++;
        xs[0] = (float)((int)dcx - w); xs[1] = (float)((int)dcx + w); nx = 2;
    }
    return nx;
}

// O desenho de dentro foi feito com o corpo um pouco deslocado do centro (o
// brilho antigo na aresta de cima): (arte_du, arte_dv), em pixels, e onde o
// centro do corpo cai nas coordenadas do desenho. Somado depois de girar, o
// desenho fica preso ao corpo, parado ou girando. (arte_du e arte_dv estao
// declarados mais acima, com o Agnus, que tambem os usa.)
static void pinta_corpo(const float *vx, const float *vy, int n, float dcx, float dcy, int dr,
                        int tipo, const uint16_t *tons, const uint16_t *cores,
                        float cx, float cy, float ang, float r)
{
    float ca = cosf(-ang), sa = sinf(-ang), s = 1 / r;
    bool forte;
    float brilho = brilho_lenda(tipo, &forte);
    int tex = textura_de(tipo);
    float desvio = tipo * 3.7f;
    int y0, y1;
    corpo_altura(vy, n, dcy, dr, &y0, &y1);
    // O acabamento: o reflexo de cada classe, por cima do desenho nos brilhantes.
    const acabamento_t *ac = acab_desta >= 0 ? &ACAB[acab_desta] : NULL;
    // So os brilhantes; a bola de natal e o bronze ja tem o deles (a janela, o risco).
    bool forma = ac && acab_tem_luz(acab_desta) && mat_desta != MAT_BOLA && mat_desta != MAT_BRONZE;
    int lados_d = TIPO[tipo].lados;
    float esc = 24 * s;                                  // pixels de verdade -> pixels de um dado de raio 24
    float rcx = -8, rcy = -9;                            // o centro do reflexo (pixels de um dado de raio 24)
    // O tom do reflexo e o da luz: os do material; num corpo tingido (os
    // especiais), cuja rampa e quase plana, o claro da familia da cor na paleta.
    uint16_t tom_refl = tons[4], tom_luz = tons[3];
    if (forma && tons[4] == tons[2]) {
        uint16_t rl[4];
        rampa_de(tons[2], rl);
        tom_refl = rl[3];
        tom_luz = rl[3];
    }
    // Os pontos do d6 (pips_luz), com 1 pixel de folga: o reflexo nao encosta neles.
    int pips_n = 0, pip_x[7], pip_y[7];
    float pip_r2 = 0;
    if (forma && lados_d == 6) {
        int ri = (int)r, o = ri * 5 / 11, pr = ri / 7 > 1 ? ri / 7 : 1;
        static const int8_t P[7][2] = { { -1, -1 }, { 1, -1 }, { -1, 0 }, { 1, 0 }, { -1, 1 }, { 1, 1 }, { 0, 0 } };
        for (int k = 0; k < 7; k++) { pip_x[k] = (int)cx + P[k][0] * o; pip_y[k] = (int)cy + P[k][1] * o; }
        pips_n = 7;
        pip_r2 = (pr + 1.5f) * (pr + 1.5f);
    }
    uint16_t tom_vivo = acab_desta == AC_VIDRO && brilho_de(tons[2]) < 120 ? C_PRATA : C_BRANCO;
    acab_s24 = r / 24;
    if (forma) {
        beira_prepara(vx, vy, n);
        // O reflexo fica junto da quina de cima, a esquerda: no raio que vai do
        // centro para a luz, 3,5 pixels antes da beira (entre a beira e o ponto
        // do d6). No d4, perto da ponta de cima.
        // No d6 a quina e da pinta de cima: o reflexo sobe para a beira de
        // cima, um pouco a esquerda (onde nunca ha pinta).
        float rdx = lados_d == 6 ? -0.26f : -0.7071f, rdy = lados_d == 6 ? -0.966f : -0.7071f;
        float tb = n ? 1e9f : (float)dr;
        for (int b = 0; b < beira_n; b++) {
            float den = beira_nx[b] * rdx + beira_ny[b] * rdy;
            if (den > 0.05f) {
                float t = (beira_c[b] - (beira_nx[b] * cx + beira_ny[b] * cy)) / den;
                if (t < tb) tb = t;
            }
        }
        float dentro = (lados_d == 6 ? 5.5f : 3.5f) * r / 24;        // no d6, abaixo do filete da beira
        if (tb < 1e8f) { rcx = rdx * (tb - dentro) * esc; rcy = rdy * (tb - dentro) * esc; }
        if (lados_d == 4) { rcx = -1.5f; rcy = -11.5f; }
        if (acab_varre > 0) {                       // rolando: o reflexo corre para dentro e volta a cada passada
            float k = acab_varre * acab_fase * 9;
            rcx -= rdx * k; rcy -= rdy * k;
        }
        acab_rx = rcx; acab_ry = rcy;
    }
    for (int y = y0; y <= y1; y++) {
        float xs[16];
        int nx = corpo_linha(vx, vy, n, dcx, dcy, dr, y, xs);
        for (int k = 0; k + 1 < nx; k += 2)
            for (int x = (int)ceilf(xs[k]); x <= (int)floorf(xs[k + 1]); x++) {
                float dx = x - cx, dy = y - cy, u = dx * ca - dy * sa + arte_du, v = dx * sa + dy * ca + arte_dv;
                int p = desenho_interno(tipo, u * s, v * s, s);
                uint16_t c;
                // O reflexo do acabamento: onde ele bate e o quanto.
                int lv = 0;
                float dn = 1, prof = 99, bnx = 0, bny = 1;
                if (forma) {
                    float q = dx * esc, w = dy * esc;
                    prof = beira_de(n, dcx, dcy, dr, x, y, &bnx, &bny);
                    lv = acab_forma(acab_desta, q, w, q - rcx, w - rcy, prof, bnx, bny, ang, &dn);
                    if (lv == 3 && tipo == D_ESTRELA) lv = 0;                // a Estrela de Belem: so a estrela dela no ceu
                    if (lv && lv != 3 && bayer(x, y) >= dn) lv = 0;
                    for (int k = 0; lv && k < pips_n; k++)
                        if ((x - pip_x[k]) * (x - pip_x[k]) + (y - pip_y[k]) * (y - pip_y[k]) <= pip_r2) lv = 0;
                }
                // Nos brilhantes, o reflexo tambem sobe um tom do desenho que esta embaixo.
                bool sobe = (lv == 1 || lv == 2 || lv == 5) && p && ac->por_cima && rampas_ok
                            && brilho_de(p >= 1000 ? cores[p / 1000] : cores[p]) >= 60;
                if (p >= 1000) {                                              // um tom com luz (LUZ)
                    int ci = p / 1000;
                    c = rampas_ok ? tom_rampa(rampas_desta[ci], (p % 1000 - 100) / 100.0f + (sobe ? 0.67f : 0), x, y) : cores[ci];
                } else if (p) c = sobe ? rampas_desta[p][3] : cores[p];
                else {
                    float hx = dx * s + 0.34f, hy = dy * s + 0.38f;           // o reflexo
                    if (acab_varre > 0 && acab_desta == AC_METAL) {           // o metal rolando: o reflexo corre pela face
                        float m = acab_varre * acab_fase * 0.45f;
                        hx -= m * 0.74f; hy -= m * 0.67f;
                    }
                    float reflexo = mat_desta == MAT_BRONZE ? 2.1f : mat_desta == MAT_BOLA ? 2.6f   // o metal e o espelho
                                  : mat_desta == MAT_VELUDO || mat_desta == MAT_BISCOITO ? 0.7f : 1.6f;  // foscos
                    float luz = -(dx + dy) * s * 1.1f
                              + reflexo * fmaxf(0, 1 - (hx * hx + hy * hy) / 0.045f);
                    bool perola = mat_desta == MAT_PEROLA || mat_desta == MAT_PEROLA_NEGRA;
                    if (mat_desta == MAT_MADEIRA) {                           // o veio: aneis largos e tortos
                        float w = v * s * 5.5f + 1.3f * ruido(u * s * 1.6f + 4.1f, v * s * 1.1f)
                                + 0.25f * ruido(u * s * 6.0f, v * s * 0.8f + 2.0f);
                        luz += 0.85f * (tri(w) - 0.55f);
                    } else if (perola || mat_desta == MAT_MARMORE || mat_desta == MAT_BRONZE || mat_desta == MAT_BOLA
                               || mat_desta == MAT_GELO) {
                        luz += 0.12f * ruido(u * s / 0.4f + desvio, v * s / 0.4f);   // lisos: so uma ondulacao leve
                    } else if (mat_desta == MAT_LAPIS) {                      // a pedra: manchas largas, mais fortes
                        luz += 0.42f * ruido(u * s / 0.3f + desvio, v * s / 0.3f);
                    } else if (mat_desta == MAT_VELUDO) {                     // o pelo: miudo, e a beira mais clara
                        luz += 0.30f * ruido(u * s / 0.08f + desvio, v * s / 0.08f) + 0.9f * fmaxf(0, (dx * dx + dy * dy) * s * s - 0.62f);
                    } else {
                        luz += 0.16f * ruido(u * s / 0.34f + desvio, v * s / 0.34f)
                             + 0.07f * ruido(u * s / 0.15f, v * s / 0.15f + desvio);
                    }
                    if (padrao(tex, u, v, r / 22)) luz -= 1;
                    int nivel = (int)floorf(luz + bayer(x, y));   // o tom pelo limiar: entre os dois vizinhos, pontilhado
                    nivel = nivel < -2 ? -2 : nivel > 2 ? 2 : nivel;
                    c = tons[nivel + 2];
                    if (perola && (nivel == 0 || nivel == 1)) {               // o furta-cor, em faixas
                        float f = sinf((u * 0.7f + v) * s * 3.6f + 2.2f * ruido(u * s * 1.2f + 1, v * s * 1.2f));
                        bool negra = mat_desta == MAT_PEROLA_NEGRA;           // a negra, em fios mais finos
                        const uint16_t *furta = negra ? PEROLA_NEGRA_FURTA : PEROLA_FURTA;
                        float corte = negra ? 0.84f : 0.62f;
                        if (f > corte) c = furta[0];
                        else if (f < -corte) c = furta[1];
                    }
                    if (mat_desta == MAT_BOLA && !forma) {                   // o espelho: a janela refletida e a luz de baixo
                        float jx = dx * s + 0.30f, jy = dy * s + 0.36f;
                        if (fabsf(jx + jy * 0.3f) < 0.07f && fabsf(jy) < 0.16f) c = tons[4];
                        else if (fabsf(jx - 0.10f + jy * 0.3f) < 0.035f && fabsf(jy) < 0.12f) c = tons[3];
                        float bx = dx * s - 0.40f, by = dy * s - 0.42f;
                        if (bx * bx + by * by < 0.012f && nivel < 1) c = tons[3];
                    } else if (mat_desta == MAT_BISCOITO) {                  // as migalhas: furinhos e grao tostado
                        uint32_t hm = hash2((int)floorf(u * s * 9 + 40), (int)floorf(v * s * 9 + 40)) % 29;
                        if (hm == 0) c = BISCOITO_MIGALHA[0];
                        else if (hm == 1 && nivel < 2) c = BISCOITO_MIGALHA[1];
                    } else if (mat_desta == MAT_GELO) {                      // dois flocos pequenos gravados, no alto e embaixo, fora do numero e dos pontos
                        for (int q = 0; q < 2; q++) {
                            float k = q ? 0.62f : 1;                              // o de baixo, menor
                            float fu = (u - arte_du) * s, fv = (v - arte_dv) * s + (q ? -0.52f : 0.50f), fro = sqrtf(fu * fu + fv * fv);
                            float an = atan2f(fv, fu) / 1.0472f, br = fabsf(fr(an + 0.5f) - 0.5f) * 1.0472f * fro;
                            bool sulco = fro < 0.23f * k && br < 0.024f;          // os seis bracos
                            float ra = fro - 0.13f;                               // e os galhinhos, em V
                            if (!q && fabsf(ra) < 0.045f && fabsf(br - fabsf(ra) * 0.7f) < 0.020f && ra > -0.01f) sulco = true;
                            if (sulco) c = GELO_FLOCO[0];
                            else if (fro < 0.23f * k && br < 0.045f && fu - fv > 0) c = GELO_FLOCO[1];   // a luz na beira do sulco
                        }
                    } else if (mat_desta == MAT_OSSO) {                      // os poros e uma trinca fina, no alto, longe dos pontos
                        float gu = (u - arte_du) * s, gv = (v - arte_dv) * s;
                        if (hash2((int)floorf(u) + 53, (int)floorf(v) + 11) % 19 == 0 && nivel < 2) c = tons[0];
                        float xl = 0.16f - 0.11f * (gv + 0.82f) / 0.52f + 0.025f * sinf(gv * 20.0f);
                        if (gv > -0.84f && gv < -0.30f && fabsf(gu - xl) < 0.6f * s) c = OSSO_TRINCA;
                        if (gv > -0.62f && gv < -0.50f && fabsf(gu - xl - (gv + 0.62f) * 0.9f) < 0.6f * s) c = OSSO_TRINCA;   // o galho
                    }
                    if (mat_desta == MAT_BRONZE && !forma) {                 // o metal: um risco de luz na diagonal (rolando, ele atravessa a face)
                        float d = fabsf((dx - dy) * s * 0.7f + (dx + dy) * s * 0.25f + 0.05f + acab_varre * (acab_fase - 0.5f) * 0.9f);
                        if (d < 0.13f && nivel < 2) c = tons[nivel + 3];
                    }
                    if (mat_desta == MAT_MARMORE) {                           // os veios: finos, tortos, que se cruzam
                        float f1 = (u + 0.6f * v) * s * 1.7f + 1.6f * ruido(u * s * 1.4f + 3.3f, v * s * 1.4f);
                        float f2 = (v - 0.4f * u) * s * 1.2f + 1.3f * ruido(u * s * 2.1f, v * s * 2.1f + 5.7f);
                        float d1 = fabsf(fr(f1) - 0.5f), d2 = fabsf(fr(f2 + 0.3f) - 0.5f);
                        if (d1 < 0.035f) c = MARMORE_VEIO[0];
                        else if (d1 < 0.06f || d2 < 0.03f) c = MARMORE_VEIO[1];
                    } else if (mat_desta == MAT_LAPIS && hash2((int)floorf(u) + 91, (int)floorf(v) + 37) % 43 == 0) {
                        c = LAPIS_OURO;                                       // as pintas de pirita, girando com o dado
                    }
                    if (corpo_desta == D_PANETONE) c = miolo_panetone(u * s, v * s, s, nivel, c, cores[1]);
                    else if (corpo_desta == D_BONECO) c = neve_boneco(u * s, v * s, s, nivel, c, cores[1]);
                    else if (cosmico(corpo_desta)) c = ceu_cosmico(corpo_desta, u * s, v * s, s, nivel, c, cores[1]);
                    else if (corpo_desta == D_AGNUS) c = la_agnus(u * s, v * s, s, x, y, c, cores[1]);
                    else if (corpo_desta == D_GELATINA) c = gelatina_corpo(u * s, v * s, x, y, c, cores[1]);
                    if (lv == 2) c = tom_refl;                                // a forma do reflexo
                    else if (lv == 1) c = tons[4] != tons[2] ? tons[nivel + 3 > 4 ? 4 : nivel + 3] : tom_luz;
                    else if (lv == 3) c = (int)(dx * 7 + dy * 3) & 1 ? C_BRANCO : C_AMARELO;
                    else if (lv == 5) c = tom_vivo;
                }
                if (lv == 5) c = tom_vivo;                                    // o miolo do brilho fica por cima do desenho
                if (brilho > -5) {
                    float d = fabsf((dx + dy) * s - brilho), d2 = fabsf((dx + dy) * s - brilho + 0.3f);
                    if (forte) {                       // o do lendario: miolo branco, beira dourada
                        if (d < 0.06f) c = C_BRANCO;
                        else if (d < 0.12f) c = gfx_mistura(c, C_AMARELO, 50);
                        else if (d2 < 0.04f) c = gfx_mistura(c, C_BRANCO, 75);
                    } else {                           // o de passagem: um fio claro e outro mais fraco
                        if (d < 0.05f) c = gfx_mistura(c, C_BRANCO, 80);
                        else if (d2 < 0.03f) c = gfx_mistura(c, C_BRANCO, 50);
                    }
                }
                gfx_pixel(x, y, c);
            }
    }
}

// ---------------------------------------------------------------------------
// A regra da bolsa (docs/estilo.md): o dado pequeno (r < 12: a bolsa, o
// historico, a colecao) mostra o material dele numa versao simplificada, e
// nao so a cor do corpo. Cada pixel junta 2x2 amostras do desenho de dentro,
// como num dado do dobro do tamanho (perto do da mesa, onde o desenho foi
// pensado), e fica com a media delas, na paleta. O pixel sem nada do desenho
// fica como estava: o corpo liso, em bisel (claro em cima a esquerda, escuro
// embaixo; no disco, uma cor so). O dado sem desenho nao muda.
// A bolsa e o historico redesenham os mesmos dados parados a cada quadro: o
// resultado fica guardado, pela chave de tudo o que muda o desenho.
// ---------------------------------------------------------------------------
#define PQ_LADO 24                                  // o quadro guardado de um dado pequeno (r < 12: o corpo cabe a 11 pixels do centro)
#define PQ_N 96                                     // quantos dados ficam guardados (a bolsa cheia e o historico cabem)
#define PQ_NADA 0xF81F                              // o pixel que o desenho nao toca (fica o que estava)
typedef struct { uint64_t chave; uint32_t uso; bool pintou; uint16_t px[PQ_LADO * PQ_LADO]; } pq_t;
static pq_t pq_guarda[PQ_N];
static uint32_t pq_vez;
static bool pq_pintou;                              // o dado pequeno em curso ganhou o material (o numero ganha o contorno)
// o d4 pequeno quase nao mostra o desenho (o numero cobre o triangulo): os
// tres cantos, fora da caixa do numero, vao na cor do desenho do dado (0: nao).
static uint16_t pq_canto;

static uint64_t pq_mistura(uint64_t h, uint32_t w)
{
    for (int i = 0; i < 4; i++) { h ^= (w >> (i * 8)) & 255; h *= 1099511628211ULL; }
    return h;
}
static uint32_t pq_f(float f) { uint32_t w; memcpy(&w, &f, 4); return w; }

// Uma amostra: a cor do desenho em (u, v) (pixels do dado, ja girados) e se
// o desenho estava ali; sem desenho, o fundo.
static uint16_t pq_amostra(int tipo, float u, float v, float s, int bx, int by,
                           const uint16_t *cores, uint16_t fundo, bool *tem)
{
    int p = desenho_interno(tipo, u * s, v * s, s * 0.5f);   // o pixel do desenho: meio pixel do dado
    *tem = true;
    if (p >= 1000) {                                          // um tom com luz (LUZ)
        int ci = p / 1000;
        return rampas_ok ? tom_rampa(rampas_desta[ci], (p % 1000 - 100) / 100.0f, bx, by) : cores[ci];
    }
    if (p) return cores[p];
    uint16_t c = fundo;                                        // os corpos que sao o proprio material
    if (corpo_desta == D_PANETONE) c = miolo_panetone(u * s, v * s, s, 0, fundo, cores[1]);
    else if (corpo_desta == D_BONECO) c = neve_boneco(u * s, v * s, s, 0, fundo, cores[1]);
    else if (cosmico(corpo_desta)) c = ceu_cosmico(corpo_desta, u * s, v * s, s, 0, fundo, cores[1]);
    else if (corpo_desta == D_AGNUS) c = la_agnus(u * s, v * s, s, bx, by, fundo, cores[1]);
    else if (corpo_desta == D_GELATINA) c = gelatina_corpo(u * s, v * s, bx, by, fundo, cores[1]);
    *tem = c != fundo;
    return c;
}

static void pinta_corpo_pequeno(const float *vx, const float *vy, int n, float dcx, float dcy, int dr,
                                int tipo, const uint16_t *cores, uint16_t claro, uint16_t escuro,
                                float bcx, float bcy, float cx, float cy, float ang, float r)
{
    int ox = (int)floorf(cx), oy = (int)floorf(cy), meio = PQ_LADO / 2;
    // A chave: o dado, o estado que o desenho le e a geometria, medida do pixel do centro.
    uint64_t h = 1469598103934665603ULL;
    uint32_t k[] = { (uint32_t)tipo, (uint32_t)n, (uint32_t)dr, (uint32_t)corpo_desta, (uint32_t)valor_desta,
                     (uint32_t)marca_nivel, (uint32_t)bala_lancada, (uint32_t)patos_pousou, (uint32_t)relogio_desta, pq_f(carrossel_giro),
                     (uint32_t)boneca_lados, (uint32_t)rampas_ok, (uint32_t)claro << 16 | escuro,
                     (uint32_t)cores[1] << 16 | cores[2], cores[3],
                     pq_f(dcx - ox), pq_f(dcy - oy), pq_f(bcx - ox), pq_f(bcy - oy), pq_f(cx - ox), pq_f(cy - oy),
                     pq_f(ang), pq_f(r), pq_f(arte_du), pq_f(arte_dv), pq_canto };
    for (unsigned i = 0; i < sizeof k / sizeof k[0]; i++) h = pq_mistura(h, k[i]);
    for (int i = 0; i < n; i++) h = pq_mistura(pq_mistura(h, pq_f(vx[i] - ox)), pq_f(vy[i] - oy));
    bool anima = tipo == D_PISCA;                              // as luzinhas piscam: refeito a cada quadro
    pq_t *e = NULL;
    if (!anima) {
        pq_t *velho = &pq_guarda[0];
        for (int i = 0; i < PQ_N && !e; i++) {
            if (pq_guarda[i].uso && pq_guarda[i].chave == h) e = &pq_guarda[i];
            else if (pq_guarda[i].uso < velho->uso) velho = &pq_guarda[i];
        }
        if (e) {                                               // ja guardado: so copia
            e->uso = ++pq_vez;
            pq_pintou = e->pintou;
            for (int y = 0; y < PQ_LADO; y++)
                for (int x = 0; x < PQ_LADO; x++)
                    if (e->px[y * PQ_LADO + x] != PQ_NADA) gfx_pixel(ox + x - meio, oy + y - meio, e->px[y * PQ_LADO + x]);
            return;
        }
        e = velho;
        e->chave = h;
        e->uso = ++pq_vez;
        e->pintou = false;
        for (int i = 0; i < PQ_LADO * PQ_LADO; i++) e->px[i] = PQ_NADA;
    }
    float ca = cosf(-ang), sa = sinf(-ang), s = 1 / r;
    int y0, y1;
    corpo_altura(vy, n, dcy, dr, &y0, &y1);
    pq_dentro = true;
    for (int y = y0; y <= y1; y++) {
        float xs[16];
        int nx = corpo_linha(vx, vy, n, dcx, dcy, dr, y, xs);
        for (int q = 0; q + 1 < nx; q += 2)
            for (int x = (int)ceilf(xs[q]); x <= (int)floorf(xs[q + 1]); x++) {
                uint16_t fundo = (x - bcx) + (y - bcy) <= 0 ? claro : escuro;   // o que o bisel deixou ali
                int sr = 0, sg = 0, sb = 0, nd = 0;
                for (int j = 0; j < 2; j++)
                    for (int i = 0; i < 2; i++) {
                        float dx = x - 0.25f + i * 0.5f - cx, dy = y - 0.25f + j * 0.5f - cy;
                        float u = dx * ca - dy * sa + arte_du, v = dx * sa + dy * ca + arte_dv;
                        bool tem;
                        uint16_t c = pq_amostra(tipo, u, v, s, 2 * x + i, 2 * y + j, cores, fundo, &tem);
                        nd += tem;
                        sr += ((c >> 11) & 31) * 255 / 31; sg += ((c >> 5) & 63) * 255 / 63; sb += (c & 31) * 255 / 31;
                    }
                bool canto = pq_canto && (fabsf(x - cx) >= 5 || y - cy <= -6);   // fora da caixa do numero
                if (!nd && !canto) continue;
                uint16_t c = nd == 4 || (nd && !canto) ? cor_de_dado(RGB(sr / 4, sg / 4, sb / 4)) : pq_canto;   // o desenho cheio fica; o resto do canto, na cor
                gfx_pixel(x, y, c);
                pq_pintou = true;
                if (e) e->pintou = true;
                int gx = x - ox + meio, gy = y - oy + meio;
                if (e && gx >= 0 && gy >= 0 && gx < PQ_LADO && gy < PQ_LADO) e->px[gy * PQ_LADO + gx] = c;
            }
    }
    pq_dentro = false;
}

// ---------------------------------------------------------------------------
// As pecas desenhadas a parte, como sempre foram.
// ---------------------------------------------------------------------------
static float mca, msa, mcx, mcy;            // a rotacao do dado em curso
static int MX(float ox, float oy) { return (int)lroundf(mcx + ox * mca - oy * msa); }
static int MY(float ox, float oy) { return (int)lroundf(mcy + ox * msa + oy * mca); }

// Retangulo girado com o dado: centro (ox, oy), meia-largura hw, meia-altura hh.
static void marca_ret(float ox, float oy, float hw, float hh, uint16_t c)
{
    float o[8] = { ox - hw, oy - hh, ox + hw, oy - hh, ox + hw, oy + hh, ox - hw, oy + hh };
    float vx[4], vy[4];
    for (int i = 0; i < 4; i++) {
        vx[i] = mcx + o[2 * i] * mca - o[2 * i + 1] * msa;
        vy[i] = mcy + o[2 * i] * msa + o[2 * i + 1] * mca;
    }
    poligono(vx, vy, 4, c);
}

// Espessura dos tracos: 1 px num dado pequeno, mais num grande.
static int esp_marca(float t) { return t < 12 ? 1 : (int)(t / 11); }

// Por cima do corpo: as tres caixinhas com o 7 do Jackpot (embaixo do
// dado), as oito casas do Acumulador (acesas: o bonus guardado) e a
// rachadura do Quebrado.
static void marca_por_cima(int tipo, float r, uint16_t corpo, bool zerado)
{
    float t = r < 5 ? 5 : r;
    if (zerado) return;
    if (tipo == D_JACKPOT) {
        float y = 1.16f * t, h = 0.19f * t + 0.8f, passo = 0.46f * t + 1;
        marca_ret(0, y, passo * 1.5f + h * 0.3f, h + 1.2f, C_LATAO_ESC);
        int e = t < 14 ? 1 : 2;
        for (int i = -1; i <= 1; i++) {
            float bx = i * passo;
            marca_ret(bx, y, h, h, C_MARFIM);
            // o 7: o traco de cima e a perna em diagonal
            gfx_linha_grossa(MX(bx - h * 0.55f, y - h * 0.6f), MY(bx - h * 0.55f, y - h * 0.6f),
                             MX(bx + h * 0.55f, y - h * 0.6f), MY(bx + h * 0.55f, y - h * 0.6f), e, C_VERMELHO);
            gfx_linha_grossa(MX(bx + h * 0.55f, y - h * 0.6f), MY(bx + h * 0.55f, y - h * 0.6f),
                             MX(bx - h * 0.15f, y + h * 0.7f), MY(bx - h * 0.15f, y + h * 0.7f), e, C_VERMELHO);
        }
    }
    if (tipo == D_ACUMULADOR) {
        int n = marca_nivel < 0 ? 0 : (marca_nivel > ACUM_MAX ? ACUM_MAX : marca_nivel);
        // As oito casas em volta do numero, acendendo no sentido do relogio a partir de cima.
        // (As diagonais mais para dentro: o d8 e um losango, |x| + |y| <= 1.18.)
        static const float P[ACUM_MAX][2] = { {0,-0.76f}, {0.42f,-0.44f}, {0.64f,0}, {0.42f,0.44f},
                                              {0,0.76f}, {-0.42f,0.44f}, {-0.64f,0}, {-0.42f,-0.44f} };
        int pr = (int)(0.07f * t + 0.8f);
        for (int i = 0; i < ACUM_MAX; i++) {
            int x = MX(P[i][0] * t, P[i][1] * t), y = MY(P[i][0] * t, P[i][1] * t);
            gfx_disco(x, y, pr + 1, gfx_mistura(corpo, C_BARRA, 30));
            gfx_disco(x, y, pr, i < n ? RGB(238, 162, 74) : gfx_mistura(corpo, C_BARRA, 12));
        }
    }
}

// Borda de moeda serrilhada: aro com dentinhos em volta.
static void serrilha(float cx, float cy, int R, uint16_t aro, uint16_t dente)
{
    gfx_disco((int)cx, (int)cy, R, aro);
    int n = R < 14 ? 12 : 20;
    for (int i = 0; i < n; i++) {
        float a = i * 6.2832f / n;
        gfx_pixel((int)(cx + cosf(a) * (R - 1)), (int)(cy + sinf(a) * (R - 1)), dente);
        if (R >= 14) gfx_pixel((int)(cx + cosf(a) * (R - 2)), (int)(cy + sinf(a) * (R - 2)), dente);
    }
}

// A Moeda (o d2): latao velho, nao ouro. O aro em relevo, com a quina de
// fora serrilhada; o campo rebaixado, mais claro em cima a esquerda, com o
// brilho largo do metal na diagonal, a sombra do aro e um friso pontilhado.
// Tudo na rampa do latao, pontilhado na passagem. Anulada: o cinza apagado.
static void moeda_corpo(float cx, float cy, float r, float ea, uint16_t corpo, bool zerado)
{
    int R = (int)(r + ea), aro = R < 12 ? 1 : R < 20 ? 2 : 3, Ri = R - aro;
    uint16_t L[4];
    rampa_de(C_LATAO, L);
    for (int dy = -R; dy <= R; dy++)
        for (int dx = -R; dx <= R; dx++) {
            int d2 = dx * dx + dy * dy;
            if (d2 > R * R + R) continue;                     // o mesmo disco de gfx_disco
            int x = (int)cx + dx, y = (int)cy + dy;
            float d = sqrtf((float)d2), nx = dx / (d + 1e-3f), ny = dy / (d + 1e-3f), l;
            if (zerado) { gfx_pixel(x, y, d > Ri + 0.5f ? C_FELTRO2 : corpo); continue; }
            if (d > Ri + 0.5f) {                              // o aro em relevo
                if (d > R - 0.6f) {                           // a quina de fora, serrilhada
                    l = luz_beira(nx, ny) * 0.9f - 0.15f;
                    if (R >= 14 && ((int)floorf(atan2f((float)dy, (float)dx) / 6.2832f * R * 2.2f + 1000) & 1)) l -= 0.75f;
                } else if (d < Ri + 1.5f && aro > 1) l = -luz_beira(nx, ny) * 0.85f;   // a quina de dentro
                else l = 0.40f + luz_beira(nx, ny) * 0.40f;   // o alto do aro
            } else {                                          // o campo
                float q = (dx + dy) / (Ri * 1.414f);         // -1 em cima a esquerda, 1 embaixo a direita
                l = 0.12f - 0.50f * q;
                float faixa = fabsf((dx + dy) / (float)Ri + 0.55f);   // o brilho largo, do lado da luz (miuda, nao: tira o numero da vista)
                if (faixa < 0.30f && Ri >= 15) l += 0.75f * (1 - faixa / 0.30f);
                if (d > Ri - 1.2f && nx + ny < 0.3f) l -= 0.6f;      // a sombra do aro no campo
                if (Ri >= 12 && fabsf(d - Ri * 0.80f) < 0.5f
                    && ((int)floorf(atan2f((float)dy, (float)dx) / 6.2832f * Ri * 2.6f + 1000) & 1) == 0)
                    l -= 0.85f;                               // o friso pontilhado
            }
            gfx_pixel(x, y, tom_rampa(L, l, x, y));
        }
}
// O numero cunhado na moeda: o sulco escuro e a beira clara embaixo a direita.
static void numero_cunhado(float cx, float cy, float r, const char *s, uint16_t tinta)
{
    numero_em(cx + 1, cy + 1, r, s, C_OURO, false);
    numero_em(cx, cy, r, s, tinta, false);
}

// Tudo ou Nada: moeda de ouro. Na mao, yin-yang de marfim e ebano (pode dar
// tudo, pode dar nada); caida, o lado que saiu: TUDO (2) marfim com brilhos
// dourados, NADA (1) ebano rachado.
static void tudo_ou_nada(float cx, float cy, float r, float ang, int valor, bool zerado)
{
    int R = (int)(r + (r < 12 ? 1 : r / 10)), Ri = R - (R < 14 ? 2 : 4);
    serrilha(cx, cy, R, zerado ? C_FELTRO2 : C_OURO, zerado ? C_FELTRO_ESC : C_LATAO_ESC);
    if (valor < 0) {                                   // yin-yang, girando com a moeda
        float ca = cosf(-ang), sa = sinf(-ang), h = Ri / 2.0f;
        for (int dy = -Ri; dy <= Ri; dy++)
            for (int dx = -Ri; dx <= Ri; dx++) {
                if (dx * dx + dy * dy > Ri * Ri) continue;
                float u = dx * ca - dy * sa, v = dx * sa + dy * ca;
                float dc = u * u + (v + h) * (v + h), db = u * u + (v - h) * (v - h);
                bool claro = dc <= h * h ? true : db <= h * h ? false : u < 0;
                float olho = h * 0.3f;
                if (u * u + (v + h) * (v + h) <= olho * olho) claro = false;
                if (u * u + (v - h) * (v - h) <= olho * olho) claro = true;
                gfx_pixel((int)cx + dx, (int)cy + dy, claro ? (zerado ? C_MARFIM_S : C_MARFIM)
                                                            : (zerado ? C_EBANO_B : C_EBANO));
            }
        return;
    }
    bool tudo = valor == 2;
    uint16_t face = zerado ? C_EBANO_B : tudo ? C_MARFIM : C_EBANO;
    gfx_disco((int)cx, (int)cy, Ri, face);
    if (!zerado && r >= 12) {
        // anel fino por dentro: dourado no TUDO, violeta no NADA
        for (int i = 0; i < 48; i++) {
            float a = i * 0.1309f;
            gfx_pixel((int)(cx + cosf(a) * (Ri - 3)), (int)(cy + sinf(a) * (Ri - 3)), tudo ? C_OURO : C_VIOLETA);
        }
        if (tudo)                                       // brilhos dourados
            for (int i = 0; i < 4; i++) {
                float a = ang + 0.6f + i * 1.5708f;
                int bx = (int)(cx + cosf(a) * Ri * 0.62f), by = (int)(cy + sinf(a) * Ri * 0.62f);
                gfx_rect(bx - 2, by, 5, 1, C_OURO);
                gfx_rect(bx, by - 2, 1, 5, C_OURO);
            }
        else {                                          // rachadura
            int e = esp_marca(r);
            gfx_linha_grossa((int)(cx + Ri * 0.15f), (int)(cy + Ri * 0.85f), (int)(cx + Ri * 0.35f), (int)(cy + Ri * 0.55f), e, C_EBANO_B);
            gfx_linha_grossa((int)(cx + Ri * 0.35f), (int)(cy + Ri * 0.55f), (int)(cx + Ri * 0.65f), (int)(cy + Ri * 0.62f), e, C_EBANO_B);
        }
    }
    char n[2] = { (char)('0' + valor), 0 };
    numero(cx, cy, r, n, zerado ? C_MARFIM_S : tudo ? C_REAL : C_MARFIM);
    if (zerado) risca(cx, cy, r);
}

// Ficha de Fogo: ficha de cassino laranja (lado 1) e brasa (lado 2), com
// marcas na borda. Na mao, o centro mostra a chama; jogada, o valor.
static void ficha_de_fogo(float cx, float cy, float r, float ea, float ang, int valor, int vista, bool zerado)
{
    int R = (int)(r + ea);
    float u = r / 9;                             // unidade do desenho
    uint16_t face = vista == 0 || valor == 1 ? C_FOGO : C_BRASA;
    uint16_t escuro = gfx_mistura(face, C_BARRA, 30), chama = C_AMARELO, miolo = gfx_mistura(C_AMARELO, C_FOGO, 45);
    gfx_disco((int)cx, (int)cy, R, gfx_mistura(face, C_BARRA, 25));
    gfx_disco((int)cx, (int)cy - 1, R - 1, face);
    // As listras da ficha sao seis linguas de fogo: a base larga na beira, a
    // ponta para dentro, o miolo mais quente. Giram com a ficha.
    float rin = R - 4.6f * u;
    for (int dy = -R; dy <= R; dy++)
        for (int dx = -R; dx <= R; dx++) {
            float rr = sqrtf((float)(dx * dx + dy * dy));
            if (rr > R - 1.2f || rr < rin - 1.3f) continue;
            if (rr < rin) { gfx_pixel((int)cx + dx, (int)cy + dy, chama); continue; }   // o anel que fecha o miolo
            float an = atan2f((float)dy, (float)dx) - ang;
            float f = fr(an / 6.2832f * 6) - 0.5f;                   // -0.5..0.5 dentro de cada setor
            float h = (R - 1.2f - rr) / (R - 1.2f - rin);            // 0 na beira, 1 na ponta
            float w = 0.22f * (1 - h * 0.9f) + 0.04f * sinf(h * 9 + an * 3) * (1 - h);
            if (fabsf(f) < w) gfx_pixel((int)cx + dx, (int)cy + dy, fabsf(f) < w * 0.45f && h < 0.7f ? miolo : chama);
            else if (fabsf(f) < w + 0.05f && rr > rin + 1) gfx_pixel((int)cx + dx, (int)cy + dy, escuro);
        }
    if (vista != 0) {
        char s2[4] = { (char)('0' + valor), 0 };
        numero(cx, cy, r, s2, C_MARFIM);
    } else {                                     // a chama
        int U = (int)(u + 0.5f);
        gfx_rect((int)cx, (int)(cy - 5 * u), U, U, C_AMARELO);
        gfx_rect((int)(cx - u), (int)(cy - 4 * u), 3 * U, 2 * U, C_AMARELO);
        gfx_rect((int)(cx - 2 * u), (int)(cy - 2 * u), 5 * U, 4 * U, C_AMARELO);
        gfx_rect((int)(cx - u), (int)(cy + 2 * u), 3 * U, U, C_AMARELO);
        gfx_rect((int)cx, (int)(cy - u), U, 2 * U, C_BRASA);
    }
    if (zerado) risca(cx, cy, r);
}

#define SO_CORPO (-1000)                 // valor que pede so o corpo, sem numero
// vista 0: parado na mao, mostra quantos lados tem.
// vista 1: rolando, mostra uma face qualquer.
// vista 2: pousado, mostra o valor final (e riscado se zerou).
// O Oculto ainda virado: a face mostra "?" no lugar do numero.
static bool face_escondida;
// O dado com a capa do Impermeavel: o Vidro com 1 nao aparece estilhacado.
static bool face_capa;
// A Ficha Coringa ainda sem numero: o curinga para cima (quem desenha avisa;
// na mao e no ar, sempre).
static bool face_curinga;
// O visor do Digital: -1 apagado (ainda fora da sequencia: so os tracos),
// de 0 a 1 acendendo (acabou de entrar), 1 aceso. Quem desenha avisa antes;
// volta a 1 depois de cada dado.
static float digital_q = 1;
// O Digital com pane (digital_com_bug): o visor mostra "BUG" em vez do numero
// (e do "+1" na mao). digital_mais: o que ele soma, na mao (o Remendo: +3).
// Quem desenha avisa antes; voltam a 0 e 1 depois de cada dado.
static int digital_bug, digital_mais = 1;

// O adesivo do lado que esta para cima: quem desenha o dado na mesa avisa
// antes (como o brilho de passagem), e a etiqueta vai na face, por baixo do
// numero. ad_face_aceso: o halo de quando ela acende (rolando, ao passar pelo
// lado; pousando nele; agindo no fim).
static int  ad_face;
static bool ad_face_aceso;

#include "adesivo_estilo.inc"           // exploracao: outros padroes do adesivo colado

// O vinil de cada adesivo nao e so a cor: tem uma textura discreta, sempre
// nas cores vizinhas da paleta e em poucos pontos, para o numero (que tem o
// contorno da cor do vinil) continuar lendo bem. (X, Y): o ponto em pixels a
// partir do meio da etiqueta, girando com o dado; de: os pixels ate a borda;
// r: o raio do dado; fase: o acaso deste dado (o que acende de tempos em
// tempos nao acende em todos juntos); mov: muda quando o dado anda ou gira (o
// Holografico).
static uint16_t ad_textura(int a, float X, float Y, float de, float r, float fase, float mov, uint16_t fundo)
{
    int ix = (int)floorf(X), iy = (int)floorf(Y);
    uint32_t h = hash2(ix + 64, iy + 64);
    float dist = sqrtf(X * X + Y * Y);
    switch (a) {
    case AD_CHUMBO: {                             // metal escovado: riscos finos na horizontal
        uint32_t q = hash2((int)floorf(X / 5) + 64, iy + 64) % 9;
        if (q == 0) return C_FERRO;
        if (q == 1 && (h & 3) == 0) return RGB(36, 32, 29);
        return fundo;
    }
    case AD_REFLEXIVO: {                          // o reflexo: uma faixa de luz e duas luzinhas que piscam
        float f = X + Y + r * 0.45f;
        if (f > 0 && f < 2) return C_BRANCO;
        if (f > 3.5f && f < 4.5f && (ix & 1)) return C_BRANCO;
        static const float L[2][3] = { { -0.42f, 0.30f, 0.0f }, { 0.36f, -0.34f, 2.4f } };
        for (int i = 0; i < 2; i++) {
            float lx = X - L[i][0] * r, ly = Y - L[i][1] * r, s = sinf(t_relogio * 1.7f + L[i][2] + fase * 6.3f);
            if (s < 0.2f) continue;
            float b = s > 0.75f ? 2.5f : 1.5f;     // no pico, a cruz cresce
            if ((fabsf(lx) < 0.5f && fabsf(ly) < b) || (fabsf(ly) < 0.5f && fabsf(lx) < b)) return C_BRANCO;
        }
        return fundo;
    }
    case AD_CONFETE: {                            // papeizinhos de cor, espalhados
        static const uint16_t K[6] = { RGB(246, 222, 132), RGB(168, 204, 230), RGB(208, 98, 108),
                                       RGB(130, 204, 112), RGB(206, 180, 218), RGB(252, 248, 236) };
        int cxl = (int)floorf(X / 5), cyl = (int)floorf(Y / 5);
        uint32_t q = hash2(cxl + 64, cyl + 64);
        if (q % 3) return fundo;
        int px = cxl * 5 + 1 + (int)(q >> 4) % 3, py = cyl * 5 + 1 + (int)(q >> 6) % 3;
        bool deitado = q >> 8 & 1;
        if ((ix == px || ix == px + deitado) && (iy == py || iy == py + !deitado)) return K[(q >> 9) % 6];
        return fundo;
    }
    case AD_ELETRONICO: {                         // o raio, apagado; de tempos em tempos, acende (duas piscadas)
        float c = r * 0.17f;
        int i = (int)floorf(X / c + 3.5f), j = (int)floorf(Y / c + 3.5f);
        if (i < 0 || i > 6 || j < 0 || j > 6 || ADESIVO[a].ic[j][i] != '#') return fundo;
        float p = fr(t_relogio / 4.5f + fase);
        if (p < 0.02f || (p > 0.035f && p < 0.065f)) return p < 0.02f ? C_VENTO : C_BRANCO;
        return (ix + iy) & 1 ? RGB(72, 150, 138) : fundo;
    }
    case AD_DOURADO: {                            // folha de ouro: o grao, e um brilho que passa de vez em quando
        float p = fr(t_relogio / 4 + fase) * 4, pos = -1.7f * r + p / 0.55f * 3.4f * r, f = X + Y - pos;
        if (p < 0.55f && fabsf(f) < 1) return C_BRANCO;
        if (p < 0.55f && fabsf(f) < 2.5f) return C_AMARELO;
        if (h % 11 == 0) return C_AMARELO;
        if (h % 13 == 1) return RGB(190, 156, 86);
        return fundo;
    }
    case AD_LOBO: {                               // tres arranhoes no canto
        for (int i = 0; i < 3; i++) {
            float ax = (0.12f + i * 0.15f) * r, ay = 0.05f * r, bx = ax + 0.24f * r, by = 0.6f * r;
            float vx = bx - ax, vy = by - ay, w = fmaxf(0, fminf(1, ((X - ax) * vx + (Y - ay) * vy) / (vx * vx + vy * vy)));
            float ex = X - ax - w * vx, ey = Y - ay - w * vy;
            if (ex * ex + ey * ey < (w > 0.15f && w < 0.85f ? 0.55f : 0.25f)) return RGB(118, 30, 38);
        }
        return fundo;
    }
    case AD_REMENDO: {                            // o pesponto em volta, e a trama do pano
        if (de >= 2 && de < 3) return (int)floorf(atan2f(Y, X) * r * 0.62f / 2) & 1 ? RGB(130, 204, 112) : fundo;
        if (de >= 4 && ((ix & 3) == 0 && (iy & 1) == 0)) return RGB(72, 150, 138);
        return fundo;
    }
    case AD_RASPADINHA: {                         // ranhuras curtas na diagonal, de onde ja rasparam
        int d1 = (int)floorf(X - Y + 200), d2 = (int)floorf((X + Y) / 3);
        if (d1 % 5 > 1) return fundo;
        uint32_t q = hash2(d1 / 5, d2 + 64);
        if (q % 3) return fundo;
        return d1 % 5 == 0 ? C_BRANCO : RGB(150, 112, 160);
    }
    case AD_FERMENTO: {                           // bolhinhas subindo devagar
        float yy = Y + t_relogio * 2.5f;
        int cxl = (int)floorf(X / 6), cyl = (int)floorf(yy / 6);
        uint32_t q = hash2(cxl + 64, cyl + 64);
        if (q % 3) return fundo;
        float bx = cxl * 6 + 2 + (q >> 4) % 3, by = cyl * 6 + 2 + (q >> 6) % 3, bd = (X - bx) * (X - bx) + (yy - by) * (yy - by);
        if (q >> 8 & 1) return bd > 0.8f && bd < 2.6f ? C_AMARELO : fundo;    // bolha de anel
        return bd < 0.5f ? C_AMARELO : fundo;
    }
    case AD_BIS:                                  // borda dupla
        return (de >= 1.5f && de < 2.5f) || (de >= 3.5f && de < 4.5f) ? C_REAL : fundo;
    case AD_MIRA: {                               // a luneta: um anel e quatro marcas
        bool anel = fabsf(dist - 0.5f * r) < 0.6f;
        bool marca = (fabsf(X) < 0.5f && fabsf(Y) > 0.36f * r && fabsf(Y) < 0.66f * r)
                  || (fabsf(Y) < 0.5f && fabsf(X) > 0.36f * r && fabsf(X) < 0.66f * r);
        return anel || marca ? RGB(118, 30, 38) : fundo;
    }
    case AD_AVESSO: {                             // o canto descolando, mostrando o avesso
        float f = X + Y - 0.58f * r;
        if (f > 1) return (ix + iy) & 1 ? C_MARFIM : RGB(204, 194, 172);
        if (f > 0) return RGB(96, 182, 198);
        return fundo;
    }
    case AD_GORJETA: {                            // o desenho de cedula: ondas finas que se cruzam
        float o = 1.4f * sinf(X * 0.5f);
        if (fr((Y + o + 100) / 6) < 0.17f && (ix % 3)) return RGB(96, 134, 196);
        if (fr((Y - o + 103) / 6) < 0.17f && (ix % 3) == 1) return RGB(96, 134, 196);
        return fundo;
    }
    case AD_SELO: {                               // a cera: manchas, e o brilho no alto
        float m = ruido(X / 3.5f + 7, Y / 3.5f);
        if (m > 0.6f) return RGB(150, 62, 80);
        if (m < -0.65f && (h & 1)) return RGB(66, 18, 24);
        return fundo;
    }
    case AD_FRAGIL: {                             // uma rachadura saindo do canto
        static const float P[6][2] = { { 0.70f, -0.70f }, { 0.32f, -0.30f }, { 0.40f, 0.02f }, { 0.12f, 0.30f },
                                       { 0.32f, -0.30f }, { 0.02f, -0.44f } };
        static const int8_t S[4][2] = { { 0, 1 }, { 1, 2 }, { 2, 3 }, { 4, 5 } };
        for (int i = 0; i < 4; i++) {
            float ax = P[S[i][0]][0] * r, ay = P[S[i][0]][1] * r, vx = P[S[i][1]][0] * r - ax, vy = P[S[i][1]][1] * r - ay;
            float w = fmaxf(0, fminf(1, ((X - ax) * vx + (Y - ay) * vy) / (vx * vx + vy * vy)));
            float ex = X - ax - w * vx, ey = Y - ay - w * vy;
            if (ex * ex + ey * ey < 0.3f) return C_MADEIRA_CLR;
        }
        return fundo;
    }
    case AD_ESTRELINHA: {                         // estrelinhas miudas, piscando cada uma no seu tempo
        int cxl = (int)floorf(X / 7), cyl = (int)floorf(Y / 7);
        uint32_t q = hash2(cxl + 64, cyl + 64);
        if (q % 3) return fundo;
        int px = cxl * 7 + 2 + (int)(q >> 4) % 3, py = cyl * 7 + 2 + (int)(q >> 6) % 3;
        bool pisca = sinf(t_relogio * 2.2f + (q >> 8) % 17) > 0.35f;
        if (ix == px && iy == py) return C_AMARELO;
        if (pisca && abs(ix - px) + abs(iy - py) == 1) return C_AMARELO;
        return fundo;
    }
    case AD_CORRETIVO: {                          // as passadas da fita, uma do lado da outra
        int b = (int)floorf((Y + 0.7f * sinf(X * 0.35f + floorf(Y / 4) * 2)) / 4);
        return b & 1 && (h % 5) ? C_MARFIM_D : fundo;
    }
    case AD_IMANTADO: {                           // as linhas de forca, em limalha
        float py = -1.0f * r, p1 = -0.32f * r, p2 = 0.32f * r;
        float phi = atan2f(Y - py, X - p1) - atan2f(Y - py, X - p2);
        if (fr(phi / 0.32f) < 0.16f && (h & 1)) return C_AZUL;
        return fundo;
    }
    case AD_POSTIT:                               // pautado
        return fr((Y + 100) / 5) < 0.2f ? RGB(228, 194, 106) : fundo;
    case AD_HOLOGRAFICO: {                        // faixas de cor que correm quando o dado anda ou gira
        static const uint16_t K[5] = { RGB(226, 164, 168), RGB(246, 222, 132), RGB(130, 204, 112),
                                       RGB(168, 204, 230), RGB(206, 180, 218) };
        float f = (X * 0.6f + Y) / r * 1.3f + mov;
        if (tri(f * 0.35f) < 0.45f) return fundo;              // so uma faixa de cada vez
        return (ix + iy) & 1 ? K[((int)floorf(f * 2.5f) % 5 + 5) % 5] : fundo;
    }
    case AD_PURPURINA: {                          // purpurina: pontinhos de brilho piscando
        if (h % 9) return fundo;
        static const uint16_t K[3] = { RGB(246, 222, 132), RGB(252, 248, 236), RGB(226, 164, 168) };
        return sinf(t_relogio * 3 + (h >> 4) % 29) > -0.2f ? K[(h >> 9) % 3] : RGB(208, 98, 108);
    }
    case AD_VELCRO:                               // os fios: o pelo miudo, mais escuro e mais claro
        if (h % 6 == 0) return RGB(14, 14, 12);
        if (h % 6 == 1 && (iy & 1)) return RGB(62, 56, 50);
        if (h % 29 == 2) return RGB(96, 88, 80);
        return fundo;
    case AD_RATOEIRA: {                           // o veio da tabua
        float w = tri(Y * 0.22f + 0.9f * ruido(X / 7 + 3, Y / 3));
        if (w > 0.86f) return C_MADEIRA;
        if (w < 0.1f && (ix & 1)) return C_BRONZE;
        return fundo;
    }
    case AD_FIGURINHA:                            // a moldura do cromo, e a retícula da impressao
        if (de >= 2 && de < 3) return C_BRANCO;
        if (de >= 4 && (ix % 3) == 0 && (iy % 3) == 0) return RGB(88, 152, 84);
        return fundo;
    case AD_PATINHO: {                            // a agua do lago, com ondinhas indo devagar
        float o = 1.1f * sinf(X * 0.42f + t_relogio * 1.4f);
        return fr((Y + o + 100) / 6) < 0.16f && (ix % 4) ? C_BRANCO : fundo;
    }
    case AD_ETIQUETA: {                           // o papel pardo: fibras curtas
        uint32_t q = hash2((int)floorf(X / 3) + 64, iy + 64) % 13;
        if (q == 0) return RGB(190, 156, 86);
        if (q == 1) return RGB(106, 86, 44);
        return fundo;
    }
    case AD_BILHETE: {                            // o picote do canhoto, e um po de ouro
        if (fabsf(X - 0.42f * r) < 0.6f && (iy & 1)) return C_REAL;
        if (h % 23 == 0) return RGB(150, 122, 62);
        return fundo;
    }
    case AD_NOTA_DEZ: {                           // a roseta de nota: a beira de ouro em ondinhas, e estrelinhas piscando
        float an = atan2f(Y, X), onda = de - 0.9f * (0.5f + 0.5f * sinf(an * 9));
        if (onda >= 1.0f && onda < 2.4f) return (ix + iy) & 1 ? C_AMARELO : C_OURO;
        int cxl = (int)floorf(X / 6), cyl = (int)floorf(Y / 6);
        uint32_t q = hash2(cxl + 64, cyl + 64);
        if (q % 4) return fundo;
        int px = cxl * 6 + 2 + (int)(q >> 4) % 3, py = cyl * 6 + 2 + (int)(q >> 6) % 3;
        if (ix == px && iy == py) return C_AMARELO;
        if (sinf(t_relogio * 2.6f + (q >> 8) % 19) > 0.55f && abs(ix - px) + abs(iy - py) == 1) return C_ROSA;
        return fundo;
    }
    case AD_CARBONO: {                            // a folha de copia: a letra que passou, linha por linha, e o brilho da cera
        float p = fr(t_relogio / 5 + fase) * 5, pos = -1.8f * r + p / 0.6f * 3.6f * r;
        if (p < 0.6f && fabsf(X - 0.5f * Y - pos) < 1.0f) return RGB(96, 134, 196);   // o brilho passando
        int linha = (int)floorf((Y + 100) / 5), dy = iy + 100 - linha * 5;
        int palavra = (int)floorf((X + 100 + linha * 7) / 6);
        if (hash2(palavra, linha) % 4 == 0 || ((int)floorf(X + 100 + linha * 7) % 6) == 5) return fundo;   // entre as palavras
        int sobe = (ix + linha) & 2 ? 1 : 0;      // a letra corrida: sobe e desce um pixel
        if (dy == 2 - sobe || (dy == 1 && (hash2(ix + 64, linha) % 7) == 0)) return C_AZUL;
        return fundo;
    }
    case AD_BOMBA: {                              // o papel da etiqueta: a moldura vermelha, as fibras e, de vez em quando, o pavio correndo
        if (de >= 1.6f && de < 2.6f) {
            float an = atan2f(Y, X) / 6.2832f + 0.5f, q = fr(t_relogio / 3.5f + fase) * 3.5f;   // o fogo da a volta em 1 s
            float d = fabsf(an - q);
            if (q < 1 && d < 0.035f) return (h & 1) ? C_AMARELO : C_FOGO;
            if (q < 1 && an < q && q - an < 0.14f) return (h & 1) ? C_EBANO_B : C_BRASA;   // o rastro queimado
            return C_VERMELHO;
        }
        uint32_t q = hash2((int)floorf(X / 3) + 64, iy + 64) % 15;
        if (q == 0) return RGB(166, 154, 132);
        if (q == 1) return C_BRANCO;
        return fundo;
    }
    case AD_IMPERMEAVEL: {                        // o plastico da capa, liso como a bolha: de tempos em tempos um
                                                  // reflexo passa na diagonal, de cima a esquerda para baixo
        float p = fr(t_relogio / 3.6f + fase);
        if (p > 0.4f) return fundo;
        float pos = (p / 0.4f * 2.6f - 1.3f) * r, d = (X + Y) * 0.7071f - pos;
        if (fabsf(d) < 0.8f || fabsf(d + 2.6f) < 0.45f) return C_BRANCO;   // o reflexo e o risco fino atras dele
        if (fabsf(d) < 1.6f && ((ix + iy) & 1)) return C_BRANCO;
        return fundo;
    }
    case AD_LENTICULAR: {                         // as lentes em listras finas; os aneis de baixo pulam quando o angulo muda
        if (((ix % 3) + 3) % 3 == 0) return RGB(102, 74, 138);
        float d = dist + (sinf(mov * 2.4f + fase * 6) > 0 ? 2.2f : 0.0f);
        if (fr(d / 5) < 0.28f) return (ix + iy) & 1 ? RGB(206, 180, 218) : fundo;
        return fundo;
    }
    case AD_NEON: {                               // o tubo de luz na parede escura, respirando: o brilho em volta cresce e
                                                  // encolhe, o tubo fica branco no pico; de vez em quando pisca e apaga
        float p = fr(t_relogio / 6 + fase), pulso = 0.5f + 0.5f * sinf(t_relogio * 4.2f + fase * 6.3f);
        bool apaga = (p > 0.02f && p < 0.035f) || (p > 0.05f && p < 0.06f);
        if (de >= 2.2f && de < 3.2f) {                       // o tubo: de vermelho apagado a branco
            if (apaga) return C_VINHO;
            if (pulso < 0.25f) return C_VINHO_CLR;
            return pulso > 0.65f && (ix + iy) & 1 ? C_BRANCO : C_ROSA;
        }
        float fora = de < 2.2f ? 2.2f - de : de - 3.2f, alcance = 1.0f + 3.8f * pulso;
        if (!apaga && fora < alcance && bayer(ix, iy) < (1 - fora / alcance) * (0.35f + 0.65f * pulso))
            return fora < 1.6f && pulso > 0.5f ? C_VINHO_CLR : C_VINHO;
        int linha = (int)floorf((Y + 100) / 4);
        if (fr((Y + 100) / 4) < 0.22f || fr((X + 100 + (linha & 1) * 3) / 6) < 0.15f) return C_EBANO;   // os tijolos
        return fundo;
    }
    case AD_INFECTADO: {                          // o germe: manchas roxas que incham e murcham, cada uma no seu tempo,
                                                  // e de vez em quando um esporo claro acende
        int cxl = (int)floorf(X / 6), cyl = (int)floorf(Y / 6);
        uint32_t q = hash2(cxl + 64, cyl + 64);
        if (q % 3 != 1) {
            float px = cxl * 6 + 2.0f + (int)(q >> 4) % 3, py = cyl * 6 + 2.0f + (int)(q >> 6) % 3;
            float dd = sqrtf((X - px) * (X - px) + (Y - py) * (Y - py));
            float rr = 0.8f + 1.0f * (0.5f + 0.5f * sinf(t_relogio * 2.4f + (q >> 8) % 13 + fase * 6.3f));
            if (dd < rr) return dd < rr - 0.9f ? RGB(102, 74, 138) : RGB(150, 112, 160);
        }
        if (h % 41 == 0 && sinf(t_relogio * 3.1f + (h >> 8) % 17) > 0.75f) return RGB(206, 180, 218);
        return fundo;
    }
    case AD_BARRO: {                              // o barro fresco: o grao, torroes escuros e o brilho molhado que passa
        uint32_t q = hash2((int)floorf(X / 2) + 64, (int)floorf(Y / 2) + 64) % 11;
        float p = fr(t_relogio / 4.6f + fase);
        if (p < 0.3f && fabsf(X - Y * 0.4f - (p / 0.3f * 2.4f - 1.2f) * r) < 0.7f) return RGB(204, 194, 172);
        if (q == 0) return RGB(120, 78, 50);
        if (q == 1) return RGB(190, 156, 86);
        if (q == 2 && (h & 1)) return RGB(78, 46, 30);
        return fundo;
    }
    case AD_SUJEIRA: {                            // a lama que o oponente jogou: manchas escuras e dois pingos escorrendo
        for (int c = 0; c < 2; c++) {
            float colx = (c ? 0.22f : -0.28f) * r, yy = -0.45f * r + fr(t_relogio / 2.6f + fase + c * 0.5f) * 0.95f * r;
            if (fabsf(X - colx) < 1.0f && Y < yy && Y > yy - 3.5f) return RGB(56, 32, 20);   // o pingo e o rastro
            if (fabsf(X - colx) < 1.6f && fabsf(Y - yy) < 1.2f) return RGB(56, 32, 20);
        }
        uint32_t q = hash2((int)floorf(X / 3) + 64, (int)floorf(Y / 3) + 64) % 7;
        if (q == 0) return RGB(78, 46, 30);
        if (q == 1 && (h & 1)) return RGB(156, 106, 64);
        return fundo;
    }
    case AD_CHICLETE: {                           // a goma rosa: uma bola enchendo e estourando, e os fios grudados
        float ciclo = fr(t_relogio / 2.4f + fase), rb = ciclo < 0.8f ? 0.18f * r + ciclo / 0.8f * 0.32f * r : 0;
        float bx = 0.12f * r, by = -0.1f * r, db = sqrtf((X - bx) * (X - bx) + (Y - by) * (Y - by));
        if (rb > 0 && db < rb) {                  // a bola: rosa clara, com o brilho em cima a esquerda
            float lx = X - (bx - rb * 0.4f), ly = Y - (by - rb * 0.4f);
            if (lx * lx + ly * ly < rb * rb * 0.08f) return C_BRANCO;
            return db > rb - 1.2f ? C_VINHO_CLR : C_ROSA;
        }
        if (ciclo >= 0.8f && ciclo < 0.9f && (h % 3) == 0 && db < 0.5f * r) return C_VINHO_CLR;   // estourou: os pedacos
        for (int c = 0; c < 3; c++) {             // os fios esticados, de cima a baixo, ondulando
            float fx = (-0.5f + c * 0.42f) * r + sinf(Y * 0.4f + t_relogio * 2 + c * 2) * 1.2f;
            if (fabsf(X - fx) < 0.6f && (c != 1 || Y > 0.2f * r)) return C_VINHO_CLR;
        }
        uint32_t q = hash2((int)floorf(X / 2) + 32, (int)floorf(Y / 2) + 32) % 9;
        return q == 0 ? C_VINHO_CLR : fundo;
    }
    case AD_CARIMBO: {                            // a folha de ouro carimbada: a moldura de tinta rente a beira, falhada
                                                  // como de carimbo, uns respingos de tinta e o brilho do ouro passando
        uint32_t qa = hash2((int)floorf(atan2f(Y, X) * 7) + 64, 3);
        if (de >= 1.0f && de < 2.3f && qa % 5 && (h % 7)) return RGB(118, 30, 38);
        if (de >= 2.3f && de < 3.0f && qa % 3 == 0) return RGB(150, 62, 80);
        if (h % 41 == 0) return RGB(150, 62, 80);
        float pp = fr(t_relogio / 5 + fase) * 5, pos = -1.7f * r + pp / 0.6f * 3.4f * r, f = X + Y - pos;
        if (pp < 0.6f && fabsf(f) < 1) return C_AMARELO;
        if (h % 17 == 0) return RGB(228, 194, 106);
        if (h % 19 == 1) return RGB(150, 122, 62);
        return fundo;
    }
    case AD_DUPLA: {                              // as duas faces: a metade de baixo, na diagonal, num preto mais claro,
                                                  // e nas quinas opostas as duas setas de virar, girando
        if (X + Y > 0.15f * r * sinf(t_relogio * 1.3f + fase * 6.3f)) {
            if ((ix + iy) % 5 == 0 && (h & 1)) return C_EBANO;
            fundo = C_EBANO_B;
        }
        for (int c = 0; c < 2; c++) {
            float cx2 = (c ? 0.5f : -0.5f) * r, cy2 = (c ? -0.5f : 0.5f) * r, dx = X - cx2, dy = Y - cy2;
            float d2 = sqrtf(dx * dx + dy * dy), a2 = atan2f(dy, dx) - t_relogio * 2.2f * (c ? 1 : -1) + c * 3.1416f;
            a2 -= 6.2832f * floorf(a2 / 6.2832f);
            if (fabsf(d2 - 0.17f * r) < 0.6f && a2 < 4.4f) return a2 > 3.7f ? C_BRANCO : C_MARFIM_S;   // a seta: o arco e a ponta
        }
        return fundo;
    }
    case AD_CASCA: {                              // o escorregao: riscos de velocidade correndo na diagonal, e de vez em
                                                  // quando uma gota de casca amarela passando
        float u = X * 0.95f + Y * 0.31f, w = -X * 0.31f + Y * 0.95f;
        for (int c = 0; c < 3; c++) {
            float faixa = (-0.42f + c * 0.42f) * r;
            if (fabsf(w - faixa) > 0.8f) continue;
            float fz = fr((u + t_relogio * (13 + c * 3) + c * 7 + fase * 31) / (11 + c * 2));
            if (fz < 0.3f) return fz < 0.08f ? C_BRANCO : RGB(96, 182, 198);
        }
        float pq = fr(t_relogio / 3.1f + fase), gx = -r + pq * 2.4f * r, gy = 0.55f * r - pq * 0.3f * r;
        if (pq < 0.5f && fabsf(X - gx) < 1.3f && fabsf(Y - gy) < 0.8f) return C_AMARELO;
        return fundo;
    }
    case AD_MASSINHA: {                           // massinha misturada: tres veios de cor na diagonal, ondulando e se
                                                  // amassando devagar (cada um com o tom escuro por baixo)
        float u = (X + Y) * 0.7071f, w = (X - Y) * 0.7071f;
        for (int c = 0; c < 3; c++) {
            float off = (-0.4f + c * 0.4f) * r;
            float vv = off + sinf(w * 0.3f + t_relogio * 0.8f + c * 2.1f + fase * 6.3f) * 0.11f * r
                     + sinf(w * 0.09f - t_relogio * 0.45f + c * 1.3f) * 0.07f * r;
            float dd = u - vv, larg = 1.1f + 0.6f * sinf(w * 0.2f + c + t_relogio * 0.6f);
            if (fabsf(dd) < larg) return MASSA[c][0];
            if (dd > 0 && dd < larg + 1.0f && ((ix + iy) & 1)) return MASSA[c][1];
        }
        return fundo;
    }
    default: return fundo;
    }
}

// O vinil pintado ponto a ponto, com a textura: o poligono (ou o disco, n ==
// 0, com o mesmo contorno de gfx_disco) com o meio em (cx, cy).
static void ad_vinil(const float *vx, const float *vy, int n, int rr, int a, uint16_t fundo,
                     float cx, float cy, float ang, float r)
{
    float ca = cosf(-ang), sa = sinf(-ang);
    float nxs[12], nys[12], hs[12];               // as normais dos lados e a distancia do meio a cada um
    for (int i = 0; i < n; i++) {
        int j = (i + 1) % n;
        float ex = vx[j] - vx[i], ey = vy[j] - vy[i], l = sqrtf(ex * ex + ey * ey);
        nxs[i] = ey / l; nys[i] = -ex / l;
        hs[i] = (vx[i] - cx) * nxs[i] + (vy[i] - cy) * nys[i];
        if (hs[i] < 0) { nxs[i] = -nxs[i]; nys[i] = -nys[i]; hs[i] = -hs[i]; }
    }
    float fase = (hash2((int)cx >> 4, (int)cy >> 4) & 255) / 256.0f;
    float mov = ang * 0.8f + (cx + cy) * 0.02f;
    int y0, y1;
    if (n) {
        float ymin = vy[0], ymax = vy[0];
        for (int i = 1; i < n; i++) { if (vy[i] < ymin) ymin = vy[i]; if (vy[i] > ymax) ymax = vy[i]; }
        y0 = (int)ceilf(ymin); y1 = (int)floorf(ymax);
    } else {
        y0 = (int)cy - rr; y1 = (int)cy + rr;
    }
    for (int y = y0; y <= y1; y++) {
        float xs[16];
        int nx = 0;
        if (n) {
            for (int i = 0; i < n && nx < 16; i++) {
                int j = (i + 1) % n;
                float ya = vy[i], yb = vy[j];
                if ((ya <= y && yb > y) || (yb <= y && ya > y))
                    xs[nx++] = vx[i] + (y - ya) / (yb - ya) * (vx[j] - vx[i]);
            }
            for (int p = 1; p < nx; p++)
                for (int b = p; b > 0 && xs[b] < xs[b - 1]; b--) { float q = xs[b]; xs[b] = xs[b - 1]; xs[b - 1] = q; }
        } else {
            int dy = y - (int)cy, w = 0;
            while ((w + 1) * (w + 1) + dy * dy <= rr * rr + rr) w++;
            xs[0] = (float)((int)cx - w); xs[1] = (float)((int)cx + w); nx = 2;
        }
        for (int k = 0; k + 1 < nx; k += 2)
            for (int x = (int)ceilf(xs[k]); x <= (int)floorf(xs[k + 1]); x++) {
                float dx = x - cx, dy = y - cy, de = 1e9f;
                if (n) for (int i = 0; i < n; i++) de = fminf(de, hs[i] - dx * nxs[i] - dy * nys[i]);
                else de = rr - sqrtf(dx * dx + dy * dy);
                float X = dx * ca - dy * sa, Y = dx * sa + dy * ca;
                uint16_t c = 0;
                if (ad_estilo == ADE_MATERIAL && ad_redesenhado(a)) c = ad_textura_nova(a, X, Y, de, r, fase, fundo);
                if (!c) c = ad_estilo == ADE_MATERIAL && ad_redesenhado(a) ? fundo : ad_textura(a, X, Y, de, r, fase, mov, fundo);
                gfx_pixel(x, y, ad_acaba(a, x, y, X, Y, r, fase, c));
            }
    }
}

#include "adesivo_novo.inc"             // exploracao: o adesivo no recorte com a forma e o material dele

// A etiqueta: o vinil na forma do dado, com borda branca, e o adesivo da loja
// em miniatura no canto. Anulado, apagada como o dado.
static void ad_etiqueta(float cx, float cy, float r, int lados, float ang, int a, bool aceso, bool zerado)
{
    const adesivo_t *d = &ADESIVO[a];
    bool vidro = d->fundo == AD_SEM_FUNDO;
    uint16_t fundo = vidro ? 0 : ad_fundo_estilo(a), borda = vidro ? d->luz : C_BRANCO, halo = d->luz;
    if (ad_estilo == ADE_RECORTE && lados != 2) {    // exploracao: o simbolo recortado no meio da face
        ad_recorte(cx, cy + (lados == 4 ? r * 0.12f : 0), r, a, aceso && !zerado, zerado);
        return;
    }
    if (ad_estilo == ADE_RECREL && lados != 2) {     // exploracao: o recorte em relevo, o numero por cima
        ad_recrel(cx, cy + (lados == 4 ? r * 0.12f : 0), r, a, aceso && !zerado, zerado);
        return;
    }
    if (ad_estilo == ADE_NOVO) {                     // exploracao: o adesivo novo, o numero por cima
        ad_novo(cx, cy + (lados == 4 ? r * 0.12f : 0), r, a, aceso && !zerado, zerado, ang, lados);
        return;
    }
    bool novo = ad_estilo != ADE_ATUAL;            // os estilos novos: sem a miniatura, e a ponta levanta
    if (zerado) {
        fundo = gfx_mistura(fundo, C_FELTRO2, 60);
        borda = gfx_mistura(borda, C_FELTRO2, 60);
        aceso = false;
    }
    float k = lados == 4 ? 0.6f : lados == 6 ? 0.7f : 0.62f, oy = lados == 4 ? r * 0.1f : 0;
    float vx[12], vy[12];
    int n;
    bool textura = !zerado && r >= 10;            // anulada ou miuda, so a cor
    if (lados == 2) {
        int rr = (int)(r * 0.66f);
        if (aceso) gfx_disco((int)cx, (int)cy, rr + 3, halo);
        if (vidro) {
            for (int q = 0; q < 24; q++) {
                float t = q * 0.2618f;
                gfx_pixel((int)(cx + cosf(t) * rr), (int)(cy + sinf(t) * rr), borda);
            }
        } else {
            gfx_disco((int)cx + 1, (int)cy + 1, rr + 1, gfx_mistura(fundo, C_BARRA, 45));
            gfx_disco((int)cx, (int)cy, rr + 1, borda);
            if (textura) ad_vinil(NULL, NULL, 0, rr, a, fundo, cx, cy, ang, r);
            else gfx_disco((int)cx, (int)cy, rr, fundo);
        }
    } else if (vidro) {                          // so o contorno de vidro, e um risco de brilho
        for (int q = 0; q <= (aceso ? 2 : 0); q += 2) {
            n = forma(lados, cx, cy + oy, r * (k + q * 0.07f), ang, vx, vy);
            for (int i = 0; i < n; i++)
                gfx_linha((int)vx[i], (int)vy[i], (int)vx[(i + 1) % n], (int)vy[(i + 1) % n], q ? C_BRANCO : borda);
        }
        gfx_linha((int)(cx - r * 0.38f), (int)(cy - r * 0.05f), (int)(cx - r * 0.05f), (int)(cy - r * 0.38f), borda);
    } else if (ad_estilo == ADE_MOLDURA) {        // exploracao: a borda da familia, e a textura de hoje dentro
        float vo[12], wo[12];
        int no = forma(lados, cx + 1, cy + oy + 1, r * (k + 0.16f), ang, vo, wo);
        poligono(vo, wo, no, C_SOMBRA);
        no = forma(lados, cx, cy + oy, r * (k + 0.16f), ang, vo, wo);
        n = forma(lados, cx, cy + oy, r * k, ang, vx, vy);
        int fam = zerado ? AF_SUJO : AD_FAMILIA[a];
        for (int yy = (int)(cy - r); yy <= (int)(cy + r); yy++)
            for (int xx = (int)(cx - r); xx <= (int)(cx + r); xx++) {
                if (!dentro_poli(xx + 0.5f, yy + 0.5f, vo, wo, no) || dentro_poli(xx + 0.5f, yy + 0.5f, vx, vy, n)) continue;
                float de = 1e9f;                       // os pixels ate a beira de dentro
                for (int i = 0; i < n; i++) {
                    int j = (i + 1) % n;
                    float ex = vx[j] - vx[i], ey = vy[j] - vy[i], l = sqrtf(ex * ex + ey * ey);
                    float dd = fabsf((xx + 0.5f - vx[i]) * ey - (yy + 0.5f - vy[i]) * ex) / l;
                    de = fminf(de, dd);
                }
                if (zerado) gfx_pixel(xx, yy, borda);
                else ad_moldura_px(fam, xx, yy, cx, cy + oy, de, d->luz);
            }
        if (textura) ad_vinil(vx, vy, n, 0, a, fundo, cx, cy + oy, ang, r);
        else poligono(vx, vy, n, fundo);
        if (aceso) ad_ponta(cx, cy + oy, r * (k + 0.16f) / 0.62f * 0.62f, 1, d->luz);
        return;
    } else if (ad_estilo == ADE_RELEVO2) {        // exploracao: o relevo grande
        n = forma(lados, cx + 1, cy + oy + 1, r * (k + 0.06f), ang, vx, vy); poligono(vx, vy, n, gfx_mistura(fundo, C_BARRA, 45));
        n = forma(lados, cx, cy + oy, r * (k + 0.08f), ang, vx, vy); poligono(vx, vy, n, borda);
        n = forma(lados, cx, cy + oy, r * k, ang, vx, vy);
        ad_relevo2(cx, cy + oy, r, a, aceso, zerado, vx, vy, n);
        return;
    } else if (ad_estilo == ADE_RELEVO) {         // exploracao: o vinil liso e o simbolo em relevo
        n = forma(lados, cx + 1, cy + oy + 1, r * (k + 0.06f), ang, vx, vy); poligono(vx, vy, n, gfx_mistura(fundo, C_BARRA, 45));
        n = forma(lados, cx, cy + oy, r * (k + 0.08f), ang, vx, vy); poligono(vx, vy, n, borda);
        n = forma(lados, cx, cy + oy, r * k, ang, vx, vy);
        ad_relevo(cx, cy + oy, r, a, aceso, zerado, vx, vy, n);
        return;
    } else {
        if (aceso && !novo) { n = forma(lados, cx, cy + oy, r * (k + 0.2f), ang, vx, vy); poligono(vx, vy, n, halo); }
        if (aceso && novo) { n = forma(lados, cx, cy + oy, r * (k + 0.13f), ang, vx, vy); poligono(vx, vy, n, halo); }
        n = forma(lados, cx + 1, cy + oy + 1, r * (k + 0.06f), ang, vx, vy); poligono(vx, vy, n, gfx_mistura(fundo, C_BARRA, 45));
        n = forma(lados, cx, cy + oy, r * (k + 0.08f), ang, vx, vy); poligono(vx, vy, n, borda);
        n = forma(lados, cx, cy + oy, r * k, ang, vx, vy);
        if (textura) ad_vinil(vx, vy, n, 0, a, fundo, cx, cy + oy, ang, r);
        else poligono(vx, vy, n, fundo);
        if (aceso && novo) ad_ponta(cx, cy + oy, r * (k + 0.08f), 1, d->luz);
    }
    if (r < 12 || novo) return;
    // O adesivo da loja em miniatura, no canto da face: diz qual e.
    int x = (int)(cx - r * 0.88f), y = (int)(cy - r * 0.88f);
    if (lados == 4) { x = (int)cx - 5; y = (int)(cy - r * 0.98f); }
    uint16_t f2 = vidro ? C_FELTRO_ESC : d->fundo;
    if (zerado) f2 = gfx_mistura(f2, C_FELTRO2, 60);
    gfx_rect(x + 1, y + 2, 11, 11, C_SOMBRA);
    ad_caixa(x, y, 11, 11, zerado ? C_FELTRO2 : C_BRANCO);
    ad_caixa(x + 1, y + 1, 9, 9, f2);
    if (a == AD_DUPLA) gfx_rect(x + 5, y + 1, 5, 9, zerado ? gfx_mistura(C_MARFIM, C_FELTRO2, 60) : C_MARFIM);   // as duas cores
    ad_icone(x + 2, y + 2, a, 1, zerado ? gfx_mistura(d->tinta, C_FELTRO2, 60) : d->tinta);
}

// A Furia na mao: o bonus guardado num selo no alto, a direita (vermelho se
// ja ficou negativo). A Meia na Lareira tambem: o que ela guardou, em ouro.
static void furia_selo(float cx, float cy, float r, int b, bool ouro)
{
    char t[8];
    snprintf(t, sizeof t, "%+d", b);
    int w = gfx_largura(t, GFX_MIUDO) + 5, h = 9, x = (int)(cx + r * 0.40f), y = (int)(cy - r * 1.05f);
    gfx_rect(x + 1, y + 2, w, h, C_SOMBRA);
    gfx_rect(x, y, w, h, ouro ? C_OURO : b > 0 ? C_FOGO : C_VINHO_CLR);
    gfx_rect(x + 1, y + 1, w - 2, h - 2, C_BARRA);
    gfx_texto(x + 3, y - 2, t, ouro ? C_OURO : b > 0 ? C_AMARELO : C_VINHO_CLR, GFX_MIUDO, false);
}

// Um desenho de pontos (como sprite_em) em escala esc: cada ponto um bloco,
// e o contorno escuro de 1 pixel em volta.
static void sprite_esc(int cx, int cy, const char *const *l, int h, int esc, uint16_t c1, uint16_t c2, uint16_t c3)
{
    int w = (int)strlen(l[0]), x0 = cx - w * esc / 2, y0 = cy - h * esc / 2;
    for (int j = 0; j < h; j++)
        for (int i = 0; i < w; i++)
            if (l[j][i] != '.') gfx_rect(x0 + i * esc - 1, y0 + j * esc - 1, esc + 2, esc + 2, C_BARRA);
    for (int j = 0; j < h; j++)
        for (int i = 0; i < w; i++) {
            char c = l[j][i];
            if (c != '.') gfx_rect(x0 + i * esc, y0 + j * esc, esc, esc, c == '+' ? c2 : c == 'o' ? c3 : c1);
        }
}
// O curinga da Ficha Coringa: o chapeu de bobo da corte, tres pontas com os
// guizos de ouro, as de fora vermelhas e a do meio de marfim.
static const char *const CHAPEU_CURINGA[] = { "+....+....+", "#....o....#", "##..ooo..##", ".##.ooo.##.",
                                              ".###ooo###.", "..##ooo##..", "..#ooooo#..", ".+++++++++.",
                                              ".+o+o+o+o+." };
static void curinga_face(float cx, float cy, float r, bool zerado)
{
    int esc = r >= 15 ? (int)(r / 9) : 1;
    if (esc < 1) esc = 1;
    if (zerado) sprite_esc((int)cx, (int)cy, CHAPEU_CURINGA, 9, esc, C_EBANO_B, C_CINZA, C_MARFIM_S);
    else sprite_esc((int)cx, (int)cy, CHAPEU_CURINGA, 9, esc, C_VERMELHO, C_OURO, C_MARFIM);
}

// O visor do Digital: algarismos de sete segmentos (a, b, c, d, e, f, g nos
// bits 0 a 6; 10 e o traco), os acesos em lima sobre o cristal escuro e os
// apagados quase sumindo.
static const uint8_t SEG7[11] = { 0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F, 0x40 };
static void seg7(int x, int y, int e, int k, int hl, uint8_t m, uint16_t aceso, uint16_t apagado)
{
    int w = 2 * e + hl, gy = e + k;
    const int S[7][4] = { { x + e, y, hl, e }, { x + w - e, y + e, e, k }, { x + w - e, y + gy + e, e, k },
                          { x + e, y + 2 * gy, hl, e }, { x, y + gy + e, e, k }, { x, y + e, e, k }, { x + e, y + gy, hl, e } };
    for (int i = 0; i < 7; i++)
        if ((m >> i & 1) || apagado) gfx_rect(S[i][0], S[i][1], S[i][2], S[i][3], (m >> i & 1) ? aceso : apagado);
}
// O que o visor mostra: o numero (v), "+1" (na mao: o que ele faz; mais: o
// quanto) ou os tracos (q < 0: ainda fora da sequencia). q de 0 a 1:
// acendendo - os segmentos piscam ao acaso, acendem todos ("88") e entao o
// numero, num clarao. zerado: anulado, o numero apagado. bug: a pane - na mao
// e depois de acender, "BUG" em vermelho (tres letras, menores), que falha de vez em quando.
static void visor_digital(float cx, float cy, float r, int v, bool mais_um, float q, bool zerado, bool bug, int mais)
{
    int e = r >= 24 ? (int)(r / 12) : r >= 14 ? 2 : 1, k = (int)(r * 0.19f), hl = (int)(r * 0.24f);
    if (k < 1) k = 1;
    if (hl < 2) hl = 2;
    int w = 2 * e + hl, h = 3 * e + 2 * k, gap = e + 1;
    uint16_t apagado = RGB(36, 32, 29), aceso = zerado ? C_EBANO_B : C_LASER;
    uint8_t m[3] = { SEG7[10], SEG7[10], 0 };    // os tracos
    int n = 2;
    bool bug_agora = bug && (mais_um || q >= 0.50f);
    if (bug_agora) {                             // "bUG": o b, o U e o G em sete segmentos
        static const uint8_t BUG[3] = { 0x7C, 0x3E, 0x3D };
        memcpy(m, BUG, 3);
        n = 3;
        int cabe = (int)(r * 1.12f);             // o vidro do visor: tres letras mais estreitas
        hl = hl * 3 / 5 > 1 ? hl * 3 / 5 : 1;
        gap = e;
        while (3 * (2 * e + hl) + 2 * gap > cabe && (hl > 1 || e > 1)) {
            if (hl > 1) hl--; else { e--; gap = e; }
        }
        w = 2 * e + hl;
        h = 3 * e + 2 * k;
        aceso = zerado ? C_EBANO_B : q >= 0.50f && q < 0.62f ? C_BRANCO : RGB(255, 74, 58);
        apagado = 0;                             // (sem os segmentos apagados: as letras miudas se leem melhor)
    } else if (mais_um) { m[0] = 0; m[1] = SEG7[mais >= 0 && mais <= 9 ? mais : 1]; }
    else if (q >= 0) {
        int vv = v < 0 ? 0 : v > 99 ? 99 : v;
        if (vv < 10) { n = 1; m[0] = SEG7[vv]; }
        else { m[0] = SEG7[vv / 10]; m[1] = SEG7[vv % 10]; }
    }
    if (q >= 0 && q < 0.30f) {                   // ligando: pisca ao acaso
        uint32_t hs = hash2((int)(t_relogio * 24), (int)cx);
        m[0] = (uint8_t)(hs & 0x7F); m[1] = (uint8_t)(hs >> 7 & 0x7F); n = 2;
        aceso = C_VERDE;
    } else if (q >= 0.30f && q < 0.50f) { m[0] = m[1] = 0x7F; n = 2; aceso = C_LASER; }   // "88"
    else if (q >= 0.50f && q < 0.62f) aceso = C_BRANCO;                   // o clarao do numero
    if (q < 0 && (int)(t_relogio * 3) % 2) aceso = C_VERDE;              // os tracos piscando devagar
    if (bug_agora && !zerado && (q >= 0.62f || mais_um)) {                // a pane: de vez em quando uma letra falha
        uint32_t hs = hash2((int)(t_relogio * 9), (int)cx * 7 + (int)cy);
        if (hs % 13 == 0) m[hs >> 8 & 1 ? 2 : 0] = (uint8_t)(hs >> 12 & 0x7F);
    }
    int x0 = (int)cx - (n * w + (n - 1) * gap) / 2, y0 = (int)cy - h / 2 - 1;
    for (int i = 0; i < n; i++) seg7(x0 + i * (w + gap), y0, e, k, hl, m[i], aceso, apagado);
    if (mais_um && !bug_agora) {                 // o "+" no lugar do primeiro algarismo
        int px = x0 + w / 2, py = y0 + h / 2;
        gfx_rect(px - hl / 2 - e + 1, py - e / 2, hl + 2 * e - 2, e, aceso);
        gfx_rect(px - e / 2, py - hl / 2 - e + 1, e, hl + 2 * e - 2, aceso);
    }
}
// O dado esta numa partida (o Relogio mostra a rodada; fora dela, gira).
static bool na_partida(void)
{
    return rodada >= 1 && (fase == F_ORDEM || fase == F_APOSTA || fase == F_ROLANDO || fase == F_ARRUMA || fase == F_RESULTADO
                           || fase == F_JOGA || fase == F_VEREDITO || fase == F_EFEITOS || fase == F_PREMIO || fase == F_LOJA);
}

static bool px_sem_sombra;               // o modo Pixel faz a sombra (pontilhada) por fora
static void desenha_dado_base(float cx, float cy, float r, int tipo, int dono,
                              float ang, int valor, int vista, bool zerado)
{
    brilho_desta = brilho_passa;                  // o brilho de passagem e so deste dado
    brilho_passa = -1;
    bool caixa = caixa_fechada && tipo == D_PRESENTE;
    caixa_fechada = false;
    bool curinga = tipo == D_FICHA_CORINGA && (face_curinga || vista < 2);   // na mao e no ar, sempre o curinga
    face_curinga = false;
    float dq = digital_q;
    digital_q = 1;
    bool dbug = digital_bug;
    int dmais = digital_mais;
    digital_bug = 0;
    digital_mais = 1;
    if (tipo == D_RELOGIO)                        // as horas do mostrador: as que tirou; na mao, as da rodada
        relogio_desta = vista == 2 && valor >= 1 && valor != SO_CORPO ? valor
                      : na_partida() ? relogio_valor() : 1 + (int)(t_relogio * 1.2f) % 12;
    int adf = vista && valor != SO_CORPO && !face_escondida && !curinga && tipo != D_DIGITAL ? ad_face : 0;   // a etiqueta e so deste dado
    bool adf_aceso = ad_face_aceso;
    ad_face = 0;
    ad_face_aceso = false;
    an_fx_t fx = an_fx;                           // o que se anima no adesivo: so deste dado
    an_fx_zera();
    int lados = TIPO[tipo].lados;
    if (tipo == D_SORTE_REVES && sr_lado == 2) lados = SR_REVES;   // o Reves e um d4
    if (tipo == D_MATRIOSKA && boneca_lados) lados = boneca_lados;  // uma boneca de dentro
    const visual_t *vi = &VISUAL[tipo];
    // Os dados comuns no material de quem joga com eles; os especiais (e a
    // moeda) tem um desenho so, sobre o marfim, para os dois lados.
    bool comum = TIPO[tipo].efeito == EF_NADA && lados != 2 && tipo != D_MISTERIOSO;
    const material_t *mt = &MATERIAL[comum ? material_j[dono & 1] : MAT_MARFIM];
    mat_desta = comum && !zerado ? material_j[dono & 1] : -1;
    acab_desta = !zerado ? acab_de(tipo, dono) : -1;
    valor_desta = vista == 2 && valor >= 1 && valor != SO_CORPO ? valor : 0;
    corpo_desta = tipo == D_PANETONE || tipo == D_BONECO || tipo == D_AGNUS || tipo == D_GELATINA || cosmico(tipo) ? tipo : 0;
    corpo_apagado = zerado;
    uint16_t corpo = mt->tons[2];
    uint16_t tinta = mt->tinta;
    uint16_t aro = aro_de(tipo);
    if (vi->tom) corpo = cor_de_dado(gfx_mistura(corpo, vi->tom, vi->pct));
    if (tipo == D_CAMALEAO && camaleao_de > 0 && camaleao_de < D_N && VISUAL[camaleao_de].tom)   // a cor de quem ele copia
        corpo = cor_de_dado(gfx_mistura(corpo, VISUAL[camaleao_de].tom, 55));
    if (tipo == D_D2) {                           // a moeda de latao (moeda_corpo), com o numero cunhado em pardo
        corpo = C_LATAO;
        tinta = RGB(56, 32, 20);
    }
    if (tipo == D_VIUVA) {                        // preta, com a tinta clara
        corpo = RGB(62, 56, 50);
        tinta = C_MARFIM;
    }
    if (tipo == D_MISTERIOSO) {                   // todo preto, a tinta de marfim
        corpo = RGB(24, 22, 22);
        tinta = C_MARFIM;
    }
    if (tipo == D_OCULTO) {                       // cinza-carvao: quase o preto do Misterioso
        corpo = RGB(50, 50, 52);
        tinta = C_MARFIM;
    }
    if (tipo == D_VICIADO) tinta = C_BRANCO;     // pontos brancos no acrilico de cassino
    if (tipo == D_GATUNO || tipo == D_RENA) tinta = C_MARFIM;   // a listra escura e o pelo pedem os pontos claros
    if (tipo == D_PIRATA || tipo == D_TRENO || tipo == D_BERSERKER || tipo == D_LASER || tipo == D_VAMPIRO) tinta = C_MARFIM;   // o conves, a pele e a laca escuros pedem o numero claro
    if (tipo == D_ASSOMBRACAO) { corpo = RGB(112, 90, 140); tinta = C_MARFIM; }   // o lilas que assombra
    if (tipo == D_TSUNAMI) { corpo = RGB(44, 78, 136); tinta = C_MARFIM; }       // a agua funda
    if (tipo == D_BALAO) tinta = C_MARFIM;       // o numero claro, impresso no latex
    if (tipo == D_ESTILINGUE) tinta = C_MARFIM;  // os pontos claros no couro
    if (tipo == D_TRONO) tinta = C_MARFIM;       // o veludo do trono pede o numero claro
    if (tipo == D_CAVALO || tipo == D_FERREIRO) tinta = C_MARFIM;   // a tabua marrom e o chumbo pedem o numero claro
    if (tipo == D_ESTRELA) { corpo = RGB(26, 34, 62); tinta = C_MARFIM; }   // a Estrela de Belem no grupo Noite: o azul-noite
    if (tipo == D_MALDITO) { corpo = RGB(54, 36, 74); tinta = C_MARFIM; }   // Agouro: a noite carregada
    if (tipo == D_MATRIOSKA) tinta = C_MARFIM;   // o numero claro na laca vermelha
    if (tipo == D_INVEJOSO) tinta = C_MARFIM;    // o numero claro na pupila escura
    // O numero claro, contornado, sobre a gravata e o terno. O contorno so
    // cabe de r 12 para cima; menor que isso fica o numero escuro de antes,
    // que se le na camisa clara.
    if (tipo == D_AGIOTA && r >= 12) tinta = C_MARFIM;
    if (tipo == D_EGOISTA) tinta = C_MARFIM;     // o veludo roxo pede o numero claro
    if (tipo == D_SACRIFICIO || tipo == D_FICHA_CORINGA) tinta = C_MARFIM;   // o corpo vinho (e o roxo da ficha) pede a tinta clara
    if (cosmico(tipo)) {                          // o ciclo cosmico: o ceu da noite (o Buraco, o breu; a Galaxia, roxo)
        corpo = tipo == D_GALAXIA ? RGB(54, 36, 74) : tipo == D_BURACO ? RGB(14, 14, 12) : RGB(26, 34, 62);
        tinta = tipo == D_ASTRO ? RGB(26, 34, 62) : C_MARFIM;   // na Estrela, o numero escuro sobre a luz
    }
    // O Sorte/Reves no ar: cada metade no material dela. Jogado, o dado
    // inteiro fica com a cara de quem venceu: marfim se a Sorte foi maior (ou
    // empatou), ebano se o Reves foi.
    const material_t *lado = NULL;
    if (tipo == D_SORTE_REVES && sr_lado) {
        lado = &MATERIAL[sr_lado == 1 ? MAT_MARFIM : MAT_EBANO];
        aro = sr_lado == 1 ? C_OURO : C_VINHO_CLR;
    } else if (tipo == D_SORTE_REVES && vista == 2 && valor != SO_CORPO) {
        lado = &MATERIAL[valor >= 0 ? MAT_MARFIM : MAT_EBANO];
    }
    if (lado) {
        corpo = lado->tons[2];
        tinta = lado->tinta;
    }
    if (zerado) {                        // anulado: o dado fica, apagado
        corpo = mt->apagado;
        tinta = mt->tinta_apagada;
        aro = C_FELTRO2;
    }
    // Os tons do desenho de dentro e os do corpo; anulado, o desenho fica num
    // cinza so e o corpo, sem luz.
    uint16_t cores[4] = { corpo, corpo, corpo, corpo }, tons[5] = { corpo, corpo, corpo, corpo, corpo };
    rampas_ok = !zerado;
    if (zerado) {
        cores[1] = cores[2] = cores[3] = cor_de_dado(gfx_mistura(corpo, tinta, 18));
        if (tipo == D_REVOLVER) {                // anulado, as balas do tambor continuam a vista
            cores[2] = RGB(150, 122, 62);
            cores[3] = cor_de_dado(gfx_mistura(corpo, tinta, 55));
        }
    } else {
        cores[1] = tom_desenho(corpo, vi->c1, vi->p1);
        cores[2] = tom_desenho(corpo, vi->c2, vi->p2);
        cores[3] = tom_desenho(corpo, vi->c3, vi->p3);
        if (tipo == D_JINGLE && marca_nivel > 0) cores[3] = tom_desenho(corpo, V_VERDE, vi->p3);   // a copia: o laco verde (o original, vermelho)
        for (int i = 1; i < 4; i++) rampa_de(cores[i], rampas_desta[i]);   // os tons com luz (LUZ)
        if (comum) memcpy(tons, mt->tons, sizeof tons);
        else tons_do_corpo(corpo, tons);
        if (lado) {                              // o Sorte/Reves: liso, no material do lado
            memcpy(tons, lado->tons, sizeof tons);
            cores[1] = cores[2] = cores[3] = corpo;
        }
    }
    bool desenha = r >= 12;
    bool pequeno = !desenha && r >= 6 && !zerado && !lado;   // a regra da bolsa (pinta_corpo_pequeno)
    pq_pintou = false;
    float ea = r < 12 ? 1 : r / 10;      // espessura do aro
    int so = r < 12 ? 2 : (int)(r / 6);  // deslocamento da sombra
    mca = cosf(ang); msa = sinf(ang); mcx = cx; mcy = cy;

    int alt = (int)sombra_alt;                    // dado no ar: sombra mais longe
    if (tipo == D_VAZIO) {                        // o Vazio: so o contorno; dentro, o que estiver atras
        float vx[12], vy[12], ea2 = r < 12 ? 1 : r / 10;
        int n = forma(lados, cx, cy, r, ang, vx, vy);
        uint16_t c = zerado ? C_FELTRO2 : aro;
        for (int i = 0; i < n; i++)
            gfx_linha_grossa((int)vx[i] + 1, (int)vy[i] + 2, (int)vx[(i + 1) % n] + 1, (int)vy[(i + 1) % n] + 2, (int)ea2 + 1, C_SOMBRA);
        for (int i = 0; i < n; i++)
            gfx_linha_grossa((int)vx[i], (int)vy[i], (int)vx[(i + 1) % n], (int)vy[(i + 1) % n], (int)ea2 + 1, c);
        if (adf) ad_etiqueta(cx, cy, r, lados, ang, adf, adf_aceso, zerado);
        uint16_t t0 = adf && ADESIVO[adf].fundo != AD_SEM_FUNDO ? ADESIVO[adf].tinta : gfx_mistura(c, C_BRANCO, 30);
        if (valor != SO_CORPO) numero(cx, cy, r, "0", zerado ? C_FELTRO2 : t0);
        if (zerado && vista) risca(cx, cy, r);
        return;
    }
    if (!px_sem_sombra) gfx_disco((int)cx + so + alt, (int)cy + so + 1 + alt, (int)(r - alt * 0.2f), C_SOMBRA);   // sombra no feltro
    if (tipo == D_FOGO || tipo == D_TUDO_NADA) {
        if (tipo == D_FOGO) ficha_de_fogo(cx, cy, r, ea, ang, valor, vista, zerado);
        else tudo_ou_nada(cx, cy, r, ang, vista == 0 ? -1 : valor, zerado);
        if (adf) {                                // as fichas: a etiqueta por cima, com o numero
            char s1[6];
            snprintf(s1, sizeof s1, "%d", valor);
            ad_etiqueta(cx, cy, r, 2, ang, adf, adf_aceso, zerado);
            numero(cx, cy, r, s1, ADESIVO[adf].fundo == AD_SEM_FUNDO ? C_MARFIM : ADESIVO[adf].tinta);
            if (zerado) risca(cx, cy, r);
        }
        return;
    }

    // O aro, o brilho e o corpo por cima do brilho, um pouco deslocado: fica
    // uma luz na aresta de cima.
    if (lado) mt = lado;
    brilho_apagado = zerado;
    uint16_t brilho = zerado ? corpo : mt->brilho ? mt->brilho : gfx_mistura(corpo, C_BRANCO, mt->brilho_pct);
    if ((cosmico(tipo) || tipo == D_ESTRELA) && !zerado)   // no ceu (e na Estrela de Belem), a aresta acesa e um tom da propria noite
        brilho = tipo == D_GALAXIA || tipo == D_UNIVERSO ? RGB(102, 74, 138) : tipo == D_BURACO ? RGB(62, 56, 50) : RGB(56, 86, 150);
    // Tudo em volta do mesmo centro: o aro, o bisel (a aresta de dentro, clara
    // do lado da luz) e o corpo. O desenho de dentro guarda a sua referencia
    // (arte_du, arte_dv: onde o corpo caia nas coordenadas dele).
    float bcy = forma_cy(lados, cy, r);
    uint16_t sombra_bisel = zerado ? corpo : tons[1];
    if (tipo == D_BALAO && !zerado) { brilho = RGB(190, 56, 60); sombra_bisel = RGB(118, 30, 38); }   // o latex, mole: sem aresta
    if (tipo == D_JINGLE && !zerado) { brilho = RGB(228, 194, 106); sombra_bisel = RGB(150, 122, 62); }   // o guizo e redondo: sem o fio da aresta
    if (tipo == D_D2) {                           // a moeda de latao
        moeda_corpo(cx, cy, r, ea, corpo, zerado);
        mcx = cx - (mca - msa); mcy = cy - (msa + mca);
    } else if (lados == 2 || lados == 100) {      // as outras moedas e a esfera do Universo
        int ri = (int)(r - ea);
        if (!zerado) aro_rampa(NULL, NULL, 0, cx, cy, (int)(r + ea), aro);   // o aro em rampa
        else gfx_disco((int)cx, (int)cy, (int)(r + ea), aro);
        poligono_bisel(NULL, NULL, 0, cx, cy, ri, brilho, sombra_bisel);
        arte_du = arte_dv = 1;
        if (desenha) pinta_corpo(NULL, NULL, 0, cx, cy, ri - 1, tipo, tons, cores, cx, cy, ang, r);
        else {
            gfx_disco((int)cx, (int)cy, ri - 1, corpo);
            if (pequeno) pinta_corpo_pequeno(NULL, NULL, 0, cx, cy, ri - 1, tipo, cores, corpo, corpo, cx, cy, cx, cy, ang, r);
        }
        mcx = cx - (mca - msa); mcy = cy - (msa + mca);
    } else {
        float vx[12], vy[12], dx = ea * 0.8f, d = ea * 0.85f;
        int n = forma_d(lados, cx, cy, r, ang, d, vx, vy);
        if (!zerado) aro_rampa(vx, vy, n, cx, bcy, 0, aro);   // o aro em rampa
        else poligono(vx, vy, n, aro);
        n = forma_d(lados, cx, cy, r, ang, -d, vx, vy);
        poligono_bisel(vx, vy, n, cx, bcy, 0, brilho, sombra_bisel);
        arte_du = dx;                             // o corpo antigo: dx abaixo e a direita (e o d4, mais abaixo)
        arte_dv = dx + (lados == 4 ? (r - ea * 1.6f) * 0.2f : 0);
        if (r >= 12) {
            n = forma_d(lados, cx, cy, r, ang, -d - 1, vx, vy);
            if (desenha) pinta_corpo(vx, vy, n, 0, 0, 0, tipo, tons, cores, cx, bcy, ang, r);
            else poligono(vx, vy, n, corpo);
        } else if (pequeno) {                     // a regra da bolsa: o material, simplificado, sobre o bisel
            n = forma_d(lados, cx, cy, r, ang, -d - 1, vx, vy);
            if (lados == 4 && !comum) pq_canto = cores[1] != corpo ? cores[1] : gfx_na_paleta(aro);   // os cantos do d4 pequeno
            pinta_corpo_pequeno(vx, vy, n, 0, 0, 0, tipo, cores, brilho, sombra_bisel, cx, bcy, cx, bcy, ang, r);
            pq_canto = 0;
        }
        if (tipo == D_AGNUS) chifres_agnus(cx, bcy, r, ang, cores, zerado);   // por cima do aro
        if (tipo == D_BALAO && r >= 9) balao_no(cx, bcy, r, ang, zerado);
        if (tipo == D_ESTILINGUE && r >= 9) estilingue_elastico(cx, bcy, r, ang, zerado);
        // as pecas por cima (marca_por_cima) ficam presas ao corpo como o desenho
        mcx = cx - (arte_du * mca - arte_dv * msa);
        mcy = bcy - (arte_du * msa + arte_dv * mca);
    }
    arte_du = arte_dv = 0;
    marca_por_cima(tipo, r, corpo, zerado);
    mcx = cx; mcy = cy;
    float cy0 = cy;                               // a etiqueta do adesivo se mede do centro do dado
    cy = bcy;                                     // daqui para baixo, o numero e o que vai em cima dele: no centro da forma

    char s[12];
    // Vidro que tirou 1: estilhacado, com rachaduras saindo do impacto.
    if (tipo == D_VIDRO && vista == 2 && valor == 1 && zerado && !face_capa) {
        int e = r < 12 ? 1 : (int)(r / 11);
        static const float RA[6][2] = { {-0.9f,-0.3f}, {-0.2f,-0.95f}, {0.7f,-0.6f}, {0.95f,0.25f}, {0.2f,0.9f}, {-0.6f,0.7f} };
        float ix = cx + r * 0.15f, iy = cy - r * 0.1f;
        for (int i = 0; i < 6; i++) {
            float mx = ix + RA[i][0] * r * 0.5f + (i % 2 ? 2 : -2), my = iy + RA[i][1] * r * 0.5f;
            gfx_linha_grossa((int)ix, (int)iy, (int)mx, (int)my, e, C_VIDRO);
            gfx_linha_grossa((int)mx, (int)my, (int)(ix + RA[i][0] * r), (int)(iy + RA[i][1] * r), e, C_VIDRO);
        }
        numero(cx, cy, r, "1", tinta);
        return;
    }
    // O ciclo cosmico: o numero sobre o ceu desenhado ganha o contorno do
    // corpo (na Estrela, nao: o numero escuro fica sobre a luz).
    uint16_t contorno = cosmico(tipo) && tipo != D_ASTRO && !zerado && r >= 12 ? corpo : 0;
    if (tipo == D_FICHA_CORINGA && !zerado && r >= 12) contorno = RGB(54, 36, 74);
    if ((tipo == D_INVEJOSO || tipo == D_AGIOTA) && !zerado && r >= 12) contorno = RGB(14, 14, 12);
    if (tipo == D_AGNUS && !zerado && r >= 12) contorno = C_BRANCO;   // o numero recortado na la
    if (tipo == D_ONDA && !zerado && r >= 12) contorno = C_MARFIM;    // o numero escuro se le na agua funda
    aro_cruz = false;
    if (pq_pintou && !contorno && tipo != D_ASTRO) {   // pequeno, com o material em volta: o numero com um contorno fino do corpo (a Estrela, nao: fica sobre a luz)
        contorno = corpo;
        aro_cruz = true;
    }
    if (curinga && valor != SO_CORPO) {          // a Ficha Coringa: o curinga, ate virar
        curinga_face(cx, cy, r, zerado);
        if (zerado && vista) risca(cx, cy, r);
        return;
    }
    if (tipo == D_DIGITAL && valor != SO_CORPO) {   // o visor: "+1" na mao, os tracos no ar, o numero na sequencia
        visor_digital(cx, cy, r, valor, vista == 0, vista == 1 || valor == LADO_TRACOS ? -1 : dq, zerado, dbug, dmais);   // (o lado sem numero: os tracos)
        if (zerado && vista) risca(cx, cy, r);
        return;
    }
    if (vista == 0) {
        // Parado na mao mostra quantos lados tem - ou, no Quebrado, o numero
        // gravado nele, que e o que ele vai valer.
        if ((tipo == D_QUEBRADO || tipo == D_FANTASMA) && valor) {
            snprintf(s, sizeof s, "%d", (int8_t)valor);
            numero_contorno(cx, cy, r, s, tinta, contorno);
            return;
        }
        if (tipo == D_MISTERIOSO || caixa) { numero_contorno(cx, cy, r, "?", tinta, contorno); return; }
        if (tipo == D_PREVISIVEL) {               // o proximo da escada: o que ele vai tirar
            snprintf(s, sizeof s, "%d", previsivel_valor(valor));
            numero_contorno(cx, cy, r, s, tinta, contorno);
            return;
        }
        if (tipo == D_VAZIO) { numero_contorno(cx, cy, r, "0", tinta, contorno); return; }
        if (tipo == D_RELOGIO && na_partida()) {  // o numero que ele vai tirar: o da rodada
            snprintf(s, sizeof s, "%d", relogio_valor());
            numero_contorno(cx, cy, r, s, tinta, contorno);
            return;
        }
        // A tinta do dado a meio caminho do corpo: le-se bem, mas nao se
        // confunde com um valor tirado, que vem na tinta cheia.
        snprintf(s, sizeof s, "%d", lados);
        if (tipo == D_COPIADOR && !zerado) {     // a copia de carbono do numero, deslocada
            int d = r / 9 > 1 ? (int)r / 9 : 1;
            numero(cx + d, cy - d, r, s, RGB(132, 200, 212));
        }
        if (tipo == D_D2 && !zerado && r >= 16) numero_cunhado(cx, cy, r, s, gfx_mistura(tinta, corpo, 38));
        else numero_contorno(cx, cy, r, s, gfx_mistura(tinta, corpo, 38), contorno);
        if (tipo == D_FURIA && marca_nivel >= 0 && (int8_t)marca_nivel && !zerado && r >= 12)
            furia_selo(cx, cy, r, (int8_t)marca_nivel, false);
        if ((tipo == D_MEIA || tipo == D_BALAO) && marca_nivel > 0 && !zerado && r >= 12) furia_selo(cx, cy, r, marca_nivel, true);
        return;
    }
    if (valor == SO_CORPO) return;       // so o corpo: o catalogo escreve grande
    if (face_escondida) {                // o Oculto: ninguem ve o que saiu
        numero(cx, cy, r, "?", tinta);
        if (zerado) risca(cx, cy, r);
        return;
    }
    if (adf) {                           // o adesivo do lado de cima: a etiqueta, e o numero na tinta dela
        an_fx = fx;
        ad_etiqueta(cx, cy0, r, lados, ang, adf, adf_aceso, zerado);
        an_fx_zera();
        if (ad_estilo == ADE_RECREL || ad_estilo == ADE_NOVO) {   // o recorte: o numero do dado, com o aro branco do papel
            if (r >= 12) contorno = zerado ? gfx_mistura(C_BRANCO, C_FELTRO2, 60) : C_BRANCO;
            pips_aro = contorno;
            aro_cruz = ad_estilo == ADE_NOVO;                   // as bordas finas do adesivo novo
        } else if (ADESIVO[adf].fundo != AD_SEM_FUNDO && ad_estilo != ADE_RECORTE) {
            uint16_t ti = ad_tinta_estilo(adf), fu = ad_fundo_estilo(adf);
            tinta = zerado ? gfx_mistura(ti, C_FELTRO2, 60) : ti;
            // o numero sobre o simbolo ganha um contorno da cor do vinil
            if (r >= 12) contorno = zerado ? gfx_mistura(fu, C_FELTRO2, 60) : fu;
        }
    }
    if (lados == 6 && TIPO[tipo].efeito != EF_ESPELHO && TIPO[tipo].efeito != EF_REVOLVER && TIPO[tipo].efeito != EF_ASTRO
        && tipo != D_ADESIVADO && tipo != D_COVEIRO && tipo != D_SABOTADOR && tipo != D_INVEJOSO && tipo != D_GEMEO   // o desenho cobre a face: o numero
        && valor >= 1 && valor <= 6 && (!zerado || so_apagado)) {
        uint16_t luz = cor_de_dado(gfx_mistura(tinta, corpo, 45));   // o furo com relevo
        if (tipo == D_COPIADOR && !zerado) pips_copia = RGB(132, 200, 212);
        pips_luz((int)cx, (int)cy, valor, (int)r, tinta, luz == tinta ? 0 : luz);
        pips_copia = 0;
    } else {
        snprintf(s, sizeof s, sr_lado ? (sr_lado == 1 ? "+%d" : "-%d") : "%d", valor);
        if (tipo == D_D2 && !zerado && r >= 16 && !adf) numero_cunhado(cx, cy, r, s, tinta);
        else numero_contorno(cx, cy, r, s, tinta, contorno);
    }
    pips_aro = 0;
    aro_cruz = false;
    if (zerado) risca(cx, cy, r);
}

// ---- O dado num rascunho, colado com o contorno -------------------------
// O dado (aro, corpo, numero) e desenhado num rascunho e colado no destino
// de agora (a tela, ou o rascunho da moeda girando) com um contorno de 1 px
// em C_BARRA por fora da silhueta (vizinhos em cruz). A sombra vem por baixo,
// com o miolo cheio e a beira pontilhada.
#define CHAVE 0xF81F                                   // magenta: fundo do rascunho
static uint16_t px_buf[GFX_W * GFX_H];
static int px_borda[GFX_W * GFX_H / 4];
static bool px_dentro;

static void sombra_px(uint16_t *buf, int cx, int cy, int R)
{
    if (R < 1) return;
    float b = R >= 6 ? 2.5f : 1.5f;                     // a largura da beira pontilhada
    for (int y = cy - R - 1; y <= cy + R + 1; y++)
        for (int x = cx - R - 1; x <= cx + R + 1; x++) {
            if (x < 0 || y < 0 || x >= GFX_W || y >= GFX_H) continue;
            float d = sqrtf((float)((x - cx) * (x - cx) + (y - cy) * (y - cy)));
            float q = (R + 0.5f - d) / b;               // 1 no miolo, 0 fora
            if (q <= 0 || (q < 1 && bayer(x, y) >= q)) continue;
            buf[y * GFX_W + x] = C_SOMBRA;
        }
}

// ---- O cache dos dados pousados ---------------------------------------------
// Um dado parado na mesa era pintado igual a cada quadro: o corpo com o ruido
// e o bisel, o desenho, o adesivo, o contorno e a sombra. O que desenha_dado
// cola na tela nao depende do que esta atras (so cobre), entao o recorte
// pronto - a sombra e o dado - fica guardado e e so copiado enquanto nada do
// que entra no desenho mudar. Tem de sair o mesmo pixel de antes, sempre
// (tests/cache_dados.c desenha tudo das duas maneiras e compara):
// - a chave leva tudo o que o desenho le: o lugar, o raio, o tipo, o numero,
//   o anulado e o que quem chama deixa armado para "o proximo dado" (a
//   etiqueta do adesivo, o material, a face escondida, a risca, o estilo...).
// - o desenho tambem le e deixa para tras o rascunho do dado anterior
//   (dc_resto_t: a rotacao, os tons, o brilho de passagem...). O de antes
//   entra na chave e o de depois fica guardado com o recorte: quem copia
//   deixa tudo como o desenho de verdade deixaria.
// - so entra o dado pousado na mesa - quem o desenha avisa antes, com
//   dc_pousado (a fila e os roubados, em mesa.inc); a loja, a colecao, a
//   bolsa e o resto seguem como sempre -, e so deitado (vista 2, sem giro,
//   no chao, de raio 12 para cima), direto na tela, sem efeito passando (o
//   brilho de passagem, o adesivo agindo, a faixa do lendario).
// - quem le o relogio enquanto e pintado (dc_tempo_lido, em estado.inc) se
//   mexe parado - o holografico, as luzes piscando, o ceu girando: esse nunca
//   e guardado, e ninguem precisa lembrar de avisar.
// Mudou o que o desenho de um dado le? A variavel nova entra em dc_chave_t
// (ou, se o desenho tambem a escreve, em dc_resto_t).
#define DC_N 24                           // os recortes guardados (a mesa cheia tem 10 dados)
#define DC_L 104                          // o lado do recorte: cabe o dado de raio ate 24, com a sombra
typedef struct {                          // o rascunho que um dado deixa para o seguinte
    float brilho_passa, brilho_desta, digital_q, mca, msa, mcx, mcy, arte_du, arte_dv, acab_s24, acab_rx, acab_ry;
    float fx_escala, fx_dobra, fx_brilho, fx_onda;
    int ad_face, relogio_desta, mat_desta, acab_desta, valor_desta, corpo_desta, beira_n, digital_bug, digital_mais;
    int caixa_fechada, face_curinga, ad_face_aceso, fx_some, corpo_apagado, rampas_ok, pq_pintou, brilho_apagado, aro_cruz;
    uint16_t pips_aro, pips_copia, pq_canto, rampas[4][4];
} dc_resto_t;
typedef struct {
    float cx, cy, r, carrossel_giro, risca_q, risca_pop, acab_varre, acab_fase;
    int tipo, dono, valor, zerado, marca_nivel, frutas, camaleao, num_cresce, estilo, ad_estilo, relogio, sr_lado, boneca,
        patos, bala, sem_sombra, so_apagado, sem_risca, f_esc, f_capa, mat[2], letra;
    dc_resto_t antes;
} dc_chave_t;
typedef struct {
    bool usado;
    dc_chave_t k;
    dc_resto_t depois;
    int x0, y0, w, h;                     // o recorte na tela
    uint32_t uso;
    uint16_t px[DC_L * DC_L];             // CHAVE: o que o dado nao cobre
} dc_t;
static dc_t dc[DC_N];
static uint32_t dc_vez;
static bool dc_liga = true;               // (o teste desliga para comparar)
static bool dc_pousado;                   // o proximo dado e um dado pousado na mesa: pode vir do cache
static long dc_copias, dc_guardados, dc_vivos;   // (e conta: copiados, guardados, pintados ao vivo por lerem o relogio)
// Guarda em s (ou poe de volta, de s) o rascunho do dado. Campo a campo: a
// chave e comparada byte a byte, e o que sobra entre os campos fica zerado.
static void dc_resto(dc_resto_t *s, bool guarda)
{
#define DC_F(c, v) do { if (guarda) s->c = v; else v = s->c; } while (0)
#define DC_V(c) DC_F(c, c)
    DC_V(brilho_passa); DC_V(brilho_desta); DC_V(digital_q); DC_V(mca); DC_V(msa); DC_V(mcx); DC_V(mcy);
    DC_V(arte_du); DC_V(arte_dv); DC_V(acab_s24); DC_V(acab_rx); DC_V(acab_ry);
    DC_F(fx_escala, an_fx.escala); DC_F(fx_dobra, an_fx.dobra); DC_F(fx_brilho, an_fx.brilho); DC_F(fx_onda, an_fx.onda);
    DC_F(fx_some, an_fx.some);
    DC_V(ad_face); DC_V(relogio_desta); DC_V(mat_desta); DC_V(acab_desta); DC_V(valor_desta); DC_V(corpo_desta); DC_V(beira_n);
    DC_V(digital_bug); DC_V(digital_mais);
    DC_V(caixa_fechada); DC_V(face_curinga); DC_V(ad_face_aceso); DC_V(corpo_apagado); DC_V(rampas_ok); DC_V(pq_pintou);
    DC_V(brilho_apagado); DC_V(aro_cruz); DC_V(pips_aro); DC_V(pips_copia); DC_V(pq_canto);
#undef DC_V
#undef DC_F
    if (guarda) memcpy(s->rampas, rampas_desta, sizeof s->rampas);
    else memcpy(rampas_desta, s->rampas, sizeof s->rampas);
}
// O recorte guardado deste dado (copiado para a tela: devolve NULL e true em
// *copiou) ou, se nao ha, o lugar onde guardar o que vai ser pintado agora
// (NULL: este dado nao entra no cache).
static dc_t *dc_procura(float cx, float cy, float r, int tipo, int dono, float ang, int valor, int vista, bool zerado,
                        bool *copiou)
{
    *copiou = false;
    bool pousado = dc_pousado;
    dc_pousado = false;                                          // (vale so para este dado)
    if (!pousado || !dc_liga || vista != 2 || ang != 0 || r < 12 || gfx_alvo() || (int)sombra_alt != 0 || tipo == D_BALAO
        || brilho_passa >= 0 || an_fx.escala != 1 || an_fx.dobra != 0 || an_fx.brilho >= 0 || an_fx.onda >= 0 || an_fx.some
        || (TIPO[tipo].raridade == RAR_LENDA && lenda_faixa(tipo) >= 0)) return NULL;
    dc_chave_t k;
    memset(&k, 0, sizeof k);
    k.cx = cx; k.cy = cy; k.r = r; k.carrossel_giro = carrossel_giro; k.risca_q = risca_q; k.risca_pop = risca_pop;
    k.acab_varre = acab_varre; k.acab_fase = acab_fase;
    k.tipo = tipo; k.dono = dono; k.valor = valor; k.zerado = zerado; k.marca_nivel = marca_nivel; k.frutas = frutas_desta;
    k.camaleao = camaleao_de; k.num_cresce = num_cresce; k.estilo = estilo_versao; k.ad_estilo = ad_estilo;
    k.relogio = tipo != D_RELOGIO ? 0 : na_partida() ? relogio_valor() : -1;
    k.sr_lado = sr_lado; k.boneca = boneca_lados; k.patos = patos_pousou; k.bala = bala_lancada; k.sem_sombra = sem_sombra;
    k.so_apagado = so_apagado; k.sem_risca = sem_risca; k.f_esc = face_escondida; k.f_capa = face_capa;
    k.mat[0] = material_j[0]; k.mat[1] = material_j[1]; k.letra = gfx_letra_e_maior();
    dc_resto(&k.antes, true);
    dc_t *velho = &dc[0];
    for (int i = 0; i < DC_N; i++) {
        dc_t *e = &dc[i];
        if (e->usado && !memcmp(&e->k, &k, sizeof k)) {         // guardado: so copia
            uint16_t *fb = display_fb();
            for (int y = 0; y < e->h; y++) {
                const uint16_t *o = e->px + y * DC_L;
                uint16_t *d = fb + (e->y0 + y) * GFX_W + e->x0;
                for (int x = 0; x < e->w; x++) if (o[x] != CHAVE) d[x] = o[x];
            }
            dc_resto(&e->depois, false);
            e->uso = ++dc_vez;
            dc_copias++;
            *copiou = true;
            return NULL;
        }
        if (velho->usado && (!e->usado || e->uso < velho->uso)) velho = e;
    }
    velho->usado = false;                                        // o mais antigo da o lugar
    memcpy(&velho->k, &k, sizeof k);                             // (todos os bytes, o enchimento junto: a busca compara com memcmp)
    return velho;
}
static void desenha_dado(float cx, float cy, float r, int tipo, int dono,
                         float ang, int valor, int vista, bool zerado)
{
    if (px_dentro) { desenha_dado_base(cx, cy, r, tipo, dono, ang, valor, vista, zerado); return; }
    bool copiou;
    dc_t *guarda = dc_procura(cx, cy, r, tipo, dono, ang, valor, vista, zerado, &copiou);
    if (copiou) return;
    uint16_t *alvo = gfx_alvo(), *fb = alvo ? alvo : display_fb();
    int so = r < 12 ? 2 : (int)(r / 6), alt = (int)sombra_alt;
    bool sombra = tipo != D_VAZIO && !sem_sombra;       // o Vazio faz a dele (as linhas)
    int m = (int)(r * 1.7f) + 8;
    int x0 = (int)cx - m, y0 = (int)cy - m, x1 = (int)cx + m, y1 = (int)cy + m;
    if (x0 < 1) x0 = 1;
    if (y0 < 1) y0 = 1;
    if (x1 > GFX_W - 2) x1 = GFX_W - 2;
    if (y1 > GFX_H - 2) y1 = GFX_H - 2;
    if (x0 > x1 || y0 > y1) return;
    if (guarda) {                                       // o recorte: o dado e a sombra, que cai ate so + 1 abaixo e so a direita
        guarda->x0 = x0; guarda->y0 = y0; guarda->w = x1 - x0 + 1 + so; guarda->h = y1 - y0 + 2 + so;
        if (guarda->x0 + guarda->w > GFX_W) guarda->w = GFX_W - guarda->x0;
        if (guarda->y0 + guarda->h > GFX_H) guarda->h = GFX_H - guarda->y0;
        if (guarda->w > DC_L || guarda->h > DC_L) guarda = NULL;   // grande demais (o dado que cresce na vinheta): ao vivo
        else for (int i = 0; i < DC_L * DC_L; i++) guarda->px[i] = CHAVE;
    }
    for (int y = y0 - 1; y <= y1 + 1; y++)
        for (int x = x0 - 1; x <= x1 + 1; x++) px_buf[y * GFX_W + x] = CHAVE;
    gfx_desvia(px_buf);
    px_dentro = true;
    dc_tempo_lido = false;                              // quem ler o relogio daqui ate o fim do desenho se mexe parado
    px_sem_sombra = sombra || sem_sombra;   // o Vampiro e o Buraco Negro: nem a sombra pontilhada de fora, nem o disco de dentro
    desenha_dado_base(cx, cy, r, tipo, dono, ang, valor, vista, zerado);
    px_dentro = px_sem_sombra = false;
    gfx_desvia(alvo);
    // Onde ha desenho em cada linha (da moldura de fundo inclusive): fora
    // disso a linha e so fundo, e o contorno, a sombra e a colagem pulam.
    static int16_t lin_a[GFX_H], lin_b[GFX_H];          // o primeiro e o ultimo x com desenho (a > b: nada)
    for (int y = y0 - 1; y <= y1 + 1; y++) {
        const uint16_t *l = px_buf + y * GFX_W;
        int a = x0 - 1, b = x1 + 1;
        while (a <= b && l[a] == CHAVE) a++;
        while (b >= a && l[b] == CHAVE) b--;
        lin_a[y] = (int16_t)a; lin_b[y] = (int16_t)b;
    }
    // O contorno: o fundo que encosta na silhueta, em cruz. So pode estar a
    // um pixel do desenho da linha, ou em cima e embaixo do das vizinhas.
    static int16_t ca[GFX_H], cb[GFX_H];               // o trecho de cada linha onde ha desenho ou contorno
    int nb = 0, max_b = (int)(sizeof px_borda / sizeof px_borda[0]);
    for (int y = y0; y <= y1; y++) {
        int a = x1 + 1, b = x0 - 1;
        if (lin_a[y] <= lin_b[y]) { a = lin_a[y] - 1; b = lin_b[y] + 1; }
        for (int v = -1; v <= 1; v += 2)
            if (lin_a[y + v] <= lin_b[y + v]) {
                if (lin_a[y + v] < a) a = lin_a[y + v];
                if (lin_b[y + v] > b) b = lin_b[y + v];
            }
        if (a < x0) a = x0;
        if (b > x1) b = x1;
        ca[y] = (int16_t)a; cb[y] = (int16_t)b;
        for (int x = a; x <= b; x++) {
            int i = y * GFX_W + x;
            if (px_buf[i] != CHAVE) continue;
            if ((px_buf[i - 1] != CHAVE || px_buf[i + 1] != CHAVE || px_buf[i - GFX_W] != CHAVE || px_buf[i + GFX_W] != CHAVE)
                && nb < max_b) px_borda[nb++] = i;
        }
    }
    for (int k = 0; k < nb; k++) px_buf[px_borda[k]] = C_BARRA;
    // A sombra: a propria silhueta (com o contorno) deslocada para baixo e a
    // direita, onde o dado nao cobre; o miolo cheio e a beira (o que veio do
    // contorno) pontilhada. Um disco ficava sobrando em volta do D4.
    if (sombra) {
        int dx = so + alt, dy = so + 1 + alt;
        for (int y = y0; y <= y1; y++)
            for (int x = ca[y]; x <= cb[y]; x++) {
                uint16_t c = px_buf[y * GFX_W + x];
                int X = x + dx, Y = y + dy;
                if (c == CHAVE || X > GFX_W - 1 || Y > GFX_H - 1) continue;
                if (X <= x1 && Y <= y1 && px_buf[Y * GFX_W + X] != CHAVE) continue;   // o dado cobre
                if (c == C_BARRA && bayer(X, Y) >= 0.5f) continue;                     // a beira, a meio tom
                fb[Y * GFX_W + X] = C_SOMBRA;
                if (guarda) guarda->px[(Y - y0) * DC_L + X - x0] = C_SOMBRA;
            }
    }
    for (int y = y0; y <= y1; y++)                      // cola o que nao e fundo
        for (int x = ca[y]; x <= cb[y]; x++) {
            uint16_t c = px_buf[y * GFX_W + x];
            if (c == CHAVE) continue;
            fb[y * GFX_W + x] = c;
            if (guarda) guarda->px[(y - y0) * DC_L + x - x0] = c;
        }
    if (guarda && dc_tempo_lido) dc_vivos++;            // leu o relogio: mexe parado, nao se guarda
    else if (guarda) {
        dc_resto(&guarda->depois, true);
        guarda->usado = true;
        guarda->uso = ++dc_vez;
        dc_guardados++;
    }
    if (tipo == D_BALAO && !zerado && r >= 9) balao_brilho(cx, cy, r, ang);   // o brilho piscando, por cima
}

// O no do Balao, na ponta de baixo, preso ao corpo (gira com ele): o
// gargalo apertado, o no e a beirinha que sobra. Com ar guardado
// (marca_nivel), a beirinha balanca devagar, de leve (menos de um pixel
// para cada lado; um pouco mais quando ele esta cheio).
static void balao_ponta(float cx, float cy, float r, float ang, float u, float v, float *x, float *y)
{
    float ca = cosf(-ang), sa = sinf(-ang);
    *x = cx + u * r * ca + v * r * sa;
    *y = cy - u * r * sa + v * r * ca;
}
static float r_treme = 13;
static float balao_treme(void)
{
    int n = marca_nivel;
    if (n <= 0) return 0;
    float cheio = fminf(1, (float)n / BALAO_CHEIO);
    return sinf(t_relogio * 2.4f) * (0.35f + 0.3f * cheio) / r_treme;
}
static void balao_no(float cx, float cy, float r, float ang, bool zerado)
{
    r_treme = r;
    float du = balao_treme(), vx[4], vy[4];
    uint16_t escuro = zerado ? C_CINZA : RGB(118, 30, 38), meio = zerado ? C_CINZA : RGB(150, 62, 80);
    static const float G[4][2] = { { -0.09f, 1.08f }, { 0.09f, 1.08f }, { 0.035f, 1.22f }, { -0.035f, 1.22f } };
    for (int i = 0; i < 4; i++) balao_ponta(cx, cy, r, ang, G[i][0] + (i >= 2 ? du : 0), G[i][1], &vx[i], &vy[i]);
    poligono(vx, vy, 4, escuro);                          // o gargalo, apertado
    static const float B[3][2] = { { 0, 1.17f }, { 0.13f, 1.38f }, { -0.13f, 1.38f } };
    for (int i = 0; i < 3; i++) balao_ponta(cx, cy, r, ang, B[i][0] + du, B[i][1], &vx[i], &vy[i]);
    poligono(vx, vy, 3, meio);                            // o no: a beirinha que sobra, aberta embaixo
}
// O elastico do Estilingue: em cima e embaixo, sai do ilhos, passa por
// cima da beira e continua um pouco para fora (vai ate a forquilha).
static void estilingue_elastico(float cx, float cy, float r, float ang, bool zerado)
{
    uint16_t c = zerado ? C_CINZA : RGB(190, 56, 60), sombra = zerado ? C_CINZA : RGB(118, 30, 38),
             luz = zerado ? C_CINZA : RGB(208, 98, 108);
    for (int lado = -1; lado <= 1; lado += 2) {
        static const float E[4][2] = { { -0.085f, 0.74f }, { 0.085f, 0.74f }, { 0.06f, 1.16f }, { -0.06f, 1.16f } };
        float vx[4], vy[4];
        for (int i = 0; i < 4; i++) balao_ponta(cx, cy, r, ang, E[i][0], E[i][1] * lado, &vx[i], &vy[i]);
        poligono(vx, vy, 4, c);
        float ax, ay, bx, by;                             // a luz de um lado e a sombra do outro
        balao_ponta(cx, cy, r, ang, -0.05f, 0.76f * lado, &ax, &ay);
        balao_ponta(cx, cy, r, ang, -0.035f, 1.14f * lado, &bx, &by);
        gfx_linha((int)lroundf(ax), (int)lroundf(ay), (int)lroundf(bx), (int)lroundf(by), luz);
        balao_ponta(cx, cy, r, ang, 0.06f, 0.76f * lado, &ax, &ay);
        balao_ponta(cx, cy, r, ang, 0.045f, 1.14f * lado, &bx, &by);
        if (r >= 16) gfx_linha((int)lroundf(ax), (int)lroundf(ay), (int)lroundf(bx), (int)lroundf(by), sombra);
    }
}
// E, cheio da metade para cima, o brilho do latex esticado pisca de vez em
// quando: uma estrelinha no risco de luz, por cima de tudo.
static void balao_brilho(float cx, float cy, float r, float ang)
{
    int n = marca_nivel;
    if (n * 2 < BALAO_CHEIO || r < 12) return;
    float q = fmodf(t_relogio * (0.45f + 0.05f * n) + cx * 0.011f, 1.0f);
    if (q > 0.16f) return;
    float x, y;
    balao_ponta(cx, cy, r, ang, -0.36f + 0.08f, -0.36f + 0.08f, &x, &y);
    int b = q < 0.05f || q > 0.11f ? 2 : 3;
    estrela4((int)lroundf(x), (int)lroundf(y), b, C_BRANCO, C_BRANCO, RGB(226, 164, 168));
}

// Moeda girando no ar: a arte de verdade da ficha (desenhada num rascunho)
// colada achatada na horizontal, pela largura aparente |escx|. Quando ela
// passa de lado, aparece a espessura.
static uint16_t rascunho[GFX_W * GFX_H];

static void moeda_girando_arte(float cx, float cy, float r, int tipo, int dono, float escx, int face)
{
    int caixa = (int)(r * 1.5f) + 4, x0 = (int)cx - caixa, y0 = (int)cy - caixa;
    for (int y = y0; y <= y0 + 2 * caixa; y++)
        for (int x = x0; x <= x0 + 2 * caixa; x++)
            if (x >= 0 && y >= 0 && x < GFX_W && y < GFX_H) rascunho[y * GFX_W + x] = CHAVE;
    gfx_desvia(rascunho);                              // o numero vai junto, achatado
    desenha_dado(cx, cy, r, tipo, dono, 0, face, 2, false);
    gfx_desvia(NULL);
    float e = fabsf(escx);
    if (e < 0.06f) e = 0.06f;
    uint16_t *fb = display_fb();
    for (int y = y0; y <= y0 + 2 * caixa; y++) {
        if (y < 0 || y >= GFX_H) continue;
        for (int x = (int)(cx - caixa * e); x <= (int)(cx + caixa * e); x++) {
            if (x < 0 || x >= GFX_W) continue;
            int sx = (int)lroundf(cx + (x - cx) / e);
            if (sx < x0 || sx > x0 + 2 * caixa || sx < 0 || sx >= GFX_W) continue;
            uint16_t c = rascunho[y * GFX_W + sx];
            if (c != CHAVE) fb[y * GFX_W + x] = c;
        }
    }
    if (fabsf(escx) < 0.35f)                           // a borda da moeda, de lado
        gfx_rect((int)cx - 1, (int)(cy - r), 3, (int)(2 * r), gfx_mistura(aro_de(tipo), C_SOMBRA, 30));
}

// A Gelatina balancando: o desenho de verdade (no rascunho) colado esticado,
// ex na largura e ey na altura, preso no chao (a base do dado fica onde esta).
static void dado_esticado(float cx, float cy, float r, int tipo, int dono, float ang, int valor, float ex, float ey)
{
    int caixa = (int)(r * 1.7f) + 8, x0 = (int)cx - caixa, y0 = (int)cy - caixa, x1 = (int)cx + caixa, y1 = (int)cy + caixa;
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 > GFX_W - 1) x1 = GFX_W - 1;
    if (y1 > GFX_H - 1) y1 = GFX_H - 1;
    for (int y = y0; y <= y1; y++)
        for (int x = x0; x <= x1; x++) rascunho[y * GFX_W + x] = CHAVE;
    gfx_desvia(rascunho);
    desenha_dado(cx, cy, r, tipo, dono, ang, valor, 2, false);
    gfx_desvia(NULL);
    float base = cy + r * 0.92f;                       // o chao, embaixo do dado
    int ox0 = (int)(cx - (cx - x0) * ex) - 1, ox1 = (int)(cx + (x1 - cx) * ex) + 1;
    int oy0 = (int)(base - (base - y0) * ey) - 1, oy1 = (int)(base + (y1 - base) * ey) + 1;
    uint16_t *fb = display_fb();
    for (int y = oy0; y <= oy1; y++) {
        if (y < 0 || y >= GFX_H) continue;
        int sy = (int)lroundf(base + (y - base) / ey);
        if (sy < y0 || sy > y1) continue;
        for (int x = ox0; x <= ox1; x++) {
            if (x < 0 || x >= GFX_W) continue;
            int sx = (int)lroundf(cx + (x - cx) / ex);
            if (sx < x0 || sx > x1) continue;
            uint16_t c = rascunho[sy * GFX_W + sx];
            if (c != CHAVE) fb[y * GFX_W + x] = c;
        }
    }
}

// O dado deitou no feltro: o pulinho do pouso, o relogio dele (o numero) e
// o anel de poeira no lugar (mesa.inc).
static void poeira_solta(float x, float y);
static void poeira_solta_ac(float x, float y, int tipo, uint16_t cor, float anel, float dx, float dy);
static void treme(float px, float dur);      // hora.inc
// A cor dos fiapos e das migalhas do dado de dono: o tom claro do material
// dos comuns; nos especiais, o claro da familia da cor dele (no feltro
// escuro, o tom do meio sumia).
static uint16_t acab_cor(int tipo, int dono)
{
    uint16_t c = acab_comum(tipo) ? MATERIAL[material_j[dono & 1] % MAT_N].tons[4]
               : VISUAL[tipo].tom ? cor_de_dado(VISUAL[tipo].tom) : VISUAL[tipo].cor ? VISUAL[tipo].cor : C_MARFIM_S, rl[4];
    if (acab_comum(tipo) && brilho_de(c) >= 100) return c;
    rampa_de(c, rl);
    return brilho_de(rl[3]) < 100 ? C_CINZA : rl[3];      // no dado escuro, o fiapo claro (senao some no feltro)
}
static void assenta(voo_t *v)
{
    v->pouso = 0.18f;
    v->t_assenta = 0.001f;
    int as = assina_lance(v->tipo, v->dono, v->slot);
    if (!v->fantasma) {
        const acabamento_t *ac = &ACAB[acab_de(v->tipo, v->dono)];   // o anel de sempre, na forca da classe, e o toque dela por cima
        int po = ac->pouso;
        float anel = ac->anel;
        if (as == AS_FLUTUA) anel = fminf(anel, 0.7f);               // flutua: levanta menos poeira
        if (as == AS_PESADO || as == AS_ARRASTA) { po = PO_AFUNDA; anel = 1; }   // pesado: o anel curto e cheio, como a pedra
        if (as == AS_TREMOR) { po = PO_TREMOR; anel = 1; }          // o Terremoto: dois aneis
        if (as == AS_DESLIZA) po = PO_TRILHO;                       // o Treno: os trilhos dos patins ficam e apagam
        if (as == AS_ECO) po = PO_ECO;                              // o Eco: o anel e mais dois
        if (as == AS_BIGORNA) { po = PO_BIGORNA; anel = fminf(anel, 0.6f); }   // o Ferreiro: as faiscas
        if (as == AS_ENTERRA) { po = PO_TERRA; anel = fminf(anel, 0.6f); }   // o Coveiro: a marca e uns torroes, sem levantar muita poeira
        if (as == AS_SEM_SOMBRA) po = PO_NEVOA;                     // o Vampiro: a nevoa roxa
        if (as == AS_ATRAI) { po = PO_ATRAI; anel = 0.5f; }         // o Buraco Negro: o anel escuro que se fecha
        uint16_t cor = as == AS_ESPINHO ? C_BARRA : acab_cor(v->tipo, v->dono);     // o Ourico: os fiapos do pouso quase pretos, como os do caminho
        poeira_solta_ac(v->x, v->y, po, cor, anel, v->dir_x, v->dir_y);
        if (as == AS_PESADO || as == AS_ARRASTA) treme(1, 0.08f);   // o peso: a mesa sente
        if ((as == AS_TREMOR || as == AS_FURIA) && !(v->assina_som & 16)) {   // uma vez por lance
            v->assina_som |= 16;
            if (as == AS_TREMOR) treme(5, 0.60f);           // o Terremoto: a mesa treme quando ele deita
            else treme(4, 0.45f);                           // a Furia cai pesada
        }
    }
    if (!v->fantasma && fase == F_ROLANDO) {         // a Gelatina faz bloop; o Piao que girou de novo zune
        if (v->tipo == D_GELATINA) som_toca(SOM_GELATINA);
        else if (v->tipo == D_PIAO && v->giros) som_toca(SOM_PIAO);
    }
}

// Os dados da quarta leva no pouso (a arte em mesa.inc, desenha_lance): o
// Piao que girou de novo ainda roda no lugar ate deitar; a Gelatina que
// quicou da um pulinho e balanca de novo; a Matrioska abre as bonecas, uma a
// uma, ao lado dela: cada boneca sai de dentro da anterior, rola um instante
// trocando de numero e pousa; depois de uma pausa, a de onde sai a proxima
// treme e abre. O dado so vai para a fila depois disso.
#define PIAO_RODA   0.62f            // o Piao rodando no lugar
#define GEL_PULO_0  0.05f            // o pulinho da Gelatina que quicou
#define GEL_PULO_1  0.27f
#define MAT_T0      0.40f            // a primeira boneca sai (antes, o numero da Matrioska)
#define MAT_POP     0.26f            // o voo de cada uma, saindo de dentro da anterior
#define MAT_ROLA    0.55f            // e rolando, trocando de numero, ate pousar
#define MAT_ESPERA  0.50f            // a pausa antes da proxima (a de fora treme no fim)
#define MAT_TREME   0.22f
#define MAT_CADA    (MAT_POP + MAT_ROLA + MAT_ESPERA)
#define MAT_OLHA    0.50f            // e o tempo de ler a soma
static bool pouso_pronto(const voo_t *v)
{
    if (v->fantasma || v->t_assenta <= 0) return true;
    float t = v->t_assenta;
    switch (assina_lance(v->tipo, v->dono, v->slot)) {          // as assinaturas com pouso proprio: ate o fim dele
    case AS_OCO:     if (t < 0.60f) return false; break;
    case AS_ECO:     if (t < 0.40f) return false; break;
    case AS_BIGORNA: if (t < 0.44f) return false; break;
    case AS_ENTERRA: if (t < 0.36f) return false; break;
    default: break;
    }
    if (v->tipo == D_PIAO && v->giros) return t >= PIAO_RODA;
    if (v->tipo == D_GELATINA && v->quicou) return t >= GEL_PULO_1 + 0.12f;
    int nb = BONECAS_N(v->bonecas);
    return !nb || t >= MAT_T0 + (nb - 1) * MAT_CADA + MAT_POP + MAT_ROLA + MAT_OLHA;
}
// O som de cada boneca saindo, cada uma (menor) mais aguda, e o toc de
// quando ela pousa com o numero dela.
static void pouso_novos_passo(voo_t *v)
{
    if (v->fantasma || v->t_assenta <= 0) return;
    int nb = BONECAS_N(v->bonecas);
    while (v->bonecas_vistas < nb && v->t_assenta >= MAT_T0 + v->bonecas_vistas * MAT_CADA) {
        som_toca_tom(SOM_MATRIOSKA, 3 * v->bonecas_vistas);
        v->bonecas_vistas++;
    }
    while (v->bonecas_pousadas < nb && v->t_assenta >= MAT_T0 + v->bonecas_pousadas * MAT_CADA + MAT_POP + MAT_ROLA) {
        som_toca(SOM_BATE_DADO);
        v->bonecas_pousadas++;
    }
}

// O sulco que a Ancora deixa arrastando (apaga aos poucos) e os fiapos que
// os espinhos do Ourico soltam: a fisica poe, a mesa desenha.
#define SULCO_N 160
#define SULCO_T 2.6f
static struct { float x, y, t, dx, dy; } sulco[SULCO_N];
static int sulco_i;
static void sulco_poe(float x, float y, float dx, float dy)
{
    sulco[sulco_i].x = x; sulco[sulco_i].y = y; sulco[sulco_i].t = 0.001f;
    sulco[sulco_i].dx = dx; sulco[sulco_i].dy = dy;
    sulco_i = (sulco_i + 1) % SULCO_N;
}
#define FIAPO_N 40
#define FIAPO_T 2.4f
static struct { float x, y, t; uint16_t cor; uint8_t forma; } fiapo_r[FIAPO_N];
static int fiapo_i;
static void fiapo_poe(float x, float y, uint16_t cor, int forma)
{
    fiapo_r[fiapo_i].x = x; fiapo_r[fiapo_i].y = y; fiapo_r[fiapo_i].t = 0.001f;
    fiapo_r[fiapo_i].cor = cor; fiapo_r[fiapo_i].forma = (uint8_t)forma;
    fiapo_i = (fiapo_i + 1) % FIAPO_N;
}
#define RAJADA_T0 0.19f              // a rajada da Ventania, no tempo da fisica do lance (t_voa)
#define RAJADA_T1 0.34f
static const float TRENO_SINO[3] = { 0.10f, 0.27f, 0.46f };   // o guizo do Treno, no mesmo tempo (2 ou 3 vezes)

// O som do pouso: a Furia e o Terremoto caem pesados (uma vez por lance, e
// so o dado de verdade: o esbarrao que acorda o dado e o fantasma do Viciado
// pousam com o som do acabamento); os outros, o do acabamento.
static int som_pouso_voo(voo_t *v)
{
    int as = assina_lance(v->tipo, v->dono, v->slot);
    if ((as == AS_FURIA || as == AS_TREMOR) && !v->fantasma && !(v->assina_som & 8)) {
        v->assina_som |= 8;
        return as == AS_FURIA ? SOM_POUSA_FURIA : SOM_POUSA_TREMOR;
    }
    if (as == AS_TAMBOR && !v->fantasma && !(v->assina_som & 8)) { v->assina_som |= 8; return SOM_AS_TRAVA; }   // o Revolver trava
    if (!v->fantasma && !(v->assina_som & 8)) {                 // as outras de pouso proprio, uma vez por lance
        int s = as == AS_OCO ? SOM_AS_OCO : as == AS_ECO ? SOM_AS_ECO : as == AS_BIGORNA ? SOM_AS_BIGORNA
              : as == AS_ENTERRA ? SOM_AS_ENTERRA : as == AS_RETA ? SOM_AS_RETA : as == AS_ATRAI ? SOM_AS_ATRAI : -1;
        if (s >= 0) { v->assina_som |= 8; return s; }
    }
    return ACAB[acab_de(v->tipo, v->dono)].som_pousa;
}

// A Gelatina sai forte: a velocidade minima para chegar na borda (e achatar
// nela) em todo lance. O atrito tira atrito px/s a cada px andado: chega na
// primeira borda batendo de frente a 170 px/s (de raspao, mais rapido; no
// maximo 900 px/s, o lance mais forte). Vale no lance e na re-rolagem.
static void geleia_ate_a_borda(voo_t *v, float atrito)
{
    float vv = sqrtf(v->vx * v->vx + v->vy * v->vy), r = R_DADO + 2;
    if (vv < 1) return;
    float ux = v->vx / vv, uy = v->vy / vv;
    float ax = ux > 0.01f ? (MESA_X1 - r - v->x) / ux : ux < -0.01f ? (MESA_X0 + r - v->x) / ux : 1e9f;
    float ay = uy > 0.01f ? (MESA_Y1 - r - v->y) / uy : uy < -0.01f ? (MESA_Y0 + r - v->y) / uy : 1e9f;
    float frente = ax < ay ? fabsf(ux) : fabsf(uy);                  // quanto da velocidade bate de frente na borda
    float precisa = fminf(900, atrito * fminf(ax, ay) + 170 / fmaxf(frente, 0.2f));
    if (vv < precisa) { v->vx *= precisa / vv; v->vy *= precisa / vv; }
}

// O lancamento: de onde o dado sai e com que forca. O acabamento
// e a assinatura mudam a forca e o giro, depois do sorteio (o sorteio e o
// mesmo: desligado, o lance de antes).
// O que o acabamento guarda de um lance (o lancamento e o relance do
// Reflexivo e do Papel Bomba comecam do zero).
static void voo_zera_lance(voo_t *v)
{
    v->t_lampejo = -1;
    v->andou = 0;
    v->dir_x = v->dir_y = 0;
    v->girou = 0;
    v->t_voa = 0;
    v->assina_som = 0;
    v->passo_as = 0;
    v->t_tique = -1;
    v->t_bate = 0;
    v->sulco_x = v->sulco_y = -999;
    float vv = sqrtf(v->vx * v->vx + v->vy * v->vy);
    if (vv > 0) { v->vento_x = -v->vy / vv; v->vento_y = v->vx / vv; }   // o vento da Ventania: de lado
    v->curva = v->spin >= 0 ? 1 : -1;                                     // o Bumerangue curva para o lado do giro
}
// A moeda (e a ficha) sempre gira no lance: o giro sorteado vai para 9 a 14,
// do lado sorteado (perto de zero ela quase nao virava).
static float giro_de_moeda(float spin) { return copysignf(9 + fabsf(spin) * (5.0f / 14), spin); }
static void voo_lanca(voo_t *v, bool de_baixo)
{
    v->x = GFX_W / 2 + frnd(-110, 110);
    v->y = de_baixo ? MESA_Y1 - R_DADO - 4 : MESA_Y0 + R_DADO + 4;
    v->vx = frnd(-300, 300);
    v->vy = (de_baixo ? -1 : 1) * frnd(420, 600);
    v->spin = frnd(-14, 14);
    if (TIPO[v->tipo].lados == 2) v->spin = giro_de_moeda(v->spin);
    else {                                  // o dado: o acabamento e a assinatura mudam a forca e o giro
        const acabamento_t *ac = &ACAB[acab_de(v->tipo, v->dono)];
        float f = ac->forca, g = ac->giro;
        int as = assina_lance(v->tipo, v->dono, v->slot);
        switch (as) {
        case AS_PESADO:  g *= 0.6f; break;
        case AS_DESLIZA: f *= 0.85f; g *= 0.1f; break;
        case AS_FLUTUA:  f *= 0.75f; g *= 0.5f; break;
        case AS_PIAO:    g *= 3.4f; break;                          // gira muito
        case AS_FURIA:   f *= 1.4f; g *= 1.6f; break;
        case AS_ONDA:    g *= 0.7f; break;
        case AS_RETA:    g *= 0.25f; break;                         // o Laser quase nao gira
        case AS_SEM_SOMBRA: g *= 0.6f; break;
        case AS_ATRAI:   f *= 0.9f; break;
        case AS_ARRASTA: g *= 0.6f; break;
        case AS_TAMBOR:  g *= 1.3f; break;                          // o tambor girando
        case AS_ANDA:    f *= 0.85f; g *= 0.04f; break;             // a Viuva quase nao gira: anda
        default: break;
        }
        v->vx *= f; v->vy *= f; v->spin *= g;
        if (as == AS_GELEIA) geleia_ate_a_borda(v, ac->atrito);   // a Gelatina sai forte: chega na borda (e achata nela) em todo lance
    }
    voo_zera_lance(v);
}

// som: SOM_BATE (na borda de madeira) ou SOM_BATE_DADO (num outro dado).
static void estala(float forca, int som)
{
    if (forca > 100 && t_fase - t_som > 0.03f) { som_toca(som); t_som = t_fase; }
}

// Um passo de fisica para todos os dados no ar. Devolve true quando todos
// pararam. Serve ao lancamento e a abertura.
static bool fisica(float dt)
{
    bool todos = true;
    for (int i = 0; i < n_voo; i++) {
        voo_t *v = &voo[i];
        if (v->pouso > 0) v->pouso -= dt;
        if (v->parado) continue;
        todos = false;
        v->t_voa += dt;
        // Os numeros do acabamento e as assinaturas. A moeda gira como sempre
        // (os sons e o brilho, os do material dela).
        bool moeda = TIPO[v->tipo].lados == 2;
        int cl = moeda ? AC_MARFIM : acab_de(v->tipo, v->dono), as = moeda ? AS_NADA : assina_lance(v->tipo, v->dono, v->slot);
        const acabamento_t *ac = &ACAB[cl];
        float quica = ac->quica, atr = ac->atrito, para = ac->para;
        float vel0 = sqrtf(v->vx * v->vx + v->vy * v->vy);
        switch (as) {
        case AS_PESADO:  quica *= 0.6f; atr *= 0.9f; para *= 1.5f; break;
        case AS_DESLIZA: atr *= 0.95f; para += 4; quica *= 0.8f; break;
        case AS_FLUTUA:  atr = fmaxf(2.0f, atr * 0.82f); quica *= 0.8f; break;
        case AS_PIAO: {                                           // o Piao: corre longe sem perder forca e, quando cai, para logo
            float k = fminf(1, fmaxf(0, (v->andou - 170) / 110));
            atr *= 0.22f + 3.6f * k * k;
            break;
        }
        case AS_FURIA:   quica = fminf(0.85f, quica + 0.15f); atr = t_fase < 0.15f ? 0 : atr * 1.2f; break;   // o tranco: sem atrito na saida
        case AS_RAJADA:  break;
        case AS_VOLTA:   atr *= 1.12f; break;                     // a volta sem passar de ~1,15 s
        case AS_RETA: {                                           // o Laser: reto e constante, e para de uma vez (lento, depois de bater em outro dado, para logo)
            bool corre = v->andou < 300 && v->vx * v->vx + v->vy * v->vy > 200 * 200;
            atr = corre ? 0 : atr * 6; quica = 0.95f; para *= 1.6f; break;
        }
        case AS_ATRAI:   atr = atr * 0.3f + (v->andou / 300) * (v->andou / 300); break;           // o Buraco Negro: perde forca enquanto espirala
        case AS_GALOPE:  atr *= 0.85f; break;
        case AS_ARRASTA: quica *= 0.6f; atr *= vel0 < 240 ? 0.62f : 0.9f; break;   // a Ancora: pesada, e no fim arrasta
        case AS_ANDA:    atr = v->andou < 230 ? atr * 0.25f : atr * 9; quica *= 0.7f; para *= 1.8f; break;   // a Viuva: anda constante e para de repente
        default: break;
        }
        if (as == AS_ARRASTA && vel0 < 240 && vel0 > 1 && dt > 0) {   // a Ancora arrastando: nao rola mais, e o feltro marca
            v->spin *= powf(0.82f, dt / (0.62f / 60));                 // (0,82 por quadro no lance do jogador)
            if (!v->fantasma) {                                        // o som do arrasto no lugar do dado rolando, baixando com a forca
                if (!(v->assina_som & 64)) { v->assina_som |= 64; som_rufo_de(SOM_ROLA_ARRASTA); }
                som_rufo_forca(0.3f + 0.7f * vel0 / 240);
            }
            float ddx = v->x - v->sulco_x, ddy = v->y + 4 - v->sulco_y;
            if (!v->fantasma && ddx * ddx + ddy * ddy > 4) {
                v->sulco_x = v->x; v->sulco_y = v->y + 4;
                sulco_poe(v->x, v->y + 4, v->vx / vel0, v->vy / vel0);
            }
        }
        if (as == AS_ANDA && !v->fantasma && vel0 > 40 && (v->t_tique < 0 || t_fase - v->t_tique >= 0.056f + (hash2((int)(t_fase * 1000), v->slot) % 4) * 0.007f)) {
            v->t_tique = t_fase;                                       // a Viuva Negra: as patinhas batendo no feltro, tictictic, baixinho
            som_toca(SOM_AS_PASSO);
        }
        if (v->t_bate > 0 && v->t_bate < 9) v->t_bate += dt;
        if (as == AS_SEM_SOMBRA && !v->fantasma && !(v->assina_som & 32)) { v->assina_som |= 32; som_toca(SOM_AS_ASAS); }
        if (as == AS_FURIA && !(v->assina_som & 4)) {                 // a Furia: segura um instante, tremendo, e sai num tranco
            if (t_fase < 0.12f) { v->giro += v->spin * dt * 0.2f; continue; }
            v->assina_som |= 4;
            poeira_solta_ac(v->x, v->y, PO_NADA, 0, 0.6f, 0, 0);
            treme(1.5f, 0.08f);
        }
        v->x += v->vx * dt;
        v->y += v->vy * dt;
        v->giro += v->spin * dt;
        float atrito = 1.0f - atr * dt;
        v->vx *= atrito; v->vy *= atrito;
        v->spin *= as == AS_PIAO ? 1.0f - atr * 0.3f * dt : atrito;   // o Piao perde o giro devagar
        float v0 = sqrtf(v->vx * v->vx + v->vy * v->vy);
        if (as == AS_VOLTA && v0 > 1) {                                // o Bumerangue: reto um pouco, depois faz a volta (um arco de raio 45 px, ate ~290 graus) e vem para quem lancou
            float ds = v0 * dt;
            if (v->andou > 60 && v->girou < 5.1f) {
                float th = ds / 45 * v->curva, c = cosf(th), sn = sinf(th);
                float nvx = v->vx * c - v->vy * sn, nvy = v->vx * sn + v->vy * c;
                v->vx = nvx; v->vy = nvy;
                v->girou += fabsf(th);
            }
        }
        if (as == AS_RAJADA && v0 > 80) {                              // a Ventania: uma rajada de lado, com o sopro
            float a = v->t_voa >= RAJADA_T0 && v->t_voa < RAJADA_T1 ? 1100 : 0;   // no meio do caminho, quando ele ja perdeu forca
            v->vx += v->vento_x * a * dt; v->vy += v->vento_y * a * dt;
            if (a > 0 && !v->fantasma && !(v->assina_som & 1)) { v->assina_som |= 1; som_toca(SOM_SOPRO); }
        }
        if (as == AS_DESLIZA && v->passo_as < 3 && v->t_voa >= TRENO_SINO[v->passo_as] && !v->fantasma) {   // o Treno: o guizo, baixinho, 2 ou 3 vezes pelo caminho
            static const int8_t TOM[3] = { 0, 2, -1 };
            if (v0 > 60) som_toca_tom(SOM_TRENO_SINO, TOM[v->passo_as]);
            v->passo_as = v0 > 60 ? v->passo_as + 1 : 3;              // devagar, ja nao toca mais
        }
        if (as == AS_PIAO && v0 > 1) {                                 // o Piao: vai puxando para o lado do giro
            float a = fminf(420 / v0, 3.5f) * dt * (v->spin >= 0 ? 1 : -1);
            float nvx = v->vx - v->vy * a, nvy = v->vy + v->vx * a, k = v0 / fmaxf(1e-3f, sqrtf(nvx * nvx + nvy * nvy));
            v->vx = nvx * k; v->vy = nvy * k;
        }
        if (as == AS_ONDA && v0 > 1) {                                 // a Onda: serpenteia, com a mesma onda pelo caminho todo
            float ds = v0 * dt, k = 6.2832f / 140;
            bool borda = v->x < MESA_X0 + 40 + R_DADO || v->x > MESA_X1 - 40 - R_DADO || v->y < MESA_Y0 + 40 + R_DADO || v->y > MESA_Y1 - 40 - R_DADO;
            float th = borda ? 0 : 0.8f * k * cosf(k * v->andou) * ds * v->curva, c = cosf(th), sn = sinf(th);
            float nvx = v->vx * c - v->vy * sn, nvy = v->vx * sn + v->vy * c;
            v->vx = nvx; v->vy = nvy;
        }
        if (as == AS_ATRAI && v0 > 1) {                                // o Buraco Negro: espirala, cada vez mais fechado
            float R = fmaxf(18, 110 - v->andou * 0.35f), th = v0 * dt / R * v->curva, c = cosf(th), sn = sinf(th);
            float nvx = v->vx * c - v->vy * sn, nvy = v->vx * sn + v->vy * c;
            v->vx = nvx; v->vy = nvy;
        }
        if (as == AS_DESLIZA && v0 > 20)                               // o Treno: a frente acompanha o caminho (pelo lado mais curto)
            v->giro += remainderf(atan2f(v->vy, v->vx) + 1.5708f - v->giro, 6.2832f) * fminf(1, 8 * dt);
        v->andou += v0 * dt;                                           // o caminho andado (o reflexo corre por ele)
        if (as == AS_GALOPE && !v->fantasma) {                         // a Rena: tres saltos longos, o casco batendo em cada um
            int k = (int)(v->andou / GALOPE_L);
            if (k > v->passo_as && k <= 3) {
                v->passo_as = (uint8_t)k;
                som_toca(SOM_AS_CASCO);
                poeira_solta_ac(v->x, v->y, PO_NADA, 0, 0.35f, 0, 0);
            }
        }

        const float r = R_DADO + 2;
        int borda = moeda ? d2_bate(v->tipo) : ac->som_bate;
        float bate = 0, bx = 0, by = 0;                                // a batida mais forte, e onde (as faiscas do metal)
        if (v->x < MESA_X0 + r) { v->x = MESA_X0 + r; estala(fabsf(v->vx), borda); bate = fabsf(v->vx); bx = MESA_X0 + 2; by = v->y; v->vx = -v->vx * quica; v->spin = -v->spin; }
        if (v->x > MESA_X1 - r) { v->x = MESA_X1 - r; estala(fabsf(v->vx), borda); bate = fabsf(v->vx); bx = MESA_X1 - 3; by = v->y; v->vx = -v->vx * quica; v->spin = -v->spin; }
        if (v->y < MESA_Y0 + r) { v->y = MESA_Y0 + r; estala(fabsf(v->vy), borda); bate = fabsf(v->vy); bx = v->x; by = MESA_Y0 + 2; v->vy = -v->vy * quica; }
        if (v->y > MESA_Y1 - r) { v->y = MESA_Y1 - r; estala(fabsf(v->vy), borda); bate = fabsf(v->vy); bx = v->x; by = MESA_Y1 - 3; v->vy = -v->vy * quica; }
        if (!moeda && cl == AC_METAL && bate > 250) poeira_solta_ac(bx, by, PO_FAISCA, 0, 0, 0, 0);
        if (as == AS_GELEIA && bate > 120) {                          // a Gelatina: achata contra a borda e treme
            v->t_bate = 0.001f;
            v->eixo_bate = (bx == MESA_X0 + 2 || bx == MESA_X1 - 3) ? 0 : 1;
            if (!v->fantasma) som_toca_tom(SOM_GELATINA, 5);
        }

        float vel = sqrtf(v->vx * v->vx + v->vy * v->vy);
        if (vel > 20) { v->dir_x = v->vx / vel; v->dir_y = v->vy / vel; }   // para onde rolava (o rastro do gelo)
        v->t_face -= dt;
        // A hora da verdade: quase parado, o dado hesita na quina, balancando,
        // e a face troca cada vez mais devagar antes de deitar.
        if ((vel < para || t_fase > 6.0f) && v->hesita > 0) {
            if (v->hesita >= HESITA_T) v->giro_h = v->giro;
            v->hesita -= dt;
            float q = fmaxf(0, v->hesita / HESITA_T);
            v->vx = v->vy = v->spin = 0;
            v->giro = v->giro_h + 0.2f * q * sinf((1 - q) * 22);
            if (v->t_face <= 0) {
                v->face = face_v(v->tipo, v->valor);
                v->t_face = 0.025f + (1 - q) * 0.08f;
            }
            if (v->hesita > 0) continue;
            v->hesita = -1;
        }
        if (v->t_face <= 0) {
            v->face = face_v(v->tipo, v->valor);
            v->t_face = 0.04f + (1.0f - vel / 680.0f) * 0.12f;
            // O lampejo: a face nova passa pela luz; rolando, no maximo um a cada 0,15 s.
            int lp = moeda ? (acab_d2(v->tipo) == AC_METAL ? LP_ESTRELA : LP_NADA) : ac->lampejo;   // a moeda de metal girando tambem
            if (lp && vel > 90 && (v->t_lampejo < 0 || t_fase - v->t_lampejo >= 0.15f)) v->t_lampejo = t_fase;
            if ((as == AS_ESPINHO || as == AS_TAMBOR) && !v->fantasma && vel > 60 && (v->t_tique < 0 || t_fase - v->t_tique >= (as == AS_ESPINHO ? 0.07f : 0.05f))) {
                v->t_tique = t_fase;
                som_toca(as == AS_ESPINHO ? SOM_AS_ESPINHO : SOM_AS_TAMBOR);
                if (as == AS_ESPINHO) {                                    // os espinhos soltam um fiapo atras
                    uint32_t h = hash2((int)(v->andou * 7), (int)(t_fase * 100));
                    float lado = ((int)(h % 17) - 8) * 1.2f;
                    fiapo_poe(v->x - v->dir_x * R_DADO * 0.9f - v->dir_y * lado, v->y - v->dir_y * R_DADO * 0.9f + v->dir_x * lado + 4,
                              C_BARRA, (int)(h >> 5) % 3);            // o fiapo quase preto, o mesmo em toda mesa
                }
            }
        }
        if (vel < para || t_fase > 6.0f) {
            v->parado = true;
            assenta(v);
            v->face = v->valor;
            som_toca(moeda ? d2_pousa(v->tipo) : som_pouso_voo(v));
        }
    }
    // Dados se empurram quando se encontram.
    for (int a = 0; a < n_voo; a++)
        for (int b = a + 1; b < n_voo; b++) {
            voo_t *p = &voo[a], *q = &voo[b];
            float dx = q->x - p->x, dy = q->y - p->y;
            float d = sqrtf(dx * dx + dy * dy);
            const float D = 2 * R_DADO + 4;
            if (d >= D || d < 0.01f) continue;
            float nx = dx / d, ny = dy / d, meio = (D - d) / 2;
            p->x -= nx * meio; p->y -= ny * meio;
            q->x += nx * meio; q->y += ny * meio;
            float rv = (q->vx - p->vx) * nx + (q->vy - p->vy) * ny;
            if (rv < 0) {
                float imp = -rv * 0.8f;
                const acabamento_t *ap = &ACAB[acab_de(p->tipo, p->dono)], *aq = &ACAB[acab_de(q->tipo, q->dono)];
                bool mp = TIPO[p->tipo].lados == 2, mq = TIPO[q->tipo].lados == 2;   // a moeda soa como moeda
                estala(imp, mp ? d2_bate(p->tipo) : mq ? d2_bate(q->tipo) : (ap->dureza >= aq->dureza ? ap : aq)->som_bate_dado);
                if (imp > 250 && !mp && !mq && (ap == &ACAB[AC_METAL] || aq == &ACAB[AC_METAL]))
                    poeira_solta_ac((p->x + q->x) / 2, (p->y + q->y) / 2, PO_FAISCA, 0, 0, 0, 0);
                p->vx -= imp * nx; p->vy -= imp * ny;
                q->vx += imp * nx; q->vy += imp * ny;
                if (p->parado || q->parado) { p->parado = q->parado = false; }
            }
        }
    return todos;
}

// A mesa: trilho de madeira com filete de latao e o feltro, mais escuro nas
// bordas. Nao muda nunca: e pintada uma vez e copiada a cada quadro.
static uint16_t mesa_pronta[GFX_W * GFX_H];
static bool mesa_feita;

static uint32_t ruido_xy(int x, int y)
{
    uint32_t h = (uint32_t)x * 374761393u + (uint32_t)y * 668265263u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return h ^ (h >> 16);
}

// Os andares do cassino: no Desafiante, cada dificuldade e um andar mais
// chique, e a mesa mostra isso nos acabamentos (0 = terreo, a mesa de sempre).
static int mesa_andar, mesa_andar_feito = -1;
#define C_RUBI     RGB(190, 56, 60)
#define C_DIAMANTE RGB(168, 204, 230)

// Tacha de metal: um botao com brilho em cima e sombra embaixo.
static void tacha(int x, int y, uint16_t m)
{
    gfx_disco(x + 1, y + 1, 2, C_SOMBRA);
    gfx_disco(x, y, 2, m);
    gfx_pixel(x - 1, y - 1, gfx_mistura(m, C_BRANCO, 55));
    gfx_pixel(x + 1, y + 1, gfx_mistura(m, C_SOMBRA, 45));
}

// Pedra lapidada em losango, com aro de ouro e um ponto de luz.
static void pedra(int x, int y, uint16_t g)
{
    for (int d = -4; d <= 4; d++) {
        int w = 4 - (d < 0 ? -d : d);
        gfx_rect(x - w, y + d, 2 * w + 1, 1, C_OURO);
    }
    for (int d = -3; d <= 3; d++) {
        int w = 3 - (d < 0 ? -d : d);
        gfx_rect(x - w, y + d, 2 * w + 1, 1, d < 0 ? gfx_mistura(g, C_BRANCO, 25) : g);
    }
    gfx_pixel(x - 1, y - 2, C_BRANCO);
}

// Filete fino no feltro, a `in` pixels da borda, com os cantos recortados
// para dentro (um quarto de circulo) nos andares de ouro em diante.
static void filete(int in, uint16_t c, bool recorte)
{
    int a = MESA_X0 + in, b = MESA_X1 - 1 - in, t = MESA_Y0 + in, u = MESA_Y1 - 1 - in;
    int r = recorte ? 7 : 0;
    gfx_rect(a + r, t, b - a - 2 * r + 1, 1, c);
    gfx_rect(a + r, u, b - a - 2 * r + 1, 1, c);
    gfx_rect(a, t + r, 1, u - t - 2 * r + 1, c);
    gfx_rect(b, t + r, 1, u - t - 2 * r + 1, c);
    if (!recorte) return;
    for (int i = 0; i <= 16; i++) {                     // quarto de circulo para dentro
        float q = i * 0.09817f;                         // 0 a 90 graus
        int dx = (int)(cosf(q) * r + 0.5f), dy = (int)(sinf(q) * r + 0.5f);
        gfx_pixel(a + dx, t + dy, c);
        gfx_pixel(b - dx, t + dy, c);
        gfx_pixel(a + dx, u - dy, c);
        gfx_pixel(b - dx, u - dy, c);
    }
}

// ---------------------------------------------------------------------------
// Os enfeites dos estilos novos. O que mexe (estrelas que cintilam, o
// pisca-pisca, o led que respira) troca de quadro no ritmo dos retratos e e
// pintado direto na mesa pronta: o fundo de cada coisa que mexe fica
// guardado para voltar no quadro seguinte.
// ---------------------------------------------------------------------------
#define ANIMA_PASSO 0.24f                // um quadro, como os retratos
#define ANIMA_MAX   128
#define ANIMA_POOL  12000
typedef struct { int16_t x, y; uint8_t w, h, tipo, cor; uint16_t de; } anima_t;
enum { AN_ESTRELA, AN_LAMPADA, AN_REFLEXO, AN_FLOCO, AN_FOGOS };
static anima_t anima[ANIMA_MAX];
static int n_anima, anima_usado;
static uint16_t anima_fundo[ANIMA_POOL];

// Um enfeite que mexe, na caixa (x, y, w, h): so mesa_anima o desenha.
static void anima_poe(int x, int y, int w, int h, int tipo, int cor)
{
    if (n_anima >= ANIMA_MAX || anima_usado + w * h > ANIMA_POOL) return;
    anima[n_anima++] = (anima_t){ (int16_t)x, (int16_t)y, (uint8_t)w, (uint8_t)h, (uint8_t)tipo, (uint8_t)cor,
                                  (uint16_t)anima_usado };
    anima_usado += w * h;
}
// Com a mesa inteira pintada: o fundo de cada caixa, para voltar a cada quadro.
static void anima_guarda(void)
{
    const uint16_t *fb = display_fb();
    for (int k = 0; k < n_anima; k++) {
        const anima_t *a = &anima[k];
        for (int j = 0; j < a->h; j++)
            for (int i = 0; i < a->w; i++) {
                int xx = a->x + i, yy = a->y + j;
                anima_fundo[a->de + j * a->w + i] = xx >= 0 && xx < GFX_W && yy >= 0 && yy < GFX_H ? fb[yy * GFX_W + xx] : 0;
            }
    }
}
static void anima_volta(const anima_t *a, uint16_t *fb)
{
    for (int j = 0; j < a->h; j++)
        for (int i = 0; i < a->w; i++) {
            int xx = a->x + i, yy = a->y + j;
            if (xx >= 0 && xx < GFX_W && yy >= 0 && yy < GFX_H) fb[yy * GFX_W + xx] = anima_fundo[a->de + j * a->w + i];
        }
}

// Uma estrela de quatro pontas: o miolo e os bracos (b de comprimento), do
// claro para o fraco.
static void estrela4(int x, int y, int b, uint16_t miolo, uint16_t braco, uint16_t ponta)
{
    gfx_pixel(x, y, miolo);
    for (int k = 1; k <= b; k++) {
        uint16_t c = k == b && b > 1 ? ponta : braco;
        gfx_pixel(x - k, y, c); gfx_pixel(x + k, y, c);
        gfx_pixel(x, y - k, c); gfx_pixel(x, y + k, c);
    }
}

// O ceu de Galaxias: a Via Lactea em nevoa, atravessando a mesa torta, e as
// estrelas - muitas fracas, poucas claras, umas mais quentes, outras mais
// frias, mais juntas dentro da faixa. Algumas grandes cintilam.
static void pinta_galaxia(void)
{
    static const uint8_t BAYER[4][4] = { { 0, 8, 2, 10 }, { 12, 4, 14, 6 }, { 3, 11, 1, 9 }, { 15, 7, 13, 5 } };
    float cx = (MESA_X0 + MESA_X1) / 2.0f, cy = (MESA_Y0 + MESA_Y1) / 2.0f;
    for (int y = MESA_Y0; y < MESA_Y1; y++)
        for (int x = MESA_X0; x < MESA_X1; x++) {
            float t = (x - cx) / 300.0f;
            float meio = cy - 0.30f * (x - cx) + sinf(t * 2.6f + 0.6f) * 16;
            float d = fabsf(y - meio) / (40 + 14 * sinf(t * 3.7f + 1.1f));
            float n = 0.55f * ruido(x / 41.0f, y / 19.0f) + 0.30f * ruido(x / 13.0f + 7, y / 7.0f);
            float dens = 1.0f - d + n * 0.7f;
            if (dens <= 0.05f) continue;
            float v = dens * 2.2f;
            int i = (int)v;
            if ((v - i) * 16 > BAYER[y & 3][x & 3]) i++;
            if (i <= 0) continue;
            uint16_t c;
            if (i == 1) c = GAL_NEVOA[0];
            else if (i == 2) c = ruido(x / 57.0f + 3, y / 31.0f) > 0.05f ? GAL_NEVOA[1] : GAL_NEVOA[2];
            else c = GAL_NEVOA[3];
            gfx_pixel(x, y, c);
        }
    // As estrelas: a chance sobe dentro da faixa.
    for (int y = MESA_Y0 + 2; y < MESA_Y1 - 2; y++)
        for (int x = MESA_X0 + 2; x < MESA_X1 - 2; x++) {
            float t = (x - cx) / 300.0f;
            float meio = cy - 0.30f * (x - cx) + sinf(t * 2.6f + 0.6f) * 16;
            bool faixa = fabsf(y - meio) < 34;
            uint32_t h = ruido_xy(x * 7 + 3, y * 13 + 5);
            uint32_t q = h % (faixa ? 66u : 160u);
            if (q) continue;
            uint32_t k = (h >> 8) % 100;
            if (k < 62) gfx_pixel(x, y, GAL_ESTRELA[0]);
            else if (k < 84) gfx_pixel(x, y, GAL_ESTRELA[1]);
            else if (k < 91) gfx_pixel(x, y, GAL_ESTRELA[2]);
            else if (k < 96) gfx_pixel(x, y, GAL_ESTRELA[3]);
            else {                                       // a clara, com uma cruz miuda e apagada
                gfx_pixel(x, y, GAL_ESTRELA[4]);
                gfx_pixel(x - 1, y, GAL_ESTRELA[0]); gfx_pixel(x + 1, y, GAL_ESTRELA[0]);
                gfx_pixel(x, y - 1, GAL_ESTRELA[0]); gfx_pixel(x, y + 1, GAL_ESTRELA[0]);
            }
        }
    // As grandes, que cintilam: espalhadas, longe da borda.
    for (int i = 0; i < 11; i++) {
        uint32_t h = ruido_xy(i * 97 + 11, i * 31 + 7);
        int x = MESA_X0 + 18 + (int)(h % (uint32_t)(MESA_X1 - MESA_X0 - 36));
        int y = MESA_Y0 + 14 + (int)((h >> 12) % (uint32_t)(MESA_Y1 - MESA_Y0 - 28));
        anima_poe(x - 3, y - 3, 7, 7, AN_ESTRELA, (uint8_t)(h >> 24) & 1);
    }
}

// Uma lampada do pisca-pisca: o soquete e o vidro (2 x 3); acesa, com um
// brilho em volta e um ponto de luz.
static void lampada(int x, int y, int c, bool acesa)
{
    if (acesa) {
        gfx_pixel(x - 1, y, NATAL_BRILHO[c]); gfx_pixel(x + 2, y, NATAL_BRILHO[c]);
        gfx_pixel(x - 1, y + 1, NATAL_BRILHO[c]); gfx_pixel(x + 2, y + 1, NATAL_BRILHO[c]);
        gfx_pixel(x, y + 2, NATAL_BRILHO[c]); gfx_pixel(x + 1, y + 2, NATAL_BRILHO[c]);
    }
    gfx_rect(x, y - 2, 2, 1, NATAL_FIO);
    gfx_rect(x, y - 1, 2, 3, acesa ? NATAL_ACESA[c] : NATAL_APAGADA[c]);
    if (acesa) gfx_pixel(x, y - 1, C_BRANCO);
}

// Uma folha de azevinho de comprimento n, a partir de (x, y), deitada (dx)
// ou em pe (dy): a nervura escura no meio, a metade de cima mais clara e as
// pontas da borda saindo de um lado e do outro.
static void folha_azevinho(int x, int y, int dx, int dy, int n)
{
    for (int i = 0; i < n; i++) {
        float q = (i + 0.5f) / n;
        int w = (int)lroundf(sinf(q * 3.1416f) * 2.4f);
        int pico = i > 1 && i < n - 1 && i % 3 == 1 ? ((i / 3) & 1 ? 1 : -1) : 0;   // as pontas
        for (int k = -w - (pico < 0); k <= w + (pico > 0); k++) {
            int px = x + dx * i + dy * k, py = y + dy * i + dx * k;
            gfx_pixel(px, py, k == 0 ? NATAL_FOLHA[0] : k < 0 ? NATAL_FOLHA[2] : NATAL_FOLHA[1]);
        }
    }
}

// Uma bolinha de azevinho (4 x 4), com o brilho no alto.
static void bolinha(int x, int y)
{
    gfx_rect(x + 1, y, 2, 4, C_VERMELHO);
    gfx_rect(x, y + 1, 4, 2, C_VERMELHO);
    gfx_pixel(x + 3, y + 2, NATAL_FITA[1]); gfx_pixel(x + 2, y + 3, NATAL_FITA[1]);
    gfx_pixel(x + 1, y + 1, C_ROSA);
}

// O raminho do canto (x, y) da moldura: uma folha correndo na borda de cima
// e outra na do lado, para dentro (sx, sy = +-1), e tres bolinhas no canto.
static void azevinho(int x, int y, int sx, int sy)
{
    folha_azevinho(x + 3 * sx, y + 1 * sy, sx, 0, 12);
    folha_azevinho(x + 1 * sx, y + 3 * sy, 0, sy, 12);
    bolinha(x + (sx > 0 ? 1 : -4), y + (sy > 0 ? 1 : -4));
    bolinha(x + (sx > 0 ? 5 : -8), y + (sy > 0 ? 2 : -5));
    bolinha(x + (sx > 0 ? 2 : -5), y + (sy > 0 ? 5 : -8));
}

// Um floco de neve: seis bracos curtos, a ponta mais apagada.
static void floco(int x, int y, uint16_t c)
{
    gfx_pixel(x, y, c);
    for (int k = 1; k <= 2; k++) {
        uint16_t b = k == 2 ? NATAL_NEVE[1] : c;
        gfx_pixel(x - k, y, b); gfx_pixel(x + k, y, b);
        gfx_pixel(x, y - k, b); gfx_pixel(x, y + k, b);
    }
    gfx_pixel(x - 1, y - 1, NATAL_NEVE[1]); gfx_pixel(x + 1, y + 1, NATAL_NEVE[1]);
    gfx_pixel(x + 1, y - 1, NATAL_NEVE[1]); gfx_pixel(x - 1, y + 1, NATAL_NEVE[1]);
}

// O Natal: uma fita de veludo vinho com filete de ouro no lugar da moldura,
// com o pisca-pisca correndo nela, e azevinho nos cantos (na mesa Led, a fita
// de led fica e o Natal so enfeita o feltro); no feltro, neve amontoada nos
// cantos de baixo e uns flocos, longe do meio.
static void natal_fita(int a, int b, int t, int u)
{
    for (int k = 0; k < 5; k++) {
        bool ouro = k == 0 || k == 4;
        uint16_t claro = ouro ? (k == 0 ? C_LATAO : C_LATAO_ESC) : k == 1 ? NATAL_FITA[2] : k == 2 ? NATAL_FITA[1] : NATAL_FITA[0];
        uint16_t escuro = ouro ? (k == 0 ? C_LATAO_ESC : C_LATAO) : k == 1 ? NATAL_FITA[0] : NATAL_FITA[1];
        gfx_rect(a + k, t + k, b - a - 2 * k + 1, 1, claro);      // em cima e a esquerda, a luz
        gfx_rect(a + k, t + k, 1, u - t - 2 * k + 1, claro);
        gfx_rect(a + k, u - k, b - a - 2 * k + 1, 1, escuro);     // embaixo e a direita, a sombra
        gfx_rect(b - k, t + k, 1, u - t - 2 * k + 1, escuro);
    }
}

// Um monte de neve no canto (cx, cy), crescendo para dentro (dx, dy = +-1).
static void monte_neve(int cx, int cy, int dx, int dy)
{
    for (int j = 0; j < 12; j++)
        for (int i = 0; i < 34; i++) {
            float q = i / 34.0f, alto = 10 * (1 - q * q) + 1.2f * sinf(i * 0.7f);
            if (j > alto) continue;
            uint16_t c = j > alto - 1.2f || j > 2 ? NATAL_NEVE[0] : NATAL_NEVE[1];   // a base na sombra
            if (j > 2 && j < alto - 2 && (i * 3 + j * 5) % 17 == 0) c = NATAL_NEVE[1];
            gfx_pixel(cx + dx * i, cy + dy * j, c);
        }
}

static void pinta_natal(void)
{
    float cx = (MESA_X0 + MESA_X1) / 2.0f, cy = (MESA_Y0 + MESA_Y1) / 2.0f;
    for (int y = MESA_Y0 + 10; y < MESA_Y1 - 10; y++)               // a neve caindo, longe do meio
        for (int x = MESA_X0 + 10; x < MESA_X1 - 10; x++) {
            uint32_t h = ruido_xy(x * 3 + 1, y * 5 + 9);
            float dx = (x - cx) / 300, dy = (y - cy) / 128, d = dx * dx + dy * dy;
            if (d < 0.34f) continue;
            if (h % 1100 == 0) gfx_pixel(x, y, NATAL_NEVE[1]);
            else if (h % 3300 == 1) { gfx_rect(x, y, 2, 2, NATAL_NEVE[1]); gfx_pixel(x, y, NATAL_NEVE[0]); }
            else if (h % 12000 == 2) floco(x, y, NATAL_NEVE[0]);
        }
    monte_neve(MESA_X0, MESA_Y1 - 1, 1, -1);
    monte_neve(MESA_X1 - 1, MESA_Y1 - 1, -1, -1);
    if (estilo_mesa == MS_LED || estilo_mesa == MS_LAREIRA) return;   // a fita de led e a brasa ficam
    int a = MESA_X0 - 5, b = MESA_X1 + 4, t = MESA_Y0 - 5, u = MESA_Y1 + 4;
    natal_fita(a, b, t, u);
    // O pisca-pisca: na fita, uma lampada a cada 14 pixels, na ordem
    // vermelha, dourada, verde e azul, dando a volta na mesa.
    int nl = 0;
    for (int x = a + 16; x < b - 14; x += 14, nl++) anima_poe(x - 1, t, 4, 6, AN_LAMPADA, (uint8_t)(nl % 4));
    for (int y = t + 16; y < u - 14; y += 14, nl++) anima_poe(b - 4, y - 2, 4, 6, AN_LAMPADA, (uint8_t)(nl % 4));
    for (int x = b - 18; x > a + 12; x -= 14, nl++) anima_poe(x - 1, u - 4, 4, 6, AN_LAMPADA, (uint8_t)(nl % 4));
    for (int y = u - 16; y > t + 12; y -= 14, nl++) anima_poe(a + 1, y - 2, 4, 6, AN_LAMPADA, (uint8_t)(nl % 4));
    azevinho(a, t, 1, 1);
    azevinho(b, t, -1, 1);
    azevinho(a, u, 1, -1);
    azevinho(b, u, -1, -1);
}

// O enfeite de um feltro num retalho pequeno (amostras e icones): as
// estrelas e a nevoa do ceu; a fita, o pisca-pisca e a neve do Natal.
static uint16_t xadrez(int x, int y, int i, uint16_t base);
static void retalho_enfeite(int k, int x, int y, int w, int h)
{
    if (k == FT_XADREZ) {                        // o xadrez, menor: meio sett
        for (int j = 0; j < h; j++)
            for (int i = 0; i < w; i++) {
                int sx = i * 2 + 4, sy = j * 2 + 10;
                gfx_pixel(x + i, y + j, xadrez(sx, sy, 0, FELTROS[k].tons[3]));
            }
        return;
    }
    if (k == FT_NOITE_FELIZ) {                   // a neve: pontinhos e uns flocos
        for (int j = 1; j < h - 1; j++)
            for (int i = 1; i < w - 1; i++) {
                uint32_t q = ruido_xy(i * 5 + 1, j * 11 + 3) % 40;
                if (q == 0) gfx_pixel(x + i, y + j, NOITE_NEVE[(ruido_xy(i, j) >> 7) % 3 ? 0 : 1]);
            }
        if (w >= 20) { floco(x + w / 3, y + h / 3, NOITE_NEVE[1]); floco(x + w * 3 / 4, y + h * 2 / 3, NOITE_NEVE[1]); }
        return;
    }
    if (k == FT_REVEILLON) {                     // o filete de ouro e um fogo no canto
        gfx_moldura(x + 1, y + 1, w - 2, h - 2, 1, FOGOS_TOM[3]);
        if (w >= 20) {
            int cx = x + w / 3, cy = y + h / 2 - 2;
            for (int a2 = 0; a2 < 12; a2++) {
                float an = a2 * 0.5236f;
                gfx_pixel(cx + (int)lroundf(cosf(an) * 6), cy + (int)lroundf(sinf(an) * 6), FOGOS_TOM[1]);
                gfx_pixel(cx + (int)lroundf(cosf(an) * 3), cy + (int)lroundf(sinf(an) * 3), FOGOS_TOM[2]);
            }
            gfx_pixel(cx, cy, FOGOS_TOM[0]);
            gfx_pixel(x + w * 3 / 4, y + h / 3, FOGOS_TOM[2]);
            gfx_pixel(x + w * 2 / 3, y + h * 3 / 4, FOGOS_TOM[3]);
        } else gfx_pixel(x + w / 2, y + h / 2, FOGOS_TOM[1]);
        return;
    }
    if (k == FT_GALAXIA) {
        for (int j = 0; j < h; j++)
            for (int i = 0; i < w; i++) {
                float d = fabsf(j - h * 0.5f + (i - w * 0.5f) * 0.35f) / (h * 0.28f);
                if (d < 1 && ((i + j) & 1 || d < 0.45f)) gfx_pixel(x + i, y + j, d < 0.45f ? GAL_NEVOA[1] : GAL_NEVOA[0]);
                uint32_t q = ruido_xy(i * 7 + 3, j * 13 + 5) % 23;
                if (q == 0) gfx_pixel(x + i, y + j, GAL_ESTRELA[(ruido_xy(i, j) >> 9) % 4]);
            }
        if (w >= 20) estrela4(x + w / 3, y + h / 3, 2, GAL_CINTILA[3], GAL_CINTILA[1], GAL_CINTILA[0]);
    } else if (k == FT_NATAL) {
        gfx_moldura(x, y, w, h, 1, C_LATAO);
        if (w >= 20) {
            gfx_moldura(x + 1, y + 1, w - 2, h - 2, 2, NATAL_FITA[1]);
            gfx_moldura(x + 3, y + 3, w - 6, h - 6, 1, C_LATAO);
            for (int i = 0; i < w - 2; i += 2) gfx_pixel(x + 1 + i, y, NATAL_NEVE[0]);   // neve em cima
            for (int i = 0; i < 4; i++) {                                           // o pisca-pisca
                int lx = x + w / 5 + i * (w * 3 / 5) / 3, ly = y + 7 + (i == 1 || i == 2);
                gfx_rect(lx, ly, 2, 2, NATAL_ACESA[i]);
            }
            floco(x + w * 3 / 4, y + h * 2 / 3, NATAL_NEVE[0]);
        } else {
            gfx_moldura(x + 1, y + 1, w - 2, h - 2, 1, NATAL_FITA[1]);
            gfx_pixel(x + w / 3, y + 3, NATAL_ACESA[0]);
            gfx_pixel(x + w * 2 / 3, y + 3, NATAL_ACESA[1]);
        }
    } else if (k == FT_MAR) {                    // a lua, umas ondas e o reflexo
        int lx = x + w / 4, ly = y + h / 4;
        for (int j = 2; j < h - 1; j += 3)
            for (int i = 1; i < w - 4; i += 6)
                if (ruido_xy(i * 3 + 1, j * 5) % 3 == 0) {
                    gfx_pixel(x + i, y + j, MAR_TOM[0]); gfx_pixel(x + i + 1, y + j - 1, MAR_TOM[0]);
                    gfx_pixel(x + i + 2, y + j, MAR_TOM[0]);
                }
        if (w >= 20) {
            gfx_disco(lx, ly, 3, MAR_TOM[2]);
            for (int j = ly + 6; j < y + h - 1; j += 3) gfx_rect(lx - 1 - (j - ly) / 8, j, 3 + (j - ly) / 4, 1, MAR_TOM[3]);
        } else gfx_rect(lx, ly, 2, 2, MAR_TOM[2]);
    } else if (k == FT_DECO) {                   // o filete e os leques, pequenos
        gfx_moldura(x + 1, y + 1, w - 2, h - 2, 1, C_LATAO_ESC);
        int r = w >= 20 ? 8 : 4;
        static const int SX[4] = { 1, -1, 1, -1 }, SY[4] = { 1, 1, -1, -1 };
        for (int c = 0; c < 4; c++) {
            int ox = SX[c] > 0 ? x + 1 : x + w - 2, oy = SY[c] > 0 ? y + 1 : y + h - 2;
            for (int a2 = 0; a2 <= 8; a2++) {
                float t = a2 * 0.19635f;
                gfx_pixel(ox + SX[c] * (int)lroundf(cosf(t) * r), oy + SY[c] * (int)lroundf(sinf(t) * r), C_LATAO);
                if (a2 % 2 == 0 && r > 4)
                    for (int q = 2; q < r; q += 2) gfx_pixel(ox + SX[c] * (int)lroundf(cosf(t) * q), oy + SY[c] * (int)lroundf(sinf(t) * q), C_LATAO_ESC);
            }
        }
    } else if (k == FT_COURO) {                  // a costura em volta
        int m = w >= 20 ? 3 : 1;
        for (int i = 0; i < w - 2 * m; i++)
            if (i % 4 < 2) { gfx_pixel(x + m + i, y + m, COURO_LINHA[0]); gfx_pixel(x + m + i, y + h - 1 - m, COURO_LINHA[0]); }
        for (int j = 0; j < h - 2 * m; j++)
            if (j % 4 < 2) { gfx_pixel(x + m, y + m + j, COURO_LINHA[0]); gfx_pixel(x + w - 1 - m, y + m + j, COURO_LINHA[0]); }
    } else if (k == FT_LOSANGO) {                // a estampa, um tom acima
        int p = w >= 20 ? 16 : 8;
        for (int j = 0; j < h; j++)
            for (int i = 0; i < w; i++)
                if ((i + 2 * j) % p == 0 || (i - 2 * j + 4096) % p == 0) gfx_pixel(x + i, y + j, FELTROS[k].tons[4]);
    }
}

// O mar a noite: ondinhas espalhadas, a lua no alto a esquerda e o caminho
// do reflexo descendo ate a borda de baixo, em tracos que cintilam
// (mesa_anima), cada vez mais abertos para perto de quem joga.
#define LUA_X (MESA_X0 + 92)
#define LUA_Y (MESA_Y0 + 26)
static void pinta_mar(void)
{
    for (int y = MESA_Y0 + 6; y < MESA_Y1 - 6; y += 7)            // as ondas: um "~" aqui e ali
        for (int x = MESA_X0 + 6; x < MESA_X1 - 10; x += 13) {
            uint32_t h = ruido_xy(x * 5 + 3, y * 7 + 1);
            if (h % 3) continue;
            int ox = x + (int)(h >> 8) % 9, oy = y + (int)(h >> 12) % 4;
            uint16_t c = (h >> 16) % 5 == 0 ? MAR_TOM[1] : MAR_TOM[0];
            gfx_pixel(ox, oy, c); gfx_pixel(ox + 1, oy - 1, c); gfx_pixel(ox + 2, oy - 1, c);
            gfx_pixel(ox + 3, oy, c); gfx_pixel(ox + 4, oy, c);
        }
    for (int j = -12; j <= 12; j++)                                 // o halo da lua, pontilhado, mais ralo para fora
        for (int i = -12; i <= 12; i++) {
            int d = i * i + j * j;
            if (d > 64 && d <= 100 && ((i + j) & 1)) gfx_pixel(LUA_X + i, LUA_Y + j, MAR_TOM[1]);
            else if (d > 100 && d <= 144 && !((i + j) & 3)) gfx_pixel(LUA_X + i, LUA_Y + j, MAR_TOM[0]);
        }
    gfx_disco(LUA_X, LUA_Y, 7, MAR_TOM[2]);
    gfx_pixel(LUA_X - 2, LUA_Y - 1, MAR_TOM[3]); gfx_pixel(LUA_X + 3, LUA_Y + 2, MAR_TOM[3]);
    gfx_pixel(LUA_X + 1, LUA_Y - 3, MAR_TOM[3]); gfx_pixel(LUA_X - 3, LUA_Y + 3, MAR_TOM[3]);
    for (int y = LUA_Y + 16, k = 0; y < MESA_Y1 - 4; y += 4, k++) {  // o reflexo, so as caixas: mesa_anima desenha
        int abre = 5 + (y - LUA_Y) / 14;
        anima_poe(LUA_X - abre, y, 2 * abre + 1, 1, AN_REFLEXO, (uint8_t)k);
    }
}

// O art deco: um filete de ouro velho rente a borda e, em cada canto, um
// leque de arcos e raios finos.
static void leque_deco(int x, int y, int sx, int sy)
{
    for (int a = 0; a <= 24; a++) {
        float t = a * 0.06545f;                                     // 0 a 90 graus
        float ca = cosf(t), sa = sinf(t);
        for (int r = 9; r <= 25; r += 8) gfx_pixel(x + sx * (int)lroundf(ca * r), y + sy * (int)lroundf(sa * r), r == 25 ? C_LATAO : C_LATAO_ESC);
        if (a % 4 == 0)
            for (int r = 4; r < 25; r++) if (r < 8 || r > 10) gfx_pixel(x + sx * (int)lroundf(ca * r), y + sy * (int)lroundf(sa * r), C_LATAO_ESC);
    }
    gfx_rect(x + (sx > 0 ? 0 : -1), y + (sy > 0 ? 0 : -1), 2, 2, C_LATAO);
}
static void pinta_deco(void)
{
    int a = MESA_X0 + 4, b = MESA_X1 - 5, t = MESA_Y0 + 4, u = MESA_Y1 - 5;
    gfx_rect(a + 28, t, b - a - 55, 1, C_LATAO_ESC);
    gfx_rect(a + 28, u, b - a - 55, 1, C_LATAO_ESC);
    gfx_rect(a, t + 28, 1, u - t - 55, C_LATAO_ESC);
    gfx_rect(b, t + 28, 1, u - t - 55, C_LATAO_ESC);
    leque_deco(a, t, 1, 1);
    leque_deco(b, t, -1, 1);
    leque_deco(a, u, 1, -1);
    leque_deco(b, u, -1, -1);
    int m = (a + b) / 2;                                            // no meio de cima e de baixo, um losango
    for (int k = -3; k <= 3; k++) {
        int w = 3 - (k < 0 ? -k : k);
        gfx_rect(m - w, t + k, 2 * w + 1, 1, k == 0 ? C_LATAO : C_LATAO_ESC);
        gfx_rect(m - w, u + k, 2 * w + 1, 1, k == 0 ? C_LATAO : C_LATAO_ESC);
    }
}

// O couro: a costura em volta, tracos de linha com o furo escuro no fim e um
// vinco por fora.
static void pinta_costura(void)
{
    int a = MESA_X0 + 6, b = MESA_X1 - 7, t = MESA_Y0 + 6, u = MESA_Y1 - 7;
    gfx_rect(a - 2, t - 2, b - a + 5, 1, C_SOMBRA);                 // o vinco
    gfx_rect(a - 2, u + 2, b - a + 5, 1, C_FELTRO2);
    gfx_rect(a - 2, t - 2, 1, u - t + 5, C_SOMBRA);
    gfx_rect(b + 2, t - 2, 1, u - t + 5, C_FELTRO2);
    for (int x = a; x <= b; x++) {
        int q = (x - a) % 6;
        uint16_t c = q < 4 ? COURO_LINHA[0] : q == 4 ? COURO_LINHA[1] : 0;
        if (c) { gfx_pixel(x, t, c); gfx_pixel(x, u, c); }
    }
    for (int y = t; y <= u; y++) {
        int q = (y - t) % 6;
        uint16_t c = q < 4 ? COURO_LINHA[0] : q == 4 ? COURO_LINHA[1] : 0;
        if (c) { gfx_pixel(a, y, c); gfx_pixel(b, y, c); }
    }
}

// A fita de led da mesa Led, na forca k (0 a 4): tres pixels no lugar da
// moldura, o do meio com os leds acesos a cada 3 pixels, e o halo na laca.
// No pico (4) tudo sobe mais um tom: o led mais aceso, puxando para o rosa.
static void fita_led(int k)
{
    int x = MESA_X0, y = MESA_Y0, w = MESA_X1 - MESA_X0, h = MESA_Y1 - MESA_Y0;
    int c = k >= 4 ? k + 1 : k, q = c + 1 < LED_N ? c + 1 : LED_N - 1;
    gfx_moldura(x - 8, y - 8, w + 16, h + 16, 1, LED_HALO[c > 0 ? c - 1 : 0]);
    gfx_moldura(x - 7, y - 7, w + 14, h + 14, 1, LED_HALO[q]);
    gfx_moldura(x - 6, y - 6, w + 12, h + 12, 1, LED_TOM[c]);
    gfx_moldura(x - 5, y - 5, w + 10, h + 10, 1, LED_TOM[q]);
    gfx_moldura(x - 4, y - 4, w + 8, h + 8, 1, LED_TOM[c]);
    gfx_moldura(x - 3, y - 3, w + 6, h + 6, 1, LED_HALO[q]);
    gfx_moldura(x - 2, y - 2, w + 4, h + 4, 2, C_SOMBRA);
    uint16_t chip = LED_TOM[c + 2 < LED_N ? c + 2 : LED_N - 1];
    for (int i = x - 5; i < x + w + 5; i += 3) { gfx_pixel(i, y - 5, chip); gfx_pixel(i, y + h + 4, chip); }
    for (int j = y - 2; j < y + h + 3; j += 3) { gfx_pixel(x - 5, j, chip); gfx_pixel(x + w + 4, j, chip); }
}

// A forca do led no quadro q: respira devagar, um ciclo a cada 20 quadros.
static int led_forca(int q) { return (int)lroundf((sinf(q * 6.2832f / 20) + 1) * 2); }

// O xadrez escoces (sett de 64), discreto: a faixa larga verde, apagada, e
// um fio so um pouco mais claro que o feltro, nos dois sentidos; onde o verde
// cruza o vermelho, o tom de mistura; o fio, em sarja (um pixel de cada
// sentido). i: o tom do feltro ali (0 o claro do meio, 2 o escuro da beira);
// base: a cor dele.
static int faixa_xadrez(int p)
{
    p %= 64;
    return p < 16 ? 1 : p == 40 ? 2 : 0;                 // 0 vermelho, 1 verde, 2 fio
}
static uint16_t xadrez(int x, int y, int i, uint16_t base)
{
    int fx = faixa_xadrez(x + 8), fy = faixa_xadrez(y + 26);
    int f = ((x + y) & 1) ? fx : fy;                     // a sarja: o fio da vez
    if (f == 2) return XADREZ_FIO[i == 0];
    int o = f == fx ? fy : fx;                           // o outro sentido, por baixo
    if (o == 2) o = 0;
    if (f == 1 && o == 1) return XADREZ_VERDE[2 - i];
    if (f == 1 || o == 1) return XADREZ_MISTO[2 - i];
    return base;
}

// A Noite Feliz: neve fraquinha parada ao longe e flocos caindo devagar,
// cada um na sua coluna (mesa_anima).
static void pinta_noite_feliz(void)
{
    for (int y = MESA_Y0 + 3; y < MESA_Y1 - 3; y++)
        for (int x = MESA_X0 + 3; x < MESA_X1 - 3; x++) {
            uint32_t h = ruido_xy(x * 5 + 11, y * 3 + 2);
            if (h % 520 == 0) gfx_pixel(x, y, NOITE_NEVE[0]);
        }
    for (int i = 0; i < 22; i++) {
        uint32_t h = ruido_xy(i * 71 + 5, i * 13 + 3);
        int x = MESA_X0 + 12 + (int)(h % (uint32_t)(MESA_X1 - MESA_X0 - 24));
        int alto = 70 + (int)((h >> 10) % 70), y = MESA_Y0 + 4 + (int)((h >> 18) % (uint32_t)(MESA_Y1 - MESA_Y0 - alto - 8));
        anima_poe(x - 2, y, 5, alto, AN_FLOCO, i);
    }
}

// O Reveillon: um filete de ouro velho rente a borda, pontinhos de ouro aqui
// e ali e, nos quatro cantos, fogos pequenos, um de cada vez.
#define FOGOS_LADO 45
static void pinta_reveillon(void)
{
    int a = MESA_X0 + 5, b = MESA_X1 - 6, t = MESA_Y0 + 5, u = MESA_Y1 - 6;
    gfx_rect(a, t, b - a + 1, 1, FOGOS_TOM[3]); gfx_rect(a, u, b - a + 1, 1, FOGOS_TOM[3]);
    gfx_rect(a, t, 1, u - t + 1, FOGOS_TOM[3]); gfx_rect(b, t, 1, u - t + 1, FOGOS_TOM[3]);
    for (int y = MESA_Y0 + 8; y < MESA_Y1 - 8; y++)
        for (int x = MESA_X0 + 8; x < MESA_X1 - 8; x++) {
            uint32_t h = ruido_xy(x * 9 + 4, y * 7 + 1);
            if (h % 900 == 0) gfx_pixel(x, y, FOGOS_TOM[(h >> 12) % 3 ? 3 : 2]);
        }
    static const int SX[4] = { 0, 1, 0, 1 }, SY[4] = { 0, 0, 1, 1 };
    for (int c = 0; c < 4; c++) {
        int x = SX[c] ? MESA_X1 - 10 - FOGOS_LADO : MESA_X0 + 10, y = SY[c] ? MESA_Y1 - 8 - FOGOS_LADO : MESA_Y0 + 8;
        anima_poe(x, y, FOGOS_LADO, FOGOS_LADO, AN_FOGOS, c == 0 ? 0 : c == 3 ? 1 : c == 1 ? 2 : 3);
    }
}
// Um quadro (f, de 0 a 25) do fogo na caixa a: a faisca subindo do pe da
// caixa, o estouro que abre em raios e cai um pouco, e o resto apagando.
static void fogos_quadro(const anima_t *a, int f)
{
    int cx = a->x + a->w / 2, base = a->y + a->h - 2, cy = a->y + a->h / 2 - 2;
    if (f < 4) {                                         // a faisca subindo, com um rastro curto
        int y = base - (base - cy) * (f + 1) / 4;
        gfx_pixel(cx, y, FOGOS_TOM[0]);
        gfx_pixel(cx, y + 1, FOGOS_TOM[2]);
        gfx_pixel(cx, y + 2, FOGOS_TOM[3]);
        return;
    }
    int k = f - 4;                                       // o estouro: 8 quadros
    if (k >= 8) return;
    float r = 4 + k * 2.2f;
    int tom = k < 2 ? 0 : k < 4 ? 1 : k < 6 ? 2 : 3;
    for (int i = 0; i < 12; i++) {
        float an = i * 0.5236f + 0.26f;
        int px = cx + (int)lroundf(cosf(an) * r), py = cy + (int)lroundf(sinf(an) * r) + k * k / 8;   // cai um pouco
        gfx_pixel(px, py, FOGOS_TOM[tom]);
        if (k < 5) gfx_pixel(cx + (int)lroundf(cosf(an) * r * 0.7f), cy + (int)lroundf(sinf(an) * r * 0.7f) + k * k / 8,
                             FOGOS_TOM[tom + 1 < 4 ? tom + 1 : 3]);
    }
    if (k == 0) gfx_rect(cx - 1, cy - 1, 3, 3, FOGOS_TOM[0]);
}

// A lareira: tijolinho em volta do feltro (fiadas de 4 com o rejunte, a
// junta desencontrada, um tijolo ou outro mais claro).
static void tijolos(int x0, int y0, int x1, int y1)
{
    const uint16_t *pm = MESAS[MS_LAREIRA].madeira;
    for (int y = y0; y < y1; y++) {
        int fiada = (y - y0) / 4, dy = (y - y0) % 4;
        for (int x = x0; x < x1; x++) {
            int bx = x - x0 + (fiada & 1) * 5, dx = bx % 10;
            uint16_t c;
            if (dy == 3 || dx == 9) c = pm[0];                                   // o rejunte
            else {
                uint32_t h = ruido_xy(bx / 10 + 3, fiada * 7 + 1);
                c = h % 4 == 0 ? pm[2] : h % 7 == 1 ? BRASA_TIJOLO[0] : pm[1];
                if (dy == 0 && c == pm[1]) c = BRASA_TIJOLO[1];                    // a beira de cima, na luz
            }
            gfx_pixel(x, y, c);
        }
    }
}
static uint16_t brasa_cor(int x, int y, int m, int k)
{
    if (m == 0) return BRASA_TOM[k >= 3 ? 2 : 1];                  // a beira, no calor
    if (m == 3) return C_SOMBRA;                                   // a sombra rente ao feltro
    uint32_t h = ruido_xy(x / 2 * 3 + 7, y * 5 + 3);
    int b = (int)(h % 5);                                          // cada pedaco de carvao, com o seu brilho
    int n = b + k - 1;
    if ((h >> 8) % 4 == 0) n -= 3;                                 // o carvao apagado
    n = n < 0 ? 0 : n > BRASA_N - 1 ? BRASA_N - 1 : n;
    return BRASA_TOM[n];
}
// A brasa no lugar da moldura, na forca k (0 a 4, com o led): o carvao com
// as brasas acendendo e um calor no tijolo em volta.
static void fita_brasa(int k)
{
    int x = MESA_X0, y = MESA_Y0, w = MESA_X1 - MESA_X0, h = MESA_Y1 - MESA_Y0;
    for (int m = 0; m < 4; m++) {                        // de fora (m = 0) para dentro
        int a = x - 4 + m, b = x + w + 3 - m, t = y - 4 + m, u = y + h + 3 - m;
        for (int i = a; i <= b; i++)
            for (int lado = 0; lado < 2; lado++) {
                int yy = lado ? u : t;
                gfx_pixel(i, yy, brasa_cor(i, yy, m, k));
            }
        for (int j = t + 1; j < u; j++)
            for (int lado = 0; lado < 2; lado++) {
                int xx = lado ? b : a;
                gfx_pixel(xx, j, brasa_cor(xx, j, m, k));
            }
    }
}
// O pinho: uma fita vermelha de cetim no lugar da moldura, com o laco no
// meio de cima.
static void fita_pinho(void)
{
    int a = MESA_X0 - 5, b = MESA_X1 + 4, t = MESA_Y0 - 5, u = MESA_Y1 + 4;
    for (int k = 0; k < 5; k++) {
        uint16_t claro = k == 1 ? FITA_VERM[2] : k == 4 ? C_SOMBRA : FITA_VERM[1];
        uint16_t escuro = k == 4 ? C_SOMBRA : k == 0 ? FITA_VERM[0] : FITA_VERM[1];
        gfx_rect(a + k, t + k, b - a - 2 * k + 1, 1, claro);
        gfx_rect(a + k, t + k, 1, u - t - 2 * k + 1, claro);
        gfx_rect(a + k, u - k, b - a - 2 * k + 1, 1, escuro);
        gfx_rect(b - k, t + k, 1, u - t - 2 * k + 1, escuro);
    }
    int m = (a + b) / 2, c = t + 2;                      // o laco: duas alcas, o no e as pontas
    for (int s = -1; s <= 1; s += 2) {
        for (int j = -4; j <= 4; j++)
            for (int i = 1; i <= 10; i++) {
                float e = (i - 5.5f) * (i - 5.5f) / 30.0f + j * j / 18.0f;
                if (e >= 1) continue;
                gfx_pixel(m + s * (i + 1), c + j, e < 0.35f ? FITA_VERM[0] : j < 0 ? FITA_VERM[2] : FITA_VERM[1]);
            }
        for (int i = 0; i < 7; i++) gfx_rect(m + s * (2 + i / 2) - (s < 0), c + 3 + i, 2, 1, FITA_VERM[1]);
    }
    gfx_rect(m - 2, c - 3, 5, 7, FITA_VERM[1]);
    gfx_rect(m - 1, c - 2, 3, 5, FITA_VERM[2]);
}

// As faixas de cima e de baixo sao a borda da propria mesa: a madeira dela
// ate a beira da tela, a quina de fora com a luz, uma canaleta escura
// rebaixada onde ficam os textos (o contraste de sempre: sombra na beira de
// cima, luz na de baixo) e tachas na beira de fora.
#define CANAL_0 8                        // a canaleta, contada da beira da tela
#define CANAL_1 37
static void trilhos(uint16_t veio, uint16_t claro, uint16_t metal, bool tachas)
{
    for (int b = 0; b < 2; b++) {
        int ya = b ? GFX_H - 1 - CANAL_1 : CANAL_0, yb = b ? GFX_H - 1 - CANAL_0 : CANAL_1;
        gfx_rect(0, b ? GFX_H - 1 : 0, GFX_W, 1, veio);                   // a quina: o escuro na beira
        gfx_rect(0, b ? GFX_H - 2 : 1, GFX_W, 1, claro);                  // e a luz logo dentro
        for (int y = ya; y <= yb; y++)                                     // a canaleta, com um veio apagado
            for (int x = 0; x < GFX_W; x++)
                gfx_pixel(x, y, ruido_xy(x / 9, y) % 11 == 0 ? C_MADEIRA_ESC : C_EBANO);
        gfx_rect(0, ya - 1, GFX_W, 1, C_BARRA);
        gfx_rect(0, yb + 1, GFX_W, 1, claro);
        if (!tachas) continue;
        int ty = b ? GFX_H - 5 : 4;
        for (int x = 10; x < GFX_W - 6; x += 124) tacha(x, ty, metal);
        tacha(GFX_W - 11, ty, metal);
    }
}

static void pinta_mesa_toda(void);
static void pinta_mesa(void)
{
    n_anima = anima_usado = 0;
    pinta_mesa_toda();
    anima_guarda();
}

static void pinta_mesa_toda(void)
{
    int lv = mesa_andar;
    gfx_clear(C_BARRA);
    int x0 = 0, y0 = 0, x1 = GFX_W, y1 = GFX_H;          // a madeira vai ate a beira da tela: as faixas sao a borda
    // A mesa escolhida tem a madeira e o metal dela; a de sempre e nogueira,
    // mogno do andar do rubi em diante, e o metal sobe com os andares:
    // latao no terreo, bronze, prata, e ouro dali para cima.
    bool propria = estilo_mesa != MS_NOGUEIRA;
    const uint16_t *pm = MESAS[estilo_mesa].madeira;
    uint16_t mad = propria ? pm[1] : lv >= 4 ? gfx_mistura(C_MADEIRA, RGB(92, 26, 30), 45) : C_MADEIRA;
    uint16_t veio = propria ? pm[0] : gfx_mistura(mad, C_SOMBRA, 30);
    gfx_rect(x0, y0, x1 - x0, y1 - y0, mad);
    if (estilo_mesa == MS_LAREIRA) tijolos(x0, y0, x1, y1);
    else
        for (int y = y0; y < y1; y += 2)                // veios da madeira
            for (int x = x0; x < x1; x++)
                if (ruido_xy(x / 7, y) % 5 == 0) gfx_pixel(x, y, veio);
    uint16_t metal = propria ? MESAS[estilo_mesa].metal
                             : lv == 1 ? C_BRONZE : lv == 2 ? C_PRATA : lv >= 3 ? C_OURO : C_LATAO;
    trilhos(veio, propria ? pm[2] : C_MADEIRA_CLR, metal, estilo_mesa != MS_LAREIRA);
    bool led = estilo_mesa == MS_LED;
    // Sem moldura de metal: a fita de led, a brasa e a fita do pinho.
    bool sem_metal = led || estilo_mesa == MS_LAREIRA || estilo_mesa == MS_PINHO;
    if (led) fita_led(led_forca(0));                    // a moldura e a fita (mesa_anima a faz respirar)
    else if (estilo_mesa == MS_LAREIRA) fita_brasa(led_forca(0));
    else if (estilo_mesa == MS_PINHO) fita_pinho();
    else {
        uint16_t rm[4];                                 // o filete de metal em dois tons: a luz por fora
        rampa_de(propria ? metal : lv >= 3 ? C_OURO : C_LATAO, rm);
        gfx_moldura(MESA_X0 - 4, MESA_Y0 - 4, MESA_X1 - MESA_X0 + 8, MESA_Y1 - MESA_Y0 + 8, 1, rm[3]);
        gfx_moldura(MESA_X0 - 3, MESA_Y0 - 3, MESA_X1 - MESA_X0 + 6, MESA_Y1 - MESA_Y0 + 6, 1, rm[1]);
        gfx_moldura(MESA_X0 - 2, MESA_Y0 - 2, MESA_X1 - MESA_X0 + 4, MESA_Y1 - MESA_Y0 + 4, 2, C_SOMBRA);
    }
    float cx = (MESA_X0 + MESA_X1) / 2.0f, cy = (MESA_Y0 + MESA_Y1) / 2.0f;
    float ax = (MESA_X1 - MESA_X0) / 2.0f, ay = (MESA_Y1 - MESA_Y0) / 2.0f;
    // O feltro escurece para as bordas em tres tons da paleta, com pontilhado
    // ordenado (Bayer 4x4) na passagem de um para o outro, e uma fibra ou
    // outra mais clara ou mais escura.
    static const uint8_t BAYER[4][4] = { { 0, 8, 2, 10 }, { 12, 4, 14, 6 }, { 3, 11, 1, 9 }, { 15, 7, 13, 5 } };
    const uint16_t TOM[3] = { C_FELTRO, C_FELTRO_MEIO, C_FELTRO_ESC };
    for (int y = MESA_Y0; y < MESA_Y1; y++)
        for (int x = MESA_X0; x < MESA_X1; x++) {
            float dx = (x - cx) / ax, dy = (y - cy) / ay;
            float v = (dx * dx * 0.6f + dy * dy) * 1.5f - 0.15f;
            if (v < 0) v = 0;
            int i = (int)v;
            if (i >= 2) i = 2;
            else if ((v - i) * 16 > BAYER[y & 3][x & 3]) i++;
            uint16_t c = TOM[i];
            uint32_t h = ruido_xy(x, y) % 23;
            if (h == 0) c = i == 0 ? C_FELTRO2 : TOM[i - 1];
            else if (h == 1 && i < 2) c = TOM[i + 1];
            if (estilo_feltro == FT_COURO) {                // o couro: poros miudos e rugas largas
                float g = ruido(x / 2.3f, y / 2.3f) + 0.35f * ruido(x / 17.0f + 5, y / 11.0f);
                if (g < -0.62f && i < 2) c = TOM[i + 1];
                else if (g > 0.66f) c = i == 0 ? C_FELTRO2 : TOM[i - 1];
            } else if (estilo_feltro == FT_LOSANGO) {       // a estampa: losangos largos, um tom acima
                int lx = x - MESA_X0 + 2 * (y - MESA_Y0);
                int ly = x - MESA_X0 - 2 * (y - MESA_Y0) + 4096;
                if (lx % 32 < 2 || ly % 32 < 2) c = i == 0 ? C_FELTRO2 : TOM[i - 1];
            } else if (estilo_feltro == FT_XADREZ) {        // o xadrez: as faixas nos dois sentidos, em sarja
                c = xadrez(x - MESA_X0, y - MESA_Y0, i, c);
            }
            gfx_pixel(x, y, c);
        }
    if (estilo_feltro == FT_GALAXIA) pinta_galaxia();
    else if (estilo_feltro == FT_NOITE_FELIZ) pinta_noite_feliz();
    else if (estilo_feltro == FT_REVEILLON) pinta_reveillon();
    else if (estilo_feltro == FT_MAR) pinta_mar();
    else if (estilo_feltro == FT_DECO) pinta_deco();
    else if (estilo_feltro == FT_COURO) pinta_costura();
    // (A estampa do feltro - as casas das filas, o lugar do pote e o brasao -
    // nao e pintada aqui: entra e sai com a partida, em mesa_estampa.)
    if (estilo_feltro == FT_NATAL) pinta_natal();      // a fita contorna tudo
    if (lv <= 0) return;

    // Acabamentos do andar, discretos: so nas bordas.
    if (lv >= 2) filete(6, gfx_mistura(C_FELTRO, metal, 38), lv >= 3);
    if (lv >= 5) filete(9, gfx_mistura(C_FELTRO, metal, 22), true);
    int fx0 = MESA_X0 - 3, fx1 = MESA_X1 + 2, fy0 = MESA_Y0 - 3, fy1 = MESA_Y1 + 2;
    int my = (MESA_Y0 + MESA_Y1) / 2;
    if (sem_metal || estilo_feltro == FT_NATAL) return;   // a fita (de led, de brasa, do pinho, do Natal) e o acabamento
    // Nos cantos da moldura: tachas; no rubi e no diamante, pedras.
    uint16_t gema = lv == 4 ? C_RUBI : C_DIAMANTE;
    const int CX[4] = { fx0, fx1, fx0, fx1 }, CY[4] = { fy0, fy0, fy1, fy1 };
    for (int i = 0; i < 4; i++) {
        if (lv >= 4) pedra(CX[i], CY[i], gema);
        else tacha(CX[i], CY[i], metal);
    }
    // No meio das bordas (prata em diante): mais tachas; no rubi e no
    // diamante, uma pedra no meio de cima e de baixo.
    if (lv >= 2) {
        for (int k = 1; k <= 3; k++) {
            int x = MESA_X0 + (MESA_X1 - MESA_X0) * k / 4;
            if (lv >= 4 && k == 2) { pedra(x, fy0, gema); pedra(x, fy1, gema); continue; }
            tacha(x, fy0, metal); tacha(x, fy1, metal);
        }
        if (lv >= 4) { pedra(fx0, my, gema); pedra(fx1, my, gema); }
        else { tacha(fx0, my, metal); tacha(fx1, my, metal); }
    }
}

static int des_dificuldade(void);

// O quadro q dos enfeites que mexem, pintado na mesa pronta: as estrelas
// grandes cintilam cada uma no seu tempo, as lampadas apagam uma de cada vez
// em volta da mesa e o led respira.
static void mesa_anima(int q)
{
    uint16_t *fb = mesa_pronta;
    gfx_desvia(fb);
    for (int i = 0; i < n_anima; i++) {
        const anima_t *a = &anima[i];
        anima_volta(a, fb);
        int x = a->x + 3, y = a->y + 3;
        if (a->tipo == AN_ESTRELA) {
            int f = (q + i * 7 + a->cor * 3) % 19;           // brilha forte por dois quadros, fraca por um
            if (f == 0 || f == 2) estrela4(x, y, 3, GAL_CINTILA[3], GAL_CINTILA[a->cor ? 2 : 1], GAL_CINTILA[0]);
            else if (f == 1) estrela4(x, y, 3, C_BRANCO, GAL_CINTILA[3], GAL_CINTILA[1]);
            else if (f == 3) estrela4(x, y, 1, GAL_CINTILA[1], GAL_CINTILA[0], GAL_CINTILA[0]);
            else estrela4(x, y, 2, GAL_CINTILA[3], GAL_CINTILA[1], GAL_CINTILA[0]);
        } else if (a->tipo == AN_FLOCO) {              // a neve da Noite Feliz: cai devagar, balancando
            int h = a->h - 2, yy = (q * 2 + a->cor * 37) % (h + 12);
            if (yy >= h) continue;                       // entre um floco e o outro, uma pausa
            int xx = a->x + 1 + (int)lroundf(sinf((q + a->cor * 5) * 0.35f));
            gfx_pixel(xx, a->y + 1 + yy, NOITE_NEVE[1]);
            if (a->cor % 3 == 0) {                       // um ou outro, maior
                gfx_pixel(xx - 1, a->y + 1 + yy, NOITE_NEVE[0]); gfx_pixel(xx + 1, a->y + 1 + yy, NOITE_NEVE[0]);
                if (yy > 0) gfx_pixel(xx, a->y + yy, NOITE_NEVE[0]);
                if (yy + 1 < h) gfx_pixel(xx, a->y + 2 + yy, NOITE_NEVE[0]);
            }
        } else if (a->tipo == AN_FOGOS) {              // os fogos do Reveillon: sobe, estoura, apaga
            fogos_quadro(a, (q + a->cor * 11) % 26);
        } else if (a->tipo == AN_REFLEXO) {            // um traco do reflexo da lua: muda de tamanho e de lugar devagar
            uint32_t h = ruido_xy(a->cor * 13 + 7, q / 2 * 31 + a->cor);
            if (h % 5 == 0) continue;                    // apagado neste quadro
            int w = a->w, len = 2 + (int)(h >> 8) % (w / 2 > 3 ? w / 2 : 3);
            int ox = (int)(h >> 16) % (w - len + 1);
            int tom = 3 + a->cor / 14;                   // apaga descendo: do claro, perto da lua, ao que some
            if (tom > MAR_N - 1) tom = MAR_N - 1;
            if ((h >> 24) % 5 == 0 && tom > 3) tom--;    // um ou outro brilha um tom mais
            gfx_rect(a->x + ox, a->y, len, 1, MAR_TOM[tom]);
        } else {
            bool acesa = (q + i * 5) % 9 < 7;
            lampada(a->x + 1, a->y + 2, a->cor, acesa);
        }
    }
    if (estilo_mesa == MS_LED) fita_led(led_forca(q));
    if (estilo_mesa == MS_LAREIRA) fita_brasa(led_forca(q));
    gfx_desvia(NULL);
}

// ---- A luz de cena ---------------------------------------------------------
// A vinheta escura nas bordas do feltro vai pintada na mesa pronta (nao
// muda); por cima, a cada quadro, uma poca quente sob a fila de quem joga e
// um pulso curto quando um dado pousa valendo. Cada pixel do feltro sobe ou
// desce degraus da rampa (os tons do feltro, o latao escuro, o latao e o
// ouro) pelo limiar de Bayer; o que nao e feltro (os enfeites) fica como
// esta. A mesa com a luz do quadro fica em mesa_acesa: o que apaga um dado
// (acinzenta) e o que devolve o feltro comparam com ela.
static float t_px_pulso = -1;
static int px_pulso_x, px_pulso_y;
static void px_pulsa(int x, int y) { t_px_pulso = 0; px_pulso_x = x; px_pulso_y = y; }
#define PX_VINHETA 26                    // a largura da vinheta, em pixels
#define PX_PULSO_T 0.4f
static uint16_t px_rampa[9];
static uint8_t  px_lut[65536];           // a cor do feltro -> o degrau dela na rampa (0xFF: nao e feltro)
static int px_lut_versao = -1;
static uint16_t mesa_acesa_buf[GFX_W * GFX_H];
static const uint16_t *mesa_acesa = mesa_pronta;    // a mesa deste quadro, com a luz
static void px_rampa_monta(void)
{
    if (px_lut_versao == estilo_versao) return;
    px_lut_versao = estilo_versao;
    for (int i = 0; i < 6; i++) px_rampa[i] = feltro_tons[i];
    px_rampa[6] = C_LATAO_ESC; px_rampa[7] = C_LATAO; px_rampa[8] = C_OURO;
    memset(px_lut, 0xFF, sizeof px_lut);
    for (int i = 5; i >= 0; i--) px_lut[feltro_tons[i]] = (uint8_t)i;
}
// Sobe (ou desce) o pixel (x, y) do feltro por s degraus, pelo limiar.
static void px_degrau(uint16_t *fb, int x, int y, float s)
{
    int st = (int)floorf(s + bayer(x, y));
    if (!st) return;
    uint16_t *p = &fb[y * GFX_W + x];
    int k = px_lut[*p];
    if (k == 0xFF) return;                                // nao e feltro: fica
    k += st;
    *p = px_rampa[k < 0 ? 0 : k > 8 ? 8 : k];
}
// O risco do proximo dado, na sua vez: uma luz no feltro atras do lugar
// dele, na cor do risco (a do botao) - verde sem risco, latao ate 40%, vinho
// dali para cima -, pulsando devagar. Do feltro do meio para cima, os tons
// ja sao os da cor; ali a poca de quem joga nao entra (luz_risco_*).
static int chance_cair(int j);              // telas.inc
static bool mostra_chance(void);
static const uint16_t RISCO_COR[3][3] = {
    { RGB(88, 152, 84), RGB(88, 152, 84), RGB(130, 204, 112) },     // verde
    { RGB(106, 86, 44), RGB(150, 122, 62), RGB(190, 156, 86) },     // latao
    { RGB(118, 30, 38), RGB(190, 56, 60), RGB(208, 98, 108) },      // vinho
};
static int luz_risco_x = -1, luz_risco_y;
#define LUZ_RISCO_RX 30
#define LUZ_RISCO_RY 24
static float poca_cx, poca_cy, poca_rx, poca_ry;      // a poca de quem joga (0 de raio: nenhuma)
static float poca_luz(int x, int y)                  // quanto a poca sobe o feltro em (x, y)
{
    if (poca_rx <= 0) return 0;
    float qx = (x - poca_cx) / poca_rx, qy = (y - poca_cy) / poca_ry, q = qx * qx + qy * qy;
    return q < 1 ? 1.8f * (1 - q) * (1 - q * 0.5f) : 0;
}
static void luz_do_risco(uint16_t *fb)
{
    const fila_t *f = &F[vez];
    luz_risco_x = -1;
    if (fase != F_JOGA || f->lancados <= 0 || f->lancados >= f->n || !mostra_chance()) return;
    int c = chance_cair(vez), i = c <= 0 ? 0 : c < 40 ? 1 : 2;
    uint16_t rampa[9];
    for (int k = 0; k < 4; k++) rampa[k] = feltro_tons[k];
    for (int k = 4; k < 9; k++) rampa[k] = RISCO_COR[i][k - 4 < 2 ? k - 4 : 2];
    // Discreta: no fraco do pulso quase some; no forte, so uns pontos da cor.
    float pulso = 0.5f + 0.5f * sinf(t_relogio * 6.2832f * 0.7f), forca = 0.05f + 1.1f * pulso * pulso;
    int cx = SLOT_X(f->lancados), cy = zona(vez) + 5, rx = LUZ_RISCO_RX, ry = LUZ_RISCO_RY;
    luz_risco_x = cx; luz_risco_y = cy;
    for (int y = cy - ry < MESA_Y0 ? MESA_Y0 : cy - ry; y <= cy + ry && y < MESA_Y1; y++)
        for (int x = cx - rx < MESA_X0 ? MESA_X0 : cx - rx; x <= cx + rx && x < MESA_X1; x++) {
            float qx = (x - cx) / (float)rx, qy = (y - cy) / (float)ry, q = qx * qx + qy * qy;
            if (q >= 1) continue;
            uint16_t *p = &fb[y * GFX_W + x];
            int k = px_lut[*p];
            if (k == 0xFF) continue;
            // Perto do dado, a luz da cor; na beira, pontilhado, a da poca. O
            // ponto que nao chega a acender na cor fica com a luz da poca.
            float lp = poca_luz(x, y);
            if (bayer(x + 2, y + 1) < (1 - q) * 1.7f) {
                int kc = (k > 3 ? 3 : k) + (int)floorf(forca * (1 - q) * (1 - q * 0.3f) + bayer(x, y));
                if (kc > 3) { *p = rampa[kc > 8 ? 8 : kc]; continue; }
            }
            int kn = k + (int)floorf(lp + bayer(x, y));
            *p = px_rampa[kn < 0 ? 0 : kn > 8 ? 8 : kn];
        }
}
// A vinheta, uma vez, na mesa pintada.
static void px_vinheta(uint16_t *fb)
{
    px_rampa_monta();
    for (int y = MESA_Y0; y < MESA_Y1; y++) {
        int dy = y - MESA_Y0 < MESA_Y1 - 1 - y ? y - MESA_Y0 : MESA_Y1 - 1 - y;
        for (int x = MESA_X0; x < MESA_X1; x++) {
            int d = x - MESA_X0 < MESA_X1 - 1 - x ? x - MESA_X0 : MESA_X1 - 1 - x;
            if (dy < d) d = dy;
            if (d >= PX_VINHETA) { if (dy >= PX_VINHETA) x = MESA_X1 - PX_VINHETA - 1; continue; }
            px_degrau(fb, x, y, -1.3f * (1 - (float)d / PX_VINHETA));
        }
    }
}
// A poca e o pulso deste quadro, por cima da mesa ja copiada para a tela.
// Devolve se acendeu alguma coisa.
static bool luz_de_cena(void)
{
    px_rampa_monta();
    uint16_t *fb = display_fb();
    bool poca = fase == F_ORDEM || fase == F_APOSTA || fase == F_ROLANDO || fase == F_ARRUMA || fase == F_JOGA
             || fase == F_VEREDITO;
    bool pulso = t_px_pulso >= 0 && t_px_pulso < PX_PULSO_T;
    luz_risco_x = -1;
    poca_rx = 0;
    if (poca) {
        int n = max_fila(vez);
        poca_cx = (SLOT_X(0) + SLOT_X(n - 1)) * 0.5f; poca_cy = (float)zona(vez);
        poca_rx = (SLOT_X(n - 1) - SLOT_X(0)) * 0.5f + 64; poca_ry = 46;
        luz_do_risco(fb);                                 // antes da poca, que nao entra nela
    }
    if (poca) {                                           // a poca, embaixo da fila de quem joga
        float pcx = poca_cx, pcy = poca_cy, prx = poca_rx, pry = poca_ry;
        int x0 = (int)(pcx - prx), x1 = (int)(pcx + prx), y0 = (int)(pcy - pry), y1 = (int)(pcy + pry);
        if (x0 < MESA_X0) x0 = MESA_X0;
        if (y0 < MESA_Y0) y0 = MESA_Y0;
        if (x1 > MESA_X1 - 1) x1 = MESA_X1 - 1;
        if (y1 > MESA_Y1 - 1) y1 = MESA_Y1 - 1;
        // O degrau de cada pixel so muda com a poca (a fila e quem joga): fica
        // guardado, e cada quadro so aplica no feltro de agora.
        static int8_t poca_st[GFX_H][GFX_W];
        static float poca_feita[4] = { -1, -1, -1, -1 };
        if (poca_feita[0] != pcx || poca_feita[1] != pcy || poca_feita[2] != prx || poca_feita[3] != pry) {
            poca_feita[0] = pcx; poca_feita[1] = pcy; poca_feita[2] = prx; poca_feita[3] = pry;
            for (int y = y0; y <= y1; y++)
                for (int x = x0; x <= x1; x++) {
                    float qx = (x - pcx) / prx, qy = (y - pcy) / pry, q = qx * qx + qy * qy;
                    poca_st[y][x] = (int8_t)(q < 1 ? (int)floorf(1.8f * (1 - q) * (1 - q * 0.5f) + bayer(x, y)) : 0);
                }
        }
        for (int y = y0; y <= y1; y++) {
            const int8_t *sl = poca_st[y];
            uint16_t *lin = fb + y * GFX_W;
            bool risco_y = luz_risco_x >= 0 && abs(y - luz_risco_y) <= LUZ_RISCO_RY;
            for (int x = x0; x <= x1; x++) {
                int st = sl[x];
                if (!st) continue;
                if (risco_y && abs(x - luz_risco_x) <= LUZ_RISCO_RX) {   // a luz do risco e so dela
                    float rx2 = (x - luz_risco_x) / (float)LUZ_RISCO_RX, ry2 = (y - luz_risco_y) / (float)LUZ_RISCO_RY;
                    if (rx2 * rx2 + ry2 * ry2 < 1) continue;
                }
                int k = px_lut[lin[x]];
                if (k == 0xFF) continue;                  // nao e feltro: fica
                k += st;
                lin[x] = px_rampa[k < 0 ? 0 : k > 8 ? 8 : k];
            }
        }
    }
    if (pulso) {                                          // o pulso do dado que pousou valendo
        float f = 1 - t_px_pulso / PX_PULSO_T;
        for (int y = px_pulso_y - 40 < MESA_Y0 ? MESA_Y0 : px_pulso_y - 40; y <= px_pulso_y + 40 && y < MESA_Y1; y++)
            for (int x = px_pulso_x - 40 < MESA_X0 ? MESA_X0 : px_pulso_x - 40; x <= px_pulso_x + 40 && x < MESA_X1; x++) {
                float qx = (x - px_pulso_x) / 40.0f, qy = (y - px_pulso_y) / 40.0f, q = qx * qx + qy * qy;
                if (q < 1) px_degrau(fb, x, y, 2.4f * f * (1 - q));
            }
    }
    return poca || pulso;
}

// ---- A estampa do feltro ----------------------------------------------------
// No lugar da antiga elipse tracejada, impresso um tom acima do feltro: as
// cantoneiras de cada casa das duas filas (onde o aro da selecao fecha), um
// aro de latao gasto no lugar do pote e, no meio, o brasao da casa - um
// losango com um dado dentro e dois filetes curtos para os lados. Cada marca
// so aparece enquanto o lugar dela esta livre, e entra e sai no pontilhado
// (q de 0 a 1) em um quarto de segundo: as casas, com a fila na mesa (na
// montagem, a mao de quem monta ocupa a linha dele); o brasao, com o meio da
// mesa sem texto nem botoes; fora da partida (os menus, a loja, o salao, o
// fim), nada. Os feltros com desenho proprio no meio ficam sem o brasao.
// So desenho: nao le nem muda nada do jogo alem da fase e de quem joga.
//
// Para nao custar nada por quadro, a estampa nao e pintada na tela: a mesa
// pronta com ela por cima fica guardada em mesa_estampada, refeita so quando
// uma marca entra ou sai (ou a mesa pronta muda: a animacao do feltro), e
// e ela que mesa() copia para a tela.
static uint16_t mesa_estampada[GFX_W * GFX_H];
static bool mesa_mudou;                      // a mesa pronta foi repintada (ou animada) neste quadro
#define ESTAMPA_T 0.25f                      // o tempo de uma marca entrar ou sair
typedef struct { bool on; float t; } estampa_t;
static estampa_t est_casas[2], est_pote, est_brasao;   // (as casas: a fila de cima e a de baixo)
static void estampa_px(int x, int y, uint16_t c, float q)
{
    if (q >= 1 || bayer(x, y) < q) gfx_pixel(x, y, c);
}
// As quatro cantoneiras de cada casa da fila em y.
static void estampa_casas(int y, int n, uint16_t c, float q)
{
    const int m = R_DADO + 6;
    for (int k = 0; k < n; k++) {
        int x = SLOT_X(k);
        for (int canto = 0; canto < 4; canto++) {
            int sx = canto & 1 ? -1 : 1, sy = canto & 2 ? -1 : 1;
            int px = sx > 0 ? x - m : x + m - 1, py = sy > 0 ? y - m : y + m - 1;
            for (int i = 0; i < 6; i++) { estampa_px(px + sx * i, py, c, q); estampa_px(px, py + sy * i, c, q); }
        }
    }
}
// O lugar do pote: um aro de latao gasto e outro pontilhado por dentro, sob a pilha.
static void estampa_pote(uint16_t c, float q)
{
    int px = POTE_X, py = CENTRO + 10;
    for (int i = 0; i < 96; i++) {
        float a = i * 6.2832f / 96;
        estampa_px(px + (int)lroundf(cosf(a) * 11), py + (int)lroundf(sinf(a) * 11), C_LATAO_ESC, q);
        if (i % 3 == 0) estampa_px(px + (int)lroundf(cosf(a) * 8), py + (int)lroundf(sinf(a) * 8), c, q);
    }
}
static void estampa_brasao(uint16_t c, float q)
{
    int cx = GFX_W / 2, cy = CENTRO;
    const int A = 40, B = 20;
    for (int x = -A; x <= A; x++) {                       // o losango de fora cheio, o de dentro pontilhado
        int ax = x < 0 ? -x : x;
        int y = (int)lroundf((float)(A - ax) * B / A);
        estampa_px(cx + x, cy - y, c, q); estampa_px(cx + x, cy + y, c, q);
        if (ax <= A - 8 && (x & 1) == 0) {
            int yi = (int)lroundf((float)(A - 8 - ax) * (B - 4) / (A - 8));
            estampa_px(cx + x, cy - yi, c, q); estampa_px(cx + x, cy + yi, c, q);
        }
    }
    for (int i = -5; i <= 5; i++) {                       // o dado: 15 x 15, os cantos chanfrados
        estampa_px(cx + i, cy - 7, c, q); estampa_px(cx + i, cy + 7, c, q);
        estampa_px(cx - 7, cy + i, c, q); estampa_px(cx + 7, cy + i, c, q);
    }
    for (int k = 0; k < 4; k++) estampa_px(cx + (k & 1 ? 6 : -6), cy + (k & 2 ? 6 : -6), c, q);
    static const int8_t PX[5] = { -4, 3, -1, -4, 3 }, PY[5] = { -4, -4, -1, 3, 3 };
    for (int i = 0; i < 5; i++)                           // o cinco
        for (int k = 0; k < 4; k++) estampa_px(cx + PX[i] + (k & 1), cy + PY[i] + (k >> 1), c, q);
    for (int s = -1; s <= 1; s += 2) {                    // os filetes: um ponto, o traco e o fim pontilhado
        int x0 = cx + s * (A + 5);
        estampa_px(x0, cy - 1, c, q); estampa_px(x0 - 1, cy, c, q); estampa_px(x0 + 1, cy, c, q); estampa_px(x0, cy + 1, c, q);
        for (int i = 5; i < 56; i++)
            if (i < 38 || ((i & 1) == 0 && i < 48) || i % 4 == 0) estampa_px(x0 + s * i, cy, c, q);
    }
}
// Quanto da marca aparece agora (0 a 1), dado se o lugar dela esta livre.
static float estampa_q(estampa_t *e, bool on)
{
    if (on != e->on) { e->on = on; e->t = t_relogio; }
    float q = (t_relogio - e->t) / ESTAMPA_T;
    if (q > 1 || q < 0) q = 1;                            // (acabou, ou o relogio deu a volta)
    return on ? q : 1 - q;
}
// Os feltros com desenho proprio no meio (a galaxia, o mar, os fogos...) ficam sem o brasao.
static bool feltro_com_brasao(void)
{
    return estilo_feltro != FT_GALAXIA && estilo_feltro != FT_NOITE_FELIZ && estilo_feltro != FT_REVEILLON
        && estilo_feltro != FT_MAR && estilo_feltro != FT_DECO;
}
static bool anuncia_maquina(void);
// O meio da mesa esta livre: os dados rolando, ou a maquina jogando sem menu.
// (A aposta, a montagem, o menu de quem joga, a placa do veredito, o
// resultado e os anuncios escrevem ali.)
static bool estampa_meio_livre(void)
{
    if (t_anuncio > 0) return false;
    return fase == F_ROLANDO || fase == F_ARRUMA || (fase == F_VEREDITO && ver_comum) || (fase == F_JOGA && anuncia_maquina());
}
// A mesa deste quadro: a pronta, ou a pronta com a estampa por cima.
static const uint16_t *mesa_estampa(void)
{
    static float q_feito[4];
    static int n_feito[2];
    static bool feita;
    bool partida = fase == F_ORDEM || fase == F_APOSTA || fase == F_ROLANDO || fase == F_ARRUMA || fase == F_RESULTADO
                || fase == F_JOGA || fase == F_VEREDITO || fase == F_EFEITOS;
    float q[4];
    int n[2];
    for (int l = 0; l < 2; l++) {                         // 0: a fila de cima; 1: a de baixo
        int j = l ? baixo : outro(baixo);
        n[l] = max_fila(j);
        q[l] = estampa_q(&est_casas[l], partida && !(fase == F_ORDEM && vez == j));
    }
    q[2] = estampa_q(&est_pote, partida);
    q[3] = estampa_q(&est_brasao, partida && feltro_com_brasao() && estampa_meio_livre());
    bool mudou = mesa_mudou;
    mesa_mudou = false;
    if (q[0] <= 0 && q[1] <= 0 && q[2] <= 0 && q[3] <= 0) { feita = false; return mesa_pronta; }
    if (feita && !mudou && !memcmp(q, q_feito, sizeof q) && !memcmp(n, n_feito, sizeof n)) return mesa_estampada;
    memcpy(q_feito, q, sizeof q);
    memcpy(n_feito, n, sizeof n);
    feita = true;
    memcpy(mesa_estampada, mesa_pronta, sizeof mesa_estampada);
    uint16_t c = mesa_andar >= 3 ? gfx_mistura(C_FELTRO2, C_OURO, 30) : C_FELTRO2;   // (a cor da antiga linha de aposta)
    uint16_t *alvo = gfx_alvo();
    gfx_desvia(mesa_estampada);
    if (q[0] > 0) estampa_casas(LINHA_CIMA, n[0], c, q[0]);
    if (q[1] > 0) estampa_casas(LINHA_BAIXO, n[1], c, q[1]);
    if (q[2] > 0) estampa_pote(c, q[2]);
    if (q[3] > 0) estampa_brasao(c, q[3]);
    gfx_desvia(alvo);
    return mesa_estampada;
}

static void mesa(void)
{
    mesa_andar = modo == M_DESAFIO ? (des_dificuldade() + 1) / 2 : 0;   // um acabamento a cada dois andares
    if (mesa_andar != mesa_andar_feito) { mesa_feita = false; mesa_andar_feito = mesa_andar; }
    static int versao_feita = -1;                        // trocou o feltro ou a mesa: pinta de novo
    if (estilo_versao != versao_feita) { mesa_feita = false; versao_feita = estilo_versao; }
    static int quadro_feito = -1;
    if (!mesa_feita) {
        pinta_mesa();
        px_vinheta(display_fb());                         // a vinheta, pintada com a mesa
        memcpy(mesa_pronta, display_fb(), sizeof mesa_pronta);
        mesa_feita = true;
        quadro_feito = -1;
        mesa_mudou = true;
    }
    int q = (int)(t_relogio / ANIMA_PASSO);
    if ((n_anima || estilo_mesa == MS_LED || estilo_mesa == MS_LAREIRA) && q != quadro_feito) {
        mesa_anima(q);
        quadro_feito = q;
        mesa_mudou = true;
    }
    const uint16_t *pronta = mesa_estampa();              // com as casas, o lugar do pote e o brasao, quando cabem
    memcpy(display_fb(), pronta, sizeof mesa_pronta);
    mesa_acesa = pronta;
    if (luz_de_cena()) {                                  // a luz do quadro: guarda a mesa acesa
        memcpy(mesa_acesa_buf, display_fb(), sizeof mesa_acesa_buf);
        mesa_acesa = mesa_acesa_buf;
    }
}

// O fundo de uma faixa (y0: o alto dela): a borda da mesa, como mesa()
// acabou de por na tela.
static void faixa_madeira(int y0)
{
    memcpy(display_fb() + y0 * GFX_W, mesa_acesa + y0 * GFX_W, (size_t)FAIXA_H * GFX_W * sizeof(uint16_t));
}

// Uma ficha vista de cima, no material dos dados. A face na rampa da cor,
// com a luz de cima a esquerda e o pontilhado so na passagem; com 'beira', o
// contorno escuro e a beira de um pixel, clara do lado da luz e escura do
// outro. Sem beira, so a face (o miolo de dentro do friso), no mesmo degrade
// da ficha inteira: (lx, ly) e o centro da ficha, de onde a luz se mede.
// rx < ry: a ficha virando de lado.
static void ficha_disco_em(int cx, int cy, int rx, int ry, uint16_t cor, bool beira, int lx, int ly, int lr)
{
    uint16_t r[4];
    rampa_de(cor, r);
    if (rx < 1) rx = 1;
    if (ry < 1) ry = 1;
    float ax = rx + 0.5f, ay = ry + 0.5f, bx = rx - 0.5f, by = ry - 0.5f;
    float ia = 1 / (ax * ax), ib = 1 / (ay * ay), ic = 1 / ((ax + 1) * (ax + 1)), id = 1 / ((ay + 1) * (ay + 1));
    float ie = bx > 0 ? 1 / (bx * bx) : 4, ig = by > 0 ? 1 / (by * by) : 4, il = 1.0f / lr;
    uint16_t *alvo = gfx_alvo() ? gfx_alvo() : display_fb();   // o gfx_pixel, sem a chamada por pixel
#define FICHA_PX(X, Y, c) do { if ((X) >= 0 && (Y) >= 0 && (X) < GFX_W && (Y) < GFX_H) alvo[(Y) * GFX_W + (X)] = (c); } while (0)
    for (int y = -ry - 1; y <= ry + 1; y++)
        for (int x = -rx - 1; x <= rx + 1; x++) {
            int X = cx + x, Y = cy + y;
            if (x * x * ia + y * y * ib > 1) {            // fora: o contorno, so com beira
                if (beira && x * x * ic + y * y * id <= 1) FICHA_PX(X, Y, C_BARRA);
                continue;
            }
            if (beira && x * x * ie + y * y * ig > 1) {   // a beira: o tom pela direcao em que ela olha
                FICHA_PX(X, Y, tom_rampa(r, luz_de((float)x, (float)y), X, Y));
                continue;
            }
            // A face: na cor, com um toque de luz e de sombra so nos cantos
            // (o tom cheio vai de |s| 0 a 1.15: ali nem precisa da rampa).
            float s = ((X - lx) + (Y - ly)) * il;
            FICHA_PX(X, Y, s > -1.15f && s < 1.15f ? r[2] : tom_rampa(r, 0.33f - s * 0.16f, X, Y));
        }
#undef FICHA_PX
}
static void ficha_disco(int cx, int cy, int rx, int ry, uint16_t cor)
{
    ficha_disco_em(cx, cy, rx, ry, cor, true, cx, cy, ry);
}

// A sombra de uma ficha: a dos dados (miolo cheio, beira pontilhada).
static void ficha_sombra(int cx, int cy, int R)
{
    uint16_t *alvo = gfx_alvo();
    sombra_px(alvo ? alvo : display_fb(), cx, cy, R);
}

static void ficha(int x, int y, uint16_t c)
{
    ficha_sombra(x + 1, y + 2, 6);
    ficha_disco(x, y, 6, 6, c);
    for (int i = 0; i < 6; i++) {                        // listras da borda
        float a = i * 1.0472f;
        gfx_rect(x + (int)(cosf(a) * 5.5f) - 1, y + (int)(sinf(a) * 5.5f) - 1, 2, 2, C_MARFIM);
    }
    uint16_t r[4];
    rampa_de(c, r);
    gfx_disco(x, y, 3, r[1]);                            // o miolo, fundo
}
