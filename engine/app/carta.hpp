#pragma once
// La carta della valle, quella disegnata dell'originale, resa viva: strade vere da seguire, camion e auto, polvere, piene, colonne di formiche.
#include <map>
#include <optional>
#include <utility>

#include "grafica/archivio.hpp"
#include "grafica/tela.hpp"
#include "nucleo/campagna.hpp"

class Carta {
 public:
  using Punto = std::pair<int, int>;                             // in pixel della carta, 640x400
  static constexpr int W = 640, H = 400;
  enum Icona : int { cassa, pista, raid, telefono, carica, chiave, onde, formica, scudo, tenda, tanica, sos, richiamo, bobina, busta, fiamma, ingrandimento };
  explicit Carta(const grafica::Archivio& a);

  Punto posto(int luogo) const { return posti_[static_cast<std::size_t>(luogo)]; }
  const std::vector<Punto>& via(int da, int a, const nucleo::Intralcio* evita = nullptr);      // lungo le strade disegnate, un punto ogni due pixel o poco più
  std::vector<Punto> via(int da, int tappa, int a, const nucleo::Intralcio& w);              // tappa 0 = nessuna; con una tappa si gira al largo dell'intralcio

  // dove sta sullo schermo: in centro, sotto la lente, i luoghi si allargano
  void metti(int x, int y) { x_ = x; y_ = y; }
  bool lente = false;
  static bool in_centro(Punto p) { return p.first >= LX && p.first < LX + LW && p.second >= LY && p.second < LY + LH; }
  bool sotto_lente(int px, int py) const { return px >= x_ + GX && px < x_ + GX + LW * 3 && py >= y_ + GY && py < y_ + GY + LH * 3; }
  Punto carta(int px, int py) const { return {px - x_, py - y_}; }
  std::optional<Punto> schermo(Punto p) const;                   // nullopt: coperto dalla lente

  void passo() { ++t_; }
  void fondo(grafica::Tela& t) const;
  void vetro(grafica::Tela& t) const;                            // la lente, con la carta ingrandita
  void tracciato(grafica::Tela& t, const std::vector<Punto>& v, grafica::Colore c, bool corre) const;
  void intralcio(grafica::Tela& t, const nucleo::Intralcio& w) const;
  void colonna(grafica::Tela& t, const std::vector<Punto>& v, bool rada, bool ferma) const;
  void segno(grafica::Tela& t, Punto p, grafica::Colore c, bool grande) const;
  void icona(grafica::Tela& t, int x, int y, Icona i) const;     // 9x9, angolo in alto a sinistra
  void veicolo(grafica::Tela& t, Punto p, bool sinistra, grafica::Colore c, bool camion, bool in_moto) const;
  void onda(grafica::Tela& t, Punto p, grafica::Colore c) const; // la chiamata che si allarga
  static Punto lungo(const std::vector<Punto>& v, float f, bool* sinistra);      // f da 0 a 1
 private:
  static constexpr int LX = 272, LY = 182, LW = 64, LH = 44, GX = 208, GY = 138; // il centro del paese e dove si apre la lente
  const grafica::Immagine* i_;
  std::array<Punto, nucleo::LUOGHI> posti_{};
  std::vector<int> fatica_;                                      // per ogni quadretto di 2x2 pixel
  std::map<std::array<int, 5>, std::vector<Punto>> vie_;
  int x_ = 0, y_ = 0, t_ = 0;
};
