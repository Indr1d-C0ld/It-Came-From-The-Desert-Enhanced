#include "app/stanza.hpp"

#include <algorithm>
#include <cmath>

using namespace grafica;
using namespace nucleo;

namespace {
std::size_t u(int i) { return static_cast<std::size_t>(i); }
constexpr int LUCI = 6, ROGO = 192, FUOCHI = 14, ACQUE = 206, FUMI = 212, SCHIUME = 220;                    // la tavolozza della stanza
constexpr std::array<std::uint32_t, FUOCHI> VAMPA{0x3a0f16, 0x5c1418, 0x861c18, 0xb02a16, 0xd23f14, 0xec5a14, 0xf97a1a, 0xff9826, 0xffb43a, 0xffcc56, 0xffe07c, 0xfff0a8, 0xfffad4, 0xffffff};
constexpr std::array<std::uint32_t, 6> ACQUA_{0x173a66, 0x255d9b, 0x428bbb, 0x7cdafa, 0xb4efff, 0xeefdff};
constexpr std::array<std::uint32_t, 8> NUBE{0x1c1822, 0x2a2430, 0x3a323e, 0x4d434c, 0x63565a, 0x7c6b69, 0x98827a, 0xb89e90};
constexpr std::array<std::uint32_t, 4> SPUMA{0x7f93a6, 0xb3c4cc, 0xdcebee, 0xffffff};
std::uint32_t mischia(std::uint32_t x) { x ^= x >> 15; x *= 0x2c1b3c6du; x ^= x >> 12; x *= 0x297a2d39u; return x ^ x >> 15; }
float sorte(std::uint32_t x) { return static_cast<float>(mischia(x) >> 8) / 16777216.0f; }
}  // namespace

Stanza::Stanza(const Archivio& a)
    : a_(&a), film_(a, "incendio"), muro_(triplica(a.immagine("fondo/28").px, 320, 200)), quadro_(muro_), sorgente_(64000), calore_(u(HW * HH)), nuovo_(u(HW * HH)), fumo_(u(FW * FH)),
      fumo2_(u(FW * FH)), luce_(u(FW * FH)), rumore_(65536) {
  for (int i = 0; i < ZONE; ++i) fiamme_.emplace_back(a, "incendio");
  // rumore morbido e ripetibile, 256x256
  for (int passo = 32, i = 0; passo >= 4; passo /= 2, ++i) for (int y = 0; y < 256; ++y) for (int x = 0; x < 256; ++x) {
    const auto nodo = [&](int a1, int b1) { return sorte(static_cast<std::uint32_t>((b1 & (256 / passo - 1)) * 512 + (a1 & (256 / passo - 1)) + i * 262144 + 9)); };
    float fx = static_cast<float>(x % passo) / static_cast<float>(passo), fy = static_cast<float>(y % passo) / static_cast<float>(passo);
    fx = fx * fx * (3 - 2 * fx); fy = fy * fy * (3 - 2 * fy);
    const int gx = x / passo, gy = y / passo;
    rumore_[u(y * 256 + x)] += ((nodo(gx, gy) * (1 - fx) + nodo(gx + 1, gy) * fx) * (1 - fy) + (nodo(gx, gy + 1) * (1 - fx) + nodo(gx + 1, gy + 1) * fx) * fy) * (i == 0 ? .4f : i == 1 ? .3f : i == 2 ? .2f : .1f);
  }
  const Immagine& m = a.immagine("FIRE/Gunhanda.win");
  std::vector<std::uint8_t> q(m.px.size());
  for (std::size_t i = 0; i < q.size(); ++i) q[i] = m.px[i] == m.chiave ? 255 : static_cast<std::uint8_t>(m.px[i] & 31);
  ferro_ = triplica(q, m.w, m.h);
  riparti();
}

void Stanza::riparti() {
  for (auto* v : {&calore_, &fumo_}) std::fill(v->begin(), v->end(), 0.f);
  std::fill(sorgente_.begin(), sorgente_.end(), std::uint8_t{0});
  livello_.fill(0); animata_.fill(0); nero_.fill(0);
  granelli_.clear();
  scosse_ = lampo_ = 0; gira_ = false;
  illumina(nullptr);
}

