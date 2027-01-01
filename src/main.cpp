#include "pch.h"

#include "RE/B/BSTimer.h"
#include "RE/M/MagicTarget.h"
#include "REL/Relocation.h"
#include "REX/REX/Singleton.h"
#include "REX/REX/TOML.h"

namespace ABFI
{

namespace CONF
{
inline REX::TOML::F32 xp_modi{"General", "fXPModifier", DEF_XPMODI};
void UpdateConf(const bool a_save = false);
} // namespace CONF

void CONF::UpdateConf(const bool a_save)
{
    auto t = REX::Singleton<REX::TOML::SettingStore>::GetSingleton();
    t->Init(TOML_D, TOML_C);
    if (a_save)
    {
        t->Save();
        return;
    }
    t->Load();
}

struct AbsorbHelper
{
    static float GetGameDelta() { return RE::BSTimer::GetSingleton()->delta; }
};
struct AddEffectHook
{
    static bool Call(RE::MagicTarget* a_this, RE::MagicTarget::AddTargetData& a_targetData);
    static inline REL::Relocation<decltype(Call)> func;
};
bool AddEffectHook::Call(RE::MagicTarget* a_this, RE::MagicTarget::AddTargetData& a_targetData)
{

    auto ret    = func(a_this, a_targetData);
    auto spell  = a_targetData.magicItem;
    auto effect = a_targetData.effect;

    if(!effect || !spell){
        return ret;
    }

    auto base = effect->baseEffect;
    if(!base){
        return ret;
    }

    

}


} // namespace ABFI


void InstallHooks() {}

SKSEPluginLoad(const SKSE::LoadInterface* skse)
{
    Init(skse);
    return true;
}