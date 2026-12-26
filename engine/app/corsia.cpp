#include "app/corsia.hpp"

#include <cmath>

using namespace grafica;
using namespace nucleo;

namespace {
std::size_t u(int i) { return static_cast<std::size_t>(i); }
constexpr float GIRO = 6.2831853f;
constexpr std::array<const char*, 3> CHI{"HERO", "MDOC", "MCST"};
constexpr std::array<float, 7> FORZA{.16f, .3f, .46f, .63f, .8f, .95f, 1.1f};

// Scale2x: raddoppia arrotondando le diagonali, senza colori nuovi
std::vector<std::uint8_t> doppia(const std::vector<std::uint8_t>& p, int w, int h) {
  std::vector<std::uint8_t> o(u(w * h * 4));
  const auto q = [&](int x, int y) { return x < 0 || y < 0 || x >= w || y >= h ? std::uint8_t{255} : p[u(y * w + x)]; };
  for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) {
    const auto e = q(x, y), su = q(x, y - 1), giu = q(x, y + 1), sx = q(x - 1, y), dx = q(x + 1, y);
    const bool si = su != giu && sx != dx;
    const int k = (y * 2 * w + x) * 2;
    o[u(k)] = si && sx == su ? sx : e;
    o[u(k + 1)] = si && su == dx ? dx : e;
    o[u(k + 2 * w)] = si && sx == giu ? sx : e;
    o[u(k + 2 * w + 1)] = si && giu == dx ? dx : e;
  }
  return o;
}
}  // namespace

Corsia::Corsia(const Archivio& a) : colori_(a.immagine("melville/0").colori), luce_(u(W * H)), lontano_(u(4 * TIRO * TIRO)), verso_(lontano_.size()) {
  for (int j = 0; j < 2 * TIRO; ++j) for (int i = 0; i < 2 * TIRO; ++i) {
    const auto x = static_cast<float>(i - TIRO), y = static_cast<float>(j - TIRO), g = std::atan2(y, x);
    lontano_[u(j * 2 * TIRO + i)] = std::sqrt(x * x + y * y);
    verso_[u(j * 2 * TIRO + i)] = static_cast<std::uint16_t>(static_cast<int>((g < 0 ? g + GIRO : g) * RAGGI / GIRO) % RAGGI);
  }
  for (int l = 0; l < 2; ++l) {
    Pianta& q = piante_[u(l)];
    q.px = a.immagine("melville/" + std::to_string(l)).px;
    // il corridoio: tutto il pavimento che si raggiunge camminando dagli incroci
    q.corridoio.assign(u(W * H), 0);
    std::vector<int> coda;
    const auto entra = [&](int k) { if (!q.corridoio[u(k)] && q.px[u(k)] >= 10 && q.px[u(k)] <= 13) { q.corridoio[u(k)] = 1; coda.push_back(k); } };
    for (int i = 0; i < 12; ++i) { const auto [x, y] = Fuga::punto(l, i); entra(y * W + x); }
    while (!coda.empty()) {
      const int k = coda.back(), x = k % W;
      coda.pop_back();
      if (x) entra(k - 1);
      if (x < W - 1) entra(k + 1);
      if (k >= W) entra(k - W);
      if (k < W * (H - 1)) entra(k + W);
    }
    {
      const auto piano = q.corridoio;
      for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) if (piano[u(y * W + x)])
        for (int j = std::max(0, y - 8); j <= std::min(H - 1, y + 8); ++j) for (int i = std::max(0, x - 8); i <= std::min(W - 1, x + 8); ++i) if (!q.corridoio[u(j * W + i)]) q.corridoio[u(j * W + i)] = 2;
    }
    // luce ferma: stanze in penombra, chiarore d'alba dalle finestre dei lati, un neon ogni incrocio
    q.luce.resize(u(W * H));
    for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) {
      const bool dentro = x > 44 && x < 722 && y > 34 && y < 440;
      const float finestra = std::max(0.f, 1 - static_cast<float>(std::min(x - 44, 722 - x)) / 90.f);
      const float vetri = .5f + .5f * std::cos(static_cast<float>(y - 60) * GIRO / 40.f);
      q.luce[u(y * W + x)] = !dentro ? .2f : q.corridoio[u(y * W + x)] ? .2f : .36f + finestra * (.1f + .24f * vetri);
    }
    for (int i = 0; i < 12; ++i) {
      const auto [x, y] = Fuga::punto(l, i);
      lampada(q, q.luce, static_cast<float>(x), static_cast<float>(y), 118, .34f, 0, 0);
    }
  }
  for (const char* chi : CHI) for (int i = 1; i <= 40; ++i) {
    const auto n = std::string(chi) + "/" + std::to_string(i);
    const Immagine& g = a.immagine(n);
    auto px = g.px;
    for (auto& c : px) if (c == g.chiave) c = 255;
    figure_[n] = {doppia(px, g.w, g.h), g.w * 2, g.h * 2};
  }
}

