#include "lobby_gear_run.h"

#include <atomic>
#include <string>
#include <vector>

#include "dll_log.h"
#include "gear_buttons_hook.h"
#include "gear_model.h"
#include "gear_screen.h"
#include "hero_map_file.h"
#include "hero_match.h"
#include "last_stand_memory.h"
#include "lobby_gear.h"
#include "lobby_list_hook.h"
#include "picker_accept_hook.h"
#include "picker_model_hook.h"
#include "picker_open_hook.h"
#include "picker_view_hook.h"
#include "session_channel.h"
#include "setup_check_hook.h"
#include "skirmish_roster.h"
#include "wargear_save.h"

namespace {
LobbyGear gear;
bool usable = false;
std::atomic<bool> shown{false};
// The unit of the hero whose gear screen follows the "Ready" now being handled; "" for none.
std::string pending;

// The hero record's index of a unit, or -1. The records are there only while the data is active.
int find_hero_record(const std::string& unit) {
  const std::vector<std::uintptr_t> records = read_hero_records();
  for (int at = 0; at < static_cast<int>(records.size()); ++at) {
    if (blueprint_path(*reinterpret_cast<const std::uintptr_t*>(records[at])) == unit) return at;
  }
  return -1;
}

// An own pick becomes the matched Last Stand hero's entry (R6, R15); anything else is left alone (R19, R28).
int choose_entry(const PickerPickRecord& pick) {
  pending = {};
  write_log("lobby gear: Ready on army %d entry %d slot %d", pick.army, pick.entry, pick.slot);
  const std::vector<LobbySlotRecord> slots = read_lobby_slots();
  if (!is_own_slot(slots, local_online_id(), pick.slot)) {
    const bool known = pick.slot >= 0 && pick.slot < static_cast<int>(slots.size());
    write_log("lobby gear: not the own slot, left alone (slot %d of %d, this computer %llx, slot %llx)", pick.slot,
              static_cast<int>(slots.size()), static_cast<unsigned long long>(local_online_id()),
              static_cast<unsigned long long>(known ? slots[pick.slot].online_id : 0));
    return pick.entry;
  }
  if (!is_last_stand_data_loaded()) {
    write_log("lobby gear: the game has not loaded the Last Stand data yet, pick left alone");
    return pick.entry;
  }
  const std::vector<std::string> army = read_army_heroes(pick.army);
  const std::vector<std::string> heroes = read_parsed_hero_units();
  const bool listed = pick.entry >= 0 && pick.entry < static_cast<int>(army.size());
  const std::string picked = listed ? army[pick.entry] : std::string();
  const HeroMap& map = hero_map_beside_game();
  const SlotPickRecord match = match_slot_pick(army, pick.entry, heroes, map);
  if (match.hero < 0) {
    write_log("lobby gear: no Last Stand hero for %s, pick left alone", picked.c_str());
    return pick.entry;
  }
  pending = heroes[match.hero];
  // An untouched "Ready" hands the added hero itself back; the button before it stays remembered.
  if (match.entry != pick.entry) remember_picked_button(pick.entry);
  write_log("lobby gear: %s picked, selecting %s as entry %d (%s)", picked.c_str(), pending.c_str(), match.entry,
            find_mapped_hero(map, picked, heroes) >= 0 ? "hero map" : "itself a Last Stand hero");
  return match.entry;
}

// "Select Hero" shows the matched Last Stand hero in its gear instead of the skirmish hero's model (R43-R46).
bool show_picked_model(void* view, int army, int entry) {
  std::vector<std::string> record_units;
  for (const std::uintptr_t record : read_hero_records()) {
    record_units.push_back(blueprint_path(*reinterpret_cast<const std::uintptr_t*>(record)));
  }
  if (record_units.empty()) return false;
  const std::vector<std::string> units = read_army_heroes(army);
  const std::string picked = entry < static_cast<int>(units.size()) ? units[entry] : std::string();
  const bool own = is_own_slot(read_lobby_slots(), local_online_id(), picker_slot());
  const int record =
      match_picker_record(units, entry, read_parsed_hero_units(), record_units, own, hero_map_beside_game());
  if (record < 0) return false;
  const bool loaded = load_gear_model(view, record);
  write_log("hero model: %s for %s %s", record_units[record].c_str(), picked.c_str(),
            loaded ? "shown with its gear" : "did not load");
  return loaded;
}

// Opening the picker would put its highlighted hero in the slot; an added hero of the own slot stays (R32).
int choose_entry_on_open(const PickerPickRecord& preselected) {
  const std::vector<LobbySlotRecord> slots = read_lobby_slots();
  if (!is_own_slot(slots, local_online_id(), preselected.slot)) return preselected.entry;
  const int army_size = static_cast<int>(read_army_heroes(preselected.army).size());
  const int sent = entry_sent_on_open(preselected.entry, slots[preselected.slot].hero_entry, army_size);
  if (sent != preselected.entry) write_log("lobby gear: 'Select Hero' opened, slot keeps entry %d", sent);
  return sent;
}

// Before the game takes the "Ready" (R47): the gear screen comes over the picker, which keeps the pick until a button
// of the gear screen decides. False: nothing to show, the "Ready" runs at once.
bool open_gear() {
  if (pending.empty()) return false;
  const int record = activate_last_stand_data() ? find_hero_record(pending) : -1;
  const bool succeeded = record >= 0 && show_gear_screen(record);
  gear.opened(succeeded);
  shown = gear.is_shown();
  if (succeeded) {
    write_log("lobby gear: showing %s", pending.c_str());
  } else {
    write_log("lobby gear: %s for %s", record < 0 ? "no Last Stand record" : "the game's gear screen is not there",
              pending.c_str());
  }
  pending.clear();
  return succeeded;
}

// The gear screen's own button was used (R48, R49): "Ready" has given the pick to the lobby; after "Back" the picker
// shows again with the hero it had.
void on_gear_button(GearButton button) {
  const HeldOutcome outcome = press_held_accept(button);
  write_log("lobby gear: gear screen %s, %s", button == GearButton::Ready ? "Ready" : "Back",
            outcome == HeldOutcome::RunAccept ? "the pick goes to the lobby"
            : outcome == HeldOutcome::DropAccept ? "the pick is dropped" : "nothing was held");
  if (outcome == HeldOutcome::DropAccept) show_picker_again();
}
}  // namespace

