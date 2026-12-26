#include "app/scena.hpp"

#include <algorithm>
#include <cmath>

using namespace grafica;

namespace {
constexpr std::array<std::uint32_t, 16> INCHIOSTRI{0x0c0915, 0x27132c, 0x492042, 0x672a43, 0x8d3541, 0xbc503b, 0xdf743e, 0x47202c, 0x30172e, 0x5d3753, 0x885071, 0xcb7370, 0xf4ae84, 0xf99d58, 0x000000, 0xff4221};
constexpr std::array<std::uint32_t, 16> LUCI{0xffeac0, 0xffb660, 0x69e4cd, 0xff7448, 0x432036, 0x26192c, 0xe5935e, 0xffe191, 0xffffff, 0x170d20, 0x64304f, 0x9c4243, 0xed5251, 0x5eaeaa, 0x6794cd, 0xb9d8df};
constexpr std::array<std::uint32_t, 8> CARTE{0x191324, 0x412337, 0xeeb875, 0xc38856, 0x704738, 0x8c4c34, 0xab623e, 0x426a72};
constexpr std::array<std::uint32_t, 13> TINTE{0xffeccb, 0xb7a08c, 0xffb660, 0x7fe6d3, 0xff7050, 0x191522, 0x0b0912, 0x6d4c5c, 0x9fdc7c, 0xffffff, 0x2c2536, 0x573a4c, 0xc8a8f0};
// Fondali al coperto: niente polvere, uccelli o formiche di passaggio
constexpr std::array<int, 12> INTERNI{11, 16, 17, 19, 20, 21, 22, 23, 25, 26, 27, 28};
bool aperto(int fondo) { return std::find(INTERNI.begin(), INTERNI.end(), fondo) == INTERNI.end(); }
Colore accento(int i) { return static_cast<Colore>(ACCENTI + i); }
}  // namespace

Scena::Scena(const Archivio& a) : a_(&a), formica_(a, "formica"), quadro_(64000) {
  for (const int k : {0, 1}) luce(luci_[static_cast<std::size_t>(k)], k);
  for (int i = 0; i < 8; ++i) attori_.emplace_back(a, "attore/" + std::to_string(i));
}

// Più chiaro al centro, più scuro verso i bordi, con un retino 4x4: la stessa idea del prototipo, a risoluzione piena
void Scena::luce(std::vector<std::uint8_t>& v, bool cielo) {
  v.resize(static_cast<std::size_t>(LARGO) * ALTO);
  for (int y = 0; y < ALTO; ++y) for (int x = 0; x < LARGO; ++x) {
    const double dx = (x - 480) / 480.0, dy = (y - 250) / 300.0;
    double l = 4.1 - 1.9 * (dx * dx * .8 + dy * dy * .55);
    if (cielo && y < 260) l += (260 - y) / 650.0;
    l += (retino(x, y) - .5) * .8;
    v[static_cast<std::size_t>(y * LARGO + x)] = static_cast<std::uint8_t>(std::clamp(static_cast<int>(std::lround(l)), 1, 4));
  }
}

void Scena::passo(const Quadro& q) {
  if (q.fondo != fondo_ || q.abitante != chi_) { fondo_ = q.fondo; chi_ = q.abitante; gente_.clear(); sposta_ = 0; if (chi_ >= 0 && !disegnato(chi_)) centra(chi_); riparti(); for (auto& a : attori_) a.ricomincia(); pulito_ = false; }
  pezzi_.clear();
  formica_.passo([&](const Posa&, const Immagine& i, int x, int y) { pezzi_.push_back({&i, x, y}); });
  const bool vivo = q.attore >= 0 || (q.abitante >= 0 && !disegnato(q.abitante));
  if (vivo || !pulito_ || grande_.empty()) {
    quadro_ = a_->immagine("fondo/" + std::to_string(q.fondo)).px;
    if (q.attore >= 0) componi(attori_[static_cast<std::size_t>(q.attore)], quadro_);
    else if (vivo) componi(gente_.try_emplace(q.abitante, *a_, "abitante/" + std::to_string(q.abitante)).first->second, quadro_);
    if (sposta_) for (int y = 0; y < 200; ++y) {                             // dove il fondale finisce, si specchia
      std::array<std::uint8_t, 320> r;
      const auto da = quadro_.begin() + y * 320;
      for (int x = 0; x < 320; ++x) { const int k = x + sposta_; r[static_cast<std::size_t>(x)] = da[k < 0 ? -1 - k : k > 319 ? 639 - k : k]; }
      std::copy(r.begin(), r.end(), da);
    }
    grande_ = triplica(quadro_, 320, 200);
    pulito_ = !vivo;
  }
  ++t_;
  bx_ = static_cast<int>(480 + 303 * std::sin(.056 * t_ + 1.25));
  by_ = static_cast<int>(375 + 27 * std::sin(t_ * .09));
}

