#pragma once
// Il soggiorno del Doc che brucia. Fondale, fiamme, mano e filmato sono quelli originali; le fiamme originali fanno da sorgente a un fuoco
// simulato, e fumo, luce, bruciature, acqua, schiuma, scintille e ventilatore sono calcolati a risoluzione piena.
#include <algorithm>
#include <string>

#include "grafica/move.hpp"
#include "grafica/tela.hpp"
#include "nucleo/incendio.hpp"

class Stanza {
 public:
  static constexpr int Y0 = 28, Y1 = 456, RIGA = 54, FILMATO = 41, SCOPPIO = 31;       // area sulla tela; prima riga originale mostrata; durata e lampo del filmato
  explicit Stanza(const grafica::Archivio& a);
  void riparti();
  int pianta() const { return static_cast<int>(p_ - nucleo::piante().data()); }
  void arreda(int pianta, int fondo);                                    // quale stanza brucia, e col fondale di quale luogo; ricomincia da capo
  bool vuota() const { return std::all_of(livello_.begin(), livello_.end(), [](int h) { return !h; }); }        // niente brucia: si comincia da capo
  void filma(int quadro);                                                // un quadro del filmato: 0 lo riavvolge
  void passo(const nucleo::Incendio* q, int mx, int my);                 // un venticinquesimo di secondo; mx, my: il punto mirato, in pixel originali
  void disegna(grafica::Tela& t, const nucleo::Incendio* q, bool pistola = true) const;                   // senza incendio: il filmato
  void colori(grafica::Tavolozza& p) const;
  static int sx(int x) { return x * 3; }
  static int sy(int y) { return Y0 + (y - RIGA) * 3; }
 private:
  static constexpr int LW = 960, LH = Y1 - Y0, HW = LW / 2, HH = LH / 2, FW = LW / 4, FH = LH / 4;     // tela, calore (celle di 2 pixel), fumo e luce (di 4)
  struct Granello { float x, y, vx, vy; int vita, tipo; };               // tipo 0 brace, 1 goccia, 2 vapore, 3 schiuma, 4 scintilla
  void brucia();
  void soffia(const nucleo::Incendio* q);
  void illumina(const nucleo::Incendio* q);
  void spruzza(float x, float y, int quanti, int tipo);
  void arco(grafica::Tela& t, int xa, int ya, int xb, int yb, std::uint32_t seme) const;
  void ventilatore(grafica::Tela& t, bool destra) const;
  void mano(grafica::Tela& t, const nucleo::Incendio& q) const;
  float caso() { r_ = r_ * 1664525u + 1013904223u; return static_cast<float>(r_ >> 8) / 16777216.0f; }
  const grafica::Archivio* a_;
  const nucleo::Pianta* p_ = &nucleo::piante()[0];
  std::string fondo_ = "fondo/28";
  std::vector<grafica::Attore> fiamme_;                                  // una per zona
  grafica::Attore film_;
  std::array<int, nucleo::ZONE> livello_{}, animata_{};                // quanto brucia ogni zona, e quale fiamma originale sta girando
  std::array<float, nucleo::ZONE> nero_{};                               // quanto è annerita la zona
  std::vector<std::uint8_t> muro_, quadro_, sorgente_, ferro_;           // fondale triplicato, filmato, fiamme originali a 320x200, mano triplicata
  std::vector<float> calore_, nuovo_, fumo_, fumo2_, luce_, rumore_;
  std::vector<Granello> granelli_;
  float hx_ = 160, hy_ = 120;                                            // la mano insegue il punto mirato
  int t_ = 0, scosse_ = 0, lampo_ = 0;
  bool gira_ = false;
  float pale_ = 0;
  std::uint32_t r_ = 57;
};
