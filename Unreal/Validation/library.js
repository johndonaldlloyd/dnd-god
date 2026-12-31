// One local service owns this index. Callers supply trusted world and player IDs.
// Recipes include rig, style and revision. Never use private prompts as global keys.
const token = value => typeof value === 'string' && /^[a-z0-9._-]{1,100}$/.test(value)
class Library {
  #entries = new Map()
  #pending = new Map()
  #key(context, scope, recipe) {
    if (!token(recipe) || !token(context.world) || !token(context.player))
      throw Error('Invalid asset identity')
    const owner = {global:'*',world:context.world,player:context.player}
    if (!Object.hasOwn(owner,scope)) throw Error('Invalid scope')
    return [scope,owner[scope],recipe].join(':')
  }
  register(context, asset) {
    const key = this.#key(context,asset.scope,asset.recipe)
    if (!token(asset.id) || !asset.source || !asset.license || asset.validated !== true)
      throw Error('Unverified asset')
    if (asset.scope==='global' && !['CC0','original-cleared'].includes(asset.license))
      throw Error('Not cleared for shared catalog')
    if (this.#entries.has(key)) throw Error('Revision already registered')
    this.#entries.set(key,Object.freeze({...asset}))
    this.#pending.delete(key)
  }
  request(context, recipe, scope='player') {
    const key=this.#key(context,scope,recipe)
    const asset=this.#entries.get(key)
    if (asset) return {state:'reuse',asset}
    const state=this.#pending.has(key) ? 'waiting' : 'requested'
    this.#pending.set(key,true)
    return {state,key}
  }
  release(context,recipe,scope='player') {
    return this.#pending.delete(this.#key(context,scope,recipe))
  }
}
module.exports={Library}
