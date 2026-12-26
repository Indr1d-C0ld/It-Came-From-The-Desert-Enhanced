#include "app/pista.hpp"

#include <cmath>

#include "grafica/move.hpp"

using namespace grafica;
using namespace nucleo;

namespace {
std::size_t u(int i) { return static_cast<std::size_t>(i); }
constexpr int LUCI = 6;
constexpr float PI = 3.14159265f;
std::uint32_t mischia(std::uint32_t x) { x ^= x >> 15; x *= 0x2c1b3c6du; x ^= x >> 12; x *= 0x297a2d39u; return x ^ x >> 15; }
int dado(int seme, int k) { return static_cast<int>(mischia(static_cast<std::uint32_t>(seme) * 7919u + 13u) % static_cast<std::uint32_t>(k)); }
Colore scurisci(Colore c, int q) { return c < 192 ? static_cast<Colore>(c / LUCI * LUCI + std::max(0, c % LUCI - q)) : c; }
Colore schiarisci(Colore c, int q) { return c < 192 ? static_cast<Colore>(c / LUCI * LUCI + std::min(LUCI - 1, c % LUCI + q)) : c; }
float giro(float a) { return std::remainder(a, 2 * PI); }
constexpr std::array<float, 4> VOLTO{0, PI / 2, PI, -PI / 2};
float inquadra(float y) { return std::clamp(y - (Pista::Y1 - Pista::Y0) / 2, 0.f, 600.f - (Pista::Y1 - Pista::Y0)); }
float disco(float f, float l, float cf, float cl, float rf, float rl) { const float a = (f - cf) / rf, b = (l - cl) / rl; return a * a + b * b; }

// Abiti e capelli dei cinque contatti e del Doc, con i 32 colori della valle: giacca, maniche, testa, falda (0 = senza), raggio della falda
struct Aspetto { int giacca, maniche, testa, falda; float raggio; };
constexpr std::array<Aspetto, 6> ASPETTI{{{21, 31, 8, 0, 0}, {23, 23, 19, 18, 9.5f}, {28, 28, 12, 28, 12.5f}, {19, 19, 7, 0, 0}, {14, 14, 31, 0, 0}, {24, 14, 30, 22, 11.5f}}};
}  // namespace

Pista::Pista(const Archivio& a, const Valle& v) : v_(&v) {
  const auto tre = [&](const std::string& nome, bool sfondo = false) {
    const Immagine& m = a.immagine(nome);
    std::vector<std::uint8_t> q(m.px.size());
    for (std::size_t i = 0; i < q.size(); ++i) q[i] = m.px[i] == m.chiave || (sfondo && m.px[i] == m.px[0]) ? 255 : static_cast<std::uint8_t>(m.px[i] & 31);
    return Figura{triplica(q, m.w, m.h), m.w * 3, m.h * 3};
  };
  for (int k = 1; k <= 32; ++k) formiche_.push_back(tre("ANTS/" + std::to_string(k)));
  for (int k = 1; k <= 13; ++k) fumo_.push_back(tre("SMOK/" + std::to_string(k)));
  for (int k = 1; k <= 6; ++k) fiamma_.push_back(tre("GREN/" + std::to_string(k)));
  for (int k = 1; k <= 9; ++k) tane_.push_back(tre("NEST/" + std::to_string(k), true));
  biplano_ = tre("PLAN/1");
}

void Pista::riparti(const Soccorso& f) {
  prima_ = adesso_ = f.stato();
  settore_ = prima_.settore;
  const auto& p = f.cronaca().percorso;
  dietro_ = dietro_prima_ = !prima_.insieme ? prima_.amico : p.size() > 1 ? p[p.size() - 2] : prima_.doc;
  ora_.doc = VOLTO[u(prima_.verso)]; ora_.amico = -PI / 2;
  t_ = durata_ = DURATA; fine_ = 0; morso_ = 99;
  camera_ = ora_.camera = inquadra(static_cast<float>(prima_.doc.y * 3));
  prima_ora_ = ora_;
}

void Pista::ordine(const Stato_soccorso& prima, const Soccorso& f, int durata) {
  prima_ = prima; adesso_ = f.stato(); durata_ = durata;
  t_ = 0;
  dietro_prima_ = dietro_;
  const auto& p = f.cronaca().percorso;
  if (f.stato().insieme && !(f.stato().doc == f.stato().amico && f.cronaca().incontro == f.stato().turno)) {      // il posto precedente, saltando i passi fermi
    for (std::size_t i = p.size(); i-- > 0;) if (!(p[i] == p.back())) { dietro_ = p[i]; break; }
  }
  if (f.stato().salute < prima_.salute) morso_ = 0;
}

void Pista::chiudi(bool salvo) { salvo_ = salvo; fine_ = 1; }

void Pista::passo(std::vector<std::string>& suoni) {
  ++orologio_;
  if (morso_ < 99) ++morso_;
  if (fine_) { if (++fine_ == 14 && salvo_) suoni.push_back("suono/tank"); }
  if (t_ < durata_) ++t_;
  prima_ora_ = ora_;
  const float k = quanto(0);
  const auto d = fra(prima_.doc, adesso_.doc, k), q = fra(dietro_prima_, dietro_, k);
  ora_.camera += (inquadra(d[1]) - ora_.camera) * .3f;
  ora_.doc += giro(VOLTO[u(adesso_.verso)] - ora_.doc) * .45f;
  if (adesso_.insieme && std::hypot(d[0] - q[0], d[1] - q[1]) > 6) ora_.amico += giro(std::atan2(d[0] - q[0], q[1] - d[1]) - ora_.amico) * .45f;
}

