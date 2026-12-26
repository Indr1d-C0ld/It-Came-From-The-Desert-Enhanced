#include "app/viale.hpp"

#include <cmath>

using namespace grafica;

namespace {
std::size_t u(int i) { return static_cast<std::size_t>(i); }
// quarantotto tinte tutte sue, al posto dei volti e degli inchiostri: la luce delle lampade, le figure, la carrozzeria, la pioggia e la sabbia
constexpr int LUME = VOLTI, FIGURA = VOLTI + 10, AUTO = VOLTI + 16, ARIA = VOLTI + 26, FORMICA = VOLTI + 32;
constexpr std::array<std::uint32_t, 38> SUE{0x5a2c24, 0x7c3c28, 0xa2522c, 0xc66c32, 0xe08a3c, 0xf2a94c, 0xffc566, 0xffd98a, 0xffeab4, 0xfff8dc,
    0x140c18, 0x24162a, 0x3a2438, 0x5c3a48, 0x86584e, 0xc08a66,
    0x18080e, 0x34101c, 0x541826, 0x7a2432, 0xa43a40, 0xcc6450, 0xeca074, 0xb01c24, 0xff5a40, 0xfff0c0,
    0x7088b8, 0xb0cce8, 0xd89850, 0xf0c888, 0xc8b8a8, 0xe8f0ff,
    0x180a0c, 0x3a1410, 0x642418, 0x963a20, 0xc86434, 0xffd040};
constexpr std::array<std::array<int, 2>, 4> FINESTRE_X{{{81, 183}, {325, 425}, {561, 673}, {806, 899}}};
constexpr std::array<std::array<int, 3>, 4> FORMA{{{206, 46, 38}, {206, 46, 36}, {206, 42, 38}, {206, 48, 38}}};      // cima, altezza, larghezza
std::uint32_t spargi(int a, int b) { auto h = static_cast<std::uint32_t>(a) * 374761393u + static_cast<std::uint32_t>(b) * 668265263u; h = (h ^ h >> 13) * 1274126177u; return h ^ h >> 16; }
}  // namespace

std::pair<int, int> Viale::finestra(int k, int quale) { return {FINESTRE_X[u(k)][u(quale & 1)], FORMA[u(k)][0]}; }

Colore Viale::vicino(int r, int g, int b) const {
  int meglio = 0, quanto = 1 << 30;
  for (int i = 0; i < 160; ++i) {
    const int dr = i_->colori[u(i * 3)] - r, dg = i_->colori[u(i * 3 + 1)] - g, db = i_->colori[u(i * 3 + 2)] - b, d = dr * dr * 3 + dg * dg * 5 + db * db * 2;
    if (d < quanto) { quanto = d; meglio = i; }
  }
  return static_cast<Colore>(meglio);
}

