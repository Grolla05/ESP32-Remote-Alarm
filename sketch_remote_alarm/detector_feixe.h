#pragma once
// Detector de intrusão por feixe de luz (laser/LED apontado para um LDR), C++ puro.
//
// 1. CALIBRANDO: ao armar, faz a média de N leituras -> linha de base.
//    Base abaixo do mínimo = feixe desalinhado/ausente -> FALHA_CALIBRACAO.
// 2. VIGIANDO: intrusão = leitura abaixo de base * (1 - quedaRelativa) por
//    `confirmacoes` amostras seguidas (ignora piscadas, sombras rápidas, ruído).
//    Enquanto a leitura está normal, a base acompanha devagar a luz ambiente
//    (média móvel exponencial): limiar dinâmico, sem falso disparo ao entardecer.
// 3. Depois da intrusão, só gera outra quando o feixe ficar restaurado por
//    `restauracoes` amostras seguidas (um evento por interrupção).
#include <stdint.h>

struct ConfigDetector {
  uint16_t amostrasCalibracao = 25;     // ~0,5 s amostrando a cada 20 ms
  float    quedaRelativa      = 0.35f;  // 35% abaixo da base = feixe cortado
  uint8_t  confirmacoes       = 5;      // amostras seguidas para confirmar
  uint8_t  restauracoes       = 10;     // amostras seguidas para considerar restaurado
  uint16_t baseMinimaMv       = 400;    // abaixo disso o feixe não está chegando no LDR
  float    alphaDeriva        = 0.002f; // velocidade com que a base segue o ambiente
};

class DetectorFeixe {
 public:
  enum class Fase : uint8_t { INATIVO, CALIBRANDO, VIGIANDO };
  enum class Saida : uint8_t { NENHUMA, CALIBRADO, FALHA_CALIBRACAO, INTRUSAO, RESTAURADO };

  explicit DetectorFeixe(const ConfigDetector& cfg = ConfigDetector());

  void iniciaCalibracao();
  void para();
  // Entrega uma leitura do LDR em mV. Retorna o que aconteceu nesta amostra.
  Saida amostra(uint16_t mv);

  Fase fase() const { return fase_; }
  float base() const { return base_; }
  uint16_t limiarMv() const;
  bool interrompido() const { return interrompido_; }
  uint8_t consecutivas() const { return seguidas_; }
  uint16_t ultimaMv() const { return ultima_; }

 private:
  ConfigDetector cfg_;
  Fase     fase_;
  float    base_;
  uint32_t soma_;
  uint16_t contadas_;
  uint8_t  seguidas_;
  bool     interrompido_;
  uint16_t ultima_;
};