std::array<float, 2> Pista::fra(const Posto& da, const Posto& a, float k) const {
  return {(static_cast<float>(da.x) + static_cast<float>(a.x - da.x) * k) * 3, (static_cast<float>(da.y) + static_cast<float>(a.y - da.y) * k) * 3};
}

// ---- Mattoni -------------------------------------------------------------------------------------------------------

void Pista::figura(Tela& t, const Figura& g, int x0, int y0, bool ombra, int luce) const {
  for (int y = std::max(0, Y0 - y0); y < std::min(g.h, Y1 - y0); ++y) for (int x = std::max(0, -x0); x < std::min(g.w, LARGO - x0); ++x) {
    const auto c = g.px[u(y * g.w + x)];
    if (c == 255) continue;
    Colore& o = t.riga(y0 + y)[x0 + x];
    o = ombra ? scurisci(o, 2) : static_cast<Colore>(c * LUCI + (luce >= 0 ? luce : std::max(2, o < 192 ? o % LUCI : 3)));
  }
}

void Pista::quadro(Tela& t, int x, int y, int w, int h, int tinta, int luce) const {
  for (int j = std::max(Y0, y); j < std::min(Y1, y + h); ++j) for (int i = std::max(0, x); i < std::min(LARGO, x + w); ++i) t.riga(j)[i] = static_cast<Colore>(tinta * LUCI + std::clamp(luce, 0, LUCI - 1));
}

void Pista::ombra(Tela& t, int x, int y, int w, int h) const {
  for (int j = std::max(Y0, y); j < std::min(Y1, y + h); ++j) for (int i = std::max(0, x); i < std::min(LARGO, x + w); ++i) t.riga(j)[i] = scurisci(t.riga(j)[i], 2);
}

// Una persona dall'alto. Ogni pixel si riporta nel verso di chi cammina: f in avanti, l verso destra
void Pista::persona(Tela& t, float x, float y, float angolo, float fase, int chi, int luce, int sotto) const {
  const Aspetto& a = ASPETTI[u(chi)];
  const float se = std::sin(angolo), co = std::cos(angolo), passo = std::sin(fase) * 6;
  for (int j = -19; j <= 19; ++j) for (int i = -19; i <= 19; ++i) {
    const int px = static_cast<int>(x) + i, py = static_cast<int>(y) + j;
    if (px < 0 || px >= LARGO || py < Y0 || py >= sotto) continue;
    const auto fi = static_cast<float>(i), fj = static_cast<float>(j), f = fi * se - fj * co, l = fi * co + fj * se;
    int c = -1;
    float d = 0, cf = 0, cl = 0, r = 1, su = 0;                                  // il centro e il raggio della sfera che dà la luce
    const auto prova = [&](float nf, float nl, float rf, float rl, int tinta, float alza) { if (c < 0) { const float q = disco(f, l, nf, nl, rf, rl); if (q < 1) { c = tinta; d = q; cf = nf; cl = nl; r = std::max(rf, rl); su = alza; } } };
    // la testa e quello che ci sta sopra
    if (chi == 0) { prova(0, 7.6f, 2.6f, 2.2f, 21, 1); prova(0, -7.6f, 2.6f, 2.2f, 21, 1); if (std::abs(f) < 1.2f && std::abs(l) < 8) prova(0, 0, 9, 9, 13, 1); prova(-8.5f, 0, 5, 3, 8, .4f); prova(-1, 0, 7.4f, 7, 8, .8f); prova(3, 0, 5.5f, 5.5f, 31, .6f); }
    if (chi == 1) { prova(1.5f, 0, 1.6f, 1.6f, 7, 1); prova(0, 0, 7.4f, 7.4f, 19, .9f); prova(5, 0, 5, 6, 18, .3f); }
    if (chi == 2) { if (disco(f, l, 0, 0, 6.8f, 6.8f) > .72f) prova(0, 0, 6.8f, 6.8f, 23, .5f); prova(0, 0, 6.4f, 6.4f, 12, 1); prova(0, 0, 12.5f, 12.5f, 28, .5f); }
    if (chi == 3) { prova(-1, 0, 7.4f, 7.2f, (static_cast<int>(l + 20) % 3) ? 7 : 28, .7f); prova(4, 0, 4.5f, 5.5f, 31, .6f); }
    if (chi == 4) { prova(.5f, 0, 5.6f, 5.2f, 31, 1); prova(-1, 0, 7.2f, 7.4f, 13, .4f); prova(5.5f, 0, 2.5f, 5, 14, .8f); }
    if (chi == DOC) { if (disco(f, l, 0, 0, 7, 6) > .7f) prova(0, 0, 7, 6, 8, .4f); prova(0, 0, 6.4f, 5.4f, 30, 1); prova(0, 0, 11.5f, 10.5f, 22, .5f); }
    // braccia, spalle, piedi
    prova(passo + 5, 11.5f, 2.6f, 2.6f, 31, .6f); prova(-passo + 5, -11.5f, 2.6f, 2.6f, 31, .6f);
    if (chi == DOC) { prova(-2, 10, 5, 4, 27, .5f); if (std::abs(l - f * .8f) < 1.3f) prova(0, 0, 8, 12.5f, 27, .3f); }
    if (chi == 1) prova(0, 0, 4.5f, 5, 14, .4f);                                  // il collo di pelo
    if (chi == 2 && l < -4 && l > -8 && std::abs(f - 4) < 2) prova(4, -6, 3, 3, 7, 1);      // la stella
    prova(passo * .6f + 1, 11, 6, 3.8f, a.maniche, .4f); prova(-passo * .6f + 1, -11, 6, 3.8f, a.maniche, .4f);
    prova(0, 0, 7.5f, 13, a.giacca, .3f);
    if (chi == 4) prova(-7, 0, 6, 9, 14, .1f);                                   // il camice che svolazza
    prova(-passo * 1.3f, 5, 6, 3.2f, 8, 0); prova(passo * 1.3f, -5, 6, 3.2f, 8, 0);
    if (c < 0) continue;
    // la luce viene da in alto a sinistra sulla tela
    const float nf = (f - cf) / r, nl = (l - cl) / r, nx = nf * se + nl * co, ny = -nf * co + nl * se;
    const float v = static_cast<float>(luce) + .4f + su - (nx + ny) * 1.5f - (d > .82f ? 1.1f : 0.f) + (static_cast<float>(BAYER[u((py & 3) * 4 + (px & 3))]) - 8) / 20;
    t.riga(py)[px] = static_cast<Colore>(c * LUCI + std::clamp(static_cast<int>(std::floor(v)), 0, LUCI - 1));
  }
}

