#pragma once
// La strada del ritorno vista dall'alto: il Doc, il contatto da riportare a casa, le formiche, i razzi, il furgone.
// Mostra i passi già fatti da nucleo::Soccorso: qui non si decide niente. Persone, mezzi, luce e sabbia sono calcolati a risoluzione piena.
#include <algorithm>
#include <string>
#include <vector>

#include "app/valle.hpp"
#include "nucleo/soccorso.hpp"

class Pista {
 public:
  static constexpr int Y0 = Valle::Y0, Y1 = Valle::Y1, DURATA = 4, DOC = 5;      // DURATA: passi di animazione per un ordine
  struct Aria { int ora = Valle::giorno; bool sera = false, tempesta = false; };
  Pista(const grafica::Archivio& a, const Valle& v);
  void riparti(const nucleo::Soccorso& f);
  void ordine(const nucleo::Stato_soccorso& prima, const nucleo::Soccorso& f, int durata = DURATA);        // un ordine appena eseguito
  void chiudi(bool salvo);                                                       // il furgone riparte, o lo sciame passa
  bool occupato() const { return t_ < durata_; }
  bool chiuso() const { return fine_ > (salvo_ ? 70 : 55); }
  void affretta() { t_ = durata_; }
  void passo(std::vector<std::string>& suoni);
  nucleo::Posto punto(int px, int py) const { return {px / 3, (py - Y0 + static_cast<int>(camera_)) / 3}; }     // dalla tela al campo
  // via: gli ordini da mostrare a puntini; guida: le quattro mosse intorno al Doc, verdi o rosse
  void disegna(grafica::Tela& t, const nucleo::Soccorso& f, const std::vector<int>& via, bool guida, Aria a, float frazione) const;
  void radar(grafica::Tela& t, const nucleo::Soccorso& f, int x, int y) const;                  // 128x80
  void mappa(grafica::Tela& t, const nucleo::Soccorso& f, int x, int y) const;                  // 320x200, con il percorso fatto
  void persona(grafica::Tela& t, float x, float y, float angolo, float fase, int chi, int luce, int sotto = Y1) const;
 private:
  struct Figura { std::vector<std::uint8_t> px; int w = 0, h = 0; };
  struct Bagliore { float x, y, r, forza; };
  void suolo(grafica::Tela& t, const nucleo::Soccorso& f, Aria a, float dx, float dy, float angolo) const;
  void figura(grafica::Tela& t, const Figura& g, int x, int y, bool ombra = false, int luce = -1) const;
  void quadro(grafica::Tela& t, int x, int y, int w, int h, int tinta, int luce) const;
  void ombra(grafica::Tela& t, int x, int y, int w, int h) const;
  void furgone(grafica::Tela& t, int x, int y, int fari) const;
  void mezzo(grafica::Tela& t, int chi, int x, int y) const;                                    // quello che il contatto ha dovuto lasciare
  const Valle* v_;
  std::vector<Figura> formiche_, fumo_, fiamma_, tane_;
  Figura biplano_;
  nucleo::Stato_soccorso prima_;
  nucleo::Posto dietro_, dietro_prima_;                                          // il contatto segue i passi del Doc
  std::array<float, 2> fra(const nucleo::Posto& da, const nucleo::Posto& a, float k) const;     // in pixel del campo triplicato
  float quanto(float frazione) const { return std::min(1.f, (static_cast<float>(t_) + (t_ < durata_ ? frazione : 0.f)) / static_cast<float>(durata_)); }
  struct Sguardo { float camera = 0, doc = 1.57f, amico = -1.57f; };             // avanza col passo; fra un passo e l'altro si interpola
  Sguardo ora_, prima_ora_;
  nucleo::Stato_soccorso adesso_;
  mutable float camera_ = 0;                                                    // quella dell'ultimo disegno: serve ai clic
  int t_ = DURATA, durata_ = DURATA, orologio_ = 0, fine_ = 0, morso_ = 99, settore_ = 0;
  bool salvo_ = false;
};
