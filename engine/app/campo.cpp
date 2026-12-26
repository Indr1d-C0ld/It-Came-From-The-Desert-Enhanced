#include "app/campo.hpp"

#include <cmath>

#include "grafica/move.hpp"

using namespace grafica;
using namespace nucleo;

namespace {
std::size_t u(int i) { return static_cast<std::size_t>(i); }
constexpr int LUCI = 6;
constexpr Colore SABBIA = 192;
std::uint32_t mischia(std::uint32_t x) { x ^= x >> 15; x *= 0x2c1b3c6du; x ^= x >> 12; x *= 0x297a2d39u; return x ^ x >> 15; }
int dado(int seme, int k) { return static_cast<int>(mischia(static_cast<std::uint32_t>(seme) * 7919u + 13u) % static_cast<std::uint32_t>(k)); }
Colore scurisci(Colore c, int quanto) { return c < 192 ? static_cast<Colore>(c / LUCI * LUCI + std::max(0, c % LUCI - quanto)) : c; }
std::vector<std::uint8_t> raddoppia(const std::vector<std::uint8_t>& s, int w, int h) {                    // Scale2x
  std::vector<std::uint8_t> r(s.size() * 4);
  const auto p = [&](int x, int y) { return s[u(std::clamp(y, 0, h - 1) * w + std::clamp(x, 0, w - 1))]; };
  for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) {
    const auto e = p(x, y), a = p(x, y - 1), b = p(x + 1, y), c = p(x - 1, y), d = p(x, y + 1);
    const std::size_t k = u((y * 2) * w * 2 + x * 2);
    const bool m = a != d && c != b;
    r[k] = m && c == a ? c : e; r[k + 1] = m && a == b ? b : e;
    r[k + u(w * 2)] = m && c == d ? c : e; r[k + u(w * 2 + 1)] = m && d == b ? b : e;
  }
  return r;
}
constexpr int VELOCE = 44;                                                // il jet, in pixel per passo
}  // namespace

Campo::Campo(const Archivio& a, const Valle& v) : v_(&v) {
  const auto ritaglia = [&](const std::string& nome, bool sfondo = false) {
    const Immagine& m = a.immagine(nome);
    std::vector<std::uint8_t> q(m.px.size());
    for (std::size_t i = 0; i < q.size(); ++i) q[i] = m.px[i] == m.chiave || (sfondo && m.px[i] == m.px[0]) ? 255 : static_cast<std::uint8_t>(m.px[i] & 31);
    return Figura{std::move(q), m.w, m.h, m.ox, m.oy};
  };
  const auto tre = [&](const std::string& nome, bool sfondo = false) { Figura g = ritaglia(nome, sfondo); return Figura{triplica(g.px, g.w, g.h), g.w * 3, g.h * 3, g.ox * 3, g.oy * 3}; };
  const auto otto = [&](const std::string& nome) { Figura g = ritaglia(nome); for (int k = 0; k < 3; ++k) { g.px = raddoppia(g.px, g.w, g.h); g.w *= 2; g.h *= 2; } return g; };
  for (int k = 29; k <= 31; ++k) { formiche_.push_back(tre("ANTS/" + std::to_string(k))); formiche_.back().ox = formiche_.back().w / 2; formiche_.back().oy = formiche_.back().h / 2; }
  for (int k = 1; k <= 8; ++k) morte_.push_back(tre("DANT/" + std::to_string(k)));
  for (int k = 1; k <= 9; ++k) tane_.push_back(tre("NEST/" + std::to_string(k), true));
  for (int k = 1; k <= 13; ++k) fumo_.push_back(tre("SMOK/" + std::to_string(k)));
  for (int k = 1; k <= 6; ++k) fiamma_.push_back(tre("GREN/" + std::to_string(k)));
  for (int k = 1; k <= 32; ++k) uomini_.push_back(tre("DUDE/" + std::to_string(k)));
  scafo_ = otto("TANK/3"); torretta_ = otto("TCAN/3"); rottame_ = tre("TCAN/9"); jet_ = tre("JETS/3");
  const auto& c = a.immagine("valle/tessere").colori;
  constexpr std::array<std::array<int, 3>, 7> VOGLIO{{{112, 104, 62}, {84, 78, 48}, {146, 134, 84}, {52, 46, 34}, {30, 24, 22}, {150, 190, 205}, {226, 216, 190}}};     // telo, piega, luce, cabina, gomme, vetro, stella
  for (std::size_t k = 0; k < VOGLIO.size(); ++k) {
    int meglio = 1 << 30;
    for (std::size_t i = 0; i < 32; ++i) { int d = 0; for (std::size_t j = 0; j < 3; ++j) { const int e = c[i * 3 + j] - VOGLIO[k][j]; d += e * e; } if (d < meglio) { meglio = d; tinte_[k] = static_cast<std::uint8_t>(i); } }
  }
}

