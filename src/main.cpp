#include "pch.h"

#include "RE/B/BSTimer.h"
#include "RE/M/MagicTarget.h"
#include "REL/Relocation.h"
#include "REX/REX/Singleton.h"
#include "REX/REX/TOML.h"
#include "st-hooks.h"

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
// does not run every frame but also not every second for concentration spells
// based on previous logs, this runs around every 150ms for concentration spells
bool AddEffectHook::Call(RE::MagicTarget* a_this, RE::MagicTarget::AddTargetData& a_targetData)
{

    auto ret    = func(a_this, a_targetData);
    auto spell  = a_targetData.magicItem;
    auto effect = a_targetData.effect;

    if (!effect || !spell)
    {
        return ret;
    }

    auto base = effect->baseEffect;
    if (!base)
    {
        return ret;
    }

    if (base->HasArchetype(kAbsorb))
    {
        if (spell && spell->GetCastingType() != kFF)
        {
            RE::MagicItem::SkillUsageData useData{};
            if (spell->GetSkillUsageData(useData))
            {
                if (!useData.custom)
                {
                    auto caster = a_targetData.caster->As<RE::Actor>();
                    if (caster)
                    {
                        if (useData.skill == kNone)
                        {
                            return ret;
                        }
                        // only grant xp for costliest effect until i get effect->conditions.IsTrue() to actually work
                        // else it runs on every absorb effect, and vampire drain has 3+ of those
                        auto isMain = spell->GetCostliestEffectItem() == effect;
                        if (!isMain)
                        {
                            return ret;
                        }

                        auto avif      = RE::ActorValueList::GetActorValueInfo(useData.skill);
                        float confModi = CONF::xp_modi.GetValue();
                        auto useMult   = avif->skill->useMult;
                        auto delta     = AbsorbHelper::GetGameDelta();
                        auto fin       = useData.magnitude * useMult * delta * confModi; 

                        // trial and error. if dynamicModi is around 15 (based on a guess), it is close to vanilla's
                        // flame spell for the default vampire drain spell
                        // TODO: change formula if i ever find out how vanilla calculates xp gain
                        caster->UseSkill(useData.skill, fin, nullptr);
                    }
                }
            }
        }
    }
    return ret;
}


} // namespace ABFI


void InstallHooks()
{
    HookUtils::WriteVFunc<RE::Character, 4, 0x01, ABFI::AddEffectHook>();
}

SKSEPluginLoad(const SKSE::LoadInterface* skse)
{
    Init(skse);
    ABFI::CONF::UpdateConf();
    InstallHooks();
    return true;
}