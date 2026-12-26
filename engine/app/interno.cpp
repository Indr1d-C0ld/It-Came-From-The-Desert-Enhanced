#include "app/interno.hpp"

#include <cmath>

using namespace grafica;

namespace {
std::size_t u(int i) { return static_cast<std::size_t>(i); }
// da 0 a 6 le case, da 7 a 9 il turno di notte
constexpr std::array<int, 7> TAVOLO{379, 389, 394, 395, 386, 391, 391};      // dove comincia il legno: chi parla sta dietro
constexpr int CENTRO = 372;
constexpr std::array<Interno::Riquadro, 7> PARETE{{{500, 34, 112, 88}, {506, 46, 112, 88}, {27, 26, 122, 86}, {490, 22, 112, 88}, {160, 10, 153, 114}, {506, 40, 112, 88}, {128, 164, 78, 64}}};
constexpr bool incorniciata(int stanza) { return stanza == 2 || stanza == 4; }                                      // la cornice è già dipinta
constexpr std::array<Interno::Riquadro, 10> VETRI{{{795, 95, 162, 117}, {687, 62, 198, 102}, {741, 0, 171, 213}, {840, 0, 117, 174}, {684, 0, 276, 182}, {700, 0, 190, 172}, {676, 0, 214, 166}, {430, 60, 270, 170}, {840, 60, 120, 210}, {150, 0, 720, 300}}};
constexpr std::array<Interno::Riquadro, 3> RICORDI{{{100, 358, 500, 176}, {440, 440, 310, 84}, {120, 340, 545, 200}}};
struct Luce { int x0, y0, x1, y1, soglia, ritmo; };                // lampade e fuoco: dove la luce trema
constexpr Luce NIENTE{0, 0, 0, 0, 0, 1};
constexpr std::array<std::array<Luce, 2>, 10> LUCI{{{{{88, 170, 262, 236, 150, 5}, NIENTE}}, {{{240, 50, 360, 96, 150, 6}, NIENTE}}, {{{170, 20, 325, 160, 150, 7}, NIENTE}}, {{{205, 250, 330, 330, 90, 1}, {440, 150, 520, 285, 130, 4}}},
    {{{80, 122, 158, 192, 150, 5}, NIENTE}}, {{{58, 108, 130, 222, 150, 3}, NIENTE}}, {{NIENTE, NIENTE}}, {{{192, 120, 250, 170, 60, 2}, {610, 80, 646, 124, 150, 9}}}, {{{300, 0, 420, 66, 90, 6}, NIENTE}}, {{{720, 140, 860, 250, 150, 6}, NIENTE}}}};
std::uint32_t spargi(int a, int b, int c) { auto h = static_cast<std::uint32_t>(a) * 374761393u + static_cast<std::uint32_t>(b) * 668265263u + static_cast<std::uint32_t>(c) * 2246822519u; h = (h ^ h >> 13) * 1274126177u; return h ^ h >> 16; }

// Scale2x: raddoppia arrotondando le diagonali
std::vector<std::uint8_t> raddoppia(const std::vector<std::uint8_t>& p, int w, int h) {
  std::vector<std::uint8_t> v(u(w * h * 4));
  const auto q = [&](int x, int y) { return p[u(std::clamp(y, 0, h - 1) * w + std::clamp(x, 0, w - 1))]; };
  for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) {
    const auto e = q(x, y), b = q(x, y - 1), d = q(x - 1, y), f = q(x + 1, y), g = q(x, y + 1);
    const bool si = b != g && d != f;
    v[u(y * 2 * w * 2 + x * 2)] = si && d == b ? d : e; v[u(y * 2 * w * 2 + x * 2 + 1)] = si && b == f ? f : e;
    v[u((y * 2 + 1) * w * 2 + x * 2)] = si && d == g ? d : e; v[u((y * 2 + 1) * w * 2 + x * 2 + 1)] = si && g == f ? f : e;
  }
  return v;
}
}  // namespace

Colore Interno::vicino(int r, int g, int b) const {
  const auto& c = i_->colori;
  int meglio = 0, quanto = 1 << 30;
  for (int i = 0; i < 160; ++i) {
    const int dr = c[u(i * 3)] - r, dg = c[u(i * 3 + 1)] - g, db = c[u(i * 3 + 2)] - b, d = dr * dr * 3 + dg * dg * 5 + db * db * 2;
    if (d < quanto) { quanto = d; meglio = i; }
  }
  return static_cast<Colore>(meglio);
}

