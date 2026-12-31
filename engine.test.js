const test = require('node:test')
const assert = require('node:assert/strict')
const E = require('./engine')
const pack = require('./story')
const fresh = E.start(pack,'Kit')
test('a tie succeeds and reload never rerolls',()=>{
  const next = E.act(fresh,1,()=>11)
  assert.equal(E.replay(next).scene,pack.scenes[2])
  assert.deepEqual(E.replay(JSON.parse(JSON.stringify(next))),E.replay(next))
  assert.equal(fresh.events.length,0)
})
test('miss changes the crossing',()=>{
  assert.equal(E.replay(E.act(fresh,1,()=>10)).scene,pack.scenes[3])
})
test('no die on a quiet win or unearned shortcut',()=>{
  const s = E.act(E.act(fresh,0,()=>assert.fail()),0)
  assert.throws(()=>E.act(s,0))
  assert.equal(E.replay(E.act(s,2)).scene,pack.scenes[9])
})
test('earned callback survives a save',()=>{
  const s = E.act(E.act(fresh,2),0)
  assert.deepEqual(E.replay(E.act(JSON.parse(JSON.stringify(s)),0)).scene,pack.scenes[7])
})
test('prompt omits unrevealed paths',()=>{
  assert.doesNotMatch(E.prompt(fresh),/Soup first|boathouse|invitation home/)
})
test('reject corrupted input',()=>{
  for (const roll of [0,21,null,1.2]) assert.throws(()=>E.act(fresh,1,()=>roll))
  assert.throws(()=>E.validate({...pack,scenes:pack.scenes.slice(0,2)}))
  assert.throws(()=>E.replay({...fresh,format:2}))
})
test('all routes in the sample finish and all scenes are reachable',()=>{
  const seen = new Set()
  function visit(s) {
    assert.ok(s.events.length < 8)
    const {scene,flags} = E.replay(s)
    seen.add(scene)
    scene.options.forEach((a,i)=>{
      if (a.need && !flags.has(a.need)) return
      visit(E.act(s,i,()=>20))
      if (a.dc) visit(E.act(s,i,()=>1))
    })
  }
  visit(fresh)
  assert.equal(seen.size,pack.scenes.length)
})
