#include "app/medaglie.hpp"

#include <algorithm>
#include <limits>
#include <cmath>
#include <fstream>
#include <istream>
#include <functional>
#include <set>
#include <sstream>
#include <stdexcept>

using namespace grafica;

namespace {

constexpr int L = Medaglie::LATO;
constexpr double PI = 3.141592653589793;

// Venti scale di otto toni: scuro, medio, chiaro
enum Scala : int { SABBIA, CHITINA, ACCIAIO, ORO, BRONZO, ARGENTO, PLATINO, ROSSA, FUOCO, VERDE_, ACQUA_, NOTTE_, VIOLA_, CARTA_, LEGNO, PELLE, GOMMA, TRAMONTO, VETRO, CACTUS };
constexpr std::array<std::array<std::uint32_t, 3>, 20> SCALE{{{0x4a2c1c, 0xb9854c, 0xf8dc9c}, {0x1c0806, 0x7c2c14, 0xf09858}, {0x10161e, 0x5c6c7c, 0xe0ecf4}, {0x48240a, 0xc8881c, 0xfff0a0}, {0x2c1008, 0x9c5828, 0xf4b880},
    {0x20242e, 0x8c94a8, 0xffffff}, {0x0c2838, 0x58a8b8, 0xe8ffff}, {0x340808, 0xc0281c, 0xffa078}, {0x701404, 0xf87010, 0xfff8a8}, {0x08240e, 0x3c943c, 0xc8f890}, {0x042830, 0x1c9c9c, 0xb0fff0}, {0x04061a, 0x20306c, 0x8cb0ec},
    {0x180824, 0x6c3898, 0xe0a8f8}, {0x58442c, 0xd4bc8c, 0xfffbe4}, {0x200e06, 0x74421e, 0xd89c5c}, {0x4c2014, 0xc4805a, 0xfcd8b0}, {0x060608, 0x2a2a32, 0x8c8c9c}, {0x38103c, 0xd04c48, 0xffd078}, {0x0c1c30, 0x4c80a8, 0xd8f4ff}, {0x0c1c10, 0x3c6c34, 0x9cc864}}};

struct Punto { double x, y; };
struct Px { std::uint8_t scala = 0; float luce = 0; bool pieno = false; };

// Un oggetto si disegna su un foglio suo, nel suo sistema di coordinate; finito, prende contorno e ombra e si posa sull'icona
class Foglio {
 public:
  Foglio(std::vector<Px>& sotto, double x, double y, double k, double gradi, bool specchio) : sotto_(sotto), x_(x), y_(y), k_(k), c_(std::cos(gradi * PI / 180)), s_(std::sin(gradi * PI / 180)), f_(specchio ? -1 : 1) {}

  template <class F> void ogni(double cx, double cy, double raggio, F f) {       // f(x, y locali) -> luce, negativa se fuori
    const auto [px, py] = fuori(cx, cy);
    const double r = raggio * k_ + 1.5;
    for (int j = std::max(0, static_cast<int>(py - r)); j <= std::min(L - 1, static_cast<int>(py + r)); ++j)
      for (int i = std::max(0, static_cast<int>(px - r)); i <= std::min(L - 1, static_cast<int>(px + r)); ++i) {
        const double a = (i + .5 - x_) / k_, b = (j + .5 - y_) / k_;
        const auto [scala, luce] = f((a * c_ + b * s_) * f_, -a * s_ + b * c_);
        if (luce >= 0) foglio_[static_cast<std::size_t>(j * L + i)] = {static_cast<std::uint8_t>(scala), static_cast<float>(std::clamp(luce, 0., 1.)), true};
      }
  }
  void palla(double cx, double cy, double rx, double ry, int m, double lucido = .35) {
    ogni(cx, cy, std::max(rx, ry), [=, this](double x, double y) {
      const double u = (x - cx) / rx, v = (y - cy) / ry, q = u * u + v * v;
      return std::pair{m, q > 1 ? -1. : illumina(u, v, std::sqrt(1 - q), lucido)};
    });
  }
  void tubo(double x0, double y0, double x1, double y1, double r0, double r1, int m, double lucido = .2) {
    const double dx = x1 - x0, dy = y1 - y0, q = dx * dx + dy * dy;
    ogni((x0 + x1) / 2, (y0 + y1) / 2, std::sqrt(q) / 2 + std::max(r0, r1), [=, this](double x, double y) {
      const double t = q > 0 ? std::clamp(((x - x0) * dx + (y - y0) * dy) / q, 0., 1.) : 0, r = std::max(r0 + (r1 - r0) * t, .62 / k_), u = (x - x0 - dx * t) / r, v = (y - y0 - dy * t) / r, d = u * u + v * v;
      return std::pair{m, d > 1 ? -1. : illumina(u, v, std::sqrt(1 - d), lucido)};
    });
  }
  void lastra(double x0, double y0, double x1, double y1, int m, double luce = .55, double tondo = 1, double smusso = 1) {
    ogni((x0 + x1) / 2, (y0 + y1) / 2, std::hypot(x1 - x0, y1 - y0) / 2, [=, this](double x, double y) {
      const double u = std::max({x0 - x + tondo, x - x1 + tondo, 0.}), v = std::max({y0 - y + tondo, y - y1 + tondo, 0.});
      if (x < x0 || x > x1 || y < y0 || y > y1 || u * u + v * v > tondo * tondo + .01) return std::pair{m, -1.};
      double l = luce + (x0 + x1 - 2 * x) / (x1 - x0) * .05 + (y0 + y1 - 2 * y) / (y1 - y0) * .08;
      const double s = std::max(smusso, .8 / k_);
      if (smusso > 0) { if (y - y0 < s || x - x0 < s) l += .25; else if (y1 - y < s || x1 - x < s) l -= .25; }
      return std::pair{m, std::max(0., l)};
    });
  }
  void forma(const std::vector<Punto>& p, int m, double luce = .55, double cala = .25) {
    double x0 = 1e9, x1 = -1e9, y0 = 1e9, y1 = -1e9;
    for (const auto& q : p) { x0 = std::min(x0, q.x); x1 = std::max(x1, q.x); y0 = std::min(y0, q.y); y1 = std::max(y1, q.y); }
    ogni((x0 + x1) / 2, (y0 + y1) / 2, std::hypot(x1 - x0, y1 - y0) / 2, [&, m, luce, cala](double x, double y) {
      bool dentro = false;
      double vicino = 1e9, verso = 0;
      for (std::size_t i = 0, j = p.size() - 1; i < p.size(); j = i++) {
        if ((p[i].y > y) != (p[j].y > y) && x < (p[j].x - p[i].x) * (y - p[i].y) / (p[j].y - p[i].y) + p[i].x) dentro = !dentro;
        const double dx = p[j].x - p[i].x, dy = p[j].y - p[i].y, t = std::clamp(((x - p[i].x) * dx + (y - p[i].y) * dy) / std::max(1e-9, dx * dx + dy * dy), 0., 1.), ex = x - p[i].x - dx * t, ey = y - p[i].y - dy * t, d = std::hypot(ex, ey);
        if (d < vicino) { vicino = d; verso = d > 1e-6 ? (ex * .5 + ey * .8) / d : 0; }
      }
      if (!dentro) return std::pair{m, -1.};
      return std::pair{m, std::max(0., luce - (y - (y0 + y1) / 2) / std::max(1., y1 - y0) * cala + (vicino < 1.1 / k_ ? verso * .28 : 0))};
    });
  }
  void anello(double cx, double cy, double r, double s, int m) {
    ogni(cx, cy, r + s, [=, this](double x, double y) {
      const double d = std::hypot(x - cx, y - cy), q = (d - r) / std::max(s, .6 / k_);
      return std::pair{m, std::abs(q) > 1 ? -1. : illumina((x - cx) / std::max(d, .01) * q, (y - cy) / std::max(d, .01) * q, std::sqrt(1 - q * q), .3)};
    });
  }
  void linea(std::initializer_list<Punto> p, double r, int m) { for (auto a = p.begin(), b = a + 1; b != p.end(); ++a, ++b) tubo(a->x, a->y, b->x, b->y, r, r, m); }
  void punto(double x, double y, int m, double luce) { const auto [a, b] = fuori(x, y); const int i = static_cast<int>(std::floor(a)), j = static_cast<int>(std::floor(b)); if (i >= 0 && j >= 0 && i < L && j < L) foglio_[static_cast<std::size_t>(j * L + i)] = {static_cast<std::uint8_t>(m), static_cast<float>(luce), true}; }
  // Luce che si spande su quello che c'è sotto, a retino: senza contorno
  void bagliore(double cx, double cy, double r, int m, double forza = 1) {
    const auto [px, py] = fuori(cx, cy);
    for (int j = 0; j < L; ++j) for (int i = 0; i < L; ++i) {
      const double d = std::hypot(i + .5 - px, j + .5 - py) / (r * k_);
      if (d < 1 && (1 - d) * forza * 1.15 > retino(i, j)) { Px& q = sotto_[static_cast<std::size_t>(j * L + i)]; q = {static_cast<std::uint8_t>(m), static_cast<float>(std::clamp(.35 + (1 - d) * .6, 0., 1.)), true}; }
    }
  }
  void immagine(const Immagine& s, const std::vector<std::uint8_t>& colori, double lato) {                 // un ritratto vero, ridotto: ogni colore cerca il più simile
    const double q = std::max(s.w, s.h) / lato;
    ogni(0, 0, lato * .75, [&](double x, double y) {
      const int i = static_cast<int>(std::floor(x * q + s.w / 2.)), j = static_cast<int>(std::floor(y * q + s.h / 2.));
      if (i < 0 || j < 0 || i >= s.w || j >= s.h) return std::pair{0, -1.};
      const int v = s.px[static_cast<std::size_t>(j * s.w + i)];
      if (v == s.chiave || colori.size() < static_cast<std::size_t>(v) * 3 + 3) return std::pair{0, -1.};
      const auto* c = &colori[static_cast<std::size_t>(v) * 3];
      const int k = simile(c[0], c[1], c[2]);
      return std::pair{k / 8, (k % 8 + .5) / 8};
    });
  }
  void posa(bool contorno = true) {
    const auto pieno = [&](int i, int j) { return i >= 0 && j >= 0 && i < L && j < L && foglio_[static_cast<std::size_t>(j * L + i)].pieno; };
    for (int j = 0; j < L; ++j) for (int i = 0; i < L; ++i) {
      Px& q = sotto_[static_cast<std::size_t>(j * L + i)];
      const Px& p = foglio_[static_cast<std::size_t>(j * L + i)];
      if (p.pieno) { q = p; continue; }
      if (!contorno) continue;
      if (pieno(i - 1, j) || pieno(i + 1, j) || pieno(i, j - 1) || pieno(i, j + 1)) q = {GOMMA, .06f, true};
      else if (pieno(i - 1, j - 2) || pieno(i - 2, j - 2)) q.luce *= .55f;
    }
    foglio_.fill({});
  }
  static int simile(int r, int g, int b) {
    int k = 0; long meglio = std::numeric_limits<long>::max();
    for (std::size_t i = 0; i < Medaglie::colori().size(); ++i) {
      const auto c = Medaglie::colori()[i];
      const long dr = r - static_cast<int>(c >> 16), dg = g - static_cast<int>(c >> 8 & 255), db = b - static_cast<int>(c & 255), d = 3 * dr * dr + 5 * dg * dg + 2 * db * db;
      if (d < meglio) { meglio = d; k = static_cast<int>(i); }
    }
    return k;
  }

