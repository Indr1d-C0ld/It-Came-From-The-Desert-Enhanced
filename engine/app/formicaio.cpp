#include "app/formicaio.hpp"

#include <algorithm>
#include <cmath>

#include "grafica/move.hpp"

using namespace grafica;
using namespace nucleo;

namespace {
constexpr int LUCI = 7, MW = 1600, MH = 999, PASSO = 4, LW = LARGO / PASSO + 2, LH = ALTO / PASSO + 2;
// 0..223: i 32 colori delle gallerie per 7 luci. Le tinte dei testi restano a 232; gli accenti occupano i posti liberi.
constexpr std::array<double, LUCI> FORZA{.13, .30, .49, .69, .88, 1.05, 1.28};
constexpr std::array<std::uint32_t, 18> INCHIOSTRI{0x0b0914, 0x211325, 0x462036, 0x6a2934, 0xa94732, 0xe2824e, 0xffbb63, 0xffecaf, 0x012831, 0x124b53, 0x158477, 0x60ccad, 0xabffe4, 0xfff9e7, 0xff5946, 0xffd34d, 0xff739e, 0x3a2430};
enum { ROSA = 16, PARETE = 17 };
Colore ink(int i) { return static_cast<Colore>(i < 8 ? 224 + i : 245 + i - 8); }
std::size_t u(int i) { return static_cast<std::size_t>(i); }

constexpr std::array<const char*, 16> MINATORE{
    "....33333....", "...3666663...", "..367777663..", ".3666ddd6663.", ".33333333333.", "..3a77777a3..", "..3a81818a3..", "...3a666a3...",
    "..333aaa333..", ".3bb36663bb3.", "3a6b38883b6a3", "3aab38883baa3", ".33b3aaa3b33.", "...3333333...", "...3aa3aa3...", "..3333.3333.."};
constexpr std::array<const char*, 12> RADIO{
    "..........7..", ".........7...", "........7....", ".......7.....", "..333333333..", ".3bbbbbbbb63.", ".3a888886a63.", ".3a111111a63.", ".3a777771a63.",
    ".3a111111a63.", ".3a111116a63.", "..333333333.."};
bool suolo(int c) { return c == 17 || c == 24 || c == 25; }                // i tre rossi del terreno
std::uint8_t cifra(char c) { return c == '.' ? 255 : static_cast<std::uint8_t>(c <= '9' ? c - '0' : c - 'a' + 10); }
}  // namespace

Formicaio::Formicaio(const Archivio& a) : a_(&a), luce_(static_cast<std::size_t>(LW * LH)), versox_(luce_.size()), versoy_(luce_.size()) {
  const auto tre = [](const std::vector<std::uint8_t>& v, int w, int h) { return Macchia{triplica(v, w, h), w * 3, h * 3}; };
  terreno();
  vesti();
  const auto leggi = [&](const auto& righe) {
    std::vector<std::uint8_t> v;
    for (const char* r : righe) for (; *r; ++r) v.push_back(cifra(*r));
    return tre(v, 13, static_cast<int>(righe.size()));
  };
  segnali_ = {leggi(MINATORE), leggi(RADIO)};
  const auto figura = [&](const std::string& n) {
    const auto& i = a.immagine(n);
    auto v = i.px;
    for (auto& c : v) if (c == i.chiave) c = 255;
    figure_[n] = tre(v, i.w, i.h);
  };
  for (int i = 1; i <= 16; ++i) figura("UANT/" + std::to_string(i));
  for (int i = 33; i <= 36; ++i) figura("UANT/" + std::to_string(i));
}

