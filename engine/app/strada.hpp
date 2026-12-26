#pragma once
// La strada vista dal posto di guida: cielo, montagne, asfalto, pali e cactus calcolati a risoluzione piena; abitacolo e auto di Ice dall'originale.
#include "grafica/archivio.hpp"
#include "grafica/tela.hpp"
#include "nucleo/sfida.hpp"

class Strada {
 public:
  explicit Strada(const grafica::Archivio& a);
  void riparti(const nucleo::Sfida& s);
  void passo(const nucleo::Sfida& s);                                          // dopo ogni passo delle regole
  void disegna(grafica::Tela& t, const nucleo::Sfida& s, float frazione, bool tempesta);
  void colori(grafica::Tavolozza& p, const nucleo::Sfida& s, bool tempesta) const;
 private:
  struct Figura { std::vector<std::uint8_t> px; int w = 0, h = 0; };           // già triplicata, 255 = trasparente
  struct Vista { float corsa, scarto, volta, fuga; bool urto; };               // strada percorsa, quanto sei di lato, curva, punto di fuga, cofano che sobbalza
  static constexpr int ORIZZONTE = 204, STRISCIA = 1024;
  void cielo(grafica::Tela& t, const Vista& v, const nucleo::Sfida& s) const;
  void terra(grafica::Tela& t, const Vista& v, bool tempesta) const;
  void bordo_strada(grafica::Tela& t, const Vista& v) const;
  void ice(grafica::Tela& t, const Vista& v, const nucleo::Sfida& s, float dopo, float avanti) const;
  void abitacolo(grafica::Tela& t, const nucleo::Sfida& s, float avanti, float scossa) const;
  void incolla(grafica::Tela& t, const Figura& f, int x, int y, float scala = 1) const;
  std::array<Figura, 18> auto_;                                                // 0..17, dalla più vicina
  std::array<Figura, 2> sterza_;
  Figura cofano_, cruscotto_, tetto_, monti_, lontani_;
  std::vector<std::uint8_t> nuvole_, grana_;                                   // 1024x204 e 256x256
  std::array<std::array<int, 2>, grafica::ALTO> coperto_{};                    // da dove a dove il cofano nasconde la strada
  grafica::Tavolozza base_{};
  float x_ = 0, prima_ = 0;
  int tempo_ = 0;
};
