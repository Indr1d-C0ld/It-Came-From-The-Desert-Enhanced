#pragma once
// Il formicaio visto dall'alto: gallerie originali ingrandite, lampada che non attraversa la roccia, sciame, fiamma, radar.
#include <map>

#include "grafica/archivio.hpp"
#include "grafica/tela.hpp"

class Formicaio {
 public:
  explicit Formicaio(const grafica::Archivio& a);
  void riparti();                                                       // nuova spedizione o partita caricata
  void passo(const nucleo::Discesa& d);                                 // dopo ogni passo delle regole
  void disegna(grafica::Tela& t, const nucleo::Discesa& d, float frazione);   // frazione: 0..1 fra il passo prima e questo
  void colori(grafica::Tavolozza& p, const nucleo::Discesa& d) const;
  void carta(grafica::Tela& t, const nucleo::Discesa& d, int x, int y, int w, int h, bool piccola) const;
  void copre(bool gia, bool su) { esteso_ = {gia, su}; }                // il radar vede tutto, piano per piano
  bool esteso(int piano) const { return esteso_[piano ? 1 : 0]; }
  static void velo(grafica::Tela& t, int x, int y, int w, int h);       // vetro scuro sotto i testi
  int mondo_x(int x) const { return (x + ox_) / 3; }                    // dalla tela al disegno originale
  int mondo_y(int y) const { return (y + oy_) / 3; }
 private:
  struct Macchia { std::vector<std::uint8_t> px; int w = 0, h = 0; };   // già triplicata; 255 = trasparente
  struct Moto { float x0, y0, x1, y1; int da; };
  struct Lume { float x, y, forza; };
  void terreno();
  void vesti();
  void costruisci(const nucleo::Discesa& d);
  void illumina(const nucleo::Discesa& d, float hx, float hy, const std::vector<Lume>& lumi);
  int livello(float x, float y) const;                                  // luce in un punto del disegno originale
  void incolla(grafica::Tela& t, const Macchia& m, float x, float y, int livello) const;
  void ombra(grafica::Tela& t, float x, float y, int rx, int ry) const;
  void segno(grafica::Tela& t, float x, float y, int r, int colore) const;
  void fiamma(grafica::Tela& t, const nucleo::Discesa& d, float hx, float hy);
  void richiamo(grafica::Tela& t, const nucleo::Discesa& d, float x, float y) const;
  const grafica::Archivio* a_;
  std::map<std::string, Macchia> figure_;
  std::array<std::array<Macchia, 5>, 4> tuta_;
  std::array<Macchia, 2> segnali_;
  std::vector<std::uint8_t> mondo_, grande_, pianta_;                   // 1600x999, triplicato, 0 roccia 1 parete 2 galleria
  std::vector<float> luce_, versox_, versoy_;                           // sulla griglia larga: quanta luce, e da dove viene
  std::vector<std::int8_t> pendio_;                                     // inclinazione delle pareti, due valori per pixel del disegno
  std::vector<std::int8_t> ghiaia_;                                     // rilievo fine del terreno, ripetuto ogni 512 pixel della tela
  std::map<int, Moto> moti_;
  Moto eroe_{};
  std::vector<int> getto_;                                              // celle attraversate dalla fiamma
  std::array<bool, 2> esteso_{};
  int piano_ = -1, tempo_ = 0, spari_ = 0, ox_ = 0, oy_ = 0;
  float angolo_ = 1.57f;
};
