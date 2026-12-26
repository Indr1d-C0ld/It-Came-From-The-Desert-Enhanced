#pragma once
// L'ospedale di notte visto dall'alto: le piante originali pixel per pixel, neon, torce delle pattuglie, luce che si ferma ai muri.
#include <map>

#include "grafica/archivio.hpp"
#include "grafica/tela.hpp"
#include "nucleo/fuga.hpp"

class Corsia {
 public:
  static constexpr int X0 = 0, Y0 = 30, W = 768, H = 480, PASSI = 9;    // dove sta la pianta sulla tela; durata di un passo
  explicit Corsia(const grafica::Archivio& a);
  void riparti();
  void mossa(const nucleo::Fuga& prima, const nucleo::Fuga& dopo);      // da chiamare a ogni mossa riuscita
  void passo();                                                         // 25 volte al secondo
  void disegna(grafica::Tela& t, const nucleo::Fuga& f, float frazione);
  void colori(grafica::Tavolozza& p, const nucleo::Fuga& f) const;
  bool in_moto() const { return moto_ > 0; }
 private:
  static constexpr int LUCI = 7, RAGGI = 512, TIRO = 170;
  struct Pianta { std::vector<std::uint8_t> px, corridoio; std::vector<float> luce; };      // corridoio: 1 pavimento, 2 muro che lo borda
  struct Figura { std::vector<std::uint8_t> px; int w = 0, h = 0; };    // già raddoppiata, 255 = trasparente
  struct Tratto { std::pair<int, int> da, a; };
  void ombre(const Pianta& q, float x, float y, float raggio, std::array<float, RAGGI>& fin) const;
  void lampada(const Pianta& q, std::vector<float>& l, float x, float y, float raggio, float forza, float dx, float dy) const;
  void persona(grafica::Tela& t, const char* chi, const Tratto& m, float k) const;
  std::array<Pianta, 2> piante_;
  std::map<std::string, Figura> figure_;
  std::vector<std::uint8_t> colori_;
  std::vector<float> luce_, lontano_;                                   // lontano_, verso_: distanza e direzione di ogni pixel da una lampada
  std::vector<std::uint16_t> verso_;
  std::array<Tratto, 3> tratti_{};                                      // il Doc e le due pattuglie
  int moto_ = 0, tempo_ = 0, allarme_ = 0;
};