// Il furgone del Doc, muso a sinistra: x, y il centro
void Pista::furgone(Tela& t, int x, int y, int fari) const {
  for (const int a : {-44, 26}) { quadro(t, x + a, y - 29, 20, 58, 8, 1); quadro(t, x + a + 3, y - 29, 3, 58, 9, 2); quadro(t, x + a + 11, y - 29, 3, 58, 9, 2); }
  quadro(t, x - 60, y - 24, 118, 48, 27, 1);
  quadro(t, x - 59, y - 23, 116, 46, 5, 3);
  quadro(t, x - 59, y - 23, 116, 4, 1, 5); quadro(t, x - 59, y + 18, 116, 5, 5, 1);
  // il cassone: assi, bordi, una corda e due taniche
  quadro(t, x - 2, y - 18, 56, 36, 27, 1);
  for (int k = 0; k < 6; ++k) { quadro(t, x, y - 17 + k * 6, 52, 5, 30, 3 - k % 2); quadro(t, x, y - 17 + k * 6, 52, 1, 28, 4); for (const int c : {4, 47}) quadro(t, x + c, y - 15 + k * 6, 2, 2, 8, 1); }
  for (const int k : {0, 1}) { quadro(t, x + 3 + k * 15, y - 16, 12, 10, 19, 3); quadro(t, x + 3 + k * 15, y - 16, 12, 2, 20, 5); quadro(t, x + 6 + k * 15, y - 13, 6, 2, 18, 1); }
  // la cabina: tetto lucido, vetri, cofano, fari
  quadro(t, x - 30, y - 21, 29, 42, 27, 1); quadro(t, x - 24, y - 19, 20, 38, 5, 4); quadro(t, x - 22, y - 17, 16, 5, 6, 5); quadro(t, x - 24, y + 14, 20, 5, 5, 2);
  quadro(t, x - 30, y - 17, 6, 34, 18, 4); for (int k = 0; k < 9; ++k) quadro(t, x - 30 + k / 2, y - 14 + k, 2, 1, 14, 5);
  quadro(t, x - 57, y - 20, 25, 40, 5, 3); quadro(t, x - 56, y - 19, 23, 4, 6, 5); quadro(t, x - 53, y - 3, 20, 2, 1, 5); quadro(t, x - 53, y + 1, 20, 1, 5, 1);
  quadro(t, x - 63, y - 22, 5, 44, 13, 4); quadro(t, x - 63, y + 14, 5, 8, 13, 2);
  for (const int k : {-19, 12}) { quadro(t, x - 60, y + k, 4, 7, 14, fari ? 5 : 3); }
  for (const int k : {-20, 14}) quadro(t, x + 56, y + k, 3, 6, 21, 4);
}