// Il rilievo fine: rumore a più scale, solchi e sassi. Si conserva la pendenza, che la lampada illumina di taglio.
void Formicaio::terreno() {
  constexpr int N = 512;
  const auto sorte = [](int x, int y, int k) {
    std::uint32_t h = static_cast<std::uint32_t>(x) * 374761393u + static_cast<std::uint32_t>(y) * 668265263u + static_cast<std::uint32_t>(k) * 2246822519u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return static_cast<float>((h ^ (h >> 16)) & 65535) / 65535;
  };
  std::vector<float> a(N * N);
  for (const auto& [lato, forza] : {std::pair{64, 5.f}, {32, 3.4f}, {16, 2.4f}, {8, 1.5f}, {4, .8f}}) {
    const int m = N / lato;
    for (int y = 0; y < N; ++y) for (int x = 0; x < N; ++x) {
      const int i = x / lato, j = y / lato;
      const auto dolce = [](float t) { return t * t * (3 - 2 * t); };
      const float fx = dolce(static_cast<float>(x % lato) / static_cast<float>(lato)), fy = dolce(static_cast<float>(y % lato) / static_cast<float>(lato));
      const auto v = [&](int p, int q) { return sorte((i + p) % m, (j + q) % m, lato); };
      const float s = (v(0, 0) * (1 - fx) + v(1, 0) * fx) * (1 - fy) + (v(0, 1) * (1 - fx) + v(1, 1) * fx) * fy;
      a[u(y * N + x)] += forza * (lato == 32 ? std::abs(2 * s - 1) : s);            // la scala media fa i solchi
    }
  }
  for (int k = 0; k < 300; ++k) {                                                    // sassi, pochi grossi e molti piccoli
    const int cx = static_cast<int>(sorte(k, 1, 7) * N), cy = static_cast<int>(sorte(k, 2, 7) * N);
    const float r = 2.5f + 8 * std::pow(sorte(k, 3, 7), 5.f), e = .45f + sorte(k, 4, 7) * .4f;
    for (int y = -12; y <= 12; ++y) for (int x = -12; x <= 12; ++x) {
      const float g = sorte(k, 5, 7) * 3.14f, p = static_cast<float>(x) * std::cos(g) + static_cast<float>(y) * std::sin(g), o = static_cast<float>(y) * std::cos(g) - static_cast<float>(x) * std::sin(g);
      const float q = (p * p * e + o * o / e) / (r * r) + (sorte(x / 2 + k, y / 2, 9) - .5f) * .35f;
      if (q < 1 && q >= 0) a[u((cy + y + N) % N * N + (cx + x + N) % N)] += r * .6f * std::sqrt(1 - q);
    }
  }
  ghiaia_.resize(N * N * 2);
  for (int y = 0; y < N; ++y) for (int x = 0; x < N; ++x) {
    const auto h = [&](int p, int q) { return a[u((y + q + N) % N * N + (x + p + N) % N)]; };
    ghiaia_[u((y * N + x) * 2)] = static_cast<std::int8_t>(std::clamp((h(1, 0) - h(-1, 0)) * 40, -120.f, 120.f));
    ghiaia_[u((y * N + x) * 2 + 1)] = static_cast<std::int8_t>(std::clamp((h(0, 1) - h(0, -1)) * 40, -120.f, 120.f));
  }
}

// L'esploratore visto dall'alto, disegnato a piena risoluzione: scarponi, bombole, spalle, casco con la lampada, lanciafiamme
void Formicaio::vesti() {
  constexpr int L = 57, C = L / 2;
  for (int dir = 0; dir < 4; ++dir) for (int posa = 0; posa < 5; ++posa) {
    Macchia& m = tuta_[u(dir)][u(posa)];
    m = {std::vector<std::uint8_t>(L * L, 255), L, L};
    const auto punto = [&](int x, int y, int c) {                                    // guarda in su, poi si gira
      for (int k = 0; k < dir; ++k) { const int v = x; x = -y; y = v; }
      if (std::abs(x) <= C && std::abs(y) <= C) m.px[u((C + y) * L + C + x)] = static_cast<std::uint8_t>(c);
    };
    // un volume tondeggiante: bordo scuro, poi le tinte dalla più scura alla più chiara secondo la luce, che nel mondo viene da in alto a sinistra
    const auto volume = [&](float cx, float cy, float rx, float ry, std::initializer_list<int> tinte) {
      const std::vector<int> t(tinte);
      for (int y = static_cast<int>(cy - ry) - 1; y <= static_cast<int>(cy + ry) + 1; ++y) for (int x = static_cast<int>(cx - rx) - 1; x <= static_cast<int>(cx + rx) + 1; ++x) {
        const float a = (static_cast<float>(x) - cx) / rx, b = (static_cast<float>(y) - cy) / ry, q = a * a + b * b;
        if (q > 1) continue;
        float lx = a, ly = b;
        for (int k = 0; k < dir; ++k) { const float v = lx; lx = -ly; ly = v; }
        const float z = std::sqrt(1 - q), luce = .62f * z - .45f * lx - .55f * ly;
        const bool bordo = q > 1 - 2.2f / std::min(rx, ry);
        const int i = static_cast<int>((luce + .45f) * static_cast<float>(t.size()) / 1.45f + (retino(x + C, y + C) - .5f) * .7f);
        punto(x, y, bordo && luce < .35f ? 0 : t[u(std::clamp(i, 0, static_cast<int>(t.size()) - 1))]);
      }
    };
    const float f = static_cast<float>(std::array{0, 6, 3, -3, -6}[u(posa)]);
    volume(-7, 7 - f, 5, 8, {8, 9, 9, 10}); volume(7, 7 + f, 5, 8, {8, 9, 9, 10});     // gambe
    volume(-7, 1 - f, 5, 4, {1, 17, 17, 5}); volume(7, 1 + f, 5, 4, {1, 17, 17, 5});   // punte degli scarponi
    volume(0, 5, 13, 11, {8, 9, 10, 10, 11});                                          // busto
    volume(-6, 13, 5, 9, {2, 3, 4, 5, 6}); volume(6, 13, 5, 9, {2, 3, 4, 5, 6});       // bombole
    for (int x = -10; x <= 10; ++x) { punto(x, 11, 0); punto(x, 12, 7); punto(x, 13, 5); }
    volume(-14, 0, 6, 9, {8, 9, 10, 10, 11}); volume(14, 0, 6, 9, {8, 9, 10, 10, 11}); // spalle e braccia
    volume(-9, -9, 5, 7, {8, 9, 10, 11}); volume(13, -9, 5, 7, {8, 9, 10, 11});
    for (int y = -27; y <= -4; ++y) for (int x = 8; x <= 13; ++x) {                    // la lancia
      const bool ugello = y < -21;
      if (ugello && (x == 8 || x == 13)) continue;
      punto(x, y, x == 8 || x == 13 || y == -27 ? 0 : ugello ? (x < 11 ? 6 : 4) : x < 10 ? 13 : x < 12 ? 11 : 9);
    }
    volume(-5, -13, 4, 4, {5, 6, 7}); volume(11, -8, 4, 4, {5, 6, 7});                 // guanti
    volume(0, -2, 10, 10, {9, 10, 11, 12, 13});                                        // casco
    for (int x = -7; x <= 7; ++x) { const int y = -10 + x * x / 14; punto(x, y, 8); punto(x, y + 1, 9); }
    for (int y = -14; y <= -9; ++y) for (int x = -3; x <= 3; ++x) punto(x, y, y == -9 || std::abs(x) == 3 ? 0 : y < -12 ? 13 : 7);
  }
}

