#pragma once
// La musica: suona gli spartiti Aegis Sonix dell'Amiga con i loro strumenti, e i MIDI della versione DOS con strumenti sintetizzati qui.
// Non conosce SDL: riempie un blocco di campioni stereo quando qualcuno lo chiede.
#include <array>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "grafica/archivio.hpp"

class Musica {
 public:
  static constexpr int HZ = 48000, BRANI = 17;
  enum Versione { amiga, dos };
  // Nell'ordine del disco. Il titolo è nostro, il nome è quello del file originale
  struct Brano { const char *nome, *it, *en, *dove, *where; };
  static const std::array<Brano, BRANI>& brani();
  static int numero(const std::string& nome);                    // -1 se non c'è

  explicit Musica(const grafica::Archivio& a);
  ~Musica();
  bool ha(int brano, Versione v) const;                          // un brano non fu mai portato su DOS
  // Passa a quel brano sfumando quello che suona; -1 sfuma e tace. giri: quante volte di fila, 0 = sempre
  void suona(int brano, Versione v, int giri = 0);
  void genera(float* stereo, int campioni);                      // sostituisce il contenuto: sinistra, destra, ...
  int brano() const;                                             // quello che suona o sta per suonare, -1 silenzio
  bool finito() const;                                           // ha suonato tutti i giri richiesti
  double secondi() const;                                        // da quando è partito
  const std::array<float, 512>& onda() const { return onda_; }   // gli ultimi campioni, per l'oscilloscopio
  const std::array<float, 16>& livelli() const { return livelli_; }                                         // una lancetta per canale

  struct Suonatore {
    virtual ~Suonatore() = default;
    virtual void aggiungi(float* stereo, int campioni, float da, float a, std::array<float, 16>& livelli) = 0;
    virtual int giri() const = 0;                                // quante volte è già arrivato in fondo
  };

 private:
  std::unique_ptr<Suonatore> prepara(int brano, Versione v) const;
  const grafica::Archivio* a_;
  std::unique_ptr<Suonatore> ora_, prima_;
  int brano_ = -1, giri_ = 0, versione_ = amiga;
  float volume_ = 0, volume_prima_ = 0;
  double secondi_ = 0;
  std::array<float, 512> onda_{};
  std::size_t scritto_ = 0;
  std::array<float, 16> livelli_{};
  std::vector<float> eco_;
  std::size_t testa_ = 0;
  std::array<float, 2> sordo_{};
};
