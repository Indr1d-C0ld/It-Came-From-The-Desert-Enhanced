#include "nucleo/fuga.hpp"

#include <algorithm>

namespace nucleo {
namespace {
constexpr int RONDE[2][2][6] = {{{0, 1, 2, 5, 4, 3}, {6, 7, 10, 11, 10, 9}}, {{0, 1, 4, 7, 6, 3}, {5, 8, 11, 10, 11, 8}}};
constexpr int ingresso(int piano) { return piano ? 4 : 9; }
}  // namespace

std::pair<int, int> Fuga::punto(int piano, int i) {
  constexpr int X[3]{166, 359, 600};
  const int y[4]{60, 180, piano ? 260 : 300, 420};
  return {X[i % 3], y[i / 3]};
}

bool Fuga::collegati(int piano, int i, int j) {
  const int a = std::min(i, j), b = std::max(i, j);
  if (a < 0 || b >= 12) return false;
  if (b - a == 3) return !(piano && a == 7);
  return b - a == 1 && a % 3 != 2 && a != 7 && !(piano && a == 3);
}

std::array<int, 2> Fuga::ronda(int fra) const {
  std::array<int, 2> o{};
  for (int i = 0; i < 2; ++i) {
    const int* r = RONDE[s_.piano][i];
    int da = (static_cast<int>(seme_ / (i ? 6u : 1u) % 6u) + i * 2 + s_.piano) % 6;
    if (r[da] == ingresso(s_.piano)) da = (da + 1) % 6;       // mai ad aspettarti sulla soglia
    o[static_cast<std::size_t>(i)] = r[(da + s_.turno + fra) % 6];
  }
  return o;
}

std::vector<int> Fuga::mosse() const {
  if (s_.esito) return {};
  std::vector<int> v{s_.pos};
  for (const int d : {-3, 1, 3, -1}) if (collegati(s_.piano, s_.pos, s_.pos + d)) v.push_back(s_.pos + d);
  return v;
}

// Fermato se una pattuglia arriva dove vai, o se la incroci a metà corridoio
bool Fuga::rischio(int j) const {
  const auto a = ronda(), b = ronda(1);
  for (std::size_t i = 0; i < 2; ++i) if (b[i] == j || (a[i] == j && b[i] == s_.pos)) return true;
  return false;
}

bool Fuga::muovi(int j) {
  const auto possibili = mosse();
  if (std::find(possibili.begin(), possibili.end(), j) == possibili.end()) return false;
  registro_.push_back(j - s_.pos);
  const bool visto = rischio(j);
  const bool fermo = s_.pos == j;
  s_.avviso = fermo ? Cenno::attesa : Cenno::cammina;
  s_.attese += fermo;
  s_.consiglio = -1;
  ++s_.turno; ++s_.mosse;
  if (visto) {
    s_.avviso = Cenno::preso;
    if (++s_.fermi == 2) s_.esito = -1;
    else { s_.pos = ingresso(s_.piano); s_.turno = 0; }
    return true;
  }
  s_.pos = j;
  if (!s_.piano) {
    if (j == 2 && !s_.tesserino) { s_.tesserino = true; s_.avviso = Cenno::tesserino; }
    if (j == 4 && s_.tesserino) { s_.piano = 1; s_.turno = 0; s_.avviso = Cenno::scale; }
  } else if (j == 0 && !s_.kit) { s_.kit = true; s_.avviso = Cenno::kit; }
  else if (j == 10) { s_.esito = s_.kit ? 2 : 1; s_.avviso = Cenno::uscita; }
  return true;
}

std::vector<int> Fuga::via(bool kit) const {
  struct Nodo { Fuga f; int prima, passo; };
  std::vector<Nodo> coda{{*this, -1, -1}};
  std::array<bool, 2 * 12 * 6 * 4> visto{};
  if (s_.esito) return {};
  for (std::size_t q = 0; q < coda.size(); ++q) {
    const Reparto s = coda[q].f.s_;
    if (s.esito == 2 || (s.esito == 1 && !kit)) {
      std::vector<int> v;
      for (int i = static_cast<int>(q); coda[static_cast<std::size_t>(i)].prima >= 0; i = coda[static_cast<std::size_t>(i)].prima) v.push_back(coda[static_cast<std::size_t>(i)].passo);
      return {v.rbegin(), v.rend()};
    }
    if (s.esito) continue;
    auto& gia = visto[static_cast<std::size_t>(((s.piano * 12 + s.pos) * 6 + s.turno % 6) * 4 + s.kit * 2 + s.tesserino)];
    if (gia) continue;
    gia = true;
    for (const int j : coda[q].f.mosse()) {
      if (coda[q].f.rischio(j)) continue;
      Fuga g = coda[q].f;
      g.registro_.clear();
      g.muovi(j);
      coda.push_back({std::move(g), static_cast<int>(q), j});
    }
  }
  return {};
}

bool Fuga::chiedi() {
  if (s_.esito || s_.consigli >= BIGLIETTI || s_.consiglio >= 0) return false;
  auto v = via(true);
  if (v.empty()) v = via(false);
  if (v.empty()) return false;
  ++s_.consigli;
  s_.consiglio = v.front();
  registro_.push_back(CONSIGLIO);
  return true;
}

bool Fuga::ripeti(const std::vector<int>& registro) {
  for (const int d : registro) if (!(d == CONSIGLIO ? chiedi() : muovi(s_.pos + d))) return false;
  return true;
}

std::string impronta(const Fuga& f) {
  const Reparto& s = f.stato();
  std::string o;
  const auto n = [&](int v) { o += std::to_string(v); o += ','; };
  for (const int v : {s.piano, s.pos, s.turno, s.mosse, static_cast<int>(s.kit), static_cast<int>(s.tesserino), s.esito, s.fermi, static_cast<int>(s.avviso)}) n(v);
  for (const int v : f.ronda()) n(v);
  for (const int j : f.mosse()) { n(j); n(f.rischio(j)); }
  return o;
}

}  // namespace nucleo