void Formicaio::riparti() { piano_ = -1; moti_.clear(); getto_.clear(); }

void Formicaio::costruisci(const Discesa& d) {
  const Grotta& g = d.grotta();
  const auto& f = a_->immagine("grotta/tessere");
  mondo_.assign(static_cast<std::size_t>(MW) * MH, 0);
  for (int k = 0; k < 1850; ++k) if (const int n = g.caselle[u(k)] - 1; n >= 0)
    for (int y = 0; y < 27; ++y) std::copy_n(f.px.begin() + ((n & 7) * 27 + y) * 608 + (n >> 3) * 32, 32, mondo_.begin() + (k / 50 * 27 + y) * MW + k % 50 * 32);
  grande_ = triplica(mondo_, MW, MH);
  // le pareti salgono verso la roccia: distanza dal vuoto, poi la pendenza
  std::vector<float> h(mondo_.size());
  for (std::size_t i = 0; i < h.size(); ++i) h[i] = mondo_[i] ? 99.f : 0.f;
  const auto meno = [&](int x, int y, int dx, int dy, float c) { if (const int a = x + dx, b = y + dy; a >= 0 && a < MW && b >= 0 && b < MH) h[u(y * MW + x)] = std::min(h[u(y * MW + x)], h[u(b * MW + a)] + c); };
  for (int y = 0; y < MH; ++y) for (int x = 0; x < MW; ++x) { meno(x, y, -1, 0, 1); meno(x, y, 0, -1, 1); meno(x, y, -1, -1, 1.4f); meno(x, y, 1, -1, 1.4f); }
  for (int y = MH - 1; y >= 0; --y) for (int x = MW - 1; x >= 0; --x) { meno(x, y, 1, 0, 1); meno(x, y, 0, 1, 1); meno(x, y, 1, 1, 1.4f); meno(x, y, -1, 1, 1.4f); }
  for (float& v : h) { const float q = std::max(0.f, 1 - v / 15); v = 15 * q * q; }
  pendio_.assign(mondo_.size() * 2, 0);
  for (int y = 2; y < MH - 2; ++y) for (int x = 2; x < MW - 2; ++x) if (mondo_[u(y * MW + x)]) {
    const auto v = [&](int a, int b) { return h[u((y + b) * MW + x + a)]; };
    pendio_[u((y * MW + x) * 2)] = static_cast<std::int8_t>(std::clamp((v(2, 0) - v(-2, 0) + v(2, 2) - v(-2, 2) + v(2, -2) - v(-2, -2)) * 7, -120.f, 120.f));
    pendio_[u((y * MW + x) * 2 + 1)] = static_cast<std::int8_t>(std::clamp((v(0, 2) - v(0, -2) + v(2, 2) - v(2, -2) + v(-2, 2) - v(-2, -2)) * 7, -120.f, 120.f));
  }
  pianta_.assign(static_cast<std::size_t>(MW / 2 * (MH / 2)), 0);
  for (int y = 0; y < MH / 2; ++y) for (int x = 0; x < MW / 2; ++x)
    pianta_[u(y * (MW / 2) + x)] = g.aperto[u(std::min(GH - 1, y * 2 / 3) * GW + x / 2)] ? 2 : mondo_[u(y * 2 * MW + x * 2)] ? 1 : 0;
  piano_ = d.stato().piano;
  moti_.clear();
  getto_.clear();
  const auto x = static_cast<float>(gx(d.stato().pos)), y = static_cast<float>(gy(d.stato().pos));
  eroe_ = {x, y, x, y, 0};
  spari_ = d.bilancio().getti;
}

