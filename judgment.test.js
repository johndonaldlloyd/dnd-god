const test = require('node:test')
const assert = require('node:assert/strict')
const E = require('./engine')
const pack = require('./beacon')
const start = E.start(pack,'Ash')
const copy = x => JSON.parse(JSON.stringify(x))
test('reject hidden death, forced gamble and nonterminal death',()=>{
  for (const edit of [
    s=>delete s[0].options[0].stakes,
    s=>s[0].options.splice(1),
    s=>s[0].options[1].to=3,
    s=>s[3].options.push({label:'Undo',to:0})
  ]) {
    const p=copy(pack)
    edit(p.scenes)
    assert.throws(()=>E.validate(p))
  }
})
test('no dice until commitment, including unavailable choices',()=>{
  let calls=0
  const die=()=>++calls
  assert.throws(()=>E.act(start,0,die), /Confirm/)
  assert.throws(()=>E.act(start,99,die,true))
  assert.equal(calls,0)
  assert.match(E.prompt(start),/Miss → DEATH/)
  assert.doesNotMatch(E.prompt(start),/last tooth shears/)
})
test('all dice and difficulties honor the target, including death and ties',()=>{
  for(const bonus of [0,2,4]) for(let roll=1;roll<=20;roll++){
    let calls=0
    const s=E.act(E.start(pack,'Ash',bonus),0,()=>{calls++;return roll},true)
    const state=E.replay(copy(s))
    assert.equal(state.scene.outcome==='death',roll+bonus<14)
    assert.equal(calls,1)
    if(roll+bonus<14){
      assert.throws(()=>E.act(s,0))
      assert.match(E.prompt(s),/"dead": true/)
      assert.doesNotMatch(E.prompt(s),/Ask what I do/)
    }
    delete s.events[0].acceptedRisk
    assert.throws(()=>E.replay(s))
  }
})
test('same destination, different facts, immediate and later consequences',()=>{
  const quiet=E.act(E.act(start,1),0,()=>assert.fail())
  const climb=E.act(start,0,()=>12,true)
  assert.match(E.replay(quiet).narration,/shears/)
  assert.equal(E.replay(climb).decisions[0].blocked,1)
  assert.doesNotMatch(E.prompt(climb),/shears|Spent the last tooth/)
  assert.match(E.replay(E.act(copy(quiet),0)).narration,/handbell/)
  assert.match(E.replay(E.act(copy(climb),0)).narration,/oils/)
  assert.match(E.replay(E.act(start,2)).narration,/lost mail/)
})
test('same decision rule works in a second setting',()=>{
  const other={version:1,title:'The Trial',law:'Only witnesses testify.',scenes:[
    {title:'Court',text:'An empty chair.',options:[{label:'Call the porter',gain:'Witness present',to:1},{label:'Rest',to:1}]},
    {title:'Verdict',text:'The chair stays empty.',variants:[{need:'Witness present',text:'The porter testifies.'}],options:[]}]}
  const run=E.start(other,'Ash')
  assert.match(E.prompt(E.act(run,0)),/porter testifies/)
  assert.doesNotMatch(E.prompt(E.act(run,1)),/porter testifies/)
})