void Stanza::arreda(int pianta, int fondo) {
  p_ = &piante()[u(pianta)];
  if (const std::string f = "fondo/" + std::to_string(fondo); f != fondo_) { fondo_ = f; muro_ = triplica(a_->immagine(f).px, 320, 200); }
  riparti();
}

void Stanza::spruzza(float x, float y, int quanti, int tipo) {
  while (quanti-- && granelli_.size() < 1400) {
    const float a = caso() * 6.283f, f = caso();
    Granello g{x + (caso() - .5f) * 40, y + (caso() - .5f) * 16, std::cos(a) * f, std::sin(a) * f, 20, tipo};
    switch (tipo) {
      case 0: g.vx = (caso() - .5f) * 2.4f; g.vy = -2.5f - caso() * 4; g.vita = 22 + static_cast<int>(caso() * 40); break;
      case 1: g.vx *= 7; g.vy = g.vy * 3 - 4 * caso(); g.vita = 14 + static_cast<int>(caso() * 14); break;
      case 2: g.vx *= 1.4f; g.vy = -1 - caso() * 2.4f; g.vita = 24 + static_cast<int>(caso() * 26); break;
      case 3: g.vx *= 5; g.vy = g.vy * 3 - 2 * caso(); g.vita = 12 + static_cast<int>(caso() * 16); break;
      default: g.vx *= 9; g.vy *= 7; g.vita = 6 + static_cast<int>(caso() * 12);
    }
    granelli_.push_back(g);
  }
}

// Il calore sale di tre celle a passo, ondeggia col rumore, si allarga e si raffredda. Le fiamme originali lo riaccendono dal basso
void Stanza::brucia() {
  for (int y = 0; y < HH; ++y) {
    const int su = std::min(HH - 1, y + 3);
    const float* da = calore_.data() + su * HW;
    const float* n1 = rumore_.data() + ((y + t_ * 5) & 255) * 256;
    const float* n2 = rumore_.data() + ((y * 2 + t_ * 9) & 255) * 256;
    float* v = nuovo_.data() + y * HW;
    for (int x = 0; x < HW; ++x) {
      const int k = std::clamp(x + static_cast<int>((n1[x & 255] - .5f) * 13), 1, HW - 2);
      const float c = (da[k - 1] + da[k] * 2 + da[k + 1]) * .25f;
      v[x] = c > .02f ? std::max(0.f, c - .026f - n2[(x * 3) & 255] * .085f) : 0;
    }
  }
  std::swap(calore_, nuovo_);
  constexpr std::array<float, 4> FORZA{0, .40f, .66f, .92f};
  for (int y = 0; y < HH; ++y) {
    const std::uint8_t* s = sorgente_.data() + std::min(199, RIGA + y * 2 / 3) * 320;
    for (int x = 0; x < HW; ++x) if (const int k = s[x * 2 / 3]) { float& c = calore_[u(y * HW + x)]; c = std::max(c, FORZA[u(k)] * (.62f + .55f * rumore_[u(((y * 5 + t_ * 23) & 255) * 256 + ((x * 5) & 255))]) + .07f * caso()); }
  }
}

