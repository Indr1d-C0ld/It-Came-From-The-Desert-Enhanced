#pragma once
// Il soccorso: si raggiunge un contatto rimasto tagliato fuori e lo si riporta al furgone, con quattro formiche addosso e due razzi.
// È la traduzione di chase-core.js, confrontata passo per passo da engine/test/confronto.sh --soccorso. Il tempo avanza solo con gli ordini.
#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace nucleo {

struct Posto { int x = 0, y = 0; bool operator==(const Posto&) const = default; };         // in pixel originali, 320x200
struct Inseguitrice { int x = 0, y = 0, meta_x = 0, meta_y = 0, posa = 28; bool aggancio = false; };

struct Stato_soccorso {
  std::uint32_t seme = 0;
  int zona = 0, settore = 0;                                              // settore: il posto del disegno fra i 99
  Posto base, amico, doc, razzo;
  std::array<Inseguitrice, 6> formiche{};
  int quante = 4;
  int turno = 0, razzi = 2, salute = 3, esito = 0, verso = 1;             // esito: 100 in salvo, 101 fallito
  int dura = 0, scudo = 0, storditi = 0;                                  // passi che restano al razzo, alla protezione, allo stordimento
  bool insieme = false, copertura = false, fari = false;                  // insieme: il contatto è con te; copertura e fari: Ken e Biff
};

struct Cronaca_soccorso {                                                 // novità del motore: il registro della corsa
  std::vector<Posto> percorso, ferite, lanci;
  int incontro = -1, inseguito = 0, agganci = 0, sfiorato = 999;          // il turno dell'incontro; passi con qualcuna addosso; la distanza minima
};

class Soccorso {
 public:
  static constexpr int PASSI = 80, PASSO = 12, X0 = 28, X1 = 292, Y0 = 28, Y1 = 172, RAZZO = 4, FERMO = 5;
  // ordini: 0..3 nord, est, sud, ovest; 4 un razzo; 5 fermo un passo (non c'è nel prototipo).
  // chi: 0..4 il contatto, che una volta raggiunto aiuta a modo suo; -1 le regole del prototipo, senza aiuti
  Soccorso(std::uint32_t seme, int zona, int chi = -1, int formiche = 4);
  const Stato_soccorso& stato() const { return s_; }
  const Cronaca_soccorso& cronaca() const { return c_; }
  int chi() const { return chi_; }
  bool posso(int ordine) const { return posso(s_, ordine); }
  bool ordina(int ordine);
  bool rischio(int ordine) const;                                         // quell'ordine costa una ferita?
  std::vector<int> piano() const;                                         // gli ordini di una via che riporta a casa, vuoto se non se ne trova
  int minimo() const;                                                     // i passi della via più corta, senza formiche
  const std::vector<int>& registro() const { return registro_; }
  bool ripeti(const std::vector<int>& r);
  static int posa(const Inseguitrice& a, int turno);                      // 0..31, il disegno
  static std::array<int, 2> misura(int posa);
 private:
  static bool posso(const Stato_soccorso& s, int ordine);
  static bool muovi(Stato_soccorso& s, int ordine, int chi);
  Stato_soccorso s_;
  Cronaca_soccorso c_;
  int chi_;
  std::vector<int> registro_;
};

std::string impronta(const Soccorso& f);

}  // namespace nucleo