void Campo::riparti(const Stato_fronte& s) {
  settore_ = s.settore; corazze_ = dopo_ = s.corazza; crollo_ = {}; segni_.clear();
  t_ = fine_ = sfila_ = perduti_ = 0; tiro_ = -1; orologio_ = 1000;
  for (int i = 0; i < 3; ++i) {
    auto& v = attori_[u(i)];
    v.clear();
    for (const int d : s.linee[u(i)]) { v.push_back({d, d}); v.back().variante = dado(static_cast<int>(s.seme) + i * 9 + d, 8); }
    if (!s.corazza[u(i)]) crollo_[u(i)] = 1;
  }
}

void Campo::ordine(const Stato_fronte& prima, int o, const Stato_fronte& dopo) {
  affretta();
  t_ = 0; tiro_ = o; dopo_ = dopo.corazza;
  colpo_ = o < 3 ? 13 : 25;                                                // quando toccherà alle formiche
  bool nuove = false;
  for (int i = 0; i < 3; ++i) {
    auto& v = attori_[u(i)];
    std::size_t vive = 0;
    const bool perso = prima.corazza[u(i)] && !dopo.corazza[u(i)];
    for (std::size_t k = 0; k < v.size(); ++k) {
      Attore& q = v[k];
      if (o % 3 == i && (o >= 3 || k == 0)) { q.muore = o < 3 ? 5 : 3 + posto(q.da) / VELOCE; continue; }
      if (q.da == 1 && prima.corazza[u(i)]) q.morde = colpo_;
      q.parte = colpo_ + (q.morde >= 0 ? 12 : 0);
      if (perso) { q.via = true; q.parte = colpo_ + 12; } else q.a = std::max(static_cast<int>(vive) + 1, q.da - 1);
      ++vive;
    }
    if (dopo.linee[u(i)].size() > vive) { const int d = dopo.linee[u(i)].back(); v.push_back({d, d, colpo_ + 8}); v.back().variante = dado(orologio_ + i, 8); nuove = true; }
  }
  fine_ = colpo_ + (nuove ? 24 : 14);
  for (int i = 0; i < 3; ++i) if (prima.corazza[u(i)] && !dopo.corazza[u(i)]) fine_ = colpo_ + 34;
}

void Campo::chiudi() {
  for (int i = 0; i < 3; ++i) {
    auto& v = attori_[u(i)];
    if (corazze_[u(i)] && !dopo_[u(i)] && !crollo_[u(i)]) crollo_[u(i)] = orologio_;
    for (Attore& q : v) {
      if (q.muore >= 0) { segni_.push_back({9, posto(q.da), fila(i) + 6, orologio_}); segni_.push_back({q.variante, posto(q.da), fila(i), orologio_}); }
      if (q.nato >= 0) segni_.push_back({8, posto(q.da), fila(i) + 4, orologio_});
    }
    std::erase_if(v, [](const Attore& q) { return q.muore >= 0 || q.via; });
    for (Attore& q : v) q = {q.a, q.a, -1, 0, -1, -1, q.variante};
  }
  corazze_ = dopo_;
  t_ = fine_ = 0; tiro_ = -1;
}

void Campo::affretta() { if (fine_) chiudi(); }

void Campo::sfila(int perduti) { affretta(); perduti_ = perduti; sfila_ = 1; }