 private:
  Punto fuori(double x, double y) const { x *= f_; return {x_ + (x * c_ - y * s_) * k_, y_ + (x * s_ + y * c_) * k_}; }
  double illumina(double u, double v, double w, double lucido) const {      // la luce arriva da in alto a sinistra anche se l'oggetto è girato
    const double x = u * f_ * c_ - v * s_, y = u * f_ * s_ + v * c_, d = -x * .52 - y * .62 + w * .59;
    return std::max(.05, .2 + .62 * std::max(0., d) + (d > .9 ? lucido : 0));
  }
  std::vector<Px>& sotto_;
  std::array<Px, static_cast<std::size_t>(L) * L> foglio_{};
  double x_, y_, k_, c_, s_, f_;
};

using Oggetto = std::function<void(Foglio&, int)>;

std::vector<Punto> stella(double r, double dentro, int punte, double gira = -PI / 2) {
  std::vector<Punto> p;
  for (int i = 0; i < punte * 2; ++i) { const double a = gira + i * PI / punte, q = i % 2 ? r * dentro : r; p.push_back({q * std::cos(a), q * std::sin(a)}); }
  return p;
}

// Ogni oggetto sta in un quadrato di circa 24 per lato, centrato
const std::map<std::string, Oggetto>& oggetti() {
  static const std::map<std::string, Oggetto> O{
      {"formica", [](Foglio& f, int m) {
         const int c = m ? m : int{CHITINA};
         for (const double s : {-1., 1.}) { f.linea({{-1, 1}, {-4 + s * 2, -5}, {-7 + s * 3, 8}}, .55, c); f.linea({{2, 1}, {4 + s * 2, -4}, {6 + s * 3, 8}}, .55, c); }
         f.palla(8, -1, 6, 4.6, c, .5); f.tubo(-2, 0, 3, 0, 1.4, 1, c); f.palla(-1.5, 0, 3.2, 2.6, c); f.palla(-7.5, -1.5, 3.8, 3.3, c, .5);
         f.linea({{-9, -4}, {-11, -8}, {-13.5, -7}}, .4, c); f.linea({{-7, -4.5}, {-7.5, -9}, {-10, -10}}, .4, c); f.linea({{-10.5, 0}, {-13, 1}, {-11.5, 2.6}}, .7, c); f.palla(-8.6, -2.4, 1.1, 1.1, FUOCO, .6); }},
      {"muso", [](Foglio& f, int) {
         f.linea({{-4, -7}, {-7, -12}, {-12, -10}}, .7, CHITINA); f.linea({{4, -7}, {7, -12}, {12, -10}}, .7, CHITINA);
         f.palla(0, -1, 8.5, 8, CHITINA, .5); f.palla(-5, -3, 2.6, 3.2, FUOCO, .6); f.palla(5, -3, 2.6, 3.2, FUOCO, .6);
         f.linea({{-4, 5}, {-6, 9}, {-1, 11}}, 1.4, CHITINA); f.linea({{4, 5}, {6, 9}, {1, 11}}, 1.4, CHITINA); }},
      {"uovo", [](Foglio& f, int) { f.palla(0, 0, 6, 8, CARTA_, .4); f.tubo(-2, 3, 2, 1, .4, .4, SABBIA); }},
      {"corona", [](Foglio& f, int m) { const int c = m ? m : int{ORO}; f.forma({{-9, 5}, {-10, -5}, {-5, 0}, {0, -8}, {5, 0}, {10, -5}, {9, 5}}, c, .6); f.lastra(-9, 4, 9, 8, c, .6, 1); f.palla(0, 6, 1.4, 1.4, ROSSA); f.palla(-5, 6, 1.1, 1.1, ACQUA_); f.palla(5, 6, 1.1, 1.1, ACQUA_); }},
      {"fiamma", [](Foglio& f, int m) { const int c = m ? m : int{FUOCO}; f.forma({{0, -12}, {4, -6}, {5, -8}, {8, 0}, {8, 6}, {4, 11}, {-4, 11}, {-8, 6}, {-7, -1}, {-4, 1}, {-4, -6}}, c, .4, -.4); f.forma({{0, -4}, {4, 3}, {3, 9}, {-3, 9}, {-4, 3}}, c, .92, 0); }},
      {"goccia", [](Foglio& f, int) { f.forma({{0, -10}, {5, -1}, {5, 4}, {0, 8}, {-5, 4}, {-5, -1}}, VETRO, .5); f.palla(0, 3, 5.4, 5.4, VETRO, .5); }},
      {"estintore", [](Foglio& f, int) { f.linea({{0, -9}, {7, -9}, {8, 0}}, .9, GOMMA); f.tubo(0, -4, 0, 8, 4.6, 4.6, ROSSA, .4); f.lastra(-3, 0, 3, 4, CARTA_, .8, .5); f.lastra(-2, -11, 2, -7, ACCIAIO, .6); f.tubo(-1, -11, -6, -12, .9, .9, ACCIAIO); }},
      {"camion", [](Foglio& f, int m) { const int c = m ? m : int{ACQUA_}; f.lastra(-12, -3, 3, 4, c, .45); f.forma({{3, 4}, {3, -7}, {8, -7}, {10, -2}, {13, -1}, {13, 4}}, c, .6); f.forma({{4, -2}, {4, -6}, {7.5, -6}, {9, -2}}, VETRO, .8); f.lastra(-12, 4, 13, 6, GOMMA, .4, .5);
         for (const double x : {-7., 8.}) { f.palla(x, 6, 3.6, 3.6, GOMMA); f.palla(x, 6, 1.5, 1.5, ACCIAIO); } f.palla(12.6, 1, 1.2, 1.2, FUOCO, .6); }},
      {"auto", [](Foglio& f, int m) { const int c = m ? m : int{ROSSA}; f.forma({{-13, 4}, {-13, -1}, {-10, -2}, {-6, -7}, {3, -7}, {7, -2}, {13, -1}, {13, 4}}, c, .6); f.forma({{-8, -2}, {-5, -6}, {-1, -6}, {-1, -2}}, VETRO, .8); f.forma({{0, -2}, {0, -6}, {2.5, -6}, {5.5, -2}}, VETRO, .8); f.lastra(-13, 2, 13, 3.4, ARGENTO, .8, .3, 0);
         for (const double x : {-7.5, 7.5}) { f.palla(x, 4.5, 3.4, 3.4, GOMMA); f.palla(x, 4.5, 1.6, 1.6, ARGENTO); } f.forma({{-13, -1}, {-14, -5}, {-10, -2}}, c, .8); f.palla(12.4, 0, 1.2, 1.2, FUOCO, .6); }},
      {"biplano", [](Foglio& f, int) { f.lastra(-13, -8, 11, -5.4, ROSSA, .6, 1); f.linea({{-8, -5}, {-7, 3}}, .5, LEGNO); f.linea({{6, -5}, {6, 3}}, .5, LEGNO); f.tubo(-11, -1, 9, 0, 3.4, 1.4, SABBIA, .3); f.lastra(-12, 2.6, 9, 5, ROSSA, .5, 1); f.forma({{8, 0}, {13, -6}, {13, 1}}, ROSSA, .6); f.palla(-1, -4, 2, 2, LEGNO); f.palla(-13, -1, 1.6, 1.6, ACCIAIO); f.tubo(-14, -8, -14, 7, .7, .7, LEGNO); f.palla(-7, 8, 2, 2, GOMMA); }},
      {"carro", [](Foglio& f, int) { f.tubo(0, -5, 14, -7, 1.1, .9, CACTUS); f.palla(-1, -4, 6, 4, CACTUS, .1); f.forma({{-12, 3}, {-9, -2}, {9, -2}, {12, 3}}, CACTUS, .55); f.lastra(-13, 2, 13, 9, GOMMA, .5, 3.4); for (const double x : {-9., -3., 3., 9.}) f.palla(x, 5.5, 2.4, 2.4, ACCIAIO); f.palla(-3, -6, 1.6, 1, GOMMA); }},
      {"jet", [](Foglio& f, int) { f.forma({{-3, 0}, {10, 9}, {5, 9}, {-7, 2}}, ACCIAIO, .45); f.forma({{-3, 0}, {8, -9}, {4, -9}, {-6, -2}}, ACCIAIO, .7); f.tubo(-12, 0, 9, 0, 1, 2.2, ARGENTO, .3); f.palla(-5, -.8, 2.4, 1.3, VETRO, .6); f.forma({{6, 0}, {12, -5}, {11, 1}}, ACCIAIO, .7); f.palla(12, 0, 2, 1.4, FUOCO, .6); }},
      {"coltello", [](Foglio& f, int) { f.forma({{-1.8, 1}, {-1.8, -9}, {.4, -13}, {2, -8}, {2, 1}}, ARGENTO, .7); f.lastra(-4, 0, 4, 2.2, ORO, .6); f.tubo(0, 3, 0, 10, 1.9, 2.1, LEGNO); f.palla(0, 11, 1.9, 1.6, ORO); }},
      {"cuore", [](Foglio& f, int m) { const int c = m ? m : int{ROSSA}; f.forma({{-8.6, 0}, {8.6, 0}, {0, 10}}, c, .45); f.palla(-4.2, -2.4, 5, 5, c, .5); f.palla(4.2, -2.4, 5, 5, c, .2); }},
      {"scudo", [](Foglio& f, int m) { const int c = m ? m : int{ACCIAIO}; f.forma({{-9, -9}, {0, -11}, {9, -9}, {8, 3}, {0, 11}, {-8, 3}}, c, .6, .3); f.forma({{-6, -6}, {0, -8}, {0, 8}, {-5, 2}}, c, .85, .2); }},
      {"radio", [](Foglio& f, int) { f.linea({{6, -6}, {11, -13}}, .5, ARGENTO); f.lastra(-12, -7, 12, 8, LEGNO, .55, 3); f.lastra(-10, -5, 2, 6, SABBIA, .6, 1); for (int i = 0; i < 5; ++i) f.tubo(-9 + i * 2.4, -4, -9 + i * 2.4, 5, .35, .35, LEGNO); f.lastra(4, -5, 10, -1, FUOCO, .8, .5); f.palla(5.4, 3, 1.7, 1.7, ORO); f.palla(9.2, 3, 1.7, 1.7, ORO); }},
      {"microfono", [](Foglio& f, int) { f.tubo(0, 0, 0, 10, 1, 1, ACCIAIO); f.lastra(-6, 9, 6, 12, ACCIAIO, .5, 1.4); f.lastra(-5, -12, 5, 2, ARGENTO, .55, 4.5); for (const double y : {-8., -5., -2.}) f.lastra(-3.5, y, 3.5, y + 1, GOMMA, .3, .2, 0); }},
      {"antenna", [](Foglio& f, int) { f.linea({{-7, 12}, {0, -9}, {7, 12}}, .8, ROSSA); f.linea({{-5, 6}, {5, 6}}, .5, ARGENTO); f.linea({{-3.4, 1}, {3.4, 1}}, .5, ARGENTO); f.linea({{-5, 6}, {3.4, 1}}, .4, ARGENTO); f.linea({{-3.4, 1}, {1.6, -4}}, .4, ARGENTO); f.palla(0, -10, 1.9, 1.9, FUOCO, .6); }},
      {"onde", [](Foglio& f, int m) { const int c = m ? m : int{ACQUA_}; for (const double r : {5., 8.5, 12.}) for (const double s : {-1., 1.}) for (double a = -.7; a < .7; a += .16) f.tubo(s * r * std::cos(a), r * std::sin(a), s * r * std::cos(a + .16), r * std::sin(a + .16), .6, .6, c); }},
      {"nastro", [](Foglio& f, int m) { const int c = m ? m : int{ACCIAIO}; f.palla(0, 0, 11, 11, c, .1); f.anello(0, 0, 10.4, 1, c); for (int i = 0; i < 3; ++i) { const double a = i * 2 * PI / 3 - PI / 2; f.palla(6 * std::cos(a), 6 * std::sin(a), 2.8, 2.8, GOMMA, 0); } f.palla(0, 0, 2, 2, ARGENTO); }},
      {"telefono", [](Foglio& f, int m) { const int c = m ? m : int{GOMMA}; f.forma({{-9, 9}, {-6, -1}, {6, -1}, {9, 9}}, c, .6); f.palla(0, 4, 4, 4, CARTA_); f.palla(0, 4, 1.6, 1.6, c); f.linea({{-9, -3}, {-7, -6}, {7, -6}, {9, -3}}, 2, c); f.palla(-9.5, -3, 3, 2.4, c); f.palla(9.5, -3, 3, 2.4, c); }},
      {"lettera", [](Foglio& f, int m) { f.lastra(-11, -7, 11, 7, CARTA_, .75, .6); f.linea({{-10, -6}, {0, 2}, {10, -6}}, .5, SABBIA); f.palla(0, 2, 2.6, 2.6, m ? m : int{ROSSA}); }},
      {"foglio", [](Foglio& f, int m) { f.lastra(-8, -10, 8, 10, CARTA_, .75, .4); for (int i = 0; i < 5; ++i) f.lastra(-6, -7. + i * 3, i % 2 ? 3. : 6., -6. + i * 3, GOMMA, .4, 0, 0); if (m) { f.lastra(-3, 5, 6.5, 8.6, m, .5, .4); } }},
      {"giornale", [](Foglio& f, int) { f.lastra(-11, -10, 11, 10, CARTA_, .7, .3); f.lastra(-9, -8, 9, -4.6, GOMMA, .3, 0, 0); f.lastra(-9, -3, 0, 5, SABBIA, .35, 0, 0); for (int i = 0; i < 4; ++i) f.lastra(2, -3. + i * 2.3, 9, -2. + i * 2.3, GOMMA, .45, 0, 0); f.lastra(-9, 6.4, 9, 7.4, GOMMA, .45, 0, 0); }},
      {"libro", [](Foglio& f, int m) { const int c = m ? m : int{BRONZO}; f.lastra(-9, -11, 9, 11, c, .5, 1.4); f.lastra(-7.4, 8, 9, 10.4, CARTA_, .8, .3, 0); f.lastra(-9, -11, -6.4, 11, c, .3, .6); f.lastra(-4, -7, 6, -3, ORO, .7, .5); }},
      {"lente", [](Foglio& f, int) { f.tubo(4, 4, 11, 11, 1.8, 2.2, LEGNO); f.palla(-2, -2, 8, 8, VETRO, .5); f.anello(-2, -2, 8, 1.4, ORO); }},
      {"foto", [](Foglio& f, int m) { f.lastra(-9, -10, 9, 10, CARTA_, .85, .3); f.lastra(-7, -8, 7, 4, m ? m : int{NOTTE_}, .5, 0, 0); f.forma({{-7, 4}, {-7, 0}, {-3, -4}, {1, 0}, {4, -2}, {7, 1}, {7, 4}}, GOMMA, .5); f.palla(4, -5, 1.6, 1.6, CARTA_); }},
      {"macchina", [](Foglio& f, int) { f.lastra(-5, -9, 5, -4, ACCIAIO, .5); f.lastra(-11, -6, 11, 8, GOMMA, .55, 1.6); f.lastra(-11, -3, 11, -1.6, ARGENTO, .7, 0, 0); f.palla(0, 1.4, 5.6, 5.6, ARGENTO); f.palla(0, 1.4, 4, 4, NOTTE_, .7); f.lastra(6, -5.4, 9.6, -3.4, FUOCO, .9, .3); }},
      {"chiave", [](Foglio& f, int m) { const int c = m ? m : int{ORO}; f.anello(-6, 0, 4, 1.5, c); f.tubo(-2, 0, 11, 0, 1.2, 1.2, c); f.lastra(7, 0, 8.6, 5, c, .6, .2); f.lastra(10, 0, 11.6, 4, c, .6, .2); }},
      {"lampadina", [](Foglio& f, int) { f.bagliore(0, -2, 15, FUOCO, .7); f.palla(0, -3, 7, 7.4, FUOCO, .5); f.lastra(-3, 3, 3, 9, ACCIAIO, .6, .8); f.linea({{-2, 1}, {-1, -4}, {1, -4}, {2, 1}}, .4, ROSSA); }},
      {"torcia", [](Foglio& f, int) { f.bagliore(-11, 0, 12, FUOCO, .8); f.forma({{-7, -5}, {-2, -3}, {-2, 3}, {-7, 5}}, ACCIAIO, .6); f.tubo(-2, 0, 11, 0, 2.7, 2.7, GOMMA, .4); f.palla(-7, 0, 1.6, 5, FUOCO, .7); f.lastra(2, -3.4, 5, -2, ROSSA, .6, .3); }},
      {"lanterna", [](Foglio& f, int) { f.bagliore(0, 2, 16, FUOCO, .7); f.anello(0, -8, 4, .7, ACCIAIO); f.lastra(-5, -7, 5, -4, ROSSA, .6); f.lastra(-4.4, -4, 4.4, 6, FUOCO, .8, 1.6); f.tubo(0, 3, 0, -1, 1.4, .5, FUOCO, .9); f.lastra(-6, 6, 6, 10, ROSSA, .5); }},
      {"luna", [](Foglio& f, int) { f.palla(0, 0, 9, 9, CARTA_, .2); f.palla(-3, -2, 1.8, 1.6, SABBIA, 0); f.palla(3, 3, 2.4, 2, SABBIA, 0); f.palla(3, -4, 1.2, 1, SABBIA, 0); }},
      {"falce", [](Foglio& f, int) { std::vector<Punto> p; for (int i = 0; i <= 14; ++i) { const double a = .6 + i * (2 * PI - 1.9) / 14; p.push_back({9 * std::cos(a), 9 * std::sin(a)}); } for (int i = 14; i >= 0; --i) { const double a = .9 + i * (2 * PI - 2.4) / 14; p.push_back({3 + 7 * std::cos(a), -.8 + 7 * std::sin(a)}); } f.forma(p, CARTA_, .85, .1); }},
      {"stella", [](Foglio& f, int m) { f.forma(stella(11, .45, 5), m ? m : int{ORO}, .7, .35); }},
      {"sole", [](Foglio& f, int m) { const int c = m ? m : int{FUOCO}; f.bagliore(0, 0, 15, c, .8); f.palla(0, 0, 8, 8, c, .5); }},
      {"cactus", [](Foglio& f, int) { f.tubo(0, 11, 0, -9, 2.9, 2.6, CACTUS, .3); f.linea({{0, 3}, {-6, 2}, {-6, -4}}, 1.7, CACTUS); f.linea({{0, 0}, {6, -1}, {6, -7}}, 1.7, CACTUS); f.palla(0, -11, 1.4, 1.2, ROSSA); }},
      {"monte", [](Foglio& f, int m) { const int c = m ? m : int{TRAMONTO}; f.forma({{-14, 9}, {-6, -8}, {-2, -5}, {2, -9}, {14, 9}}, c, .45, .4); f.forma({{-6, -8}, {-2, -5}, {-3, 9}, {-10, 9}}, c, .75, .4); }},
      {"casa", [](Foglio& f, int m) { f.lastra(-9, -2, 9, 10, SABBIA, .55, .3); f.forma({{-12, -1}, {0, -11}, {12, -1}}, m ? m : int{ROSSA}, .5); f.lastra(-2.4, 3, 2.4, 10, LEGNO, .5, .3); f.lastra(-7.4, 1, -4, 5, FUOCO, .9, .2); f.lastra(4, 1, 7.4, 5, FUOCO, .9, .2); }},
      {"finestra", [](Foglio& f, int m) { f.lastra(-9, -11, 9, 11, LEGNO, .5, .6); f.lastra(-7, -9, 7, 9, m ? m : int{FUOCO}, .8, 0, 0); f.lastra(-.8, -9, .8, 9, LEGNO, .5, 0, 0); f.lastra(-7, -.8, 7, .8, LEGNO, .5, 0, 0); }},
      {"figura", [](Foglio& f, int m) { const int c = m ? m : int{GOMMA}; f.palla(0, -7, 3.6, 4, c, 0); f.lastra(-6, -11, 6, -9.4, c, .3, .6, 0); f.lastra(-3, -13, 3, -9, c, .4, .8, 0); f.forma({{-3, -4}, {3, -4}, {7, 0}, {7, 12}, {-7, 12}, {-7, 0}}, c, .4); }},
      {"croce", [](Foglio& f, int m) { const int c = m ? m : int{ROSSA}; f.lastra(-3.4, -10, 3.4, 10, c, .6, .4); f.lastra(-10, -3.4, 10, 3.4, c, .6, .4); f.lastra(-3, -3, 3, 3, c, .58, 0, 0); }},
      {"letto", [](Foglio& f, int) { f.lastra(-13, -7, -11, 9, ACCIAIO, .6, .6); f.lastra(11, -2, 13, 9, ACCIAIO, .6, .6); f.lastra(-11, 0, 11, 5, CARTA_, .8, 1); f.lastra(-3, -1.6, 11, 5, ACQUA_, .55, 1); f.palla(-7.6, -1.4, 3, 2, CARTA_); }},
      {"tanica", [](Foglio& f, int m) { const int c = m ? m : int{ROSSA}; f.forma({{-8, 10}, {-8, -5}, {-4, -9}, {8, -9}, {8, 10}}, c, .55); f.linea({{-2, -10}, {-2, -12}, {5, -12}, {5, -10}}, .9, c); f.tubo(-7, -8, -10, -11, 1.4, 1.2, ACCIAIO); f.linea({{-5, -3}, {5, 7}}, .8, c); f.linea({{5, -3}, {-5, 7}}, .8, c); }},
      {"attrezzo", [](Foglio& f, int) { f.tubo(-6, 6, 5, -5, 2, 2, ACCIAIO, .4); f.anello(-7, 7, 3.4, 1.6, ACCIAIO); f.anello(7, -7, 3.8, 1.8, ACCIAIO); f.palla(9, -9, 2.4, 2.4, GOMMA, 0); }},
      {"martello", [](Foglio& f, int) { f.tubo(0, -4, 0, 12, 1.3, 1.6, LEGNO); f.lastra(-8, -10, 6, -4, ACCIAIO, .55, 1); f.forma({{6, -10}, {11, -6}, {6, -4}}, ACCIAIO, .7); }},
      {"dinamite", [](Foglio& f, int) { for (const double x : {-4.4, 4.4, 0.}) { f.tubo(x, -5, x, 9, 2.6, 2.6, ROSSA, .3); } f.lastra(-7.2, 0, 7.2, 3, GOMMA, .5, .3); f.linea({{0, -7}, {2, -10}, {6, -11}}, .5, SABBIA); f.palla(7, -11.4, 2, 2, FUOCO, .7); }},
      {"mirino", [](Foglio& f, int m) { const int c = m ? m : int{ROSSA}; f.anello(0, 0, 9, .9, c); f.anello(0, 0, 4, .7, c); for (const double s : {-1., 1.}) { f.tubo(s * 13, 0, s * 6, 0, .7, .7, c); f.tubo(0, s * 13, 0, s * 6, .7, .7, c); } }},
      {"orologio", [](Foglio& f, int m) { f.palla(0, 0, 11, 11, m ? m : int{ORO}); f.palla(0, 0, 9, 9, CARTA_, 0); for (int i = 0; i < 12; ++i) f.punto(7.4 * std::cos(i * PI / 6), 7.4 * std::sin(i * PI / 6), GOMMA, .2); f.linea({{0, 0}, {0, -6}}, .7, GOMMA); f.linea({{0, 0}, {4, 2.4}}, .7, GOMMA); }},
      {"mappa", [](Foglio& f, int m) { f.forma({{-12, -7}, {-4, -10}, {-4, 7}, {-12, 10}}, CARTA_, .85, 0); f.forma({{-4, -10}, {4, -7}, {4, 10}, {-4, 7}}, CARTA_, .6, 0); f.forma({{4, -7}, {12, -10}, {12, 7}, {4, 10}}, CARTA_, .85, 0); f.linea({{-9, 4}, {-5, -2}, {1, 2}, {6, -3}}, .5, ROSSA); f.palla(8, -4, 1.9, 1.9, m ? m : int{ROSSA}); }},
      {"bandiera", [](Foglio& f, int m) { f.tubo(-7, -12, -7, 12, .9, .9, LEGNO); f.forma({{-6, -11}, {1, -9}, {10, -11}, {8, -5}, {10, 0}, {1, 1}, {-6, 0}}, m ? m : int{ROSSA}, .6); }},
      {"cartello", [](Foglio& f, int m) { f.tubo(0, 0, 0, 12, 1, 1, LEGNO); f.lastra(-12, -9, 12, 1, m ? m : int{VERDE_}, .5, 1.4); f.lastra(-9, -5.4, 5, -3, CARTA_, .9, .2, 0); f.forma({{4, -7.4}, {9.4, -4.2}, {4, -1}}, CARTA_, .9, 0); }},
      {"bussola", [](Foglio& f, int) { f.palla(0, 0, 11, 11, ORO); f.palla(0, 0, 9, 9, VETRO, .2); f.forma({{0, -8}, {2, 0}, {-2, 0}}, ROSSA, .7); f.forma({{0, 8}, {2, 0}, {-2, 0}}, CARTA_, .8); f.palla(0, 0, 1.3, 1.3, ORO); }},
      {"barile", [](Foglio& f, int m) { const int c = m ? m : int{BRONZO}; f.tubo(0, -6, 0, 6, 7, 7, c, .1); f.lastra(-7, -4.6, 7, -3, ACCIAIO, .6, 0, 0); f.lastra(-7, 3, 7, 4.6, ACCIAIO, .6, 0, 0); }},
      {"ruota", [](Foglio& f, int) { f.palla(0, 0, 11, 11, GOMMA, .1); for (int i = 0; i < 16; ++i) f.punto(9.6 * std::cos(i * PI / 8), 9.6 * std::sin(i * PI / 8), GOMMA, .95); f.lastra(-6.6, -6.6, 6.6, 6.6, ARGENTO, .72, 6.6, 0); for (int i = 0; i < 5; ++i) f.palla(4.4 * std::cos(i * 2 * PI / 5 - PI / 2), 4.4 * std::sin(i * 2 * PI / 5 - PI / 2), 1.2, 1.2, GOMMA, 0); f.palla(0, 0, 2, 2, ROSSA); }},
      {"volante", [](Foglio& f, int) { f.anello(0, 0, 9.6, 1.5, GOMMA); f.linea({{-9, 0}, {9, 0}}, 1.2, ACCIAIO); f.linea({{0, 0}, {0, 9}}, 1.2, ACCIAIO); f.palla(0, 0, 3, 3, ORO, .4); }},
      {"generatore", [](Foglio& f, int) { f.lastra(-12, -4, 12, 8, ACQUA_, .5, 1); f.tubo(-6, -4, -6, -10, 1.6, 1.6, ACCIAIO); f.palla(5, 2, 4.4, 4.4, ACCIAIO); f.palla(5, 2, 2, 2, GOMMA); f.lastra(-10, -1, -2, 1, GOMMA, .4, 0, 0); f.lastra(-10, 3, -2, 5, GOMMA, .4, 0, 0); }},
      {"fulmine", [](Foglio& f, int m) { f.forma({{2, -13}, {-7, 2}, {-1, 2}, {-3, 13}, {8, -3}, {1, -3}}, m ? m : int{FUOCO}, .85, .3); }},
      {"nuvola", [](Foglio& f, int m) { const int c = m ? m : int{ARGENTO}; f.palla(-6, 2, 5.4, 4.4, c, 0); f.palla(6, 2, 5.6, 4.2, c, 0); f.palla(0, -2, 6.6, 6, c, 0); f.lastra(-9, 2, 9, 6.4, c, .4, 2, 0); }},
      {"occhio", [](Foglio& f, int m) { f.forma({{-12, 0}, {-5, -6}, {5, -6}, {12, 0}, {5, 6}, {-5, 6}}, CARTA_, .85, .2); f.palla(0, 0, 5, 5, m ? m : int{ACQUA_}); f.palla(0, 0, 2.2, 2.2, GOMMA, .5); }},
      {"orecchio", [](Foglio& f, int) { f.forma({{-3, -10}, {4, -10}, {7, -5}, {6, 1}, {2, 5}, {1, 10}, {-3, 10}, {-5, 4}, {-6, -5}}, PELLE, .65); f.linea({{-2, -5}, {2, -6}, {3, -2}, {-1, 1}}, .9, CHITINA); }},
      {"stretta", [](Foglio& f, int) { f.tubo(-13, 3, -6, 1, 3.4, 3.2, NOTTE_); f.tubo(13, 3, 6, 1, 3.4, 3.2, ROSSA); f.tubo(-6, 1, 2, -1, 2.9, 2.7, PELLE); f.tubo(6, 1, -1, -1, 2.7, 2.4, PELLE); for (int i = 0; i < 4; ++i) f.tubo(-3. + i * 2, -2, -2. + i * 2, 3, .9, .9, PELLE); }},
      {"bocca", [](Foglio& f, int) { f.forma({{-11, 0}, {-4, -5}, {0, -3}, {4, -5}, {11, 0}, {5, 6}, {-5, 6}}, ROSSA, .6); f.forma({{-7, 0}, {0, -1}, {7, 0}, {3, 3}, {-3, 3}}, GOMMA, .2, 0); f.lastra(-4, -.6, 4, .8, CARTA_, .9, 0, 0); }},
      {"maschera", [](Foglio& f, int) { f.forma({{-12, -5}, {-4, -6}, {0, -3}, {4, -6}, {12, -5}, {9, 4}, {4, 5}, {0, 1}, {-4, 5}, {-9, 4}}, GOMMA, .55); f.palla(-5, -.6, 2.6, 1.7, CARTA_, 0); f.palla(5, -.6, 2.6, 1.7, CARTA_, 0); }},
      {"moneta", [](Foglio& f, int m) { const int c = m ? m : int{ORO}; f.palla(0, 0, 9, 9, c, .2); f.anello(0, 0, 7.6, .7, c); f.lastra(-1, -5, 1, 5, c, .9, .3); }},
      {"candela", [](Foglio& f, int) { f.bagliore(0, -8, 11, FUOCO, .8); f.lastra(-2.6, -3, 2.6, 9, CARTA_, .75, .8); f.forma({{0, -12}, {2, -6}, {0, -4}, {-2, -6}}, FUOCO, .9, 0); f.lastra(-7, 9, 7, 11, ORO, .6, .6); }},
      {"fiore", [](Foglio& f, int m) { f.tubo(0, 1, 0, 12, .7, .7, CACTUS); for (int i = 0; i < 6; ++i) f.palla(5 * std::cos(i * PI / 3), -4 + 5 * std::sin(i * PI / 3), 3, 3, m ? m : int{VIOLA_}); f.palla(0, -4, 2.8, 2.8, ORO); }},
      {"martelletto", [](Foglio& f, int) { f.tubo(-1, -1, 9, 9, 1.2, 1.4, LEGNO); f.tubo(-8, 1, 1, -8, 3.6, 3.6, LEGNO, .3); f.lastra(-11, 9, 1, 12, LEGNO, .5, .8); }},
      {"bilancia", [](Foglio& f, int) { f.tubo(0, -9, 0, 10, .9, .9, ORO); f.linea({{-9, -6}, {9, -8}}, .8, ORO); f.linea({{-9, -6}, {-12, 3}}, .3, ORO); f.linea({{-9, -6}, {-6, 3}}, .3, ORO); f.linea({{9, -8}, {6, 1}}, .3, ORO); f.linea({{9, -8}, {12, 1}}, .3, ORO); f.palla(-9, 4, 4, 1.8, ORO); f.palla(9, 2, 4, 1.8, ORO); f.lastra(-5, 9, 5, 11, ORO, .6, .5); }},
      {"cartella", [](Foglio& f, int m) { const int c = m ? m : int{SABBIA}; f.forma({{-11, -8}, {-4, -8}, {-2, -5}, {11, -5}, {11, 9}, {-11, 9}}, c, .5); f.lastra(-9, -4, 9, 6, CARTA_, .85, .2); f.lastra(-11, -1, 11, 9, c, .65, .6); }},
      {"piccone", [](Foglio& f, int) { f.tubo(-7, 9, 5, -6, 1.2, 1.4, LEGNO); f.linea({{-4, -10}, {4, -7}, {9, 0}, {10, 6}}, 1.6, ACCIAIO); }},
      {"casco", [](Foglio& f, int) { f.palla(0, 0, 10, 9, ORO, .4); f.lastra(-12, 3, 12, 6, ORO, .5, 1.4); f.lastra(-9, 6, 9, 11, GOMMA, .15, 1, 0); f.bagliore(0, -4, 7, FUOCO, .6); f.palla(0, -3, 3, 3, FUOCO, .7); }},
      {"pellicola", [](Foglio& f, int m) { f.lastra(-13, -8, 13, 8, GOMMA, .35, .4); for (int i = 0; i < 6; ++i) { f.lastra(-12. + i * 4.2, -7, -10. + i * 4.2, -5.4, CARTA_, .8, 0, 0); f.lastra(-12. + i * 4.2, 5.4, -10. + i * 4.2, 7, CARTA_, .8, 0, 0); } for (int i = 0; i < 3; ++i) f.lastra(-12. + i * 8.4, -4, -5. + i * 8.4, 4, m ? m : int{TRAMONTO}, .45 + i * .15, 0, 0); }},
      {"ciak", [](Foglio& f, int) { f.lastra(-11, -3, 11, 10, GOMMA, .45, .6); f.forma({{-11, -4}, {9, -11}, {10, -7.6}, {-10, -.6}}, CARTA_, .8, 0); for (int i = 0; i < 3; ++i) f.forma({{-8. + i * 6.4, -5}, {-5. + i * 6.4, -6}, {-5. + i * 6.4, -3}, {-8. + i * 6.4, -2}}, GOMMA, .2, 0); f.lastra(-8, 2, 8, 3, CARTA_, .8, 0, 0); f.lastra(-8, 6, 3, 7, CARTA_, .8, 0, 0); }},
      {"coppa", [](Foglio& f, int m) { const int c = m ? m : int{ORO}; f.anello(-7, -5, 3.4, 1, c); f.anello(7, -5, 3.4, 1, c); f.forma({{-8, -11}, {8, -11}, {6, 0}, {2, 4}, {-2, 4}, {-6, 0}}, c, .65); f.tubo(0, 3, 0, 8, 1.3, 1.3, c); f.lastra(-6, 7, 6, 11, LEGNO, .5, .5); }},
      {"timbro", [](Foglio& f, int m) { const int c = m ? m : int{ROSSA}; f.anello(0, 0, 10, .9, c); f.anello(0, 0, 7.4, .5, c); f.linea({{-4, 0}, {-1, 4}, {5, -4}}, 1.2, c); }},
      {"cometa", [](Foglio& f, int) { f.forma({{5, 5}, {12, -13}, {9, 1}}, FUOCO, .5, 0); f.forma({{-3, 2}, {13, -12}, {2, 8}}, TRAMONTO, .7, 0); f.palla(0, 5, 5.6, 5.6, FUOCO, .5); f.palla(-1, 6, 2.4, 2.4, CARTA_, .2); }},
      {"trave", [](Foglio& f, int) { for (int i = 0; i < 3; ++i) { f.lastra(-13, -7. + i * 6, 13, -3. + i * 6, LEGNO, .5, .4); f.punto(-11, -5. + i * 6, ACCIAIO, .9); f.punto(11, -5. + i * 6, ACCIAIO, .9); } f.linea({{-9, 11}, {-9, -11}}, 1.3, LEGNO); f.linea({{9, 11}, {9, -11}}, 1.3, LEGNO); }},
      {"sacchi", [](Foglio& f, int) { for (const auto& [x, y] : {Punto{-7, 6}, Punto{7, 6}, Punto{0, 6}, Punto{-4, 1}, Punto{4, 1}, Punto{0, -4}}) f.palla(x, y, 5, 3, SABBIA, .1); }},
      {"esca", [](Foglio& f, int) { f.bagliore(0, 0, 14, VERDE_, .6); f.palla(0, 3, 7, 5, VERDE_, .5); f.palla(-3, -2, 2.4, 2.4, VERDE_, .6); f.palla(3, -4, 1.8, 1.8, VERDE_, .6); f.palla(0, -8, 1.2, 1.2, VERDE_, .6); }},
      {"tana", [](Foglio& f, int) { f.palla(0, 5, 13, 6, SABBIA, .1); f.palla(0, 4, 7, 3.4, GOMMA, 0); f.palla(0, 5, 5, 2, NOTTE_, 0); }},
      {"numero", [](Foglio& f, int v) { const std::string s = std::to_string(v); const double w = static_cast<double>(s.size()) * 4 - 1; for (std::size_t k = 0; k < s.size(); ++k) { for (int y = 0; y < 5; ++y) { const int bit = (s[k] == '8' ? std::array{7, 5, 7, 5, 7} : s[k] == '0' ? std::array{7, 5, 5, 5, 7} : s[k] == '1' ? std::array{2, 6, 2, 2, 7} : s[k] == '2' ? std::array{7, 1, 7, 4, 7} : s[k] == '3' ? std::array{7, 1, 7, 1, 7} : s[k] == '4' ? std::array{5, 5, 7, 1, 1} : s[k] == '5' ? std::array{7, 4, 7, 1, 7} : s[k] == '6' ? std::array{7, 4, 7, 5, 7} : s[k] == '7' ? std::array{7, 1, 2, 2, 2} : std::array{7, 5, 7, 1, 7})[static_cast<std::size_t>(y)]; for (int x = 0; x < 3; ++x) if (bit >> (2 - x) & 1) f.lastra(-w / 2 + static_cast<double>(k) * 4 + x, y - 2.5, -w / 2 + static_cast<double>(k) * 4 + x + 1, y - 1.5, CARTA_, .95, 0, 0); } } }},
  };
  return O;
}

const std::map<std::string, int>& materiali() {
  static const std::map<std::string, int> M{{"sabbia", SABBIA}, {"chitina", CHITINA}, {"acciaio", ACCIAIO}, {"oro", ORO}, {"bronzo", BRONZO}, {"argento", ARGENTO}, {"platino", PLATINO}, {"rosso", ROSSA}, {"fuoco", FUOCO}, {"verde", VERDE_}, {"acqua", ACQUA_}, {"notte", NOTTE_}, {"viola", VIOLA_}, {"carta", CARTA_}, {"legno", LEGNO}, {"pelle", PELLE}, {"nero", GOMMA}, {"tramonto", TRAMONTO}, {"vetro", VETRO}, {"cactus", CACTUS}};
  return M;
}

// Lo sfondo della categoria, da 0 in alto a 1 in basso
Px sfondo(int cat, int x, int y) {
  const double v = static_cast<double>(y) / L, u = static_cast<double>(x) / L, duna = .7 + .05 * std::sin(u * 7 + cat) + .02 * std::sin(u * 17);
  const auto caso = [&](int k) { return static_cast<unsigned>((x * 7919 + y * 104729 + k * 31337) * 2654435761u) >> 24; };
  const auto p = [](int s, double l) { return Px{static_cast<std::uint8_t>(s), static_cast<float>(std::clamp(l, 0., 1.)), true}; };
  switch (cat) {
    case 0: return v > duna ? p(SABBIA, .5 - (v - duna) * .9) : p(TRAMONTO, .12 + v * 1.05);                                     // il caso: tramonto
    case 1: return v > duna ? p(CHITINA, .3 - (v - duna) * .6) : caso(1) > 251 ? p(FUOCO, .6) : p(ROSSA, .02 + v * .42);          // difesa: braci
    case 2: return v > duna ? p(SABBIA, .68 - (v - duna) * .8) : p(VETRO, .32 + v * .8);                                          // la valle: mezzogiorno
    case 3: return v > .8 ? p(LEGNO, .32) : p(VIOLA_, .12 + v * .42 + ((x / 5 + y / 5) % 2 ? .05 : 0));                           // il paese: carta da parati
    case 4: return y % 5 == 4 ? p(CARTA_, .3) : p(LEGNO, .26 + .1 * std::sin(u * 3 + v * 9));                                      // carte: la scrivania
    case 5: return v > duna ? p(NOTTE_, .1) : caso(2) > 250 ? p(CARTA_, .8) : p(NOTTE_, .1 + v * .5);                             // la notte: stelle
    case 6: return v > .74 ? p(ACCIAIO, .22 + ((x + y) % 8 < 4 ? .06 : 0)) : p(ACQUA_, .1 + v * .3);                              // azione: l'arena
    case 7: return p(CACTUS, .1 + .35 * (1 - std::hypot(u - .5, v - .5)) + ((x % 8 == 0 || y % 8 == 0) ? .12 : 0));                // raccolte: griglia
    default: return p(ROSSA, .1 + .3 * std::abs(std::sin(u * 14)) * (1 - v * .4));                                                // imprese: il sipario
  }
}

// La cornice: la forma dice la categoria, il metallo il grado
double bordo(int cat, double x, double y) {
  const double a = std::abs(x), b = std::abs(y);
  switch (cat % 9) {
    case 0: return std::hypot(x, y) - 23;
    case 1: return std::max({a - 20.5, -y - 21.5, a * .62 + y * .8 - 20.2});
    case 2: return std::max({b - 21, a * .866 + b * .5 - 21});
    case 3: return std::pow(std::pow(a, 4) + std::pow(b, 4), .25) - 22;
    case 4: return std::max({a - 21.5, b - 21.5, (a + b) * .7071 - 26});
    case 5: return (a + b) * .7071 * .55 + std::hypot(x, y) * .5 - 21;
    case 6: return std::max({a - 21.5, b - 21.5, (a + b) * .7071 - 22.5});
    case 7: return std::max(a - 21.5, b - 21.5);
    default: { const double t = std::atan2(y, x); return std::hypot(x, y) - 21.7 - 1.3 * std::cos(t * 12); }
  }
}

std::vector<std::string> taglia(const std::string& s, char c) {
  std::vector<std::string> v; std::string q; std::istringstream f(s);
  while (std::getline(f, q, c)) v.push_back(q);
  if (!s.empty() && s.back() == c) v.emplace_back();
  return v;
}
std::string pulisci(const std::string& s) { const auto a = s.find_first_not_of(" \r"), b = s.find_last_not_of(" \r"); return a == std::string::npos ? "" : s.substr(a, b - a + 1); }

}  // namespace

