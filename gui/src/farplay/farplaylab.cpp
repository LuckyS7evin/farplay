// SPDX-License-Identifier: LicenseRef-AGPL-3.0-only-OpenSSL
#include "farplay/farplaylab.h"
#include "farplay/farplayframegen.h"
#include "farplay/farplayimage.h"
#include "farplay/farplaystats.h"

#include "streamsession.h"
#include "chiaki/time.h"

#include <QMutexLocker>
#include <QQmlEngine>
#include <QVariantMap>

#include <algorithm>
#include <cmath>

namespace farplay {

namespace {

int64_t nowUs() { return static_cast<int64_t>(chiaki_time_now_monotonic_us()); }

double median(std::vector<double> v)
{
    if (v.empty())
        return 0.0;
    std::nth_element(v.begin(), v.begin() + v.size() / 2, v.end());
    return v[v.size() / 2];
}

constexpr int kTrials = 10;
constexpr int64_t kGapUs = 1500000;      // entre deux appuis
constexpr int64_t kPulseMs = 150;        // durée de l'appui simulé
constexpr int64_t kArriveTimeoutUs = 800000;
constexpr int64_t kShowTimeoutUs = 500000;
constexpr int64_t kWarmupUs = 3000000;   // optimisation : stabilisation après un changement
constexpr int64_t kMeasureUs = 6000000;  // optimisation : durée de mesure

// Images reçues récentes (thread réception) et affichages (thread rendu)
struct ArrivalSample { int64_t us; int64_t size; double pts; };
std::vector<ArrivalSample> g_arrivals;
struct ShownSample { double pts; int64_t us; };
std::vector<ShownSample> g_shown;

} // namespace

Lab &Lab::instance()
{
    static Lab *s = new Lab();
    return *s;
}

void Lab::registerQml()
{
    QQmlEngine::setObjectOwnership(&instance(), QQmlEngine::CppOwnership);
    qmlRegisterSingletonInstance("org.streetpea.chiaking", 1, 0, "FarplayLab", &instance());
}

Lab::Lab(QObject *parent)
    : QObject(parent)
{
    timer_.setInterval(10);
    connect(&timer_, &QTimer::timeout, this, &Lab::step);
}

void Lab::setStatus(const QString &s)
{
    if (s == status_)
        return;
    status_ = s;
    emit changed();
}

void Lab::noteArrival(int64_t packet_size, int64_t now_us, double pts)
{
    if (mode_ != Mode::Latency || packet_size <= 0)
        return;
    QMutexLocker l(&mutex_);
    g_arrivals.push_back({ now_us, packet_size, pts });
    if (g_arrivals.size() > 600)
        g_arrivals.erase(g_arrivals.begin(), g_arrivals.begin() + 300);
}

void Lab::noteDisplayed(double pts, int64_t shown_us)
{
    if (mode_ != Mode::Latency)
        return;
    QMutexLocker l(&mutex_);
    g_shown.push_back({ pts, shown_us });
    if (g_shown.size() > 128)
        g_shown.erase(g_shown.begin(), g_shown.begin() + 64);
}

void Lab::cancel()
{
    if (mode_ == Mode::Tune)
        finishTune(true);
    else if (mode_ == Mode::Latency) {
        mode_ = Mode::Idle;
        timer_.stop();
        setStatus(QString());
        emit changed();
    }
}

// --- Test de latence -----------------------------------------------------------

void Lab::startLatencyTest()
{
    if (running())
        return;
    if (!Stats::instance().currentSession()) {
        latency_result_ = QStringLiteral("Lancez une partie avant le test.");
        emit changed();
        return;
    }
    {
        QMutexLocker l(&mutex_);
        g_arrivals.clear();
        g_shown.clear();
    }
    lat_press_arrive_.clear();
    lat_arrive_show_.clear();
    lat_total_.clear();
    trial_ = done_ = missed_ = 0;
    dir_ = 1;
    lstate_ = LState::Wait;
    // Laisse le temps de fermer le menu et de lâcher la manette.
    next_us_ = nowUs() + 2500000;
    mode_ = Mode::Latency;
    setStatus(QStringLiteral("Test de latence : ne touchez plus la manette…"));
    emit changed();
    timer_.start();
}

void Lab::finishLatency()
{
    mode_ = Mode::Idle;
    timer_.stop();
    if (done_ == 0) {
        latency_result_ = QStringLiteral("Aucune mesure : la caméra n'a pas réagi (restez en jeu, caméra libre, sans menu).");
    } else {
        const double pa = median(lat_press_arrive_), as = median(lat_arrive_show_), tot = median(lat_total_);
        latency_result_ = QStringLiteral("Appui → image reçue : %1 ms (PS5, jeu, réseau) · Réception → affichage : %2 ms (Farplay, objectif ≤ 33 ms) · Total : %3 ms · %4/%5 essais")
            .arg(pa, 0, 'f', 0).arg(as, 0, 'f', 0).arg(tot, 0, 'f', 0).arg(done_).arg(kTrials);
    }
    setStatus(QString());
    emit changed();
}

void Lab::step()
{
    const int64_t now = nowUs();
    if (mode_ == Mode::Tune) {
        // Optimisation : mesure périodique (2 Hz suffisent, le snapshot est à 2 Hz)
        static int64_t last_sample = 0;
        if (now >= phase_end_us_) {
            if (!measuring_) {
                measuring_ = true;
                phase_end_us_ = now + kMeasureUs;
                m_fps_.clear(); m_low_.clear(); m_lat_.clear(); m_gpu_.clear();
                setStatus(QStringLiteral("Optimisation %1/%2 : mesure de « %3 »…").arg(cfg_ + 1).arg(configs_.size()).arg(configs_[cfg_].label));
                return;
            }
            // Fin de la mesure de cette configuration
            const Config &c = configs_[cfg_];
            const double fps = median(m_fps_), low = median(m_low_), lat = median(m_lat_), gpu = median(m_gpu_);
            const QVariantMap snap = Stats::instance().snapshot();
            const double fps_in = snap.value(QStringLiteral("fpsIn")).toDouble();
            QString reason;
            bool ok = true;
            if (c.fg_mode == 1 && fps < 1.8 * (std::max)(fps_in, 20.0)) {
                ok = false;
                reason = QStringLiteral("%1 i/s distinctes seulement").arg(fps, 0, 'f', 0);
            } else if (gpu > 8.0) {
                ok = false;
                reason = QStringLiteral("GPU %1 ms > 8 ms").arg(gpu, 0, 'f', 1);
            }
            QVariantMap r;
            r[QStringLiteral("label")] = c.label;
            r[QStringLiteral("ok")] = ok;
            r[QStringLiteral("reason")] = reason;
            r[QStringLiteral("fps")] = fps;
            r[QStringLiteral("low1")] = low;
            r[QStringLiteral("latency")] = lat;
            r[QStringLiteral("gpu")] = gpu;
            tune_results_.append(r);
            emit changed();
            if (++cfg_ >= static_cast<int>(configs_.size())) {
                finishTune(false);
                return;
            }
            applyConfig(configs_[cfg_]);
            measuring_ = false;
            phase_end_us_ = now + kWarmupUs;
            setStatus(QStringLiteral("Optimisation %1/%2 : « %3 »…").arg(cfg_ + 1).arg(configs_.size()).arg(configs_[cfg_].label));
            return;
        }
        if (measuring_ && now - last_sample >= 500000) {
            last_sample = now;
            const QVariantMap s = Stats::instance().snapshot();
            m_fps_.push_back(s.value(QStringLiteral("fpsDistinct")).toDouble());
            m_low_.push_back(s.value(QStringLiteral("fpsOut1Low")).toDouble());
            const double lat = s.value(QStringLiteral("latencyMeasured")).toDouble();
            if (lat > 0.0)
                m_lat_.push_back(lat);
            double gpu = s.value(QStringLiteral("gpuTotal")).toDouble() + s.value(QStringLiteral("fgCostMs")).toDouble();
            if (configs_[cfg_].upscaler == 3)
                gpu += s.value(QStringLiteral("gpuUpscaleAvg")).toDouble();
            m_gpu_.push_back(gpu);
        }
        return;
    }
    if (mode_ != Mode::Latency)
        return;
    StreamSession *session = Stats::instance().currentSession();
    if (!session) {
        finishLatency();
        return;
    }
    switch (lstate_) {
    case LState::Wait:
        if (now < next_us_)
            return;
        if (trial_ >= kTrials) {
            finishLatency();
            return;
        }
        press_us_ = now;
        trial_++;
        session->FarplayStickPulse(dir_, kPulseMs);
        dir_ = -dir_;
        lstate_ = LState::Pressed;
        setStatus(QStringLiteral("Test de latence : essai %1/%2 (ne touchez pas la manette)").arg(trial_).arg(kTrials));
        return;
    case LState::Pressed: {
        // Première image nettement plus lourde que la normale de la seconde précédente :
        // la caméra a bougé (une image fixe ou animée seule reste légère).
        QMutexLocker l(&mutex_);
        std::vector<double> base;
        for (const ArrivalSample &a : g_arrivals)
            if (a.us < press_us_ && a.us >= press_us_ - 1000000)
                base.push_back(static_cast<double>(a.size));
        const double med = median(base);
        for (const ArrivalSample &a : g_arrivals) {
            if (a.us <= press_us_ || med <= 0.0)
                continue;
            if (a.size > (std::max)(2.2 * med, med + 20000.0)) {
                arrive_us_ = a.us;
                trial_pts_ = a.pts;
                lstate_ = LState::Arrived;
                return;
            }
        }
        if (now - press_us_ > kArriveTimeoutUs) {
            missed_++;
            lstate_ = LState::Wait;
            next_us_ = now + kGapUs;
        }
        return;
    }
    case LState::Arrived: {
        QMutexLocker l(&mutex_);
        for (const ShownSample &s : g_shown) {
            if (std::fabs(s.pts - trial_pts_) < 1e-6) {
                lat_press_arrive_.push_back((arrive_us_ - press_us_) / 1000.0);
                lat_arrive_show_.push_back((s.us - arrive_us_) / 1000.0);
                lat_total_.push_back((s.us - press_us_) / 1000.0);
                done_++;
                lstate_ = LState::Wait;
                next_us_ = now + kGapUs;
                return;
            }
        }
        if (now - arrive_us_ > kShowTimeoutUs) {
            missed_++;
            lstate_ = LState::Wait;
            next_us_ = now + kGapUs;
        }
        return;
    }
    }
}

// --- Optimisation automatique ------------------------------------------------------

void Lab::applyConfig(const Config &c)
{
    FrameGen &fg = FrameGen::instance();
    Image &img = Image::instance();
    fg.setMode(c.fg_mode);
    if (c.fg_mode == 1) {
        fg.setEngine(c.engine);
        fg.setFsrMotion(0);
    }
    img.setTemporalVersion(c.temporal_version);
    img.setUpscaler(c.upscaler);
}

void Lab::startAutoTune(int goal)
{
    if (running())
        return;
    if (!Stats::instance().currentSession()) {
        tune_best_ = QStringLiteral("Lancez une partie avant l'optimisation.");
        tune_results_.clear();
        emit changed();
        return;
    }
    FrameGen &fg = FrameGen::instance();
    Image &img = Image::instance();
    saved_ = { fg.mode(), fg.engine(), fg.fsrMotion(), img.upscaler(), img.temporalVersion() };
    goal_ = goal;
    configs_ = {
        { QStringLiteral("Sans frame gen (référence)"), 0, fg.engine(), 2, 0 },
        { QStringLiteral("FSR frame gen · FSR 1"), 1, 1, 1, 0 },
        { QStringLiteral("FSR frame gen · NIS"), 1, 1, 2, 0 },
        { QStringLiteral("FSR frame gen · FSR temporel"), 1, 1, 3, 0 },
        { QStringLiteral("Frame gen Farplay · NIS"), 1, 0, 2, 0 },
    };
    tune_results_.clear();
    tune_best_.clear();
    cfg_ = 0;
    measuring_ = false;
    mode_ = Mode::Tune;
    applyConfig(configs_[0]);
    // Laisse le temps de fermer le menu, puis stabilisation
    phase_end_us_ = nowUs() + 2000000 + kWarmupUs;
    setStatus(QStringLiteral("Optimisation 1/%1 : « %2 »…").arg(configs_.size()).arg(configs_[0].label));
    emit changed();
    timer_.start();
}

void Lab::finishTune(bool cancelled)
{
    timer_.stop();
    mode_ = Mode::Idle;
    int best = -1;
    if (!cancelled) {
        // Objectif image : FSR temporel, puis NIS, puis FSR 1, puis Farplay ; latence : la plus basse.
        static const int kImageOrder[] = { 3, 2, 1, 4 };
        if (goal_ == 0) {
            for (int i : kImageOrder)
                if (i < tune_results_.size() && tune_results_[i].toMap().value(QStringLiteral("ok")).toBool()) {
                    best = i;
                    break;
                }
        } else {
            double best_lat = 1e9;
            for (int i = 1; i < tune_results_.size(); i++) {
                const QVariantMap r = tune_results_[i].toMap();
                const double lat = r.value(QStringLiteral("latency")).toDouble();
                if (r.value(QStringLiteral("ok")).toBool() && lat > 0.0 && lat < best_lat) {
                    best_lat = lat;
                    best = i;
                }
            }
        }
    }
    if (best >= 0) {
        applyConfig(configs_[best]);
        tune_best_ = QStringLiteral("Appliqué : %1").arg(configs_[best].label);
    } else {
        FrameGen &fg = FrameGen::instance();
        Image &img = Image::instance();
        fg.setMode(saved_.fg_mode);
        fg.setEngine(saved_.engine);
        fg.setFsrMotion(saved_.fsr_motion);
        img.setTemporalVersion(saved_.temporal_version);
        img.setUpscaler(saved_.upscaler);
        tune_best_ = cancelled ? QStringLiteral("Optimisation annulée : réglages d'origine rétablis.")
                               : QStringLiteral("Aucune configuration valable : réglages d'origine rétablis.");
    }
    setStatus(QString());
    emit changed();
}

} // namespace farplay
