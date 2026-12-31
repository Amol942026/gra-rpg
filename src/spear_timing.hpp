#pragma once

namespace ember {
inline constexpr int SpearFrames=30,SpearImpactFrame=12;
inline constexpr float SpearDuration=SpearFrames/60.f,SpearImpactTime=SpearImpactFrame/60.f;
inline constexpr float SpearCooldown=.52f,SpearTipRadius=.12f;
static_assert(SpearCooldown>=SpearDuration);
}
