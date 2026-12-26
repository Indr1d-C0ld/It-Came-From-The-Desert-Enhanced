#pragma once
// Il fronte di sabbia: tre carri della Guardia Nazionale tengono tre linee per otto turni, finché passa il convoglio.
// È la traduzione di front-core.js, confrontata ordine per ordine da engine/test/confronto.sh --fronte.
#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace nucleo {

struct Stato_fronte {
  std::uint32_t seme = 0;
  int zona = 0, settore = 0, turno = 1, jet = 2, esito = 0;               // settore: il posto del disegno fra i 99; esito: 80 più i carri perduti
  bool tempesta = false;
  std::array<int, 3> corazza{25, 25, 25};
  std::array<std::vector<int>, 3> linee;                                  // le distanze dal carro, in ordine: a 1 la formica morde
  std::array<std::array<int, 2>, 7> ondate{};                             // le due linee che ricevono rinforzi dopo ogni turno
};

struct Cronaca_fronte {                                                   // novità del motore: il registro della battaglia
  std::array<int, 3> uccise{}, morsi{};                                   // per linea
  int cannonate = 0, jet = 0, per_jet = 0;                                // per_jet: formiche uccise dal cielo
  std::vector<int> pressione;                                             // quante formiche in campo all'inizio di ogni turno
};

class Fronte {
 public:
  static constexpr int TURNI = 8, CORAZZA = 25, MORSO = 10;
  // un ordine: 0..2 spara il carro di quella linea, 3..5 un jet la spazza
  Fronte(std::uint32_t seme, int zona, bool tempesta, int jet = 2);
  const Stato_fronte& stato() const { return s_; }
  const Cronaca_fronte& cronaca() const { return c_; }
  bool posso(int ordine) const;
  bool ordina(int ordine);                                                // false, e niente cambia, se non si può
  int consiglio() const;                                                  // l'ordine migliore, sapendo tutto quello che arriverà; -1 se è finita
  int salvabili() const;                                                  // quanti carri si salvano ancora giocando al meglio
  const std::vector<int>& registro() const { return registro_; }
  bool ripeti(const std::vector<int>& r);
 private:
  Stato_fronte s_;
  Cronaca_fronte c_;
  std::vector<int> registro_;
};

std::string impronta(const Fronte& f);

}  // namespace nucleo