void Stanza::soffia(const Incendio* q) {
  const bool vento = q && q->stato().ventola;
  const float spinta = vento ? static_cast<float>(q->stato().verso) * 2.6f : 0, resta = vento ? .945f : .985f;
  for (int y = 0; y < FH; ++y) for (int x = 0; x < FW; ++x) {
    const float w = (rumore_[u(((y * 2 + t_ * 2) & 255) * 256 + ((x * 2 + t_) & 255))] - .5f) * 3.4f;
    const int k = static_cast<int>(std::lround(static_cast<float>(x) + w - spinta)), j = std::min(FH - 1, y + 1);
    const auto d = [&](int a, int b) { return a < 0 || a >= FW ? 0.f : fumo_[u(std::clamp(b, 0, FH - 1) * FW + a)]; };
    fumo2_[u(y * FW + x)] = ((d(k, j) * 4 + d(k - 1, j) + d(k + 1, j) + d(k, j - 1) + d(k, j + 1)) / 8) * resta;
  }
  std::swap(fumo_, fumo2_);
  if (!q) return;
  for (int i = 0; i < ZONE; ++i) {
    const float v = static_cast<float>(q->stato().fumo[u(i)]) / 12;
    if (v <= 0) continue;
    const float cx = static_cast<float>(sx(p_->x[u(i)])) / 4, cy = static_cast<float>(sy(p_->y[u(i)]) - Y0) / 4 - 9, rx = 9 + 15 * v, ry = 8 + 13 * v;
    for (int y = std::max(0, static_cast<int>(cy - ry)); y < std::min<int>(FH, static_cast<int>(cy + ry)); ++y) for (int x = std::max(0, static_cast<int>(cx - rx)); x < std::min<int>(FW, static_cast<int>(cx + rx)); ++x) {
      const float a = (static_cast<float>(x) - cx) / rx, b = (static_cast<float>(y) - cy) / ry, d = 1 - a * a - b * b;
      if (d <= 0) continue;
      const float n = rumore_[u(((y * 5 + t_ * 3) & 255) * 256 + ((x * 5 + i * 60) & 255))];
      float& f = fumo_[u(y * FW + x)];
      f = std::max(f, std::min(1.f, v * 1.45f) * std::min(1.f, d * 1.7f) * (.45f + n));
    }
  }
}

void Stanza::illumina(const Incendio* q) {
  struct Lume { float x, y, r, f; };
  std::vector<Lume> lumi;
  for (int i = 0; i < ZONE; ++i) if (const int h = livello_[u(i)])
    lumi.push_back({static_cast<float>(sx(p_->x[u(i)])) / 4, static_cast<float>(sy(p_->y[u(i)]) - Y0 - h * 16) / 4, 30 + static_cast<float>(h) * 11 + 5 * rumore_[u(((t_ * 11) & 255) * 256 + i * 31)], .5f + .1f * static_cast<float>(h)});
  const float base = (q ? 1.75f : 3.3f) + (lampo_ > 0 ? 2.f : 0.f);
  for (int y = 0; y < FH; ++y) for (int x = 0; x < FW; ++x) {
    const float a = static_cast<float>(x - FW / 2) / (FW / 2), b = static_cast<float>(y - FH / 2) / (FH / 2);
    float buio = 1;
    for (const Lume& l : lumi) {
      const float d = (static_cast<float>(x) - l.x) * (static_cast<float>(x) - l.x) + (static_cast<float>(y) - l.y) * (static_cast<float>(y) - l.y) * 1.35f;
      if (d < l.r * l.r) { const float k = 1 - d / (l.r * l.r); buio *= 1 - k * k * l.f * 1.25f > 0 ? 1 - k * k * l.f * 1.25f : 0; }
    }
    float v = base - .55f * (a * a + b * b * .6f) + 3.5f * (1 - buio);
    if (q) v -= fumo_[u(y * FW + x)] * .7f;
    for (int i = 0; i < ZONE; ++i) if (nero_[u(i)] > 0) {                 // la bruciatura: sale sul muro, sta bassa a terra
      const float r = 4 + nero_[u(i)] * 3.1f, dx = (static_cast<float>(x) - static_cast<float>(sx(p_->x[u(i)])) / 4) / r, dy = (static_cast<float>(y) - static_cast<float>(sy(p_->y[u(i)]) - Y0) / 4) / r, k = 1 - dx * dx - dy * dy * (dy < 0 ? .45f : 4.f);
      if (k > 0) v -= std::min(1.f, k * 1.8f) * (1.1f + nero_[u(i)] * .35f) * (.5f + rumore_[u(((y * 9) & 255) * 256 + ((x * 9) & 255))]);
    }
    luce_[u(y * FW + x)] = v;
  }
}

void Stanza::filma(int n) {
  if (!n) { riparti(); film_.ricomincia(); t_ = 0; }
  std::vector<std::uint8_t> q = a_->immagine("fondo/28").px;
  std::fill(sorgente_.begin(), sorgente_.end(), std::uint8_t{0});
  film_.passo([&](const Posa& k, const Immagine& s, int x, int y) {
    if (s.w == 320) return;
    if (s.chiave == 0 && *std::max_element(s.px.begin(), s.px.end()) <= 3) {
      for (int j = std::max(0, -y); j < std::min(s.h, 200 - y); ++j) for (int i = std::max(0, -x); i < std::min(s.w, 320 - x); ++i)
        if (const int v = s.px[u(j * s.w + i)] & 3) sorgente_[u((y + j) * 320 + x + i)] = static_cast<std::uint8_t>(v);
    } else dipingi(q, k, s, x, y);
  });
  quadro_ = triplica(q, 320, 200);
  if (n >= SCOPPIO) livello_[0] = std::min(5, 1 + (n - SCOPPIO) / 2);
  if (n == SCOPPIO) { lampo_ = 4; spruzza(static_cast<float>(sx(130)), static_cast<float>(sy(135)), 90, 0); }
}

