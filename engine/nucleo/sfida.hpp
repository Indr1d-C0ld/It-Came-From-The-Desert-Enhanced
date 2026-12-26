#pragma once
// La sfida con Ice: due auto si corrono incontro. Vento e inerzia spostano la tua; conta dove sei quando le auto si toccano.
// È la traduzione di ice-core.js, confrontata passo per passo da engine/test/confronto.sh --sfida.
#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace nucleo {

struct Corsa {
  int giro = 0;                                    // quante sfide ci sono già state, 0..5: più sono, più stretta è la fascia
  int tempo = 0, limite = 250, dopo = 0;
  double x = 0, spinta = 0;                        // posizione 0..363 e velocità di lato
  int distanza = 17;                               // 17 lontano, 1 addosso; sotto 3 non si può più frenare
  int esito = 0;                                   // 1 Ice sterza, 2 hai frenato, 3 impatto
};

struct Telemetria {                                // novità del motore: niente di tutto questo cambia le regole
  std::vector<float> traccia;                      // la posizione a ogni passo
  int in_fascia = 0, correzioni = 0;
  double spinta_max = 0;
};

class Sfida {
 public:
  static constexpr int SFIDE = 6, CODA = 34;
  Sfida(std::uint32_t seme, int giro);
  const Corsa& stato() const { return s_; }
  const Telemetria& telemetria() const { return t_; }
  std::uint32_t seme() const { return seme_; }
  double fase() const { return fase_; }
  std::array<int, 2> fascia() const { return {120 + 10 * s_.giro, 260 - 10 * s_.giro}; }      // estremi esclusi
  bool in_fascia() const { return s_.x > fascia()[0] && s_.x < fascia()[1]; }
  bool puo_frenare() const { return !s_.esito && s_.distanza >= 3; }
  double margine() const;                          // pixel dal bordo più vicino, negativo se fuori
  double vento() const;                            // da che parte tira adesso, segno e forza
  void passo(int sterzo, bool freno);              // un venticinquesimo di secondo; sterzo -1, 0, 1

 private:
  std::uint32_t seme_;
  double fase_;
  Corsa s_;
  Telemetria t_;
  int ultimo_ = 0;
};

std::string impronta(const Sfida& s);

}  // namespace nucleo
