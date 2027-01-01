"use strict";
// The same campaign, turn API and movement rules drive both views.
const World3D=(()=>{
  let active=false,current=null,position=null,spare=null;
  // A turn replaces the DOM synchronously. Keep its WebGL context alive just
  // through that replacement, then release it on 2D views and tab changes.
  function stop(){
    current?.dispose();
    current=null;
  }
  function reset(){
    stop();
    active=false;
    const b=document.querySelector('[data-op="dimension"]');
    if(b)b.textContent="3D";
  }
  async function toggle(){
    if(active)reset();
    else{
      note("Preparing 3D…");
      try{
        if(!window.BABYLON)await new Promise((resolve,reject)=>{
          const s=document.createElement("script");
          s.onload=resolve;s.onerror=reject;s.src="/babylon.js";document.head.append(s);
        });
        if(!BABYLON.Engine.isSupported())throw Error("WebGL unavailable");
        active=true;document.querySelector('[data-op="dimension"]').textContent="2D";
        note("");
      }catch{
        reset();note("3D unavailable. Check WebGL and run the phone launcher to cache Babylon.js.");
        return;
      }
    }
    if(state)render(state);
  }
  function mount(v,previous,el){
    const host=el.closest(".stage,.spanScene");
    if(!host)return false;
    const reuse=spare;
    spare=null;
    const canvas=reuse?.canvas||document.createElement("canvas");
    for(const key of Object.keys(canvas.dataset))delete canvas.dataset[key];
    canvas.className="worldCanvas";
    canvas.setAttribute("aria-label",v.chapter.fighting?"Bridge duel":"3D ferry district. Drag to walk, tap a landmark or use the arrow keys.");
    host.classList.add("inWorld");
    host.prepend(canvas);
    let engine,observer,closed=false;
    function dispose(){
      if(closed)return;
      closed=true;observer?.disconnect();
      canvas.onpointerdown=canvas.onpointermove=canvas.onpointerup=null;
      canvas.onpointercancel=canvas.onlostpointercapture=null;
      if(engine){
        engine.stopRenderLoop();
        for(const scene of [...engine.scenes])scene.dispose();
        const context={canvas,engine};
        spare=context;
        queueMicrotask(()=>{
          if(spare===context){spare=null;engine.dispose();}
        });
      }
      host.querySelectorAll(".wayfinder,.personTag,.duelReceipt").forEach(b=>b.remove());canvas.remove();host.classList.remove("inWorld");
    }
    function fallback(error){
      console.warn(error);
      dispose();reset();note("3D stopped. Returning to the painted map.");
    }
    try{
      engine=reuse?.engine||new BABYLON.Engine(canvas,false,{stencil:false,preserveDrawingBuffer:false});
      const game=world(BABYLON,engine,canvas,v,previous);
      const resize=()=>{
        if(closed||!canvas.clientWidth)return;
        engine.setHardwareScalingLevel(Math.max(.75,canvas.clientHeight/950));
        engine.resize();game.resize();
      };
      observer=new ResizeObserver(resize);observer.observe(canvas);resize();
      current={dispose,step:game.step};
      engine.runRenderLoop(()=>{
        if(closed||document.hidden||!canvas.isConnected)return;
        try{game.update(Math.min(.075,engine.getDeltaTime()/1000));}
        catch(error){fallback(error);mountField(v,null);}
      });
      return true;
    }catch(error){fallback(error);return false;}
  }
  function world(B,engine,canvas,v,previous){
    const scene=new B.Scene(engine),V=B.Vector3,M=B.MeshBuilder,C=B.Color3.FromHexString;
    const c=v.chapter,calm=matchMedia("(prefers-reduced-motion: reduce)").matches;
    const camera=new B.FreeCamera("follow",new V(0,24,-22),scene);
    camera.mode=B.Camera.ORTHOGRAPHIC_CAMERA;
    function resize(){
      const ratio=engine.getRenderWidth()/engine.getRenderHeight();
      const h=Math.max(10,8.35/ratio);
      camera.orthoTop=h;camera.orthoBottom=-h;camera.orthoLeft=-h*ratio;camera.orthoRight=h*ratio;
    }
    scene.clearColor=new B.Color4(.13,.28,.32,1);
    const sky=new B.HemisphericLight("sky",new V(0,1,0),scene);
    sky.intensity=.65;sky.groundColor=C("#675464");
    const sun=new B.DirectionalLight("sun",new V(.65,-1,-.46),scene);
    sun.diffuse=C(c.campaign.tone==="Dread"?"#bcc8fa":"#ffe0ae");sun.intensity=.57;
    let seed=17+v.camp;
    const random=()=>((seed=(Math.imul(1664525,seed)+1013904223)>>>0)/4294967296);
    const mats=new Map(),batches=new Map();
    function paint(mesh,color,fixed=true){
      if(!mats.has(color)){
        const mat=new B.StandardMaterial(color,scene);
        mat.diffuseColor=C(color);mat.specularColor=B.Color3.Black();
        if(color==="#ffcc62")mat.emissiveColor=C("#f9a53b");
        mat.freeze();mats.set(color,mat);
      }
      mesh.material=mats.get(color);mesh.isPickable=false;
      if(fixed){
        if(!batches.has(color))batches.set(color,[]);
        batches.get(color).push(mesh);
      }
      return mesh;
    }
    function box(x,y,z,w,h,d,color,fixed=true){
      const m=M.CreateBox("stone",{width:w,height:h,depth:d},scene);
      m.position.set(x,y,z);return paint(m,color,fixed);
    }
    function cone(x,y,z,r,h,color,top=0,sides=8,fixed=true){
      const m=M.CreateCylinder("facet",{diameterTop:2*top,diameterBottom:2*r,height:h,tessellation:sides},scene);
      m.position.set(x,y,z);return paint(m,color,fixed);
    }
    const point=([x,y])=>new V((x-222)/12,0,(352-y)/12);
    function pine(x,z,s){
      cone(x,s,z,.17*s,2*s,"#573932");
      const shade=["#26635a","#245044","#407154","#af5531","#e39037"][Math.floor(random()*5)];
      for(let j=0;j<3;j++)cone(x,(1.5+j*.83)*s,z,(1.23-.23*j)*s,2.05*s,shade,.05,7);
    }
    function house(x,z,s,tower=false){
      const h=tower?5.1:2.7;
      box(x,h/2,z,s,h,s,"#d5b384");
      for(const i of [-1,1]){
        box(x+i*s*.46,h/2,z-s*.51,.19,h,.18,"#573932");
        box(x+i*s*.3,1.5,z-s*.52,.45,.78,.15,"#ffcc62");
      }
      box(x,1,z-s*.51,1,2,.17,"#573932");
      cone(x,h+1.2,z,s*.84,2.65,tower?"#394559":"#9e432e",.4,4).rotation.y=Math.PI/4;
      if(tower){
        cone(x,h+3.6,z,.74,2,"#b97839");
        box(x,h+4.8,z,.12,1.6,.12,"#573932");
        box(x+.55,h+5.1,z,1,.56,.12,"#bb392a");
      }
    }
    // South of the original quay a continuous raised causeway leads into woods.
    // Field coordinates stay in the same local units so saved turns are untouched.
    function center(y){return 222+Math.sin(Math.max(0,y-633)/102)*41;}
    function width(y){return y<630?32:y<710?54:y<896?41:79;}
    function passable(p){
      return p[1]<524?onRoad(p):p[1]<=1050&&Math.abs(p[0]-center(p[1]))<=width(p[1]);
    }
    function journey(a,b){
      if(Math.max(a[1],b[1])<524)return route(a,b);
      const gate=[222,523],points=[];
      if(a[1]<524)points.push(...route(a,gate));
      const from=Math.max(523,a[1]),to=Math.max(523,b[1]),sign=Math.sign(to-from);
      if(Math.abs(to-from)>60){
        points.push([center(from),from]);
        for(let y=from+sign*35;Math.abs(to-y)>35;y+=sign*35)points.push([center(y),y]);
        points.push([center(to),to]);
      }
      if(b[1]<524)points.push(gate,...route(gate,b));else points.push(b);
      return points;
    }
    function scenery(){
      // Cast shadows, dressed paving and a timber market make the square legible.
      function shade(x,z,w,d){
        const disc=cone(x,.083,z,w,.014,"#806e69",w,12);
        disc.scaling.z=d/w;
      }
      for(const x of [-1,1]){
        for(let j=0;j<4;j++){
          const a=x*(6.8+j*.25),b=-2-j*.96;
          box(a,.48,b,1,.9,.9,"#75402a");
          box(a,.88,b,1.05,.12,.95,"#bb8144");
          box(a,.38,b-.48,.11,.83,.1,"#c4985e");
        }
        for(const z of [-6,2]){
          const a=x*8.2;
          shade(a+.6,z,2,.75);
          for(const offset of [-1,1])box(a+offset,1.1,z,.09,2.3,.12,"#573932");
          box(a,.61,z,2.6,1.1,1.1,"#77442e");
          for(let i=-3;i<=3;i++)box(a+i*.4,2.3,z,.395,.16,1.9,i%2?"#f9d59b":x<0?"#b33229":"#176b72").rotation.x=-.22;
        }
      }
      for(let i=0;i<70;i++){
        const a=random()*18-9,b=random()*17-8;
        if(Math.abs(a)<3.5||!onRoad([222+a*12,352-b*12]))continue;
        box(a,.084,b,.14,.022,.26,i%2?"#c58233":"#c3552c").rotation.y=random()*6;
      }
      for(let i=0;i<16;i++){
        const a=Math.sin(i*Math.PI/8),b=Math.cos(i*Math.PI/8);
        box(3.06*a,.119,3.06*b,.19,.02,.19,"#75402a").rotation.y=Math.PI/4;
      }
      // Overlapping banks hide seams along the waterline.
      for(let i=0;i<14;i++){
        const x=i*2-13;
        cone(x,-.64,-24-random()*2,2.45,1,["#395c48","#638546"][i%2],2.26);
      }
      box(0,-.59,-50,86,.96,54,"#425d38");
      for(let j=0;j<41;j++){
        const z=-22-j,x=(center(352-z*12)-222)/12;
        const span=width(352-z*12)/12;
        box(x,-.052,z,span*2+.34,.18,1.2,j%3?"#a78456":"#9c774d");
        for(const s of [-1,1]){
          const edge=x+s*(span+.26);
          cone(edge,.08,z,.3+random()*.29,.35,"#677050",.25,6);
          if(j%2===1)pine(edge+s*(.88+random()*2),z,1+random()*.72);
          if(j%7===0){
            box(edge,1,z,.13,2,.13,"#573932");
            box(edge,2,z,.38,.56,.38,"#ffcc62");
          }
          if(j%3===0)pine(edge+s*6,z,1.7);
        }
      }
      for(let i=0;i<3;i++){
        const z=-51-i*3;
        cone(-9,1.5,z,2.2,3.4,i%2?"#ca9d62":"#914333",.18,4).rotation.y=.785;
      }
      house(0,-62,4,true);
    }
    function district(){
      box(0,-1.25,0,140,1,160,"#216b77");
      box(0,-.54,-.6,24,1,21,"#62834e");
      box(0,-.33,-16,7,.55,16,"#624133");
      for(let i=0;i<26;i++)box(0,0,-9-i*.55,6.6,.14,.52,i%3?"#a77249":"#ba8252");
      for(let i=0;i<7;i++)for(const x of [-3.25,3.25])box(x,.3,-9-i*2.25,.32,1.7,.32,"#5b3b30");
      for(let z=-10;z<=10;z++)for(let x=-12;x<=12;x++){
        if(!onRoad([222+12*x,352-12*z]))continue;
        const color=["#b9a18d","#cdb8a0","#ac998e","#b9a18d"][Math.floor(random()*4)];
        box(x,.005,z,.985,.12,.985,color);
      }
      for(let i=0;i<3;i++)cone(0,.074+i*.01,0,3.3-i*.24,.02,["#716053","#dfb569","#9c8977"][i],3.3-i*.24,24);
      for(let i=0;i<8;i++)box(0,.12,0,.11,.04,5.2,"#dfb569").rotation.y=i*Math.PI/8;
      house(-7,8,4,true);house(11,-4,3.8);house(-11,1,3.2);
      box(6,-.21,16,4.8,.5,15,"#a99b85");
      for(const x of [3.7,8.3])for(let z=9;z<22;z+=2)box(x,.37,z,.4,1.2,1.92,"#70655e");
      for(let i=0;i<45;i++){
        const x=random()*22-11,z=random()*18-9;
        if(onRoad([222+12*x,352-12*z])||Math.abs(x)<4||z>4&&x>2)continue;
        pine(x,z,.45+random()*.6);
      }
      for(let i=0;i<135;i++)box(random()*48-24,-.71,random()*50-25,.5+random()*2,.04,.07,"#47969a");
      for(const [x,z] of [[-4,5],[4,7],[7,-5],[-4,-8],[4,-8]]){
        cone(x,1,z,.08,2,"#573932",.08);
        box(x,2,z,.38,.53,.38,"#ffcc62");cone(x,2.4,z,.39,.33,"#403643",0,4);
      }
    }
    // Rigid armour pieces attached to an articulated Babylon skeleton.
    function actor(color,gear="blade"){
      const root=new B.Mesh("figure",scene);
      root.scaling.setAll(1.28);
      const rig=new B.Skeleton("biped","rig"+root.uniqueId,scene);
      const bone=(name,parent,x,y,z)=>new B.Bone(name,rig,parent,B.Matrix.Translation(x,y,z));
      const hips=bone("hips",null,0,1,0),spine=bone("spine",hips,0,.05,0);
      const head=bone("head",spine,0,.83,0);
      const skin="#c88b68",leather="#492e30",metal="#8197a5",gold="#dfac52";
      function bind(m,joint){m.attachToBone(joint,root);return m;}
      const block=(joint,x,y,z,w,h,d,tint)=>bind(box(x,y,z,w,h,d,tint,false),joint);
      const band=(joint,y,base,h,top,tint)=>bind(cone(0,y,0,base,h,tint,top,8,false),joint);
      const shade=cone(0,.125,0,.56,.015,"#493940",.56,16,false);
      shade.parent=root;shade.scaling.z=.74;
      band(hips,.04,.36,.34,.29,color);
      band(spine,.41,.27,.6,.39,color);
      band(spine,.18,.31,.1,.31,leather);
      band(spine,.69,.4,.12,.33,gold);
      block(spine,0,.16,.31,.13,.12,.06,gold);
      block(spine,0,.45,.31,.085,.39,.07,gold);
      const cape=bone("cloak",spine,0,.64,-.26);
      block(cape,0,-.54,0,.63,1.12,.085,color);
      band(head,.19,.228,.43,.26,skin);
      band(head,.39,.31,.29,.18,leather);
      block(head,0,.32,.22,.42,.07,.11,gold);
      const limbs=[];
      for(const side of [-1,1]){
        const arm=bone("upper arm"+side,spine,side*.41,.63,0);
        const hand=bone("forearm"+side,arm,0,-.38,0);
        const thigh=bone("thigh"+side,hips,side*.155,0,0);
        const calf=bone("shin"+side,thigh,0,-.41,0);
        block(head,side*.104,.217,.239,.06,.055,.03,leather);
        band(arm,0,.19,.22,.145,metal);
        band(arm,-.22,.104,.29,.13,color);
        band(hand,-.15,.1,.28,.124,leather);
        band(hand,-.33,.095,.13,.086,skin);
        band(thigh,-.23,.115,.44,.15,"#373549");
        band(calf,-.16,.106,.34,.14,leather);
        block(calf,0,-.35,.056,.22,.18,.36,leather);
        if(side===1&&gear){
          block(hand,0,-.31,.49,.074,.085,.88,gear==="fang"?"#9af6eb":"#e7e4d9");
          block(hand,0,-.31,.17,.32,.08,.08,gold);
        }else if(gear==="shield"){
          block(hand,-.14,-.21,0,.13,.84,.63,metal);
          block(hand,-.23,-.2,0,.09,.66,.1,gold);
        }
        limbs.push({side,arm,hand,thigh,calf});
      }
      let phase=0,clock=0,weight=0;
      root.pose=(dt,travel,attack=0)=>{
        clock+=dt;phase+=travel*3.1;
        weight=calm?0:weight+((travel>.001?1:0)-weight)*Math.min(1,dt*15);
        const swing=Math.sin(phase)*weight,idle=calm?0:Math.sin(clock*2.5);
        spine.setRotation(new V(.09*weight+.25*attack,swing*.12-attack*.68,idle*.018));
        head.setRotation(new V(0,-swing*.09,0));
        cape.setRotation(new V(.21+weight*.38+idle*.035,0,0));
        hips.setPosition(new V(0,1+Math.abs(swing)*.064+idle*.012,0));
        for(const l of limbs){
          const k=swing*l.side;
          l.thigh.setRotation(new V(k*.54,0,0));
          l.calf.setRotation(new V(.09+Math.max(0,-l.side*Math.cos(phase))*weight*.67,0,0));
          l.arm.setRotation(new V(-k*.48-(l.side===1?attack*1.28:0),0,l.side*.14));
          l.hand.setRotation(new V(-.37-weight*.25,0,0));
        }
        rig.prepare();
      };
      root.pose(0,0);
      return root;
    }
    function duel(){
      const before=previous?.chapter;
      const last=before?.fighting&&before.round+1===c.round?before:c;
      const hurt=last.hp-c.hp,hit=last.enemy-c.enemy;
      const fallen=c.trap&&!last.trap,skill=last.charges>c.charges;
      const tint=["#f6ab48","#81dff9","#74ffd5"][c.role];
      const lane=i=>(i-1)*3.35;
      box(0,-2,0,45,.4,42,"#185367");
      for(let i=0;i<72;i++)box(random()*20-10,-1.76,random()*22-11,random()*2,.02,.06,"#47969a");
      for(let i=0;i<17;i++){
        const z=i-8;
        for(let j=0;j<3;j++)box(lane(j),-.2,z,3.3,.53,.965,(i+j)%3?"#7c7670":"#948980");
        for(const s of [-1,1]){
          box(s*5,.35,z,.36,.68,.95,"#525062");
          if(i%4===0){
            box(s*5,.7,z,.61,1.5,.61,"#676375");
            box(s*5,1.64,z,.42,.52,.42,"#ffcc62");
            cone(s*5,2,z,.5,.44,"#3e3740",0,4);
          }
        }
      }
      for(let i=0;i<4;i++)box(-4.2,.47,-i,1,.89,.91,"#575362");
      for(const x of [2.8,4.2])box(x,2.35,.75,.16,4.8,.16,"#503326");
      box(3.5,4.71,.75,2,.18,.21,"#66432e");
      if(!c.trap){
        box(3.5,3.6,.75,1.15,1.1,1.08,"#b5733f");
        for(const x of [3.11,3.89])box(x,3.92,.75,.1,1.63,1.16,"#503326");
      }else{
        for(let i=0;i<10;i++)box(2.5+random()*2,.14,random()*2,.16,.16,.85,"#b5733f").rotation.y=random()*5;
      }
      for(const group of batches.values())if(group.length>1)B.Mesh.MergeMeshes(group,true,true);
      const lead=actor(["#126479","#832c42","#62408f"][c.kin],c.worn);
      const enemy=actor("#862231","blade");
      enemy.scaling.setAll(1.52);
      if(c.joined){
        const ally=actor("#447156","");
        ally.position.set(-4.1,0,1.45);ally.rotation.y=.95;
      }
      const glow=new B.PointLight("flare",new V(0,2,0),scene);
      glow.diffuse=C(tint);glow.range=7;
      const shards=[];
      if(!calm&&(hit||hurt||skill||fallen)){
        for(let i=0;i<22;i++){
          const m=box(0,0,0,.08,.09,fallen?.8:.38,fallen?"#b5733f":"#ffcc62",false);
          m.rotation.set(i,3*i,.4*i);shards.push(m);
        }
      }
      const bolt=cone(0,0,0,.28,.52,tint,.26,8,false);
      bolt.material=bolt.material.clone("spell");
      bolt.material.unfreeze();bolt.material.emissiveColor=C(tint);
      const cargo=box(0,0,0,1.1,1.1,1.1,"#b5733f",false);
      let elapsed=calm||last===c?2:0;
      const clamp=x=>Math.max(0,Math.min(1,x));
      const arc=x=>Math.sin(Math.PI*clamp(x));
      const host=canvas.parentElement;
      const receipt=document.createElement("output");
      receipt.className="duelReceipt";
      if(last!==c){
        receipt.textContent=[fallen?"Cargo smashed":"",hit?"Collector −"+hit:"",hurt>0?"You −"+hurt:hurt<0?"Heal +"+(-hurt):"No damage taken"].filter(Boolean).join(" · ");
        host.append(receipt);
      }
      function update(dt){
        elapsed+=dt;
        const t=elapsed,move=clamp(t*3.4);
        const x=lane(last.lane)+(lane(c.lane)-lane(last.lane))*move;
        const attack=arc(t*1.75),reply=arc((t-.56)*1.75);
        const lunge=hit&&!fallen&&!skill?attack*.64:0;
        const counter=hurt>0?reply*.54:0;
        lead.position.set(x*(1-lunge),0,-3.8+7*lunge);
        enemy.position.set(x*counter,0,3.4-7*counter);
        lead.rotation.y=Math.atan2(-x,7);
        enemy.rotation.y=Math.PI+lead.rotation.y;
        lead.pose(dt,last.lane!==c.lane&&move<1?dt*10:0,attack);
        enemy.pose(dt,0,reply);
        const aim=new V(0,1.65,3.4);
        const point=skill&&c.role===2?lead.position.add(new V(0,1.5,0)):aim;
        bolt.setEnabled(skill&&t<.48);
        V.LerpToRef(lead.position.add(new V(0,1.5,0)),point,clamp(t/.46),bolt.position);
        bolt.scaling.setAll(.8+attack*1.8);
        glow.position.copyFrom(bolt.position);
        glow.intensity=skill?attack*3.5:0;
        cargo.setEnabled(fallen&&t<.46);
        V.LerpToRef(new V(3.5,3.6,.75),aim,clamp(t/.46),cargo.position);
        cargo.rotation.z=t*5;
        shards.forEach((m,i)=>{
          const incoming=i%3===0&&hurt>0;
          const u=clamp((t-(incoming?.86:.42))*1.85);
          m.setEnabled(u>0&&u<1);
          const origin=incoming?lead.position:point;
          m.position.set(origin.x+Math.cos(i*2.4)*u*2,1+arc(u)*(1+i%4*.48),origin.z+Math.sin(i*2.4)*u*2);
          m.rotation.z=u*8+i;
        });
        const pulse=(hit||skill||fallen?attack:0)+counter;
        const h=6.55-pulse*.54;
        camera.orthoLeft=camera.orthoBottom=-h;
        camera.orthoTop=camera.orthoRight=h;
        camera.position.set(pulse*1.55,17,-17);
        camera.setTarget(new V(x*.08*pulse,1.05,0));
        scene.render();canvas.dataset.ready="true";
        canvas.dataset.beat=t>1.45?"settled":"exchange";
      }
      return {update,step:()=>false,resize:()=>{}};
    }
    if(c.fighting)return duel();
    district();scenery();
    for(const group of batches.values())if(group.length>1)B.Mesh.MergeMeshes(group,true,true);
    const hero=actor(["#126479","#832c42","#62408f"][c.kin]||"#126479",c.worn);
    const ring=paint(M.CreateTorus("leader",{diameter:1.58,thickness:.065,tessellation:40},scene),"#ffcc62",false);
    ring.parent=hero;ring.position.y=.15;
    if(!position||position.id!==v.id||position.camp!==v.camp)position={id:v.id,camp:v.camp,at:sites[c.place],place:c.place};
    const w=position;
    let path=[],drag=null,vector=null;
    const go=p=>{if(calm){w.at=p;path=[];}else path=journey(w.at,p);};
    const host=canvas.parentNode;
    const guide=document.createElement("button");
    guide.className="wayfinder";guide.dataset.op="waypoint";
    host.append(guide);
    guide.onclick=e=>{
      e.stopPropagation();
      if(v.seat||c.dead||busy)return;
      if(w.at[1]>890&&c.options.story_explore)run("move:story_explore");
      else go(w.at[1]>780?sites[c.place]:[center(962),962]);
    };
    const centre=host.querySelector('[data-op="focus"]');
    centre.onclick=()=>go(sites[c.place]);
    if(c.place!==w.place){go(sites[c.place]);w.place=c.place;}
    const targets=[["chapel",[-7,7]],["bridge",[6,9]],["ferry",[11,-5]]];
    function step([dx,dy]){
      const p=[w.at[0]+dx*14,w.at[1]+dy*14];
      if(passable(p)&&(Math.max(w.at[1],p[1])>=524||clearRoad(w.at,p)))go(p);
      return true;
    }
    function release(){drag=vector=null;}
    canvas.onpointerdown=e=>{
      if(!e.isPrimary||v.seat||c.dead||busy)return;
      canvas.setPointerCapture(e.pointerId);drag=[e.clientX,e.clientY];path=[];
    };
    canvas.onpointermove=e=>{
      if(!drag||!e.isPrimary)return;
      const dx=e.clientX-drag[0],dy=e.clientY-drag[1],d=Math.hypot(dx,dy);
      if(d>9||vector)vector=d<9?[0,0]:[dx/d,dy/d];
    };
    canvas.onpointercancel=canvas.onlostpointercapture=release;
    canvas.onpointerup=e=>{
      if(!drag||!e.isPrimary)return;
      const tap=!vector;release();if(!tap)return;
      const ray=scene.createPickingRay(e.offsetX,e.offsetY,B.Matrix.Identity(),camera);
      const q=ray.origin.add(ray.direction.scale(-ray.origin.y/ray.direction.y));
      const pick=scene.pick(e.offsetX,e.offsetY,m=>!!m.metadata?.person);
      if(pick?.hit)return run(pick.pickedMesh.metadata.person);
      for(const [key,[x,z]] of targets)if(Math.hypot(q.x-x,q.z-z)<2.8)return inspectTarget(v,key);
      const dest=[222+q.x*12,352-q.z*12];
      if(passable(dest))go(dest);
    };
    function population(){
      const people=[];
      function add(name,color,stops,op){
        const model=actor(color,"");
        model.scaling.setAll(1.08);
        const proxy=box(0,1.25,0,1.4,2.6,1.4,"#164f50",false);
        proxy.parent=model;proxy.visibility=0;proxy.metadata={person:op};
        const label=document.createElement("button");
        label.className="personTag";
        label.dataset.op=op;
        label.textContent=name;
        label.hidden=true;
        host.append(label);
        model.position.copyFrom(point(stops[0]||w.at));
        people.push({model,label,stops,index:0,pause:1.4+random()*2});
      }
      const local=v.nearby[0];
      const stops=[[158,370],[177,331],[255,415],[267,298]];
      const at=stops[v.routine.stop];
      add(local.resident,"#c47028",[at,[211,367],[242,351]],"resident");
      if(!c.ending)add("Collector","#802737",[[295,254],[281,267]],"interact:bridge");
      if(!c.stolen)add("Iona","#447156",c.joined?[]:[[320,421],[288,432]],"interact:ferry");
      v.council.forEach((member,i)=>{
        const route=i?[[250,940],[235,870],[260,972]]:[[188,980],[202,918],[175,950]];
        add(member.name,i?"#804655":"#3a6283",route,"interact:advice"+i);
      });
      return dt=>{
        const viewport=camera.viewport.toGlobal(engine.getRenderWidth(),engine.getRenderHeight());
        const paused=document.querySelector("dialog[open]");
        for(const p of people){
          const m=p.model,following=!p.stops.length;
          if(!following&&Math.abs(m.position.z-eye.z)>38){
            m.setEnabled(false);p.label.hidden=true;continue;
          }
          m.setEnabled(true);
          const delta=hero.position.subtract(m.position);
          const nearby=delta.length()<3;
          let stride=0;
          if(following&&delta.length()>9)m.position.copyFrom(hero.position.add(new V(1.3,0,-1.8)));
          if(!calm&&!paused&&(following||!nearby)&&((p.pause-=dt)<=0||following)){
            const target=following?hero.position:point(p.stops[p.index]);
            const dir=target.subtract(m.position);
            const gap=dir.length()-(following?1.8:0);
            if(gap>.02){
              stride=Math.min(dt*(following?10:1.3),gap);
              m.position.addInPlace(dir.normalize().scale(stride));
              m.rotation.y=Math.atan2(dir.x,dir.z);
            }else if(!following){
              p.index=(p.index+1)%p.stops.length;
              p.pause=1.8+random()*2;
            }
          }else if(nearby)m.rotation.y=Math.atan2(delta.x,delta.z);
          m.pose(dt,stride);
          const q=V.Project(m.position.add(new V(0,2.95,0)),B.Matrix.Identity(),scene.getTransformMatrix(),viewport);
          const x=q.x/viewport.width,y=q.y/viewport.height;
          p.label.hidden=x<.07||x>.93||y<.16||y>.79||c.dead;
          if(!p.label.hidden){
            p.label.style.left=(x*100)+"%";
            p.label.style.top=(y*100)+"%";
          }
        }
      };
    }
    const eye=point(w.at);
    const residents=population();
    function update(dt){
      if(document.querySelector("dialog[open]"))release();
      const old=w.at;
      if(vector)step([vector[0]*dt*6,vector[1]*dt*6]);
      if(path.length){
        const d=length2d(w.at,path[0]);
        w.at=d<=dt*110?path.shift():mix(w.at,path[0],dt*110/d);
      }
      const zone=w.at[1]>890?"camp":w.at[1]>780?"wood":w.at[1]>600?"bank":w.at[1]>477?"crossing":"quay";
      if(canvas.dataset.zone!==zone){
        canvas.dataset.zone=zone;
        guide.hidden=v.seat||c.dead;
        guide.textContent=({quay:"Walk to forest camp ↓",crossing:"Causeway · Continue ↓",bank:"Pine trail · Continue ↓",wood:"Return to town ↑",camp:c.options.story_explore?"Enter outskirts →":"Return to town ↑"})[zone];
      }
      hero.position.copyFrom(point(w.at));
      if(length2d(w.at,old)>.01)hero.rotation.y=Math.atan2(w.at[0]-old[0],old[1]-w.at[1]);
      hero.pose(dt,length2d(old,w.at)/12);
      V.LerpToRef(eye,hero.position,calm?1:1-Math.exp(-dt*9),eye);
      camera.position.copyFrom(eye).addInPlaceFromFloats(0,24,-21);
      camera.setTarget(eye.add(new V(0,.85,0)));
      residents(dt);
      scene.render();
      if(!canvas.dataset.ready)canvas.dataset.ready="true";
    }
    return {step,resize,update};
  }
  return {enabled:()=>active,stop,mount,toggle,step:d=>current?.step(d)};
})();