void Campo::passo(std::vector<std::string>& suoni) {
  ++orologio_;
  if (sfila_) ++sfila_;
  if (!fine_) return;
  if (t_ == 0) suoni.push_back(tiro_ < 3 ? "suono/tank" : "suono/jet");
  ++t_;
  if (tiro_ < 3 && t_ == 5) suoni.push_back("suono/exp");
  if (tiro_ >= 3 && t_ == 8) suoni.push_back("suono/exp");
  if (t_ == colpo_ + 6) {
    bool morsi = false, crollo = false;
    for (std::size_t i = 0; i < 3; ++i) { morsi = morsi || dopo_[i] < corazze_[i]; if (corazze_[i] && !dopo_[i]) { crollo = true; crollo_[i] = orologio_; } }
    corazze_ = dopo_;
    if (crollo) suoni.push_back("suono/carcrash"); else if (morsi) suoni.push_back("suono/met");
  }
  if (t_ == colpo_ + 8) for (const auto& v : attori_) if (!v.empty() && v.back().nato >= 0) { suoni.push_back("suono/ants"); break; }
  if (t_ >= fine_) chiudi();
}

float Campo::dove(const Attore& q) const {
  const float x = static_cast<float>(posto(q.da));
  if (!fine_) return x;
  if (q.morde >= 0 && t_ >= q.morde && t_ < q.morde + 12) return x - 62 * std::sin(static_cast<float>(t_ - q.morde) / 12 * 3.1416f);
  if (t_ <= q.parte) return x;
  if (q.via) return x - static_cast<float>(t_ - q.parte) * 19;
  const float k = std::min(1.f, static_cast<float>(t_ - q.parte) / 11);
  return x + static_cast<float>(posto(q.a) - posto(q.da)) * k;
}

int Campo::carro_x(int i) const {
  int x = CX;
  if (fine_ && tiro_ == i && t_ < 6) x -= std::array{0, 7, 6, 4, 2, 1}[u(t_)];                                  // il rinculo
  if (sfila_ > 14 && corazze_[u(i)]) x += (sfila_ - 14) * (sfila_ - 14) / 9;
  return x;
}

// ---- Disegno -------------------------------------------------------------------------------------------------------

void Campo::suolo(Tela& t, const Stato_fronte& s, int ora) const {
  const auto& g = v_->settore(settore_);
  std::vector<Bagliore> b;
  if (fine_ && tiro_ < 3) {
    if (t_ < 4) b.push_back({CX + 110, fila(tiro_), 150, 2.6f});
    if (t_ >= 5 && t_ < 13) for (const Attore& q : attori_[u(tiro_)]) if (q.muore >= 0) b.push_back({posto(q.da), fila(tiro_), 190, 3.4f * static_cast<float>(13 - t_) / 8});
  }
  if (fine_ && tiro_ >= 3) for (const Attore& q : attori_[u(tiro_ - 3)]) if (q.muore >= 0 && t_ >= q.muore && t_ < q.muore + 9) b.push_back({posto(q.da), fila(tiro_ - 3), 200, 3.4f * static_cast<float>(q.muore + 9 - t_) / 9});
  for (int i = 0; i < 3; ++i) if (!corazze_[u(i)]) b.push_back({CX, fila(i), 130, 1.5f + .5f * std::sin(static_cast<float>(orologio_) * .7f + static_cast<float>(i))});
  std::array<int, LARGO / 4> luce{};
  for (int y = Y0; y < Y1; ++y) {
    if ((y - Y0) % 4 == 0) for (int c = 0; c < LARGO / 4; ++c) {
      const float x = static_cast<float>(c * 4 + 2), dx = (x - 480) / 480, dy = static_cast<float>(y - (Y0 + Y1) / 2) / 214;
      float l = ora == Valle::notte ? 1.7f : 3.8f - .7f * (dx * dx + dy * dy) + .5f * std::sin(x * .011f + static_cast<float>(orologio_) * .008f) * std::sin(static_cast<float>(y) * .017f + x * .004f);
      if (s.tempesta) l -= ora == Valle::notte ? .4f : 1.1f + .5f * std::sin(x * .006f - static_cast<float>(orologio_) * .05f);
      if (ora == Valle::notte) for (int i = 0; i < 3; ++i) if (corazze_[u(i)]) {                                  // i fari dei carri
        const float lx = x - static_cast<float>(carro_x(i) + 44), ly = std::abs(static_cast<float>(y - fila(i)));
        if (lx > 0 && lx < 560 && ly < 14 + lx * .13f) l += 3.3f * (1 - lx / 560) * std::min(1.f, (14 + lx * .13f - ly) / 16);
      }
      for (const Bagliore& q : b) { const float ax = (x - static_cast<float>(q.x)) / static_cast<float>(q.r), ay = static_cast<float>(y - q.y) / static_cast<float>(q.r), d = ax * ax + ay * ay; if (d < 1) l += q.forza * (1 - d); }
      luce[u(c)] = static_cast<int>(l * 16);
    }
    Colore* o = t.riga(y);
    const std::uint8_t* r = g.data() + (y - Y0 + 86) * LARGO;
    for (int x = 0; x < LARGO; ++x) o[x] = static_cast<Colore>(r[x] * LUCI + std::clamp((luce[u(x / 4)] + BAYER[u((y & 3) * 4 + (x & 3))]) >> 4, 0, LUCI - 1));
  }
  // i solchi dei cingoli
  for (int i = 0; i < 3; ++i) for (const int k : {-24, 17}) for (int y = 0; y < 8; ++y) for (int x = 0; x < CX; ++x) if ((x + y / 2) % 9 < 5) { Colore& o = t.riga(fila(i) + k + y)[x]; o = scurisci(o, 1); }
}