Interno::Riquadro Interno::posto(int k) const {
  const bool nuova = stanza_ > 3;                                                 // le tre case dell'altro foglio hanno le carte un po' più in là
  if (k == 0) return nuova ? Riquadro{4, 380, 342, 158} : Riquadro{4, 396, 316, 142};
  if (k == 1) return nuova ? Riquadro{432, 418, 178, 106} : Riquadro{406, 422, 170, 102};
  if (k == 2) return nuova ? Riquadro{708, 420, 234, 98} : Riquadro{680, 424, 232, 98};
  if (k == 3) return {(nuova ? 660 : 628) - ow_ / 2, 484 - oh_, senza_ ? 0 : ow_, oh_};
  return PARETE[u(stanza_)];
}

void Interno::carica(int stanza) {
  stanza_ = stanza; t_ = 0;
  i_ = &a_->immagine((stanza < 7 ? "interno/" : "turno/") + std::to_string(stanza < 7 ? stanza : stanza - 7));
  sfondo_ = i_->px;
  const auto& c = i_->colori;
  for (int i = 0; i < 160; ++i) {
    const int r = c[u(i * 3)], g = c[u(i * 3 + 1)], b = c[u(i * 3 + 2)];
    buio_[u(i)] = vicino(r * 3 / 4, g * 2 / 3, b * 2 / 3);
    lampo_[u(i)] = vicino(r + 70, g + 80, b + 80);
    polvere_[u(i)] = vicino((r + 150) / 2, (g + 96) / 2, (b + 62) / 2);
    notte_[u(i)] = b > r + 12 && b > g && r * 3 + g * 6 + b < 900;
  }
  pioggia_ = {vicino(120, 140, 190), vicino(160, 180, 215), vicino(220, 165, 105), vicino(190, 180, 170)};
}

void Interno::apri(int turno, bool spenta, nucleo::Cielo cielo) {
  spenta_ = spenta; cielo_ = cielo;
  if (chi_ == -2 - turno) return;
  carica(7 + turno);
  chi_ = -2 - turno; attore_.reset(); persona_.clear();
}

void Interno::ombra(Tela& t, int x, int y, int w, int h) const {
  for (int j = std::max(0, y); j < std::min(ALTO, y + h); ++j) for (int i = std::max(0, x); i < std::min(LARGO, x + w); ++i) { Colore& k = t.riga(j)[i]; if (k < 160) k = buio_[buio_[(i + j) & 1 ? buio_[k] : k]]; }
}