const Scena::Macchia& Scena::macchia(const Immagine& i, bool uccello) {
  if (const auto k = macchie_.find(&i); k != macchie_.end()) return k->second;
  std::vector<std::uint8_t> px(i.px.size());
  for (std::size_t k = 0; k < px.size(); ++k) px[k] = i.px[k] == i.chiave ? 255 : static_cast<std::uint8_t>(uccello ? i.px[k] % 3 : i.px[k] & 15);
  return macchie_.emplace(&i, Macchia{triplica(px, i.w, i.h), i.w * 3, i.h * 3, i.ox, i.oy}).first->second;
}

// x e y in pixel della tela; `scala` 1 = tre pixel per ogni pixel originale
void Scena::incolla(Tela& t, const Macchia& m, double x, double y, double scala, int x0, int y0, int x1, int y1) const {
  const int w = static_cast<int>(m.w * scala), h = static_cast<int>(m.h * scala), px = static_cast<int>(std::lround(x)), py = static_cast<int>(std::lround(y));
  for (int j = std::max(0, y0 - py); j < std::min(h, y1 - py); ++j) for (int i = std::max(0, x0 - px); i < std::min(w, x1 - px); ++i) {
    const auto c = m.px[static_cast<std::size_t>(std::min(m.h - 1, static_cast<int>(j / scala)) * m.w + std::min(m.w - 1, static_cast<int>(i / scala)))];
    if (c != 255) t.pixel(px + i, py + j, static_cast<Colore>(INCHIOSTRO + c));
  }
}

void Scena::formica(Tela& t, double x, double y, double s, int x0, int y0, int x1, int y1) {
  for (int j = -12; j <= 12; ++j) {                  // l'ombra a terra
    const double k = j / 3.0, da = x + (20 + k * k) * 3 * s, largo = (109 - k * k * 2) * 3 * s;
    const int yy = static_cast<int>(y + (85 + k) * 3 * s);
    for (int i = 0; i < static_cast<int>(largo); ++i) {
      const int xx = static_cast<int>(da) + i;
      if (xx >= x0 && xx < x1 && yy >= y0 && yy < y1 && retino(xx, yy) < .72f) t.pixel(xx, yy, accento(5));
    }
  }
  for (const auto& p : pezzi_) incolla(t, macchia(*p.i, false), x + p.x * 3 * s, y + p.y * 3 * s, s, x0, y0, x1, y1);
}

