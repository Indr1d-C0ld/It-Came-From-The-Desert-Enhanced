#pragma once
// L'interprete dei filmati MovE di Cinemaware, tradotto da enhanced/move.js. Bastano i comandi usati da personaggi e formiche.
#include <functional>
#include <memory>
#include <optional>

#include "grafica/archivio.hpp"

namespace grafica {

struct Posa {
  int id = 0, z = 0;
  std::size_t pc = 0;
  int attesa = 0;
  double x = 0, y = 0, vx = 0, vy = 0, ax = 0, ay = 0;
  int sx = 0, sy = 0;
  std::optional<int> w, h;
  std::uint32_t maschera = 0;
  std::vector<std::pair<int, std::unique_ptr<Posa>>> figli;      // in ordine di nascita
};

class Attore {
 public:
  Attore(const Archivio& a, const std::string& nome);
  void ricomincia();
  void parti(int traccia);                             // comincia da una traccia qualunque del filmato
  using Disegna = std::function<void(const Posa&, const Immagine&, int x, int y)>;
  void passo(const Disegna& d, int x = 0, int y = 0) { batti(radice_, x, y, d, 0); }
 private:
  void batti(Posa& o, double x, double y, const Disegna& d, int fondo);
  Posa nuova(int id, int z) const;
  const Pellicola* f_;
  std::vector<const Immagine*> immagini_;
  Posa radice_;
};

// Una figura in un quadro 320x200, con la sua maschera di colori
void dipingi(std::vector<std::uint8_t>& quadro, const Posa& k, const Immagine& s, int x, int y);

// Disegna un attore in un quadro 320x200 con i colori del fondale (255 = trasparente)
void componi(Attore& a, std::vector<std::uint8_t>& quadro, int x = 0, int y = 0);

// Scale3x: triplica un'immagine a indici arrotondando le diagonali, senza inventare colori
std::vector<std::uint8_t> triplica(const std::vector<std::uint8_t>& px, int w, int h);

}  // namespace grafica