void Interno::accogli(int chi, int fondo, int tinta, bool incrinata, const std::vector<std::uint8_t>& foto, const Tracce& tracce, nucleo::Cielo cielo) {
  chi_ = chi; sposta_ = scende_ = 0; cielo_ = cielo; spenta_ = tracce.cupa; senza_ = tracce.senza;
  carica(a_->segni("case")[u(chi)]);
  const auto rgb = [](const std::vector<std::uint8_t>& v, int i, double z) {     // la luce della lampada: calda, e più bassa del giorno
    const auto k = [&](int j, double m) { return static_cast<std::uint32_t>(std::clamp(v[u(i * 3 + j)] * z * m, 0., 255.)); };
    return k(0, 1) << 16 | k(1, .89) << 8 | k(2, .82);
  };
  volto_.fill(0);
  const std::string nome = "abitante/" + std::to_string(chi);
  attore_.reset(); persona_.clear();
  if (a_->ha(nome)) {
    attore_.emplace(*a_, nome);
    const auto& f = a_->immagine("fondo/" + std::to_string(fondo)).colori;
    for (int i = 0; i < 32; ++i) volto_[u(i)] = rgb(f, i, .96);
    Attore prova(*a_, nome);
    std::vector<std::uint8_t> v;
    for (int k = 0; k < 4; ++k) { v.assign(64000, 255); componi(prova, v); }
    int cima = 200, da = 320, fino = -1;
    for (int i = 0; i < 64000 && cima == 200; ++i) if (v[u(i)] != 255) cima = i / 320;
    for (int y = cima; y < std::min(200, cima + 40); ++y) for (int x = 0; x < 320; ++x) if (v[u(y * 320 + x)] != 255) { da = std::min(da, x); fino = std::max(fino, x); }
    if (fino >= da) sposta_ = (da + fino) / 2 - 160;
    int sotto = 199;                                   // nel film qualcuno finisce dietro un banco o una scrivania: qui scende fino al tavolo
    const auto piena = [&](int y) { int m = 0; for (int x = 130; x < 190; ++x) if (const int q = x + sposta_; q >= 0 && q < 320) m += v[u(y * 320 + q)] != 255; return m > 20; };
    while (sotto > cima + 40 && !piena(sotto)) --sotto;
    scende_ = 199 - sotto;
  } else for (int i = 0; i < 48; ++i) volto_[u(i)] = rgb(a_->immagine("ritratto/" + std::to_string(chi)).colori, i, .96);

  // l'oggetto di cui parla la sua pista, a metà grandezza, con i colori della stanza
  const auto& o = a_->immagine("oggetto/" + std::to_string(chi));
  ow_ = o.w / 2; oh_ = o.h / 2;
  cosa_.assign(u(ow_ * oh_), 255);
  for (int y = 0; y < oh_; ++y) for (int x = 0; x < ow_; ++x) {
    int s[3]{}, quanti = 0;
    for (const int j : {0, 1}) for (const int i : {0, 1}) if (const int v = o.px[u((y * 2 + j) * o.w + x * 2 + i)]) { for (int k = 0; k < 3; ++k) s[k] += o.colori[u(v * 3 + k)]; ++quanti; }
    if (quanti > 1) cosa_[u(y * ow_ + x)] = vicino(s[0] / quanti, s[1] * 9 / 10 / quanti, s[2] * 9 / 10 / quanti);
  }

  // la cornice con il ritratto, dipinta sul muro una volta per tutte
  const Riquadro q = posto(4);
  const auto metti = [&](int x, int y, Colore k) { if (x >= 0 && y >= 0 && x < LARGO && y < ALTO) sfondo_[u(y * LARGO + x)] = k; };
  int bordo = 0;
  if (!incorniciata(stanza_)) {
    bordo = stanza_ == 6 ? 6 : 9;
    constexpr std::array<std::array<int, 3>, 3> LEGNI{{{0xb8, 0x7c, 0x3e}, {0x9c, 0x4a, 0x34}, {0x72, 0x74, 0x66}}};
    const auto& l = LEGNI[u(tinta % 3)];
    constexpr std::array<int, 9> RILIEVO{20, 60, 92, 118, 100, 74, 50, 88, 30};
    for (int k = 0; k < bordo; ++k) {
      const auto chiaro = vicino(l[0] * RILIEVO[u(k)] / 100, l[1] * RILIEVO[u(k)] / 100, l[2] * RILIEVO[u(k)] / 100), scuro = vicino(l[0] * RILIEVO[u(k)] / 160, l[1] * RILIEVO[u(k)] / 160, l[2] * RILIEVO[u(k)] / 160);
      for (int x = q.x + k; x < q.x + q.w - k; ++x) { metti(x, q.y + k, chiaro); metti(x, q.y + q.h - 1 - k, scuro); }
      for (int y = q.y + k; y < q.y + q.h - k; ++y) { metti(q.x + k, y, chiaro); metti(q.x + q.w - 1 - k, y, scuro); }
    }
    for (int k = 0; k < 5; ++k) for (int x = q.x + 5; x < q.x + q.w + k; ++x) if (auto& p = sfondo_[u((q.y + q.h + k) * LARGO + x)]; retino(x, k) < .8f - .13f * static_cast<float>(k)) p = buio_[p];      // l'ombra sul muro
  }
  std::array<Colore, 17> seppia{};
  for (int i = 0; i < 17; ++i) seppia[u(i)] = vicino(26 + i * 11, 15 + i * 8, 14 + i * 5);
  const int w = q.w - 2 * bordo, h = q.h - 2 * bordo;
  for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) {
    const int fx = 160 + (x - w / 2) * 7 / 4, fy = std::clamp(12 + y * 7 / 4, 0, 199);
    const float l = static_cast<float>(foto[u(fy * 320 + std::clamp(fx, 0, 319))]) / 17.f + retino(x, y) - .5f;
    metti(q.x + bordo + x, q.y + bordo + y, seppia[u(std::clamp(static_cast<int>(l), 0, 16))]);
  }
  if (incrinata) {                                                               // si vogliono male: il vetro è rotto
    const auto lama = vicino(230, 220, 205);
    for (const auto& [dx, dy] : {std::pair{-7, -4}, std::pair{3, -8}, std::pair{8, 2}, std::pair{2, 7}, std::pair{-6, 6}}) {
      double x = q.x + q.w * .62, y = q.y + q.h * .4;
      for (int k = 0; k < 60; ++k) { x += dx * .1 + (spargi(k / 6, dx, dy) % 3 - 1.) * .4; y += dy * .1; if (x < q.x + bordo || y < q.y + bordo || x >= q.x + q.w - bordo || y >= q.y + q.h - bordo) break; metti(static_cast<int>(x), static_cast<int>(y), lama); }
    }
  }
  segni(tracce);
  passo();
}

