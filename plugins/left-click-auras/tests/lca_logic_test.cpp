#undef NDEBUG  // asserts are the test, also in Release
#include "lca_logic.h"

#include <cassert>
#include <cstdio>

int main() {
	using namespace lca;

	const Settings defaults = ParseSettings(nullptr);
	assert(defaults.enabled && defaults.leftSlotAuras && defaults.singleEmanation && defaults.moveOnlyClicks && defaults.controllerAuras);
	const Settings s = ParseSettings("# x\r\n[leftclickauras]\r\nleft_slot_auras = false\nsingle_emanation=false\n"
	                                 "move_only_clicks = maybe\n# enabled = false\n");
	assert(s.enabled && !s.leftSlotAuras && !s.singleEmanation && s.moveOnlyClicks);

	// Might (98, state 33) on the left, Fanaticism (122, state 49) on the right
	TickInput in {98, true, false, 0, 122, true, -1, 33, 49, true};
	TickPlan p = PlanTick(in);
	assert(p.cast && p.rearm && !p.removeRanState);
	// The same aura on both skills: one emanation, or two with single_emanation off
	in.right = 98;
	in.rightState = 33;
	assert(!PlanTick(in).cast && PlanTick(in).rearm);
	in.singleEmanation = false;
	assert(PlanTick(in).cast);
	// Left switched from Might to Holy Fire (102, state 35): Might's state goes, unless the right aura still holds it
	in = {102, true, false, 98, 122, true, 33, 35, 49, true};
	p = PlanTick(in);
	assert(p.removeRanState && p.cast && p.rearm);
	in.right = 98;
	in.rightState = 33;
	assert(!PlanTick(in).removeRanState);
	// Left is no aura any more: the timer ends and takes its state off
	in = {0, false, false, 98, 122, true, 33, -1, 49, true};
	p = PlanTick(in);
	assert(p.removeRanState && !p.cast && !p.rearm);
	// Dead: no cast, but the timer keeps going for a resurrection
	in = {98, true, true, 98, 122, true, 33, 33, 49, true};
	p = PlanTick(in);
	assert(!p.cast && p.rearm && !p.removeRanState);

	// Vanilla's grid: a multiple of the delay plus one, the delay at least 5
	assert(NextTickFrame(100, 25) == 101);
	assert(NextTickFrame(101, 25) == 126);
	assert(NextTickFrame(10, 1) == 11);

	Pattern pat;
	assert(ParsePattern("48 ?? C3", &pat) && pat.size == 3);
	const uint8_t data[] = {0x90, 0x48, 0x11, 0xC3, 0x48, 0x22, 0xC3};
	size_t first = 0;
	assert(FindPattern(data, sizeof(data), pat, &first) == 2 && first == 1);
	const uint8_t call[] = {0xE8, 0x10, 0x00, 0x00, 0x00};
	assert(CallTarget(call) == call + 0x15);
	assert(!ParsePattern("4", &pat));
	std::puts("lca_logic_test: ok");
	return 0;
}
