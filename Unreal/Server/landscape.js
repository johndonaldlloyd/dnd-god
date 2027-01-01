"use strict";
// Authored encounter module. Coordinates are local to the art, never WebGL units.
const riverPort={
  art:"/district.webp",size:[530,662],gate:[222,523],
  joins:[[222,451],[287,417],[231,344],[226,475]],
  stops:[[146,397],[157,331],[256,448],[274,305]],
  guard:[326,213],ferry:[358,426],
  lamps:[[109,249],[177,231],[109,325],[296,187],[338,236],[354,370],[165,469],[279,469],[118,171]],
  bounds:{chapel:[[12,112],[175,112],[175,258],[12,258]],
    bridge:[[295,223],[460,56],[521,79],[321,240]],
    ferry:[[355,350],[443,282],[525,333],[525,424],[355,424]]},
  sites:{chapel:[148,282],bridge:[294,260],quay:[222,352],ferry:[333,422]},
  siteNames:{chapel:"Chapel",bridge:"Bridge",quay:"Quay",ferry:"Ferry house"},
  paving:[[125,285],[194,275],[271,243],[329,266],[316,286],[353,322],[321,374],[318,397],[350,425],[272,462],[241,489],[262,606],[189,606],[197,485],[92,418],[134,354],[109,312]],
};
function landmarkAt(port,[x,y]){
  for(const [key,rim] of Object.entries(port.bounds)){
    let inside=false;
    rim.forEach(([a,b],i)=>{
      const [c,d]=rim[(i+1)%rim.length];
      if((b>y)!==(d>y)&&x<(c-a)*(y-b)/(d-b)+a)inside=!inside;
    });
    if(inside)return key;
  }
}
// Seed inputs are identical for host and guest. Exclude turn, actor and camera.
const landscapes=[
  {port:riverPort,trees:["#173c38","#365047","#a53e1b","#ba6526","#e79a35"],soil:"#293e30",stone:"#896457",density:2},
  {port:riverPort,trees:["#592d33","#6b3128","#733628","#b33821","#d8772e"],soil:"#37262c",stone:"#754c45",density:3},
  {port:riverPort,trees:["#21404d","#265459","#487477","#6e9296","#acc4cf"],soil:"#49565e",stone:"#797e84",density:2}
];
function biomeFor(v){return landscapes[v.chapter?.region??v.region]||landscapes[0];}
function landscape(v,biome=biomeFor(v)){
  const {port}=biome;
  let seed=17;
  for(const ch of 'trail-v1/'+v.id+'/'+v.camp)seed=(Math.imul(seed,31)+ch.charCodeAt(0))>>>0;
  const rng=()=>((seed=(Math.imul(1664525,seed)+1013904223)>>>0)/4294967296);
  const [gx,gy]=port.gate,start=port.size[1]-32;
  const bend=(rng()<.5?-1:1)*(25+rng()*32),period=86+42*rng();
  const camp=start+300+Math.floor(rng()*60);
  const center=y=>gx+bend*Math.sin(Math.max(0,y-start)/period);
  const width=y=>y<start?32:y<start+80?54:y<camp-65?41:79;
  const at=(y,offset=0)=>[center(y)+offset,y];
  const council=[-1,1].map(side=>[at(camp,side*36),at(camp-40,side*20),at(camp+28,side*31)]);
  const rows=[];
  for(let y=start-12;y<camp+132;y+=12)rows.push({at:at(y),width:width(y)});
  return {biome,port,seed,center,width,rows,council,camp,exit:at(camp),end:camp+88,
    zones:[gy-46,start-30,camp-170,camp-65],tower:at(camp+112)};
}