const std::array<std::uint32_t, Medaglie::COLORI>& Medaglie::colori() {
  static const auto C = [] {
    std::array<std::uint32_t, COLORI> o{};
    for (std::size_t s = 0; s < 20; ++s) for (std::size_t k = 0; k < 8; ++k) {
      const double t = static_cast<double>(k) / 7 * 2; const std::size_t i = t < 1 ? 0 : 1; const double r = t - static_cast<double>(i);
      std::uint32_t v = 0;
      for (const int b : {16, 8, 0}) v |= static_cast<std::uint32_t>(std::lround(((SCALE[s][i] >> b) & 255) * (1 - r) + ((SCALE[s][i + 1] >> b) & 255) * r)) << b;
      o[s * 8 + k] = v;
    }
    return o;
  }();
  return C;
}

Medaglie::Medaglie(const std::string& file, const Archivio& a, const std::vector<std::pair<std::string, std::string>>& aggiunte) : a_(&a) {
  std::ifstream f(file);
  if (!f) throw std::runtime_error("manca " + file);
  leggi(f, file, a, false);
  for (const auto& [nome, testo] : aggiunte) { std::istringstream q(testo); leggi(q, nome, a, true); }
}

// Una mod sceglie una delle nove categorie col suo nome italiano; una chiave che c'è già prende il posto di quella di prima
void Medaglie::leggi(std::istream& f, const std::string& file, const Archivio& a, bool aggiunta) {
  int riga = 0, categoria = -1;
  std::set<std::string> visti;
  for (std::string r; std::getline(f, r);) {
    ++riga;
    const auto guaio = [&](const std::string& s) { throw std::runtime_error(file + ", riga " + std::to_string(riga) + ": " + s); };
    if (pulisci(r).empty() || r[0] == '#') continue;
    const auto c = taglia(r, '\t');
    if (c[0] == "@" && aggiunta) {
      for (categoria = 0; categoria < CATEGORIE && (c.size() < 2 || categorie_[static_cast<std::size_t>(categoria)][0] != pulisci(c[1])); ++categoria) {}
      if (categoria == CATEGORIE) guaio("il gioco non ha questa categoria");
      continue;
    }
    if (c[0] == "@") {
      if (c.size() != 3 || ++categoria >= CATEGORIE) guaio("categoria di troppo o senza traduzione");
      categorie_[static_cast<std::size_t>(categoria)] = {pulisci(c[1]), pulisci(c[2])};
      continue;
    }
    if (c.size() != 9 || categoria < 0) guaio("servono nove colonne, dopo una categoria");
    const auto soglie = taglia(c[2], ','), it = taglia(c[3], '|'), en = taglia(c[4], '|'), scene = taglia(c[8], '|');
    if (soglie.empty() || soglie.size() > 4 || it.size() != soglie.size() || en.size() != soglie.size() || scene.size() != soglie.size()) guaio("a ogni soglia servono un nome italiano, uno inglese e un’icona");
    const bool una = c[1].starts_with("una:");
    const std::string misura = una ? c[1].substr(4) : c[1];
    if (!Annali::nota(misura)) guaio("misura sconosciuta: " + misura);
    if (c[0].empty() || c[0].find_first_of(" .") != std::string::npos) guaio("la chiave non può avere spazi né punti");
    if (aggiunta && !visti.contains(c[0] + ".1")) std::erase_if(v_, [&](const Obiettivo& o) { return o.id.substr(0, o.id.find('.')) == c[0]; });
    for (std::size_t i = 0; i < soglie.size(); ++i) {
      Obiettivo o;
      o.id = c[0] + "." + std::to_string(i + 1); o.categoria = categoria; o.gradi = static_cast<int>(soglie.size());
      o.grado = soglie.size() == 1 ? (c[7].empty() ? 2 : std::clamp(std::atoi(c[7].c_str()) - 1, 0, 3)) : static_cast<int>(i);
      o.in_una = una; o.misura = misura; o.soglia = std::atol(soglie[i].c_str());
      o.nome = {pulisci(it[i]), pulisci(en[i])}; o.scena = pulisci(scene[i]);
      for (std::size_t l = 0; l < 2; ++l) {                       // «{n}» è la soglia; «uno/molti» fra parentesi quadre sceglie il singolare
        std::string s = c[5 + l];
        for (std::size_t p; (p = s.find('[')) != std::string::npos;) { const auto m = s.find('/', p), q = s.find(']', p); if (m == std::string::npos || q == std::string::npos || m > q) guaio("parentesi"); s = s.substr(0, p) + (o.soglia == 1 ? s.substr(p + 1, m - p - 1) : s.substr(m + 1, q - m - 1)) + s.substr(q + 1); }
        if (const auto p = s.find("{n}"); p != std::string::npos) s.replace(p, 3, soglie[i]);
        o.che_cosa[l] = pulisci(s);
      }
      if (o.soglia <= 0 || o.nome[0].empty() || o.nome[1].empty() || (i && o.soglia <= v_.back().soglia) || !visti.insert(o.id).second) guaio("soglia, nome o chiave non validi");
      for (const auto& pezzo : taglia(o.scena, ';')) {
        std::istringstream q(pezzo); std::string n; q >> n;
        const auto due = n.find(':'); const std::string nome = n.substr(0, due), arg = due == std::string::npos ? "" : n.substr(due + 1);
        if (nome == "volto" || nome == "ritratto") { try { a.immagine(nome + "/" + arg); } catch (const std::out_of_range&) { guaio("viso sconosciuto: " + n); } }
        else if (!oggetti().contains(nome) || (!arg.empty() && nome != "numero" && !materiali().contains(arg))) guaio("oggetto sconosciuto: " + n);
      }
      v_.push_back(std::move(o));
    }
  }
  if (!aggiunta && (categoria != CATEGORIE - 1 || v_.empty())) throw std::runtime_error(file + ": mancano delle categorie");
}

