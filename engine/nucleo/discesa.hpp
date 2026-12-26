#pragma once
// La discesa nel formicaio: due livelli, la regina, la carica, la fuga. Traduzione di deep-core.js + echo.js (edizione «Radio Buio»),
// con il getto breve di «La riserva di Elmer». Stesso seme e stesse mosse danno sempre la stessa spedizione.
#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace nucleo {

inline constexpr int GW = 400, GH = 333, GN = GW * GH;                  // la griglia: ogni cella è 4x3 pixel del disegno originale
inline constexpr std::array<int, 4> PASSI{-GW, 1, GW, -1};              // su, destra, giù, sinistra
inline int gx(int i) { return i % GW * 4 + 2; }
inline int gy(int i) { return i / GW * 3 + 1; }
double lontano(int a, int b);

struct Sito { int pos, costo; };
struct Grotta {
  std::array<int, 2> punti{};                      // ingresso e meta
  std::vector<std::uint8_t> caselle, aperto;       // 50x37 tessere; una cella per byte
  std::vector<int> buchi;
  std::vector<Sito> siti;                          // deviazioni raggiungibili
};
struct Nidi {
  std::array<Grotta, 6> grotte;
  std::vector<std::uint8_t> svolte, nascita;       // tabelle originali dello sciame
  void prepara();                                  // calcola i siti
};
std::vector<int> campo(const Grotta& g, int da, int limite = 1 << 30);  // passi da ogni cella, -1 se irraggiungibile
std::vector<int> strada(const Grotta& g, int da, int a);

enum class Avviso { inizio, cammina, fermo, allarme, libero, mancato, vuoto, morso, pronto, fuga, kit, salvo, radio };

struct Formica { int pos, dir; bool sveglia; int angolo = -1, id = 0; bool morta = false; };
struct Nascita { int pos, fase = -1, figura = 0; };

struct Spedizione {
  std::uint32_t seme = 0, caso = 0;
  int bonus = 0, aiuti = 0, vita = 0, fuoco = 0;   // fuoco in mezzi getti
  int esito = 0;                                   // 0 in corso, 1 fuggito, -1 travolto, -2 tempo scaduto
  int piano = 0, grotta = 0, pos = 0, dir = 2;
  std::vector<int> pista, traccia, kit;
  std::vector<Formica> formiche;
  int fotogrammi = 0, muove = 0, spara = 0, attesa = 0, immune = 0;
  bool armata = false, breve = false, ultimo_breve = false, devia = false;
  int conto = 0, uccise = 0, colpo = -1;
  int segnale = 0, giro = 0, soccorsi = 0;         // soccorsi: 1 minatore, 2 radio
  std::optional<Nascita> guardia;
  Avviso avviso = Avviso::inizio;
};

struct Mossa { int tempo; char tipo; int dato; };
struct Bilancio { int passi = 0, getti = 0, morsi = 0, kit = 0; };      // telemetria, fuori dalle regole

class Discesa {
 public:
  Discesa(const Nidi& n, std::uint32_t seme, int bonus, int aiuti, int taniche, bool dosato);
  const Spedizione& stato() const { return s_; }
  const Bilancio& bilancio() const { return b_; }
  const Grotta& grotta() const { return n_->grotte[static_cast<std::size_t>(s_.grotta)]; }
  int meta() const;
  bool vicino() const { return lontano(s_.pos, meta()) <= 19; }
  bool segnale_attivo() const { return !s_.armata && !(s_.soccorsi & (1 << s_.piano)); }
  int cella(int x, int y) const;                   // la cella percorribile più vicina a un punto del disegno, -1 se lontana

  void segui();                                    // verso la meta
  void vai(int cella);
  void ferma();
  void spara();
  void usa();
  void cambia_meta();
  void getto(bool breve);
  void passo(int dir = -1);                        // un venticinquesimo di secondo; dir 0..3 se si guida a mano

  int tempo() const { return tempo_; }
  const std::vector<Mossa>& mosse() const { return mosse_; }
  bool ripeti(const std::vector<Mossa>& m, int tempo);                  // rifà le mosse di un salvataggio; false se non tornano

 private:
  bool nota(char tipo, int dato = 0);
  int caso(int n);
  void entra(int piano);
  void soccorri();
  void schiudi();
  void incammina(int dest);
  const Nidi* n_;
  Spedizione s_;
  Bilancio b_;
  std::vector<Mossa> mosse_;
  int tempo_ = 0, mano_ = -1, id_ = 0;
};

std::string impronta(const Discesa& d);

}  // namespace nucleo