void Stanza::passo(const Incendio* q, int mx, int my) {
  ++t_;
  if (lampo_) --lampo_;
  if (q) {
    const Stato_incendio& s = q->stato();
    std::fill(sorgente_.begin(), sorgente_.end(), std::uint8_t{0});
    const Pellicola& f = a_->pellicola("incendio");
    for (int i = 0; i < ZONE; ++i) {
      const std::size_t z = u(i);
      const int h = s.fuoco[z];
      const auto zx = static_cast<float>(sx(p_->x[z])), zy = static_cast<float>(sy(p_->y[z]));
      if (h != animata_[z]) {
        if (h) fiamme_[z].parti(f.entrata - static_cast<int>(f.risorse.size()) - 23 + h);                // FireA..FireE stanno a distanza fissa da PunkPrelude
        if (h < livello_[z]) spruzza(zx, zy - 20, 50, 2);
        livello_[z] = animata_[z] = h;
      }
      nero_[z] = std::max(nero_[z], nero_[z] + (static_cast<float>(h) - nero_[z]) * .03f);
      if (h) {
        fiamme_[z].passo([&](const Posa&, const Immagine& m, int x, int y) {
          for (int b = std::max(0, -y); b < std::min(m.h, 200 - y); ++b) for (int a = std::max(0, -x); a < std::min(m.w, 320 - x); ++a)
            if (const int v = m.px[u(b * m.w + a)] & 3) { auto& c = sorgente_[u((y + b) * 320 + x + a)]; c = std::max(c, static_cast<std::uint8_t>(v)); }
        }, p_->x[z], p_->y[z] + 4);
        if (caso() < .12f * static_cast<float>(h)) spruzza(zx, zy - 30 * static_cast<float>(h), 1 + h / 2, 0);
      }
    }
    // i getti che arrivano: schizzi o fiocchi
    for (const Getto& g : s.getti) if (g.eta >= 10) spruzza(static_cast<float>(sx(g.x)), static_cast<float>(sy(g.y - Incendio::BOCCA)), 14, g.schiuma ? 3 : 1);
    if (s.scosse > scosse_) { lampo_ = 7; spruzza(hx_ * 3, static_cast<float>(sy(static_cast<int>(hy_))) + 60, 120, 4); }
    scosse_ = s.scosse;
    if (s.corrente && t_ % 11 == 0) spruzza(static_cast<float>(sx(p_->x[u(s.presa)]) + 26), static_cast<float>(sy(p_->y[u(s.presa)])), 5, 4);
    gira_ = s.ventola;
    pale_ += gira_ ? .9f : 0;
    hx_ += (static_cast<float>(mx) - hx_) * .4f; hy_ += (static_cast<float>(my) - hy_) * .4f;
  }
  for (Granello& g : granelli_) {
    --g.vita; g.x += g.vx; g.y += g.vy;
    if (g.tipo == 1 || g.tipo == 3) g.vy += .55f;
    if (g.tipo == 0) g.vx += (caso() - .5f) * .9f;
    if (gira_ && (g.tipo == 0 || g.tipo == 2)) g.vx += static_cast<float>(q->stato().verso) * .35f;
  }
  std::erase_if(granelli_, [](const Granello& g) { return g.vita <= 0 || g.x < 0 || g.x >= LW || g.y < Y0 || g.y >= Y1; });
  brucia();
  soffia(q);
  illumina(q);
}