void Formicaio::passo(const Discesa& d) {
  const Spedizione& s = d.stato();
  if (piano_ != s.piano) costruisci(d);
  ++tempo_;
  eroe_ = {eroe_.x1, eroe_.y1, static_cast<float>(gx(s.pos)), static_cast<float>(gy(s.pos)), 0};
  float svolta = static_cast<float>((s.dir - 1) * 1.5707963) - angolo_;
  svolta = std::remainder(svolta, 6.2831853f);
  angolo_ += svolta * .3f;                                              // la lampada gira più lenta dei piedi
  std::map<int, Moto> nuovi;
  for (const Formica& f : s.formiche) {                                 // un passo ogni tre: il movimento si distribuisce
    const auto x = static_cast<float>(gx(f.pos)), y = static_cast<float>(gy(f.pos));
    const auto k = moti_.find(f.id);
    Moto m = k == moti_.end() ? Moto{x, y, x, y, tempo_} : k->second;
    if (m.x1 != x || m.y1 != y) m = {m.x1, m.y1, x, y, tempo_};
    nuovi[f.id] = m;
  }
  moti_ = std::move(nuovi);
  if (d.bilancio().getti != spari_) {                                   // la fiamma segue la galleria, non taglia la roccia
    spari_ = d.bilancio().getti;
    if (s.colpo >= 0) getto_ = strada(d.grotta(), s.pos, s.colpo);
    else {
      getto_.clear();
      for (int i = s.pos + PASSI[u(s.dir)], k = 0; k < (s.ultimo_breve ? 5 : 11) && i > 0 && i < GN && d.grotta().aperto[u(i)]; ++k, i += PASSI[u(s.dir)]) getto_.push_back(i);
    }
  }
}

// ---- Luce ----------------------------------------------------------------------------------------------------------

void Formicaio::illumina(const Discesa& d, float hx, float hy, const std::vector<Lume>& lumi) {
  const Spedizione& s = d.stato();
  const float cx = std::cos(angolo_), cy = std::sin(angolo_);
  const float tremito = .12f * std::sin(static_cast<float>(tempo_) * .9f) * std::sin(static_cast<float>(tempo_) * .37f);
  const auto roccia = [&](float x, float y) {
    const int a = static_cast<int>(x), b = static_cast<int>(y);
    return a < 0 || b < 0 || a >= MW || b >= MH || !mondo_[u(b * MW + a)];
  };
  std::vector<float> muri(luce_.size()), sfumati(luce_.size());
  const auto punto = [&](int i, int j) { return std::pair{static_cast<float>(ox_ + i * PASSO) / 3 - hx, static_cast<float>(oy_ + j * PASSO) / 3 - hy}; };
  for (int j = 0; j < LH; ++j) for (int i = 0; i < LW; ++i) {
    const auto [dx, dy] = punto(i, j);
    const float r = std::sqrt(dx * dx + dy * dy);
    float m = 0;
    if (r < 240) for (float k = 6; k < r; k += 4) m += roccia(hx + dx * k / r, hy + dy * k / r);
    muri[u(j * LW + i)] = std::min(m, 9.f);
  }
  for (int giro = 0; giro < 3; ++giro) {                                // penombra
    for (int j = 0; j < LH; ++j) for (int i = 0; i < LW; ++i) sfumati[u(j * LW + i)] = (muri[u(j * LW + std::max(0, i - 2))] + muri[u(j * LW + i)] * 2 + muri[u(j * LW + std::min(LW - 1, i + 2))]) / 4;
    for (int j = 0; j < LH; ++j) for (int i = 0; i < LW; ++i) muri[u(j * LW + i)] = (sfumati[u(std::max(0, j - 2) * LW + i)] + sfumati[u(j * LW + i)] * 2 + sfumati[u(std::min(LH - 1, j + 2) * LW + i)]) / 4;
  }
  for (int j = 0; j < LH; ++j) for (int i = 0; i < LW; ++i) {
    const auto [dx, dy] = punto(i, j);
    const float r = std::sqrt(dx * dx + dy * dy) + .01f, fronte = std::clamp(((dx * cx + dy * cy) / r + .35f) / 1.1f, 0.f, 1.f);
    float l = 5.35f - r * .021f - (1 - fronte) * std::min(2.3f, r * .034f) + tremito - muri[u(j * LW + i)] * .42f;      // più luce davanti al casco
    float vx = -dx / r, vy = -dy / r, forza = std::min(1.f, r / 26);
    l = std::max(l, .35f);
    for (const Lume& q : lumi) {
      const float a = q.x - hx - dx, b = q.y - hy - dy, z = std::sqrt(a * a + b * b) + .01f, k = q.forza - z * .06f;
      if (k > l) { l = k; vx = a / z; vy = b / z; forza = std::min(1.f, z / 26); }
    }
    if (s.spara) l += .4f;
    const std::size_t o = u(j * LW + i);
    luce_[o] = l;
    versox_[o] = vx * forza * std::clamp(l * .3f, .25f, 1.f) / 46; versoy_[o] = vy * forza * std::clamp(l * .3f, .25f, 1.f) / 46;
  }
}

