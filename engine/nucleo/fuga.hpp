#pragma once
// La fuga dall'ospedale Melville: due piani, dodici incroci ciascuno, due pattuglie che si muovono solo quando ti muovi tu.
// È la traduzione di ward-core.js, confrontata mossa per mossa da engine/test/confronto.sh --ospedale.
#include <array>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace nucleo {

enum class Cenno { inizio, attesa, cammina, preso, tesserino, scale, kit, uscita };

struct Reparto {
  int piano = 0, pos = 9, turno = 0, mosse = 0;    // piano 0: il secondo, dove ti svegli; 1: il primo, con l'uscita
  bool kit = false, tesserino = false;
  int esito = 0, fermi = 0;                        // esito -1 preso due volte, 1 fuori, 2 fuori con il kit
  Cenno avviso = Cenno::inizio;
  int attese = 0, consigli = 0, consiglio = -1;    // novità del motore: i biglietti di Judy indicano il prossimo incrocio
};

class Fuga {
 public:
  static constexpr int CONSIGLIO = 9, BIGLIETTI = 3;
  explicit Fuga(std::uint32_t seme) : seme_(seme) {}
  const Reparto& stato() const { return s_; }
  std::uint32_t seme() const { return seme_; }
  std::array<int, 2> ronda(int fra = 0) const;     // dove sono le pattuglie fra tante mosse
  std::vector<int> mosse() const;                  // incroci raggiungibili, compreso quello dove sei
  bool rischio(int j) const;                       // chi va lì viene fermato
  bool muovi(int j);
  bool chiedi();                                   // spende un biglietto; falso se sono finiti o non c'è una via
  std::vector<int> via(bool kit) const;            // la via più breve senza farsi vedere, vuota se non esiste
  int meta() const { return s_.piano ? 10 : s_.tesserino ? 4 : 2; }

  const std::vector<int>& registro() const { return registro_; }       // spostamenti e consigli, bastano a rigiocarla
  bool ripeti(const std::vector<int>& registro);

  static bool collegati(int piano, int a, int b);
  static std::pair<int, int> punto(int piano, int i);                   // sulla pianta di 768x480

 private:
  std::uint32_t seme_;
  Reparto s_;
  std::vector<int> registro_;
};

std::string impronta(const Fuga& f);

}  // namespace nucleo
