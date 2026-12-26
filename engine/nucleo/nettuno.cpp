// La figlia di Nettuno: tre giorni fra la Società di Billy Bob e sua figlia Jackie. Le regole sono di enhanced/neptune-bridge.js.
//   giorno 5  la chiave a Jackie, che tornerà da sola, o un campione del liquido, che Wells saprà usare
//   giorno 6  con il campione in tasca, il coltello di Billy Bob
//   giorno 7  Jackie: a casa del Doc, oppure alla cava, e allora serve tutta la mattina
#include <algorithm>

#include "nucleo/campagna.hpp"

namespace nucleo {
namespace {
constexpr int SEDE = 27, CASA = 24;
bool contiene(const std::vector<int>& v, int x) { return std::find(v.begin(), v.end(), x) != v.end(); }
}  // namespace

bool Campagna::jackie_alla_cava() const { return s_.nettuno.via == LIQUIDO && s_.nettuno.duello != BOB_VINTO; }

std::vector<int> Campagna::mosse_nettuno() const {
  if (!(episodi_ & NETTUNO) || s_.fase != Fase::giornata || s_.visita || s_.notte || filo_aperto() || ricoverato() || interruzione()) return {};
  const Nettuno& n = s_.nettuno;
  if (s_.giorno == 4 && !n.via) return {CHIAVE, LIQUIDO};
  if (s_.giorno == 5 && n.via == LIQUIDO && !n.duello) return {BOB_VINTO, BOB_FERISCE, BOB_LASCIATO};
  if (s_.giorno == 6 && n.via && !n.trovata && (!jackie_alla_cava() || s_.ora == 9)) return {JACKIE_PARLA};
  return {};
}

void Campagna::nettuno(int id) {
  Nettuno& n = s_.nettuno;
  const int nota = s_.giorni[7].indizio;           // quello che Jackie ha scritto a margine del registro delle pattuglie
  if (id <= LIQUIDO) { n.via = id; s_.luogo = SEDE; }
  else if (id < JACKIE_PARLA) {
    n.duello = id;
    s_.luogo = SEDE;
    if (id == BOB_FERISCE) s_.ferito = true;
  } else {
    n.trovata = true;
    s_.luogo = CASA;
    if (jackie_alla_cava()) s_.ora = 15;
    if (auto& noti = s_.indizi[1]; !contiene(noti, nota)) noti.push_back(nota);
  }
  segna(Fatto::nettuno, {id, nota});
}

// Regola nostra: nel prototipo il campione serviva solo al dossier del sindaco. Qui il mattino dopo Wells ne ricava una carica, e si ricorda chi gliel'ha portato
void Campagna::referto() {
  if (s_.giorno != 5 || s_.nettuno.via != LIQUIDO) return;
  const int prima = s_.cariche;
  s_.cariche = std::min(4, s_.cariche + 1);
  ++s_.fiducia[4];
  segna(Fatto::referto, {s_.cariche - prima});
}

}  // namespace nucleo