int Formicaio::livello(float x, float y) const {
  const int i = std::clamp((static_cast<int>(x * 3) - ox_) / PASSO, 0, LW - 1), j = std::clamp((static_cast<int>(y * 3) - oy_) / PASSO, 0, LH - 1);
  return std::clamp(static_cast<int>(luce_[u(j * LW + i)] + .5f), 0, LUCI - 1);
}

// ---- Figure --------------------------------------------------------------------------------------------------------

// livello < 0: la macchia usa gli inchiostri
void Formicaio::incolla(Tela& t, const Macchia& m, float x, float y, int luce) const {
  const int px = static_cast<int>(std::lround(x * 3)) - ox_ - m.w / 2, py = static_cast<int>(std::lround(y * 3)) - oy_ - m.h / 2;
  for (int j = std::max(0, -py); j < std::min(m.h, ALTO - py); ++j) for (int i = std::max(0, -px); i < std::min(m.w, LARGO - px); ++i)
    if (const auto c = m.px[u(j * m.w + i)]; c != 255) t.riga(py + j)[px + i] = luce < 0 ? ink(c) : static_cast<Colore>(c * LUCI + luce);
}

void Formicaio::ombra(Tela& t, float x, float y, int rx, int ry) const {
  const int cx = static_cast<int>(x * 3) - ox_, cy = static_cast<int>(y * 3) - oy_;
  for (int j = -ry; j <= ry; ++j) for (int i = -rx; i <= rx; ++i) {
    const int a = cx + i, b = cy + j;
    if (a < 0 || b < 0 || a >= LARGO || b >= ALTO || i * i * ry * ry + j * j * rx * rx > rx * rx * ry * ry) continue;
    Colore& c = t.riga(b)[a];
    if (c < 32 * LUCI) c = static_cast<Colore>(c - std::min(c % LUCI, retino(a, b) < .6f ? 2 : 1));
  }
}

void Formicaio::segno(Tela& t, float x, float y, int r, int colore) const {
  const int cx = static_cast<int>(x * 3) - ox_, cy = static_cast<int>(y * 3) - oy_;
  for (const int o : {1, 0}) for (const int a : {-1, 1}) for (const int b : {-1, 1}) {
    const Colore c = ink(o ? 0 : colore);
    t.rettangolo(cx + a * r - (a > 0 ? 11 : 0) + o, cy + b * r + o, 12, 2, c);
    t.rettangolo(cx + a * r + o, cy + b * r - (b > 0 ? 11 : 0) + o, 2, 12, c);
  }
}

void Formicaio::richiamo(Tela& t, const Discesa& d, float x, float y) const {
  const Spedizione& s = d.stato();
  ombra(t, x, y + 8, 34, 9);
  incolla(t, segnali_[u(s.piano)], x, y, -1);
  const int cx = static_cast<int>(x * 3) - ox_, cy = static_cast<int>(y * 3) - oy_ - 14, r = 20 + tempo_ * 2 % 34;
  for (int g = -40; g <= 40; ++g) for (const int lato : {-1, 1})        // le onde del richiamo
    for (int k = 0; k < 2; ++k) t.pixel(cx + lato * static_cast<int>(std::cos(g * .0175) * (r + k)), cy + static_cast<int>(std::sin(g * .0175) * (r + k)), ink(ROSA));
  if (s.guardia && s.guardia->fase >= 0) {                              // qualcosa scava da sotto
    const double n = 9 + s.guardia->figura * 10;
    for (int i = 0; i < 28; ++i) {
      const double a = i * .2244 + tempo_ * .05, q = n + (i * 7 + tempo_) % 9;
      t.rettangolo(cx + static_cast<int>(std::cos(a) * q), cy + 14 + static_cast<int>(std::sin(a) * q), 3 + i % 4, 3 + i % 3, ink(i % 3 ? 5 : 3));
    }
  }
}