// Dipinte una volta sola, prima delle animazioni: il nastro a lutto, la valigia pronta, la cenere del rogo, le tacche delle visite, il sigillo del progetto finito
void Interno::segni(const Tracce& s) {
  const auto metti = [&](int x, int y, Colore k) { if (x >= 0 && y >= 0 && x < LARGO && y < ALTO) sfondo_[u(y * LARGO + x)] = k; };
  const auto blocco = [&](int x, int y, int w, int h, Colore k) { for (int j = 0; j < h; ++j) for (int i = 0; i < w; ++i) metti(x + i, y + j, k); };
  const int fondo = TAVOLO[u(stanza_)];
  if (s.lutto) {                                       // attraverso l'angolo della cornice
    const Riquadro q = posto(4);
    const auto nero = vicino(16, 12, 20), lucido = vicino(78, 66, 80);
    for (int j = 0; j < q.h * 2 / 5; ++j) for (int i = 0; i < 11; ++i) metti(q.x + q.w - q.h * 2 / 5 + j + i - 8, q.y + j, i == 2 || i == 3 ? lucido : nero);
  }
  if (s.valigia) {                                     // sul bordo lontano del tavolo, chiusa con due cinghie e un biglietto infilato sotto
    const int x = 556, y = fondo - 58, w = 138, h = 64;
    const std::array<Colore, 4> cuoio{vicino(60, 28, 22), vicino(112, 56, 36), vicino(150, 82, 48), vicino(196, 124, 76)};
    for (int j = 0; j < 8; ++j) for (int i = 0; i < w; ++i) if (retino(i, j) < .8f - .1f * static_cast<float>(j)) if (auto& p = sfondo_[u((y + h + j) * LARGO + x + i + 4)]; true) p = buio_[p];
    blocco(x + 48, y - 11, 42, 5, cuoio[0]); blocco(x + 48, y - 11, 5, 12, cuoio[0]); blocco(x + 85, y - 11, 5, 12, cuoio[0]); blocco(x + 50, y - 10, 38, 1, cuoio[3]);
    for (int j = 0; j < h; ++j) for (int i = 0; i < w; ++i) {
      const int spigolo = std::min({i, w - 1 - i, j, h - 1 - j});
      if (spigolo == 0 && (i < 3 || i > w - 4) && (j < 3 || j > h - 4)) continue;
      const float l = 1.9f - 1.1f * static_cast<float>(j) / h + (j > 1 && j < 5 ? .9f : 0) + (retino(x + i, y + j) - .5f) * .9f - (j == h / 2 || j == h / 2 + 1 ? 1.4f : 0);
      metti(x + i, y + j, spigolo == 0 ? cuoio[0] : cuoio[u(std::clamp(static_cast<int>(l), 0, 3))]);
    }
    for (const int cx : {x + 24, x + w - 34}) {
      blocco(cx, y, 10, h, cuoio[0]); blocco(cx + 1, y, 2, h, cuoio[2]);
      blocco(cx - 2, y + h / 2 - 7, 14, 13, vicino(214, 164, 84)); blocco(cx + 1, y + h / 2 - 4, 8, 7, cuoio[0]); blocco(cx + 4, y + h / 2 - 7, 2, 13, vicino(250, 214, 140));
    }
    blocco(x + 52, y + 40, 34, 20, vicino(232, 206, 150)); blocco(x + 52, y + 59, 34, 1, vicino(150, 110, 74)); for (const int j : {45, 49, 53}) blocco(x + 56, y + j, j == 53 ? 14 : 24, 1, vicino(120, 76, 56));
  }
  if (s.cenere) {                                      // fine, a mucchietti, portata dal vento fin sul tavolo
    const std::array<Colore, 3> grigi{vicino(46, 38, 42), vicino(96, 84, 84), vicino(150, 134, 128)};
    for (int k = 0; k < 900; ++k) {
      const auto h = spargi(k, chi_, 41);
      const int cx = static_cast<int>(h % LARGO), cy = fondo + 6 + static_cast<int>(spargi(k, chi_, 42) % static_cast<unsigned>(ALTO - fondo - 8));
      if (spargi(cx / 60, cy / 26, 9) % 3 == 0) continue;
      blocco(cx, cy, 1 + static_cast<int>(h >> 20) % 3, 1, grigi[(h >> 24) % 3]);
    }
  }
  if (s.resa) {                                        // l'oggetto è tornato: un centrino sotto, come per le cose care
    const Riquadro q = posto(3);
    const int cx = q.x + q.w / 2, cy = q.y + q.h - 4, rx = q.w / 2 + 14, ry = 13;
    for (int j = -ry; j <= ry; ++j) for (int i = -rx; i <= rx; ++i) {
      const float d = std::hypot(static_cast<float>(i) / static_cast<float>(rx), static_cast<float>(j) / static_cast<float>(ry)), onda = .93f + .07f * std::cos(std::atan2(static_cast<float>(j) * static_cast<float>(rx), static_cast<float>(i) * static_cast<float>(ry)) * 18.f);
      if (d > onda) continue;
      metti(cx + i, cy + j, d > onda - .09f ? vicino(196, 168, 128) : (i + j * 2) % 5 == 0 ? vicino(206, 180, 142) : vicino(240, 220, 184));
    }
  }
  for (int k = 0; k < s.visite; ++k) { const int x = 356 + k * 9 + (k / 5) * 7; blocco(x, fondo + 24, 2, 13, vicino(40, 14, 14)); blocco(x + 2, fondo + 25, 1, 12, vicino(196, 112, 70)); }      // una tacca nel legno per ogni sera
  if (s.sigillo) {                                     // il progetto è finito: ottone lucido accanto al diario
    const int cx = 372, cy = fondo + 58;
    for (int j = -13; j <= 13; ++j) for (int i = -13; i <= 13; ++i) {
      const int d = i * i + j * j;
      if (d > 176) continue;
      const int l = d > 132 ? -20 : (-i - j) * 4;
      metti(cx + i, cy + j, d > 160 ? vicino(92, 48, 24) : vicino(214 + l, 158 + l, 62 + l / 2));
    }
    const auto inciso = vicino(120, 66, 28);
    for (int k = 0; k < 4; ++k) { blocco(cx - 6 + k, cy + k, 2, 2, inciso); }
    for (int k = 0; k < 8; ++k) blocco(cx - 2 + k, cy + 3 - k, 2, 2, inciso);
  }
}