void Scena::disegna(Tela& t, const Quadro& q) {
  if (grande_.empty()) passo(q);
  for (int y = 0; y < ALTO; ++y) {
    Colore* r = t.riga(y);
    const auto* g = grande_.data() + y * LARGO;
    const auto* l = luci_[aperto(fondo_)].data() + y * LARGO;
    for (int x = 0; x < LARGO; ++x) r[x] = static_cast<Colore>(g[x] * LIVELLI + l[x]);
  }
  if (q.registratore || q.quarta) { bobine(t, q.quarta); return; }
  if (q.abitante >= 0) { if (disegnato(q.abitante)) posa(t, q.abitante); return; }
  if (q.attore >= 0) return;
  const double T = t_;
  if (q.mira) { formica(t, bx_ - 168, by_ - 90, .75); return; }
  if (fondo_ == 28) {                                // casa: qualcosa passa dietro la finestra
    for (const int x : {174, 222}) formica(t, (265 - (t_ % 360) * .85) * 3, 219, .3, x * 3, 168, x * 3 + 120, 309);
  } else if (fondo_ == 11) {                         // galleria: lontana, in fondo ai binari
    if (!q.concluso) formica(t, (339 - std::fmod(T * 1.3 + 125, 485)) * 3, 262, .3);
  } else if (aperto(fondo_)) {
    {
      for (int j = 0; j < (q.tempesta ? 120 : q.cielo == 1 ? 60 : q.cielo == 3 ? 0 : 26); ++j) {
        const int x = 969 - (j * 173 * 3 + t_ * 6) % 990, y = static_cast<int>(405 + (j * 57) % 130 + std::sin(j + T * .12) * 6);
        t.rettangolo(x, y, 5 + j % 9, 1 + (j % 5 == 0), accento(j % 3 ? 6 : 7));
      }
      if (q.cielo == 3) {                              // la pioggia, i cerchi sull'asfalto e ogni tanto un lampo
        for (int j = 0; j < 420; ++j) {
          const int x = (j * 79 + t_ * 5) % LARGO, y = (j * 131 + t_ * 23) % (ALTO + 20) - 20;
          for (int k = 0; k < 14; ++k) if (k < 4 || (x + k) % 3) t.pixel(x - k / 4, y + k, k < 11 ? Colore{BORDO} : Colore{SPENTO});
          if (j % 6 == 0) { const int gx = (j * 211 + t_ / 4 * 97) % LARGO, gy = 440 + j * 13 % 90; t.rettangolo(gx, gy, 5, 1, SPENTO); }
        }
        if ((t_ + 60) % 191 < 3) for (int y = 0; y < ALTO; ++y) for (int i = 0; i < LARGO; ++i) if (Colore& c = t.riga(y)[i]; c < BASI * LIVELLI && c % LIVELLI < LIVELLI - 1) ++c;
      }
      if (fondo_ != 33 && q.cielo < 2) for (int j = 0; j < 3; ++j) {          // al drive-in è sempre notte
        const auto& m = macchia(a_->immagine("uccello/" + std::to_string(std::array{1, 2, 3, 2}[static_cast<std::size_t>((t_ / 3 + j) % 4)])), true);
        incolla(t, m, ((t_ + j * 22) % 450 - 48 - m.ox) * 3, (20 + j * 3 + std::sin(T * .045 + j) * 6 - m.oy) * 3, 1);
      }
    }
    if (fondo_ != 14 && fondo_ != 24 && !q.concluso) formica(t, (339 - std::fmod(T * 1.3 + 125, 485)) * 3, 250, .5);
  } else if (fondo_ == 21) {                         // KBUG: gli indicatori del trasmettitore
    for (int j = 0; j < 6; ++j) { const int h = 3 * (1 + (j + t_) % 4); t.rettangolo(27 + j * 36, 474 - h, 15, h, accento(t_ % 21 > 8 ? 3 : 2)); }
  }
}

void Scena::centra(int chi) {
  Attore a(*a_, "abitante/" + std::to_string(chi));
  std::vector<std::uint8_t> v;
  for (int k = 0; k < 4; ++k) { v.assign(64000, 255); componi(a, v); }
  int cima = 200;
  for (int i = 0; i < 64000 && cima == 200; ++i) if (v[static_cast<std::size_t>(i)] != 255) cima = i / 320;
  int da = 320, fino = -1;                           // contano la testa e il collo, non le braccia
  for (int y = cima; y < std::min(200, cima + 40); ++y) for (int x = 0; x < 320; ++x) if (v[static_cast<std::size_t>(y * 320 + x)] != 255) { da = std::min(da, x); fino = std::max(fino, x); }
  if (fino >= da) sposta_ = std::clamp((da + fino) / 2 - 160, -110, 110);
}