void Formicaio::fiamma(Tela& t, const Discesa& d, float hx, float hy) {
  const Spedizione& s = d.stato();
  if (!s.spara || getto_.empty()) return;
  const int eta = (s.ultimo_breve ? 4 : 7) - s.spara, n = static_cast<int>(getto_.size());
  const int testa = std::min(n, 4 + (eta + 1) * 5), coda = std::max(0, (eta - 4) * 5);
  for (const int strato : {0, 1, 2}) for (int k = coda * 3; k < testa * 3; ++k) {
    const int i = k / 3;
    const float f = static_cast<float>(k % 3) / 3, x0 = i ? static_cast<float>(gx(getto_[u(i - 1)])) : hx, y0 = i ? static_cast<float>(gy(getto_[u(i - 1)])) : hy;
    const float x = x0 + (static_cast<float>(gx(getto_[u(i)])) - x0) * f, y = y0 + (static_cast<float>(gy(getto_[u(i)])) - y0) * f;
    const int caso = (k * 7919 + tempo_ * 104729) >> 3, base = 5 + k * 14 / std::max(1, n * 3);
    const int r = strato == 0 ? base + 3 + (caso & 3) : strato == 1 ? base - 1 + (caso >> 2 & 3) : base / 2;
    const int cx = static_cast<int>(x * 3) - ox_ + (caso >> 4 & 7) - 3, cy = static_cast<int>(y * 3) - oy_ + (caso >> 7 & 7) - 3;
    for (int b = -r; b <= r; ++b) for (int a = -r; a <= r; ++a) {
      const int q = a * a + b * b;
      if (q <= r * r && (q < r * r / 2 || retino(cx + a, cy + b) > .45f)) t.pixel(cx + a, cy + b, ink(std::array{4, 6, 7}[u(strato)]));
    }
  }
  // lingue di fuoco e faville dove il getto finisce
  const int cima = getto_[u(testa - 1)], ax = gx(cima) * 3 - ox_, ay = gy(cima) * 3 - oy_;
  for (int k = 0; k < 46; ++k) {
    const double a = k * 2.39996 + tempo_ * .7, q = (k * 37 % 46) * (.35 + .1 * eta);
    const int r = std::max(1, 7 - k / 8 - eta / 2);
    t.disco(ax + static_cast<int>(std::cos(a) * q), ay + static_cast<int>(std::sin(a) * q) - eta * (k % 4), r, ink(k < 14 ? 4 : k < 30 ? 5 : 7));
  }
}

// ---- Quadro --------------------------------------------------------------------------------------------------------