void Interno::passo() {
  if (chi_ == -1) return;
  ++t_;
  if (!attore_) return;
  std::vector<std::uint8_t> v(64000, 255);
  componi(*attore_, v);
  persona_ = raddoppia(v, 320, 200);
}

void Interno::colori(Tavolozza& p) const {
  const auto& c = i_->colori;
  const int z = spenta_ ? stanza_ > 6 ? 56 : 80 : 100;                     // la tristezza abbassa le luci
  for (int i = 0; i < 160; ++i) p[u(i)] = static_cast<std::uint32_t>(c[u(i * 3)] * z / 100) << 16 | static_cast<std::uint32_t>(c[u(i * 3 + 1)] * z / 100) << 8 | static_cast<std::uint32_t>(c[u(i * 3 + 2)] * std::min(100, z + 12) / 100);
  if (stanza_ > 6) return;
  std::copy(volto_.begin(), volto_.begin() + (attore_ ? 32 : 48), p.begin() + VOLTI);
}

void Interno::dipingi(Tela& t, int sposta) const {
  const auto& c = i_->colori;
  for (int y = 0; y < ALTO; ++y) { std::copy_n(sfondo_.begin() + y * LARGO + sposta, LARGO - sposta, t.riga(y)); if (sposta) std::fill_n(t.riga(y) + LARGO - sposta, sposta, Colore{BUIO}); }
  if (!(spenta_ && stanza_ > 6)) for (const Luce& l : LUCI[u(stanza_)]) for (int y = l.y0; y < l.y1; ++y) for (int x = l.x0; x < l.x1; ++x) {
    if (x < sposta) continue;
    Colore& k = t.riga(y)[x - sposta];
    if (c[u(k * 3)] + c[u(k * 3 + 1)] / 2 < l.soglia) continue;
    const bool trema = l.ritmo == 1 ? spargi(x / 5, (y + t_ * 2) / 7, 3) % 5 < 2 : l.ritmo == 9 ? t_ % 24 < 12 : spargi(t_ / l.ritmo, stanza_, 7) % 6 == 0 && retino(x, y) < .4f;
    if (trema) k = buio_[k];
  }
  // il tempo di stasera, solo dove dai vetri si vede il cielo
  if (cielo_ == nucleo::Cielo::sereno) return;
  const Riquadro v = VETRI[u(stanza_)];
  const auto cielo = [&](int x, int y) -> Colore* { if (x < std::max(v.x, sposta) || x >= std::min(LARGO, v.x + v.w) || y < v.y || y >= v.y + v.h || !notte_[sfondo_[u(y * LARGO + x)]]) return nullptr; return &t.riga(y)[x - sposta]; };
  const bool piove = cielo_ == nucleo::Cielo::temporale, fitta = cielo_ == nucleo::Cielo::polvere, lampo = piove && (t_ + 60) % 191 < 4;
  if (fitta || lampo) for (int y = v.y; y < v.y + v.h; ++y) for (int x = v.x; x < std::min(LARGO, v.x + v.w); ++x) if (Colore* k = cielo(x, y)) { if (lampo) *k = lampo_[*k]; else if (retino(x + t_ / 2, y) < .55f) *k = polvere_[*k]; }
  const int quante = piove ? v.w * v.h / 420 : fitta ? v.w * v.h / 260 : v.w / 9;
  for (int k = 0; k < quante; ++k) {
    if (piove) { const int x = v.x + (k * 79 + t_ * 3) % v.w, y = v.y + (k * 43 + t_ * 15) % v.h; for (int j = 0; j < 11; ++j) if (Colore* p = cielo(x + j / 4, y + j)) *p = pioggia_[u(k % 2)]; }
    else { const int x = v.x + (k * 67 + t_ * (fitta ? 7 + k % 5 : 4 + k % 3)) % v.w, y = v.y + (k * 31 + static_cast<int>(6 * std::sin(k + t_ * .15)) + v.h) % v.h; for (int j = 0; j < 5 + k % 9; ++j) if (Colore* p = cielo(x + j, y)) *p = pioggia_[fitta ? 2u : 3u]; }
  }
}

