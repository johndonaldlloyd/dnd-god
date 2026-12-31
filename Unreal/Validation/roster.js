'use strict';
const slots = ['body', 'armor', 'animation'];
function index(rows) {
  const byId = new Map();
  if (!Array.isArray(rows) || !rows.length) throw Error('Empty catalog');
  for (const row of rows) {
    if (typeof row.id !== 'string' || !row.id.trim() || byId.has(row.id))
      throw Error('Invalid or duplicate ID: ' + row.id);
    byId.set(row.id, row);
  }
  return byId;
}
function validate({parts, characters}, changed) {
  const catalog = index(parts);
  const roster = index(characters);
  const affected = [];
  for (const part of parts) {
    if (!slots.includes(part.slot) || typeof part.rig !== 'string' || !part.rig.trim())
      throw Error('Invalid part: ' + part.id);
  }
  for (const actor of roster.values()) {
    const rigs = new Set();
    for (const slot of slots) {
      const part = catalog.get(actor[slot]);
      if (part?.slot !== slot) throw Error(actor.id + ' invalid ' + slot);
      rigs.add(part.rig);
    }
    if (rigs.size !== 1) throw Error(actor.id + ' incompatible rig');
    if (!changed || changed.has(actor.id) || slots.some(s => changed.has(actor[s])))
      affected.push(actor.id);
  }
  return affected;
}
module.exports = {validate};
