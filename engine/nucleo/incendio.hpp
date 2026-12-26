#pragma once
// L'incendio in casa del Doc: otto zone del soggiorno, fiamme, fumo, acqua, schiuma e una presa in corto. Sei passi sono un turno.
// Posizioni, limiti e sequenza casuale vengono dal gioco originale; il resto è la traduzione di fire-core.js + flashover.js,
// confrontata passo per passo da engine/test/confronto.sh --incendio.
#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace nucleo {

inline constexpr int ZONE = 8;

struct Pianta {                                                            // dove stanno le otto zone, e quali si toccano
  std::array<int, ZONE> x, y;
  std::array<std::vector<int>, ZONE> vicine;
};
const std::array<Pianta, 4>& piante();                                    // casa del Doc, radio KBUG, Lizard Breath Star, laboratorio di Wells

struct Getto { int zona, x, y, eta = 0; bool schiuma = false; };          // x, y in pixel originali; zona -1: a vuoto

struct Stato_incendio {
  std::array<int, ZONE> fuoco{5, 0, 0, 0, 0, 0, 0, 0}, attesa{}, bagnato{}, schiuma{}, fumo{};
  std::vector<Getto> getti;                                               // in volo, al massimo cinque
  int sparati = 0, tempo = 0, turno = 0, calore = 5, esito = 0;           // esito: 1 spento, -1 perso
  int presa = 0, verso = 1, cariche = 3, scosse = 0, stordito = 0;        // presa: la zona in corto; verso: dove soffia la ventola
  bool corrente = true, ventola = false, schiumogeno = false;
  int propagati = 0, dissipati = 0, soffocati = 0, picco = 0;             // focolai nuovi, nubi disperse, colpi di schiuma a segno, fumo massimo
};

struct Cronaca_incendio {                                                 // novità del motore: racconta e basta
  int a_segno = 0, a_vuoto = 0, a_mano = 0;                               // getti che hanno trovato il fuoco, sprecati, tirati a mira libera sul bersaglio
  std::array<int, ZONE> massimo{};                                        // quanto è bruciata ogni zona
  std::vector<int> calore;                                                // alla fine di ogni turno
};

struct Ordine {
  enum Tipo : int { attendi, zona, libero, attrezzo, stacca, ventola };
  int tempo, tipo, a = 0, b = 0;                                          // zona: a; libero: a e b in pixel originali
};

const std::array<std::uint16_t, 57>& parole();                            // lo stato di partenza della sequenza casuale originale

class Incendio {
 public:
  static constexpr int CALORE = 20, SCOSSE = 3, GETTI = 5, VOLO = 12, TURNO = 6, CIECO = 7;     // CIECO: da questo fumo in su non si mira più
  static constexpr std::array<int, ZONE> LIMITE{5, 2, 4, 3, 2, 1, 3, 4};
  static constexpr int BOCCA = 64;                                        // la mano sta 64 pixel sotto il punto che colpisce

  Incendio(std::uint32_t seme, int focolai, int pianta = 0, bool isolata = false);     // isolata: la corrente è già staccata
  const Pianta& pianta() const { return piante()[static_cast<std::size_t>(pianta_)]; }
  int stanza() const { return pianta_; }
  const Stato_incendio& stato() const { return s_; }
  const Cronaca_incendio& cronaca() const { return c_; }
  std::uint32_t seme() const { return seme_; }
  int focolai() const { return focolai_; }
  void passo();
  bool ordina(int tipo, int a = 0, int b = 0);                            // false, e niente cambia, se non si può
  bool posso(int tipo, int a = 0) const;
  std::array<bool, ZONE> tensione() const;                                // le zone dove passa corrente
  bool scossa(int zona) const;                                            // un getto d'acqua lì, adesso, darebbe la scossa
  Ordine consiglio() const;                                               // che cosa farebbe un pompiere prudente
  const std::vector<Ordine>& registro() const { return registro_; }
  bool ripeti(const std::vector<Ordine>& r, int tempo);                   // da un incendio appena creato

 private:
  int caso(int n);
  void colpisci(const Getto& g);
  std::uint32_t seme_;
  int focolai_, pianta_, cursore_ = 0;
  std::array<std::uint16_t, 57> parole_;
  Stato_incendio s_;
  Cronaca_incendio c_;
  std::vector<Ordine> registro_;
};

// La mano che mira: ha inerzia, come la pistola originale. d = -1, 0, 1
void inerzia(int& x, int& v, int d, int minimo, int massimo);

std::string impronta(const Incendio& i);

}  // namespace nucleo
