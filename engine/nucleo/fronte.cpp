#include "nucleo/fronte.hpp"

#include <algorithm>
#include <unordered_map>

namespace nucleo {
namespace {
std::size_t u(int i) { return static_cast<std::size_t>(i); }
int persi(const Stato_fronte& s) { return static_cast<int>(std::count(s.corazza.begin(), s.corazza.end(), 0)); }
bool lecito(const Stato_fronte& s, int o) { return !s.esito && o >= 0 && o < 6 && s.corazza[u(o % 3)] && !s.linee[u(o % 3)].empty() && (o < 3 || s.jet); }

// Il turno intero: tiro, morsi, avanzata, rinforzi. mordono: quante formiche hanno colpito ogni carro
void turno(Stato_fronte& s, int o, std::array<int, 3>* mordono = nullptr) {
  auto& mira = s.linee[u(o % 3)];
  if (o >= 3) { --s.jet; mira.clear(); } else mira.erase(mira.begin());
  for (int i = 0; i < 3; ++i) {
    auto& v = s.linee[u(i)];
    int& c = s.corazza[u(i)];
    if (!v.empty() && v[0] == 1) { if (mordono && c) ++(*mordono)[u(i)]; c = std::max(0, c - Fronte::MORSO); }
    if (!c) { v.clear(); continue; }
    for (std::size_t j = 0; j < v.size(); ++j) v[j] = std::max(static_cast<int>(j) + 1, v[j] - 1);
  }
  if (s.turno == Fronte::TURNI || persi(s) >= 2) { s.esito = 80 + persi(s); return; }
  for (const int i : s.ondate[u(s.turno - 1)]) {
    auto& v = s.linee[u(i)];
    if (s.corazza[u(i)] && v.size() < 5) v.push_back(std::max(s.tempesta ? 3 : 4, (v.empty() ? 0 : v.back()) + 1));
  }
  ++s.turno;
  bool altro = false;
  for (int k = 0; k < 6; ++k) altro = altro || lecito(s, k);
  if (!altro) s.esito = 80 + persi(s);                                    // linee vuote: non c'è più niente da ordinare
}

// Tutto quello che arriverà è già deciso dal seme: si esplora fino in fondo ricordando le posizioni già viste
struct Esperto {
  std::unordered_map<std::string, int> visti;
  int valore(const Stato_fronte& s) {                                     // prima i carri salvi, poi la corazza, poi i jet risparmiati
    if (s.esito) { int c = 0; for (const int k : s.corazza) c += k; return (3 - persi(s)) * 1000 + c * 10 + s.jet; }
    std::string k{static_cast<char>(s.turno), static_cast<char>(s.jet)};
    for (std::size_t i = 0; i < 3; ++i) { k += static_cast<char>(s.corazza[i]); for (const int d : s.linee[i]) k += static_cast<char>(d); k += '\0'; }
    if (const auto q = visti.find(k); q != visti.end()) return q->second;
    int meglio = -1;
    for (int o = 0; o < 6; ++o) if (lecito(s, o)) { Stato_fronte t = s; turno(t, o); meglio = std::max(meglio, valore(t)); }
    return visti[k] = meglio;
  }
};
}  // namespace

Fronte::Fronte(std::uint32_t seme, int zona, bool tempesta, int jet) {
  std::uint32_t r = seme + static_cast<std::uint32_t>(zona) * 4567u;
  const auto dado = [&](std::uint32_t n) { r = r * 1664525u + 1013904223u; return static_cast<int>((static_cast<std::uint64_t>(r) * n) >> 32); };
  constexpr std::array<std::array<int, 9>, 3> SETTORI{{{5, 6, 7, 8, 19, 21, 34, 36, 37}, {11, 12, 14, 15, 20, 23, 24, 28, 30}, {2, 3, 4, 13, 16, 25, 26, 38, 39}}};
  s_.seme = seme; s_.zona = zona; s_.tempesta = tempesta; s_.jet = jet;
  s_.settore = SETTORI[u(zona)][u(dado(9))];
  for (auto& v : s_.linee) { const int a = 1 + dado(3), b = 4 + dado(2); v = {a, b}; }
  for (auto& o : s_.ondate) { const int j = dado(3); o = {j, (j + 1 + dado(2)) % 3}; }
}

bool Fronte::posso(int o) const { return lecito(s_, o); }

bool Fronte::ordina(int o) {
  if (!posso(o)) return false;
  const std::size_t i = u(o % 3);
  int tutte = 0;
  for (const auto& v : s_.linee) tutte += static_cast<int>(v.size());
  c_.pressione.push_back(tutte);
  const int n = o < 3 ? 1 : static_cast<int>(s_.linee[i].size());
  c_.uccise[i] += n;
  if (o < 3) ++c_.cannonate; else { ++c_.jet; c_.per_jet += n; }
  turno(s_, o, &c_.morsi);
  registro_.push_back(o);
  return true;
}

int Fronte::consiglio() const {
  Esperto e;
  int k = -1, meglio = -1;
  for (int o = 0; o < 6; ++o) if (lecito(s_, o)) { Stato_fronte t = s_; turno(t, o); if (const int v = e.valore(t); v > meglio) { meglio = v; k = o; } }
  return k;
}

int Fronte::salvabili() const { return s_.esito ? 3 - persi(s_) : Esperto{}.valore(s_) / 1000; }

bool Fronte::ripeti(const std::vector<int>& r) {
  for (const int o : r) if (!ordina(o)) return false;
  return true;
}

std::string impronta(const Fronte& f) {
  const Stato_fronte& s = f.stato();
  std::string o;
  const auto n = [&](int v) { o += std::to_string(v); o += ','; };
  n(s.settore); n(s.turno); n(s.jet); n(s.esito);
  for (const int c : s.corazza) n(c);
  for (const auto& v : s.linee) { for (const int d : v) n(d); o += ';'; }
  for (int k = 0; k < 6; ++k) o += f.posso(k) ? '1' : '0';
  return o;
}

}  // namespace nucleo
