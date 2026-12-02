// spec loadout/seat-dll R1: the built proxy exports every name the system's 32-bit version.dll does.
// Needs a build (tools/dll/build_dll.ps1).
const test = require('node:test');
const assert = require('node:assert');
const fs = require('fs');
const path = require('path');

function read_export_names(file) {
  const pe = fs.readFileSync(file);
  const header = pe.readUInt32LE(0x3c);
  const sections = pe.readUInt16LE(header + 6);
  const optional = header + 24;
  const first_section = optional + pe.readUInt16LE(header + 20);
  const offset_of = (address) => {
    for (let i = 0; i < sections; i++) {
      const at = first_section + 40 * i;
      const start = pe.readUInt32LE(at + 12);
      if (address >= start && address < start + pe.readUInt32LE(at + 16)) {
        return pe.readUInt32LE(at + 20) + address - start;
      }
    }
    throw new Error(`address ${address} is in no section`);
  };
  const table = offset_of(pe.readUInt32LE(optional + 96));
  const names = offset_of(pe.readUInt32LE(table + 32));
  return Array.from({ length: pe.readUInt32LE(table + 24) }, (_, i) => {
    const at = offset_of(pe.readUInt32LE(names + 4 * i));
    return pe.toString('ascii', at, pe.indexOf(0, at));
  }).sort();
}

test('test_r1_proxy_exports_every_system_export', () => {
  const built = path.join(__dirname, '../../../../build/dll/version.dll');
  const system = path.join(process.env.SystemRoot, 'SysWOW64', 'version.dll');
  const ours = read_export_names(built);
  const missing = read_export_names(system).filter((name) => !ours.includes(name));
  assert.deepStrictEqual(missing, []);
});