// Una scarica spezzata fra due punti
void Stanza::arco(Tela& t, int xa, int ya, int xb, int yb, std::uint32_t seme) const {
  const int n = std::max(3, static_cast<int>(std::hypot(xb - xa, yb - ya)) / 13);
  int px = xa, py = ya;
  for (int k = 1; k <= n; ++k) {
    const int s = k < n ? 13 : 0;
    const int x = xa + (xb - xa) * k / n + static_cast<int>((sorte(seme + static_cast<std::uint32_t>(k) * 7) - .5f) * 2 * static_cast<float>(s)), y = ya + (yb - ya) * k / n + static_cast<int>((sorte(seme + static_cast<std::uint32_t>(k) * 13 + 5) - .5f) * 1.6f * static_cast<float>(s));
    const int m = std::max({std::abs(x - px), std::abs(y - py), 1});
    for (int i = 0; i <= m; ++i) { const int a = px + (x - px) * i / m, b = py + (y - py) * i / m; if (b >= Y0 + 1 && b < Y1 - 2) { t.rettangolo(a - 1, b - 1, 3, 3, ACQUE + 3); t.pixel(a, b, ACQUE + 5); } }
    px = x; py = y;
  }
}

// Il ventilatore a piantana, dal lato da cui soffia
void Stanza::ventilatore(Tela& t, bool destra) const {
  const int cx = destra ? LW - 62 : 62, cy = 296, R = 50;
  const auto g = [](int k) { return static_cast<Colore>(FUMI + std::clamp(k, 0, 7)); };
  for (int y = cy; y < 440; ++y) { t.rettangolo(cx - 4, y, 9, 1, g(1)); t.rettangolo(cx - 3, y, 2, 1, g(6)); t.rettangolo(cx - 1, y, 3, 1, g(4)); }
  for (int j = -9; j <= 9; ++j) { const int w = static_cast<int>(38 * std::sqrt(1 - static_cast<float>(j * j) / 100)); t.rettangolo(cx - w, 440 + j, 2 * w, 1, g(j < -5 ? 6 : j < 0 ? 4 : 2)); }
  for (int j = -R; j <= R; ++j) for (int i = -R; i <= R; ++i) {
    const float d = std::hypot(static_cast<float>(i), static_cast<float>(j)), a = std::atan2(static_cast<float>(j), static_cast<float>(i));
    if (d > static_cast<float>(R)) continue;
    const int px = cx + i, py = cy + j;
    if (d > R - 4) { t.pixel(px, py, g(j < 0 ? 7 : 3)); continue; }
    const float p = std::fmod(a + 12.566f + pale_ + d * .012f, 2.0944f);                                    // tre pale
    if (d > 9 && d < R - 7 && p < 1.25f - d * .006f) { if (!gira_ || retino(px, py) < .72f) t.pixel(px, py, g(static_cast<int>(3 + p * 3.2f))); }
    if (static_cast<int>(d) % 12 == 0 || std::fmod(a + 6.2832f, .3927f) < 1.1f / std::max(6.f, d)) t.pixel(px, py, g(5 - (i + j > 0) * 2));
    if (d < 9) t.pixel(px, py, d < 7 && i + j < -4 ? g(7) : g(d < 7 ? 4 : 1));
  }
}

