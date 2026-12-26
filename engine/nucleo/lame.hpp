#pragma once
// Il duello al coltello, a scambi: ognuno sceglie una mossa, poi si guarda chi arriva. Il rivale segue le sequenze originali.
// È la traduzione di blade-core.js, confrontata scambio per scambio da engine/test/confronto.sh --lame.
#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace nucleo {

// I numeri sono quelli delle tracce originali. DUCK_SX vale quanto DUCK_DX, solo dall'altra parte
enum Colpo : int { GUARDIA = 0, SCHIVA_DX = 1, PARA = 2, SCHIVA_SX = 3, AFFONDO = 4, FENDENTE = 5, FINTA = 6 };

struct Scambio {
  int mia = 0, sua = 0, persi = 0, dati = 0;       // persi: punti tolti a te; dati: punti tolti a lui
  bool difesa = false;                             // il suo colpo è andato a vuoto: ora è scoperto
  bool fermato = false;                            // il tuo colpo è andato a vuoto
  int contatto = 2;                                // a quale passo dell'animazione le lame si incontrano
};

struct Stato_duello {
  int gruppo = 0, traccia = 0, indice = 0, scambi = 0, fiato = 3;
  std::array<int, 2> vita{9, 9};                   // tu, lui
  int esito = 0;                                   // 1 vinto, -1 perso, 2 parità
  bool scoperto = false;                           // lui, dopo una difesa riuscita
};

struct Conti {                                     // novità del motore: contano e basta
  int a_segno = 0, a_vuoto = 0, subiti = 0, difese = 0, contrattacchi = 0, ritardi = 0;
};

class Lame {
 public:
  static constexpr int VITA = 9, FIATO = 3, SCAMBI = 18;
  Lame(std::uint32_t seme, bool ice);              // ice falso: uno degli altri tre gruppi di sequenze, o il suo
  const Stato_duello& stato() const { return s_; }
  const Conti& conti() const { return c_; }
  std::uint32_t seme() const { return seme_; }
  bool ice() const { return ice_; }
  int intento() const;                             // la sua prossima mossa
  bool posso(int m) const;
  static int costo(int m) { return m == AFFONDO ? 2 : m == FENDENTE ? 1 : 0; }
  std::optional<Scambio> scambia(int m);
  const std::vector<int>& registro() const { return registro_; }
  bool ripeti(const std::vector<int>& mosse);      // da un duello appena creato
  int consiglio() const;                           // la risposta giusta alla sua mossa

 private:
  std::uint32_t seme_;
  bool ice_;
  Stato_duello s_;
  Conti c_;
  std::vector<int> registro_;
};

std::string impronta(const Lame& l);

}  // namespace nucleo
