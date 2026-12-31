const test=require('node:test')
const assert=require('node:assert/strict')
const {Library}=require('./library')
const a={world:'north',player:'a'}, b={world:'south',player:'b'}
const barrel={recipe:'oak.barrel.v1',scope:'global',id:'barrel-01',validated:true,
  source:'synthetic-test-fixture',license:'original-cleared'}
test('one shared prop request across 1000 worlds, then exact reuse',()=>{
  const l=new Library()
  for(let i=0;i<1000;i++)
    assert.equal(l.request({...a,world:String(i)},barrel.recipe,'global').state,i?'waiting':'requested')
  l.register(a,barrel)
  assert.equal(l.request(b,barrel.recipe,'global').asset.id,barrel.id)
  assert.throws(()=>l.register(a,barrel))
  assert.equal(l.request(b,'oak.barrel.v2','global').state,'requested')
})
test('distinct player and world identities remain separate',()=>{
  const l=new Library()
  for(const scope of ['player','world']){
    l.register(a,{...barrel,scope})
    assert.equal(l.request(b,barrel.recipe,scope).state,'requested')
    assert.equal(l.request(a,barrel.recipe,scope).state,'reuse')
  }
  assert.equal(l.request({...b,world:a.world},barrel.recipe).state,'waiting')
  assert.equal(l.request({...b,world:a.world},barrel.recipe,'world').state,'reuse')
})
test('reject restricted or unchecked registrations and allow retries',()=>{
  const l=new Library()
  assert.throws(()=>l.register(a,{...barrel,license:'restricted'}))
  assert.throws(()=>l.register(a,{...barrel,validated:false}))
  l.request(a,barrel.recipe)
  assert(l.release(a,barrel.recipe))
  assert.equal(l.request(a,barrel.recipe).state,'requested')
})
