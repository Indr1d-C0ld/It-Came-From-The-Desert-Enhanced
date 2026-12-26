#include "nucleo/incendio.hpp"

#include <algorithm>
#include <cstdlib>
#include <numeric>

namespace nucleo {

namespace {
std::size_t u(int i) { return static_cast<std::size_t>(i); }
constexpr std::array<std::uint16_t, 57> PAROLE{25248, 54690, 9690, 10620, 29106, 4029, 33176, 14354, 8322, 45981, 50439, 8342, 36484, 13031, 11066, 33230, 61292, 49790, 42372,
    55229, 57135, 24198, 53116, 40872, 62976, 3684, 8947, 48145, 40019, 26811, 27647, 6334, 7900, 22383, 31987, 36530, 656, 7076, 8803, 2098, 39073, 37310, 22307, 58560, 53894,
    46434, 47176, 40226, 22000, 25971, 14629, 42843, 53460, 26645, 5966, 39600, 36199};
constexpr int RICRESCE = 48;
bool centra(const Pianta& p, int i, int x, int y) { return std::abs(x - p.x[u(i)]) < 8 && std::abs(y - p.y[u(i)] - Incendio::BOCCA) < 8; }
}  // namespace

const std::array<std::uint16_t, 57>& parole() { return PAROLE; }

const std::array<Pianta, 4>& piante() {
  static const std::array<Pianta, 4> P{{
      {{130, 265, 70, 270, 100, 90, 170, 200}, {135, 120, 160, 170, 160, 150, 175, 165}, {{{4, 6}, {3, 7}, {5}, {1, 7}, {0, 5, 6}, {2, 4}, {0, 4, 7}, {1, 3, 6}}}},
      {{196, 65, 112, 222, 141, 42, 172, 209}, {150, 123, 136, 172, 156, 163, 165, 113}, {{{3, 6, 7}, {2, 5}, {1, 4}, {0, 6}, {2, 5, 6}, {1, 4}, {0, 3, 4}, {0}}}},
      {{108, 249, 49, 195, 91, 144, 230, 273}, {166, 114, 142, 163, 113, 139, 145, 158}, {{{2, 4, 5}, {6, 7}, {0, 4}, {5, 6}, {0, 2, 5}, {0, 3, 4}, {1, 3, 7}, {1, 6}}}},
      {{164, 251, 73, 239, 124, 48, 199, 278}, {143, 107, 153, 167, 119, 122, 151, 154}, {{{4, 6}, {6, 7}, {4, 5}, {6, 7}, {0, 2, 5}, {2, 4}, {0, 1, 3}, {1, 3}}}}}};
  return P;
}

int Incendio::caso(int n) {
  cursore_ = (cursore_ + 56) % 57;
  auto& p = parole_[u((cursore_ + 7) % 57)];
  p = static_cast<std::uint16_t>(p + parole_[u(cursore_)]);
  return p % n;
}

Incendio::Incendio(std::uint32_t seme, int focolai, int pianta, bool isolata) : seme_(seme), focolai_(std::clamp(focolai, 1, ZONE)), pianta_(std::clamp(pianta, 0, 3)), parole_(PAROLE) {
  for (std::uint32_t i = 0; i < seme; ++i) caso(1);
  s_.attesa.fill(80);
  s_.corrente = !isolata;
  s_.presa = caso(8);
  s_.verso = caso(2) ? 1 : -1;
  std::vector<int> liberi{1, 2, 3, 4, 5, 6, 7};
  for (int k = 1; k < focolai_; ++k) {
    const int j = caso(static_cast<int>(liberi.size())), i = liberi[u(j)];
    liberi.erase(liberi.begin() + j);
    s_.fuoco[u(i)] = 1 + caso(std::min(2, LIMITE[u(i)]));
  }
  s_.calore = std::accumulate(s_.fuoco.begin(), s_.fuoco.end(), 0);
  c_.massimo = s_.fuoco;
  c_.calore.push_back(s_.calore);
}

std::array<bool, ZONE> Incendio::tensione() const {
  std::array<bool, ZONE> v{};
  if (!s_.corrente) return v;
  v[u(s_.presa)] = true;
  if (!s_.bagnato[u(s_.presa)]) return v;
  std::vector<int> da{s_.presa};
  while (!da.empty()) {
    const int i = da.back();
    da.pop_back();
    for (const int j : pianta().vicine[u(i)]) if (s_.bagnato[u(j)] && !v[u(j)]) { v[u(j)] = true; da.push_back(j); }
  }
  return v;
}

bool Incendio::scossa(int zona) const {
  if (!s_.corrente || zona < 0) return false;
  Incendio q(*this);                                                      // si bagna per finta
  q.s_.bagnato[u(zona)] = 12;
  for (const int k : pianta().vicine[u(zona)]) q.s_.bagnato[u(k)] = std::max(5, q.s_.bagnato[u(k)]);
  return q.tensione()[u(zona)];
}

bool Incendio::posso(int tipo, int a) const {
  if (s_.esito) return false;
  if (tipo == Ordine::attendi) return true;
  if (s_.stordito) return false;
  switch (tipo) {
    case Ordine::zona:
      if (a < 0 || a >= ZONE || s_.fumo[u(a)] >= CIECO || !s_.fuoco[u(a)]) return false;
      [[fallthrough]];
    case Ordine::libero: return (!s_.schiumogeno || s_.cariche) && static_cast<int>(s_.getti.size()) < GETTI;
    case Ordine::attrezzo: case Ordine::ventola: return true;
    case Ordine::stacca: return s_.corrente;
    default: return false;
  }
}

bool Incendio::ordina(int tipo, int a, int b) {
  if (!posso(tipo, a)) return false;
  if (tipo == Ordine::attendi) return true;                               // non cambia niente: lo fa il tempo che passa
  registro_.push_back({s_.tempo, tipo, a, b});
  switch (tipo) {
    case Ordine::attrezzo: s_.schiumogeno = !s_.schiumogeno; break;
    case Ordine::stacca: s_.corrente = false; break;
    case Ordine::ventola: s_.ventola = !s_.ventola; break;
    default: {
      Getto g{a, a, b, 0, s_.schiumogeno};
      caso(1);
      if (tipo == Ordine::zona) { g.x = pianta().x[u(a)]; g.y = pianta().y[u(a)] + BOCCA; }
      else {
        g.zona = -1;
        for (int i = ZONE; i--;) if (centra(pianta(), i, a, b)) g.zona = i;
        c_.a_mano += g.zona >= 0;
      }
      s_.getti.push_back(g);
      ++s_.sparati;
      if (g.schiuma) --s_.cariche;
    }
  }
  return true;
}

void Incendio::colpisci(const Getto& g) {
  const int i = g.zona;
  ++(i >= 0 && s_.fuoco[u(i)] ? c_.a_segno : c_.a_vuoto);
  if (i < 0) return;
  int& h = s_.fuoco[u(i)];
  if (g.schiuma) {
    if (h) ++s_.soffocati;
    s_.schiuma[u(i)] = 14;
    h = std::max(0, h - 3);
    s_.fumo[u(i)] = std::max(0, s_.fumo[u(i)] - 2);
  } else {
    s_.bagnato[u(i)] = 12;
    for (const int k : pianta().vicine[u(i)]) s_.bagnato[u(k)] = std::max(5, s_.bagnato[u(k)]);
    if (tensione()[u(i)]) {                                               // l'acqua ha chiuso il circuito
      ++s_.scosse;
      s_.stordito = 12;
      int& p = s_.fuoco[u(s_.presa)];
      p = std::min(LIMITE[u(s_.presa)], p + 1);
      return;
    }
    h = std::max(0, h - 1);
  }
  s_.attesa[u(i)] = RICRESCE;
}

void Incendio::passo() {
  if (s_.esito) return;
  if (s_.stordito) --s_.stordito;
  for (Getto& g : s_.getti) if (++g.eta == VOLO) colpisci(g);
  std::erase_if(s_.getti, [](const Getto& g) { return g.eta >= VOLO; });
  const bool turno = ++s_.tempo % TURNO == 0;
  if (turno) {
    ++s_.turno;
    const auto prima = s_.fuoco, nube = s_.fumo;
    const auto viva = tensione();
    for (int i = 0; i < ZONE; ++i) {
      const std::size_t z = u(i);
      const int h = prima[z];
      const auto sopravento = [&](int k) { const int d = pianta().x[z] - pianta().x[u(k)]; return (d > 0) - (d < 0) == s_.verso; };
      int arriva = 0;
      bool sorgente = false;
      for (const int k : pianta().vicine[z]) {
        if (s_.ventola && sopravento(k)) arriva = std::max(arriva, nube[u(k)] - 4);
        if (prima[u(k)] >= 2 && (!s_.ventola || sopravento(k))) sorgente = true;
      }
      s_.fumo[z] = std::min(12, std::max({arriva, nube[z] + (h ? 1 + (h >= 3) : -1) - (s_.ventola ? 4 : 0), 0}));
      s_.picco = std::max(s_.picco, s_.fumo[z]);
      if (nube[z] >= CIECO && s_.fumo[z] < CIECO && s_.ventola) ++s_.dissipati;
      if (h && !s_.schiuma[z] && !s_.bagnato[z]) {
        s_.attesa[z] -= s_.ventola ? 10 : 6;
        if (s_.attesa[z] <= 0) { s_.fuoco[z] = std::min(h + 1, LIMITE[z]); s_.attesa[z] = RICRESCE; }
      }
      if (!h && !s_.schiuma[z]) {
        const bool arco = s_.bagnato[z] && viva[z] && s_.turno % 4 == 0;
        if (arco || (!s_.bagnato[z] && sorgente && caso(s_.ventola ? 6 : 15) == 0)) { s_.fuoco[z] = 1; s_.attesa[z] = RICRESCE; ++s_.propagati; }
      }
      if (s_.bagnato[z]) --s_.bagnato[z];
      if (s_.schiuma[z]) --s_.schiuma[z];
    }
  }
  s_.calore = std::accumulate(s_.fuoco.begin(), s_.fuoco.end(), 0);
  if (!s_.calore) s_.esito = 1;
  if (s_.calore >= CALORE || s_.scosse >= SCOSSE) s_.esito = -1;
  for (std::size_t i = 0; i < ZONE; ++i) c_.massimo[i] = std::max(c_.massimo[i], s_.fuoco[i]);
  if (turno || s_.esito) c_.calore.push_back(s_.calore);
}

Ordine Incendio::consiglio() const {
  const auto o = [&](int tipo, int a = 0) { return Ordine{s_.tempo, tipo, a}; };
  if (s_.stordito) return o(Ordine::attendi);
  if (s_.corrente) return o(Ordine::stacca);
  if (!s_.ventola && *std::max_element(s_.fumo.begin(), s_.fumo.end()) >= CIECO - 1) return o(Ordine::ventola);
  auto h = s_.fuoco;
  for (const Getto& g : s_.getti) if (g.zona >= 0) h[u(g.zona)] -= g.schiuma ? 3 : 1;
  int meglio = -1;
  for (int i = 0; i < ZONE; ++i) if (h[u(i)] > 0 && s_.fumo[u(i)] < CIECO && (meglio < 0 || h[u(i)] > h[u(meglio)])) meglio = i;
  if (meglio < 0 || static_cast<int>(s_.getti.size()) >= GETTI) return o(Ordine::attendi);
  if (s_.schiumogeno != (h[u(meglio)] >= 2 && s_.cariche > 0)) return o(Ordine::attrezzo);
  return o(Ordine::zona, meglio);
}

bool Incendio::ripeti(const std::vector<Ordine>& r, int tempo) {
  if (!registro_.empty() || s_.tempo) return false;
  for (const Ordine& k : r) {
    if (k.tempo < s_.tempo || k.tempo > tempo || k.tipo == Ordine::attendi) return false;
    while (s_.tempo < k.tempo && !s_.esito) passo();
    if (!ordina(k.tipo, k.a, k.b)) return false;
  }
  while (s_.tempo < tempo && !s_.esito) passo();
  return s_.tempo == tempo;
}

void inerzia(int& x, int& v, int d, int minimo, int massimo) {
  if (d > 0) v += x < massimo ? 2 : -(v / 4) - 1;
  else if (d < 0) v += x > minimo ? -2 : -(v / 4) + 1;
  else if (v) v -= v / 4 + (v > 0 ? 1 : -1);
  v = std::clamp(v, -8, 8);
  x += v;
}

std::string impronta(const Incendio& q) {
  const Stato_incendio& s = q.stato();
  std::string o;
  const auto n = [&](int v) { o += std::to_string(v); o += ','; };
  for (const auto* l : {&s.fuoco, &s.attesa, &s.bagnato, &s.schiuma, &s.fumo}) for (const int v : *l) n(v);
  for (const Getto& g : s.getti) { n(g.zona); n(g.x); n(g.y); n(g.eta); n(g.schiuma); }
  o += ';';
  for (const int v : {s.sparati, s.tempo, s.turno, s.calore, s.esito, s.presa, s.verso, s.cariche, s.scosse, s.stordito, static_cast<int>(s.corrente), static_cast<int>(s.ventola),
                      static_cast<int>(s.schiumogeno), s.propagati, s.dissipati, s.soffocati, s.picco}) n(v);
  for (const bool v : q.tensione()) n(v);
  return o;
}

}  // namespace nucleo
