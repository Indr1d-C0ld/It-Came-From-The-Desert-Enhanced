#pragma once
// Caratteri bitmap a passo fisso, file PSF2 con tabella Unicode.
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

#include "grafica/tela.hpp"

namespace grafica {

class Carattere {
 public:
  explicit Carattere(const std::string& file);
  int w() const { return w_; }
  int h() const { return h_; }
  int misura(std::string_view s) const;
  int scrivi(Tela& t, int x, int y, std::string_view s, Colore c, bool ombra = true) const;     // restituisce la x finale
  void a_destra(Tela& t, int x, int y, std::string_view s, Colore c) const { scrivi(t, x - misura(s), y, s, c); }
  void al_centro(Tela& t, int x, int y, std::string_view s, Colore c) const { scrivi(t, x - misura(s) / 2, y, s, c); }
  std::vector<std::string> righe(std::string_view s, int largo) const;                          // a capo fra le parole
  // Scrive un paragrafo e restituisce la y sotto l'ultima riga; oltre `righe_max` taglia con i puntini
  int paragrafo(Tela& t, int x, int y, int largo, std::string_view s, Colore c, int righe_max = 99) const;
  bool ha(char32_t c) const { return dove_.contains(c); }
 private:
  int w_ = 0, h_ = 0, passo_ = 0;
  std::vector<std::uint8_t> bit_;
  std::unordered_map<char32_t, int> dove_;
};

std::vector<char32_t> utf8(std::string_view s);

// Nei testi un tasto si scrive col nome che ha di partenza fra graffe, «{G}» o «{Spazio}». Qui si dice come si chiama adesso
using Sigle = std::unordered_map<std::string, std::string>;
void imposta_sigle(Sigle s);
std::string espandi(std::string_view s);                         // quello che non è una sigla resta com'è

}  // namespace grafica