// Il ritratto grande: batte le palpebre e muove la bocca con i colori della sua stessa faccia
void Scena::posa(Tela& t, int chi) const {
  const auto nome = std::to_string(chi);
  const auto& s = a_->immagine("ritratto/" + nome);
  const auto& q = a_->segni("segni/" + nome);
  const int x0 = LARGO / 2 - s.w / 2, y0 = 384 - s.h, passo = t_ + chi * 19 % 53;
  const auto prendi = [&](int x, int y) { return s.px[static_cast<std::size_t>(std::clamp(y, 0, s.h - 1) * s.w + std::clamp(x, 0, s.w - 1))]; };
  const auto metti = [&](int x, int y, int v) { if (v) t.pixel(x0 + x, y0 + y, static_cast<Colore>(VOLTI + v)); };
  for (int y = 0; y < s.h; ++y) for (int x = 0; x < s.w; ++x) {           // un'ombra morbida lo stacca dal fondo
    if (prendi(x, y)) continue;
    const int px = x0 + x, py = y0 + y;
    if (px < 0 || px >= LARGO || py < 0 || py >= ALTO) continue;
    int d = 9;
    for (const int k : {3, 6, 8}) if (d == 9 && ((x + k < s.w && prendi(x + k, y)) || (x >= k && prendi(x - k, y)))) d = k;
    if (Colore& c = t.riga(py)[px]; d < 9 && c < BASI * LIVELLI && c % LIVELLI > 1 && retino(px, py) * 8 > static_cast<float>(d - 3)) --c;
  }
  for (int y = 0; y < s.h; ++y) for (int x = 0; x < s.w; ++x) metti(x, y, prendi(x, y));
  int buio = 1, meno = 1 << 20;
  for (int i = 1; i < 48; ++i) if (const int l = s.colori[static_cast<std::size_t>(i * 3)] * 3 + s.colori[static_cast<std::size_t>(i * 3 + 1)] * 6 + s.colori[static_cast<std::size_t>(i * 3 + 2)]; l < meno) { meno = l; buio = i; }
  if (passo % 79 < 3 || passo % 137 == 12) for (const int k : {0, 2}) {    // la palpebra: la pelle sotto l'occhio sale a coprirlo
    const int ex = q[static_cast<std::size_t>(k)], ey = q[static_cast<std::size_t>(k + 1)];
    for (int j = -3; j <= 3; ++j) for (int i = -8; i <= 8; ++i) if (i * i + j * j * 5 <= 70) metti(ex + i, ey + j, j == 3 || (j == 2 && std::abs(i) > 5) ? buio : prendi(ex + i, ey + 9 + (j & 1)));
  }
  constexpr std::array<int, 19> SILLABE{0, 1, 1, 2, 1, 0, 0, 1, 0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0};
  if (const int apre = SILLABE[static_cast<std::size_t>(passo / 2 % 19)] * 2) {
    const int mx = q[4], my = q[5];
    const double pende = static_cast<double>(q[3] - q[1]) / (q[2] - q[0]);
    for (int i = -11; i <= 11; ++i) {
      const int y = my + static_cast<int>(std::lround(i * pende)), qui = std::abs(i) < 7 ? apre : std::abs(i) < 9 ? apre / 2 : 0;
      if (!qui) continue;
      for (int j = 7; j >= 1; --j) metti(mx + i, y + j + qui, prendi(mx + i, y + j));      // il labbro di sotto scende
      for (int j = 0; j <= qui; ++j) metti(mx + i, y + j, buio);
    }
  }
}

std::vector<std::uint8_t> Scena::fotografia(int chi, int fondo) const {
  const auto& f = a_->immagine("fondo/" + std::to_string(fondo));
  const auto luce = [](const std::vector<std::uint8_t>& c, int i) { const auto k = static_cast<std::size_t>(i) * 3; return static_cast<std::uint8_t>((c[k] * 3 + c[k + 1] * 6 + c[k + 2]) / 10); };
  auto quadro = f.px;
  if (!disegnato(chi)) {
    Attore a(*a_, "abitante/" + std::to_string(chi));
    for (int k = 0; k < 4; ++k) { quadro = f.px; componi(a, quadro); }
  }
  for (auto& v : quadro) v = luce(f.colori, v);
  if (disegnato(chi)) {
    const auto& s = a_->immagine("ritratto/" + std::to_string(chi));
    constexpr int A = 150;
    const int w = s.w * A / s.h, x0 = 160 - w / 2;
    for (int y = 0; y < A; ++y) for (int x = 0; x < w; ++x) {               // rimpicciolito facendo la media
      int somma = 0, quanti = 0, tutti = 0;
      for (int j = y * s.h / A; j < (y + 1) * s.h / A; ++j) for (int i = x * s.w / w; i < (x + 1) * s.w / w; ++i) { ++tutti; if (const int v = s.px[static_cast<std::size_t>(j * s.w + i)]) { somma += luce(s.colori, v); ++quanti; } }
      if (quanti * 2 > tutti && x0 + x >= 0 && x0 + x < 320) quadro[static_cast<std::size_t>((200 - A + y) * 320 + x0 + x)] = static_cast<std::uint8_t>(somma / quanti);
    }
  }
  return quadro;
}

