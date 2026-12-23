(()=>{
  // No postMessage, window or DOM input. The query is only a one-use channel
  // identity. The authorized worker sends the command through its own port.
  const ticket=location.search.slice(1);
  if(window===window.top||!/^[0-9a-f-]{36}$/.test(ticket))return;
  const port=chrome.runtime.connect({name:ticket});
  const read=async(msg:any)=>{
    port.onMessage.removeListener(read);
    if(!Shiling.hostAction(msg?.action))return;
    let result,error;
    try{
      if(!await chrome.permissions.contains({permissions:["nativeMessaging"]}))throw Error("not allowed");
      result=await chrome.runtime.sendNativeMessage(Shiling.gardenHost,{action:msg.action});
    }catch(e){error=String(e);}
    try{port.postMessage({result,error});}catch{/* requesting tab closed */}
  };
  port.onMessage.addListener(read);
})();