void Campo::figura(Tela& t, const Figura& g, int cx, int cy, bool ombra, int luce) const {
  const int x0 = cx - g.ox, y0 = cy - g.oy;
  for (int y = std::max(0, Y0 - y0); y < std::min(g.h, Y1 - y0); ++y) for (int x = std::max(0, -x0); x < std::min(g.w, LARGO - x0); ++x) {
    const auto c = g.px[u(y * g.w + x)];
    if (c == 255) continue;
    Colore& o = t.riga(y0 + y)[x0 + x];
    o = ombra ? scurisci(o, 2) : static_cast<Colore>(c * LUCI + (luce >= 0 ? luce : std::max(2, o < 192 ? o % LUCI : 3)));
  }
}

void Campo::gira(Tela& t, const Figura& g, float cx, float cy, float angolo, float px, float py, int luce, bool ombra) const {
  const float se = std::sin(angolo), co = std::cos(angolo), k = 8 / 3.3f;
  const int r = 72;
  for (int y = std::max(Y0, static_cast<int>(cy) - r); y < std::min(Y1, static_cast<int>(cy) + r); ++y) for (int x = std::max(0, static_cast<int>(cx) - r); x < std::min(LARGO, static_cast<int>(cx) + r); ++x) {
    const float dx = static_cast<float>(x) + .5f - cx, dy = static_cast<float>(y) + .5f - cy;
    const int tx = static_cast<int>(std::floor((dx * co + dy * se) * k + px * 8)), ty = static_cast<int>(std::floor((-dx * se + dy * co) * k + py * 8));
    if (tx < 0 || ty < 0 || tx >= g.w || ty >= g.h) continue;
    const auto c = g.px[u(ty * g.w + tx)];
    if (c == 255) continue;
    Colore& o = t.riga(y)[x];
    o = ombra ? scurisci(o, 2) : static_cast<Colore>(c * LUCI + std::clamp(luce + (dy < -14 ? 1 : dy > 20 ? -1 : 0), 0, LUCI - 1));
  }
}

