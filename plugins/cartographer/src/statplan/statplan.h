// Cartographer apply plan: turns the drawn map properties into the stat entries the engine part applies, and decides
// when the player's list goes on and off. Pure C++ on plain structs (no engine, no SDK); the engine part only carries
// the plan out. Stat ids come from the game's itemstatcost.txt, never from this code.
#pragma once
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace cartographer::statplan {

enum class Target { Monsters, Players };

// A map property: which stat, on whom, and the value. The stat is an itemstatcost name the game's own tables know.
struct Property {
	Target target = Target::Monsters;
	std::string stat;
	int value = 0;
	int layer = 0; // the stat's layer (skill and level for a proc stat); 0 for nearly every stat
	friend bool operator==(const Property &a, const Property &b)
	{
		return a.target == b.target && a.stat == b.stat && a.value == b.value && a.layer == b.layer;
	}
};

// Highest stat id the engine part will pass to the game (itemstatcost has a few hundred rows).
constexpr int kMaxStatId = 2047;
// The game's state sender copies at most 16 entries of a list (cartographer/07-map-stats-parts.md, static), so more player stats than
// this would show on the server and not on the sheet.
constexpr size_t kMaxPlayerStats = 16;

// itemstatcost.txt: stat name -> id.
struct StatIds {
	std::vector<std::pair<std::string, int>> byName;
	std::vector<std::pair<std::string, std::string>> descKeys; // stat name -> its descstrpos string key (rows that have one)
	std::vector<std::pair<std::string, std::string>> descNegKeys; // stat name -> its descstrneg string key (rows that have one)
	std::vector<std::pair<std::string, int>> ops; // stat name -> its Op column (rows that have a whole number there)
	bool loaded = false; // false: the table could not be read, so names are not checked and nothing can be applied

	// The id of `name` (exact), or -1.
	int find(std::string_view name) const;
	// The descstrpos string key of stat `name`, or "".
	std::string descKey(std::string_view name) const;
	// The descstrneg string key of stat `name` (the text for a negative value), or "".
	std::string descNegKey(std::string_view name) const;
	// The Op column of stat `name`, or -1 (no such row, no Op column or no number in it).
	int opOf(std::string_view name) const;
	// The name of stat `id`, or "" when no row has it.
	std::string nameOf(int id) const;
	// The listed name closest to `name` (for a "did you mean" message), or "" when nothing is close.
	std::string suggest(std::string_view name) const;
};

// Reads itemstatcost.txt text. The id is the `*ID` column when there is one, else the row number (0-based, as the
// game counts rows). Rows without a Stat name are skipped. `loaded` is true when a Stat column was found.
StatIds parseItemStatCost(std::string_view text);

// One stat on one target, ready for SetListStat.
struct Entry {
	std::string name;
	int stat = 0;
	int value = 0;
	int layer = 0;
};

// A drawn property that cannot be applied, and why (plain English).
struct Skipped {
	Target target = Target::Monsters;
	std::string stat;
	std::string why;
};

struct Plan {
	std::vector<Entry> monsters;
	std::vector<Entry> players;
	std::vector<Skipped> skipped;
	bool empty() const { return monsters.empty() && players.empty(); }
};

// Why `stat` (itemstatcost name and id) must not be put on `target`, in plain English, or "" when it may be. The game
// reads these as a total (base plus every list) and writes the result back as the base value, so a list value would be
// baked into the saved character: statpts, newskills, gold and goldbank (spending), hitpoints, mana and stamina
// (current values, rewritten every tick), level and experience. The maxima (maxhp, maxmana, maxstamina) and the
// attributes are item stats and are fine. `level` is also refused on monsters: the game writes it itself during
// monster setup. Matched by name or by the engine's fixed id (4, 5, 6, 8, 10, 12 to 15), so a renamed row is still
// caught. The vanilla itemstatcost has no other stat with this behaviour (lastexp and nextexp are table look-ups).
// A stat that needs a skill or state number is allowed when `layer` is not 0 (a monster route's Param gives it).
std::string refusedReason(Target target, std::string_view stat, int id, int layer = 0);

// Resolves the drawn properties. A name that is not in `ids`, a value of 0, an id outside 0..kMaxStatId and a stat
// refusedReason() names are skipped, never guessed. With `ids.loaded` false nothing can be resolved and every property
// is skipped. With `playerStats` false every player property is skipped (the PlayerStats setting is off).
Plan buildPlan(const std::vector<Property> &properties, const StatIds &ids, bool playerStats = true);

// One stat read off the map item: the game's stat id, layer and value.
struct ItemStat {
	int stat = 0;
	int layer = 0;
	int value = 0;
};

// Decodes the buffer D2RLoader's ItemListCopy fills: `count` entries of four int32, {layer, stat, value, 0} (cartographer/14-item-stats.md
// section 16). The layout is the loader's, not the game's, so it is checked: every entry (up to `maxStats`) needs a zero fourth int, a layer
// 0..0xffff and a stat 0..kMaxStatId. If one entry does not fit, nothing is returned and `problem` says why (fail open: no stats).
std::vector<ItemStat> decodeItemStatList(const int32_t *buffer, int count, int maxStats, std::string *problem = nullptr);

// The itemstatcost.txt stat that holds a map item's level (tools/install.ps1 adds the row; the plugin gives every new map item its maps.txt Level, issue #422).
inline constexpr const char *kMapLevelStat = "cartographer_map_level";
// The monster levels maps.txt allows (its Level column).
constexpr int kMinMapLevel = 1;
constexpr int kMaxMapLevel = 255;

struct MapLevelPick {
	int level = 0;         // the level the map opens at
	bool fromItem = false; // true: the item's stat gave it; false: `fallback` (the maps.txt Level)
	std::string note;      // one plain-English line when the item's stat was unusable or cut, else empty
};

// The level a map opens at: the item's map-level stat (layer 0) when `ids` names the stat and the item has it with a value of 1 or more
// (cut to kMaxMapLevel, with a note), else `fallback`. A missing stat is not an error: an item made before the stat existed has none.
MapLevelPick mapLevelFromItem(const std::vector<ItemStat> &stats, const StatIds &ids, int fallback);

// The map level stat a new map item is given (issue #422): the item's maps.txt Level cut to kMinMapLevel..kMaxMapLevel, so the tooltip shows it first.
// 0 means leave the item alone: the stat could not be read (`currentKnown` false), the item already carries one (`current` 1 or more) or the
// maps.txt Level is below 1.
int mapLevelToStamp(int mapsLevel, int current, bool currentKnown);

// `stats` without the map-level stat, so it is not reported as a stat with no meaning on a map.
std::vector<ItemStat> withoutMapLevel(const std::vector<ItemStat> &stats, const StatIds &ids);

// An unidentified map (pd2-resurrected#1596) opens with this player stat added at kUnidentifiedBonus: the mod's Item Quantity, which its
// own plugin turns into extra drops. Nothing is added when the mod's itemstatcost.txt has no such row.
inline constexpr const char *kUnidentifiedStat = "item_quantity";
constexpr int kUnidentifiedBonus = 30;
// `stats` with the unidentified bonus added (layer 0), or unchanged when `ids` has no kUnidentifiedStat.
std::vector<ItemStat> withUnidentifiedBonus(const std::vector<ItemStat> &stats, const StatIds &ids);

// The properties.txt property that sets the map level stat (install.ps1 adds the row), and its id: the row number, as the game counts rows.
inline constexpr const char *kMapLevelProperty = "map-level";
// The id of the property whose `code` is `code` in properties.txt text, or -1 (no such row, or no code column): the row number, not counting
// the "Expansion" separator row.
int parsePropertyId(std::string_view text, std::string_view code);

// The cube map level (issue #330). `before` and `after` are the item's map level stat before and after the game applied the recipe's
// `map-level` mod; [min, max] is the mod's range and `roll` the value picked in it. The recipe adds `roll` to the level the map has: when the
// game left the stat alone, or set it instead of adding, the result is before + roll; otherwise `after` stands. Cut to 1..kMaxStatValue.
constexpr int kMaxStatValue = 511;
// A value in min..max from `entropy` (min when the range is empty or 1000 or more wide).
int cubeRoll(int min, int max, uint64_t entropy);
// `levelKnown` is false when the map's level (or the input map's) could not be read; the game's own result then stands.
int cubeMapLevelTarget(int before, int after, int min, int max, int roll, bool levelKnown = true);
// Whether the level to add to was read: the item reads worked (`itemReadsOk`) and, when the cube step is hooked, its inputs walk gave a level
// (`inputLevel` >= 0; -1 means not read). A level read as 0, a fresh map without the stat, is known.
bool cubeLevelKnown(bool itemReadsOk, int inputLevel, bool cubeStepHooked);

// The itemstatcost.txt stat that holds a map affix's bonus Density in percent (tools/install.ps1 adds the row and the `map-density` property).
inline constexpr const char *kMapDensityStat = "cartographer_map_density";

// The map's Density with the bonus added: `base` plus `bonus` percentage points, never below 0.
int densityWithBonus(int base, int bonus);

// The map's area level with the AreaLevel area param added: cut to kMinMapLevel..kMaxMapLevel.
int levelWithBonus(int level, int bonus);

// --- Stat routes (issue #537, epic #536) ------------------------------------------------------------------------------------
// Where a stat on a map item goes. The built-in table (builtInRoutes()) and the optional statroutes.txt (mergeRoutes) say it; a stat with no
// route is a player stat under its own name. Routes are by itemstatcost name and never chain: `apply` names an engine stat, an area param
// or a behaviour key, not another route's stat.
enum class RouteTarget {
	Monster,   // `apply` is the itemstatcost stat the game puts on every hostile monster of the map
	Player,    // `apply` is the itemstatcost stat put on the player in the map (blank: the stat itself)
	Area,      // `apply` is an area param (knownAreaParams()); the map's summed value is read with MapRouting::area
	Behaviour, // `apply` is a behaviour key; the summed value is read with MapRouting::behaviour. A key with no handler is logged once and skipped
	None       // the stat is carried for its tooltip only: it does nothing
};

struct Route {
	std::string stat;  // itemstatcost name of the stat on the map item
	RouteTarget target = RouteTarget::Player;
	std::string apply;
	std::optional<int> value; // set: this number is used instead of the item stat's value (blank in statroutes.txt: the item's value)
	std::string param;        // behaviour routes: a parameter handed to the handler with the sum (such as a treasure class row). Monster routes: the stat's layer as a whole number (blank: 0). Unused by the other targets
};

// The built-in routes: the plugin's monster stats (the generic catalogue of issue #539), the area params (Density, AreaLevel, Uniques) and the behaviour keys. New rows are appended, never moved.
const std::vector<Route> &builtInRoutes();

// The area params an Area route may name. Matched ignoring case; routes keep this spelling.
const std::vector<std::string> &knownAreaParams();
// The behaviour key whose Param is a levels.txt Id: a non-zero sum opens that preset level instead of the map's slot (d2r-tools#593).
inline constexpr const char *kFixedLayoutKey = "fixed_layout";

// Whether the plugin has a handler for behaviour `key`: the drop and boss keys (issue #538), extra_groups, lifesteal_pct and phys_as_<fire|ltng|cold|mag|pois> (issue #540), fixed_layout (#593).
bool behaviourHandled(std::string_view key);

// The area param spelling `name` has ignoring case, or "" when it is not one.
std::string canonicalAreaParam(std::string_view name);

// `base` with each row of `overrides` replacing the route of the same Stat (the built-in one keeps its place) or, for a new Stat, added at the end.
std::vector<Route> mergeRoutes(const std::vector<Route> &base, const std::vector<Route> &overrides);

// The route for item stat `stat`, or nullptr (a player stat).
const Route *findRoute(const std::vector<Route> &routes, std::string_view stat);

// One routed sum: the area param or behaviour key, the route's Param (behaviours), and the sum of every layer 0 value over the item.
struct KeyedValue {
	std::string key;
	std::string param;
	int value = 0;
};

// What an opened map's item gave its area params and behaviours (issue #537). #538 and #539 read this; the sums are over every affix on the
// item (one entry per affix, or one the game already added up), not capped by the plugin beyond staying inside int.
struct MapRouting {
	std::vector<KeyedValue> areas;       // one entry per area param
	std::vector<KeyedValue> behaviours;  // one entry per behaviour key and Param
	// The summed value of area param `param` (ignoring case), 0 when no stat routes to it.
	int area(std::string_view param) const;
	// The summed value of behaviour `key` over every Param, 0 when no stat routes to it.
	int behaviour(std::string_view key) const;
	// The summed value of behaviour `key` with exactly this Param, 0 when none.
	int behaviour(std::string_view key, std::string_view param) const;
	bool empty() const { return areas.empty() && behaviours.empty(); }
};

struct ItemProperties {
	std::vector<Property> properties; // in the item's order (monster and player routes only)
	std::vector<std::string> dropped; // one plain-English line for each item stat that was left out
	MapRouting routing;               // the area and behaviour routes' sums
};

// Turns the map item's stats into the map's properties, in the item's order. Each stat is sent where `routes` says: monster and player routes
// become properties (a route's Value replaces the item's value), area and behaviour routes are summed into `routing`, none routes are dropped
// without a line; a stat with no route is a player stat under its own (vanilla) name. buildPlan then refuses what the game bakes into a save.
// A stat with a layer, a value of 0 or an id no itemstatcost row has is dropped and listed in `dropped`. With `ids.loaded` false nothing
// can be named: every stat is dropped.
ItemProperties itemStatsToProperties(const std::vector<ItemStat> &stats, const StatIds &ids, const std::vector<Route> &routes = builtInRoutes());

// Whether a unit with this alignment (the game's UnitAlignment, stat 172: 0 hostile, 1 neutral, 2 ally) gets the map's monster stats: only a
// hostile one does, so player summons, mercenaries and allies never do. -1 (not readable: the UnitStat part is off) counts as hostile, so
// the stats are applied as they were before the check existed.
bool monsterGetsMapStats(int alignment);

// One line for the log: "monsters: item_maxhp_percent(76)=+30; players: fireresist(39)=-20".
std::string describe(const Plan &plan);

// A map seed for a map that is being opened. Mixes the clock, the opening player's id and a per-game counter.
uint64_t mixSeed(uint64_t clock, uint32_t playerId, uint32_t openings);

// What to do with a player's stat list on this tick.
enum class PlayerAction { None, Apply, Remove };

// settingOn: PlayerStats is 1; with it off a list already on the player is removed on the next tick.
// planHasPlayers: the active map has player entries. inMap: the player stands in the slot level. hasList: the plugin
// put a list on this player and has not removed it. A list is removed whenever the map no longer applies, whatever
// the reason (left the level, map closed, plan replaced).
PlayerAction decidePlayer(bool planHasPlayers, bool inMap, bool hasList, bool settingOn);

// What to do with a list the plugin put on a player when it has to come off.
enum class RemoveAction { Forget, StateOffDetachFree, DetachFree };

// onChain: the list is still on the unit's list chain. foundByState: the game's finder returns this very list for the state
// the plugin gave it (and the state and the state-bit call are usable). ownedByPlugin: the list's own fields say it is ours
// (ownsList; only read once the list is known to be on the chain, so its memory is live). A list the unit does not hold, or
// one on the chain whose fields are not ours (the game freed ours and reused the address), is only forgotten: never
// detached, freed or written. Only an owned list on the chain comes off, so the map's player stats never follow the player
// into a vanilla level; the state bit is cleared only when the finder also confirms the list.
RemoveAction decideRemoval(bool onChain, bool foundByState, bool ownedByPlugin);

// Whether a list on the chain is the plugin's: its flags (list +0x1c) and state (list +0x20) equal the values read right after
// the plugin attached it and gave it the state (the attach is engine code that may set bits in the flags, so they are
// compared with what was read then, not with 0). A game list that reused the address has other values. expectedState is the
// state the plugin gave the list; 0 or less never matches.
bool ownsList(uint32_t listFlags, uint32_t listState, uint32_t storedFlags, uint32_t storedState, int expectedState);

// Whether a monster that just spawned in `levelId` gets the monster stats.
bool monsterGetsStats(bool planActive, int levelId, int slotLevel);

// The lists the plugin has put on players: unit id -> list address and the state it was given. Fixed size, so a hook never allocates.
class PlayerLists {
public:
	static constexpr size_t kMax = 16;
	// The list for `unit`, or 0.
	uintptr_t find(uint32_t unit) const;
	// The state the plugin gave the list of `unit` (never read back from the list), or 0.
	int stateOf(uint32_t unit) const;
	// The list's +0x1c and +0x20 as read right after the state was set (0 when unknown).
	uint32_t flagsOf(uint32_t unit) const;
	uint32_t rawStateOf(uint32_t unit) const;
	// False when the table is full or `list` is 0 (the caller then does not apply).
	bool add(uint32_t unit, uintptr_t list, int state = 0, uint32_t flags = 0, uint32_t rawState = 0);
	void remove(uint32_t unit);
	void clear();
	size_t size() const;
	bool empty() const { return size() == 0; }

private:
	struct Slot {
		uint32_t unit = 0;
		uintptr_t list = 0;
		int state = 0;
		uint32_t flags = 0;
		uint32_t rawState = 0;
	};
	Slot slots_[kMax];
};

// --- The state that carries the player's list to the clients (issue #104, cartographer/07-map-stats-parts.md) -----------------
// The game sends a stat list only as part of a state, so the player's list is given a state. The compiled states row
// (build 93847) is 0x44 bytes: i16 overlay1-4 (+2, +4, +6, +8), castoverlay (+0xa), removerlay (+0xc), pgsvoverlay (+0xe);
// the flag field (+0x10..+0x17, bit k at byte +0x10+k/8 mask 1<<(k%8); bit 0 nosend, bit 17 disguise); i16 stat (+0x18),
// setfunc (+0x1a), remfunc (+0x1c); u16 group (+0x1e); i16 skill (+0x38), missile (+0x3a); byte canstack (+0x3c). A
// name lookup that finds nothing is stored as -1 (0xffff), the other empty columns as 0, itemtrans as 0xff (see statplan.cpp). The skills row is 0x2ec bytes with i16 aurastate (+0xa0), auratargetstate
// (+0xa2), passivestate (+0xb4), state1-3 (+0x2d2, +0x2d4, +0x2d6).
constexpr uint32_t kStateRowSize = 0x44;
constexpr uint32_t kSkillRowSize = 0x2ec;

// Empty when the SDK view of a table is the game's table: the row size is the wanted one, the pointers are equal and not
// null, and the 64-bit count equals the SDK's 32-bit one. Else why not.
std::string checkTableView(const void *viewRows, uint32_t viewCount, uint32_t viewRowSize, const void *dtRows, uint64_t dtCount,
                           uint32_t wantRowSize);

// States the game or the mod uses by a fixed id (a scan of D2R.exe call sites that pass a constant state, plus 11 and 92; an under-count).
bool isStaticState(int state);

struct StatePick {
	int state = -1; // -1: none, and player stats stay off (there is no fallback to a row that has something set)
};

// The lowest state id that nothing uses: above 0 and below `count`; every column of the row empty (the whole flag field
// zero, no overlay, stat, skill, missile, function, group, colour, light, sound, item, graphics or vfx entry; see
// candidate() in statplan.cpp); not named by any skills row; not in the static list. `skills` may be null only with
// skillCount 0 (then no skills row names a state). Rows are raw bytes.
StatePick pickPlayerState(const uint8_t *states, uint32_t count, const uint8_t *skills, uint32_t skillCount);

// Why a table gives no pick, for the log and 'cartographer check': one summary line (how many rows have every column empty and how many of
// those are static or named by a skill), then up to `maxRows` of the rows closest to qualifying (not static, not named by a skill; fewest
// non-empty columns first), each with its first non-empty column, its offset and its value. Empty for a null table.
std::vector<std::string> explainNoPick(const uint8_t *states, uint32_t count, const uint8_t *skills, uint32_t skillCount, size_t maxRows = 4);

} // namespace cartographer::statplan
