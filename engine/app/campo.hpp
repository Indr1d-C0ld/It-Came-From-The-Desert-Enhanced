#pragma once
// Il campo di battaglia del fronte di sabbia: tre carri, tre linee, formiche che escono dalla sabbia, jet radenti.
// Mostra gli ordini già eseguiti da nucleo::Fronte: qui non si decide niente. Luce, polvere, nuvole di fumo e camion sono calcolati.
#include <string>
#include <vector>

#include "app/valle.hpp"
#include "nucleo/fronte.hpp"

class Campo {
 public:
  static constexpr int Y0 = Valle::Y0, Y1 = Valle::Y1, CX = 104;          // area sulla tela; i carri stanno a sinistra
  static int fila(int linea) { return Y0 + 74 + linea * 138; }
  static int posto(int distanza) { return 128 + 138 * distanza; }
  Campo(const grafica::Archivio& a, const Valle& v);
  void riparti(const nucleo::Stato_fronte& s);
  void ordine(const nucleo::Stato_fronte& prima, int o, const nucleo::Stato_fronte& dopo);
  void sfila(int perduti);                                                // la battaglia è finita: passa il convoglio, o nessuno
  bool occupato() const { return fine_ > 0; }
  bool sfilato() const { return sfila_ > (perduti_ >= 2 ? 50 : 125); }
  void affretta();                                                        // salta alla fine dell'animazione
  void passo(std::vector<std::string>& suoni);
  // scelta: l'ordine che si sta per dare, -1 nessuno; i suoi bersagli si evidenziano
  void disegna(grafica::Tela& t, const nucleo::Stato_fronte& s, int scelta, int ora, bool sera) const;
  int corazza(int linea) const { return corazze_[static_cast<std::size_t>(linea)]; }       // quella che si vede: scende quando il morso arriva
  int carro_x(int linea) const;
 private:
  struct Figura { std::vector<std::uint8_t> px; int w = 0, h = 0, ox = 0, oy = 0; };
  struct Attore { int da, a, nato = -1, parte = 0, morde = -1, muore = -1, variante = 0; bool via = false; };       // gli istanti sono passi dall'ordine
  struct Segno { int tipo, x, y, nato; };                                 // 0..7 una formica morta, 8 la tana, 9 un cratere
  struct Bagliore { int x, y, r; float forza; };
  void chiudi();
  float dove(const Attore& q) const;
  void suolo(grafica::Tela& t, const nucleo::Stato_fronte& s, int ora) const;
  void figura(grafica::Tela& t, const Figura& g, int cx, int cy, bool ombra = false, int luce = -1) const;
  void gira(grafica::Tela& t, const Figura& g, float cx, float cy, float angolo, float px, float py, int luce, bool ombra) const;      // px, py: il perno, in pixel originali
  void carro(grafica::Tela& t, int i, bool sera) const;
  void camion(grafica::Tela& t, int x, int y, int quale, bool sera) const;
  const Valle* v_;
  std::vector<Figura> formiche_, morte_, tane_, fumo_, fiamma_, uomini_;
  Figura scafo_, torretta_, rottame_, jet_;
  std::array<std::uint8_t, 7> tinte_{};                                   // i colori della valle più vicini a quelli dei camion
  std::array<std::vector<Attore>, 3> attori_;
  std::array<int, 3> corazze_{}, dopo_{}, crollo_{};                      // crollo: il passo in cui il carro è andato perduto, 0 mai
  std::vector<Segno> segni_;
  int settore_ = 0, orologio_ = 0, t_ = 0, fine_ = 0, tiro_ = -1, colpo_ = 0, sfila_ = 0, perduti_ = 0;
};
