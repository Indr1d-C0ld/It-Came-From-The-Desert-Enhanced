#pragma once
// La valle vista dal biplano. Terreno, aereo e formiche sono quelli originali, a tre quote; luce, nuvole, sabbia, traffico e uccelli sono calcolati.
#include <algorithm>
#include <cmath>
#include <map>

#include "grafica/archivio.hpp"
#include "grafica/tela.hpp"
#include "nucleo/volo.hpp"

// Un luogo che si riconosce dall'alto: posto in pixel originali della valle intera (19200x12000)
struct Punto { int luogo; float x, y; };

class Valle {
 public:
  static constexpr int Y0 = 28, Y1 = 456, SW = 320, SH = 200, FW = 192, FH = 128;        // area sulla tela; pixel di un settore; misure di una fotografia
  enum Ora : int { alba, giorno, tramonto, notte };
  struct Vista {
    float x = 0, y = 0, rotta = 0, virata = 0, scala = 1.5f, aria = 1;                   // rotta in radianti dal nord, in senso orario; aria: 0 a terra, 1 in quota
    int ora = giorno;
    bool sera = false;                                                                   // ombre verso est
  };
  static const std::vector<Punto>& luoghi();
  static float centro_x(int p) { return static_cast<float>(p % nucleo::VL * SW + SW / 2); }
  static float centro_y(int p) { return static_cast<float>(p / nucleo::VL * SH + SH / 2); }
  static int settore(float x, float y) { return std::clamp(static_cast<int>(y) / SH, 0, nucleo::VL - 1) * nucleo::VL + std::clamp(static_cast<int>(x) / SW, 0, nucleo::VL - 1); }

  explicit Valle(const grafica::Archivio& a);
  void passo() { ++t_; }
  void disegna(grafica::Tela& t, const nucleo::Volo& f, const Vista& v) const;
  std::vector<grafica::Colore> scatta(const nucleo::Volo& f, float x, float y, const Vista& v) const;    // FW x FH, con gli stessi colori
  void carta(grafica::Tela& t, const nucleo::Volo& f, int x, int y, int cw, int ch) const;               // tutta la valle, un rettangolo per settore
  void colori(grafica::Tavolozza& p, int ora) const;
  const std::vector<std::uint8_t>& settore(int posto) const;                             // un disegno della carta, triplicato: 960x600, colori 0..31
  static int schermo_x(const Vista& v, float x) { return grafica::LARGO / 2 + static_cast<int>(std::floor((x - v.x) * v.scala)); }
  static int schermo_y(const Vista& v, float y) { return (Y0 + Y1) / 2 + static_cast<int>(std::floor((y - v.y) * v.scala)); }
 private:
  struct Lastra { grafica::Colore* p; int w, h, riga; };
  struct Figura { std::vector<std::uint8_t> px; int w = 0, h = 0; };                     // 255 = trasparente
  const std::vector<std::uint8_t>& grande(int disegno) const;
  int indice(int disegno) const { return indici_[static_cast<std::size_t>(disegno)]; }
  float rumore(float x, float y) const { return rumore_[static_cast<std::size_t>((static_cast<int>(std::floor(y)) & 255) * 256 + (static_cast<int>(std::floor(x)) & 255))]; }
  float nube(float x, float y) const;
  void terra(Lastra q, const nucleo::Volo& f, const Vista& v) const;
  void incolla(Lastra q, const Figura& g, float cx, float cy, float scala, bool ombra) const;
  void traffico(Lastra q, const Vista& v) const;
  void colonna(Lastra q, const nucleo::Volo& f, const Vista& v) const;
  void sabbia(Lastra q, const nucleo::Volo& f, const Vista& v) const;
  void nuvole(Lastra q, const Vista& v) const;
  void aereo(Lastra q, const Vista& v, bool ombra) const;
  const grafica::Archivio* a_;
  std::vector<int> indici_;                                                              // dal numero del disegno al suo posto
  std::vector<std::vector<std::uint8_t>> piccoli_;                                       // ogni disegno a 320x200
  mutable std::vector<std::vector<std::uint8_t>> grandi_;                                // e triplicato, quando serve
  std::vector<float> rumore_;
  std::vector<Figura> formiche_;                                                         // otto rotte per tre pose, triplicate
  Figura biplano_;                                                                       // ingrandito otto volte
  int t_ = 0;
};