// Quella scelta ha i quattro angoli accesi
void Interno::angoli(Tela& t, const Riquadro& q) const {
  const int m = 3 + (t_ / 6 % 2);
  for (const Colore k : {Colore{BUIO}, Colore{AMBRA}}) for (const int sx : {0, 1}) for (const int sy : {0, 1}) {
    const int d = k == BUIO ? 1 : 0, x = sx ? q.x + q.w + m - 2 : q.x - m, y = std::min(sy ? q.y + q.h + m - 2 : q.y - m, ALTO - 3);
    t.rettangolo(sx ? x - 14 + d : x + d, y + d, 16, 2, k); t.rettangolo(x + d, sy ? y - 14 + d : y + d, 2, 16, k);
  }
}

Interno::Riquadro Interno::ricordo(int turno, int sposta) { Riquadro q = RICORDI[u(turno)]; q.x -= sposta; return q; }

void Interno::vuota(Tela& t, int sposta, bool preso, bool scelto) const {
  dipingi(t, sposta);
  const Riquadro q = ricordo(stanza_ - 7, sposta);
  if (preso) for (int y = std::max(0, q.y); y < std::min(ALTO, q.y + q.h); ++y) for (int x = std::max(0, q.x); x < std::min(LARGO, q.x + q.w); ++x) {      // al suo posto resta un'ombra, sfumata ai bordi
    const float i = static_cast<float>(x - q.x) * 2.f / static_cast<float>(q.w) - 1, j = static_cast<float>(y - q.y) * 2.f / static_cast<float>(q.h) - 1, d = i * i * i * i + j * j * j * j;
    if (Colore& k = t.riga(y)[x]; k < 160 && d < 1) for (int n = d < .55f ? 3 : (1 - d) * 6.7f > retino(x, y) * 3 ? 2 : 1; n > 0; --n) k = buio_[k];
  }
  if (scelto) angoli(t, q);
}

