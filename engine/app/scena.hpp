#pragma once
// La scena: fondale a tutto schermo, luce del giorno, personaggi, formiche, uccelli e polvere.
#include <map>

#include "grafica/caratteri.hpp"
#include "grafica/move.hpp"

struct Quadro {
  int fondo = 28;
  int attore = -1;             // 0..4, chi parla in primo piano; 5 Elmer, 6 Dusty al microfono, 7 Billy Bob in giacca
  double ora = 9;
  bool tempesta = false;
  int cielo = -1;              // il bollettino di quest'ora: 0 sereno, 1 vento, 2 polvere, 3 temporale; -1 quando non c'è
  int abitante = -1;           // uno dei trentotto, al posto dell'attore
  bool giornale = false;       // la pagina stampata: i colori delle figure diventano inchiostro e carta
  bool registratore = false;   // le due bobine dell'anomalia
  bool quarta = false;         // finale segreto
  bool mira = false;
  bool concluso = false;
  bool carta = false;          // la carta della valle: anche lì viene sera
};

class Scena {
 public:
  explicit Scena(const grafica::Archivio& a);
  void passo(const Quadro& q);                       // un venticinquesimo di secondo
  void disegna(grafica::Tela& t, const Quadro& q);
  void colori(grafica::Tavolozza& p, const Quadro& q) const;
  void ritratto(grafica::Tela& t, int x, int y, int chi) const;
  void velo(grafica::Tela& t, int y, int h) const;
  void carta(grafica::Tela& t, int x, int y) const;
  void bobine(grafica::Tela& t, bool quarta, int x = 252, int y = 150) const;                    // il registratore, 456x176
  bool disegnato(int abitante) const { return !a_->ha("abitante/" + std::to_string(abitante)); }  // senza filmato: ha il ritratto grande
  std::vector<std::uint8_t> fotografia(int abitante, int fondo) const;                            // 320x200, solo la luce: 0 nero, 255 bianco
  int bersaglio_x() const { return bx_; }            // la formica nel mirino, in pixel della tela
  int bersaglio_y() const { return by_; }
  void riparti() { t_ = 0; formica_.ricomincia(); }
 private:
  struct Macchia { std::vector<std::uint8_t> px; int w, h, ox, oy; };
  const Macchia& macchia(const grafica::Immagine& i, bool uccello);
  void incolla(grafica::Tela& t, const Macchia& m, double x, double y, double scala, int x0 = 0, int y0 = 0, int x1 = grafica::LARGO, int y1 = grafica::ALTO) const;
  void formica(grafica::Tela& t, double x, double y, double scala, int x0 = 0, int y0 = 0, int x1 = grafica::LARGO, int y1 = grafica::ALTO);
  void posa(grafica::Tela& t, int abitante) const;
  void centra(int abitante);                         // di quanto spostare il fondale perché la persona stia in mezzo
  static void luce(std::vector<std::uint8_t>& v, bool cielo);
  const grafica::Archivio* a_;
  std::vector<grafica::Attore> attori_;
  std::map<int, grafica::Attore> gente_;             // si caricano quando servono
  grafica::Attore formica_;
  struct Pezzo { const grafica::Immagine* i; int x, y; };
  std::vector<Pezzo> pezzi_;                         // la formica del passo corrente
  std::vector<std::uint8_t> quadro_, grande_;        // 320x200 e triplicato, indici del fondale
  std::array<std::vector<std::uint8_t>, 2> luci_;    // livello per ogni pixel della tela: al coperto, all'aperto
  std::map<const grafica::Immagine*, Macchia> macchie_;
  int fondo_ = -1, chi_ = -1, sposta_ = 0, t_ = 0, bx_ = 480, by_ = 375;
  bool pulito_ = false;
};