void Stanza::mano(Tela& t, const Incendio& q) const {
  const Stato_incendio& s = q.stato();
  const Immagine& m = a_->immagine("FIRE/Gunhanda.win");
  const int scatto = std::any_of(s.getti.begin(), s.getti.end(), [](const Getto& g) { return g.eta < 4; }) ? 7 : 0;
  const int tremo = s.stordito ? static_cast<int>(sorte(static_cast<std::uint32_t>(t_)) * 13) - 6 : 0;
  const int X = static_cast<int>(hx_ * 3) - m.ox * 3 + tremo, Y = Y0 + static_cast<int>((hy_ + Incendio::BOCCA - RIGA) * 3) - m.oy * 3 + scatto + static_cast<int>(std::sin(static_cast<float>(t_) * .07f) * 3);
  const int W = m.w * 3, H = m.h * 3;
  for (int j = std::max(0, Y0 - Y); j < std::min(H, Y1 - Y); ++j) for (int i = std::max(0, -X); i < std::min(W, LW - X); ++i) {
    const auto c = ferro_[u(j * W + i)];
    if (c == 255) continue;
    const int px = X + i, py = Y + j;
    const float l = std::min(4.4f, luce_[u(std::min(FH - 1, (py - Y0) / 4) * FW + px / 4)] * .55f + 1.7f);
    t.pixel(px, py, static_cast<Colore>(c * LUCI + std::clamp(static_cast<int>(l + retino(px, py)), 1, 5)));
  }
  if (!s.schiumogeno) return;
  // l'estintore: la bombola rossa davanti alla pistola, col manometro
  const int cx = X + W / 2, cy = Y + 6;
  const auto pieno = [&](int x, int y, int w, int h, int c) { const int y0 = std::max(y, Y0), y1 = std::min(y + h, Y1); if (y1 > y0) t.rettangolo(x, y0, w, y1 - y0, static_cast<Colore>(c)); };
  for (int j = 0; j < 150; ++j) {
    const float spalla = j < 26 ? std::sqrt(1 - static_cast<float>((26 - j) * (26 - j)) / 676.f) : 1;
    const int w = static_cast<int>(17 + 22 * spalla), y = cy + 34 + j;
    if (y < Y0 || y >= Y1) continue;
    for (int i = -w; i <= w; ++i) {
      const float n = static_cast<float>(i) / static_cast<float>(w), l = 1 - std::abs(n + .35f) * .95f;
      int c = ROGO + std::clamp(static_cast<int>(l * 5.2f + retino(cx + i, y)), 0, 5);
      if (j > 58 && j < 104 && std::abs(i) < 27) c = j < 62 || j > 100 || std::abs(i) > 24 ? FUMI + 1 : SCHIUME + (n > .3f ? 1 : 2);
      if (n < -.42f && n > -.55f && j > 14) c = ROGO + 7;
      t.pixel(cx + i, y, static_cast<Colore>(c));
    }
  }
  pieno(cx - 11, cy + 14, 22, 24, FUMI + 2); pieno(cx - 9, cy + 14, 5, 24, FUMI + 6); pieno(cx - 26, cy + 6, 52, 9, FUMI + 3); pieno(cx - 26, cy + 6, 52, 3, FUMI + 7);
  pieno(cx - 5, cy - 14, 10, 21, FUMI + 1); pieno(cx - 4, cy - 14, 3, 21, FUMI + 5); pieno(cx - 8, cy - 18, 16, 6, FUMI + 4);
  for (int k = 0; k < 3; ++k) { pieno(cx - 19 + k * 14, cy + 101, 10, 26, FUMI + 1); pieno(cx - 18 + k * 14, cy + 102, 8, 24, k < s.cariche ? ACQUE + 3 : FUMI + 2); if (k < s.cariche) pieno(cx - 18 + k * 14, cy + 102, 2, 24, ACQUE + 5); }
}

