const test = require('node:test');
const assert = require('node:assert/strict');
const {validate} = require('./roster');
const fixture = require('./roster.json');
test('catalog and affected characters', () => {
  assert.equal(validate(fixture).length, 2);
  assert.deepEqual(validate(fixture, new Set(['march'])), ['dwarf-warden']);
});
test('reject invalid configurations', () => {
  for (const [field, value] of [['armor','missing'],['armor','stride'],['animation','march'],['id','dwarf-warden']]) {
    const copy = structuredClone(fixture);
    copy.characters[0][field] = value;
    assert.throws(() => validate(copy), /invalid|duplicate|incompatible/);
  }
});
test('100000 synthetic characters sharing two rigs', () => {
  const characters = Array.from({length:100000}, (_,i) => ({...fixture.characters[i%2], id:String(i)}));
  assert.equal(validate({...fixture,characters}, new Set(['longcoat'])).length, 50000);
});