void Viale::prepara() {
  i_ = &a_->immagine("strada");
  for (int i = 0; i < 160; ++i) {
    const int r = i_->colori[u(i * 3)], g = i_->colori[u(i * 3 + 1)], b = i_->colori[u(i * 3 + 2)];
    chiaro_[u(i)] = vicino(r * 3 / 2 + 34, g * 3 / 2 + 26, b * 5 / 4 + 8); scuro_[u(i)] = vicino(r * 3 / 5, g * 3 / 5, b * 7 / 10); polvere_[u(i)] = vicino((r + 140) / 2, (g + 88) / 2, (b + 66) / 2);
  }
  // la berlina del Doc: il muso è quello dell'auto parcheggiata nel fondale, ritagliato e ridipinto; la coda è il suo specchio, con i fanali rossi
  constexpr std::array<std::pair<int, int>, 20> SAGOMA{{{0, 379}, {30, 380}, {40, 383}, {46, 386}, {52, 393}, {58, 403}, {72, 403}, {97, 405}, {106, 408}, {117, 411}, {118, 420}, {116, 428}, {120, 431}, {122, 440}, {112, 445}, {88, 444}, {82, 440}, {82, 449}, {42, 449}, {0, 448}}};
  const auto dentro = [&](int x, int y) {
    if ((x - 66) * (x - 66) + (y - 443) * (y - 443) <= 15 * 15 + 8) return true;
    bool si = false;
    for (std::size_t k = 0, q = SAGOMA.size() - 1; k < SAGOMA.size(); q = k++) {
      const auto [ax, ay] = SAGOMA[k]; const auto [bx, by] = SAGOMA[q];
      if ((ay > y) != (by > y) && static_cast<float>(x) < static_cast<float>(bx - ax) * static_cast<float>(y - ay) / static_cast<float>(by - ay) + static_cast<float>(ax)) si = !si;
    }
    return si;
  };
  berlina_.assign(u(BERLINA * BERLINA_H), 255);
  for (int j = 0; j < BERLINA_H; ++j) for (int i = 0; i < BERLINA / 2; ++i) {
    if (!dentro(i, 379 + j)) continue;
    const Colore k = i_->px[u((379 + j) * LARGO + i)];
    const int r = i_->colori[u(k * 3)], g = i_->colori[u(k * 3 + 1)], b = i_->colori[u(k * 3 + 2)];
    const bool vernice = g > r + 14 && b > r + 6 && (i - 66) * (i - 66) + (j - 64) * (j - 64) > 160, fanale = r > 110 && ((i > 96 && i < 104 && j > 31 && j < 46) || (i > 112 && j > 31 && j < 45));
    const Colore q = vernice ? static_cast<Colore>(AUTO + std::clamp((g + b) / 58, 0, 6)) : k;
    berlina_[u(j * BERLINA + BERLINA / 2 + i)] = fanale ? Colore{AUTO + 9} : q;
    berlina_[u(j * BERLINA + BERLINA / 2 - 1 - i)] = fanale ? static_cast<Colore>(AUTO + (j < 38 ? 8 : 7)) : q;
  }
}

void Viale::colori(Tavolozza& p) const {
  if (!i_) return;
  for (int i = 0; i < 160; ++i) p[u(i)] = static_cast<std::uint32_t>(i_->colori[u(i * 3)]) << 16 | static_cast<std::uint32_t>(i_->colori[u(i * 3 + 1)]) << 8 | i_->colori[u(i * 3 + 2)];
  std::copy(SUE.begin(), SUE.end(), p.begin() + VOLTI);
}

// Una macchia di luce sfumata a retino sopra quello che c'è
void Viale::luce(Tela& t, int cx, int cy, int rx, int ry, float quanto) const {
  for (int j = std::max(0, cy - ry); j <= std::min(ALTO - 1, cy + ry); ++j) for (int i = std::max(0, cx - rx); i <= std::min(LARGO - 1, cx + rx); ++i) {
    const float dx = static_cast<float>(i - cx) / static_cast<float>(rx), dy = static_cast<float>(j - cy) / static_cast<float>(ry), d = 1 - dx * dx - dy * dy;
    if (Colore& k = t.riga(j)[i]; d > 0 && k < 160 && retino(i, j) < d * quanto) k = chiaro_[k];
  }
}

