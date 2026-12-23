#include "pch.h"
#include "types/HeroSpecs.h"
#include "events/Events.h"
#include "combat/CombatFeedback.h"

// Vittorio (Christian). Siege Engineer: the ballista fires a salvo at random enemies at the start of combat, 1 shot + 1
// every 10 hero levels. Wulfstan has the same specialization: told apart by the class.

static const TriggerVisual visual = { nullptr, 0, nullptr };              // on the ballista: the shots are enough
static const TriggerLog log_line = { "/Text/Game/Heroes/Specializations/Haven/Vittorio/Name.txt",
	L"{source}'s ballista fires a salvo." };

static void salvo(Battle& battle, const HeroSide& own) {
	if (!own.hero->has_spec(HERO_SPEC_WAR_MACHINES) || !is_haven(own.hero)) return;
	ICombatUnit* ballista = side_ballista(own.army);
	if (!ballista) return;
	int shots = 1 + own.hero->level() / 10;
	writeLog(INFO, "Vittorio: " + std::to_string(shots) + " shots");
	combat_log(battle, log_line, own.hero_unit);
	combat_visual(battle, ballista, visual);
	for (int shot = 0; shot < shots && !ballista->is_dead(); shot++) {
		std::vector<ICombatUnit*> targets = creature_stacks(battle.combat->army(1 - own.side));
		if (targets.empty()) return;
		shoot(battle, ballista, targets[battle.random((int)targets.size())]);
	}
}

HERO(Vittorio) {
	events::on_combat_start(when::specialization + 10, salvo);    // after the specializations that prepare a side
}
