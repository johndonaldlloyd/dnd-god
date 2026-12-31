const test = require('node:test')
const assert = require('node:assert/strict')
const fs = require('node:fs')
const os = require('node:os')
const path = require('node:path')
const { compile, install } = require('./import-props')
const sample = require('./village-props.json')

test('global prop catalog compiles in recipe order with optional slots', () => {
  const data = compile(sample)
  assert.equal(data, compile({ version: 1, assets: [...sample.assets].reverse() }))
  assert.match(data, /^village-props-v1 2\nvillage.water.v1 /)
  assert.ok(!data.includes('gate'))
  const gate = { ...sample.assets[0], recipe: 'village.gate.v1', id: 'gate' }
  assert.match(compile({ version: 1, assets: [gate] }), /village.gate.v1 gate /)
})

test('untrusted recipes cannot supply validation, scope, paths or gameplay fields', () => {
  const [water, canopy] = sample.assets
  const reject = (...assets) => assert.throws(() => compile({ version: 1, assets }))
  assert.throws(() => compile({ ...sample, version: 2 }))
  reject()
  reject(water, { ...canopy, id: water.id })
  reject(water, { ...canopy, recipe: water.recipe })
  for (const change of [{ scope: 'player' }, { scope: 'world' }, { license: 'restricted' },
    { recipe: 'village.water.v2' }, { id: '../outside' }, { source: 'a b' }, { validated: true },
    { collision: false }, { parts: [] }, { parts: Array(9).fill(water.parts[0]) }])
    reject({ ...water, ...change })
  for (const [index, value] of [[0, '/Game/Unknown'], [1, 6], [2, 1.2], [4, 0], [6, 110], [7, 'abcdef00']]) {
    const row = [...water.parts[0]]
    row[index] = value
    reject({ ...water, parts: [row] })
  }
})

test('failed local imports preserve the installed catalog and unrelated files', t => {
  const dir = fs.mkdtempSync(path.join(os.tmpdir(), 'village-props-'))
  t.after(() => fs.rmSync(dir, { recursive: true, force: true }))
  const input = path.join(dir, 'fixture.json')
  const other = path.join(dir, 'other.txt')
  fs.writeFileSync(other, 'untouched')
  fs.writeFileSync(input, JSON.stringify(sample))
  const target = install(input, dir)
  assert.equal(install(input, dir), target)
  for (const bad of ['{', '{}', ' '.repeat(65537)]) {
    fs.writeFileSync(input, bad)
    assert.throws(() => install(input, dir))
    assert.equal(fs.readFileSync(target, 'utf8'), compile(sample))
  }
  assert.equal(fs.readFileSync(other, 'utf8'), 'untouched')
  assert.equal(fs.readdirSync(dir).length, 3)
})