void Viale::disegna(Tela& t, const Sera& s) {
  if (!i_) prepara();
  for (int y = 0; y < ALTO; ++y) std::copy_n(i_->px.begin() + y * LARGO, LARGO, t.riga(y));
  const bool piove = s.cielo == nucleo::Cielo::temporale, fitta = s.cielo == nucleo::Cielo::polvere, lampo = piove && (t_ + 90) % 191 < 4;
  // l'antenna della radio, e il lampione che ogni tanto cede
  if (t_ % 24 < 12) { t.disco(825, 15, 4, LUME + 3); t.disco(825, 15, 2, LUME + 8); luce(t, 825, 15, 22, 22, .7f); } else t.disco(825, 15, 3, FORMICA + 1);
  if (spargi(t_ / 3, 5) % 23 == 0) for (int y = 262; y < 292; ++y) for (int x = 274; x < 300; ++x) if (Colore& k = t.riga(y)[x]; k < 160) k = scuro_[k];
  if (spargi(t_ / 2, 9) % 41 == 0) for (int y = 318; y < 336; ++y) for (int x = 290; x < 470; ++x) if (Colore& k = t.riga(y)[x]; k < 160) k = scuro_[k];      // il neon dello Star
  for (int k = 0; k < 4; ++k) if (s.chiusa[u(k)]) for (const int c : FINESTRE_X[u(k)]) {      // sprangata: due assi in croce
    const auto [cima, alta, larga] = FORMA[u(k)];
    for (int i = -larga / 2; i < larga / 2; ++i) for (const int m : {1, -1}) t.rettangolo(c + i, cima + alta / 2 + i * m * alta / larga - 3, 1, 6, i % 9 ? Colore{FIGURA + 4} : Colore{FIGURA + 3});
  }
  // le finestre accese: tende, lampada e una sagoma che respira
  std::array<int, 4> usate{};
  for (const Ospite& o : s.ospiti) {
    const int quale = usate[u(o.finestra)]++, c = FINESTRE_X[u(o.finestra)][u(quale & 1)];
    const auto [cima, alta, larga] = FORMA[u(o.finestra)];
    luce(t, c, cima + alta / 2, 46, 52, .5f); luce(t, c, cima + alta + 14, 34, 16, .6f);
    const int sinistra = c - larga / 2;
    for (int y = 0; y < alta; ++y) for (int x = 0; x < larga; ++x) {
      const float dx = static_cast<float>(x) / static_cast<float>(larga) - .32f, dy = static_cast<float>(y) / static_cast<float>(alta) - .18f;
      const float l = 9.4f - 7.5f * std::sqrt(dx * dx + dy * dy * .7f) + (retino(x, y) - .5f) * 1.3f - (spargi(t_ / 4, o.chi) % 17 == 0 ? .8f : 0);
      t.pixel(sinistra + x, cima + y, static_cast<Colore>(LUME + std::clamp(static_cast<int>(l), 1, 9)));
    }
    const double onda = t_ * .055 + o.chi;
    const int px = c + 3 + static_cast<int>(std::lround(3.4 * std::sin(onda))) - (quale ? 2 : 0), py = cima + 15 + (std::sin(onda * 1.7) > .6), verso = std::cos(onda) > 0 ? 1 : -1;
    const auto dentro = [&](int x, int y, Colore k) { if (x >= sinistra && x < sinistra + larga && y >= cima && y < cima + alta) t.pixel(x, y, k); };
    for (int j = -6; j <= 6; ++j) for (int i = -5; i <= 5; ++i) if (i * i * 36 + j * j * 25 <= 930) dentro(px + i, py + j, i * verso < -3 ? FIGURA + 3 : FIGURA + 1);      // la testa
    dentro(px + verso * 6, py + 1, FIGURA + 1); dentro(px + verso * 6, py, FIGURA + 1);
    if (o.chi % 3 == 0) { for (int i = -9; i <= 9; ++i) dentro(px + i, py - 4, FIGURA); for (int j = 0; j < 5; ++j) for (int i = -5; i <= 5; ++i) dentro(px + i, py - 9 + j, FIGURA); }      // qualcuno non si toglie il cappello
    else if (o.chi % 3 == 1) for (int j = -7; j <= 4; ++j) for (const int i : {-6, -5, 5}) dentro(px + i, py + j, FIGURA);                                                      // i capelli lunghi
    for (int j = 7; j < alta; ++j) { const int l = std::min(4 + (j - 7) * 2, 14); for (int i = -l; i <= l; ++i) dentro(px + i, py + j, std::abs(i) > l - 2 && i * verso < 0 ? FIGURA + 3 : FIGURA + (j > 10 ? 0 : 1)); }
    for (int y = 0; y < alta; ++y) for (int x = 0; x < 6 + y / 9; ++x) { const Colore k = static_cast<Colore>(LUME + ((x + y / 14) % 3 ? 2 : 1)); t.pixel(sinistra + x, cima + y, k); t.pixel(sinistra + larga - 1 - x, cima + y, k); }      // le tende
    t.rettangolo(sinistra, cima + alta / 2, larga, 2, FIGURA + 1); t.rettangolo(c - 1, cima, 2, alta, FIGURA + 1);
    t.rettangolo(sinistra - 2, cima + alta, larga + 4, 2, LUME + 5);
  }
  // chi aspetta nel vicolo
  if (s.agguato >= 0) {
    const int x0 = std::array{218, 250, 492, 742}[u(s.agguato)], y0 = 424, f = t_ / 5 % 2;
    for (int j = -12; j <= 4; ++j) for (int i = -34; i <= 34; ++i) if (Colore& k = t.riga(std::min(ALTO - 1, y0 + 10 + j / 3))[std::clamp(x0 + i, 0, LARGO - 1)]; k < 160 && retino(x0 + i, j + 12) < .6f) k = scuro_[k];
    const auto palla = [&](int cx, int cy, int rx, int ry, int base) { for (int j = -ry; j <= ry; ++j) for (int i = -rx; i <= rx; ++i) { const int d = i * i * 100 / (rx * rx) + j * j * 100 / (ry * ry); if (d <= 100) t.pixel(x0 + cx + i, y0 + cy + j, static_cast<Colore>(FORMICA + std::clamp(base + (j < -ry / 3 && i < rx / 3) + (d < 25 && j < 0) - (d > 70), 0, 4))); } };
    for (const int k : {-1, 0, 1}) for (const int d : {-1, 1}) { const int gx = k * 8 + d * 3; for (int q = 0; q < 14; ++q) t.rettangolo(x0 + gx + d * q * (2 + (k == 0)) / 3 + k * q / 2, y0 - 4 + (q < 5 ? -q : q - 9) + ((k + f) & 1), 2, 2, FORMICA + (q < 5 ? 2 : 1)); }
    palla(17, -7, 14, 9, 2); palla(0, -6, 8, 6, 2); palla(-15, -9, 9, 8, 3);
    for (int q = 0; q < 12; ++q) { t.rettangolo(x0 - 19 - q, y0 - 15 - (q < 6 ? q : 12 - q) - f, 2, 1, FORMICA + 3); t.rettangolo(x0 - 15 - q / 2, y0 - 17 - q + f, 1, 2, FORMICA + 3); }
    t.disco(x0 - 18, y0 - 11, 2, t_ % 47 < 3 ? FORMICA : FORMICA + 5); t.rettangolo(x0 - 25, y0 - 4, 5, 2 + f, FORMICA + 1); t.rettangolo(x0 - 24, y0 - 1, 4, 2, FORMICA + 1);
  }
  // il Doc: fermo sul marciapiede con la torcia, a piedi con il passo svelto, o al volante
  const float q = static_cast<float>(viaggio_) / DURATA, dolce = q * q * (3 - 2 * q);
  const int da = porta(da_) + 34, a = porta(s.dove) + 34, x = in_moto() ? da + static_cast<int>(static_cast<float>(a - da) * dolce) : a, verso = in_moto() ? (a < da ? -1 : 1) : -1;
  if (in_moto() && !piedi_) {
    const int muso = x + verso * BERLINA / 2;
    for (int i = 0; i < 190; ++i) { const int alto = 5 + i / 5, px = muso + verso * i; for (int j = 0; j < alto; ++j) if (const int py = 418 + i / 9 + j - alto / 4; px >= 0 && px < LARGO && py < ALTO && retino(px, py) < .8f - static_cast<float>(i) / 230.f) if (Colore& k = t.riga(py)[px]; k < 160) k = chiaro_[k]; }
    for (int i = -BERLINA / 2 + 8; i < BERLINA / 2 - 8; ++i) for (int j = 0; j < 9; ++j) if (const int px = x + i; px >= 0 && px < LARGO && retino(px, j + 450) < 1.1f - .1f * static_cast<float>(j)) if (Colore& k = t.riga(452 + j)[px]; k < 160) k = scuro_[k];
    for (int j = 0; j < BERLINA_H; ++j) for (int i = 0; i < BERLINA; ++i) if (const Colore k = berlina_[u(j * BERLINA + (verso > 0 ? i : BERLINA - 1 - i))]; k != 255) if (const int px = x - BERLINA / 2 + i; px >= 0 && px < LARGO) t.pixel(px, 379 + j - (t_ / 2 % 3 == 0 && j < 58), k);      // la carrozzeria ondeggia appena, le ruote no
  } else {
    const int y0 = 424, passo = in_moto() ? t_ / 3 % 4 : 0;
    luce(t, x + verso * 30, y0 + 6, 30, 9, .9f);
    for (int i = -9; i <= 9; ++i) if (Colore& k = t.riga(y0 + 3)[std::clamp(x + i, 0, LARGO - 1)]; k < 160) k = scuro_[k];
    const auto r = [&](int px, int py, int w, int h, int c) { t.rettangolo(verso > 0 ? x + px : x - px - w, y0 + py, w, h, static_cast<Colore>(FIGURA + c)); };
    const int apre = std::array{0, 3, 0, -3}[u(passo)];
    r(-4 + apre, -14, 4, 15, 0); r(1 - apre, -14, 4, 15, 1); r(-5 + apre, 1, 6, 2, 0); r(1 - apre, 1, 6, 2, 0);             // gambe e scarpe
    r(-6, -33, 12, 20, 2); r(-6, -33, 3, 20, 1); r(-2, -32, 1, 18, 1); r(-7, -30, 2, 12, 1); r(3, -31, 2, 5, 4); r(5, -28, 7, 3, 2); r(11, -28, 4, 3, 4);        // il cappotto, il braccio con la torcia
    r(-3, -42, 8, 9, 4); r(4, -39, 2, 3, 5); r(-3, -42, 3, 9, 3); r(-7, -43, 15, 2, 0); r(-4, -49, 10, 6, 1); r(-4, -45, 10, 1, 3);                              // il viso e il cappello
    t.rettangolo(verso > 0 ? x + 15 : x - 17, y0 - 28, 2, 3, LUME + 9);
    for (int i = 0; i < 34; ++i) for (int j = -i / 5; j <= i / 5 + 1; ++j) { const int px = x + verso * (17 + i), py = y0 - 27 + j + i * 2 / 3; if (px >= 0 && px < LARGO && retino(px, py) < .42f - static_cast<float>(i) * .008f) if (Colore& k = t.riga(py)[px]; k < 160) k = chiaro_[k]; }
  }
  if (formiche_ && viaggio_ >= DURATA - 14 && in_moto()) t.disco(x + 26, 410, 6 + t_ % 3, LUME + 8);      // il lampo della torcia sulle mandibole
  // l'aria della sera
  if (s.cielo == nucleo::Cielo::sereno) return;
  if (lampo) { for (int y = 0; y < ALTO; ++y) for (Colore *k = t.riga(y), *e = k + LARGO; k < e; ++k) if (*k < 160) *k = chiaro_[*k]; }
  else if (fitta) for (int y = 0; y < ALTO; ++y) for (int i = 0; i < LARGO; ++i) if (Colore& k = t.riga(y)[i]; k < 160 && retino(i + t_ / 2, y) < .3f + .12f * static_cast<float>(std::sin(i * .009 + y * .013 + t_ * .03))) k = polvere_[k];
  for (int k = 0; k < (piove ? 520 : fitta ? 330 : 90); ++k) {
    if (piove) { const int px = (k * 79 + t_ * 4) % LARGO, py = (k * 131 + t_ * 21) % (ALTO + 20) - 20; for (int j = 0; j < 13; ++j) if (retino(px, py + j) < .8f) t.pixel(px - j / 4, py + j, static_cast<Colore>(ARIA + (k % 3 == 0))); if (k % 7 == 0) { const int gx = (k * 211 + t_ / 4 * 97) % LARGO, gy = 432 + k * 13 % 20; t.rettangolo(gx, gy, 3, 1, ARIA + 1); t.pixel(gx - 1, gy - 1, ARIA); t.pixel(gx + 3, gy - 1, ARIA); } }
    else t.rettangolo((k * 67 + t_ * (fitta ? 9 + k % 7 : 5 + k % 4)) % (LARGO + 20) - 20, (k * 97 + static_cast<int>(8 * std::sin(k + t_ * .1)) + ALTO) % ALTO, 3 + k % 9, 1 + (k % 11 == 0), fitta ? static_cast<Colore>(ARIA + 2 + (k % 3 == 0)) : Colore{ARIA + 4});
  }
}