void Pista::mezzo(Tela& t, int chi, int x, int y) const {
  const bool lampo = orologio_ / 6 & 1;
  if (chi == 0 || chi == 2) {                                                    // il furgone di KBUG, o la volante di Ken
    const bool v = chi == 2;
    ombra(t, x - 50, y - 16, 112, 48);
    for (const int a : {-36, 26}) { quadro(t, x + a, y - 27, 17, 54, 8, 1); quadro(t, x + a + 5, y - 27, 3, 54, 9, 2); }
    const int base = v ? 8 : 14, tetto = v ? 14 : 13;
    quadro(t, x - 54, y - 23, 110, 46, 9, 1); quadro(t, x - 53, y - 22, 108, 44, base, 3); quadro(t, x - 53, y - 22, 108, 4, v ? 11 : 14, v ? 4 : 5); quadro(t, x - 53, y + 17, 108, 5, base, 1);
    if (v) { quadro(t, x - 18, y - 20, 42, 40, 18, 3); quadro(t, x - 11, y - 18, 29, 36, tetto, 4); quadro(t, x - 11, y + 12, 29, 6, tetto, 2); quadro(t, x + 1, y - 12, 7, 11, 21, lampo ? 5 : 2); quadro(t, x + 1, y + 1, 7, 11, 25, lampo ? 2 : 5); quadro(t, x - 50, y - 1, 30, 2, 11, 4);
    } else {
      quadro(t, x - 40, y - 18, 7, 36, 18, 3); quadro(t, x - 30, y - 18, 82, 36, tetto, 4); quadro(t, x - 30, y + 12, 82, 6, tetto, 2); quadro(t, x - 26, y - 14, 74, 3, 21, 4); quadro(t, x - 26, y + 8, 74, 3, 21, 3);
      for (int k = -11; k <= 11; ++k) for (int i = -11; i <= 11; ++i) if (const int d = i * i + k * k; d < 128) quadro(t, x + 26 + i, y + k, 1, 1, d < 9 ? 21 : 13, d < 9 ? 5 : 1 + (i + k < 0) + d / 50);      // la parabola
      quadro(t, x - 16, y - 1, 26, 2, 8, 1); if (lampo) quadro(t, x - 17, y - 2, 4, 4, 21, 5);
    }
  } else if (chi == 1) {                                                         // il biplano con una ruota nella sabbia
    const float se = std::sin(.42f), co = std::cos(.42f);
    for (const bool om : {true, false}) for (int j = -62; j <= 62; ++j) for (int i = -62; i <= 62; ++i) {
      const int px = x + i + (om ? -9 : 0), py = y + j + (om ? 10 : 0);
      if (px < 0 || px >= LARGO || py < Y0 || py >= Y1) continue;
      const float fi = static_cast<float>(i), fj = static_cast<float>(j);
      const int sx = static_cast<int>(std::floor((fi * co + fj * se) * .92f)) + biplano_.w / 2, sy = static_cast<int>(std::floor((-fi * se + fj * co) * .92f)) + biplano_.h / 2;
      if (sx < 0 || sy < 0 || sx >= biplano_.w || sy >= biplano_.h) continue;
      const auto c = biplano_.px[u(sy * biplano_.w + sx)];
      if (c == 255) continue;
      Colore& o = t.riga(py)[px];
      o = om ? scurisci(o, 2) : static_cast<Colore>(c * LUCI + std::max(3, o < 192 ? o % LUCI : 3));
    }
  } else if (chi == 3) {                                                         // il generatore e il palo con i fari
    ombra(t, x - 36, y - 10, 62, 44);
    quadro(t, x - 28, y - 20, 58, 44, 8, 1); quadro(t, x - 27, y - 19, 56, 42, 7, 3); quadro(t, x - 27, y - 19, 56, 3, 7, 5); quadro(t, x - 27, y + 18, 56, 5, 28, 1);
    for (int k = 0; k < 6; ++k) quadro(t, x - 22 + k * 5, y - 12, 3, 28, 8, 2);
    quadro(t, x + 12, y - 12, 13, 13, 12, 3); quadro(t, x + 14, y - 10, 9, 9, 8, 1); quadro(t, x + 16 + orologio_ / 3 % 3, y - 9 + orologio_ / 5 % 4, 2, 4, 21, 5); quadro(t, x + 13, y + 6, 4, 4, lampo ? 21 : 5, lampo ? 5 : 2);
    for (int k = 0; k < 30; ++k) quadro(t, x - 30 - k, y + 6 + static_cast<int>(4 * std::sin(static_cast<float>(k) * .35f)), 2, 2, 8, 0);
    quadro(t, x - 68, y - 5, 12, 22, 12, 3); for (const int k : {-4, 7}) { quadro(t, x - 70, y + k, 9, 8, 14, 5); quadro(t, x - 68, y + k + 2, 4, 4, 7, 5); }
  } else {                                                                       // le casse di Wells e il campione nel barattolo
    const auto cassa = [&](int a, int b, int w, int h) { ombra(t, x + a - 6, y + b + 8, w, h); quadro(t, x + a, y + b, w, h, 27, 1); for (int k = 0; k < h / 7; ++k) { quadro(t, x + a + 1, y + b + 1 + k * 7, w - 2, 6, 28, 3); quadro(t, x + a + 1, y + b + 1 + k * 7, w - 2, 1, 31, 4); } quadro(t, x + a + 4, y + b + 1, 4, h - 2, 30, 3); quadro(t, x + a + w - 8, y + b + 1, 4, h - 2, 30, 2); };
    cassa(-34, -30, 40, 29); cassa(12, -18, 36, 36); cassa(-26, 6, 34, 29);
    const int polso = static_cast<int>(1.5f + 1.5f * std::sin(static_cast<float>(orologio_) * .16f));
    for (int k = -9; k <= 9; ++k) for (int i = -9; i <= 9; ++i) if (const int d = i * i + k * k; d < 84) quadro(t, x - 14 + i, y - 16 + k, 1, 1, d > 62 ? 14 : 20, d > 62 ? 4 : 3 + polso - d / 30);
    quadro(t, x - 17, y - 18, 6, 4, 21, 3 + polso / 2); quadro(t, x - 19, y - 22, 3, 3, 14, 5);
  }
}

