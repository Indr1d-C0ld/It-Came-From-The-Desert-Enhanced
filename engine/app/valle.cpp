#include "app/valle.hpp"

#include <cmath>

#include "grafica/move.hpp"

using namespace grafica;
using namespace nucleo;

namespace {
std::size_t u(int i) { return static_cast<std::size_t>(i); }
constexpr int LUCI = 6;
constexpr Colore SABBIA = 192, NUVOLE = 195, VETRO = 199, FARO = 200, PNEUMATICO = 201, VERNICI = 202;     // 0..191: i 32 colori della valle per 6 luci
constexpr float GIRO = 6.2831853f;
std::uint32_t mischia(std::uint32_t x) { x ^= x >> 15; x *= 0x2c1b3c6du; x ^= x >> 12; x *= 0x297a2d39u; return x ^ x >> 15; }
float sorte(std::uint32_t x) { return static_cast<float>(mischia(x) >> 8) / 16777216.0f; }
float liscio(float a, float b, float x) { x = std::clamp((x - a) / (b - a), 0.f, 1.f); return x * x * (3 - 2 * x); }
Colore scurisci(Colore c, int quanto) { return c < 192 ? static_cast<Colore>(c / LUCI * LUCI + std::max(0, c % LUCI - quanto)) : c; }

// Scale2x: raddoppia arrotondando le diagonali, senza inventare colori
std::vector<std::uint8_t> raddoppia(const std::vector<std::uint8_t>& s, int w, int h) {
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

// Le strade principali, in pixel originali: ci passa il traffico
struct Strada_valle { std::vector<std::array<float, 2>> punti; };
const std::vector<Strada_valle>& strade() {
  const auto s = [](std::initializer_list<std::array<float, 2>> v) { Strada_valle r; for (const auto& p : v) r.punti.push_back({(20 + p[0] / 48) * 320, (20 + p[1] / 30) * 200}); return r; };
  static const std::vector<Strada_valle> S{s({{455, 160}, {455, 492}, {1900, 492}}), s({{215, 75}, {215, 282}, {590, 282}}), s({{455, 342}, {1900, 342}}), s({{743, 265}, {743, 400}}), s({{263, 282}, {263, 362}}), s({{71, -900}, {71, 72}, {215, 72}, {215, 282}, {455, 282}})};
  return S;
}
}  // namespace

const std::vector<Punto>& Valle::luoghi() {
  static const std::vector<Punto> L = [] {
    std::vector<Punto> v;
    for (const auto& [id, x, y] : {std::array{12, 125, 115}, {17, 461, 52}, {19, 941, 52}, {18, 268, 504}, {1, 260, 560}, {2, 62, 285}, {3, 362, 40}, {4, 601, 40}, {5, 793, 40}, {20, 195, 460}, {6, 575, 540}, {7, 275, 388}, {8, 288, 216}, {21, 790, 215}, {22, 758, 408},
                                   {23, 397, 290}, {25, 625, 262}, {26, 608, 163}, {27, 396, 495}, {28, 437, 155}, {29, 468, 253}, {31, 438, 253}, {30, 430, 304}, {35, 455, 282}, {34, 468, 290}, {24, 496, 294}, {39, 566, 398}})
      v.push_back({id, (20 + static_cast<float>(x) / 48) * SW, (20 + static_cast<float>(y) / 30) * SH});
    return v;
  }();
  return L;
}

Valle::Valle(const Archivio& a) : a_(&a), indici_(256, 0), rumore_(65536) {
  const Terra& t = a.terra();
  const Immagine& f = a.immagine("valle/tessere");
  for (std::size_t d = 0; d < t.disegni.size(); ++d) {
    indici_[t.disegni[d]] = static_cast<int>(d);
    std::vector<std::uint8_t> q(64000);
    for (int cx = 0; cx < 20; ++cx) for (int cy = 0; cy < 20; ++cy) {
      const int id = t.tessere[d * 400 + u(cx * 20 + cy)], ox = id / 18 * 16, oy = id % 18 * 10;
      for (int j = 0; j < 10; ++j) for (int i = 0; i < 16; ++i) q[u((cy * 10 + j) * 320 + cx * 16 + i)] = f.px[u((oy + j) * f.w + ox + i)] & 31;
    }
    piccoli_.push_back(std::move(q));
  }
  grandi_.resize(piccoli_.size());
  for (int passo = 64, i = 0; passo >= 4; passo /= 2, ++i) for (int y = 0; y < 256; ++y) for (int x = 0; x < 256; ++x) {
    const auto nodo = [&](int a1, int b1) { return sorte(static_cast<std::uint32_t>((b1 & (256 / passo - 1)) * 512 + (a1 & (256 / passo - 1)) + i * 262144 + 77)); };
    float fx = static_cast<float>(x % passo) / static_cast<float>(passo), fy = static_cast<float>(y % passo) / static_cast<float>(passo);
    fx = fx * fx * (3 - 2 * fx); fy = fy * fy * (3 - 2 * fy);
    const int gx = x / passo, gy = y / passo;
    rumore_[u(y * 256 + x)] += ((nodo(gx, gy) * (1 - fx) + nodo(gx + 1, gy) * fx) * (1 - fy) + (nodo(gx, gy + 1) * (1 - fx) + nodo(gx + 1, gy + 1) * fx) * fy) * std::array{.46f, .26f, .15f, .08f, .05f}[u(i)];
  }
  const auto ritaglia = [&](const std::string& nome) {
    const Immagine& m = a.immagine(nome);
    std::vector<std::uint8_t> q(m.px.size());
    for (std::size_t i = 0; i < q.size(); ++i) q[i] = m.px[i] == m.chiave ? 255 : static_cast<std::uint8_t>(m.px[i] & 31);
    return Figura{std::move(q), m.w, m.h};
  };
  // nell'originale le rotte delle formiche sono in quest'ordine: est, nord, nord-est, nord-ovest, sud, sud-est, sud-ovest, ovest
  for (const int gruppo : {1, 2, 0, 5, 4, 6, 7, 3}) for (int k = 1; k <= 3; ++k) {
    Figura g = ritaglia("ANTS/" + std::to_string(gruppo * 4 + k));
    formiche_.push_back({triplica(g.px, g.w, g.h), g.w * 3, g.h * 3});
  }
  biplano_ = ritaglia("PLAN/1");
  for (int k = 0; k < 3; ++k) { biplano_.px = raddoppia(biplano_.px, biplano_.w, biplano_.h); biplano_.w *= 2; biplano_.h *= 2; }
}

const std::vector<std::uint8_t>& Valle::grande(int disegno) const { return settore(indice(disegno)); }

const std::vector<std::uint8_t>& Valle::settore(int posto) const {
  const std::size_t i = u(posto);
  if (grandi_[i].empty()) grandi_[i] = triplica(piccoli_[i], SW, SH);
  return grandi_[i];
}

float Valle::nube(float x, float y) const {
  const float t = static_cast<float>(t_);
  return rumore(x * .16f + t * .10f, y * .16f + t * .035f) * .8f + rumore(x * .43f - t * .05f, y * .43f) * .2f;
}

// Il terreno: ogni pixel della lastra pesca nei settori triplicati; a scala 3, 1,5 e 1 il passo è intero e i pixel restano puliti
void Valle::terra(Lastra q, const Volo& f, const Vista& v) const {
  const double passo = 3.0 / v.scala, x0 = static_cast<double>(v.x) * 3 - q.w / 2 * passo, y0 = static_cast<double>(v.y) * 3 - q.h / 2 * passo;
  constexpr int LX = SW * 3, LY = SH * 3;
  std::vector<int> sx(u(q.w)), tx(u(q.w));
  for (int x = 0; x < q.w; ++x) { const int k = static_cast<int>(std::floor(x0 + x * passo)); sx[u(x)] = k < 0 ? -1 : k / LX; tx[u(x)] = ((k % LX) + LX) % LX; }
  // la luce, una cella ogni quattro pixel, in sedicesimi di livello
  const int cw = (q.w + 3) / 4;
  std::vector<int> luce(u(cw));
  struct Lume { float x, y; };
  std::vector<Lume> lumi;
  if (v.ora == notte) for (const Punto& p : luoghi()) if (std::abs(p.x - v.x) * v.scala < 700 && std::abs(p.y - v.y) * v.scala < 420) lumi.push_back({p.x, p.y});
  for (int y = 0; y < q.h; ++y) {
    if (y % 4 == 0) for (int c = 0; c < cw; ++c) {
      const float wx = static_cast<float>((x0 + (c * 4 + 2) * passo) / 3), wy = static_cast<float>((y0 + (y + 2) * passo) / 3);
      float l = (rumore(wx * .31f, wy * .31f) - .5f) * 1.1f;
      if (v.ora == notte) {
        l += 2.1f;
        for (const Lume& m : lumi) { const float d = ((wx - m.x) * (wx - m.x) + (wy - m.y) * (wy - m.y)) / 9200; if (d < 1) l += (1 - d) * (1 - d) * (1 - d) * (3.1f + 2.2f * rumore(wx * 1.7f, wy * 1.7f)); }
      } else l += 3.7f - 2.f * liscio(.55f, .66f, nube(wx, wy));
      luce[u(c)] = static_cast<int>(l * 16);
    }
    const int ky = static_cast<int>(std::floor(y0 + y * passo)), sy = ky < 0 ? -1 : ky / LY, ty = ((ky % LY) + LY) % LY;
    Colore* o = q.p + y * q.riga;
    for (int x = 0; x < q.w;) {
      const int s = sx[u(x)], cx = std::clamp(s, 0, VL - 1), cy = std::clamp(sy, 0, VL - 1);
      const bool fuori = cx != s || cy != sy;
      const std::uint8_t* riga = grande(fuori ? 127 : f.disegno(cy * VL + cx)).data() + ty * LX;
      for (; x < q.w && sx[u(x)] == s; ++x) {
        int l = (luce[u(x / 4)] + BAYER[u((y & 3) * 4 + (x & 3))]) >> 4;
        if (fuori) l -= 2;
        o[x] = static_cast<Colore>(riga[tx[u(x)]] * LUCI + std::clamp(l, 0, LUCI - 1));
      }
    }
  }
}

void Valle::incolla(Lastra q, const Figura& g, float cx, float cy, float scala, bool ombra) const {
  const float k = scala / 3;                                                             // le figure sono già triplicate
  const int w = static_cast<int>(static_cast<float>(g.w) * k), h = static_cast<int>(static_cast<float>(g.h) * k), x0 = static_cast<int>(std::floor(cx)) - w / 2, y0 = static_cast<int>(std::floor(cy)) - h / 2;
  for (int y = std::max(0, -y0); y < std::min(h, q.h - y0); ++y) for (int x = std::max(0, -x0); x < std::min(w, q.w - x0); ++x) {
    const auto c = g.px[u(std::min(g.h - 1, static_cast<int>(static_cast<float>(y) / k)) * g.w + std::min(g.w - 1, static_cast<int>(static_cast<float>(x) / k)))];
    if (c == 255) continue;
    Colore& o = q.p[(y0 + y) * q.riga + x0 + x];
    o = ombra ? scurisci(o, 2) : static_cast<Colore>(c * LUCI + std::max(2, o < 192 ? o % LUCI : 3));
  }
}

// Auto e camion sulle strade: avanti e indietro, ognuno col suo passo
void Valle::traffico(Lastra q, const Vista& v) const {
  int n = 0;
  for (const auto& s : strade()) for (int k = 0; k < 4; ++k, ++n) {
    float lungo = 0;
    for (std::size_t i = 1; i < s.punti.size(); ++i) lungo += std::abs(s.punti[i][0] - s.punti[i - 1][0]) + std::abs(s.punti[i][1] - s.punti[i - 1][1]);
    const float giro = std::fmod(static_cast<float>(t_) * (.9f + sorte(static_cast<std::uint32_t>(n)) * .8f) + sorte(static_cast<std::uint32_t>(n + 500)) * lungo * 2, lungo * 2);
    const bool torna = giro > lungo;
    float d = torna ? lungo * 2 - giro : giro;
    for (std::size_t i = 1; i < s.punti.size(); ++i) {
      const auto a = s.punti[i - 1], b = s.punti[i];
      const float tratto = std::abs(b[0] - a[0]) + std::abs(b[1] - a[1]);
      if (d > tratto) { d -= tratto; continue; }
      const int dx = (b[0] > a[0]) - (b[0] < a[0]), dy = (b[1] > a[1]) - (b[1] < a[1]), segno = torna ? -1 : 1;
      const float wx = a[0] + static_cast<float>(dx) * d - static_cast<float>(dy * segno) * 5, wy = a[1] + static_cast<float>(dy) * d + static_cast<float>(dx * segno) * 5;    // si tiene la destra
      const int lato = static_cast<int>(3.4f * v.scala), lunga = static_cast<int>((n % 3 ? 7.f : 11.f) * v.scala), w = dx ? lunga : lato, h = dx ? lato : lunga;
      const int px = q.w / 2 + static_cast<int>((wx - v.x) * v.scala), py = q.h / 2 + static_cast<int>((wy - v.y) * v.scala);
      if (px < -60 || py < -60 || px > q.w + 60 || py > q.h + 60) break;
      const auto quadro = [&](int x, int y, int ww, int hh, auto f) { for (int j = std::max(0, y); j < std::min(q.h, y + hh); ++j) for (int i2 = std::max(0, x); i2 < std::min(q.w, x + ww); ++i2) f(q.p[j * q.riga + i2]); };
      const auto tinta = [](Colore c) { return [c](Colore& o) { o = c; }; };
      quadro(px - w / 2 + 2, py - h / 2 + 2, w, h, [](Colore& o) { o = scurisci(o, 2); });
      quadro(px - w / 2 - 1, py - h / 2 - 1, w + 2, h + 2, tinta(PNEUMATICO));
      quadro(px - w / 2, py - h / 2, w, h, tinta(static_cast<Colore>(VERNICI + n % 5)));
      const int muso = std::max(2, lunga / 4), dietro = lunga / 2 - muso;                 // il parabrezza guarda dove si va
      quadro(dx ? px + dx * segno * dietro / 2 - muso / 4 : px - w / 2 + 1, dy ? py + dy * segno * dietro / 2 - muso / 4 : py - h / 2 + 1, dx ? std::max(1, muso / 2) : w - 2, dy ? std::max(1, muso / 2) : h - 2, tinta(VETRO));
      if (v.ora == notte) for (int g = 0; g < 26; ++g) {                                  // i fari
        const int gx = px + dx * segno * (lunga / 2 + g), gy = py + dy * segno * (lunga / 2 + g), largo = 1 + g / 4;
        quadro(dx ? gx : gx - largo, dx ? gy - largo : gy, dx ? 1 : largo * 2 + 1, dx ? largo * 2 + 1 : 1, [&](Colore& o) { if (o < 192) o = static_cast<Colore>(o / LUCI * LUCI + std::max(o % LUCI, 5 - g / 10)); });
        if (g < 2) quadro(dx ? gx : px - lato / 2, dx ? py - lato / 2 : gy, dx ? 1 : lato, dx ? lato : 1, tinta(FARO));
      }
      break;
    }
  }
}

// Il soggetto della fotografia: una colonna di formiche che gira intorno al segnale
void Valle::colonna(Lastra q, const Volo& f, const Vista& v) const {
  const float cx = centro_x(f.stato().bersaglio), cy = centro_y(f.stato().bersaglio);
  if (std::abs(cx - v.x) * v.scala > static_cast<float>(q.w) || std::abs(cy - v.y) * v.scala > static_cast<float>(q.h)) return;
  constexpr int N = 9;
  for (const bool ombra : {true, false}) for (int i = 0; i < N; ++i) {
    const auto posto = [&](float k) { const float a = k * GIRO; return std::array{cx + 104 * std::sin(a) + 14 * std::sin(a * 3), cy + 58 * std::sin(a * 2)}; };      // un otto un po' storto
    const float k = static_cast<float>(t_) * .0011f + static_cast<float>(i) / N;
    const auto a = posto(k), b = posto(k + .004f);
    const int verso = static_cast<int>(std::lround(std::atan2(b[0] - a[0], a[1] - b[1]) / GIRO * 8) + 8) % 8;
    const Figura& g = formiche_[u(verso * 3 + std::array{0, 1, 2, 1}[u((t_ / 3 + i) & 3)])];
    const float px = static_cast<float>(q.w) / 2 + (a[0] - v.x) * v.scala, py = static_cast<float>(q.h) / 2 + (a[1] - v.y) * v.scala, o = ombra ? 2.2f * v.scala : 0;
    incolla(q, g, px + (v.sera ? o : -o), py + o, v.scala * .8f, ombra);
  }
}

// Dove il passaggio costa tre soffia forte: strisce di sabbia che corrono verso est
void Valle::sabbia(Lastra q, const Volo& f, const Vista& v) const {
  const float mx = static_cast<float>(q.w) / 2 / v.scala, my = static_cast<float>(q.h) / 2 / v.scala;
  for (int sy = std::max(0, static_cast<int>((v.y - my) / SH)); sy < VL && static_cast<float>(sy * SH) < v.y + my; ++sy)
    for (int sx = std::max(0, static_cast<int>((v.x - mx) / SW)); sx < VL && static_cast<float>(sx * SW) < v.x + mx; ++sx) {
      const int p = sy * VL + sx;
      if (f.disegno(p) != Volo::RAFFICHE) continue;
      for (int i = 0; i < 90; ++i) {
        const auto s = static_cast<std::uint32_t>(p * 97 + i);
        const float corre = 5 + 6 * sorte(s + 7), lungo = 10 + 34 * sorte(s + 3), x = std::fmod(sorte(s) * SW + static_cast<float>(t_) * corre, static_cast<float>(SW)), y = sorte(s + 1) * SH + 3 * std::sin(x * .05f + static_cast<float>(i));
        const int px = q.w / 2 + static_cast<int>((static_cast<float>(sx * SW) + x - v.x) * v.scala), py = q.h / 2 + static_cast<int>((static_cast<float>(sy * SH) + y - v.y) * v.scala);
        if (py < 0 || py >= q.h) continue;
        const int fine = std::min(q.w, px + static_cast<int>(std::min(lungo, static_cast<float>(SW) - x) * v.scala));
        const auto c = static_cast<Colore>(SABBIA + i % 3);
        for (int k = std::max(0, px); k < fine; ++k) if (((k - px) * 4 / std::max(1, fine - px) + 1) > ((k * 7 + py) & 3)) q.p[py * q.riga + k] = c;    // la coda si sfrangia
      }
    }
}

void Valle::nuvole(Lastra q, const Vista& v) const {
  const float quota = liscio(2.f, 1.f, v.scala) * v.aria;
  if (quota <= .05f || v.ora == notte) return;
  for (int y = 0; y < q.h; y += 2) for (int x = 0; x < q.w; x += 2) {
    // stanno fra noi e il suolo: scorrono un po' più in fretta della loro ombra
    const float wx = v.x + 90 + static_cast<float>(x - q.w / 2) / v.scala * .86f, wy = v.y - 120 + static_cast<float>(y - q.h / 2) / v.scala * .86f;
    const float d = nube(wx, wy) - .63f;
    if (d <= 0) continue;
    const float piena = std::min(1.f, d * 11) * quota * .72f, lume = std::clamp((d - nube(wx - 12, wy - 12) + .63f) * 16 + d * 14 + .6f, 0.f, 3.f);
    for (int j = 0; j < 2; ++j) for (int i = 0; i < 2; ++i) if (y + j < q.h && x + i < q.w && piena > retino(x + i, y + j))
      q.p[(y + j) * q.riga + x + i] = static_cast<Colore>(NUVOLE + std::clamp(static_cast<int>(lume + retino(x + i + 1, y + j + 2)), 0, 3));
  }
}

// Il biplano gira davvero: si pesca nella figura originale ingrandita otto volte, con le ali accorciate dalla virata
void Valle::aereo(Lastra q, const Vista& v, bool ombra) const {
  const float se = std::sin(v.rotta), co = std::cos(v.rotta), stretta = std::max(.45f, std::cos(v.virata * .95f));
  const float bassa = 1.5f + .5f * v.aria, scala = ombra ? bassa * (.62f + .20f * v.scala / 3) * (1.35f - .35f * v.aria) : bassa * 1.35f, k = 8 / scala;
  const float dist = v.aria * (34 + 34 * (3 - v.scala)) + 3, ox = ombra ? (v.sera ? dist : -dist) : 0, oy = ombra ? dist * .9f : (1 - v.aria) * 2;
  const float cx = static_cast<float>(q.w) / 2 + ox, cy = static_cast<float>(q.h) / 2 + oy + (ombra ? 0 : v.aria * 1.6f * std::sin(static_cast<float>(t_) * .13f));
  const int r = static_cast<int>(26 * scala);
  for (int y = std::max(0, static_cast<int>(cy) - r); y < std::min(q.h, static_cast<int>(cy) + r); ++y) for (int x = std::max(0, static_cast<int>(cx) - r); x < std::min(q.w, static_cast<int>(cx) + r); ++x) {
    const float dx = static_cast<float>(x) + .5f - cx, dy = static_cast<float>(y) + .5f - cy, ala = dx * co + dy * se, coda = -dx * se + dy * co;
    const int tx = static_cast<int>(std::floor(ala / stretta * k)) + biplano_.w / 2, ty = static_cast<int>(std::floor(coda * k)) + biplano_.h / 2;
    Colore& o = q.p[y * q.riga + x];
    // il disco dell'elica
    const float ea = ala / scala, ec = (coda / scala + 11.5f) * 2.6f, giro = std::atan2(ec, ea) + static_cast<float>(t_) * 2.1f;
    if (!ombra && ea * ea + ec * ec < 46 && std::fmod(giro + 50, 1.5708f) < .6f && retino(x, y) < .34f) { o = static_cast<Colore>(NUVOLE + 1); continue; }
    if (tx < 0 || ty < 0 || tx >= biplano_.w || ty >= biplano_.h) continue;
    const auto c = biplano_.px[u(ty * biplano_.w + tx)];
    if (c == 255) continue;
    if (ombra) { o = scurisci(o, 2); continue; }
    // l'ala che si alza prende più luce
    const float l = (v.ora == notte ? 1.6f : 3.6f) + (v.sera ? -1.f : 1.f) * ala / (19 * scala) * v.virata * 2.2f;
    o = static_cast<Colore>(c * LUCI + std::clamp(static_cast<int>(l + retino(x, y)), 0, LUCI - 1));
  }
}

void Valle::disegna(Tela& t, const Volo& f, const Vista& v) const {
  Lastra q{t.riga(Y0), LARGO, Y1 - Y0, LARGO};
  terra(q, f, v);
  colonna(q, f, v);
  traffico(q, v);
  sabbia(q, f, v);
  aereo(q, v, true);
  nuvole(q, v);
  if (v.ora != notte) for (int i = 0; i < 9; ++i) {                                       // uno stormo che attraversa la valle con noi
    const float k = static_cast<float>(t_) * 1.7f, bx = std::fmod(k + static_cast<float>(i % 5) * 15 + v.x * .12f, 2600.f) - 500, by = 120 + static_cast<float>(std::abs(i - 4)) * 9 + 50 * std::sin(k * .002f) - v.y * .02f + 170;
    const int x = static_cast<int>(bx - static_cast<float>(std::abs(i - 4)) * 13), y = static_cast<int>(std::fmod(by, 420.f)), ala = std::array{0, 1, 2, 1}[u((t_ / 3 + i) & 3)];
    for (int d = 1; d <= 5; ++d) for (const int s : {-1, 1}) if (x + s * d >= 0 && x + s * d < q.w && y >= 4 && y < q.h - 4) q.p[(y - (d > 2 ? ala - 1 : 0)) * q.riga + x + s * d] = PNEUMATICO;
  }
  aereo(q, v, false);
}

std::vector<Colore> Valle::scatta(const Volo& f, float x, float y, const Vista& v) const {
  std::vector<Colore> r(u(FW * FH));
  Lastra q{r.data(), FW, FH, FW};
  Vista w = v;
  w.x = x; w.y = y; w.scala = 1;
  terra(q, f, w); colonna(q, f, w); traffico(q, w);
  return r;
}

void Valle::carta(Tela& t, const Volo& f, int x0, int y0, int cw, int ch) const {
  for (int p = 0; p < VN; ++p) {
    const auto& s = piccoli_[u(indice(f.disegno(p)))];
    const int x = x0 + p % VL * cw, y = y0 + p / VL * ch, l = f.costo(p) == 3 ? 5 : 3;
    for (int j = 0; j < ch; ++j) for (int i = 0; i < cw; ++i) t.pixel(x + i, y + j, static_cast<Colore>(s[u((j * SH / ch + SH / ch / 2) * SW + i * SW / cw + SW / cw / 2)] * LUCI + l));
  }
}

void Valle::colori(Tavolozza& p, int ora) const {
  const auto& c = a_->immagine("valle/tessere").colori;
  const auto rgb = [](float r, float g, float b) { const auto k = [](float v) { return static_cast<std::uint32_t>(std::clamp(v, 0.f, 255.f)); }; return k(r) << 16 | k(g) << 8 | k(b); };
  // per ogni ora: quanto resta di rosso, verde e blu all'ombra, e quanto in piena luce
  constexpr std::array<std::array<float, 6>, 4> LUCE{{{.30f, .27f, .46f, 1.12f, .92f, .80f}, {.36f, .36f, .46f, 1.10f, 1.10f, 1.02f}, {.30f, .20f, .38f, 1.22f, .86f, .62f}, {.10f, .13f, .30f, .34f, .42f, .74f}}};
  const auto& k = LUCE[u(ora)];
  const auto tinta = [&](float r, float g, float b, float f) { return rgb(r * (k[0] + (k[3] - k[0]) * f), g * (k[1] + (k[4] - k[1]) * f), b * (k[2] + (k[5] - k[2]) * f)); };
  for (std::size_t i = 0; i < 32; ++i) for (int l = 0; l < LUCI; ++l) {
    const float r = c[i * 3], g = c[i * 3 + 1], b = c[i * 3 + 2], f = static_cast<float>(l) / 5;
    // di notte i due livelli più alti sono la luce calda delle lampade
    p[i * LUCI + u(l)] = ora != notte ? tinta(r, g, b, f) : l < 4 ? rgb(r * (.10f + .07f * f) + 5, g * (.15f + .12f * f) + 6, b * (.30f + .45f * f) + 16 + 8 * f) : l == 4 ? rgb(r * .50f + 9, g * .40f + 8, b * .32f + 12) : rgb(r * 1.05f + 24, g * .86f + 18, b * .55f + 8);
  }
  const auto metti = [&](Colore i, float r, float g, float b) { p[i] = tinta(r, g, b, .9f); };
  metti(SABBIA, 216, 142, 92); metti(SABBIA + 1, 238, 176, 120); metti(SABBIA + 2, 196, 116, 72);
  metti(NUVOLE, 190, 178, 190); metti(NUVOLE + 1, 222, 210, 208); metti(NUVOLE + 2, 246, 236, 226); metti(NUVOLE + 3, 255, 252, 244);
  metti(VETRO, 120, 170, 190); p[FARO] = 0xfff2b8; metti(PNEUMATICO, 40, 30, 34);
  metti(VERNICI, 196, 60, 44); metti(VERNICI + 1, 74, 116, 140); metti(VERNICI + 2, 222, 206, 160); metti(VERNICI + 3, 92, 120, 66); metti(VERNICI + 4, 214, 150, 60);
}