void Campo::carro(Tela& t, int i, bool sera) const {
  const int x = carro_x(i), y = fila(i), ox = sera ? 8 : -8;
  if (x > LARGO + 90) return;
  const auto fx = static_cast<float>(x), fy = static_cast<float>(y);
  const bool morso = fine_ && !attori_[u(i)].empty() && std::any_of(attori_[u(i)].begin(), attori_[u(i)].end(), [&](const Attore& q) { return q.morde >= 0 && t_ >= q.morde + 4 && t_ < q.morde + 10; });
  const float scossa = morso ? .06f * std::sin(static_cast<float>(t_) * 2.4f) : 0;
  const int mezza = t.riga(y)[std::clamp(x + 52, 0, LARGO - 1)] < 192 ? t.riga(y)[std::clamp(x + 52, 0, LARGO - 1)] % LUCI : 3, luce = std::clamp(mezza, 2, 4);
  if (!corazze_[u(i)]) {                                                   // il relitto brucia
    gira(t, scafo_, fx, fy, .12f, 14, 9.5f, 0, false);
    figura(t, rottame_, x - 4, y - 2, false, 1);
    const int k = orologio_ + i * 5;
    figura(t, fiamma_[u(1 + (k / 3) % 3)], x + 8, y - 6, false, 5); figura(t, fiamma_[u(1 + (k / 4 + 1) % 2)], x - 20, y + 4, false, 5);
    for (int j = 0; j < 6; ++j) { const int e = (k + j * 9) % 54; figura(t, fumo_[u(3 + e / 6)], x + e / 2 - 4, y - 12 - e, false, 1); }
    return;
  }
  gira(t, scafo_, fx + static_cast<float>(ox), fy + 7, scossa, 14, 9.5f, 0, true);
  gira(t, scafo_, fx, fy, scossa, 14, 9.5f, luce, false);
  // la torretta segue la formica più vicina, e quando non ce ne sono si guarda intorno
  const float rinculo = fine_ && tiro_ == i && t_ < 5 ? 5.f - static_cast<float>(t_) : 0;
  const float giro = scossa + (attori_[u(i)].empty() ? .35f * std::sin(static_cast<float>(orologio_) * .035f + static_cast<float>(i) * 2) : .02f * std::sin(static_cast<float>(orologio_) * .09f + static_cast<float>(i)));
  gira(t, torretta_, fx - rinculo + static_cast<float>(ox) * .6f, fy + 4, giro, 8, 5.5f, 0, true);
  gira(t, torretta_, fx - rinculo, fy, giro, 8, 5.5f, luce + 1, false);
  if (morso) for (int k = 0; k < 14; ++k) { const int a = dado(t_ * 31 + k, 46), b = dado(t_ * 17 + k + 99, 50); t.rettangolo(x + 20 + a, y - 25 + b, 2, 2, static_cast<Colore>(k % 3 ? AMBRA : BIANCO)); }
}

void Campo::camion(Tela& t, int x, int y, int quale, bool sera) const {
  const auto quadro = [&](int a, int b, int w, int h, int tinta, int luce) { for (int j = std::max(Y0, y + b); j < std::min(Y1, y + b + h); ++j) for (int i = std::max(0, x + a); i < std::min(LARGO, x + a + w); ++i) t.riga(j)[i] = static_cast<Colore>(tinte_[u(tinta)] * LUCI + luce); };
  const int o = sera ? 6 : -6;
  for (int j = std::max(Y0, y - 12); j < std::min(Y1, y + 24); ++j) for (int i = std::max(0, x - 48 + o); i < std::min(LARGO, x + 50 + o); ++i) t.riga(j)[i] = scurisci(t.riga(j)[i], 2);
  for (const int a : {-38, -22, 26}) { quadro(a, -21, 13, 42, 4, 2); quadro(a + 2, -21, 2, 42, 3, 3); }
  quadro(-49, -17, 66, 34, 4, 1); quadro(-48, -16, 64, 32, 0, 3);
  for (int k = 0; k < 6; ++k) { quadro(-46 + k * 11, -16, 2, 32, 1, 2); quadro(-44 + k * 11, -16, 3, 32, 2, 3); }     // le centine sotto il telo
  quadro(-48, -16, 64, 3, 2, 4); quadro(-48, 13, 64, 3, 1, 1);
  if (quale % 2 == 0) for (int j = -6; j <= 6; ++j) { const int w = 6 - std::abs(j); quadro(-16 - w / 2, j, w + 1, 1, 6, 4); quadro(-16 - (6 - w), j, (6 - w) * 2 + 1, std::abs(j) < 2, 6, 4); }
  quadro(18, -15, 18, 30, 4, 1); quadro(19, -14, 16, 28, 0, 2); quadro(31, -12, 5, 24, 5, 4); quadro(36, -13, 14, 26, 3, 3); quadro(37, -12, 12, 24, 1, 4); quadro(40, -1, 9, 2, 3, 2);
  quadro(49, -11, 2, 5, 6, 5); quadro(49, 6, 2, 5, 6, 5);
}

