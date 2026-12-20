#include "scotland2/shared/modloader.h"
#include "beatsaber-hook/shared/utils/hooking.hpp"
#include "beatsaber-hook/shared/utils/il2cpp-utils.hpp"
#include "beatsaber-hook/shared/config/rapidjson-utils.hpp"
#include "bsml/shared/BSML.hpp"
#include "bsml/shared/BSML-Lite.hpp"

#include "UnityEngine/GameObject.hpp"
#include "UnityEngine/Transform.hpp"
#include "UnityEngine/Camera.hpp"
#include "UnityEngine/Color.hpp"
#include "UnityEngine/CameraClearFlags.hpp"
#include "UnityEngine/Vector3.hpp"
#include "UnityEngine/Quaternion.hpp"
#include "TMPro/TextMeshPro.hpp"
#include "TMPro/TextAlignmentOptions.hpp"
#include "GlobalNamespace/VRController.hpp"
#include "UnityEngine/XR/XRNode.hpp"

#include <ctime>
#include <cstdio>
#include <fstream>

static modloader::ModInfo modInfo{MOD_ID, VERSION, 0};

// ---------- settings (saved as simple json next to the game data) ----------
static constexpr const char* kCfgPath = "/sdcard/ModData/com.beatgames.beatsaber/Configs/passthrough-clock.json";
struct Settings { bool passthrough = false; bool clock = true; } g;

static void LoadSettings() {
    std::ifstream f(kCfgPath);
    if (!f) return;
    rapidjson::Document d;
    std::string s((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
    d.Parse(s.c_str());
    if (d.IsObject()) {
        if (d.HasMember("passthrough") && d["passthrough"].IsBool()) g.passthrough = d["passthrough"].GetBool();
        if (d.HasMember("clock") && d["clock"].IsBool()) g.clock = d["clock"].GetBool();
    }
}
static void SaveSettings() {
    std::ofstream f(kCfgPath);
    f << "{\"passthrough\":" << (g.passthrough ? "true" : "false")
      << ",\"clock\":" << (g.clock ? "true" : "false") << "}";
}

// ---------- passthrough ----------
// Uses the game's bundled Oculus Unity API (OVRManager) if it exists in this build.
// If the class is missing, we only make the camera transparent and hide the environment.
static void ApplyPassthrough() {
    static auto ovrManager = il2cpp_utils::GetClassFromName("", "OVRManager");
    if (ovrManager) {
        // static bool OVRManager.isInsightPassthroughEnabled
        auto res = il2cpp_utils::SetPropertyValue(ovrManager, "isInsightPassthroughEnabled", g.passthrough);
        if (!res) INFO("OVRManager.isInsightPassthroughEnabled not settable in this build");
    } else {
        INFO("OVRManager class not found: passthrough layer unavailable in this build");
    }
    auto cam = UnityEngine::Camera::get_main();
    if (cam) {
        if (g.passthrough) {
            cam->set_clearFlags(UnityEngine::CameraClearFlags::SolidColor);
            cam->set_backgroundColor(UnityEngine::Color(0, 0, 0, 0));
        } else {
            cam->set_clearFlags(UnityEngine::CameraClearFlags::Skybox);
        }
    }
}

static void HideEnvironment(bool hide) {
    auto env = UnityEngine::GameObject::Find("Environment");
    if (env) env->SetActive(!hide);
}

// ---------- clock on the left controller ----------
static TMPro::TextMeshPro* clockText = nullptr;
static int frameCounter = 0;

static void UpdateClock(UnityEngine::Transform* leftHand) {
    bool show = g.clock && g.passthrough;
    if (!clockText || !clockText->m_CachedPtr.m_value) {
        auto go = UnityEngine::GameObject::New_ctor("PassthroughClockText");
        clockText = go->AddComponent<TMPro::TextMeshPro*>();
        clockText->set_fontSize(1.5f);
        clockText->set_alignment(TMPro::TextAlignmentOptions::Center);
        clockText->set_enableWordWrapping(false);
    }
    auto t = clockText->get_transform();
    t->SetParent(leftHand, false);
    t->set_localPosition(UnityEngine::Vector3(0.0f, 0.06f, -0.08f));
    t->set_localEulerAngles(UnityEngine::Vector3(60.0f, 0.0f, 0.0f));
    clockText->get_gameObject()->SetActive(show);
    if (show) {
        std::time_t now = std::time(nullptr);
        std::tm* lt = std::localtime(&now);
        char buf[8];
        std::snprintf(buf, sizeof(buf), "%02d:%02d", lt->tm_hour, lt->tm_min);
        clockText->set_text(buf);
    }
}

MAKE_HOOK_MATCH(VRController_Update, &GlobalNamespace::VRController::Update, void,
                GlobalNamespace::VRController* self) {
    VRController_Update(self);
    if (self->get_node() != UnityEngine::XR::XRNode::LeftHand) return;
    if (++frameCounter % 30 == 0) {          // twice per second is plenty
        ApplyPassthrough();
        HideEnvironment(g.passthrough);
        UpdateClock(self->get_transform());
    }
}

// ---------- menu ----------
static void DidActivate(HMUI::ViewController* self, bool firstActivation, bool, bool) {
    if (!firstActivation) return;
    auto container = BSML::Lite::CreateScrollableSettingsContainer(self->get_transform());
    BSML::Lite::CreateToggle(container->get_transform(), "Passthrough (see your room)", g.passthrough,
        [](bool v) { g.passthrough = v; SaveSettings(); });
    BSML::Lite::CreateToggle(container->get_transform(), "Clock on left hand (needs passthrough)", g.clock,
        [](bool v) { g.clock = v; SaveSettings(); });
}

// ---------- entry points ----------
extern "C" void setup(CModInfo* info) {
    info->id = MOD_ID;
    info->version = VERSION;
    modInfo.assign(*info);
    LoadSettings();
}

extern "C" void late_load() {
    il2cpp_functions::Init();
    BSML::Init();
    BSML::Register::RegisterSettingsMenu("Passthrough Clock", DidActivate, false);
    INSTALL_HOOK(Logger, VRController_Update);
}
