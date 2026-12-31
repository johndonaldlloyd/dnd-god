const el = id => document.getElementById(id)
const put = (id, text) => { el(id).textContent = text }
const slot = 'stillwater.v1'
let run = Engine.start(Tide,'Rowan')
let blocked = false
try {
  const saved = localStorage.getItem(slot)
  if (saved) {
    const parsed = JSON.parse(saved)
    Engine.replay(parsed)
    run = parsed
  }
} catch {
  blocked = true
  put('status','Storage unavailable or unreadable. Autosave disabled. Use Save file.')
}

function commit(next) {
  Engine.replay(next)
  run = next
  if (!blocked) {
    try {
      localStorage.setItem(slot, JSON.stringify(run))
      put('status','Saved in this browser')
    } catch { put('status','Autosave failed. Use Save file.') }
  }
  render()
  el('heading').focus()
}

function render() {
  const {scene,history,flags,narration} = Engine.replay(run)
  put('meta',run.pack.title + '  /  ' + run.hero + '  /  ' +
    (scene.options.length ? 'Turn '+(history.length+1) : scene.outcome === 'death' ? 'Character died · Run ended' : 'Chapter complete'))
  put('heading',scene.title)
  put('law',run.pack.law)
  put('story',narration)
  el('choices').replaceChildren()
  if (history.length) {
    const last = document.createElement('p')
    last.textContent = history.at(-1)
    el('choices').append(last)
  }
  scene.options.forEach((a,i)=>{
    if (a.need && !flags.has(a.need)) return
    const button = document.createElement('button')
    const offer = Engine.preview(run.pack,a,run.bonus)
    button.textContent = offer.label + offer.warning
    button.onclick = () => {
      if (offer.lethal && !confirm(button.textContent+'\n\nRoll once and accept the outcome? Cancel to reconsider.')) return
      try { commit(Engine.act(run,i,undefined,offer.lethal)) } catch (e) { put('status',e.message) }
    }
    el('choices').append(button)
  })
  if (!scene.options.length) {
    const button = document.createElement('button')
    button.textContent = 'Replay or remix'
    button.onclick = () => el('studio').click()
    el('choices').append(button)
  }
  el('log').replaceChildren(...[...history,...Array.from(flags,x=>'Earned · '+x)].map(line=>{
    const li = document.createElement('li')
    li.textContent = line
    return li
  }))
}

function fill(pack) {
  el('title').value = pack.title
  el('rule').value = pack.law
  el('source').value = JSON.stringify(pack.scenes,null,2)
  put('error','')
}
el('studio').onclick = () => {
  fill(run.pack)
  el('hero').value = run.hero
  el('bonus').value = run.bonus
  el('editor').showModal()
}
el('close').onclick = () => el('editor').close()
el('beacon').onclick = () => fill(Beacon)
el('reset').onclick = () => fill(Tide)
el('blank').onclick = () => {
  fill({title:'The Orchard',law:'Each fruit holds one forgotten day.',scenes:[
    {title:'Harvest',text:'Your mother hands you the last pear.',options:[
      {label:'Split it with her.',to:1},{label:'Plant it.',to:2}]},
    {title:'The picnic',text:'You both remember the same song.',options:[]},
    {title:'Next summer',text:'A hundred days hang from the branches.',options:[]}
  ]})
  el('source').parentElement.open = true
}
const replaceOK = () => !run.events.length || confirm('Replace this run? Cancel to save a copy first.')
el('draft').onsubmit = e => {
  e.preventDefault()
  try {
    const pack = {version:1,title:el('title').value,law:el('rule').value,scenes:JSON.parse(el('source').value)}
    const next = Engine.start(pack,el('hero').value,Number(el('bonus').value))
    if (replaceOK()) { commit(next); el('editor').close() }
  } catch(e) { put('error',e.message) }
}
function download(name, text) {
  const a = document.createElement('a')
  a.href = URL.createObjectURL(new Blob([text],{type:'text/plain'}))
  a.download = name
  a.click()
  setTimeout(()=>URL.revokeObjectURL(a.href),5000)
}
el('save').onclick = () => download('journey.json',JSON.stringify(run))
el('share').onclick = () => download('00.md',Engine.prompt(run))
el('load').onclick = () => el('file').click()
el('file').onchange = async e => {
  const file = e.target.files[0]
  if (!file) return
  e.target.value = ''
  try {
    if (file.size > 5000000) throw Error()
    const next = JSON.parse(await file.text())
    Engine.replay(next)
    if (replaceOK()) commit(next)
  } catch { put('status','Cannot load this save. Check format and size (5 MB max).') }
}
render()