void Campo::disegna(Tela& t, const Stato_fronte& s, int scelta, int ora, bool sera) const {
  suolo(t, s, ora);
  const int ox = sera ? 7 : -7;
  for (const Segno& q : segni_) {
    const int eta = orologio_ - q.nato;
    if (q.tipo < 8) figura(t, morte_[u(q.tipo)], q.x, q.y);
    else if (q.tipo == 8) { if (eta < 170) figura(t, tane_[u(eta < 14 ? 4 : 5 + std::min(3, (eta - 14) / 40))], q.x, q.y); }
    else for (int y = -20; y <= 20; ++y) for (int x = -38; x <= 38; ++x) { const float d = static_cast<float>(x * x) / 1444 + static_cast<float>(y * y) / 400; if (d < 1 && q.x + x < LARGO && 1 - d > retino(x + 64, y + 64)) { Colore& o = t.riga(q.y + y)[q.x + x]; o = scurisci(o, 2); } }
  }
  // le formiche
  for (const bool ombra : {true, false}) for (int i = 0; i < 3; ++i) for (const Attore& q : attori_[u(i)]) {
    const int x = static_cast<int>(dove(q)) - (sfila_ && perduti_ >= 2 ? sfila_ * 9 : 0), y = fila(i);
    if (q.muore >= 0 && t_ >= q.muore + 2) { if (!ombra) figura(t, morte_[u(q.variante)], x, y); continue; }
    if (sfila_ && perduti_ < 2) {                                         // è finita: tornano sottoterra
      const int e = sfila_ - 2 - q.variante;
      if (e >= 12) { if (!ombra && e < 150) figura(t, tane_[u(e < 26 ? 4 : 5 + std::min(3, (e - 26) / 30))], x, y); continue; }
      if (e >= 0) { if (!ombra) figura(t, tane_[u(3 - e / 3)], x, y); continue; }
    }
    if (q.nato >= 0 && t_ < q.nato + 13) { if (!ombra && t_ >= q.nato) figura(t, tane_[u(std::min(3, (t_ - q.nato) / 3))], x, y + 4); continue; }
    const bool corre = fine_ && t_ > q.parte && q.nato < 0;
    const auto& g = formiche_[u(std::array{0, 1, 2, 1}[u(((corre ? orologio_ * 2 : orologio_ + q.variante * 5) / 4 + i) & 3)])];
    const int su = static_cast<int>(1.6f * std::sin(static_cast<float>(orologio_) * .22f + static_cast<float>(q.variante)));
    figura(t, g, x + (ombra ? ox : 0), y + (ombra ? 9 : su), ombra);
  }
  if (sfila_ && perduti_ < 2) for (int k = 0; k < 5; ++k) { const int x = -70 + sfila_ * 13 - k * 128 - k % 2 * 40; if (x > -60 && x < LARGO + 60) camion(t, x, fila(k % 2) + 69, k, sera); }
  for (int i = 0; i < 3; ++i) carro(t, i, sera);
  if (sfila_ > 14) for (int i = 0; i < 3; ++i) if (corazze_[u(i)]) for (int k = 0; k < 5; ++k) { const int e = (orologio_ + k * 4) % 20; figura(t, fumo_[u(2 + e / 5)], carro_x(i) - 52 - e * 3, fila(i) + (k % 2 ? 16 : -16), false, 3); }
  // l'equipaggio che scappa dal carro appena perduto
  for (int i = 0; i < 3; ++i) if (crollo_[u(i)] > 1) if (const int e = orologio_ - crollo_[u(i)]; e < 60) for (int k = 0; k < 3; ++k) figura(t, uomini_[u(24 + (e / 2 + k) % 4)], CX - 30 - e * 3 - k * 15, fila(i) + 30 + k * 9 - k % 2 * 22);
  // il tiro
  if (fine_ && tiro_ < 3) {
    const int y = fila(tiro_), bocca = CX + 66;
    if (t_ >= 1 && t_ < 4) figura(t, fiamma_[u(4 - t_)], bocca + 10, y, false, 5);
    if (t_ >= 2 && t_ < 14) figura(t, fumo_[u(t_ - 1)], bocca + 14 + t_, y - t_, false, 3);
    for (const Attore& q : attori_[u(tiro_)]) if (q.muore >= 0) {
      const int x = posto(q.da), e = t_ - q.muore;
      if (t_ >= 2 && e < 0) { const int p = bocca + (x - bocca) * (t_ - 1) / 4; t.rettangolo(p - 26, y - 1, 26, 3, AMBRA); t.rettangolo(p - 8, y - 2, 12, 4, BIANCO); }
      if (e >= 0 && e < 6) figura(t, fiamma_[u(std::array{3, 5, 5, 4, 3, 2}[u(e)])], x, y - e, false, 5);
      if (e >= 5 && e < 18) figura(t, fumo_[u(std::min(12, e - 1))], x, y - e, false, 3);
    }
  }
  if (fine_ && tiro_ >= 3) {
    const int i = tiro_ - 3, x = t_ * VELOCE - 60, y = fila(i);
    for (const Attore& q : attori_[u(i)]) if (q.muore >= 0) {
      const int e = t_ - q.muore;
      for (int k = 0; k < 3; ++k) if (const int f = e - k; f >= 0 && f < 6) figura(t, fiamma_[u(std::array{2, 4, 5, 4, 3, 2}[u(f)])], posto(q.da) + (k - 1) * 34, y + (k % 2 ? 22 : -12), false, 5);
      if (e >= 6 && e < 20) figura(t, fumo_[u(std::min(12, e - 2))], posto(q.da), y - e, false, 3);
    }
    figura(t, jet_, x - 40 + (sera ? 60 : -60), y + 52, true);
    figura(t, jet_, x, y - 26, false, ora == Valle::notte ? 3 : 4);
    if (x < LARGO + 150) { for (int k = 0; k < 5; ++k) figura(t, fumo_[u(2 + k)], x - 76 - k * 26, y - 26, false, ora == Valle::notte ? 2 : 4); figura(t, fiamma_[1], x - 62, y - 26, false, 5); }
  }
  if (s.tempesta) for (int i = 0; i < 210; ++i) {
    const int y = Y0 + 2 + dado(i, Y1 - Y0 - 4), lungo = 8 + dado(i + 900, 50), x = (dado(i + 300, LARGO + 80) + orologio_ * (13 + i % 11)) % (LARGO + 80) - 60;
    for (int k = std::max(0, x); k < std::min(LARGO, x + lungo); ++k) if ((k - x) * 4 / lungo + 1 > ((k * 7 + y) & 3)) t.riga(y)[k] = static_cast<Colore>(SABBIA + i % 3);
  }
  if (fine_ || sfila_ || s.esito) return;
  // chi morderà fra un attimo, che cosa colpirà l'ordine scelto, da dove arrivano i rinforzi
  for (int i = 0; i < 3; ++i) {
    const int y = fila(i);
    const auto& v = s.linee[u(i)];
    for (std::size_t k = 0; k < v.size(); ++k) {
      const int x = posto(v[k]);
      if (v[k] == 1 && s.corazza[u(i)]) { const bool su = orologio_ / 8 & 1; t.rettangolo(x - 30, y - 50, 60, 6, NOTTE); t.rettangolo(x - 29, y - 49, 58, 4, su ? BIANCO : ROSSO); }
      if (scelta >= 0 && scelta % 3 == i && (scelta >= 3 || k == 0)) for (const int a : {-1, 1}) for (const int b : {-1, 1}) { t.rettangolo(x + a * 60 - (a > 0 ? 13 : 0), y + b * 41, 14, 2, VERDE); t.rettangolo(x + a * 60, y + b * 41 - (b > 0 ? 11 : 0), 2, 13, VERDE); }
    }
    if (s.turno < Fronte::TURNI && s.corazza[u(i)]) for (const int o : s.ondate[u(s.turno - 1)]) if (o == i) for (int k = 0; k < 3; ++k) {
      const int x = LARGO - 14 - k * 13; const Colore c = (orologio_ / 5 % 4) == k ? BIANCO : AMBRA;
      for (int j = -9; j <= 9; ++j) t.rettangolo(x + std::abs(j) - 9, y + j, 4, 1, c);
    }
  }
}
