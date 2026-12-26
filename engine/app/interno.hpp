#pragma once
// Una casa di sera: la stanza a schermo pieno, chi ti ha invitato dietro il tavolo, tre cose da guardare, un oggetto e una cornice alla parete.
#include <optional>

#include "grafica/caratteri.hpp"
#include "grafica/move.hpp"

class Interno {
 public:
  struct Riquadro { int x, y, w, h; bool ha(int px, int py) const { return px >= x && py >= y && px < x + w && py < y + h; } };
  struct Tracce { bool lutto = false, valigia = false, cenere = false, resa = false, senza = false, sigillo = false, cupa = false; int visite = 0; };      // quello che è successo a chi ci abita
  explicit Interno(const grafica::Archivio& a) : a_(&a) {}
  void accogli(int chi, int fondo, int tinta, bool incrinata, const std::vector<std::uint8_t>& foto, const Tracce& segni, nucleo::Cielo cielo);      // foto: 320x200, solo la luce, per la cornice
  void apri(int turno, bool spenta, nucleo::Cielo cielo);                // la stanza di uno dei tre del turno di notte, senza nessuno
  static Riquadro ricordo(int turno, int sposta);                         // l'oggetto da recuperare sul tavolo
  void vuota(grafica::Tela& t, int sposta, bool vista, bool scelta) const;
  void ombra(grafica::Tela& t, int x, int y, int w, int h) const;        // un velo sopra la stanza, per scriverci
  int ospite() const { return chi_; }
  void congeda() { chi_ = -1; }
  void passo();
  void disegna(grafica::Tela& t, unsigned viste, int scelta) const;      // viste: un bit per ognuna delle tre cose; scelta: 0..2, 3 l'oggetto, 4 la cornice
  void colori(grafica::Tavolozza& p) const;
  Riquadro posto(int k) const;                                           // dove si tocca: 0 diario, 1 fotografia, 2 lettera, 3 oggetto, 4 cornice
 private:
  void carica(int stanza);
  void dipingi(grafica::Tela& t, int sposta) const;                      // la stanza, le luci e il cielo dietro i vetri
  void angoli(grafica::Tela& t, const Riquadro& q) const;
  void segni(const Tracce& s);
  grafica::Colore vicino(int r, int g, int b) const;
  const grafica::Archivio* a_;
  int chi_ = -1, stanza_ = 0, t_ = 0, sposta_ = 0, scende_ = 0, ow_ = 0, oh_ = 0;
  std::optional<grafica::Attore> attore_;
  std::vector<std::uint8_t> persona_, cosa_, cornice_, sfondo_;          // persona: 640x400, 255 trasparente
  const grafica::Immagine* i_ = nullptr;
  bool spenta_ = false, senza_ = false;
  nucleo::Cielo cielo_ = nucleo::Cielo::sereno;
  std::array<std::uint8_t, 160> buio_{}, lampo_{}, polvere_{};
  std::array<bool, 160> notte_{};                                        // i colori del cielo
  std::array<std::uint8_t, 4> pioggia_{};
  std::array<std::uint32_t, 48> volto_{};
};
