#pragma once
// Legge data/estratti: risorse.bin (immagini, MovE, suoni, orari, luoghi) e testi.tsv. Li scrive engine/strumenti/estrai.mjs.
#include <array>
#include <map>
#include <string>
#include <vector>

#include "nucleo/campagna.hpp"
#include "nucleo/discesa.hpp"
#include "nucleo/volo.hpp"

namespace grafica {

struct Immagine {
  int w = 0, h = 0, ox = 0, oy = 0, chiave = -1;
  std::uint32_t maschera = 0;
  std::vector<std::uint8_t> colori, px;            // colori: terne RGB, può essere vuoto
};
struct Pellicola {
  std::vector<std::string> risorse;                // nome dell'immagine, vuoto se manca
  int entrata = 0;
  std::vector<std::vector<std::array<int, 8>>> tracce;
};
struct Suono { int hz = 0; std::vector<std::uint8_t> pcm; };
struct Luogo { int fondo = 0, x0 = 0, y0 = 0, x1 = 0, y1 = 0, apre = 0, chiude = 0; };

class Archivio {
 public:
  explicit Archivio(const std::string& file);      // std::runtime_error se manca o è rovinato
  const Immagine& immagine(const std::string& n) const { return immagini_.at(n); }
  const Pellicola& pellicola(const std::string& n) const { return pellicole_.at(n); }
  bool ha(const std::string& n) const { return pellicole_.contains(n); }
  const std::vector<int>& segni(const std::string& n) const { return segni_.at(n); }                      // punti notati su un'immagine
  const std::map<std::string, Suono>& suoni() const { return suoni_; }
  const std::vector<std::uint8_t>* grezzo(const std::string& n) const { const auto i = grezzi_.find(n); return i == grezzi_.end() ? nullptr : &i->second; }      // spartiti, strumenti, MIDI
  const nucleo::Orari& orari() const { return orari_; }
  const nucleo::Nidi& nidi() const { return nidi_; }
  const nucleo::Terra& terra() const { return terra_; }
  const Luogo& luogo(int i) const { return luoghi_.at(static_cast<std::size_t>(i)); }
  const std::map<std::string, Immagine>& immagini() const { return immagini_; }
  // Quello che una mod può cambiare. Le misure le ha già controllate chi chiama
  void cambia(const std::string& nome, Immagine i) { immagini_.at(nome) = std::move(i); }
  void cambia(const std::string& nome, Suono s) { suoni_.at(nome) = std::move(s); }
  void aggiungi(const std::string& nome, std::vector<std::uint8_t> v) { grezzi_[nome] = std::move(v); }
  void orario(int luogo, int apre, int chiude);
  void strade(int percento);                       // quanto durano i viaggi, rispetto a quelli veri
 private:
  std::map<std::string, Immagine> immagini_;
  std::map<std::string, Pellicola> pellicole_;
  std::map<std::string, Suono> suoni_;
  std::map<std::string, std::vector<int>> segni_;
  std::map<std::string, std::vector<std::uint8_t>> grezzi_;
  nucleo::Orari orari_{};
  nucleo::Nidi nidi_;
  nucleo::Terra terra_;
  std::array<Luogo, nucleo::LUOGHI> luoghi_{};
};

class Testi {
 public:
  explicit Testi(const std::string& file);
  const std::string& operator()(const std::string& chiave) const;
  bool ha(const std::string& chiave) const { return t_.contains(chiave); }
  void cambia(const std::string& chiave, std::array<std::string, 2> v) { t_.at(chiave) = std::move(v); }
  const std::map<std::string, std::array<std::string, 2>>& tutti() const { return t_; }
  bool italiano = true;
 private:
  std::map<std::string, std::array<std::string, 2>> t_;
};

}  // namespace grafica