void Corsia::riparti() { moto_ = 0; allarme_ = 0; }

void Corsia::mossa(const Fuga& prima, const Fuga& dopo) {
  const int l = prima.stato().piano;
  const auto a = prima.ronda(), b = prima.ronda(1);
  const int passo = dopo.registro().back();
  tratti_[0] = {Fuga::punto(l, prima.stato().pos), Fuga::punto(l, prima.stato().pos + passo)};
  for (std::size_t i = 0; i < 2; ++i) tratti_[i + 1] = {Fuga::punto(l, a[i]), Fuga::punto(l, b[i])};
  moto_ = dopo.stato().piano == l && dopo.stato().avviso != Cenno::preso ? PASSI : 0;
  if (dopo.stato().avviso == Cenno::preso) allarme_ = 30;
}

void Corsia::passo() {
  ++tempo_;
  if (moto_) --moto_;
  if (allarme_) --allarme_;
}

// Fin dove arriva la luce in ogni direzione: entra qualche pixel nei muri, così se ne vede il bordo, e lì si ferma
void Corsia::ombre(const Pianta& q, float x, float y, float raggio, std::array<float, RAGGI>& fin) const {
  for (int i = 0; i < RAGGI; ++i) {
    const float a = static_cast<float>(i) * GIRO / RAGGI, dx = std::cos(a), dy = std::sin(a);
    float r = 0, muro = 0;
    for (; r < raggio && muro < 24; r += 1.5f) {
      const int px = static_cast<int>(x + dx * r), py = static_cast<int>(y + dy * r);
      if (px < 0 || py < 0 || px >= W || py >= H) break;
      const int che = q.corridoio[u(py * W + px)];
      if (!che || (che == 1 && muro > 0)) break;                       // oltre il muro non passa
      if (che == 2) muro += 1.5f;
    }
    fin[u(i)] = r;
  }
}

// dx,dy: direzione del fascio, oppure zero per una luce tutto intorno
void Corsia::lampada(const Pianta& q, std::vector<float>& l, float x, float y, float raggio, float forza, float dx, float dy) const {
  std::array<float, RAGGI> fin;
  ombre(q, x, y, raggio, fin);
  const int r = std::min(TIRO, static_cast<int>(raggio)), cx = static_cast<int>(x), cy = static_cast<int>(y);
  const bool fascio = dx != 0 || dy != 0;
  for (int j = std::max(0, cy - r); j < std::min(H, cy + r); ++j) for (int i = std::max(0, cx - r); i < std::min(W, cx + r); ++i) {
    const std::size_t dove = u((j - cy + TIRO) * 2 * TIRO + i - cx + TIRO);
    const float d = lontano_[dove];
    if (d >= raggio || d > fin[verso_[dove]]) continue;
    float cono = 1;
    if (fascio && d > 1) {
      const float c = (static_cast<float>(i - cx) * dx + static_cast<float>(j - cy) * dy) / d;
      if (c < .8f) continue;
      cono = std::min(1.f, (c - .8f) / .12f) * std::min(1.f, d / 14);
    }
    const float s = 1 - d / raggio;
    l[u(j * W + i)] += forza * cono * (fascio ? std::sqrt(s) : s * (2 - s));
  }
}

void Corsia::persona(Tela& t, const char* chi, const Tratto& m, float k) const {
  const auto [ax, ay] = m.da;
  const auto [bx, by] = m.a;
  const bool cammina = k < 1 && m.da != m.a;
  const int d = m.da == m.a ? 0 : bx > ax ? 2 : bx < ax ? 6 : by < ay ? 4 : 0;
  const Figura& f = figure_.at(std::string(chi) + "/" + std::to_string(1 + d * 5 + (cammina ? static_cast<int>(k * 8) % 4 : 0)));
  const int x = static_cast<int>(static_cast<float>(ax) + static_cast<float>(bx - ax) * k), y = static_cast<int>(static_cast<float>(ay) + static_cast<float>(by - ay) * k);
  for (int j = -5; j <= 5; ++j) for (int i = -14; i <= 14; ++i) if (i * i * 25 + j * j * 196 <= 4900) {     // ombra a terra
    const int px = X0 + x + i, py = Y0 + y + j + 10;
    if (px >= X0 && px < X0 + W && py >= Y0 && py < Y0 + H) { Colore& c = t.riga(py)[px]; if (c < 32 * LUCI) c = static_cast<Colore>(c - std::min(2, c % LUCI)); }
  }
  const int l = std::clamp(static_cast<int>(luce_[u(std::clamp(y, 0, H - 1) * W + std::clamp(x, 0, W - 1))] * 6.f) + 1, 3, LUCI - 1);
  for (int j = 0; j < f.h; ++j) for (int i = 0; i < f.w; ++i) if (const int c = f.px[u(j * f.w + i)]; c != 255) t.pixel(X0 + x - f.w / 2 + i, Y0 + y - f.h / 2 + j, static_cast<Colore>(c * LUCI + l));
}