void Interno::disegna(Tela& t, unsigned viste, int scelta) const {
  dipingi(t, 0);
  const int fondo = TAVOLO[u(stanza_)];
  // chi ti ha invitato, dietro il tavolo
  if (attore_ && !persona_.empty()) {
    const int x0 = CENTRO - 320 - sposta_ * 2, y0 = fondo - 400 + scende_ * 2;
    const auto ha = [&](int x, int y) { return x >= 0 && x < 640 && std::abs(x - 320 - sposta_ * 2) < 146 && persona_[u(y * 640 + x)] != 255; };
    for (int y = std::max(0, -y0); y < 400 - scende_ * 2; ++y) for (int x = 0; x < 640; ++x) {
      const int px = x0 + x, py = y0 + y;
      if (px < 0 || px >= LARGO) continue;
      if (const auto k = persona_[u(y * 640 + x)]; ha(x, y)) t.riga(py)[px] = static_cast<Colore>(VOLTI + k);
      else if ((ha(x - 7, y) || ha(x + 7, y)) && retino(px, py) < .55f) { Colore& q = t.riga(py)[px]; if (q < 160) q = buio_[q]; }
    }
  } else if (!attore_) {
    const auto& s = a_->immagine("ritratto/" + std::to_string(chi_));
    const auto& q = a_->segni("segni/" + std::to_string(chi_));
    const int x0 = CENTRO - s.w / 2, y0 = fondo - s.h, passo = t_ + chi_ * 19 % 53;
    const bool chiusi = passo % 79 < 3 || passo % 137 == 12;
    for (int y = 0; y < s.h; ++y) for (int x = 0; x < s.w; ++x) {
      int sy = y;
      if (chiusi) for (const int k : {0, 2}) if (const int i = x - q[u(k)], j = y - q[u(k + 1)]; j >= -3 && j <= 3 && i * i + j * j * 5 <= 70) sy = std::min(s.h - 1, y + 9);
      if (const int v = s.px[u(sy * s.w + x)]; v && y0 + y >= 0) t.pixel(x0 + x, y0 + y, static_cast<Colore>(VOLTI + v));
      else if (!v && y0 + y >= 0 && ((x > 7 && s.px[u(y * s.w + x - 7)]) || (x + 7 < s.w && s.px[u(y * s.w + x + 7)])) && retino(x, y) < .55f) { Colore& k = t.riga(y0 + y)[x0 + x]; if (k < 160) k = buio_[k]; }
    }
  }
  for (int y = fondo; y < fondo + 14; ++y) for (int x = CENTRO - 150 + (y - fondo) * 3; x < CENTRO + 150 - (y - fondo) * 3; ++x) if (retino(x, y) < .8f - static_cast<float>(y - fondo) * .055f) t.riga(y)[x] = buio_[t.riga(y)[x] % 160];      // l'ombra sul legno
  // l'oggetto fra la fotografia e la lettera, se non è in borsa del Doc
  const Riquadro o = posto(3);
  if (o.w) {
  for (int y = 0; y < 9; ++y) for (int x = 6; x < o.w + 5; ++x) if (retino(x, y) < .7f) { Colore& k = t.riga(o.y + o.h - 5 + y)[o.x + x]; k = buio_[k % 160]; }
  for (int y = 0; y < o.h; ++y) for (int x = 0; x < o.w; ++x) if (const auto k = cosa_[u(y * o.w + x)]; k != 255) t.pixel(o.x + x, o.y + y, k);
  }
  // le cose già guardate restano in ombra
  for (const int k : {0, 1, 2}) if (viste >> k & 1) { const Riquadro q = posto(k); for (int y = q.y; y < std::min(ALTO, q.y + q.h); ++y) for (int x = q.x; x < q.x + q.w; ++x) if ((x + y) % 2) t.riga(y)[x] = buio_[t.riga(y)[x] % 160]; }
  if (scelta < 0 || scelta > 4) return;
  if (scelta == 3 && senza_) return;
  angoli(t, posto(scelta));
}
