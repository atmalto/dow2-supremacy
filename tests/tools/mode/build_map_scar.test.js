// The script a map carries (spec specs/mode/auto-start).
const test = require('node:test');
const assert = require('node:assert');
const fs = require('fs');
const path = require('path');
const os = require('os');
const { execFileSync } = require('child_process');
const { build_mode_scar, build_map_stub, read_mode_parts, MODE, MODE_STEP } = require('../../../tools/mode/build_map_scar');

const ROOT = path.join(__dirname, '..', '..', '..');
const BUILDER = path.join(ROOT, 'tools', 'mode', 'build_map_scar.js');
const parts = { libraries: [{ name: 'a.scar', code: 'local x = 1' }, { name: 'b.scar', code: 'local x = 2' }],
  mode_step: 'print("go")', entry: 'SupBoot_Queue()' };

test('test_r1_each_part_has_its_own_block_in_order_and_the_entry_comes_last', () => {
  const text = build_mode_scar(parts);
  const order = ['import("ScarUtil.scar")', 'do -- a.scar\nlocal x = 1\nend', 'do -- b.scar\nlocal x = 2\nend',
    'function SupBoot_Mode()\nprint("go")\nend', 'SupBoot_Queue()'].map((piece) => text.indexOf(piece));
  assert.deepStrictEqual(order.filter((at) => at < 0), []);
  assert.deepStrictEqual(order, [...order].sort((a, b) => a - b));
});

test('test_r1_the_real_parts_are_the_settings_the_loadout_and_the_mode', () => {
  const real = read_mode_parts(ROOT);
  assert.deepStrictEqual(real.libraries.map((part) => part.name), ['supremacy.scar', 'tuning.scar', 'events.scar',
    'catalog.scar', 'hero_loadout.scar', 'settings.scar', 'content_check.scar', 'features.scar', 'sides.scar',
    'spawn.scar', 'vp_rules.scar', 'vp_match.scar', 'ai_boost.scar', 'tech_rules.scar', 'tech_match.scar',
    'momentum_rules.scar', 'momentum_match.scar', 'waves_rules.scar', 'waves_match.scar', 'triggers.scar',
    'lock.scar', 'actions.scar', 'events_match.scar', 'announce.scar', 'scoreboard.scar', 'hud_feed.scar']);
  assert.strictEqual(real.mode_step,
    fs.readFileSync(path.join(ROOT, 'scar', 'mode', 'core', 'start_now.scar'), 'utf8'));
});

test('features_r5_every_mode_script_is_in_the_list', () => {
  const found = [];
  const walk = (dir) => fs.readdirSync(path.join(ROOT, dir), { withFileTypes: true }).forEach((entry) => {
    const at = `${dir}/${entry.name}`;
    if (entry.isDirectory()) walk(at);
    else found.push(at);
  });
  walk('scar/mode');
  const listed = [...MODE, MODE_STEP, 'scar/mode/core/auto_start.scar'];
  assert.deepStrictEqual(found.sort(), listed.sort());
});

test('test_r4_a_map_script_only_imports_the_shared_script', () => {
  assert.strictEqual(build_map_stub(), 'import("Supremacy/supremacy_mode.scar")\n');
});

test('test_r1_r4_r5_the_shared_script_goes_in_the_game_folder_and_maps_are_left_alone', () => {
  const game = fs.mkdtempSync(path.join(os.tmpdir(), 'game-'));
  const map = path.join(game, 'sup_x.scar');
  execFileSync('node', [BUILDER, map]);
  execFileSync('node', [BUILDER, '--mode', game]);
  const shared = path.join(game, 'GameAssets', 'Data', 'Simulation', 'Scar', 'Supremacy', 'supremacy_mode.scar');
  assert.strictEqual(fs.readFileSync(shared, 'utf8'), build_mode_scar(read_mode_parts(ROOT)));
  assert.strictEqual(fs.readFileSync(map, 'utf8'), build_map_stub());
});

test('test_r2_r3_the_mode_starts_at_the_first_tick_once', () => {
  const { entry } = read_mode_parts(ROOT);
  assert.match(entry, /Rule_Add\(SupBoot_Start\)/);
  assert.doesNotMatch(entry, /Rule_AddOneShot/);
  const mode_start = entry.slice(entry.indexOf('function SupBoot_Start()'), entry.indexOf('local function equip_spawned'));
  assert.match(mode_start, /Rule_RemoveMe\(\)/);
  assert.doesNotMatch(mode_start, /SupLoadout/);
  assert.match(entry, /equip_spawned\(\) > 0 then Rule_Add\(SupBoot_Equip\)/);
});
