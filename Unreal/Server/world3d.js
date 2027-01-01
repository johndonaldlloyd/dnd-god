"use strict";
// The same campaign, turn API and movement rules drive both views.
const World3D=(()=>{
  let active=false,current=null,position=null;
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
    const host=el.closest(".stage");
    if(!host)return false;
    const canvas=document.createElement("canvas");
    canvas.className="worldCanvas";
    canvas.setAttribute("aria-label","3D ferry district. Drag to walk, tap a landmark or use the arrow keys.");
    host.classList.add("inWorld");
    host.prepend(canvas);
    let engine,observer,closed=false;
    function dispose(){
      if(closed)return;
      closed=true;observer?.disconnect();engine?.dispose();
      canvas.remove();host.classList.remove("inWorld");
    }
    function fallback(error){
      console.warn(error);
      dispose();reset();note("3D stopped. Returning to the painted map.");
    }
    try{
      engine=new BABYLON.Engine(canvas,false,{stencil:false,preserveDrawingBuffer:false});
      const game=world(BABYLON,engine,canvas,v,previous);
      const resize=()=>{
        if(!canvas.clientWidth)return;
        engine.setHardwareScalingLevel(Math.max(.75,canvas.clientHeight/950));
        engine.resize();game.resize();
      };
      observer=new ResizeObserver(resize);observer.observe(canvas);resize();
      current={dispose,step:game.step};
      engine.runRenderLoop(()=>{
        if(closed||document.hidden)return;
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
    function actor(color){
      const root=new B.TransformNode("figure",scene);
      const part=(m)=>{m.parent=root;return m;};
      part(cone(0,.12,0,.59,.04,"#39343c",.59,14,false));
      part(cone(0,1,0,.46,1.5,color,.31,8,false));
      part(cone(0,1.94,0,.27,.51,"#c78a61",.28,8,false));
      part(cone(0,2.19,0,.35,.34,"#442d30",.18,8,false));
      return root;
    }
    district();
    for(const group of batches.values())if(group.length>1)B.Mesh.MergeMeshes(group,true,true);
    const hero=actor(["#126479","#832c42","#62408f"][c.kin]||"#126479");
    const ring=paint(M.CreateTorus("leader",{diameter:1.58,thickness:.065,tessellation:40},scene),"#ffcc62",false);
    ring.parent=hero;ring.position.y=.15;
    if(!position||position.id!==v.id||position.camp!==v.camp)position={id:v.id,camp:v.camp,at:sites[c.place],place:c.place};
    const w=position;
    let path=[],drag=null,vector=null;
    const go=p=>{if(calm){w.at=p;path=[];}else path=route(w.at,p);};
    if(c.place!==w.place){go(sites[c.place]);w.place=c.place;}
    const targets=[["chapel",[-7,7]],["bridge",[6,9]],["ferry",[11,-5]]];
    function step([dx,dy]){
      const p=[w.at[0]+dx*14,w.at[1]+dy*14];
      if(onRoad(p)&&clearRoad(w.at,p))go(p);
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
      for(const [key,[x,z]] of targets)if(Math.hypot(q.x-x,q.z-z)<2.8)return inspectTarget(v,key);
      const dest=[222+q.x*12,352-q.z*12];
      if(onRoad(dest))go(dest);
    };
    const eye=point(w.at);
    function update(dt){
      if(document.querySelector("dialog[open]"))release();
      const old=w.at;
      if(vector)step([vector[0]*dt*6,vector[1]*dt*6]);
      if(path.length){
        const d=length2d(w.at,path[0]);
        w.at=d<=dt*88?path.shift():mix(w.at,path[0],dt*88/d);
      }
      hero.position.copyFrom(point(w.at));
      if(length2d(w.at,old)>.01)hero.rotation.y=Math.atan2(w.at[0]-old[0],old[1]-w.at[1]);
      V.LerpToRef(eye,hero.position,calm?1:1-Math.exp(-dt*9),eye);
      camera.position.copyFrom(eye).addInPlaceFromFloats(0,24,-21);
      camera.setTarget(eye.add(new V(0,.85,0)));
      scene.render();
      if(!canvas.dataset.ready)canvas.dataset.ready="true";
    }
    return {step,resize,update};
  }
  return {enabled:()=>active,stop,mount,toggle,step:d=>current?.step(d)};
})();