long Medaglie::valore(const Obiettivo& o, const Annali::Conto& totali, const Annali::Conto& primati) const {
  const Annali::Conto& c = o.in_una ? primati : totali;
  const auto i = c.find(o.misura);
  return i == c.end() ? 0 : i->second;
}

Medaglie::Icona Medaglie::dipingi(const Obiettivo& o) const {
  std::vector<Px> s(static_cast<std::size_t>(L) * L);
  for (int y = 0; y < L; ++y) for (int x = 0; x < L; ++x) s[static_cast<std::size_t>(y * L + x)] = sfondo(o.categoria, x, y);
  for (const auto& pezzo : taglia(o.scena, ';')) {
    std::istringstream q(pezzo);
    std::string n, p; q >> n;
    std::vector<double> xy; double k = 1, gira = 0; bool specchio = false;
    while (q >> p) if (p[0] == '*') k = std::atof(p.c_str() + 1); else if (p[0] == '@') gira = std::atof(p.c_str() + 1); else if (p == "~") specchio = true; else xy.push_back(std::atof(p.c_str()));
    Foglio f(s, L / 2. + (xy.empty() ? 0 : xy[0]), L / 2. + (xy.size() < 2 ? 0 : xy[1]), k, gira, specchio);
    const auto due = n.find(':'); const std::string nome = n.substr(0, due), arg = due == std::string::npos ? "" : n.substr(due + 1);
    if (nome == "volto" || nome == "ritratto") f.immagine(a_->immagine(nome + "/" + arg), a_->immagine(nome == "volto" ? "volto/6" : nome + "/" + arg).colori, 34);
    else oggetti().at(nome)(f, arg.empty() ? 0 : nome == "numero" ? std::atoi(arg.c_str()) : materiali().at(arg));
    f.posa(nome != "numero");
  }
  constexpr std::array<int, 4> METALLO{BRONZO, ARGENTO, ORO, PLATINO};
  const int metallo = METALLO[static_cast<std::size_t>(o.grado)];
  Icona r;
  for (int y = 0; y < L; ++y) for (int x = 0; x < L; ++x) {
    const double u = x + .5 - L / 2., v = y + .5 - L / 2., d = bordo(o.categoria, u, v);
    Px p = s[static_cast<std::size_t>(y * L + x)];
    std::uint8_t& c = r[static_cast<std::size_t>(y * L + x)];
    if (d > .4) { c = 255; continue; }
    if (d > -.7) p = {GOMMA, .05f, true};
    else if (d > -3.7) {                                          // il metallo è un toro: la luce gira col bordo
      const double e = .5, gx = bordo(o.categoria, u + e, v) - bordo(o.categoria, u - e, v), gy = bordo(o.categoria, u, v + e) - bordo(o.categoria, u, v - e), m = std::max(.01, std::hypot(gx, gy)), t = (d + 2.2) / 1.5;
      const double l = -(gx * .55 + gy * .7) / m * t * .8 + std::sqrt(std::max(0., 1 - t * t)) * .62;
      p = {static_cast<std::uint8_t>(metallo), static_cast<float>(std::clamp(.24 + l * .72, .05, 1.)), true};
    } else if (d > -4.6) p.luce *= .35f;
    const double tono = p.luce * 7.999, base = std::floor(tono), resto = tono - base;
    const bool su = resto > .3 + retino(x, y) * .4;                // il retino solo a metà fra due toni: le facce restano pulite
    c = static_cast<std::uint8_t>(p.scala * 8 + std::min(7, static_cast<int>(base) + (su ? 1 : 0)));
  }
  // i chiodi del grado, in basso
  for (int g = 0; g <= o.grado; ++g) {
    const int cx = L / 2 + g * 6 - o.grado * 3, cy = o.categoria == 5 ? 42 : 44;
    for (int j = -2; j <= 2; ++j) for (int i = -2; i <= 2; ++i) if (std::abs(i) + std::abs(j) <= 2 && cy + j < L) r[static_cast<std::size_t>((cy + j) * L + cx + i)] = static_cast<std::uint8_t>(std::abs(i) + std::abs(j) == 2 ? GOMMA * 8 : metallo * 8 + (i < 1 && j < 1 ? 7 : 4));
  }
  return r;
}

