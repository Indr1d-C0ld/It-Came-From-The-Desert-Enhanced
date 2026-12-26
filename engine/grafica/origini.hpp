#pragma once
// I dischi originali di chi gioca: li legge, ne spacchetta i pezzi e con la ricetta (data/ricetta.bin) rifà risorse.bin e testi.tsv.
// La ricetta contiene soltanto il materiale nostro: quello di Cinemaware è scritto come «copia tanti byte da qui» e senza i dischi non esiste.
// Accetta i tre dischi Amiga come .zip o .adf, con qualunque nome, e se ci sono i .MID della versione DOS.
#include <array>
#include <cstdint>
#include <filesystem>
#include <map>
#include <string>
#include <vector>

namespace grafica {

using Byte = std::vector<std::uint8_t>;

std::string sha256(const std::uint8_t* d, std::size_t n);
inline std::string sha256(const Byte& b) { return sha256(b.data(), b.size()); }

struct Ricetta;

class Originali {
 public:
  static constexpr int DISCHI = 3, BRANI_DOS = 16;
  static constexpr std::size_t DISCO = 901120;
  // Un file, una cartella (anche con sottocartelle) o un archivio .zip che contiene il resto. Ritorna quanti pezzi nuovi ha riconosciuto
  int cerca(const std::filesystem::path& p);
  bool disco(int i) const { return !dischi_[static_cast<std::size_t>(i)].empty(); }
  bool completi() const { return disco(0) && disco(1) && disco(2); }
  const std::map<std::string, Byte>& midi() const { return midi_; }
  int estranei() const { return estranei_; }                                   // dischi Amiga veri, ma di un'altra edizione
  // Tutto ciò da cui si può copiare, sempre nello stesso ordine
  Byte miniera() const;
 private:
  void guarda(const std::string& nome, const Byte& b, int profondo);
  std::array<Byte, DISCHI> dischi_;
  std::map<std::string, Byte> midi_;
  int estranei_ = 0, nuovi_ = 0;
};

// Rifà i due file in «dove». Senza i MIDI la versione DOS delle musiche manca e resta quella Amiga
void ricostruisci(const std::string& ricetta, const Originali& o, const std::filesystem::path& dove);
std::string impronta_ricetta(const std::string& ricetta);                      // cambia con ogni versione: chi ha risorse vecchie le rifà

}  // namespace grafica
