importScripts("common.js");
(()=>{
  const scripts=["catalog.js","shared.js","common.js","paint.js","buddy.js","content.js"];
  type Site=typeof Shiling.sites[number];
  const matches=(s:Site)=>[Shiling.origin(s.domain)];
  const key=(s:Site)=>"shiling-"+s.id;
  async function reconcile(activate=false){
    const allowed:string[]=[];
    const registered=await chrome.scripting.getRegisteredContentScripts();
    const grants=await chrome.permissions.getAll();
    for(const site of Shiling.sites){
      const id=key(site),urls=matches(site);
      const exists=registered.some((r:any)=>r.id===id);
      if(grants.origins?.includes(urls[0])){
        if(!exists)await chrome.scripting.registerContentScripts([{id,matches:urls,js:scripts,runAt:"document_idle",persistAcrossSessions:true}]);
        else if(registered.find((r:any)=>r.id===id)?.js?.join(",")!==scripts.join(","))
          await chrome.scripting.updateContentScripts([{id,js:scripts}]);
        allowed.push(site.id);
      }else if(exists)await chrome.scripting.unregisterContentScripts({ids:[id]});
    }
    await chrome.storage.local.set({allowed});
    if(activate){
      for(const site of Shiling.sites.filter(s=>allowed.includes(s.id))){
        const tabs=await chrome.tabs.query({url:matches(site)});
        for(const tab of tabs)if(tab.id&&!tab.discarded&&tab.status==="complete"){
          try{await chrome.scripting.executeScript({target:{tabId:tab.id},files:scripts});}catch{}
        }
      }
    }
    return allowed;
  }
  let jobs=Promise.resolve<string[]>([]);
  function queue(active=false){jobs=jobs.catch(()=>[]).then(()=>reconcile(active));return jobs;}
  chrome.runtime.onInstalled.addListener(()=>void queue(true));
  chrome.runtime.onStartup.addListener(()=>void queue());
  chrome.permissions.onRemoved.addListener((p:any)=>{
    if(p.origins?.length)void queue();
    if(p.permissions?.includes("nativeMessaging"))void chrome.storage.local.remove("sharedPlot");
  });
  chrome.permissions.onAdded.addListener((p:any)=>{if(p.origins?.length)void queue(true);});
  let gardenQueue=Promise.resolve<any>(null);
  let lastCheck=0;
  // Chromium may grant nativeMessaging without adding its functions to an
  // already active worker. Serve just that session through one short-lived
  // extension frame, requested by this worker. No tab or extension reload.
  async function newlyGranted(action:string,sender:any,popup:boolean){
    const token=crypto.randomUUID(),name="native.html?"+token;
    const notify=(close:boolean)=>{
      const msg={type:"shiling-frame",token,close};
      return popup?chrome.runtime.sendMessage(msg):
        chrome.tabs.sendMessage(sender.tab.id,msg,{documentId:sender.documentId});
    };
    let binding:any,timer=0,bindingCleanup:()=>void=()=>{};
    try{
      return await new Promise<any>((resolve,reject)=>{
        const read=(port:any)=>{
          const from=port.sender;
          if(port.name!==token||from?.id!==chrome.runtime.id||from.url!==chrome.runtime.getURL(name)||
             from.tab?.id!==sender.tab?.id)return;
          chrome.runtime.onConnect.removeListener(read);
          binding=port;
          port.onDisconnect.addListener(()=>reject(Error("disconnected")));
          port.onMessage.addListener((msg:any)=>msg?.error?reject(Error(msg.error)):resolve(msg?.result));
          port.postMessage({action});
        };
        chrome.runtime.onConnect.addListener(read);
        bindingCleanup=()=>chrome.runtime.onConnect.removeListener(read);
        timer=setTimeout(()=>reject(Error("disconnected")),7500);
        notify(false).then((ok:boolean)=>{if(!ok)reject(Error("disconnected"));},reject);
      });
    }finally{
      clearTimeout(timer);bindingCleanup();
      binding?.disconnect();
      await notify(true).catch(()=>{});
    }
  }
  function failure(err:unknown){
    const msg=String(err);
    if(/not found|not registered/i.test(msg))return "找不到时令连接程序。到桌面「窗沿牧场」允许当前扩展 ID。";
    if(/forbidden|not allowed/i.test(msg))return "这个扩展 ID 尚未获准。请复制 ID，在桌面端重新配对。";
    if(/exited|failed to start|communicat|disconnected/i.test(msg))return "连接程序没有正常响应。请检查时令目录是否移动，桌面与扩展是否为同一版。";
    if(/signature/i.test(msg))return "连接接口版本不一致。请在扩展管理页重新加载时令。";
    return "桌面连接暂时不可用。请检查本机通信权限，再重试。";
  }
  async function garden(action:string,sender:any,popup:boolean){
    if(action==="disconnect"){
      await chrome.storage.local.remove("sharedPlot");
      // Even an administrator-managed grant need not keep the two plots linked.
      await chrome.permissions.remove({permissions:["nativeMessaging"]}).catch(()=>false);
      return {disconnected:true};
    }
    const command=action==="connect"?"read":action;
    if(!Shiling.hostAction(command))return {error:true};
    const cached=Shiling.plot((await chrome.storage.local.get("sharedPlot")).sharedPlot);
    if(!cached&&action!=="connect")return {error:"先在扩展「窗沿」连接桌面，即可打开时令。"};
    if(!await chrome.permissions.contains({permissions:["nativeMessaging"]}))return {error:"浏览器尚未授权本机通信，请再次连接。"};
    if(action==="read"&&Date.now()-lastCheck<650)return {plot:cached};
    // Send a JSON object with one fixed command. Never forward the page URL,
    // layout, editor events, keys, typed text or clipboard to the host.
    let result;
    try{
      result=typeof chrome.runtime.sendNativeMessage==="function"
        ?await chrome.runtime.sendNativeMessage(Shiling.gardenHost,{action:command})
        :await newlyGranted(command,sender,popup);
    }catch(e){return {error:failure(e)};}
    if(action==="chat"||action==="buddy")return result?.opened?{opened:true}:{error:"请先启动已连接的时令，再试一次。"};
    if(action==="style"){
      if(!buddyStyle(result))return {error:"未收到尺寸设置。请更新桌面端后重试。"};
      return {style:{font:result.font,size:result.size,side:result.side}};
    }
    const plot=Shiling.plot(result);
    if(!plot)return {error:"未收到有效数据。请使用同一版时令和网页扩展。"};
    if(!await chrome.permissions.contains({permissions:["nativeMessaging"]}))return {error:true};
    if(JSON.stringify(cached)!==JSON.stringify(plot))await chrome.storage.local.set({sharedPlot:plot});
    lastCheck=Date.now();
    return {plot};
  }
  function buddyStyle(result:any){
    return result&&Shiling.buddySizes.includes(result.size)&&Shiling.bubbleSizes.includes(result.font)&&
      Number.isInteger(result.side)&&result.side>=10&&result.side<=90;
  }
  chrome.runtime.onMessage.addListener((msg:any,sender:any,reply:(r:any)=>void)=>{
    if(sender.id!==chrome.runtime.id)return false;
    const popup=sender.url===chrome.runtime.getURL("popup.html");
    if(msg?.type==="garden"){
      const visibleSite=sender.tab?.active&&Shiling.sites.some(s=>sender.origin==="https://"+s.domain);
      if(typeof msg.action!=="string"||!popup&&(!visibleSite||sender.frameId!==0||!["read","chat","buddy"].includes(msg.action)))return false;
      gardenQueue=gardenQueue.catch(()=>null).then(()=>garden(msg.action,sender,popup));
      gardenQueue.then(data=>reply(popup||msg.action!=="read"?data:{}),()=>reply({error:true}));
      return true;
    }
    if(!popup||msg?.type!=="sites")return false;
    queue().then(allowed=>reply({allowed}),()=>reply({error:true}));
    return true;
  });
})();