void Scena::bobine(Tela& t, bool quarta, int X, int Y) const {
  constexpr int W = 456, H = 176;
  t.rettangolo(X + 5, Y + 7, W, H, accento(9));
  t.rettangolo(X, Y, W, H, accento(15)); t.rettangolo(X + 2, Y + 2, W - 4, H - 4, accento(10)); t.rettangolo(X + 5, Y + 5, W - 10, H - 10, accento(4));
  for (const int x : {X + 9, X + W - 22}) for (int y = Y + 12; y < Y + H - 16; y += 18) { t.rettangolo(x, y, 13, 10, accento(11)); t.rettangolo(x, y, 13, 2, accento(6)); }
  t.rettangolo(X + 28, Y + 10, W - 56, H - 20, accento(5));
  t.rettangolo(X + 92, Y + 142, W - 184, 3, accento(6));
  for (const int lato : {0, 1}) {
    const int cx = lato ? X + W - 92 : X + 92, cy = Y + 74, r = lato ? 34 : 44;
    t.disco(cx, cy + 3, 59, accento(9)); t.disco(cx, cy, 57, accento(15)); t.disco(cx, cy, 54, accento(10));
    t.disco(cx, cy, r, accento(4)); t.disco(cx, cy, r - 3, accento(9));
    for (int k = 3; k < r - 4; k += 3) for (int g = 0; g < 360; g += 2) { const double a = g * .01745; if ((g / 2 + k) % 5 == 0) t.pixel(static_cast<int>(cx + std::cos(a) * k), static_cast<int>(cy + std::sin(a) * k), accento(4)); }
    for (int j = 0; j < 3; ++j) {
      const double a = t_ * 1.35 * 3 / r + j * 2.0944;
      for (int k = 12; k <= 50; ++k) { const int x = static_cast<int>(cx + std::cos(a) * k), y = static_cast<int>(cy + std::sin(a) * k); t.rettangolo(x - 3, y - 3, 7, 7, accento(k < 47 ? 15 : 13)); }
    }
    t.disco(cx, cy, 13, accento(13)); t.disco(cx, cy, 6, accento(5)); t.disco(cx - 2, cy - 2, 2, accento(8));
    t.disco(cx, Y + 140, 9, accento(15)); t.disco(cx, Y + 140, 6, accento(9));
  }
  const int ox = X + W / 2 - 70;
  t.rettangolo(ox - 3, Y + 18, 146, 82, accento(13)); t.rettangolo(ox, Y + 21, 140, 76, accento(9));
  for (int x = 0; x < 140; x += 14) t.rettangolo(ox + x, Y + 21, 1, 76, accento(5));
  for (int y = 0; y < 76; y += 19) t.rettangolo(ox, Y + 21 + y, 140, 1, accento(5));
  double prima = 0;
  for (int x = 0; x < 140; ++x) {
    const double v = std::sin((x / 3.0 + t_) * .55) * std::cos(.13 * x / 3 - .12 * t_) * 28;
    const int a = static_cast<int>(std::min(prima, v)), b = static_cast<int>(std::max(prima, v));
    t.rettangolo(ox + x, Y + 59 + a, 1, b - a + 2, accento(quarta ? 1 : 2));
    prima = v;
  }
  for (int i = 0; i < 6; ++i) { t.rettangolo(ox + i * 24, Y + 106, 19, 22, accento(9)); t.rettangolo(ox + i * 24, Y + 106, 18, i ? 17 : 19, accento(i == 0 ? (t_ % 30 < 20 ? 12 : 11) : 15)); }
}

