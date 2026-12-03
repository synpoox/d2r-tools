// bind-and-summon: the engine side. Evidence for every signature: docs/reverse-engineering/bind-and-summon.md.
//
// Keep: a hook before D2Game's pet table free (PlayerPets.cpp), which runs when a player leaves a game while the pets
// still exist, writes down each living summon (monster, summoning skill, level) under the character's name, in memory.
// Bring back: a hook after the pet warp, which runs when that character enters the next game, summons them again next
// to the player as the skill would. Both hooks run on the game server thread; nothing is written to disk.
//
// No threads of our own and nothing left running at unload: the original plugin's close-time crash (0xC0000409) does
// not apply to this rewrite.
#include "persist.h"

#include "bas_logic.h"
#include "log.h"

#define NOMINMAX
#include <windows.h>

#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <iterator>

namespace {

// --- Engine: found by signature (values in comments are build 93847's) ----------------------------------------------

struct Site {
	const char* name;
	const char* pattern;
	const uint8_t* at = nullptr;  // the match
};

// Pet table free 0x4feec0 (game, player), matched 14 bytes in. Hooked: PUSH RBP/RSI/R14/R15, SUB RSP,0x38, two MOVs.
Site g_petFree {"pet table free", "4C 8B FA 48 8B CA E8 ?? ?? ?? ?? 4C 8B F0 48 85 C0 75 13"};
constexpr uint8_t PetFreeEntry[] = {0x40, 0x55, 0x56, 0x41, 0x56, 0x41, 0x57, 0x48, 0x83, 0xEC, 0x38, 0x48, 0x8B, 0xE9, 0x4C, 0x8B, 0xFA};
// Pet warp 0x500a40 (game, player, x, y), matched 14 bytes in. Hooked: two MOVs to the shadow space, five PUSHes.
Site g_warpPets {"pet warp", "41 55 41 56 48 8D AC 24 50 FE FF FF 48 81 EC B0 02 00 00"};
constexpr uint8_t WarpPetsEntry[] = {0x48, 0x89, 0x74, 0x24, 0x20, 0x48, 0x89, 0x54, 0x24, 0x10, 0x55, 0x57, 0x41, 0x54, 0x41, 0x55, 0x41, 0x56};
constexpr size_t EntrySkip = 14;
// FindUnit 0x48fe80 (game, type, id), matched 15 bytes in
Site g_findUnit {"find unit", "41 8B D8 8B F2 48 8B F9 48 85 C9 75 13 88 4C 24 38 48 8D 4C 24 38 E8 ?? ?? ?? ?? 84 C0 74 01 CC 83 FE 05"};
// SkillLevel 0x33d1e0 (unit, skill, 1, 0), matched 14 bytes in
Site g_skillLevel {"skill level", "88 4C 24 30 48 8D 4C 24 30 E8 ?? ?? ?? ?? 84 C0 74 01 CC 33 C0 48 83 C4 20 5F"};
// Raise Skeleton's do function 0x55e440 (srvdo 31) from its 21st byte: its calls give the target check, the skill
// record, the summon class and the pet type count.
Site g_skelHead {"raise skeleton head",
	"55 41 54 41 55 41 56 41 57 48 8D 6C 24 C9 48 81 EC B0 00 00 00 41 8B D9 45 8B E0 4C 8B FA 4C 8B F1 E8 ?? ?? ?? ?? "
	"48 8B F0 48 85 C0 74 71 33 D2 48 8B C8 E8 ?? ?? ?? ?? 85 C0 74 63 44 8B CB 45 8B C4 49 8B D7 49 8B CE E8 ?? ?? ?? ?? "
	"41 0F B6 8E 06 01 00 00 41 8B D4 E8 ?? ?? ?? ?? 4C 8B E8 48 85 C0 74 3A 33 FF 48 8D 45 E3 48 89 7C 24 30 44 8B CB "
	"48 89 7C 24 28 45 8B C4 33 D2 48 89 44 24 20 49 8B CF E8 ?? ?? ?? ?? 89 45 DF 85 C0 79 31 48 8D 4D C7 E8 ?? ?? ?? ?? "
	"84 C0 74 01 CC 33 C0 4C 8D 9C 24 B0 00 00 00 49 8B 5B 30 49 8B 73 38 49 8B 7B 40 49 8B E3 41 5F 41 5E 41 5D 41 5C "
	"5D C3 41 0F BE 9D 12 01 00 00 89 5D E7 85 DB 78 CE 41 0F B6 8E 06 01 00 00 E8 ?? ?? ?? ?? 3B D8 7D BD"};
constexpr size_t SkelHeadAt = 0x14;  // the match is this far into the function
// ... and its tail: the summon and everything done to the new pet
Site g_skelTail {"raise skeleton tail",
	"45 8B 85 14 01 00 00 89 7C 24 20 E8 ?? ?? ?? ?? 48 8D 55 EF 89 45 17 49 8B CE E8 ?? ?? ?? ?? 48 8B D8 48 85 C0 0F 84 "
	"?? ?? ?? ?? 45 33 C9 89 7C 24 20 4C 8B C0 49 8B D7 49 8B CE E8 ?? ?? ?? ?? 44 8B 4D D7 4C 8B C3 49 8B D7 89 7C 24 28 "
	"49 8B CE 44 89 64 24 20 E8 ?? ?? ?? ?? 49 8B CF E8 ?? ?? ?? ?? 89 74 24 30 45 8B CC 89 44 24 28 4C 8B C3 49 8B D7 89 "
	"7C 24 20 49 8B CE E8 ?? ?? ?? ?? 48 8B D3 49 8B CF E8 ?? ?? ?? ?? 49 8B CF E8 ?? ?? ?? ?? 44 8B C8 45 33 C0 48 8B D3 "
	"49 8B CE E8 ?? ?? ?? ??"};
// ... and the corpse's removal (RemoveUnit 0x48faa0)
Site g_skelRemove {"raise skeleton remove", "8B C7 8B D3 48 8B C8 E8 ?? ?? ?? ?? 48 8B D6 49 8B CE E8 ?? ?? ?? ??"};
// The summon 0x4350e0 at its room lookup: the unit's room, the room at x/y, SpawnMonster and the unit flag setter
Site g_summonRoom {"summon spawn",
	"E8 ?? ?? ?? ?? 44 8B C3 41 8B D6 48 8B C8 E8 ?? ?? ?? ?? 4C 8B F8 48 85 C0 0F 84 ?? ?? ?? ?? 0F BF 57 10 41 BD 42 00 "
	"00 00 8B 4F 18 44 8B CB 66 44 89 6C 24 38 45 8B C6 C7 44 24 30 FF FF FF FF 89 4C 24 28 48 8B CD 89 54 24 20 48 8B D0 "
	"E8 ?? ?? ?? ?? 48 8B F0 48 85 C0 75 43 F6 07 04 0F 85 ?? ?? ?? ?? 0F BF 4F 10 44 8B CB 8B 47 18 45 8B C6 66 44 89 6C "
	"24 38 49 8B D7 C7 44 24 30 04 00 00 00 89 44 24 28 89 4C 24 20 48 8B CD E8 ?? ?? ?? ?? 48 8B F0 48 85 C0 0F 84 ?? ?? "
	"?? ?? 8B 07 41 BF 01 00 00 00 A8 08 75 12 45 8B C7 BA 00 00 00 80 48 8B CE E8 ?? ?? ?? ?? 8B 07"};
// Bind Demon's do function 0x520cf0 (srvdo 158) after its roll: what it does to the monster, the bind 0x51ef90, after
Site g_bind {"bind demon",
	"48 8B CF E8 ?? ?? ?? ?? 48 8B 8E D0 01 00 00 48 8B D7 E8 ?? ?? ?? ?? 4C 8B C5 48 8B D7 48 8B CE E8 ?? ?? ?? ?? 48 8B "
	"97 C0 00 00 00 48 8B CE E8 ?? ?? ?? ?? 33 D2 48 8B CF E8 ?? ?? ?? ?? 48 8B CF E8 ?? ?? ?? ?? 48 8B CD E8 ?? ?? ?? ?? "
	"C6 44 24 30 01 45 8B CF 89 44 24 28 4C 8B C7 48 8B D5 44 89 64 24 20 48 8B CE E8 ?? ?? ?? ?? 84 C0 74 26 BA 01 00 00 "
	"00 48 8B CF E8 ?? ?? ?? ?? BA 08 00 00 00 48 8B CF 44 8D 42 F9 E8 ?? ?? ?? ?? 48 8B CF E8 ?? ?? ?? ??"};
// The skill start and do tables (srvstfunc, srvdofunc), from the LEA in their dispatchers
Site g_startTable {"skill start table", "66 83 F9 5A 77 62 48 8B C1 48 8D 0D ?? ?? ?? ?? 48 83 3C C1 00 48 8D 3C C1 74 4D 48 8B CD"};
Site g_doTable {"skill do table", "49 63 C0 4C 8B F1 48 8D 0D ?? ?? ?? ?? 48 89 7C 24 38 48 83 3C C1 00"};

// Unit, player data and skill record fields
constexpr int UnitType = 0x00, UnitClass = 0x04, UnitData = 0x10, UnitSkills = 0x100, UnitMonsterGroup = 0xc0;
constexpr int PlayerName = 0x00, PlayerPets = 0x98;         // player data: char[16] name, pet table
constexpr int SkillsFirst = 0x00, SkillNext = 0x08, SkillRecord = 0x00;  // skill list, skill node, node -> record
constexpr int RecId = 0x00, RecClass = 0x2c, RecStart = 0x4c, RecDo = 0x4e, RecSummon = 0x110, RecPetType = 0x112,
              RecPetMax = 0x114;
constexpr int GameDataFlag = 0x106, GameMonsterRegions = 0x1d0;
constexpr int TablesPetTypes = 0x12d8, TablesPetTypeCount = 0x12e0, PetTypeSize = 200, PetTypeFlags = 4;
constexpr uint8_t PetTypeWarp = 1;                           // pettype.txt warp: the pet follows its owner
constexpr int PetEntrySize = 0x20, NodeFlags = 0x00, NodeId = 0x04, NodeNext = 0x18;
constexpr uint32_t UnitPlayer = 0, UnitMonster = 1;
constexpr int DoRaiseSkeleton = 31, DoIronGolem = 57, DoRevive = 58, DoBindDemon = 158, StartRaiseSkeleton = 15;
constexpr int RaiseSkeleton = 70, RaiseSkeletalMage = 80;
constexpr int ModeNeutral = 1;

struct SummonParams {
	uint32_t flags;  // 1: at x/y; 0: at the owner's target
	uint32_t pad;
	void* owner;
	int16_t monster;
	int16_t zero12;
	int32_t zero14;
	int32_t mode;
	int32_t x, y;
	int32_t petType, petMax;
	int32_t zero2c;
};
static_assert(sizeof(SummonParams) == 0x30);

using PetFreeFn = void (*)(void* game, void* player) noexcept;
using WarpPetsFn = void (*)(void* game, void* player, int32_t x, int32_t y) noexcept;
using SkillFn = int64_t (*)(void* game, void* unit, int32_t skill, int32_t level) noexcept;  // srvst / srvdo
using FindUnitFn = void* (*)(void* game, uint32_t type, uint32_t id) noexcept;
using SkillLevelFn = int32_t (*)(void* unit, void* skill, int32_t bonus, int32_t zero) noexcept;
using SkillRecordFn = uint8_t* (*)(uint32_t dataFlag, int32_t skill) noexcept;
using SummonClassFn = int32_t (*)(void* owner, int32_t zero, int32_t skill, int32_t level, int32_t* mode, void*, void*) noexcept;
using DataTablesFn = uint8_t* (*)(uint32_t dataFlag) noexcept;
using EvalCalcFn = int32_t (*)(uint32_t dataFlag, void* unit, int32_t calc, int32_t skill, int32_t level) noexcept;
using SummonFn = void* (*)(void* game, SummonParams* params) noexcept;
using PetLevelFn = void (*)(void* game, void* owner, void* pet, int32_t zero, int32_t level) noexcept;
using SkelBonusFn = void (*)(void* game, void* owner, void* pet, int32_t element, int32_t skill, int32_t level) noexcept;
using OwnerValueFn = int32_t (*)(void* unit) noexcept;
using SkillToPetFn = void (*)(void* game, void* owner, void* pet, int32_t skill, int32_t level, int32_t ownerValue, int32_t zero) noexcept;
using SkelExtraFn = void (*)(void* owner, void* pet) noexcept;
using PetAiFn = void (*)(void* game, void* pet, int32_t zero, int32_t ownerValue) noexcept;
using RemoveUnitFn = void (*)(void* game, void* unit) noexcept;
using UnitRoomFn = void* (*)(void* unit) noexcept;
using FindRoomFn = void* (*)(void* room, int32_t x, int32_t y) noexcept;
using SpawnFn = void* (*)(void* game, void* room, int32_t x, int32_t y, int32_t monster, int32_t mode, int32_t search, int16_t flags) noexcept;
using SetFlagFn = void (*)(void* unit, uint32_t flag, int32_t on) noexcept;
using UnitFn = void (*)(void* unit) noexcept;
using UnitIntFn = void (*)(void* unit, int32_t value) noexcept;
using UnitIntIntFn = void (*)(void* unit, int32_t a, int32_t b) noexcept;
using PtrUnitFn = void (*)(void* a, void* unit) noexcept;
using GameUnitPlayerFn = void (*)(void* game, void* unit, void* player) noexcept;
using BindFn = bool (*)(void* game, void* player, void* monster, int32_t skill, int32_t level, int32_t ownerValue, uint8_t fresh) noexcept;

struct Engine {
	FindUnitFn findUnit;
	SkillLevelFn skillLevel;
	SkillRecordFn skillRecord;
	SummonClassFn summonClass;
	DataTablesFn dataTables;
	EvalCalcFn evalCalc;
	SummonFn summon;
	PetLevelFn petLevel;
	SkelBonusFn skelBonus;
	OwnerValueFn ownerValue;   // the owner's value SkillToPet takes (unit +0x12c)
	SkillToPetFn skillToPet;
	SkelExtraFn skelExtra;
	OwnerValueFn ownerAiValue;  // the owner's value the pet AI takes (unit +0x130)
	PetAiFn petAi;
	RemoveUnitFn removeUnit;
	UnitRoomFn unitRoom;
	FindRoomFn findRoom;
	SpawnFn spawn;
	SetFlagFn setFlag;
	UnitFn bindPrep0;            // what Bind Demon does to its target before the bind
	PtrUnitFn bindPrep1;         // (game's monster regions, monster)
	GameUnitPlayerFn bindPrep2;  // (game, monster, player)
	PtrUnitFn bindPrep3;         // (game, monster's group)
	UnitIntFn bindPrep4;         // (monster, 0)
	UnitFn bindPrep5;
	BindFn bind;
	UnitIntFn bindPost0;         // (monster, 1)
	UnitIntIntFn bindPost1;      // (monster, 8, 1)
	UnitFn bindPost2;
};
Engine g_engine {};

PetFreeFn g_petFreeOriginal = nullptr;
WarpPetsFn g_warpPetsOriginal = nullptr;
SkillFn g_start15 = nullptr;  // the start and do slots' functions before ours
SkillFn g_do31 = nullptr;

const D2RL::PluginContext* g_context = nullptr;
bas::Settings g_settings;
std::atomic<bool> g_persistOn{false}, g_corpseFreeOn{false};
std::atomic<int> g_layout{0};  // skill record layout: 0 not checked, 1 as expected, -1 not (persistence stays off)

// --- The kept pets, by character name (game server thread; the status command reads counts) -------------------------

constexpr int MaxPets = 64, MaxCharacters = 16;

struct SavedPet {
	int32_t monster;
	int32_t skill;
	int32_t level;
	bool demon;
};

struct Saved {
	char name[16];
	SavedPet pets[MaxPets];
	int count;
	bool used;
};

SRWLOCK g_lock = SRWLOCK_INIT;
Saved g_saved[MaxCharacters];
std::atomic<uint32_t> g_kept{0}, g_restored{0}, g_demonsRestored{0}, g_failed{0}, g_corpseFree{0}, g_faults{0};
char g_last[200] = "none";  // the last keep or bring back, for the status command

auto At8(const void* p, int offset) noexcept -> uint8_t {
	return *(static_cast<const uint8_t*>(p) + offset);
}
template <typename T>
auto At(const void* p, int offset) noexcept -> T {
	T v;
	std::memcpy(&v, static_cast<const uint8_t*>(p) + offset, sizeof(T));
	return v;
}

auto PlayerData(void* player) noexcept -> uint8_t* {
	return player != nullptr && At<uint32_t>(player, UnitType) == UnitPlayer ? At<uint8_t*>(player, UnitData) : nullptr;
}

void CopyName(const uint8_t* data, char* out) noexcept {
	std::memcpy(out, data + PlayerName, 16);
	out[15] = '\0';
}

// The record layout is checked once, on Raise Skeleton (start 15, do 31, a skeleton pet type, charclass Necromancer).
auto LayoutOk(uint32_t dataFlag) noexcept -> bool {
	if (g_layout == 0) {
		const uint8_t* rec = g_engine.skillRecord(dataFlag, RaiseSkeleton);
		const bool ok = rec != nullptr && At<int16_t>(rec, RecId) == RaiseSkeleton && At<int16_t>(rec, RecStart) == StartRaiseSkeleton &&
		                At<int16_t>(rec, RecDo) == DoRaiseSkeleton && static_cast<int8_t>(At8(rec, RecPetType)) > 0 &&
		                static_cast<int8_t>(At8(rec, RecClass)) == 2;
		g_layout = ok ? 1 : -1;
		if (!ok) {
			plog::Warn("skill record layout not as expected (Raise Skeleton): keeping and bringing back summons is off");
		}
	}
	return g_layout == 1;
}

// The owner's skill that summons `monster` as `petType`; else the first of that pet type; null for neither.
auto OwnerSkill(void* owner, int petType, int32_t monster) noexcept -> void* {
	const uint8_t* list = At<uint8_t*>(owner, UnitSkills);
	void* any = nullptr;
	for (uint8_t* s = list != nullptr ? At<uint8_t*>(list, SkillsFirst) : nullptr; s != nullptr; s = At<uint8_t*>(s, SkillNext)) {
		const uint8_t* rec = At<uint8_t*>(s, SkillRecord);
		if (rec == nullptr || static_cast<int8_t>(At8(rec, RecPetType)) != petType) {
			continue;
		}
		if (At<int16_t>(rec, RecSummon) == monster) {
			return s;
		}
		if (any == nullptr) {
			any = s;
		}
	}
	return any;
}

auto OwnerSkillById(void* owner, int32_t skill) noexcept -> void* {
	const uint8_t* list = At<uint8_t*>(owner, UnitSkills);
	for (uint8_t* s = list != nullptr ? At<uint8_t*>(list, SkillsFirst) : nullptr; s != nullptr; s = At<uint8_t*>(s, SkillNext)) {
		const uint8_t* rec = At<uint8_t*>(s, SkillRecord);
		if (rec != nullptr && At<int16_t>(rec, RecId) == skill) {
			return s;
		}
	}
	return nullptr;
}

// Every warp pet of `player` that a summon skill of theirs made, in pet type order. Iron Golem (D2R saves it) and
// Revive (timed) are left out.
auto Collect(void* game, void* player, SavedPet* out) noexcept -> int {
	uint8_t* data = PlayerData(player);
	const uint8_t* table = data != nullptr ? At<uint8_t*>(data, PlayerPets) : nullptr;
	const uint32_t dataFlag = At8(game, GameDataFlag);
	if (table == nullptr || !LayoutOk(dataFlag)) {
		return -1;
	}
	const uint8_t* tables = g_engine.dataTables(dataFlag);
	const int64_t typeCount = At<int64_t>(tables, TablesPetTypeCount);
	const uint8_t* types = At<uint8_t*>(tables, TablesPetTypes);
	const uint8_t* entries = At<uint8_t*>(table, 0);
	const int playerClass = At<int32_t>(player, UnitClass);
	int n = 0;
	for (int type = 1; type < typeCount && entries != nullptr; ++type) {
		if ((At8(types + static_cast<size_t>(type) * PetTypeSize, PetTypeFlags) & PetTypeWarp) == 0) {
			continue;
		}
		for (const uint8_t* node = At<uint8_t*>(entries + static_cast<size_t>(type) * PetEntrySize, 0); node != nullptr;
		     node = At<uint8_t*>(node, NodeNext)) {
			if ((At8(node, NodeFlags) & 1) != 0) {
				continue;
			}
			void* pet = g_engine.findUnit(game, UnitMonster, At<uint32_t>(node, NodeId));
			if (pet == nullptr || n == MaxPets) {
				continue;
			}
			const int32_t monster = At<int32_t>(pet, UnitClass);
			void* skill = OwnerSkill(player, type, monster);
			const uint8_t* rec = skill != nullptr ? At<uint8_t*>(skill, SkillRecord) : nullptr;
			if (rec == nullptr) {
				continue;  // not from a skill of theirs: the hireling, a pet from another source
			}
			const int16_t doFn = At<int16_t>(rec, RecDo);
			const bool demon = doFn == DoBindDemon;
			if (doFn == DoIronGolem || doFn == DoRevive ||
			    (demon ? !bas::KeepsDemon(g_settings, playerClass) : !bas::KeepsSummon(g_settings, static_cast<int8_t>(At8(rec, RecClass))))) {
				continue;
			}
			out[n++] = {monster, At<int16_t>(rec, RecId), g_engine.skillLevel(player, skill, 1, 0), demon};
		}
	}
	return n;
}

void Keep(void* game, void* player) noexcept {
	SavedPet pets[MaxPets];
	const int n = Collect(game, player, pets);
	if (n < 0) {
		return;  // no pet table (already freed) or an unknown layout: keep what was saved before
	}
	char name[16];
	CopyName(PlayerData(player), name);
	AcquireSRWLockExclusive(&g_lock);
	Saved* slot = nullptr;
	for (Saved& s : g_saved) {
		if (s.used && std::strcmp(s.name, name) == 0) {
			slot = &s;
		}
	}
	for (Saved& s : g_saved) {
		if (slot == nullptr && !s.used) {
			slot = &s;
		}
	}
	if (slot != nullptr) {
		std::memcpy(slot->name, name, sizeof(name));
		std::memcpy(slot->pets, pets, sizeof(SavedPet) * static_cast<size_t>(n));
		slot->count = n;
		slot->used = n > 0;
	}
	ReleaseSRWLockExclusive(&g_lock);
	if (n > 0) {
		g_kept += static_cast<uint32_t>(n);
		std::snprintf(g_last, sizeof(g_last), "kept %d for %s (first: monster %d, skill %d, level %d)", n, name,
		              pets[0].monster, pets[0].skill, pets[0].level);
		plog::Info("%s", g_last);
	}
}

auto Take(void* player, SavedPet* out) noexcept -> int {
	char name[16];
	CopyName(PlayerData(player), name);
	int n = 0;
	AcquireSRWLockExclusive(&g_lock);
	for (Saved& s : g_saved) {
		if (s.used && std::strcmp(s.name, name) == 0) {
			n = s.count;
			std::memcpy(out, s.pets, sizeof(SavedPet) * static_cast<size_t>(n));
			s.used = false;
		}
	}
	ReleaseSRWLockExclusive(&g_lock);
	return n;
}

// Summons `monster` for `owner` as `skill` does: at x/y when `atXY`, else at the owner's target. As Raise Skeleton's do
// function 0x55e440 does after its corpse checks; the skeleton bonuses only for its own pets.
auto SummonPet(void* game, void* owner, int32_t skill, int32_t level, int32_t monster, bool atXY, int32_t x, int32_t y) noexcept -> void* {
	const uint32_t dataFlag = At8(game, GameDataFlag);
	const uint8_t* rec = g_engine.skillRecord(dataFlag, skill);
	if (rec == nullptr) {
		return nullptr;
	}
	const int petType = static_cast<int8_t>(At8(rec, RecPetType));
	if (petType < 0 || petType >= At<int64_t>(g_engine.dataTables(dataFlag), TablesPetTypeCount)) {
		return nullptr;
	}
	int32_t mode = 0;
	const int32_t skillMonster = g_engine.summonClass(owner, 0, skill, level, &mode, nullptr, nullptr);
	if (skillMonster < 0) {
		return nullptr;
	}
	SummonParams params {};
	params.flags = atXY ? 1 : 0;
	params.owner = owner;
	params.monster = static_cast<int16_t>(monster >= 0 ? monster : skillMonster);
	params.mode = mode;
	params.x = x;
	params.y = y;
	params.petType = petType;
	params.petMax = g_engine.evalCalc(dataFlag, owner, At<int32_t>(rec, RecPetMax), skill, level);
	void* pet = g_engine.summon(game, &params);
	if (pet == nullptr) {
		return nullptr;
	}
	const bool skeleton = At<int16_t>(rec, RecDo) == DoRaiseSkeleton;
	g_engine.petLevel(game, owner, pet, 0, level);
	if (skeleton) {
		g_engine.skelBonus(game, owner, pet, 0, skill, level);
	}
	g_engine.skillToPet(game, owner, pet, skill, level, g_engine.ownerValue(owner), 0);
	if (skeleton) {
		g_engine.skelExtra(owner, pet);
	}
	g_engine.petAi(game, pet, 0, g_engine.ownerAiValue(owner));
	return pet;
}

// A bound demon, as Bind Demon's do function 0x520cf0 binds a monster once its roll succeeds
auto BindDemon(void* game, void* player, int32_t skill, int32_t level, int32_t monster, int32_t x, int32_t y) noexcept -> bool {
	void* room = g_engine.findRoom(g_engine.unitRoom(player), x, y);
	if (room == nullptr) {
		return false;
	}
	void* mon = g_engine.spawn(game, room, x, y, monster, ModeNeutral, -1, 0x42);
	if (mon == nullptr) {
		mon = g_engine.spawn(game, room, x, y, monster, ModeNeutral, 4, 0x42);
	}
	if (mon == nullptr) {
		return false;
	}
	g_engine.setFlag(mon, 0x80000000u, 1);
	g_engine.bindPrep0(mon);
	g_engine.bindPrep1(At<void*>(game, GameMonsterRegions), mon);
	g_engine.bindPrep2(game, mon, player);
	g_engine.bindPrep3(game, At<void*>(mon, UnitMonsterGroup));
	g_engine.bindPrep4(mon, 0);
	g_engine.bindPrep5(mon);
	if (!g_engine.bind(game, player, mon, skill, level, g_engine.ownerValue(player), 1)) {
		g_engine.removeUnit(game, mon);
		return false;
	}
	g_engine.bindPost0(mon, 1);
	g_engine.bindPost1(mon, 8, 1);
	g_engine.bindPost2(mon);
	return true;
}

// The bound demons the player has now (D2R brings one back from the save on its own)
auto PresentDemons(void* game, void* player, int32_t bindSkill, int32_t* out) noexcept -> size_t {
	const uint8_t* table = At<uint8_t*>(PlayerData(player), PlayerPets);
	const uint8_t* entries = table != nullptr ? At<uint8_t*>(table, 0) : nullptr;
	const uint32_t dataFlag = At8(game, GameDataFlag);
	const uint8_t* rec = g_engine.skillRecord(dataFlag, bindSkill);
	if (entries == nullptr || rec == nullptr) {
		return 0;
	}
	const int petType = static_cast<int8_t>(At8(rec, RecPetType));
	size_t n = 0;
	for (const uint8_t* node = petType > 0 ? At<uint8_t*>(entries + static_cast<size_t>(petType) * PetEntrySize, 0) : nullptr;
	     node != nullptr && n < MaxPets; node = At<uint8_t*>(node, NodeNext)) {
		if (void* pet = g_engine.findUnit(game, UnitMonster, At<uint32_t>(node, NodeId)); pet != nullptr) {
			out[n++] = At<int32_t>(pet, UnitClass);
		}
	}
	return n;
}

void BringBack(void* game, void* player, int32_t x, int32_t y) noexcept {
	if (PlayerData(player) == nullptr) {
		return;
	}
	SavedPet pets[MaxPets];
	const int n = Take(player, pets);
	if (n == 0) {
		return;
	}
	int summons = 0, demons = 0, failed = 0;
	int32_t saved[MaxPets], present[MaxPets];
	size_t savedIndex[MaxPets], savedCount = 0;
	for (int i = 0; i < n; ++i) {
		if (pets[i].demon) {
			savedIndex[savedCount] = static_cast<size_t>(i);
			saved[savedCount++] = pets[i].monster;
			continue;
		}
		void* skill = OwnerSkillById(player, pets[i].skill);
		const int32_t level = skill != nullptr ? g_engine.skillLevel(player, skill, 1, 0) : 0;
		if (SummonPet(game, player, pets[i].skill, level > 0 ? level : pets[i].level, pets[i].monster, true, x, y) != nullptr) {
			++summons;
		} else {
			++failed;
		}
	}
	if (savedCount > 0) {
		const size_t presentCount = PresentDemons(game, player, pets[savedIndex[0]].skill, present);
		size_t spawn[MaxPets];
		const size_t m = bas::DemonsToSpawn(g_settings, saved, savedCount, present, presentCount, spawn);
		for (size_t k = 0; k < m; ++k) {
			const SavedPet& p = pets[savedIndex[spawn[k]]];
			void* skill = OwnerSkillById(player, p.skill);
			const int32_t level = skill != nullptr ? g_engine.skillLevel(player, skill, 1, 0) : 0;
			if (BindDemon(game, player, p.skill, level > 0 ? level : p.level, p.monster, x, y)) {
				++demons;
			} else {
				++failed;
			}
		}
	}
	g_restored += static_cast<uint32_t>(summons);
	g_demonsRestored += static_cast<uint32_t>(demons);
	g_failed += static_cast<uint32_t>(failed);
	char name[16];
	CopyName(PlayerData(player), name);
	std::snprintf(g_last, sizeof(g_last), "brought back %d summons and %d bound demons for %s (%d failed)", summons, demons, name, failed);
	plog::Info("%s", g_last);
}

void Fault(const char* what) noexcept {
	if (plog::Sample(g_faults)) {
		plog::Warn("memory fault in %s (%u so far)", what, g_faults.load());
	}
}

void GuardedKeep(void* game, void* player) noexcept {
	__try {
		Keep(game, player);
	} __except (EXCEPTION_EXECUTE_HANDLER) {
		Fault("keep");
	}
}

void GuardedBringBack(void* game, void* player, int32_t x, int32_t y) noexcept {
	__try {
		BringBack(game, player, x, y);
	} __except (EXCEPTION_EXECUTE_HANDLER) {
		Fault("bring back");
	}
}

void PetFree(void* game, void* player) noexcept {
	if (g_persistOn && game != nullptr) {
		GuardedKeep(game, player);
	}
	g_petFreeOriginal(game, player);
}

void WarpPets(void* game, void* player, int32_t x, int32_t y) noexcept {
	g_warpPetsOriginal(game, player, x, y);
	if (g_persistOn && game != nullptr) {
		GuardedBringBack(game, player, x, y);
	}
}

// --- Skeletons without a corpse ------------------------------------------------------------------------------------

auto CorpseFreeSkill(void* unit, int32_t skill) noexcept -> bool {
	return g_corpseFreeOn && (skill == RaiseSkeleton || skill == RaiseSkeletalMage) && unit != nullptr &&
	       At<uint32_t>(unit, UnitType) == UnitPlayer;
}

// Start 15 (Raise Skeleton, Raise Skeletal Mage) refuses the cast with no corpse under the cursor: allow it.
auto Start15(void* game, void* unit, int32_t skill, int32_t level) noexcept -> int64_t {
	const int64_t ok = g_start15(game, unit, skill, level);
	return ok == 0 && CorpseFreeSkill(unit, skill) ? 1 : ok;
}

auto GuardedCorpseFree(void* game, void* unit, int32_t skill, int32_t level) noexcept -> int64_t {
	__try {
		return SummonPet(game, unit, skill, level, -1, false, 0, 0) != nullptr ? 1 : 0;
	} __except (EXCEPTION_EXECUTE_HANDLER) {
		Fault("corpse-free summon");
		return 0;
	}
}

// Do 31: with a corpse, D2R's function; without one, the same summon at the cast's target
auto Do31(void* game, void* unit, int32_t skill, int32_t level) noexcept -> int64_t {
	if (CorpseFreeSkill(unit, skill) && g_start15(game, unit, skill, level) == 0) {
		const int64_t ran = GuardedCorpseFree(game, unit, skill, level);
		g_corpseFree += ran != 0 ? 1 : 0;
		return ran;
	}
	return g_do31(game, unit, skill, level);
}

// --- Install --------------------------------------------------------------------------------------------------------

auto FindSites(uintptr_t exeBase, Site* const* sites, size_t count, char* report, size_t size) noexcept -> bool {
	const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(exeBase);
	const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS64*>(exeBase + static_cast<uintptr_t>(dos->e_lfanew));
	bool all = true;
	for (size_t k = 0; k < count; ++k) {
		Site& site = *sites[k];
		static bas::Pattern pattern;
		if (!bas::ParsePattern(site.pattern, &pattern)) {
			std::snprintf(report, size, "off: bad signature for %s", site.name);
			return false;
		}
		const IMAGE_SECTION_HEADER* section = IMAGE_FIRST_SECTION(nt);
		int found = 0;
		for (unsigned i = 0; i < nt->FileHeader.NumberOfSections; ++i, ++section) {
			if ((section->Characteristics & IMAGE_SCN_MEM_EXECUTE) == 0 || section->Misc.VirtualSize == 0) {
				continue;
			}
			const auto* start = reinterpret_cast<const uint8_t*>(exeBase + section->VirtualAddress);
			size_t at = 0;
			const int n = bas::FindPattern(start, section->Misc.VirtualSize, pattern, &at);
			if (n > 0 && found == 0) {
				site.at = start + at;
			}
			found += n;
		}
		if (found != 1) {
			site.at = nullptr;
			std::snprintf(report, size, "off: signature for %s found %d times", site.name, found);
			all = false;
		}
	}
	return all;
}

template <typename Fn>
auto Call(const Site& site, size_t offset, Fn* out) noexcept -> bool {
	*out = reinterpret_cast<Fn>(const_cast<uint8_t*>(bas::CallTarget(site.at + offset)));
	return *out != nullptr;
}

auto LeaTarget(const uint8_t* lea) noexcept -> const uint8_t* {
	int32_t disp = 0;
	std::memcpy(&disp, lea + 3, sizeof(disp));
	return lea + 7 + disp;
}

auto ResolveEngine() noexcept -> bool {
	Engine& e = g_engine;
	e.findUnit = reinterpret_cast<FindUnitFn>(const_cast<uint8_t*>(g_findUnit.at - 15));
	e.skillLevel = reinterpret_cast<SkillLevelFn>(const_cast<uint8_t*>(g_skillLevel.at - 14));
	using PetTypeCountFn = void (*)() noexcept;
	PetTypeCountFn petTypeCount = nullptr;
	bool ok = Call(g_skelHead, 0x58, &e.skillRecord) && Call(g_skelHead, 0x85, &e.summonClass) &&
	          Call(g_skelHead, 0xd9, &petTypeCount);
	ok = ok && (e.dataTables = reinterpret_cast<DataTablesFn>(const_cast<uint8_t*>(
	                bas::CallTarget(reinterpret_cast<const uint8_t*>(petTypeCount) + 6)))) != nullptr;
	ok = ok && Call(g_skelTail, 0x0b, &e.evalCalc) && Call(g_skelTail, 0x1a, &e.summon) && Call(g_skelTail, 0x3b, &e.petLevel) &&
	     Call(g_skelTail, 0x56, &e.skelBonus) && Call(g_skelTail, 0x5e, &e.ownerValue) && Call(g_skelTail, 0x7b, &e.skillToPet) &&
	     Call(g_skelTail, 0x86, &e.skelExtra) && Call(g_skelTail, 0x8e, &e.ownerAiValue) && Call(g_skelTail, 0x9f, &e.petAi);
	ok = ok && Call(g_skelRemove, 0x12, &e.removeUnit);
	ok = ok && Call(g_summonRoom, 0x00, &e.unitRoom) && Call(g_summonRoom, 0x0e, &e.findRoom) && Call(g_summonRoom, 0x4e, &e.spawn) &&
	     Call(g_summonRoom, 0xb5, &e.setFlag);
	ok = ok && Call(g_bind, 0x03, &e.bindPrep0) && Call(g_bind, 0x12, &e.bindPrep1) && Call(g_bind, 0x20, &e.bindPrep2) &&
	     Call(g_bind, 0x2f, &e.bindPrep3) && Call(g_bind, 0x39, &e.bindPrep4) && Call(g_bind, 0x41, &e.bindPrep5) &&
	     Call(g_bind, 0x68, &e.bind) && Call(g_bind, 0x79, &e.bindPost0) && Call(g_bind, 0x8a, &e.bindPost1) &&
	     Call(g_bind, 0x92, &e.bindPost2);
	return ok;
}

// Puts `function` in a skill table slot, keeping the slot's current function in `own`
auto WrapSlot(const uint8_t* table, int slot, SkillFn* own, SkillFn function) noexcept -> bool {
	const uint64_t slotRva = static_cast<uint64_t>(reinterpret_cast<uintptr_t>(table) - g_context->exeBase) + static_cast<uint64_t>(slot) * 8;
	uint64_t current = 0;
	std::memcpy(&current, table + static_cast<size_t>(slot) * 8, sizeof(current));
	*own = reinterpret_cast<SkillFn>(current);
	return current != 0 && g_context->PatchWriteU64(slotRva, &current, sizeof(current), reinterpret_cast<uint64_t>(function));
}

auto Hook(const Site& site, const uint8_t* entryBytes, uint32_t entrySize, void* target, void** original) noexcept -> bool {
	const uint8_t* entry = site.at - EntrySkip;
	return std::memcmp(entry, entryBytes, entrySize) == 0 &&
	       g_context->InstallInlineHook(static_cast<uint64_t>(reinterpret_cast<uintptr_t>(entry) - g_context->exeBase), entryBytes,
	                                    entrySize, target, original);
}

}  // namespace

