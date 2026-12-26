#pragma once
// La ricognizione col biplano: la valle di 60x60 settori, il segnale da fotografare, il carburante contato all'unità.
// Carta e sequenza casuale vengono dal gioco originale; il resto è la traduzione di flight-core.js, confrontata mossa per mossa
// da engine/test/confronto.sh --volo.
#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace nucleo {

inline constexpr int VL = 60, VN = VL * VL;                               // lato e settori della valle

// La carta originale. mondo: 0 deserto (cambia a ogni pellicola), altrimenti il disegno del settore più uno
struct Terra {
  std::vector<std::uint8_t> mondo;                                        // VN
  std::vector<std::uint8_t> disegni;                                      // i numeri dei disegni, nell'ordine di tessere
  std::vector<std::uint16_t> tessere;                                     // per ogni disegno 20 colonne di 20 tessere da 16x10 pixel
};

struct Stato_volo {
  int posto = 0, bersaglio = 0, serbatoio = 0, capacita = 0, esito = 0;   // esito: 1 foto consegnate, -1 a secco
  bool foto = false;
  std::vector<int> scia;                                                  // i settori attraversati, dal decollo
};

struct Cronaca_volo { int raffiche = 0, tornanti = 0; };                  // novità del motore: settori a costo triplo, inversioni di rotta

class Volo {
 public:
  enum Verso : int { nord, est, sud, ovest };
  static constexpr int BASE = 33 * VL + 31, RAFFICHE = 130;               // il piazzale del decollo; il disegno dove il vento costa tre
  static constexpr std::array<int, 4> PASSO{-VL, 1, VL, -1};

  Volo(const Terra& terra, std::uint32_t seme, int capitolo, bool libero = false);
  const Stato_volo& stato() const { return s_; }
  const Cronaca_volo& cronaca() const { return c_; }
  std::uint32_t seme() const { return seme_; }
  bool libero() const { return libero_; }
  int disegno(int p) const { return carta_[static_cast<std::size_t>(p)]; }
  int costo(int p) const { return disegno(p) == RAFFICHE ? 3 : 1; }
  static int vicino(int p, int verso);                                    // -1 fuori dalla valle
  static int distanza(int a, int b);
  std::vector<int> rotte(int da) const;                                   // il costo minimo da lì a ogni settore
  int meta() const { return s_.foto ? BASE : s_.bersaglio; }
  int consiglio(int meta) const;                                          // il primo passo della rotta più economica, -1 se ci sei
  std::vector<int> rotta(int meta) const;                                 // i settori della rotta, senza quello di partenza
  bool posso(int verso) const;
  bool vola(int verso);                                                   // false, e niente cambia, se non si può
  void salta(int p);                                                      // solo in volo libero: si riparte da lì
  const std::vector<int>& registro() const { return registro_; }
  bool ripeti(const std::vector<int>& r);

 private:
  std::uint32_t seme_;
  bool libero_;
  std::vector<std::uint8_t> carta_;
  Stato_volo s_;
  Cronaca_volo c_;
  std::vector<int> registro_;
};

std::string impronta(const Volo& v);

}  // namespace nucleo