const char* prepare_lobby_gear() {
  const char* refusal = check_gear_screen_code();
  // Without the rebuild a shown gear screen would leave "Select Hero" crashing, so nothing is shown at all.
  if (!refusal) refusal = install_picker_view_hook();
  // Without it the lobby cannot be started after the gear screen.
  if (!refusal) refusal = install_setup_check_hook();
  // Without it the lobby names the own slot from the Last Stand list while the data is active.
  if (!refusal) refusal = install_lobby_list_hook();
  if (!refusal) refusal = install_picker_open_hook(&choose_entry_on_open);
  if (!refusal) refusal = install_gear_buttons_hook(&on_gear_button);
  if (!refusal) refusal = install_picker_accept_hook(&choose_entry, &open_gear);
  usable = !refusal;
  // The picker's model is extra: without it the gear screen still works, and the game shows its own model.
  const char* model_refusal = refusal ? nullptr : check_gear_model_code();
  if (!refusal && !model_refusal) model_refusal = install_picker_model_hook(&show_picked_model);
  if (model_refusal) write_log("hero model: off, %s", model_refusal);
  return refusal;
}

void run_lobby_gear(bool lobby_open) {
  if (!usable) return;
  const GearStep step = gear.tick(lobby_open, gear.is_shown() && is_gear_screen_visible());
  if (saves_wargear(step)) save_wargear();  // spec loadout/wargear-save R1
  switch (step) {
    case GearStep::Dismiss:
      hide_gear_screen();
      lose_held_accept();  // R50
      write_log("lobby gear: lobby gone, screen taken down");
      break;
    case GearStep::Closed:
      write_log("lobby gear: closed, sending the heroes again");
      if (is_accept_held()) on_gear_button(GearButton::Back);  // closed without either button: nothing was accepted
      resend_own_heroes();
      break;
    case GearStep::Release:
      release_last_stand_data();
      break;
    default:
      break;
  }
  shown = gear.is_shown();
}

bool is_lobby_gear_shown() { return shown; }
