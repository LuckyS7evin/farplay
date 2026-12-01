// SPDX-License-Identifier: LicenseRef-AGPL-3.0-only-OpenSSL
// Farplay — outils de mesure en partie :
//  - test de latence : appui simulé (stick droit) → image modifiée reçue → affichée ;
//  - optimisation automatique : chaque configuration (moteur de frame gen,
//    agrandisseur) est essayée quelques secondes, mesurée, et la meilleure est
//    appliquée selon l'objectif choisi (image ou latence).
#pragma once

#include <QMutex>
#include <QObject>
#include <QString>
#include <QTimer>
#include <QVariantList>

#include <cstdint>
#include <vector>

namespace farplay {

class Lab : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool running READ running NOTIFY changed)
    // Texte de progression (bandeau en partie)
    Q_PROPERTY(QString status READ status NOTIFY changed)
    // Résultat du dernier test de latence (texte), vide si aucun
    Q_PROPERTY(QString latencyResult READ latencyResult NOTIFY changed)
    // Résultats de la dernière optimisation : liste de {label, ok, reason, fps, low1, latency, gpu}
    Q_PROPERTY(QVariantList tuneResults READ tuneResults NOTIFY changed)
    Q_PROPERTY(QString tuneBest READ tuneBest NOTIFY changed)

public:
    static Lab &instance();
    static void registerQml();

    bool running() const { return mode_ != Mode::Idle; }
    QString status() const { return status_; }
    QString latencyResult() const { return latency_result_; }
    QVariantList tuneResults() const { return tune_results_; }
    QString tuneBest() const { return tune_best_; }

    // Lance le test de latence (10 essais). Ne pas toucher la manette pendant le test.
    Q_INVOKABLE void startLatencyTest();
    // Lance l'optimisation : goal 0 = meilleure image, 1 = latence minimale.
    Q_INVOKABLE void startAutoTune(int goal);
    Q_INVOKABLE void cancel();

    // Thread de réception : image reçue (taille compressée, instant, pts).
    void noteArrival(int64_t packet_size, int64_t now_us, double pts);
    // Thread de rendu : image de pts `pts` affichée à `shown_us`.
    void noteDisplayed(double pts, int64_t shown_us);

signals:
    void changed();

private:
    explicit Lab(QObject *parent = nullptr);
    enum class Mode { Idle, Latency, Tune };
    void step();
    void finishLatency();
    void setStatus(const QString &s);

    Mode mode_ = Mode::Idle;
    QTimer timer_;
    QString status_;

    // --- test de latence ---
    enum class LState { Wait, Pressed, Arrived };
    LState lstate_ = LState::Wait;
    int trial_ = 0, done_ = 0, missed_ = 0;
    int dir_ = 1;
    int64_t next_us_ = 0, press_us_ = 0, arrive_us_ = 0;
    double trial_pts_ = 0.0;
    QMutex mutex_;                 // tailles récentes et affichage (threads réception / rendu)
    std::vector<std::pair<int64_t, int64_t>> sizes_; // (instant, taille)
    int64_t shown_us_ = 0;         // affichage de l'image du test (0 = pas encore)
    double watch_pts_ = -1.0;
    std::vector<double> lat_press_arrive_, lat_arrive_show_, lat_total_;
    QString latency_result_;

    // --- optimisation automatique ---
    struct Config {
        QString label;
        int fg_mode, engine, upscaler, temporal_version;
    };
    struct Saved {
        int fg_mode, engine, fsr_motion, upscaler, temporal_version;
    };
    std::vector<Config> configs_;
    int cfg_ = -1;
    int goal_ = 0;
    int64_t phase_end_us_ = 0;
    bool measuring_ = false;
    std::vector<double> m_fps_, m_low_, m_lat_, m_gpu_;
    Saved saved_ = {};
    QVariantList tune_results_;
    QString tune_best_;
    void applyConfig(const Config &c);
    void finishTune(bool cancelled);
};

} // namespace farplay
