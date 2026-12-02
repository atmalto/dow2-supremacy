// Writes the shared mode script, or a map's script that imports it (spec specs/mode/auto-start R1, R4). Waits: none.
// Usage: node build_map_scar.js --mode <game folder>  writes the shared script; run again after a rule change.
//        node build_map_scar.js <out <map>.scar>      writes a map's one-line script.
//        node build_map_scar.js --list                prints the files the mode needs, in load order.
const fs = require('fs');
const path = require('path');

const CONFIG = ['supremacy', 'tuning', 'events', 'catalog'].map((name) => `config/${name}.scar`);
const MODE = [
  'core/settings', 'core/content_check', 'core/features', 'core/sides', 'core/spawn',
  // The features start in this order.
  'victory/vp_rules', 'victory/vp_match',
  'ai_boost/ai_boost',
  'tech/tech_rules', 'tech/tech_match',
  'momentum/momentum_rules', 'momentum/momentum_match',
  'waves/waves_rules', 'waves/waves_match',
  'events/triggers', 'events/lock', 'events/actions', 'events/events_match',
  'core/announce', 'core/scoreboard', 'core/hud_feed',
].map((name) => `scar/mode/${name}.scar`);

const LIBRARIES = [...CONFIG, 'scar/loadout/hero_loadout.scar', ...MODE];
const MODE_STEP = 'scar/mode/core/start_now.scar';
const ENTRY = 'scar/mode/core/auto_start.scar';

// The game's import() looks under Data\Simulation\Scar.
const SHARED_NAME = 'Supremacy/supremacy_mode.scar';
const SHARED_PATH = `GameAssets/Data/Simulation/Scar/${SHARED_NAME}`;

function read_mode_parts(root) {
  const read = (file) => fs.readFileSync(path.join(root, file), 'utf8');
  return {
    libraries: LIBRARIES.map((file) => ({ name: path.basename(file), code: read(file) })),
    mode_step: read(MODE_STEP),
    entry: read(ENTRY),
  };
}

function build_mode_scar({ libraries, mode_step, entry }) {
  const blocks = libraries.map(({ name, code }) => `do -- ${name}\n${code.trimEnd()}\nend`);
  return ['import("ScarUtil.scar")', ...blocks, `function SupBoot_Mode()\n${mode_step.trimEnd()}\nend`, entry].join('\n\n');
}

function build_map_stub() {
  return `import("${SHARED_NAME}")\n`;
}

function write_mode_scar(root, game) {
  const out = path.join(game, SHARED_PATH);
  fs.mkdirSync(path.dirname(out), { recursive: true });
  fs.writeFileSync(out, build_mode_scar(read_mode_parts(root)));
}

module.exports = { build_mode_scar, build_map_stub, read_mode_parts, CONFIG, MODE, MODE_STEP };

if (require.main === module) {
  const [first, game] = process.argv.slice(2);
  if (first === '--list') {
    console.log([...CONFIG, ...MODE, MODE_STEP].join('\n'));
  } else if (first === '--mode' && game) {
    write_mode_scar(path.join(__dirname, '..', '..'), game);
  } else if (first && !first.startsWith('--')) {
    fs.writeFileSync(first, build_map_stub());
  } else {
    console.error('usage: build_map_scar.js --mode <game folder> | <map>.scar | --list');
    process.exitCode = 1;
  }
}