void Stanza::disegna(Tela& t, const Incendio* q, bool pistola) const {
  const auto& sfondo = q ? muro_ : quadro_;
  std::array<float, LW> l, f, h;
  // una riga di un campo a celle, interpolata ai pixel della tela
  const auto stendi = [](const std::vector<float>& c, int w, int alto, int lato, int y, std::array<float, LW>& o) {
    const float v = (static_cast<float>(y) + .5f) / static_cast<float>(lato) - .5f;
    const int a = std::clamp(static_cast<int>(std::floor(v)), 0, alto - 1), b = std::min(alto - 1, a + 1);
    const float k = std::clamp(v - static_cast<float>(a), 0.f, 1.f);
    const float *A = c.data() + a * w, *B = c.data() + b * w;
    float prima = A[0] * (1 - k) + B[0] * k;
    int x = lato / 2;
    for (int i = 0; i < x; ++i) o[u(i)] = prima;
    for (int i = 1; i < w; ++i) {
      const float poi = A[i] * (1 - k) + B[i] * k, d = (poi - prima) / static_cast<float>(lato);
      for (int j = 0; j < lato; ++j) o[u(x++)] = prima + d * (static_cast<float>(j) + .5f);
      prima = poi;
    }
    while (x < LW) o[u(x++)] = prima;
  };
  for (int y = 0; y < LH; ++y) {
    Colore* r = t.riga(Y0 + y);
    stendi(luce_, FW, FH, 4, y, l);
    stendi(fumo_, FW, FH, 4, y, f);
    stendi(calore_, HW, HH, 2, y, h);
    const float* su = fumo_.data() + std::max(0, y / 4 - 2) * FW;
    for (int x = 0; x < LW; ++x) {
      const float d = retino(x, Y0 + y);
      const std::size_t z = u(x);
      if (h[z] > .13f) {                                                  // il fuoco copre tutto
        const int c = static_cast<int>((h[z] - std::max(0.f, f[z] - .15f) * .62f) * 13.5f + d - .7f);              // dentro il fumo si vede solo il bagliore
        if (c >= 1) { r[x] = static_cast<Colore>(ROGO + std::min(FUOCHI - 1, c)); continue; }
      }
      if (f[z] * 1.12f > d + .06f) {                                      // il fumo prende luce dal fuoco e si scurisce dentro
        const float ombra = (f[z] - su[x / 4]) * 3.5f + l[z] * .95f + .6f - f[z] * 1.1f;
        r[x] = static_cast<Colore>(FUMI + std::clamp(static_cast<int>(ombra + retino(x + 2, y + 1)), 0, 7));
        continue;
      }
      // sopra le fiamme l'aria trema
      int k = x;
      if (h[z] > .015f && y > 1) k = std::clamp(x + static_cast<int>(std::sin(static_cast<float>(y + t_ * 7) * .16f) * 3), 0, LW - 1);
      r[x] = static_cast<Colore>(sfondo[u((RIGA * 3 + y) * LW + k)] * LUCI + std::clamp(static_cast<int>(l[z] + d), 0, 5));
    }
  }
  if (q) {
    const Stato_incendio& s = q->stato();
    for (int i = 0; i < ZONE; ++i) {
      const int zx = sx(p_->x[u(i)]), zy = sy(p_->y[u(i)]) + 12;
      if (s.bagnato[u(i)]) for (int j = -15; j <= 15; ++j) for (int k = -56; k <= 56; ++k) {                      // la pozza
        const float e = static_cast<float>(k * k) / 3136 + static_cast<float>(j * j) / 225, n = rumore_[u(((j * 7 + i * 40) & 255) * 256 + ((k * 3 + 128) & 255))];
        if (e + n * .7f > 1.05f || zy + j >= Y1) continue;
        const float onda = std::sin(static_cast<float>(k) * .11f + n * 17 + static_cast<float>(t_) * .09f) * std::cos(static_cast<float>(j) * .8f + n * 6 - static_cast<float>(t_) * .05f);
        if (onda > .8f) t.pixel(zx + k, zy + j, ACQUE + 4);
        else if (retino(zx + k, zy + j) < .25f + .04f * static_cast<float>(s.bagnato[u(i)])) t.pixel(zx + k, zy + j, static_cast<Colore>(ACQUE + (onda > .2f ? 2 : 1)));
      }
      if (s.schiuma[u(i)]) for (int k = 0; k < 14 + s.schiuma[u(i)] * 3; ++k) {                                  // il cumulo di schiuma
        const auto e = static_cast<std::uint32_t>(i * 1000 + k);
        const float a = (sorte(e) + sorte(e + 77777)) - 1;
        const int bx = zx + static_cast<int>(a * 62), by = zy + 6 - static_cast<int>(sorte(e + 5555) * 26 * (1 - std::abs(a))), br = 4 + static_cast<int>(sorte(e + 999) * 6);
        if (by + br + 2 >= Y1) continue;
        t.disco(bx, by + 1, br, SCHIUME); t.disco(bx, by, br - 1, SCHIUME + 1); t.disco(bx - 1, by - 1, std::max(1, br - 3), SCHIUME + 2); t.rettangolo(bx - br / 2, by - br / 2, 2, 2, SCHIUME + 3);
      }
    }
    const auto viva = q->tensione();
    const auto seme = static_cast<std::uint32_t>(t_ / 2 * 101);
    for (int i = 0; i < ZONE; ++i) if (viva[u(i)]) {
      const int zx = sx(p_->x[u(i)]), zy = sy(p_->y[u(i)]) + 8;
      if (i == s.presa && t_ % 22 < 8) { arco(t, zx + 18, zy, zx + 52, zy - 16, seme); arco(t, zx + 24, zy + 4, zx + 46, zy + 14, seme + 31); }
      if (t_ % 14 < 9) for (const int k : p_->vicine[u(i)]) if (k > i && viva[u(k)]) arco(t, zx, zy, sx(p_->x[u(k)]), sy(p_->y[u(k)]) + 8, seme + static_cast<std::uint32_t>(k) * 19);
    }
    if (s.ventola) ventilatore(t, s.verso < 0);
    if (pistola) mano(t, *q);
    // i getti in volo: escono dalla pistola, fanno un arco e rimpiccioliscono verso il fondo
    for (const Getto& g : s.getti) {
      const float testa = std::min(1.f, static_cast<float>(g.eta + 1) / 11), coda = std::max(0.f, testa - .75f);
      for (int k = 0; k < 190; ++k) {
        const auto e = static_cast<std::uint32_t>(k * 31 + g.x * 977 + g.y);
        const float c = coda + (testa - coda) * sorte(e), largo = 3 + 15 * c;
        const int x = sx(g.x) + static_cast<int>((sorte(e + 3) + sorte(e + 4) - 1) * largo + std::sin(static_cast<float>(t_) * .5f + c * 9) * 1.5f), y = sy(g.y - Incendio::BOCCA) + static_cast<int>((1 - c) * 62 - 4 * c * (1 - c) * 74 + (sorte(e + 6) - .5f) * largo * .7f);
        const int lato = 1 + static_cast<int>((1 - c) * 4 * sorte(e + 8));
        if (y >= Y0 && y + lato < Y1) t.rettangolo(x, y, lato, lato + 1, static_cast<Colore>(g.schiuma ? SCHIUME + 1 + k % 3 : ACQUE + 2 + k % 4));
      }
    }
  }
  for (const Granello& g : granelli_) {
    const int x = static_cast<int>(g.x), y = static_cast<int>(g.y);
    if (y < Y0 || y > Y1 - 4) continue;
    switch (g.tipo) {
      case 0: t.rettangolo(x, y, g.vita > 24 ? 2 : 1, 2, static_cast<Colore>(ROGO + std::clamp(4 + g.vita / 5, 3, 11))); break;
      case 1: t.rettangolo(x, y, 2, 2, static_cast<Colore>(ACQUE + 2 + (g.vita & 3))); break;
      case 2: { const int k = 7 - g.vita / 8; for (int j = -k; j <= k; ++j) for (int i = -k; i <= k; ++i) if (i * i + j * j <= k * k && y + j >= Y0 && y + j < Y1 && retino(x + i, y + j) < static_cast<float>(g.vita) / 80) t.pixel(x + i, y + j, SCHIUME + 1); break; }
      case 3: t.rettangolo(x, y, 3, 3, static_cast<Colore>(SCHIUME + 1 + (g.vita & 1))); break;
      default: t.rettangolo(x, y, 2, 2, static_cast<Colore>(g.vita & 1 ? ACQUE + 5 : ROGO + 11));
    }
  }
}

void Stanza::colori(Tavolozza& p) const {
  const auto& c = a_->immagine(fondo_).colori;
  const auto rgb = [](float r, float g, float b) { const auto k = [](float v) { return static_cast<std::uint32_t>(std::clamp(v, 0.f, 255.f)); }; return k(r) << 16 | k(g) << 8 | k(b); };
  for (std::size_t i = 0; i < 32; ++i) for (int l = 0; l < LUCI; ++l) {
    const float k = static_cast<float>(l - 1) * 1.5f, r = c[i * 3], g = c[i * 3 + 1], b = c[i * 3 + 2];
    p[i * LUCI + u(l)] = l ? rgb(r * (.40f + .135f * k) + 9 * k, g * (.38f + .11f * k) + 3 * k, b * (.52f - .005f * k) + 7) : rgb(r * .16f + 6, g * .14f + 4, b * .17f + 8);
  }
  std::copy(VAMPA.begin(), VAMPA.end(), p.begin() + ROGO);
  std::copy(ACQUA_.begin(), ACQUA_.end(), p.begin() + ACQUE);
  std::copy(NUBE.begin(), NUBE.end(), p.begin() + FUMI);
  std::copy(SPUMA.begin(), SPUMA.end(), p.begin() + SCHIUME);
}
