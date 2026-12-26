#pragma once
// La prima volta: il gioco non contiene i file di Cinemaware, quindi chiede i tre dischi Amiga a chi gioca e ne ricava le risorse.
// Senza SDL, come il gioco: la finestra gli passa mouse, tasti e file lasciati cadere.
#include <array>
#include <string>
#include <vector>

#include "grafica/caratteri.hpp"
#include "grafica/origini.hpp"
#include "grafica/tela.hpp"

class Ingresso {
 public:
  enum Esito { niente, cartella, file, esci, gioca };             // che cosa ha chiesto chi gioca con l'ultimo clic
  Ingresso(std::string dati, std::string casa, bool italiano);
  // Le risorse ci sono e vengono da questa versione della ricetta
  static bool a_posto(const std::string& dati, const std::string& casa);
  // Dove le legge il gioco: accanto ai dati (chi compila dai sorgenti) o nella cartella di chi gioca
  static std::string estratti(const std::string& dati, const std::string& casa);
  // Prova da solo: dove i dischi stavano l'ultima volta, poi nelle cartelle date. Vero se alla fine è tutto a posto
  bool da_solo(const std::vector<std::string>& posti);
  bool guarda(const std::string& percorso);                       // un file o una cartella; vero se ha completato
  Esito clic(int x, int y);
  Esito tasto(const std::string& nome);                           // i nomi di SDL: Return, Left, Right, Escape
  void muovi(int x, int y);
  void avanza() { ++t_; }
  void disegna(grafica::Tela& t, grafica::Tavolozza& p) const;
  bool pronto() const { return pronto_; }
  bool italiano() const { return it_; }
  void italiano(bool v) { it_ = v; }
  const std::string& messaggio() const { return detto_[it_ ? 0 : 1]; }
 private:
  struct Tasto { int x, w; std::array<const char*, 2> nome; Esito fa; };
  static const std::array<Tasto, 4>& tasti();
  Esito premi(std::size_t i);
  bool completa();
  const char* T(const char* it, const char* en) const { return it_ ? it : en; }
  std::string dati_, casa_;
  grafica::Originali o_;
  std::vector<std::string> usati_;
  grafica::Carattere piccolo_, medio_, grande_;
  std::array<std::string, 2> detto_;
  bool it_, pronto_ = false, male_ = false;
  int scelto_ = 0, t_ = 0;
};