// ---- Scena ---------------------------------------------------------------------------------------------------------

void Pista::suolo(Tela& t, const Soccorso& f, Aria a, float dx, float dy, float angolo) const {
  const Stato_soccorso& s = f.stato();
  const auto& g = v_->settore(settore_);
  const int cam = static_cast<int>(std::round(camera_));
  const bool notte = a.ora == Valle::notte;
  const auto vy = [&](int y) { return static_cast<float>(y * 3 - cam + Y0); };
  std::vector<Bagliore> b;
  if (s.dura) b.push_back({static_cast<float>(s.razzo.x * 3), vy(s.razzo.y), notte ? 250.f : 170.f, (notte ? 4.2f : 1.9f) + .5f * std::sin(static_cast<float>(orologio_) * 1.7f)});
  if (notte) {
    if (!s.insieme) b.push_back({static_cast<float>(s.amico.x * 3 + 40), vy(s.amico.y), 190, 2.8f});
    if (!fine_ || salvo_) b.push_back({70, vy(s.base.y), 150, 2.4f});
    b.push_back({dx, dy, 74, 1.6f});
  }
  const float se = std::sin(angolo), co = -std::cos(angolo);
  std::array<int, LARGO / 4> luce{};
  for (int y = Y0; y < Y1; ++y) {
    const auto fy = static_cast<float>(y);
    if ((y - Y0) % 4 == 0) for (int c = 0; c < LARGO / 4; ++c) {
      const float x = static_cast<float>(c * 4 + 2), wy = fy + camera_, vx = (x - 480) / 480, vv = (fy - 242) / 214;
      float l = notte ? 1.6f : 3.9f - .6f * (vx * vx + vv * vv) + .5f * std::sin(x * .011f + static_cast<float>(orologio_) * .008f) * std::sin(wy * .017f + x * .004f);
      if (a.tempesta) l -= notte ? .2f : 1.1f + .5f * std::sin(x * .006f - static_cast<float>(orologio_) * .05f);
      if (notte) {                                                               // la torcia del Doc
        const float px = x - dx, py = fy - dy, av = px * se + py * co, la = std::abs(px * co - py * se);
        if (av > 0 && av < 330 && la < 9 + av * .36f) l += 3.4f * (1 - av / 330) * std::min(1.f, (9 + av * .36f - la) / 22);
      }
      for (const Bagliore& q : b) { const float ax = (x - q.x) / q.r, ay = (fy - q.y) / q.r, d = ax * ax + ay * ay; if (d < 1) l += q.forza * (1 - d); }
      if (morso_ < 6) l -= .3f * static_cast<float>(6 - morso_);
      luce[u(c)] = static_cast<int>(l * 16);
    }
    Colore* o = t.riga(y);
    const std::uint8_t* r = g.data() + std::clamp(y - Y0 + cam, 0, 599) * LARGO;
    for (int x = 0; x < LARGO; ++x) o[x] = static_cast<Colore>(r[x] * LUCI + std::clamp((luce[u(x / 4)] + BAYER[u((y & 3) * 4 + (x & 3))]) >> 4, 0, LUCI - 1));
  }
}

