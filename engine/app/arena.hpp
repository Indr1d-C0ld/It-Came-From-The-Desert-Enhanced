#pragma once
// Il piazzale del drive-in visto dall'alto: due auto coi fari accesi, due uomini in mezzo. Le figure e i movimenti sono quelli
// originali del filmato KFAN, ingranditi quattro volte; terreno, luci, ombre e automobili sono calcolati a risoluzione piena.
#include <optional>

#include "grafica/move.hpp"
#include "grafica/tela.hpp"
#include "nucleo/lame.hpp"

struct Azione { nucleo::Scambio q; int eta = 0; };          // lo scambio che si sta vedendo
enum class Rivale { nick, eddie, billy, ice };

class Arena {
 public:
  static constexpr int Y0 = 28, Y1 = 428, DURATA = 12;      // dove sta il piazzale sulla tela; quanti passi dura uno scambio
  explicit Arena(const grafica::Archivio& a);
  void riparti(Rivale chi, bool sala = false);              // sala: non il drive-in, ma la sede della Società di Nettuno
  void passo(const nucleo::Lame& l, const std::optional<Azione>& a, bool finito);
  void disegna(grafica::Tela& t, const nucleo::Lame& l, const std::optional<Azione>& a) const;
  void colori(grafica::Tavolozza& p) const;
 private:
  struct Figura { std::vector<std::uint8_t> px; int x = 0, y = 0, w = 0, h = 0; };       // già ingrandita, 255 = trasparente
  static constexpr int GW = 240, GH = 100, RAGGI = 720;                                  // griglia della luce, una cella ogni 4 pixel
  Figura ingrandisci(const std::vector<std::uint8_t>& quadro) const;
  void posa(Figura& f, int traccia, int eta, int x, int y, bool rivale);
  void illumina();
  void automobile(bool destra);
  void tempio();
  void incolla(grafica::Tela& t, const Figura& f, float buio) const;
  grafica::Attore attore_;
  const grafica::Archivio* a_;
  Rivale chi_ = Rivale::ice;
  Figura io_, lui_;
  std::array<Figura, 2> folla_;
  std::array<int, 6> ultima_{-1, -1, -1, -1, -1, -1};
  std::vector<std::uint8_t> panche_, tarsia_;               // lo stesso per la sala: panche e candelabri, legno intarsiato
  bool sala_ = false;
  std::vector<std::uint8_t> auto_, terra_;                  // piazzale intero: indici delle auto (255 = niente) e grana del terreno
  struct Faro { float x, y; std::vector<float> forza, distanza, tonda; std::vector<std::int16_t> raggio; };
  std::array<Faro, 4> fari_;
  std::vector<float> fondo_, luce_, piena_;                 // luce senza fari, luce di adesso, luce senza ombre
  int t_ = 0;
};
