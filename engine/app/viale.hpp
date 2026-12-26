#pragma once
// Main Street dopo il coprifuoco: quattro facciate, le finestre che si accendono, il Doc che si sposta a piedi o in auto, le formiche nei vicoli.
#include "grafica/archivio.hpp"
#include "grafica/tela.hpp"
#include "nucleo/campagna.hpp"

class Viale {
 public:
  struct Ospite { int finestra, chi; };                                  // chi si vede controluce, e dove
  struct Sera { int dove = 0; nucleo::Cielo cielo = nucleo::Cielo::sereno; std::vector<Ospite> ospiti; int agguato = -1; std::array<bool, 4> chiusa{}; };
  explicit Viale(const grafica::Archivio& a) : a_(&a) {}
  void passo() { ++t_; if (viaggio_ < DURATA) ++viaggio_; }
  void parti(int da, bool piedi, bool formiche) { da_ = da; piedi_ = piedi; formiche_ = formiche; viaggio_ = 0; }
  void ferma() { viaggio_ = DURATA; }
  bool in_moto() const { return viaggio_ < DURATA; }
  void disegna(grafica::Tela& t, const Sera& s);
  void colori(grafica::Tavolozza& p) const;
  static int porta(int k) { return std::array{136, 380, 625, 916}[static_cast<std::size_t>(k)]; }
  static std::pair<int, int> finestra(int k, int quale);                 // il centro del davanzale
 private:
  static constexpr int DURATA = 34, BERLINA = 244, BERLINA_H = 80;
  void prepara();
  grafica::Colore vicino(int r, int g, int b) const;
  void luce(grafica::Tela& t, int cx, int cy, int rx, int ry, float quanto) const;
  const grafica::Archivio* a_;
  const grafica::Immagine* i_ = nullptr;
  std::array<std::uint8_t, 160> chiaro_{}, scuro_{}, polvere_{};
  std::vector<std::uint8_t> berlina_;
  int t_ = 0, viaggio_ = DURATA, da_ = 0;
  bool piedi_ = false, formiche_ = false;
};
