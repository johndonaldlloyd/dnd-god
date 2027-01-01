"use strict";
const {test}=require("node:test"),assert=require("node:assert/strict");
const vm=require("node:vm"),fs=require("node:fs"),path=require("node:path");
const {landscape,landmarkAt,riverPort,landscapes}=vm.runInNewContext(
  fs.readFileSync(path.join(__dirname,"landscape.js"),"utf8")+"\n;({landscape,landmarkAt,riverPort,landscapes})");
test("host and guest share a traversable trail across turns",()=>{
  const layouts=new Set();
  for(let i=0;i<256;i++){
    const v={id:String(i),camp:0,chapter:{region:i%3}};
    const a=landscape(v),b=landscape({...v,seat:1,version:150});
    assert.deepEqual(a.rows,b.rows);
    assert.deepEqual(a.council,b.council);
    assert.notDeepEqual(a.rows,landscape({...v,camp:1}).rows);
    layouts.add(JSON.stringify(a.rows));
    assert.equal(a.center(a.port.gate[1]),a.port.gate[0]);
    for(const [x,y] of a.council.flat().concat([a.exit])){
      assert.ok(y<=a.end&&Math.abs(x-a.center(y))<=a.width(y));
    }
    for(let j=1;j<a.rows.length;j++)
      assert.ok(Math.abs(a.rows[j].at[0]-a.rows[j-1].at[0])<a.rows[j].width);
  }
  assert.equal(layouts.size,256);
});
test("picking and generation follow the supplied encounter",()=>{
  for(const [name,p] of Object.entries({bridge:[374,161],chapel:[119,211],ferry:[417,373]}))
    assert.equal(landmarkAt(riverPort,p),name);
  const port={...riverPort,gate:[140,521],bounds:{inn:[[0,0],[100,0],[100,100],[0,100]]}};
  const other=landscape({id:"other",camp:0},{...landscapes[0],port});
  assert.equal(other.center(521),140);
  assert.equal(landmarkAt(other.port,[50,50]),"inn");
  assert.equal(landmarkAt(other.port,[119,211]),undefined);
});
