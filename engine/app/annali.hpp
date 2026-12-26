#pragma once
// Gli annali: quello che resta fra una pellicola e l'altra. Misure, storia delle pellicole, esiti dei minigiochi, tempo passato, obiettivi ottenuti.
// I conti di una pellicola si ricavano sempre dallo stato della campagna: ricaricare un salvataggio non conta due volte.
#include <array>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "nucleo/campagna.hpp"

class Annali {
 public:
  using Conto = std::map<std::string, long>;
  struct Misura { const char *chiave, *it, *en; int gruppo; bool massimo = false; };               // massimo: vale la migliore, non la somma
  static const std::vector<Misura>& misure();
  static const std::array<std::array<const char*, 2>, 7>& gruppi();
  static bool nota(const std::string& chiave);                   // esiste questa misura?

  enum Gioco_ { discesa, fuga, sfida, duello, incendio, volo, convoglio, soccorso, GIOCHI };
  static const std::array<std::array<const char*, 2>, GIOCHI>& giochi();
  enum Attivita { scena = GIOCHI, valle, paese, visita, notte, pagine, ATTIVITA };
  static const std::array<std::array<const char*, 2>, 6>& attivita();                                // da `scena` in poi

  struct Pellicola {                                             // una partita, finita o lasciata a metà
    std::uint32_t seme = 0, impronta = 0;
    unsigned episodi = 0;
    int finale = -1, giorno = 0, notti = 0, distretti = 0, fiducia = 0, nastri = 0, punti = 0, scelte = 0, secondi = 0;      // finale -1: lasciata a metà
    bool segreto = false;
    std::string data;
    Conto conto;                                                 // le sue misure, solo se è a metà: se riprende si tolgono dai totali
  };
  struct Prova { int gioco = 0, esito = 0, valore = 0; bool libera = false, lenta = false; };                      // esito: 1 riuscita, 0 no, 2 pari
  struct Primato { int prove = 0, riuscite = 0, migliore = 0, serie = 0, serie_migliore = 0; };
  struct Giornata { std::array<int, 3> distretti{}; int fiducia = 0, cariche = 0, danno = 0, minuti = 0, emergenze = 0, perse = 0, umore = 0, tensione = 0, scelte = 0; };

  static Conto leggi(const nucleo::Campagna& c);                 // le misure di una pellicola
  static int punti(const nucleo::Campagna& c);
  static std::uint32_t impronta(const std::vector<int>& registro, std::uint32_t seme, std::size_t quante);
  static std::vector<Giornata> giornate(const nucleo::Orari& o, const nucleo::Campagna& c);       // rigioca la pellicola e fotografa ogni sera

  // Una pellicola finita o abbandonata entra nella storia. Se era già stata lasciata a metà e poi ripresa, la metà non si conta due volte
  bool archivia(const nucleo::Campagna& c, int secondi, const std::string& data);
  bool archiviata(const nucleo::Campagna& c) const;
  void segna(const Prova& p);
  Conto totali(const nucleo::Campagna& c, const Conto& raccolte) const;                               // tutto quanto, pellicola in corso compresa
  Conto primati(const nucleo::Campagna& c, const Conto& raccolte) const;                              // il meglio in una sola pellicola

  std::string scrivi() const;
  bool leggi_testo(const std::string& t);                        // falso, e niente cambia, se è rovinato

  std::vector<Pellicola> storia;
  std::vector<Prova> prove;                                      // le ultime cinquecento
  std::array<Primato, GIOCHI> primato{};
  std::array<Primato, GIOCHI> lente{};                           // quelle in tempo reale fatte al rallentatore: né primati, né serie, né obiettivi
  std::array<long, ATTIVITA> tempo{};                            // in venticinquesimi di secondo
  long tasti = 0, clic = 0, avvii = 0;
  std::map<std::string, std::string> ottenuti;                   // obiettivo -> giorno, pellicola

 private:
  static bool prosegue(const Pellicola& p, const nucleo::Campagna& c);                               // c riprende da dove p si era fermata
  Conto somma_, meglio_;
};
