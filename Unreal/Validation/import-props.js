'use strict'
const fs = require('node:fs')
const path = require('node:path')
const { Library } = require('./library')

const context = { world: 'local', player: 'local' }
const recipes = ['village.water.v1', 'village.canopy.v1', 'village.gate.v1']
const token = value => typeof value === 'string' && /^[a-z0-9][a-z0-9_-]{0,63}$/.test(value)

function fields(value, keys) {
  if (!value || typeof value !== 'object' || Array.isArray(value) ||
      Object.keys(value).length !== keys.length || !keys.every(key => Object.hasOwn(value, key)))
    throw Error('Unexpected catalog fields')
}

function part(row) {
  if (!Array.isArray(row) || row.length !== 8 ||
      !['cube', 'cylinder', 'sphere'].includes(row[0]) ||
      typeof row[7] !== 'string' || !/^[0-9a-f]{6}$/.test(row[7]))
    throw Error('Invalid mesh or color')
  for (let axis = 1; axis <= 3; axis++) {
    const center = row[axis], size = row[axis + 3]
    if (!Number.isInteger(center) || !Number.isInteger(size) ||
        size < 1 || 2 * Math.abs(center) + size > 100)
      throw Error('Part outside prop bounds')
  }
  return [...row.slice(0, 7), parseInt(row[7], 16)].join(' ')
}

function compile(catalog) {
  fields(catalog, ['version', 'assets'])
  const { version, assets } = catalog
  if (version !== 1 || !Array.isArray(assets) || !assets.length || assets.length > recipes.length)
    throw Error('Invalid catalog version or size')
  const library = new Library()
  const ids = new Set()
  for (const asset of assets) {
    fields(asset, ['recipe', 'id', 'scope', 'source', 'license', 'parts'])
    if (asset.scope !== 'global' || !recipes.includes(asset.recipe) ||
        !token(asset.id) || !token(asset.source) || ids.has(asset.id))
      throw Error('Invalid or duplicate prop identity')
    if (!Array.isArray(asset.parts) || !asset.parts.length || asset.parts.length > 8)
      throw Error('Invalid part count')
    const parts = asset.parts.map(part)
    library.register(context, { ...asset, parts, validated: true })
    ids.add(asset.id)
  }
  const lines = ['village-props-v1 ' + assets.length]
  for (const recipe of recipes) {
    const { asset } = library.request(context, recipe, 'global')
    if (asset) lines.push([recipe, asset.id, asset.source, asset.license, asset.parts.length].join(' '),
                          ...asset.parts)
  }
  return lines.join('\n') + '\n'
}

function readCatalog(source) {
  const info = fs.statSync(source)
  if (!info.isFile() || info.size > 65536)
    throw Error('Expected a local JSON file up to 64 KiB')
  return compile(JSON.parse(fs.readFileSync(source, 'utf8')))
}

function install(source, directory) {
  const data = readCatalog(source)
  fs.mkdirSync(directory, { recursive: true })
  const target = path.join(directory, 'VillageProps-v1.txt')
  const temp = fs.mkdtempSync(path.join(directory, '.props-'))
  try {
    const staged = path.join(temp, 'catalog')
    fs.writeFileSync(staged, data, { flag: 'wx' })
    fs.renameSync(staged, target)
  } finally {
    fs.rmSync(temp, { recursive: true, force: true })
  }
  return target
}

if (require.main === module) {
  const source = process.argv[2] || path.join(__dirname, 'village-props.json')
  try {
    if (process.argv[3] === '--stdout') process.stdout.write(readCatalog(source))
    else console.log('Installed', install(source, path.join(__dirname, '..', 'Saved')))
  } catch (error) {
    console.error(error.message)
    process.exitCode = 1
  }
}
module.exports = { compile, install }
