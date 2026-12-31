const {chromium}=require('playwright')
const assert=require('assert')
;(async()=>{
 const b=await chromium.launch({headless:true})
 try{
 for(const width of [360,1200]){
 const p=await b.newPage({viewport:{width,height:800}})
 const errors=[]
 p.on('pageerror',e=>errors.push(e.message))
 p.on('dialog',d=>d.accept())
 await p.goto('file://'+process.cwd()+'/index.html')
 await p.click('#choices button:last-child')
 await p.reload()
 assert.equal(await p.innerText('h1'),'Three short flashes')
 const [d]=await Promise.all([p.waitForEvent('download'),p.click('#save')])
 await p.click('#studio')
 await p.click('#blank')
 await p.click('.primary')
 assert.equal(await p.innerText('h1'),'Harvest')
 await p.setInputFiles('#file',await d.path())
 await p.waitForSelector('h1:text("Three short flashes")',{timeout:3000})
 await p.click('#choices button')
 await p.click('#choices button')
 assert.equal(await p.innerText('h1'),'A place at the table')
 assert(await p.evaluate(()=>document.body.scrollWidth<=innerWidth))
 assert.deepEqual(errors,[])
 console.log(width,'passed')
 }
 }finally{await b.close()}
})()
