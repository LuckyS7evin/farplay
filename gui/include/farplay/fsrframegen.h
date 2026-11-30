// SPDX-License-Identifier: LicenseRef-AGPL-3.0-only-OpenSSL
// Farplay — génération d'images AMD FSR (FidelityFX SDK 2.4, backend Vulkan).
//
// FSR 4.0.x (IA) sur RX 9000, 3.1.x ailleurs (choisi par le chargeur AMD).
// Utilisé en « dispatch manuel » : FSR produit seulement l'image intermédiaire,
// Farplay garde son affichage et son pacing. Les DLL signées d'AMD
// (amd_fidelityfx_loader_vk.dll, amd_fidelityfx_framegeneration_vk.dll) sont
// chargées à l'exécution depuis le dossier de l'application ; sans elles (ou hors
// Windows), FSR est simplement indisponible et la frame gen maison prend le relais.
//
// Synchronisation avec libplacebo : les textures sont « tenues » (pl_vulkan_hold_ex)
// avec un sémaphore timeline, FSR enregistre son travail dans notre propre
// command buffer soumis sur la file graphique de libplacebo, puis les textures
// sont rendues (pl_vulkan_release_ex) sur le sémaphore de fin.
#pragma once

#include <libplacebo/gpu.h>
#include <libplacebo/vulkan.h>

#include <QString>
#include <QStringList>
#include <cstdint>
#include <functional>
#include <vector>

struct FfxApiResource;

namespace farplay {

class FsrFrameGen
{
public:
    FsrFrameGen() = default;
    ~FsrFrameGen();

    // Thread de rendu. `vk` peut être nul (moteur OpenGL) : FSR reste indisponible.
    void init(pl_vulkan vk, pl_log log);
    void destroy();

    // Prêt à générer (DLL chargées, Vulkan présent, pas d'erreur fatale).
    bool usable() const { return usable_ && !failed_; }
    // Texte d'état pour l'overlay : version du fournisseur ou raison de l'échec.
    QString status() const;
    // Version du fournisseur effectivement utilisée (ex. « 4.0.2 »), vide sinon.
    QString providerVersion() const { return provider_; }
    // Coût GPU de la dernière génération mesurée (ms, horodatage Vulkan), 0 si inconnu.
    double gpuMs() const { return gpu_ms_; }

    // Génère l'image intermédiaire entre l'image courante précédente (historique
    // interne de FSR) et `cur`. `reset` : discontinuité (l'image précédente n'était
    // pas la voisine de `cur`). `mv` : vecteurs de mouvement de l'image courante
    // (nul = aucun mouvement fourni), multipliés par (mv_sx, mv_sy) pour obtenir
    // des pixels de `mv` (FSR : pixelSpaceMV = mv × scale). Retourne la texture de
    // sortie (propriété de l'objet) ou nullptr en cas d'échec.
    pl_tex generate(pl_tex cur, bool reset, pl_tex mv, float mv_sx, float mv_sy,
                    bool hdr_pq, float max_nits, float frame_dt_ms, bool debug_view = false);

    // --- Upscaler temporel AMD (FSR 3.1 / FSR 4 IA selon le GPU) ---
    // Agrandit `color` (résolution de rendu) dans `out` (résolution d'affichage,
    // stockable), avec l'historique interne de FSR. `mv` : vecteurs B→A à la
    // résolution de `color` (nul = aucun mouvement), × (mv_sx, mv_sy) = pixels.
    // `version_pref` : 0 = la plus récente, 1 = FSR 4, 2 = FSR 3.1.
    bool upscale(pl_tex color, pl_tex mv, float mv_sx, float mv_sy, pl_tex out, bool reset,
                 bool hdr_pq, float sharpness, float frame_dt_ms, int version_pref);
    bool upUsable() const { return usable_ && !up_failed_; }
    // Après un échec, autorise un nouvel essai (ex. autre version choisie).
    void upRetry() { up_failed_ = false; up_error_.clear(); }
    QString upStatus() const;
    double upGpuMs() const { return up_gpu_ms_; }
    // Versions d'upscaler proposées par le chargeur AMD (noms), dans son ordre.
    QStringList upscaleVersions();

private:
    bool loadLibrary();
    bool ensureContext(int w, int h, pl_fmt fmt, bool hdr);
    void destroyContext();
    bool ensureAux(int w, int h, int rw, int rh);
    void fail(const QString &why);
    // Enregistre `record` dans un command buffer (textures cédées par libplacebo),
    // le soumet sur la file de libplacebo et rend les textures. `kind` : 0 = frame
    // gen, 1 = upscaler (pour attribuer le temps GPU mesuré). `record` renvoie 0 si OK.
    bool runOnQueue(pl_tex *texs, int ntex, int kind, const std::function<int(VkCommandBuffer)> &record, int *rc_out);
    FfxApiResource ffxRes(pl_tex t, bool uav) const;
    bool ensureUpContext(int rw, int rh, int w, int h, bool hdr, int version_pref);
    void destroyUpContext();

    pl_vulkan vk_ = nullptr;
    pl_gpu gpu_ = nullptr;
    pl_log log_ = nullptr;
    bool usable_ = false;
    bool failed_ = false;
    QString error_;
    QString provider_;

    void *module_ = nullptr;     // HMODULE du chargeur AMD
    void *fns_[5] = {};          // CreateContext, DestroyContext, Configure, Query, Dispatch
    void *ctx_ = nullptr;        // ffxContext
    int ctx_w_ = 0, ctx_h_ = 0;
    pl_fmt ctx_fmt_ = nullptr;
    bool ctx_hdr_ = false;
    uint64_t frame_id_ = 0;

    // Fonctions Vulkan du périphérique de libplacebo
    struct Vk;
    Vk *vkf_ = nullptr;

    pl_tex out_ = nullptr;       // image générée (format de l'entrée, stockable)
    pl_fmt out_fmt_ = nullptr;
    int ctx_rw_ = 0, ctx_rh_ = 0;
    pl_fmt ctx_mv_fmt_ = nullptr;
    pl_tex depth_ = nullptr;     // profondeur constante (R32F)
    pl_tex zero_mv_ = nullptr;   // vecteurs nuls (RG16F)

    VkSemaphore sem_ = VK_NULL_HANDLE; // timeline partagée avec libplacebo
    uint64_t sem_val_ = 0;
    static constexpr int kCmd = 3;
    VkCommandPool pool_ = VK_NULL_HANDLE;
    VkCommandBuffer cmd_[kCmd] = {};
    VkQueue queue_ = VK_NULL_HANDLE;
    uint32_t qf_ = 0, qidx_ = 0;
    uint64_t cmd_done_[kCmd] = {};
    VkQueryPool qpool_ = VK_NULL_HANDLE; // 2 horodatages par command buffer
    float ts_period_ns_ = 0.0f;
    double gpu_ms_ = 0.0;
    int cmd_kind_[kCmd] = {};

    // Upscaler temporel
    struct UpKey {
        int rw = 0, rh = 0, w = 0, h = 0;
        bool hdr = false;
        int pref = 0;
        bool operator==(const UpKey &o) const
        { return rw == o.rw && rh == o.rh && w == o.w && h == o.h && hdr == o.hdr && pref == o.pref; }
    };
    void *up_ctx_ = nullptr;
    UpKey up_key_;
    bool up_failed_ = false;
    QString up_error_;
    QString up_provider_;
    double up_gpu_ms_ = 0.0;
    pl_tex up_depth_ = nullptr;
    pl_tex up_zero_mv_ = nullptr;
    std::vector<uint64_t> up_version_ids_;
    int cmd_next_ = 0;
};

} // namespace farplay