void Formicaio::disegna(Tela& t, const Discesa& d, float f) {
  const Spedizione& s = d.stato();
  if (piano_ != s.piano) costruisci(d);
  const float hx = eroe_.x0 + (eroe_.x1 - eroe_.x0) * f, hy = eroe_.y0 + (eroe_.y1 - eroe_.y0) * f;
  ox_ = std::clamp(static_cast<int>(std::lround(hx * 3)) - LARGO / 2, 0, MW * 3 - LARGO);
  oy_ = std::clamp(static_cast<int>(std::lround(hy * 3)) - 246, -36, MH * 3 - ALTO + 96);      // il centro libero fra le due fasce

  const auto vede = [&](float x, float y, float bordo) { return x * 3 > static_cast<float>(ox_) - bordo && x * 3 < static_cast<float>(ox_ + LARGO) + bordo && y * 3 > static_cast<float>(oy_) - bordo && y * 3 < static_cast<float>(oy_ + ALTO) + bordo; };
  const auto dove = [](int i) { return std::pair{static_cast<float>(gx(i)), static_cast<float>(gy(i))}; };
  std::vector<Lume> lumi;
  const auto lume = [&](int cella, float forza) { const auto [x, y] = dove(cella); if (vede(x, y, 200)) lumi.push_back({x, y, forza}); };
  lume(d.meta(), 3.6f);
  if (s.piano) lume(d.grotta().punti[1], 3.9f + .4f * std::sin(static_cast<float>(tempo_) * .2f));
  if (d.segnale_attivo()) lume(s.segnale, 3.4f);
  for (const int k : s.kit) lume(k, 2.4f);
  if (s.spara) for (std::size_t i = 0; i < getto_.size(); i += 4) lume(getto_[i], 6.6f);
  illumina(d, hx, hy, lumi);

  for (int y = 0; y < ALTO; ++y) {
    Colore* r = t.riga(y);
    const int my = y + oy_;
    if (my < 0 || my >= MH * 3) { std::fill_n(r, LARGO, ink(0)); continue; }
    const auto* g = grande_.data() + static_cast<std::ptrdiff_t>(my) * MW * 3 + ox_;
    const float* l = luce_.data() + y / PASSO * LW;
    const float fy = static_cast<float>(y % PASSO) / PASSO;
    for (int x = 0; x < LARGO; ++x) {
      if (!g[x]) { r[x] = ink(0); continue; }
      const int i = x / PASSO;
      const float fx = static_cast<float>(x % PASSO) / PASSO;
      const float a = l[i] + (l[i + 1] - l[i]) * fx, b = l[i + LW] + (l[i + LW + 1] - l[i + LW]) * fx;
      float luce = a + (b - a) * fy;
      int c = g[x];
      const std::int8_t* w = pendio_.data() + (my / 3 * MW + (x + ox_) / 3) * 2;
      const std::size_t o = u(y / PASSO * LW + i);
      if (suolo(c)) {                                                   // rilievo: chi guarda la lampada si accende, il resto va in ombra
        const std::int8_t* h = ghiaia_.data() + ((my & 511) * 512 + ((x + ox_) & 511)) * 2;
        luce -= static_cast<float>(h[0] + w[0]) * versox_[o] + static_cast<float>(h[1] + w[1]) * versoy_[o];
        const int parete = std::abs(w[0]) + std::abs(w[1]);
        c = parete > 60 ? 17 : h[0] + h[1] > 60 ? 25 : 24;
      }
      r[x] = static_cast<Colore>(c * LUCI + std::clamp(static_cast<int>(luce + retino(x, y)), 0, LUCI - 1));
    }
  }
  // la pista indicata
  for (std::size_t i = 3; i < s.pista.size(); i += 4) {
    const auto [x, y] = dove(s.pista[i]);
    const int a = static_cast<int>(x * 3) - ox_, b = static_cast<int>(y * 3) - oy_;
    t.rettangolo(a - 1, b, 5, 5, ink(0)); t.rettangolo(a - 1, b - 1, 4, 4, ink((i / 4 + u(tempo_) / 3) % 5 ? 10 : 12));
  }
  for (const int k : s.kit) {
    const auto [x, y] = dove(k);
    const int a = static_cast<int>(x * 3) - ox_, b = static_cast<int>(y * 3) - oy_;
    ombra(t, x, y + 5, 22, 7);
    t.rettangolo(a - 17, b - 12, 34, 26, ink(8)); t.rettangolo(a - 16, b - 11, 32, 24, ink(9)); t.rettangolo(a - 16, b - 11, 32, 3, ink(10)); t.rettangolo(a - 16, b + 10, 32, 3, ink(8));
    t.rettangolo(a - 5, b - 16, 10, 5, ink(8)); t.rettangolo(a - 3, b - 14, 6, 3, ink(10));
    t.rettangolo(a - 9, b - 2, 18, 6, ink(12)); t.rettangolo(a - 3, b - 8, 6, 18, ink(12));
  }
  if (d.segnale_attivo()) { const auto [x, y] = dove(s.segnale); if (vede(x, y, 120)) richiamo(t, d, x, y); }
  if (s.piano) {                                                        // la regina e la sua guardiana
    const auto [x, y] = dove(d.grotta().punti[1]);
    if (vede(x, y, 200)) {
      ombra(t, x, y + 20, 92, 40);
      const float respiro = std::sin(static_cast<float>(tempo_) * .11f) * .7f;
      incolla(t, figure_.at("UANT/33"), x, y + respiro, 5);
      incolla(t, figure_.at("UANT/" + std::to_string(34 + std::array{0, 1, 2, 1}[u(tempo_ / 4 % 4)])), x + 16, y + 18, 5);
    }
  }
  for (const Formica& a : s.formiche) {
    const auto k = moti_.find(a.id);
    const auto [ax, ay] = dove(a.pos);
    float x = ax, y = ay;
    if (k != moti_.end()) {
      const Moto& m = k->second;
      const float q = std::clamp((static_cast<float>(tempo_ - m.da) + f) / 3, 0.f, 1.f);
      x = m.x0 + (m.x1 - m.x0) * q; y = m.y0 + (m.y1 - m.y0) * q;
    }
    if (!vede(x, y, 70)) continue;
    const bool ferma = k == moti_.end() || tempo_ - k->second.da > 4;
    ombra(t, x, y + 9, 44, 26);
    incolla(t, figure_.at("UANT/" + std::to_string(1 + 4 * a.dir + (ferma ? (tempo_ / 14 + a.id) % 2 : tempo_ / 2 % 3))), x, y, std::clamp(livello(x, y) + 1, 2, 5));
    if (a.sveglia) segno(t, x, y, 52, 14);
  }
  {
    const auto [x, y] = dove(d.meta());
    if (vede(x, y, 80)) segno(t, x, y, 60 + (tempo_ % 20 < 10 ? 0 : 4), s.devia ? static_cast<int>(ROSA) : 15);
  }
  fiamma(t, d, hx, hy);
  if (!s.immune || tempo_ % 4 < 2) {
    ombra(t, hx, hy + 4, 22, 14);
    incolla(t, tuta_[u(s.dir)][u(s.muove ? std::array{0, 2, 1, 2, 0, 3, 4, 3}[u(tempo_ % 8)] : 0)], hx, hy, -1);
  }
}