void Corsia::disegna(Tela& t, const Fuga& f, float frazione) {
  const Reparto& s = f.stato();
  const Pianta& q = piante_[u(s.piano)];
  const float k = moto_ ? std::clamp((static_cast<float>(PASSI - moto_) + frazione) / PASSI, 0.f, 1.f) : 1;
  const auto ora = f.ronda(), poi = f.ronda(1);
  std::array<Tratto, 3> m = tratti_;
  if (!moto_) {
    m[0] = {Fuga::punto(s.piano, s.pos), Fuga::punto(s.piano, s.pos)};
    for (std::size_t i = 0; i < 2; ++i) m[i + 1] = {Fuga::punto(s.piano, ora[i]), Fuga::punto(s.piano, ora[i])};
  }
  const auto dove = [&](const Tratto& v) { return std::pair{static_cast<float>(v.da.first) + static_cast<float>(v.a.first - v.da.first) * k, static_cast<float>(v.da.second) + static_cast<float>(v.a.second - v.da.second) * k}; };

  luce_ = q.luce;
  // un neon guasto per piano
  {
    const int i = static_cast<int>((f.seme() / 7 + u(s.piano) * 5) % 12);
    const auto [x, y] = Fuga::punto(s.piano, i);
    const float tremola = (tempo_ / 3 * 7 % 11 < 4 || tempo_ % 140 < 40) ? -.16f : .06f;
    lampada(q, luce_, static_cast<float>(x), static_cast<float>(y), 118, tremola, 0, 0);
  }
  { const auto [x, y] = dove(m[0]); lampada(q, luce_, x, y, 64, .34f, 0, 0); }
  for (std::size_t i = 0; i < 2; ++i) {                                // la torcia guarda già dove la pattuglia andrà
    const auto [x, y] = dove(m[i + 1]);
    const auto da = moto_ ? m[i + 1].da : Fuga::punto(s.piano, ora[i]), a = moto_ ? m[i + 1].a : Fuga::punto(s.piano, poi[i]);
    const float vx = static_cast<float>(a.first - da.first), vy = static_cast<float>(a.second - da.second), n = std::max(1.f, std::sqrt(vx * vx + vy * vy));
    lampada(q, luce_, x, y, 44, .22f, 0, 0);
    if (!s.esito) lampada(q, luce_, x, y, 170, .62f, vx / n, vy / n);
  }
  for (int y = 0; y < H; ++y) {
    Colore* r = t.riga(Y0 + y) + X0;
    for (int x = 0; x < W; ++x) {
      const int l = std::clamp(static_cast<int>(luce_[u(y * W + x)] * 6.f + retino(x, y)), 0, LUCI - 1);
      r[x] = static_cast<Colore>(q.px[u(y * W + x)] * LUCI + l);
    }
  }

  // sul pavimento: i passaggi, le prossime fermate delle pattuglie, dove puoi andare
  const auto box = [&](int x, int y, int w, int h, Colore c) { t.rettangolo(X0 + x, Y0 + y, w, h, c); };
  const auto angoli = [&](int x, int y, int r, Colore c) {
    for (const int a : {-1, 1}) for (const int b : {-1, 1}) {
      box(x + a * r - (a > 0 ? 7 : 0) - 1, y + b * r - 1, 10, 4, BUIO); box(x + a * r - 1, y + b * r - (b > 0 ? 7 : 0) - 1, 4, 10, BUIO);
    }
    for (const int a : {-1, 1}) for (const int b : {-1, 1}) {
      box(x + a * r - (a > 0 ? 6 : 0), y + b * r, 8, 2, c); box(x + a * r, y + b * r - (b > 0 ? 6 : 0), 2, 8, c);
    }
  };
  for (int i = 0; i < 12; ++i) for (const int d : {1, 3}) if (Fuga::collegati(s.piano, i, i + d)) {
    const auto [x, y] = Fuga::punto(s.piano, i);
    const auto [v, w] = Fuga::punto(s.piano, i + d);
    const int n = std::max(v - x, w - y);
    for (int j = 18; j < n - 14; j += 12) { const int px = x + (v - x) * j / n, py = y + (w - y) * j / n; Colore& c = t.riga(Y0 + py)[X0 + px]; if (c < 32 * LUCI) { const auto e = static_cast<Colore>(c - std::min(3, c % LUCI)); box(px, py, 2, 2, e); } }
  }
  if (!moto_ && !s.esito) for (std::size_t i = 0; i < 2; ++i) {        // la freccia di marcia, in rosso
    const auto [x, y] = Fuga::punto(s.piano, ora[i]);
    const auto [v, w] = Fuga::punto(s.piano, poi[i]);
    const int n = std::max(std::abs(v - x), std::abs(w - y)), corre = tempo_ / 2 % 12;
    for (int j = 24 + corre; j < n - 10; j += 12) box(x + (v - x) * j / n - 1, y + (w - y) * j / n - 1, 3, 3, ROSSO);
  }
  const auto mosse = f.mosse();
  for (int i = 0; i < 12; ++i) {
    const auto [x, y] = Fuga::punto(s.piano, i);
    const bool minaccia = i == poi[0] || i == poi[1];
    box(x - 4, y - 4, 9, 9, BUIO); box(x - 2, y - 2, 5, 5, minaccia && !s.esito ? ROSSO : SPENTO);
    if (!moto_ && i != s.pos && std::find(mosse.begin(), mosse.end(), i) != mosse.end()) angoli(x, y, 13, f.rischio(i) ? ROSSO : ACQUA);
    if (i == s.consiglio && !moto_) angoli(x, y, 17 + tempo_ / 6 % 3, VERDE);
  }
  if (!s.esito) {
    const auto [x, y] = Fuga::punto(s.piano, f.meta());
    angoli(x, y, 22 + tempo_ / 5 % 3, AMBRA);
    if (!s.piano && !s.tesserino) {                                    // il pass di Judy sul carrello
      box(x - 10, y - 7, 21, 15, BUIO); box(x - 9, y - 6, 19, 13, BIANCO); box(x - 9, y - 6, 19, 3, ROSSO);
      box(x - 7, y - 1, 5, 6, AMBRA); box(x, y - 1, 8, 1, SPENTO); box(x, y + 1, 6, 1, SPENTO); box(x, y + 3, 7, 1, SPENTO);
    } else if (!s.piano) for (int j = 0; j < 4; ++j) { box(x - 9 + j * 5, y + 5 - j * 4, 6, 5, BUIO); box(x - 8 + j * 5, y + 6 - j * 4, 4, 3, AMBRA); }
    if (s.piano && !s.kit) {                                           // la cassetta del pronto soccorso
      const auto [v, w] = Fuga::punto(1, 0);
      box(v - 11, w - 9, 23, 18, BUIO); box(v - 10, w - 6, 21, 14, BIANCO); box(v - 4, w - 9, 9, 3, SPENTO); box(v - 1, w - 4, 3, 10, ROSSO); box(v - 5, w - 1, 11, 3, ROSSO);
    }
  }
  for (std::size_t i = 1; i < 3; ++i) persona(t, CHI[i], m[i], k);
  if (s.esito <= 0 || moto_) persona(t, CHI[0], m[0], k);
  if (allarme_ && allarme_ / 5 % 2 == 0) for (int i = 0; i < 4; ++i) t.cornice(X0 + i, Y0 + i, W - 2 * i, H - 2 * i, ROSSO);
}

// Notte fonda che schiarisce: ogni mossa avvicina il cambio di turno
void Corsia::colori(Tavolozza& p, const Fuga& f) const {
  const double alba = std::min(1., f.stato().mosse / 40.), urto = allarme_ / 60.;
  const auto k = [](double v) { return static_cast<std::uint32_t>(std::clamp(v, 0., 255.)); };
  for (int i = 0; i < 32; ++i) for (int l = 0; l < LUCI; ++l) {
    const double z = FORZA[u(l)] + (1 - l / 6.) * .07 * alba, buio = 1 - l / 6.;
    const auto c = [&](int j) { return static_cast<double>(colori_[u(i * 3 + j)]); };
    p[u(i * LUCI + l)] = k(c(0) * z * (1 - .2 * buio * (1 - alba)) + 70 * urto + 4) << 16 | k(c(1) * z * (1 - .12 * buio) + 5) << 8 | k(c(2) * z * (1 + .15 * buio) + 10 * buio + 6);
  }
}