void Scena::colori(Tavolozza& p, const Quadro& q) const {
  const auto& f = a_->immagine("fondo/" + std::to_string(q.fondo)).colori;
  const double notte = std::clamp((q.ora - 13) / 6.0, 0.0, 1.0);
  constexpr std::array<double, LIVELLI> forza{.20, .66, .80, .94, 1.08};
  const auto rgb = [](double r, double g, double b) {
    const auto k = [](double v) { return static_cast<std::uint32_t>(std::clamp(v, 0.0, 255.0)); };
    return k(r) << 16 | k(g) << 8 | k(b);
  };
  for (std::size_t i = 0; i < BASI; ++i) for (std::size_t l = 0; l < LIVELLI; ++l) {
    const double z = forza[l], buio = l ? 1 : .3;
    p[i * LIVELLI + l] = rgb(f[i * 3] * z * (1 - .18 * notte) + 16 * notte * buio, f[i * 3 + 1] * z * (1 - .48 * notte), f[i * 3 + 2] * z * (1 - .28 * notte) + 25 * notte * buio + (l ? 0 : 6));
  }
  const auto& v = a_->immagine("volto/6").colori;
  for (std::size_t i = 0; i < 32; ++i) p[VOLTI + i] = rgb(v[i * 3], v[i * 3 + 1], v[i * 3 + 2]);
  std::copy(INCHIOSTRI.begin(), INCHIOSTRI.end(), p.begin() + INCHIOSTRO);
  std::copy(LUCI.begin(), LUCI.end(), p.begin() + ACCENTI);
  std::copy(CARTE.begin(), CARTE.end(), p.begin() + CARTA);
  if (const double k = std::clamp((q.ora - 15.5) / 5.5, 0., 1.); q.carta) for (std::size_t i = 0; i < CARTE.size(); ++i) {      // prima l'oro del tramonto, poi il blu
    const double r = CARTE[i] >> 16, g = CARTE[i] >> 8 & 255, b = CARTE[i] & 255;
    p[CARTA + i] = rgb(r * (1 - .52 * k), g * (1 - .62 * k), b * (1 - .30 * k) + 26 * k);
  }
  std::copy(TINTE.begin(), TINTE.end(), p.begin() + CREMA);
  if (q.abitante >= 0 && disegnato(q.abitante)) {                           // quarantotto colori tutti suoi, al posto dei volti e delle formiche
    const auto& c = a_->immagine("ritratto/" + std::to_string(q.abitante)).colori;
    for (std::size_t i = 0; i < 48; ++i) p[VOLTI + i] = rgb(c[i * 3] * (1 - .14 * notte) + 6 * notte, c[i * 3 + 1] * (1 - .32 * notte), c[i * 3 + 2] * (1 - .14 * notte) + 14 * notte);
  }
  if (q.giornale) for (std::size_t i = 0; i < 16; ++i) { const double k = static_cast<double>(i) / 15; p[INCHIOSTRO + i] = rgb(42 + 201 * k, 28 + 187 * k, 34 + 130 * k); }
}

void Scena::ritratto(Tela& t, int x, int y, int chi) const {
  const auto& s = a_->immagine("volto/" + std::to_string(chi));
  for (int j = 0; j < s.h; ++j) for (int i = 0; i < s.w; ++i)
    if (const int v = s.px[static_cast<std::size_t>(j * s.w + i)]; v != s.chiave) t.pixel(x + i, y + j, static_cast<Colore>(VOLTI + v));
}

void Scena::carta(Tela& t, int x, int y) const {
  const auto& s = a_->immagine("mappa");
  for (int j = 0; j < s.h; ++j) for (int i = 0; i < s.w; ++i) t.pixel(x + i, y + j, static_cast<Colore>(CARTA + (s.px[static_cast<std::size_t>(j * s.w + i)] & 7)));
}

// Fascia per i testi: il fondale al buio, pulito da tutto quello che ci passava sopra
void Scena::velo(Tela& t, int y0, int h) const {
  for (int y = std::max(0, y0); y < std::min(ALTO, y0 + h); ++y) for (int x = 0; x < LARGO; ++x) t.riga(y)[x] = static_cast<Colore>(grande_[static_cast<std::size_t>(y * LARGO + x)] * LIVELLI);
}
