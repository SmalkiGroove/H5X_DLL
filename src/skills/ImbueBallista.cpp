#include "pch.h"
#include "events/Events.h"
#include "combat/CombatFeedback.h"

// (113) Imbue Ballista: each hero turn resets the Ballista's ATB to 100%.

static const TriggerVisual visual = { nullptr, 0, nullptr };             // on the ballista, every hero turn
static const TriggerLog log_line = { "/Text/Game/Skills/Unique/Avenger/ImbueBallista/Name.txt",
	L"{source}'s ballista is ready again." };

static void imbue(Battle& battle, const HeroSide& own, ICombatUnit* unit) {
	if (!unit->hero_interface() || own.hero->skill_mastery(PERK_IMBUE_BALLISTA) < 1) return;
	ICombatUnit* ballista = side_ballista(own.army);
	if (!ballista || ballista->is_dead()) return;
	ballista->set_atb(atb_full);
	combat_log(battle, log_line, unit);
	combat_visual(battle, ballista, visual);
}

SKILL(ImbueBallista) {
	events::on_turn(when::skill, imbue);
}
