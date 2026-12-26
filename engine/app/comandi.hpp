#pragma once
// I comandi: quale tasto della tastiera o del gamepad fa che cosa. Non conosce SDL: i tasti arrivano col nome che SDL dà loro («Space», «F10», «leftshoulder»).
#include <array>
#include <string>
#include <vector>

#include "grafica/caratteri.hpp"

enum class Tasto { nessuno, su, giu, sinistra, destra, invio, esc, spazio, mappa, taccuino, aiuto, lingua, pannello, salva, carica, guida, usa, segnale, getto, pausa, radio, colonia, obiettivi, annali, musica, impostazioni, mod, schermo, n1, n2, n3, n4, n5, n6, n7, n8, n9 };

class Comandi {
 public:
  enum Colonna { primo, secondo, pad, COLONNE };
  struct Azione { Tasto t; const char *chiave, *it, *en, *dove, *where; std::array<const char*, COLONNE> serie; };
  static constexpr std::size_t AZIONI = 25;
  static const std::array<Azione, AZIONI>& azioni();
  static bool riservato(const std::string& nome, bool pad);      // Esc, Invio e i numeri valgono sempre, e non si danno ad altro
  static std::string detto(const std::string& nome, bool pad, bool italiano);                        // come si scrive sullo schermo

  Comandi() { serie(); }
  void serie();
  void serie(Colonna c);
  const std::string& di(std::size_t azione, Colonna c) const { return k_[azione][c]; }
  Tasto quale(const std::string& nome, bool pad) const;
  // Assegna; se il tasto era di un'altra azione glielo toglie, e dice quale: AZIONI se di nessuna
  std::size_t metti(std::size_t azione, Colonna c, const std::string& nome);
  void togli(std::size_t azione, Colonna c) { k_[azione][c].clear(); }
  grafica::Sigle sigle(bool pad, bool italiano) const;           // per i testi del gioco
  std::string scrivi() const;                                    // una riga per azione
  bool leggi(const std::string& riga);                           // falso se non è una riga sua
  bool operator==(const Comandi&) const = default;

 private:
  std::array<std::array<std::string, COLONNE>, AZIONI> k_;
};
