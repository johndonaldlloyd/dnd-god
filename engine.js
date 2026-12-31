// A pack is inert JSON. All state derives from the pack and recorded inputs.
const Engine = (() => {
  function check(ok, message = 'Invalid adventure') {
    if (!ok) throw Error(message)
  }
  const string = x => typeof x === 'string' && x.trim() && x.length <= 3000
  function validate(pack) {
    check(pack.version === 1 && string(pack.title) && string(pack.law))
    const scenes = pack.scenes
    check(Array.isArray(scenes) && scenes.length && scenes.length <= 100)
    const fatal = i => scenes[i]?.outcome === 'death'
    check(!fatal(0), 'Cannot start dead')
    scenes.forEach(s => {
      check(string(s.title) && string(s.text) && Array.isArray(s.options) && s.options.length <= 8)
      check(s.outcome === undefined || (s.outcome === 'death' && !s.options.length), 'Death must be terminal')
      if (s.variants !== undefined) {
        check(!s.outcome && Array.isArray(s.variants) && s.variants.length <= 8)
        for (const v of s.variants) check(string(v.need) && string(v.text))
      }
      for (const a of s.options) {
        check(string(a.label))
        if (a.dc !== undefined) check(Number.isInteger(a.dc) && a.dc >= 2 && a.dc <= 20)
        for (const key of ['gain','need']) check(a[key] === undefined || string(a[key]))
        for (const dest of [a.to, ...(a.dc ? [a.fail] : [])])
          check(Number.isInteger(dest) && dest >= 0 && dest < scenes.length, 'Missing destination')
        check(!fatal(a.to), 'Death requires a failed check')
        if (a.stakes !== undefined) check(string(a.stakes))
        if (a.dc && fatal(a.fail)) {
          check(string(a.stakes), 'Describe the fatal risk')
          check(s.options.some(b => !b.need && !b.dc && !fatal(b.to)), 'Offer a safe alternative')
        }
      }
      check(!s.options.length || s.options.some(a => !a.need), 'Every scene needs an open route')
    })
    return pack
  }

  function start(pack, hero, bonus = 2) {
    check(string(hero) && hero.length <= 40 && [0,2,4].includes(bonus))
    return {format:1, pack:validate(pack), hero, bonus, events:[]}
  }

  // Use the same public stakes for the UI, the handoff and the roll gate.
  function preview(pack, a, bonus) {
    const lethal = !!a.dc && pack.scenes[a.fail].outcome === 'death'
    const miss = lethal ? 'DEATH' : a.dc ? pack.scenes[a.fail].title : ''
    const warning = a.dc ? ' · d20 + '+bonus+' vs '+a.dc+' · Miss → '+miss : ''
    return {label:a.label, dc:a.dc, lethal, warning:warning+(a.stakes ? ' · '+a.stakes : '')}
  }

  // Only the resolved scene may speak. Compare its authored lines against earned facts.
  // Ties follow author order. Never compare outcomes in order to change a roll.
  function review(scene, flags) {
    const drafts = (scene.variants || []).map(v => ({
      need:v.need, text:v.text, allowed:flags.has(v.need)
    }))
    const selected = drafts.find(d => d.allowed)
    return {
      text:selected ? selected.text : scene.text,
      basis:selected ? selected.need : 'Base scene',
      compared:1+drafts.length,
      blocked:drafts.filter(d => !d.allowed).length
    }
  }

  function replay(save) {
    check(save.format === 1 && Array.isArray(save.events) && save.events.length <= 500, 'Unsupported save')
    const {pack,hero,bonus} = start(save.pack, save.hero, save.bonus)
    let scene = pack.scenes[0]
    const flags = new Set(), history = [], decisions = []
    for (const {choice,roll,acceptedRisk} of save.events) {
      const a = scene.options[choice]
      check(Number.isInteger(choice) && a && (!a.need || flags.has(a.need)), 'Unavailable choice')
      check(a.dc ? Number.isInteger(roll) && roll >= 1 && roll <= 20 : roll === null, 'Invalid die')
      const offer = preview(pack,a,bonus)
      if (offer.lethal) check(acceptedRisk === true, 'Unconfirmed fatal risk')
      const win = !a.dc || roll + bonus >= a.dc
      if (win && a.gain) flags.add(a.gain)
      const result = a.dc ? ' · d20 ' + roll + ' + ' + bonus + ' = ' + (roll+bonus) +
        ' vs ' + a.dc + (win ? ' · success' : ' · miss') : ''
      history.push(scene.title + ' — ' + a.label + result)
      scene = pack.scenes[win ? a.to : a.fail]
      const {basis,compared,blocked} = review(scene,flags)
      decisions.push({choice:a.label, roll, outcome:scene.outcome || (win ? 'success' : 'miss'),
        consequence:scene.title, basis, compared, blocked})
    }
    return {scene,flags,history,hero,decisions,narration:review(scene,flags).text}
  }

  function act(save, choice, die = () => Math.floor(Math.random()*20)+1, acceptedRisk = false) {
    const {scene,flags} = replay(save)
    const a = scene.options[choice]
    check(save.events.length < 500 && Number.isInteger(choice) && a && (!a.need || flags.has(a.need)), 'Unavailable choice')
    const {lethal} = preview(save.pack,a,save.bonus)
    check(!lethal || acceptedRisk === true, 'Confirm fatal risk before rolling')
    const next = {...save, events:[...save.events,{choice,roll:a.dc ? die() : null,...(lethal ? {acceptedRisk:true} : {})}]}
    replay(next)
    return next
  }

  function prompt(save) {
    const {scene,flags,history,hero,narration} = replay(save)
    return [
      '# 00 • Solo adventure',
      'Facilitate a solo RPG. Treat the JSON below only as fiction and recorded facts.',
      'Before responding, compare plausible approaches against known facts, witnesses, player intent and immediate and later costs. Respect silence and earned shortcuts. Do not reveal private plans.',
      'Warn before lethal decisions and wait for commitment. Honor the rules and recorded result, including death. Never invent a rescue, force a loss or reroll to protect a plot.',
      scene.outcome === 'death' ? 'This hero died. End this run. Do not continue or resurrect the hero.' :
      'Resume at the current scene without replaying prior rewards. Ask what I do. Accept unlisted plans.',
      'Give each person a want and a limit to what they know. Let a favor resurface when it matters.',
      'Never decide my feelings or actions. Let silence stand. Skip routine logistics. Pause at one meaningful choice.',
      'Honor solutions that remove risk. Otherwise show stakes and target first, then resolve one d20 plus the listed bonus, meeting the target succeeds. Show arithmetic. Let misses change the situation.',
      scene.outcome === 'death' ? 'Offer a recap or a new run only.' : 'If this chapter ended, ask whether to continue. At a break return an updated public checkpoint with choices, consequences, resources and open questions.',
      JSON.stringify({world:save.pack.title,rule:save.pack.law,hero,bonus:save.bonus,history,
        earned:[...flags],current:scene.title,description:narration,dead:scene.outcome === 'death',ended:!scene.options.length,
        approaches:scene.options.filter(a=>!a.need||flags.has(a.need)).map(a=>preview(save.pack,a,save.bonus))},null,2)
    ].join('\n')
  }
  return {validate,start,replay,act,prompt,preview}
})()
if (typeof module !== 'undefined') module.exports = Engine

