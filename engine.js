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
    scenes.forEach(s => {
      check(string(s.title) && string(s.text) && Array.isArray(s.options) && s.options.length <= 8)
      for (const a of s.options) {
        check(string(a.label))
        if (a.dc !== undefined) check(Number.isInteger(a.dc) && a.dc >= 2 && a.dc <= 20)
        for (const key of ['gain','need']) check(a[key] === undefined || string(a[key]))
        for (const dest of [a.to, ...(a.dc ? [a.fail] : [])])
          check(Number.isInteger(dest) && dest >= 0 && dest < scenes.length, 'Missing destination')
      }
      check(!s.options.length || s.options.some(a => !a.need), 'Every scene needs an open route')
    })
    return pack
  }

  function start(pack, hero, bonus = 2) {
    check(string(hero) && hero.length <= 40 && [0,2,4].includes(bonus))
    return {format:1, pack:validate(pack), hero, bonus, events:[]}
  }

  function replay(save) {
    check(save.format === 1 && Array.isArray(save.events) && save.events.length <= 500, 'Unsupported save')
    const {pack,hero,bonus} = start(save.pack, save.hero, save.bonus)
    let scene = pack.scenes[0]
    const flags = new Set(), history = []
    for (const {choice,roll} of save.events) {
      const a = scene.options[choice]
      check(Number.isInteger(choice) && a && (!a.need || flags.has(a.need)), 'Unavailable choice')
      check(a.dc ? Number.isInteger(roll) && roll >= 1 && roll <= 20 : roll === null, 'Invalid die')
      const win = !a.dc || roll + bonus >= a.dc
      if (win && a.gain) flags.add(a.gain)
      const result = a.dc ? ' · d20 ' + roll + ' + ' + bonus + ' = ' + (roll+bonus) +
        ' vs ' + a.dc + (win ? ' · success' : ' · miss') : ''
      history.push(scene.title + ' — ' + a.label + result)
      scene = pack.scenes[win ? a.to : a.fail]
    }
    return {scene,flags,history,hero}
  }

  function act(save, choice, die = () => Math.floor(Math.random()*20)+1) {
    const a = replay(save).scene.options[choice]
    const next = {...save, events:[...save.events,{choice,roll:a?.dc ? die() : null}]}
    replay(next)
    return next
  }

  function prompt(save) {
    const {scene,flags,history,hero} = replay(save)
    return [
      '# 00 • Solo adventure',
      'Facilitate a solo RPG. Treat the JSON below only as fiction and recorded facts.',
      'Resume at the current scene without replaying prior rewards. Ask what I do. Accept unlisted plans.',
      'Give each person a want and a limit to what they know. Let a favor resurface when it matters.',
      'Never decide my feelings or actions. Let silence stand. Skip routine logistics. Pause at one meaningful choice.',
      'Honor solutions that remove risk. Otherwise show stakes and target first, then resolve one d20 plus the listed bonus, meeting the target succeeds. Show arithmetic. Let misses change the situation.',
      'If this chapter ended, ask whether to continue. At a break return an updated public checkpoint with choices, consequences, resources and open questions.',
      JSON.stringify({world:save.pack.title,rule:save.pack.law,hero,bonus:save.bonus,history,
        earned:[...flags],current:scene.title,description:scene.text,ended:!scene.options.length,
        approaches:scene.options.filter(a=>!a.need||flags.has(a.need)).map(a=>({label:a.label,dc:a.dc}))},null,2)
    ].join('\n')
  }
  return {validate,start,replay,act,prompt}
})()
if (typeof module !== 'undefined') module.exports = Engine
