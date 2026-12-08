#include "detector_feixe.h"

DetectorFeixe::DetectorFeixe(const ConfigDetector& cfg) : cfg_(cfg) { para(); }

void DetectorFeixe::para() {
  fase_ = Fase::INATIVO;
  base_ = 0;
  soma_ = 0;
  contadas_ = 0;
  seguidas_ = 0;
  interrompido_ = false;
  ultima_ = 0;
}

void DetectorFeixe::iniciaCalibracao() {
  para();
  fase_ = Fase::CALIBRANDO;
}

uint16_t DetectorFeixe::limiarMv() const {
  if (fase_ != Fase::VIGIANDO) return 0;
  return (uint16_t)(base_ * (1.0f - cfg_.quedaRelativa));
}

DetectorFeixe::Saida DetectorFeixe::amostra(uint16_t mv) {
  ultima_ = mv;
  switch (fase_) {
    case Fase::INATIVO:
      return Saida::NENHUMA;

    case Fase::CALIBRANDO:
      soma_ += mv;
      if (++contadas_ < cfg_.amostrasCalibracao) return Saida::NENHUMA;
      base_ = (float)soma_ / (float)contadas_;
      if (base_ < cfg_.baseMinimaMv) {
        fase_ = Fase::INATIVO;
        return Saida::FALHA_CALIBRACAO;
      }
      fase_ = Fase::VIGIANDO;
      seguidas_ = 0;
      return Saida::CALIBRADO;

    case Fase::VIGIANDO: {
      const bool abaixo = mv < limiarMv();
      if (!interrompido_) {
        if (abaixo) {
          if (++seguidas_ >= cfg_.confirmacoes) {
            interrompido_ = true;
            seguidas_ = 0;
            return Saida::INTRUSAO;
          }
        } else {
          seguidas_ = 0;
          base_ += cfg_.alphaDeriva * ((float)mv - base_);  // segue a luz ambiente devagar
        }
      } else {
        if (!abaixo) {
          if (++seguidas_ >= cfg_.restauracoes) {
            interrompido_ = false;
            seguidas_ = 0;
            return Saida::RESTAURADO;
          }
        } else {
          seguidas_ = 0;
        }
      }
      return Saida::NENHUMA;
    }
  }
  return Saida::NENHUMA;
}
