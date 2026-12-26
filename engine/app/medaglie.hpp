#pragma once
// Gli obiettivi: l'elenco sta in data/obiettivi.tsv, un file leggibile. Qui si leggono, si misurano e se ne dipingono le icone, 48x48 a 160 colori.
#include <array>
#include <cstdint>
#include <iosfwd>
#include <map>
#include <string>
#include <utility>
#include <vector>

#include "app/annali.hpp"
#include "grafica/archivio.hpp"
#include "grafica/tela.hpp"

struct Obiettivo {
  std::string id;                                                // chiave.grado
  int categoria = 0, grado = 0, gradi = 1;                       // grado 0..3: bronzo, argento, oro, platino
  bool in_una = false;                                           // vale in una sola pellicola, non in tutte insieme
  std::string misura;
  long soglia = 1;
  std::array<std::string, 2> nome, che_cosa;                     // italiano, inglese
  std::string scena;                                             // come si dipinge
};

class Medaglie {
 public:
  static constexpr int LATO = 48, COLORI = 160, CATEGORIE = 9;
  using Icona = std::array<std::uint8_t, static_cast<std::size_t>(LATO) * LATO>;                     // 255 trasparente

  // aggiunte: file e contenuto degli obiettivi delle mod. std::runtime_error, con la riga, se qualcosa non torna
  Medaglie(const std::string& file, const grafica::Archivio& a, const std::vector<std::pair<std::string, std::string>>& aggiunte = {});
  const std::vector<Obiettivo>& elenco() const { return v_; }
  const std::array<std::string, 2>& categoria(int i) const { return categorie_[static_cast<std::size_t>(i)]; }
  long valore(const Obiettivo& o, const Annali::Conto& totali, const Annali::Conto& primati) const;
  static int stelle(const Obiettivo& o) { return std::array{1, 2, 4, 8}[static_cast<std::size_t>(o.grado)]; }

  const Icona& icona(std::size_t i) const;                       // dipinta la prima volta che serve
  static const std::array<std::uint32_t, COLORI>& colori();
  // Nella galleria i colori stanno ai posti 0..159; altrove si cercano i più simili fra quelli della scena
  void disegna(grafica::Tela& t, int x, int y, std::size_t i, int scala, bool spenta, const grafica::Tavolozza* p) const;

 private:
  void leggi(std::istream& f, const std::string& nome, const grafica::Archivio& a, bool aggiunta);
  Icona dipingi(const Obiettivo& o) const;
  const grafica::Archivio* a_;
  std::vector<Obiettivo> v_;
  std::array<std::array<std::string, 2>, CATEGORIE> categorie_;
  mutable std::map<std::size_t, Icona> fatte_;
};