void Pista::disegna(Tela& t, const Soccorso& f, const std::vector<int>& via, bool guida, Aria a, float frazione) const {
  const Stato_soccorso& s = f.stato();
  const float k = quanto(frazione);
  const auto misto = [&](float x, float y) { return x + (y - x) * std::clamp(frazione, 0.f, 1.f); };
  camera_ = misto(prima_ora_.camera, ora_.camera);
  const float angolo = misto(prima_ora_.doc, ora_.doc), angolo_amico = misto(prima_ora_.amico, ora_.amico), giu = static_cast<float>(Y0) - std::round(camera_);
  const auto in_vista = [&](const Posto& da, const Posto& b) { const auto q = fra(da, b, k); return std::array{q[0], q[1] + giu}; };
  const auto [dx, dy] = in_vista(prima_.doc, s.doc);
  suolo(t, f, a, dx, dy, angolo);
  const int cam = static_cast<int>(std::round(camera_));
  const auto vy = [&](int y) { return y * 3 - cam + Y0; };
  const int ox = a.sera ? 7 : -7;
  const bool notte = a.ora == Valle::notte, partito = fine_ > 12 && salvo_;

  // la griglia dei passi, solo intorno al Doc
  if (!s.esito) for (int gx = Soccorso::X0; gx <= Soccorso::X1; gx += 12) for (int gy = Soccorso::Y0; gy <= Soccorso::Y1; gy += 12) if (std::abs(gx - s.doc.x) + std::abs(gy - s.doc.y) <= 84) for (int j = 0; j < 2; ++j) for (int i = 0; i < 2; ++i) {
    const int px = gx * 3 + i, py = vy(gy) + j;
    if (py >= Y0 && py < Y1) t.riga(py)[px] = schiarisci(t.riga(py)[px], 2);
  }
  // le orme, le macchie, le bruciature dei razzi
  const auto& c = f.cronaca();
  for (std::size_t i = 1; i < c.percorso.size(); ++i) {
    const Posto p = c.percorso[i - 1], q = c.percorso[i];
    if (p == q) continue;
    for (int m = 0; m < 3; ++m) for (const int lato : {-3, 3}) {
      const int px = p.x * 3 + (q.x - p.x) * m + (q.y != p.y ? lato : 0) + (lato > 0 ? (q.x - p.x) / 2 : 0), py = vy(p.y) + (q.y - p.y) * m + (q.x != p.x ? lato : 0) + (lato > 0 ? (q.y - p.y) / 2 : 0);
      for (int j = 0; j < 3; ++j) for (int n = 0; n < 3; ++n) if (py + j >= Y0 && py + j < Y1) { Colore& o = t.riga(py + j)[std::clamp(px + n, 0, LARGO - 1)]; o = scurisci(o, 1); }
    }
  }
  for (const Posto& p : c.lanci) for (int j = -13; j <= 13; ++j) for (int i = -20; i <= 20; ++i) { const float d = disco(static_cast<float>(i), static_cast<float>(j), 0, 0, 20, 13); const int px = p.x * 3 + i, py = vy(p.y) + j; if (d < 1 && 1 - d > retino(px, py) && py >= Y0 && py < Y1) t.riga(py)[px] = scurisci(t.riga(py)[px], 2); }
  for (const Posto& p : c.ferite) for (int i = 0; i < 16; ++i) quadro(t, p.x * 3 - 14 + dado(p.x * 40 + p.y + i, 29), vy(p.y) - 9 + dado(p.x + p.y * 40 + i, 19), 2 + i % 3, 2 + i % 2, 21, 1 + i % 2);

  // la via consigliata
  if (!s.esito) { Posto p = s.doc; int n = 0; for (const int o : via) { if (o < 4) { p.x += std::array{0, 12, 0, -12}[u(o)]; p.y += std::array{-12, 0, 12, 0}[u(o)]; } const int py = vy(p.y); if (py < Y0 + 4 || py > Y1 - 5) continue;
      if (o == Soccorso::RAZZO) { t.cornice(p.x * 3 - 8, py - 8, 17, 17, ROSSO); t.cornice(p.x * 3 - 7, py - 7, 15, 15, AMBRA); }
      else if ((n++ - orologio_ / 3) % 4 == 0) t.rettangolo(p.x * 3 - 3, py - 3, 6, 6, ACQUA); else t.rettangolo(p.x * 3 - 1, py - 1, 3, 3, ACQUA); } }

  // il mezzo abbandonato, la meta, il furgone
  if (f.chi() >= 0) mezzo(t, f.chi(), 888, vy(s.amico.y) + (s.amico.y < 60 ? 14 : 0));
  const auto angoli = [&](int px, int py, int r, Colore tinta) { for (const int i : {-1, 1}) for (const int j : {-1, 1}) { const int by = py + j * r; if (by < Y0 || by >= Y1 - 2) continue; t.rettangolo(px + i * r - (i > 0 ? 9 : 0), by, 10, 2, tinta); if (by - (j > 0 ? 8 : 0) >= Y0 && by + 10 < Y1) t.rettangolo(px + i * r, by - (j > 0 ? 8 : 0), 2, 10, tinta); } };
  const int va = partito ? (fine_ - 12) * (fine_ - 12) / 5 : 0;
  if (!s.esito || salvo_) {
    ombra(t, 20 - 58 + ox - va, vy(s.base.y) - 14, 116, 46);
    furgone(t, 20 - va, vy(s.base.y), notte);
    if (partito) for (int i = 0; i < 9; ++i) { const int e = (orologio_ + i * 3) % 27; figura(t, fumo_[u(2 + e / 4)], 78 - va + e * 4 - 20, vy(s.base.y) - 34 + (i % 3) * 14 - e / 3, false, notte ? 2 : 4); }
  }
  if (!s.esito) angoli(s.insieme ? s.base.x * 3 : s.amico.x * 3, vy(s.insieme ? s.base.y : s.amico.y), 24 + (orologio_ / 5 % 3), s.insieme ? VERDE : AMBRA);

  // il razzo: scintille, fumo, un cuore che acceca
  if (s.dura) {
    const int px = s.razzo.x * 3, py = vy(s.razzo.y);
    if (py > Y0 + 6 && py < Y1 - 6) {
      for (int i = 0; i < 5; ++i) { const int e = (orologio_ + i * 6) % 30; figura(t, fumo_[u(3 + e / 5)], px - 20 + e / 2, py - 26 - e * 2, false, notte ? -1 : 4); }
      figura(t, fiamma_[u(1 + orologio_ / 2 % 2)], px - fiamma_[u(1 + orologio_ / 2 % 2)].w / 2, py - fiamma_[u(1 + orologio_ / 2 % 2)].h / 2, false, 5);
      for (int i = 0; i < 26; ++i) { const float w = static_cast<float>(dado(orologio_ / 2 * 31 + i, 628)) / 100, r = 6 + static_cast<float>(dado(orologio_ * 17 + i, 26)); const int x = px + static_cast<int>(std::cos(w) * r), y = py + static_cast<int>(std::sin(w) * r * .8f); if (y > Y0 && y < Y1 - 2) t.rettangolo(x, y, 2, 2, i % 3 ? AMBRA : BIANCO); }
    }
  }

  // le formiche; quando è finita male corrono oltre
  const int corsa = fine_ && !salvo_ ? fine_ * 11 : 0;
  std::array<std::array<int, 2>, 6> dove{};
  for (int i = 0; i < s.quante; ++i) {
    const Inseguitrice &q = s.formiche[u(i)], &p = prima_.formiche[u(i)];
    const auto v = in_vista({p.x, p.y}, {q.x, q.y});
    dove[u(i)] = {static_cast<int>(v[0]) - corsa, static_cast<int>(v[1])};
  }
  for (const bool om : {true, false}) for (int i = 0; i < s.quante; ++i) {
    const Inseguitrice& q = s.formiche[u(i)];
    const int posa = corsa ? 28 + orologio_ / 2 % 3 : q.posa + std::array{0, 1, 2, 1}[u((s.turno * 2 + (t_ >= durata_ / 2)) % 4)];
    const auto& g = formiche_[u(posa)];
    const int px = dove[u(i)][0], py = dove[u(i)][1];
    figura(t, g, px + (om ? ox : 0), py + (om ? 9 : 0), om);
    if (om) continue;
    const auto [w, h] = Soccorso::misura(posa);
    if (q.aggancio && !s.storditi && !s.esito && py - 9 > Y0 && py < Y1) { t.rettangolo(px + w * 3 / 2 - 15, py - 9, 30, 5, NOTTE); t.rettangolo(px + w * 3 / 2 - 14, py - 8, 28, 3, s.dura ? AMBRA : ROSSO); }
    if (s.storditi) for (int n = 0; n < 5; ++n) { const float an = static_cast<float>(orologio_) * .3f + static_cast<float>(n) * 1.256f; const int sy = py + h * 3 / 2 + static_cast<int>(std::sin(an) * 14); if (sy > Y0 && sy < Y1 - 3) t.rettangolo(px + w * 3 / 2 + static_cast<int>(std::cos(an) * 34), sy, 3, 3, n % 2 ? ACQUA : BIANCO); }
  }

  // le persone: l'ombra, poi il corpo. Chi è protetto lampeggia
  const auto omino = [&](float px, float py, float an, float fase, int chi) {
    const int ix = static_cast<int>(px), iy = static_cast<int>(py);
    for (int j = -10; j <= 10; ++j) for (int i = -14; i <= 14; ++i) if (i * i * 100 + j * j * 196 < 19600) { const int x = ix + i + ox / 2, y = iy + j + 7; if (x >= 0 && x < LARGO && y >= Y0 && y < Y1) t.riga(y)[x] = scurisci(t.riga(y)[x], 2); }
    const Colore sotto = iy >= Y0 && iy < Y1 ? t.riga(iy)[std::clamp(ix, 0, LARGO - 1)] : Colore{0};
    persona(t, px, py, an, fase, chi, std::clamp(sotto < 192 ? sotto % LUCI + 1 : 3, 2, 4));
  };
  const bool cammina = t_ < durata_ && !(prima_.doc == s.doc);
  const float fase = cammina ? (static_cast<float>(s.turno) + k) * PI : 0;
  if (f.chi() >= 0 && !partito) {
    if (!s.insieme) omino(static_cast<float>(s.amico.x * 3), static_cast<float>(vy(s.amico.y)), -PI / 2 + .3f * std::sin(static_cast<float>(orologio_) * .1f), static_cast<float>(orologio_) * .35f, f.chi());
    else {
      const auto v = in_vista(dietro_prima_, dietro_);
      if (std::hypot(dx - v[0], dy - v[1]) > 6) omino(v[0], v[1], angolo_amico, fase + 1.5f, f.chi());
      else omino(v[0] + 22, v[1] + 4, angolo, 0, f.chi());                      // appena incontrati: accanto
    }
  }
  if (!partito && !(s.scudo && !s.esito && orologio_ / 2 % 3 == 0)) omino(dx, dy, s.esito == 101 && fine_ ? 1.2f : angolo, fase, DOC);
  if (morso_ < 8) for (int i = 0; i < 22; ++i) { const float w = static_cast<float>(dado(i + morso_, 628)) / 100, r = static_cast<float>(morso_ * 4 + dado(i * 7, 12)); const int y = static_cast<int>(dy + std::sin(w) * r); if (y > Y0 && y < Y1 - 4) t.rettangolo(static_cast<int>(dx + std::cos(w) * r), y, 3, 3, i % 3 ? ROSSO : BIANCO); }

  // le quattro mosse: verdi, o rosse se costano una ferita
  if (guida && !s.esito && !occupato()) for (int o = 0; o < 4; ++o) if (f.posso(o)) {
    const Colore tinta = f.rischio(o) ? ROSSO : VERDE;
    const int px = s.doc.x * 3 + std::array{0, 36, 0, -36}[u(o)], py = vy(s.doc.y) + std::array{-36, 0, 36, 0}[u(o)];
    if (py < Y0 + 8 || py > Y1 - 9) continue;
    for (int j = 0; j < 7; ++j) { const int w = 13 - j * 2; if (o == 0) t.rettangolo(px - w / 2, py + 3 - j, w, 1, tinta); if (o == 2) t.rettangolo(px - w / 2, py - 3 + j, w, 1, tinta); if (o == 1) t.rettangolo(px - 3 + j, py - w / 2, 1, w, tinta); if (o == 3) t.rettangolo(px + 3 - j, py - w / 2, 1, w, tinta); }
  }

  if (a.tempesta) for (int i = 0; i < 210; ++i) {
    const int y = Y0 + 2 + dado(i, Y1 - Y0 - 4), lungo = 8 + dado(i + 900, 50), x = (dado(i + 300, LARGO + 80) + orologio_ * (13 + i % 11)) % (LARGO + 80) - 60;
    for (int n = std::max(0, x); n < std::min(LARGO, x + lungo); ++n) if ((n - x) * 4 / lungo + 1 > ((n * 7 + y) & 3)) t.riga(y)[n] = static_cast<Colore>(192 + i % 3);
  }
  // chi è fuori dal quadro si annuncia dal bordo
  if (!s.esito) for (int i = 0; i < s.quante; ++i) {
    const int cx = std::clamp(dove[u(i)][0] + 54, 14, LARGO - 15), my = dove[u(i)][1] + 50;
    if (my > Y0 && my < Y1) continue;
    const Colore tinta = s.formiche[u(i)].aggancio ? ROSSO : AMBRA;
    for (int j = 0; j < 8; ++j) t.rettangolo(cx - j, my <= Y0 ? Y0 + 5 + j : Y1 - 6 - j, j * 2 + 1, 1, tinta);
  }
}

