const {chromium}=require('playwright')
const assert=require('assert')
;(async()=>{
 const b=await chromium.launch({headless:true,executablePath:process.env.CHROMIUM_PATH})
 try{
 for(const width of [360,1200]){
 const p=await b.newPage({viewport:{width,height:800}})
 const errors=[]
 p.on('pageerror',e=>errors.push(e.message))
 let accept=true
 p.on('dialog',d=>accept ? d.accept() : d.dismiss())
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
 await p.click('#studio')
 await p.click('#beacon')
 await p.click('.primary')
 assert.match(await p.innerText('#choices'),/Miss → DEATH/)
 await p.evaluate(()=>{ Math.random=()=>0 })
 accept=false
 await p.focus('#choices button')
 await p.keyboard.press('Enter')
 assert.equal(await p.innerText('h1'),'One breath between waves')
 accept=true
 await p.keyboard.press('Enter')
 await p.reload()
 assert.match(await p.innerText('#meta'),/Character died/)
 assert.equal(await p.innerText('h1'),'Under the wheel')
 await p.click('#studio')
 await p.click('.primary')
 await p.getByRole('button',{name:/Read the worn plate/}).click()
 await p.click('#choices button')
 assert.match(await p.innerText('#story'),/shears/)
 await p.click('#choices button')
 assert.match(await p.innerText('#story'),/handbell/)
 assert(await p.evaluate(()=>document.body.scrollWidth<=innerWidth))
 assert.deepEqual(errors,[])
 console.log(width,'passed')
 }
 }finally{await b.close()}
})()