auto InstallPersist(const D2RL::PluginContext* context, char* report, size_t size) noexcept -> bool {
	g_context = context;
	static char toml[4096];
	if (context->ReadConfig(toml, sizeof(toml) - 1)) {
		g_settings = bas::ParseSettings(toml);
	} else {
		plog::Warn("config not readable; using defaults");
	}
	Site* const sites[] = {&g_petFree, &g_warpPets, &g_findUnit, &g_skillLevel, &g_skelHead, &g_skelTail,
	                       &g_skelRemove, &g_summonRoom, &g_bind, &g_startTable, &g_doTable};
	if (!FindSites(context->exeBase, sites, std::size(sites), report, size)) {
		return false;
	}
	if (!ResolveEngine()) {
		std::snprintf(report, size, "off: a call in a signed site is not where it was");
		return false;
	}
	const bool kept = Hook(g_petFree, PetFreeEntry, sizeof(PetFreeEntry), reinterpret_cast<void*>(&PetFree),
	                       reinterpret_cast<void**>(&g_petFreeOriginal)) &&
	                  Hook(g_warpPets, WarpPetsEntry, sizeof(WarpPetsEntry), reinterpret_cast<void*>(&WarpPets),
	                       reinterpret_cast<void**>(&g_warpPetsOriginal));
	g_persistOn = kept;
	bool corpseFree = false;
	if (g_settings.corpseFreeSkeletons) {
		const uint8_t* startTable = LeaTarget(g_startTable.at + 9);
		const uint8_t* doTable = LeaTarget(g_doTable.at + 6);
		const uint8_t* skeletonDo = g_skelHead.at - SkelHeadAt;
		uint64_t do31 = 0;
		std::memcpy(&do31, doTable + static_cast<size_t>(DoRaiseSkeleton) * 8, sizeof(do31));
		// Only over D2R's own do 31: another plugin's function there may not be Raise Skeleton's.
		corpseFree = do31 == reinterpret_cast<uintptr_t>(skeletonDo) && WrapSlot(startTable, StartRaiseSkeleton, &g_start15, Start15) &&
		             WrapSlot(doTable, DoRaiseSkeleton, &g_do31, Do31);
	}
	g_corpseFreeOn = corpseFree;
	std::snprintf(report, size, "keep summons %s (pet free rva 0x%llx, pet warp rva 0x%llx), corpse-free skeletons %s",
	              kept ? "on" : "off: hook refused",
	              static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(g_petFree.at - EntrySkip) - context->exeBase),
	              static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(g_warpPets.at - EntrySkip) - context->exeBase),
	              corpseFree ? "on" : (g_settings.corpseFreeSkeletons ? "off: skill slot not D2R's or refused" : "off in settings"));
	return kept || corpseFree;
}

void UninstallPersist() noexcept {
	g_persistOn = false;
	g_corpseFreeOn = false;
}

void PersistStatus(char* out, size_t size) noexcept {
	int characters = 0;
	AcquireSRWLockShared(&g_lock);
	for (const Saved& s : g_saved) {
		characters += s.used ? 1 : 0;
	}
	ReleaseSRWLockShared(&g_lock);
	std::snprintf(out, size,
	              "keep %s, corpse-free %s, layout %d | kept %u, brought back %u summons + %u demons, failed %u, corpse-free casts %u, "
	              "faults %u, characters waiting %d | last: %s",
	              g_persistOn ? "on" : "off", g_corpseFreeOn ? "on" : "off", g_layout.load(), g_kept.load(), g_restored.load(),
	              g_demonsRestored.load(), g_failed.load(), g_corpseFree.load(), g_faults.load(), characters, g_last);
}