void Pista::radar(Tela& t, const Soccorso& f, int x, int y) const {
  const Stato_soccorso& s = f.stato();
  t.rettangolo(x, y, 128, 80, BUIO); t.cornice(x, y, 128, 80, BORDO);
  const auto punto = [&](int px, int py, int r, Colore c) { t.rettangolo(x + std::clamp(px * 2 / 5, r, 127 - r) - r, y + std::clamp(py * 2 / 5, r, 79 - r) - r, r * 2 + 1, r * 2 + 1, c); };
  t.cornice(x, y + std::clamp(static_cast<int>(camera_) * 2 / 15, 0, 22), 128, 57, SPENTO);
  for (const Posto& p : f.cronaca().percorso) t.pixel(x + p.x * 2 / 5, y + p.y * 2 / 5, SPENTO);
  punto(s.base.x, s.base.y, 2, VERDE);
  if (!s.insieme) punto(s.amico.x, s.amico.y, 2, AMBRA);
  if (s.dura) punto(s.razzo.x, s.razzo.y, 1 + orologio_ / 3 % 2, BIANCO);
  for (int i = 0; i < s.quante; ++i) { const auto& a = s.formiche[u(i)]; punto(a.x + 17, a.y + 17, 3, a.aggancio ? ROSSO : VIOLA); }
  punto(s.doc.x, s.doc.y, 1, BIANCO);
}