const Medaglie::Icona& Medaglie::icona(std::size_t i) const {
  auto k = fatte_.find(i);
  if (k == fatte_.end()) k = fatte_.emplace(i, dipingi(v_.at(i))).first;
  return k->second;
}

void Medaglie::disegna(Tela& t, int px, int py, std::size_t i, int scala, bool spenta, const Tavolozza* p) const {
  const Icona& q = icona(i);
  std::array<Colore, 256> cambio{};
  std::array<bool, 256> fatto{};
  for (int y = 0; y < L; ++y) for (int x = 0; x < L; ++x) {
    const std::uint8_t v = q[static_cast<std::size_t>(y * L + x)];
    if (v == 255) continue;
    if (!fatto[v]) {
      fatto[v] = true;
      int k = v;
      if (spenta) k = GOMMA * 8 + std::array{1, 1, 2, 3, 4, 5, 6, 7}[v % 8];          // da ottenere: resta il rilievo, senza colore
      if (p) {
        const std::uint32_t c = colori()[static_cast<std::size_t>(k)]; long meglio = std::numeric_limits<long>::max();
        for (std::size_t j = 0; j < 256; ++j) { const long dr = static_cast<long>((*p)[j] >> 16 & 255) - static_cast<long>(c >> 16), dg = static_cast<long>((*p)[j] >> 8 & 255) - static_cast<long>(c >> 8 & 255), db = static_cast<long>((*p)[j] & 255) - static_cast<long>(c & 255), d = 3 * dr * dr + 5 * dg * dg + 2 * db * db; if (d < meglio) { meglio = d; k = static_cast<int>(j); } }
      }
      cambio[v] = static_cast<Colore>(k);
    }
    t.rettangolo(px + x * scala, py + y * scala, scala, scala, cambio[v]);
  }
}
