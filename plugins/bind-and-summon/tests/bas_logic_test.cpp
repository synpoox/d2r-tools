#undef NDEBUG  // asserts are the test, also in Release
#include "bas_logic.h"

#include <cassert>
#include <cstdio>
#include <cstring>

int main() {
	using namespace bas;

	const Settings defaults = ParseSettings(nullptr);
	assert(defaults.bindDemonMultiple && defaults.bindDemonAllClasses && defaults.corpseFreeSkeletons);
	for (bool on : defaults.classSummons) {
		assert(on);
	}
	// The original plugin's file: its keys and comments
	const Settings s = ParseSettings(
		"# Bind And Summon\r\n[bindandsummon]\r\nbind-demon-multiple = false\nbind-demon-all-classes=false\n"
		"necromancer-summon-persistence = true\namazon-summon-persistence = false\nnonclass-summon-persistence = 0\n"
		"corpse-free-skeleton-summon = maybe\n# druid-summon-persistence = false\n");
	assert(!s.bindDemonMultiple && !s.bindDemonAllClasses && s.corpseFreeSkeletons);  // a bad value keeps the default
	assert(KeepsSummon(s, 2) && !KeepsSummon(s, 0) && KeepsSummon(s, 5));         // a comment changes nothing
	assert(!KeepsSummon(s, -1) && !KeepsSummon(s, 8) && !KeepsSummon(s, 42));       // blank charclass
	assert(KeepsDemon(s, Warlock) && !KeepsDemon(s, 2) && KeepsDemon(defaults, 2));

	// D2R brought one Vampire (612) back itself: it cancels one saved Vampire
	const int32_t saved[] = {612, 700, 612};
	const int32_t present[] = {612};
	size_t out[64];
	size_t n = DemonsToSpawn(defaults, saved, 3, present, 1, out);
	assert(n == 2 && out[0] == 1 && out[1] == 2);
	n = DemonsToSpawn(defaults, saved, 3, nullptr, 0, out);
	assert(n == 3);
	n = DemonsToSpawn(s, saved, 3, present, 1, out);  // not multiple: one is already there
	assert(n == 0);
	n = DemonsToSpawn(s, saved, 3, nullptr, 0, out);
	assert(n == 1 && out[0] == 0);

	Pattern p {};
	assert(ParsePattern("48 8B ?? 05", &p) && p.size == 4 && p.wild[2] && p.bytes[3] == 0x05);
	assert(!ParsePattern("?? 8B", &p) && !ParsePattern("4", &p) && !ParsePattern("", &p) && !ParsePattern("4G", &p));
	const uint8_t code[] = {0x90, 0x48, 0x8B, 0x01, 0x05, 0x48, 0x8B, 0x02, 0x06, 0xE8, 0x10, 0x00, 0x00, 0x00};
	size_t first = 0;
	assert(ParsePattern("48 8B ?? 05", &p) && FindPattern(code, sizeof(code), p, &first) == 1 && first == 1);
	assert(ParsePattern("48 8B", &p) && FindPattern(code, sizeof(code), p, &first) == 2 && first == 1);
	assert(CallTarget(code + 9) == code + 9 + 5 + 0x10 && CallTarget(code) == nullptr && CallTarget(nullptr) == nullptr);

	std::puts("bas_logic_test: all passed");
	return 0;
}
