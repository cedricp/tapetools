#pragma once
#include <cmath>
#include <complex>
#include <vector>
#include <algorithm>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

// Cellule IIR du 1er ordre en double précision (Direct Form II Transposed)
struct FirstOrderSection {
    double b0 = 1.0, b1 = 0.0, a1 = 0.0;
    double z1 = 0.0;

    void reset() { z1 = 0.0; }

    inline double process(double x) {
        double y = b0 * x + z1;
        z1 = b1 * x - a1 * y;
        return y;
    }

    // Passe-haut analogique s / (s + wc) discrétisé par transformée bilinéaire
    void setHighPass(double fc, double fs) {
        double wd = 2.0 * fs * std::tan(M_PI * fc / fs);
        double k = 2.0 * fs;
        double norm = k + wd;
        b0 =  k / norm;
        b1 = -k / norm;
        a1 = (wd - k) / norm;
    }

    // Passe-bas analogique wc / (s + wc) discrétisé par transformée bilinéaire
    void setLowPass(double fc, double fs) {
        double wd = 2.0 * fs * std::tan(M_PI * fc / fs);
        double k = 2.0 * fs;
        double norm = k + wd;
        b0 = wd / norm;
        b1 = wd / norm;
        a1 = (wd - k) / norm;
    }

    // Évalue la réponse complexe H(e^{j*w}) à la fréquence f
    std::complex<double> evalResponse(double f, double fs) const {
        double w = 2.0 * M_PI * f / fs;
        std::complex<double> z_inv = std::polar(1.0, -w);
        return (b0 + b1 * z_inv) / (1.0 + a1 * z_inv);
    }
};

class WowFlutterAnalyzer {
public:
    enum class DetectorMode {
        Weighted_RMS,   // Norme JIS / NAB (WRMS)
        QuasiPeak_DIN,  // Norme DIN 45507 / IEC 60386
        Unweighted_RMS  // Linéaire (sans pondération 4 Hz, juste blocage DC < 0.2 Hz)
    };

    void init(double sample_rate) {
        fs_ = sample_rate;

        // 4 poles config of IEC 60386 / DIN 45507 filter
        hp1_.setHighPass(0.65, fs_);
        hp2_.setHighPass(1.65, fs_);
        lp1_.setLowPass(10.0, fs_);
        lp2_.setLowPass(22.0, fs_);

        // exact 4Hz gain from 0.00 dB at 4 Hz
        std::complex<double> h4 = hp1_.evalResponse(4.0, fs_)
                                * hp2_.evalResponse(4.0, fs_)
                                * lp1_.evalResponse(4.0, fs_)
                                * lp2_.evalResponse(4.0, fs_);
        gain_4hz_ = 1.0 / std::abs(h4);

        // DC hi pass filter for Unweighted (0.2 Hz)
        unweighted_dc_block_.setHighPass(0.2, fs_);

        // detectors time constants (IEC 60386 / JIS)
        // WRMS (JIS) : integration constant ~200 ms
        alpha_rms_ = 1.0 - std::exp(-1.0 / (0.200 * fs_));

        // Quasi-Peak (DIN 45507) : temps de montée ~60 ms, relâchement ~500 ms
        alpha_qp_attack_  = 1.0 - std::exp(-1.0 / (0.060 * fs_));
        alpha_qp_release_ = 1.0 - std::exp(-1.0 / (0.500 * fs_));

        reset();
    }

    void reset() {
        hp1_.reset(); hp2_.reset();
        lp1_.reset(); lp2_.reset();
        unweighted_dc_block_.reset();
        rms_sq_ = 0.0;
        qp_env_ = 0.0;
        last_weighted_ = 0.0;
    }

    // Traite un échantillon de déviation brute en % : ((f_inst - f_ref) / f_ref) * 100.0
    // Retourne la valeur W&F en % selon le mode choisi
    double processSample(double raw_deviation_percent, DetectorMode mode = DetectorMode::Weighted_RMS) {
        double weighted = 0.0;

        if (mode == DetectorMode::Unweighted_RMS) {
            weighted = unweighted_dc_block_.process(raw_deviation_percent);
        } else {
            double s = raw_deviation_percent;
            s = hp1_.process(s);
            s = hp2_.process(s);
            s = lp1_.process(s);
            s = lp2_.process(s);
            weighted = s * gain_4hz_;
        }

        // Détecteur WRMS (JIS)
        rms_sq_ += alpha_rms_ * (weighted * weighted - rms_sq_);
        double wrms_val = std::sqrt(std::max(0.0, rms_sq_));

        // Détecteur Quasi-Crête (DIN 45507)
        double abs_val = std::abs(weighted);
        if (abs_val > qp_env_) {
            qp_env_ += alpha_qp_attack_ * (abs_val - qp_env_);
        } else {
            qp_env_ += alpha_qp_release_ * (abs_val - qp_env_);
        }

        last_weighted_ = weighted;

        return (mode == DetectorMode::QuasiPeak_DIN) ? qp_env_ : wrms_val;
    }

    // Accès à l'onde pondérée instantanée (utile pour tracer le graphe temporel ou la FFT W&F)
    double getWeightedSample(double raw_deviation_percent) {
        double s = raw_deviation_percent;
        s = hp1_.process(s);
        s = hp2_.process(s);
        s = lp1_.process(s);
        s = lp2_.process(s);
        return s * gain_4hz_;
    }

    double getLastWeightedSample() const { return last_weighted_; }

private:
    double fs_ = 48000.0;
    double gain_4hz_ = 1.0;

    FirstOrderSection hp1_, hp2_, lp1_, lp2_;
    FirstOrderSection unweighted_dc_block_;

    double alpha_rms_ = 0.0;
    double alpha_qp_attack_ = 0.0;
    double alpha_qp_release_ = 0.0;

    double rms_sq_ = 0.0;
    double qp_env_ = 0.0;
    double last_weighted_ = 0.0;
};