void Formicaio::carta(Tela& t, const Discesa& d, int x0, int y0, int w, int h, bool piccola) const {
  const Spedizione& s = d.stato();
  t.rettangolo(x0, y0, w, h, ink(0));
  if (pianta_.empty()) return;
  for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) {
    const int k = pianta_[u(y * (MH / 2) / h * (MW / 2) + x * (MW / 2) / w)];
    if (k) t.pixel(x0 + x, y0 + y, ink(k == 2 ? 9 : PARETE));
  }
  const int g = piccola ? 1 : 2;
  const auto punto = [&](int i, int c, int r) { t.rettangolo(x0 + gx(i) * w / MW - r, y0 + gy(i) * h / MH - r, 2 * r + 1, 2 * r + 1, ink(c)); };
  for (const int i : s.traccia) punto(i, 10, g / 2);
  for (std::size_t i = 0; i < s.pista.size(); i += 2) punto(s.pista[i], 12, 0);
  for (const int i : s.kit) { punto(i, 0, g + 1); punto(i, 12, g); }
  for (const Formica& a : s.formiche) if (esteso(s.piano) || lontano(a.pos, s.pos) < 155) punto(a.pos, 14, g);      // la portata del radar
  if (d.segnale_attivo()) { punto(s.segnale, 0, g + 2); punto(s.segnale, ROSA, g + 1); }
  punto(d.grotta().punti[s.armata ? 0 : 1], 0, g + 2); punto(d.grotta().punti[s.armata ? 0 : 1], 15, g + 1);
  punto(s.pos, 0, g + 2); punto(s.pos, tempo_ % 16 < 8 ? 13 : 11, g + 1);
  if (piccola) t.cornice(x0 + ox_ * w / (MW * 3), y0 + std::max(0, oy_) * h / (MH * 3), LARGO * w / (MW * 3), ALTO * h / (MH * 3), SPENTO);
}

void Formicaio::velo(Tela& t, int x0, int y0, int w, int h) {
  for (int y = std::max(0, y0); y < std::min(ALTO, y0 + h); ++y) for (int x = std::max(0, x0); x < std::min(LARGO, x0 + w); ++x) {
    Colore& c = t.riga(y)[x];
    c = c < 32 * LUCI ? static_cast<Colore>(c / LUCI * LUCI) : c == ink(0) ? c : static_cast<Colore>(NOTTE);
  }
}

void Formicaio::colori(Tavolozza& p, const Discesa& d) const {
  const Spedizione& s = d.stato();
  const auto& c = a_->immagine("grotta/tessere").colori;
  // ogni galleria ha la sua aria: ocra in alto, più fredda e viola sotto; quando la carica corre, tutto pulsa di rosso
  constexpr std::array<std::array<double, 3>, 6> ARIA{{{1.04, 1, .96}, {1, 1.03, 1}, {1.07, .97, .92}, {.98, 1, 1.07}, {.97, .91, 1.18}, {1.06, .88, 1.1}}};
  const double fretta = s.armata ? 1 - s.conto / (2400. + s.bonus * 150) : 0, polso = s.armata && !s.esito ? std::max(0.0, std::sin(tempo_ * (.2 + .35 * fretta))) * (.12 + .3 * fretta) : 0;
  const double male = s.immune > 28 ? .35 : 0;
  const auto k = [](double v) { return static_cast<std::uint32_t>(std::clamp(v, 0., 255.)); };
  for (std::size_t i = 0; i < 32; ++i) for (std::size_t l = 0; l < LUCI; ++l) {
    const auto& a = ARIA[u(s.grotta)];
    const std::array<double, 3> q = i == 17 ? std::array{132., 62., 46.} : i == 24 ? std::array{158., 78., 50.} : i == 25 ? std::array{188., 104., 64.} : std::array{c[i * 3] * 1., c[i * 3 + 1] * 1., c[i * 3 + 2] * 1.};
    const double z = FORZA[l], n = static_cast<double>(l);
    p[i * LUCI + l] = k(q[0] * z * a[0] * (1 + polso + male) + 8 + 40 * (polso + male) * z) << 16 | k((q[1] * z + 3 + n) * a[1] * (1 - polso - male)) << 8 | k((q[2] * (.24 + .15 * n) + 13) * a[2] * (1 - polso - male));
  }
  for (int i = 0; i < static_cast<int>(INCHIOSTRI.size()); ++i) p[ink(i)] = INCHIOSTRI[u(i)];
}