void Pista::mappa(Tela& t, const Soccorso& f, int x, int y) const {
  const Stato_soccorso& s = f.stato();
  const auto& g = v_->settore(settore_);
  for (int j = 0; j < 200; ++j) for (int i = 0; i < 320; ++i) t.riga(y + j)[x + i] = static_cast<Colore>(g[u((j * 3 + 1) * LARGO + i * 3 + 1)] * LUCI + 2);
  t.cornice(x - 1, y - 1, 322, 202, BORDO);
  const auto& c = f.cronaca();
  for (std::size_t i = 1; i < c.percorso.size(); ++i) {
    const Posto p = c.percorso[i - 1], q = c.percorso[i];
    const bool ritorno = c.incontro >= 0 && static_cast<int>(i) > c.incontro;
    t.rettangolo(x + std::min(p.x, q.x) - (ritorno ? 0 : 1), y + std::min(p.y, q.y) - (ritorno ? 0 : 1), std::abs(p.x - q.x) + 2, std::abs(p.y - q.y) + 2, ritorno ? VERDE : AMBRA);
  }
  for (const Posto& p : c.lanci) { t.disco(x + p.x, y + p.y, 4, AMBRA); t.disco(x + p.x, y + p.y, 2, BIANCO); }
  for (const Posto& p : c.ferite) for (int k = -4; k <= 4; ++k) { t.rettangolo(x + p.x + k, y + p.y + k, 2, 2, ROSSO); t.rettangolo(x + p.x + k, y + p.y - k, 2, 2, ROSSO); }
  t.cornice(x + s.base.x - 6, y + s.base.y - 6, 13, 13, VERDE); t.cornice(x + s.amico.x - 6, y + s.amico.y - 6, 13, 13, AMBRA);
  for (int i = 0; i < s.quante; ++i) { const auto& a = s.formiche[u(i)]; t.disco(x + std::clamp(a.x + 17, 4, 315), y + std::clamp(a.y + 17, 4, 195), 3, VIOLA); }
}
