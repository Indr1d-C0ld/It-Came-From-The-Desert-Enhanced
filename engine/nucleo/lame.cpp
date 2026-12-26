#include "nucleo/lame.hpp"

#include <algorithm>

namespace nucleo {

namespace {
std::size_t u(int i) { return static_cast<std::size_t>(i); }
// A4-0x6B40 nel codice Amiga: quattro gruppi di tre sequenze. Il terzo è quello del drive-in
const std::array<std::vector<int>, 12> SEQUENZE{{
  {4, 0, 4, 6, 0, 3, 6, 0, 5, 5, 0, 0}, {0, 2, 2, 0, 6, 0, 6, 0, 5, 0, 4, 0}, {0, 0, 0, 4, 0, 5, 0, 5, 0, 6, 4, 0},
  {4, 0, 6, 0, 0, 5, 0, 5, 2}, {0, 0, 5, 5, 0, 5, 6, 5, 3}, {2, 0, 4, 0, 6, 3, 0, 5},
  {4, 0, 4, 6, 6, 3, 6, 4, 0, 5, 0, 5}, {2, 0, 2, 4, 6, 0, 6, 5, 0, 6, 4, 5}, {4, 0, 5, 4, 0, 5, 5, 0, 0, 6, 4, 2},
  {4, 2, 0, 6, 4, 0, 5, 5, 2}, {4, 0, 5, 5, 0, 5, 6, 5, 3}, {2, 0, 4, 6, 6, 3, 0, 5}}};
constexpr std::array<int, 10> CONTATTO{0, 0, 0, 0, 5, 2, 5, 0, 0, 0};
}  // namespace

Lame::Lame(std::uint32_t seme, bool ice) : seme_(seme), ice_(ice) {
  s_.gruppo = ice ? 2 : static_cast<int>(seme / 3 % 4);
  s_.traccia = s_.gruppo * 3 + static_cast<int>(seme % 3);
}

int Lame::intento() const { return s_.scoperto ? GUARDIA : SEQUENZE[u(s_.traccia)][u(s_.indice)]; }

bool Lame::posso(int m) const { return !s_.esito && m >= GUARDIA && m <= FENDENTE && (m < AFFONDO || s_.fiato >= costo(m)); }

std::optional<Scambio> Lame::scambia(int m) {
  if (!posso(m)) return std::nullopt;
  Scambio q;
  q.mia = m; q.sua = intento();
  q.difesa = (q.sua == AFFONDO && (m == SCHIVA_DX || m == SCHIVA_SX)) || (q.sua == FENDENTE && m == PARA);
  q.fermato = (m == AFFONDO && (q.sua == SCHIVA_DX || q.sua == SCHIVA_SX)) || (m == FENDENTE && q.sua == PARA);
  const bool anticipo = m == FENDENTE && q.sua == AFFONDO;                      // il fendente arriva prima dell'affondo e lo interrompe
  if (q.sua == AFFONDO && !q.difesa && !anticipo) q.persi = 3;
  if (q.sua == FENDENTE && !q.difesa) q.persi = 1;
  if (m >= AFFONDO && !q.fermato && !q.persi) q.dati = m == AFFONDO ? 3 : 1;
  q.contatto = q.persi ? CONTATTO[u(q.sua)] : q.dati ? CONTATTO[u(m)] : std::max({CONTATTO[u(m)], CONTATTO[u(q.sua)], 2});

  c_.a_segno += q.dati > 0; c_.a_vuoto += m >= AFFONDO && !q.dati; c_.subiti += q.persi > 0;
  c_.difese += q.difesa; c_.contrattacchi += s_.scoperto && q.dati; c_.ritardi += m == GUARDIA;

  s_.fiato = m < AFFONDO ? std::min(FIATO, s_.fiato + (q.difesa ? 2 : 1)) : s_.fiato - costo(m);
  s_.vita[0] = std::max(0, s_.vita[0] - q.persi);
  s_.vita[1] = std::max(0, s_.vita[1] - q.dati);
  ++s_.scambi;
  registro_.push_back(m);
  if (!s_.scoperto && ++s_.indice >= static_cast<int>(SEQUENZE[u(s_.traccia)].size())) {
    s_.traccia = 3 * s_.gruppo + (s_.traccia + 1 + static_cast<int>((seme_ + static_cast<std::uint32_t>(s_.scambi)) % 2)) % 3;
    s_.indice = 0;
  }
  s_.scoperto = q.difesa;
  if (!s_.vita[0] || !s_.vita[1] || s_.scambi >= SCAMBI) s_.esito = s_.vita[0] > s_.vita[1] ? 1 : s_.vita[0] < s_.vita[1] ? -1 : 2;
  return q;
}

bool Lame::ripeti(const std::vector<int>& mosse) {
  return registro_.empty() && std::all_of(mosse.begin(), mosse.end(), [&](int m) { return scambia(m).has_value(); });
}

int Lame::consiglio() const {
  const int v = intento();
  if (v == AFFONDO) return SCHIVA_DX;
  if (v == FENDENTE) return PARA;
  if (v == SCHIVA_DX || v == SCHIVA_SX) return s_.fiato ? FENDENTE : SCHIVA_DX;
  return s_.fiato >= 2 ? AFFONDO : SCHIVA_DX;
}

std::string impronta(const Lame& l) {
  const Stato_duello& s = l.stato();
  std::string o;
  for (const int v : {s.gruppo, s.traccia, s.indice, s.scambi, s.fiato, s.vita[0], s.vita[1], s.esito, static_cast<int>(s.scoperto), l.intento()}) { o += std::to_string(v); o += ','; }
  return o;
}

}  // namespace nucleo
