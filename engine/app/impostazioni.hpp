#pragma once
// Le impostazioni: che cosa si regola, fra quali valori, e come se ne corregge l'immagine. Non conosce SDL né lo schermo.
//   <partita>.impostazioni    una riga per voce, «chiave valore»; i tasti in «tasto.nome», separati da tabulatori
// Una voce nuova si aggiunge in V e in righe(): la pagina, il file e il ripristino la conoscono già.
#include <array>
#include <string>
#include <vector>

#include "app/comandi.hpp"
#include "grafica/tela.hpp"

class Impostazioni {
 public:
  enum V {
    intero, finestra, quadro, punti, righe_tubo, vsync, limite, luminosita, contrasto, saturazione, gamma, occhi, contaquadri,
    generale, musica, effetti, motore, ambiente, versione, quando, mono, sfondo,
    prontezza, morta, vibra,
    velocita, lingua, da_solo, avvio, ferma, ripesca,
    testi_chiari, annunci, avvisi, sigle, mirino, puntatore, fluido,
    VOCI
  };
  enum Pagina { schermo, suono, tastiera, gamepad, gioco, interfaccia, PAGINE };
  enum Quadro_ { proporzione, stirata, multipli };
  enum Punti_ { puliti, netti, morbidi };
  struct Riga {
    V v; const char* chiave; Pagina pagina; std::array<const char*, 2> nome, spiega;
    int da, a, passo, serie; const char* unita;                  // unità: solo per i numeri
    std::vector<std::array<const char*, 2>> scelte;              // le parole, una per valore da `da` in su
    bool azione = false;                                         // non è un valore: fa qualcosa
  };
  static const std::vector<Riga>& righe();                       // in ordine di pagina
  static const Riga& riga(V v);
  static const std::array<std::array<const char*, 2>, PAGINE>& pagine();
  static bool del_suono(V v) { return v >= generale && v <= quando; }                                // queste stanno nel file della musica, con la pagina F4

  Impostazioni();
  int di(V x) const { return v_[x]; }
  void metti(V x, int n);                                        // dentro i limiti
  int percento() const;                                          // la velocità di gioco
  static std::string valore(const Riga& r, int v, bool italiano);
  std::string scrivi() const;
  void leggi(const std::string& testo);                          // le righe che non capisce le salta
  void correggi(grafica::Tavolozza& p) const;                    // luce, contrasto, colori: l'ultima cosa prima dello schermo
  static std::array<int, 4> riquadro(int modo, int largo, int alto);                                 // dove va l'immagine: x, y, larga, alta
  Comandi tasti;

 private:
  std::array<int, VOCI> v_{};
};
