namespace Shiling {
  export const sites = [
    {id:"gpt",name:"ChatGPT",domain:"chatgpt.com"},
    {id:"gemini",name:"Gemini",domain:"gemini.google.com"},
    {id:"claude",name:"Claude",domain:"claude.ai"},
    {id:"deepseek",name:"DeepSeek",domain:"chat.deepseek.com"}
  ];
  export const origin=(domain:string)=>"https://"+domain+"/*";
  export const gardenHost="org.shiling.window_garden";
  export const hostAction=(action:unknown):action is string=>typeof action==="string"&&
    /^(chat|buddy|style|read|begin|seed[0-2]|prop[0-3]|feed|left|right)$/.test(action);
  export function grantFrames(parent:ShadowRoot|HTMLElement,signal?:AbortSignal){
    let frame:HTMLIFrameElement|undefined,timer=0,key="";
    function close(){clearTimeout(timer);frame?.remove();frame=undefined;key="";}
    function listen(msg:any,sender:any,reply:(ok:boolean)=>void){
      if(msg?.type!=="shiling-frame"||sender.id!==chrome.runtime.id||sender.tab||
         sender.url!==chrome.runtime.getURL("worker.js")||!/^[0-9a-f-]{36}$/.test(msg.token))return false;
      if(msg.close){if(key===msg.token)close();}
      else{
        close();key=msg.token;
        frame=document.createElement("iframe");frame.hidden=true;frame.tabIndex=-1;
        frame.style.cssText="display:none!important;width:0;height:0;border:0";
        frame.src=chrome.runtime.getURL("native.html?"+key);
        parent.appendChild(frame);timer=setTimeout(close,9000);
      }
      reply(true);return false;
    }
    chrome.runtime.onMessage.addListener(listen);
    signal?.addEventListener("abort",()=>{close();try{chrome.runtime.onMessage.removeListener(listen);}catch{}},{once:true});
  }
  export const buddySizes=[93,124,186,248,310],bubbleSizes=[13,15,17,20,22];
  export const buddyDefaults:BuddyPrefs={enabled:false,size:124,font:15,side:81,roam:true,voice:true,sleep:false};
  export function buddy(raw:any):BuddyPrefs{
    if(!raw)return {...buddyDefaults};
    return {enabled:raw.enabled===true,size:buddySizes.includes(raw.size)?raw.size:124,
      font:bubbleSizes.includes(raw.font)?raw.font:15,roam:raw.roam!==false,voice:raw.voice!==false,sleep:raw.sleep===true,
      side:Number.isInteger(raw.side)&&raw.side>=10&&raw.side<=90?raw.side:81};
  }
  export const defaults:UserPrefs = {theme:"auto",density:100,level:100,opacity:100,speed:100,
    color:"",interactive:true,corners:true,paused:false,fps:30,holidays:true,birthday:0,overrides:{},
    visitors:true,pasture:false,planted:0,fed:0,crop:0,prop:0,reverse:false};
  const known=(str:unknown)=>typeof str==="string"&&ShilingCatalog.themes.some(t=>t.key===str);
  const validInt=(x:unknown,min:number,max:number)=>typeof x==="number"&&Number.isInteger(x)&&x>=min&&x<=max;
  export function plot(raw:any):FarmState|null{
    if(!raw||!validInt(raw.planted,0,8640000000000000)||!validInt(raw.fed,0,8640000000000000)||
       !validInt(raw.crop,0,2)||!validInt(raw.prop,0,3)||typeof raw.reverse!=="boolean")return null;
    const {planted,fed,crop,prop,reverse}=raw;
    return {planted,fed,crop,prop,reverse};
  }
  export function visual(raw:any):VisualStyle {
    if(!raw||!known(raw.theme)&&raw.theme!=="auto"||!validInt(raw.density,0,200)||!validInt(raw.level,0,180)||
       !validInt(raw.speed,20,200)||!validInt(raw.opacity,20,100)||typeof raw.color!=="string"||!/^([0-9a-f]{6})?$/i.test(raw.color)||
       typeof raw.interactive!=="boolean"||typeof raw.corners!=="boolean") throw Error("无效的主题参数");
    const {theme,density,level,speed,opacity,color,interactive,corners}=raw;
    return {theme,density,level,speed,opacity,color,interactive,corners};
  }
  export function normalize(raw:any):UserPrefs {
    const safe={...defaults,overrides:{} as Record<string,string>};
    if(!raw)return safe;
    try{Object.assign(safe,visual(raw));}catch{}
    safe.paused=raw.paused===true;
    safe.visitors=raw.visitors!==false;
    safe.pasture=raw.pasture===true;
    safe.planted=validInt(raw.planted,0,8640000000000000)?raw.planted:0;
    safe.fed=validInt(raw.fed,0,8640000000000000)?raw.fed:0;
    safe.crop=validInt(raw.crop,0,2)?raw.crop:0;
    safe.prop=validInt(raw.prop,0,3)?raw.prop:0;
    safe.reverse=raw.reverse===true;
    safe.fps=[0,15,30,60].includes(raw.fps)?raw.fps:30;
    safe.holidays=raw.holidays!==false;
    safe.birthday=validInt(raw.birthday,0,1231)?raw.birthday:0;
    for(const site of sites)if(known(raw.overrides?.[site.id]))safe.overrides[site.id]=raw.overrides[site.id];
    return safe;
  }
  export function index(p:UserPrefs,id="",d=new Date()):number{
    const key=p.overrides[id]||p.theme;
    const fixed=ShilingCatalog.themes.findIndex(t=>t.key===key);
    if(fixed>=0)return fixed;
    const row=ShilingCatalog.dates[Math.max(2000,Math.min(2100,d.getFullYear()))];
    const md=(d.getMonth()+1)*100+d.getDate();
    if(p.holidays){
      if(p.birthday===md)return 39;
      for(let i=24;i<36;i++)if(row[i]===md)return i+5;
    }
    let term=21;
    for(let j=0;j<24;j++){
      const i=(j+22)%24;
      if(row[i]<=md)term=i;
    }
    return term;
  }
  export function hasStory(p:UserPrefs){
    if(p.pasture)return true;
    const i=index(p),kind=ShilingCatalog.themes[i].kind;
    return (p.corners&&(i>=29||["rain","firefly","petal","maple","leaf"].includes(kind)))||
      (p.visitors&&["snow","lanternsnow","rain","moon","firefly"].includes(kind));
  }
  export function preset(p:UserPrefs){
    const row=ShilingCatalog.themes[index(p)];
    return {format:"shiling-1",name:row.name,...visual(p),theme:row.key};
  }
  export function readPreset(data:any){
    if(!data||data.format!=="shiling-1"||!known(data.theme)||Object.keys(data).length!==10||
        typeof data.name!=="string"||data.name.length>32||/[\u0000-\u001f]/.test(data.name))throw Error("无效的时令主题");
    return visual(data);
  }
}
