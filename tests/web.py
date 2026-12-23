"""Local, isolated Chromium. The fixtures never load a production page or sign in."""
import json, os, pathlib, sys, time, shutil, tempfile, struct, subprocess
from playwright.sync_api import sync_playwright
base=pathlib.Path.cwd()
dest=base/'build/review'
dest.mkdir(exist_ok=True,parents=True)
original=pathlib.Path(sys.argv[1] if len(sys.argv)>1 else "build/desktop/preview/网页扩展").resolve()
root=pathlib.Path(tempfile.mkdtemp(prefix="web-",dir=base/"tmp"))
granted="--fixture-grants" in sys.argv
link_fixture="--fixture-link" in sys.argv
if link_fixture and not granted:raise ValueError("use --fixture-link only with --fixture-grants")
extension=original
if granted:
    extension=root/"extension"
    shutil.copytree(original,extension)
    manifest=json.loads((extension/"manifest.json").read_text("utf-8"))
    manifest["host_permissions"]=manifest.pop("optional_host_permissions")
    if link_fixture and "--first-grant" not in sys.argv:manifest["permissions"]+=manifest.pop("optional_permissions")
    (extension/"manifest.json").write_text(json.dumps(manifest),"utf-8")
domains=[
    ("gpt","chatgpt.com",'<form><div class="box" id="composer-background"><div id="prompt-textarea" contenteditable="true"></div><button>↑</button></div></form>',79,42),
    ("gemini","gemini.google.com",'<div class="box input-area-container"><rich-textarea><div class="ql-editor" contenteditable="true" role="textbox"></div></rich-textarea><button>↑</button></div>',83,48),
    ("claude","claude.ai",'<fieldset><div class="box" data-testid="chat-input-container"><div data-testid="chat-input" contenteditable="true" class="ProseMirror"></div><button>↑</button></div></fieldset>',120,23),
    ("deepseek","chat.deepseek.com",'<div class="box"><textarea id="chat-input" rows="2"></textarea><button>↑</button></div>',136,27)
]
def fixture(settings):
    key,host,body,height,radius=settings
    return """<!doctype html><html lang="zh"><head><meta charset="utf-8">
<meta http-equiv="Content-Security-Policy" content="default-src 'none';style-src 'unsafe-inline'">
<style>
body{background:#f5f7f8;color:#41505a;margin:0;min-height:100vh;font-family:"Microsoft YaHei UI",sans-serif}
aside{display:none}main {position:absolute;inset:45%% 0 auto}fieldset,form{border:none;padding:0;margin:0;min-width:0}
.box{width:min(760px,83vw);height:%dpx;box-sizing:border-box;background:white;border:1px solid #dadee0;box-shadow:0 5px 16px #20354308;border-radius:%dpx;position:relative;margin:auto;padding:16px 53px;display:flex;align-items:center;gap:12px}
rich-textarea{display:block;width:100%%}
[contenteditable],textarea{outline:none;display:block;background:white;resize:none;border:0;min-height:24px;font:16px/24px sans-serif;width:100%%;color:#40515a}
button{position:absolute;right:18px;bottom:16px;width:35px;height:35px;border-radius:50%%;background:#233d55;color:white;font:20px sans-serif;border:none}
dialog{width:200px}
</style></head><body><aside><textarea></textarea></aside><main>"""%(height,radius)+body+"</main><dialog>本地测试</dialog></body></html>"
if link_fixture:
    # The real Chromium transport must reject invalid call signatures. Never
    # register over the user's host, or touch a user's active installation.
    import uuid,winreg
    host_name="org.shiling.test_"+uuid.uuid4().hex
    script=extension/"common.js"
    script.write_text(script.read_text("utf8").replace("org.shiling.window_garden",host_name),"utf8")
    key=r"Software\Google\Chrome\NativeMessagingHosts"+"\\"+host_name
registered=None
def connected_host(worker_id):
    global registered
    desktop=root/"桌面试种"
    runtime=desktop/"runtime"
    runtime.mkdir(parents=True)
    host=runtime/"GardenLink.exe"
    src=root/"PlotLink.cs"
    src.write_text((base/"link/PlotLink.cs").read_text("utf8").replace("org.shiling.window_garden",host_name),"utf8")
    compiler=pathlib.Path(os.environ["WINDIR"])/"Microsoft.NET/Framework64/v4.0.30319/csc.exe"
    subprocess.run([str(compiler),"/nologo","/codepage:65001","/platform:x64","/define:QA","/utf8output","/win32manifest:"+str(base/"desktop/desktop.manifest"),"/target:exe","/out:"+str(host),"/r:System.Web.Extensions.dll",str(base/"panel/State.cs"),str(base/"link/Host.cs"),str(src)],check=True)
    origin=f"chrome-extension://{worker_id}/"
    manifest=dict(name=host_name,description="时令 · 共享窗沿牧场",type="stdio",
                  path=str(host),allowed_origins=[origin])
    (desktop/"牧场连接.json").write_text(json.dumps(manifest,ensure_ascii=False,separators=(",",":")),"utf-8")
    config=desktop/"settings.ini"
    config.write_text(f"crop=1\nprop=2\ntheme=snow\nplanted={int(time.time()*1000)-3000000}\nbuddyFont=20\nbuddySize=248\nbuddySide=19\n","utf-8")
    with winreg.CreateKey(winreg.HKEY_CURRENT_USER,key) as k:
        assert winreg.QueryInfoKey(k)[0:2]==(0,0)
        path=str(desktop/"牧场连接.json")
        winreg.SetValueEx(k,None,0,winreg.REG_SZ,path)
        registered=path
    return config
def run():
    with sync_playwright() as pw:
        ctx=pw.chromium.launch_persistent_context(str(root/"profile"),channel="chromium",headless=True,locale="zh-CN",
            viewport={"width":1040,"height":700},args=["--disable-extensions-except="+str(extension),"--load-extension="+str(extension),"--disable-background-networking"])
        ctx.set_default_timeout(5500)
        ctx.route("https://**/*",lambda r: r.fulfill(status=200,content_type="text/html; charset=utf-8",
            body=fixture(next(s for s in domains if s[1] in r.request.url))) if any(s[1] in r.request.url for s in domains) else r.abort())
        worker=ctx.service_workers[0] if ctx.service_workers else ctx.wait_for_event("serviceworker")
        worker_id=worker.url.split("/")[2];url="chrome-extension://"+worker_id+"/popup.html"
        popup=ctx.new_page();errors=[]
        popup.on("console",lambda msg:print("Popup:",msg.text) if msg.type=="error" else None)
        popup.on("pageerror",lambda err: errors.append(str(err)))
        popup.goto(url)
        popup.wait_for_selector("#name:not(:empty)")
        popup.wait_for_timeout(500)
        def shot(name):
            popup.locator("body").screenshot(path=dest/(name+".png"))
        print("popup",popup.locator("#info").text_content(),popup.locator("#name").text_content(),flush=True)
        if not link_fixture:
            assert "nativeMessaging" not in worker.evaluate("chrome.permissions.getAll()")["permissions"]
        if granted:
            def local():
                return popup.evaluate("async()=> (await chrome.storage.local.get('prefs')).prefs")
            popup.locator("[data-tab=life]").click()
            popup.select_option("#theme","snow")
            popup.locator("#replay").click()
            popup.select_option("#crop",index=2)
            popup.select_option("#prop",index=1)
            popup.locator("#reverse").click()
            assert popup.locator("#crop").evaluate("e=>e.selectedIndex")==2
            popup.locator("#plant").click()
            popup.wait_for_function("document.querySelector('#name').textContent==='窗沿牧场'")
            popup.locator("#feed").click()
            seed=local()
            assert seed['fed']>=seed['planted']>0 and seed['crop']==2 and seed['prop']==1 and seed['reverse']
            shot("extension-link")
            bounds=popup.evaluate("({h:document.body.getBoundingClientRect().height,w:document.body.scrollWidth})")
            assert bounds['h']<=600 and bounds['w']<=362,bounds
            popup.reload()
            popup.wait_for_function("document.querySelector('#name').textContent==='窗沿牧场'")
            popup.locator("[data-tab=life]").click()
            assert local()==seed
            popup.evaluate("async p=>chrome.storage.local.set({prefs:{...p,planted:Date.now()-90000000,fed:0}})",seed)
            popup.reload()
            popup.wait_for_function("document.querySelector('#grow').textContent.includes('开花了')")
            popup.locator("[data-tab=life]").click()
            popup.wait_for_timeout(240)
            shot("extension-pasture")
            saved=local()
            assert saved["planted"]<seed["planted"] and saved["fed"]==0
            if link_fixture:
                popup.locator("#link").click()
                popup.locator("#linkHelp.warning").wait_for()
                assert "找不到" in popup.locator("#linkHelp").text_content()
                config=connected_host(worker_id)
                popup.locator("#link").click()
                popup.locator("#link",has_text="断开").wait_for()
                popup.locator("[data-tab=buddy]").click()
                popup.click("#useStyle")
                popup.locator("#buddyHelp",has_text="已套用").wait_for()
                assert popup.input_value("#petFont")=="20" and popup.input_value("#petSize")=="248" and popup.input_value("#petSide")=="19"
                popup.click("#chat")
                popup.locator("#buddyHelp",has_text="请先启动").wait_for()
                popup.locator("[data-tab=life]").click()
                def shared_is(key,value):
                    for i in range(50):
                        plot=worker.evaluate("async()=> (await chrome.storage.local.get('sharedPlot')).sharedPlot")
                        if plot and (plot[key]==value if value is not None else plot[key]>0):return
                        popup.wait_for_timeout(100)
                    raise AssertionError((key,value,plot))
                assert popup.locator("#crop").evaluate("e=>e.selectedIndex")==1
                popup.select_option("#crop",index=0)
                popup.locator("#plant").click()
                popup.locator("#feed").click()
                shared_is("fed",None)
                popup.select_option("#prop",index=3)
                shared_is("prop",3)
                assert local()==saved
                # Verify browser edits reached the desktop profile. Change the same
                # fields outside the browser, then focus a connected site.
                state=dict(x.split("=",1) for x in config.read_text("utf-8").splitlines())
                assert state["theme"]=="snow" and state["crop"]=="0" and state["prop"]=="3" and int(state["fed"])>0
                state.update(crop="2",prop="1",reverse="1")
                config.write_text("".join(f"{k}={v}\n" for k,v in state.items()),"utf-8")
                popup.wait_for_timeout(750)
                returning=ctx.new_page()
                returning.goto("https://chatgpt.com/")
                returning.wait_for_selector("[data-shiling]")
                for attempt in range(18):
                    if worker.evaluate("async()=> (await chrome.storage.local.get('sharedPlot')).sharedPlot.reverse"):break
                    returning.wait_for_timeout(100)
                changed=worker.evaluate("async()=> (await chrome.storage.local.get('sharedPlot')).sharedPlot")
                assert changed["reverse"] and changed["crop"]==2 and changed["prop"]==1,changed
                returning.close()
                popup.bring_to_front()
                popup.locator("#link").click()
                popup.locator("#link",has_text="连接").wait_for()
                assert local()==saved
                assert popup.locator("#crop").evaluate("e=>e.selectedIndex")==2
                print('Browser + Windows stdio host, split profiles and round trip edits OK')
            popup.select_option("#theme","snow")
            assert not local()['pasture'] and local()['planted']==saved['planted']
            popup.locator("#visitors").click()
            assert not local()["visitors"]
            popup.locator("#visitors").click()
            popup.locator("[data-tab=sites]").click()
            print("Web plant, reload, maturity, props, feed and restore OK")
        if not granted:
            assert not popup.locator("#gpt").is_checked()
            shot("extension-empty")
            popup.locator("#gpt").click()
            popup.wait_for_timeout(600)
            result=worker.evaluate("chrome.permissions.getAll()")
            print("Grant check",result,flush=True)
            if not result["origins"]:
                assert not worker.evaluate("chrome.scripting.getRegisteredContentScripts()")
                ctx.close()
                print("Optional origin not granted in headless browser. Run fixture-grants for loaded pages.")
                return
            for k in ("gemini","claude","deepseek"):
                popup.locator("#"+k).click()
                popup.wait_for_timeout(300)
        else:
            popup.wait_for_selector("#gpt:checked")
        popup.select_option("#theme","snow")
        popup.wait_for_timeout(400)
        shot("extension")
        popup.locator("[data-tab=motion]").click()
        popup.wait_for_timeout(300)
        shot("extension-motion")
        popup.emulate_media(color_scheme="dark",reduced_motion="reduce")
        popup.wait_for_timeout(200)
        shot("extension-dark")
        popup.emulate_media(color_scheme="light",reduced_motion="no-preference")
        print("styles",popup.evaluate("chrome.storage.local.get()"),flush=True)
        regs=worker.evaluate("chrome.scripting.getRegisteredContentScripts()")
        assert len(regs)==4,regs
        for key,host,_,_,_ in domains:
            page=ctx.new_page()
            page.on("pageerror",lambda err:errors.append(str(err)))
            page.on("console",lambda m:print(m.text) if m.type=="error" else None)
            sess=ctx.new_cdp_session(page)
            isolated=[]
            sess.on('Runtime.exceptionThrown',lambda e:print("Runtime",str(e)[:1000]))
            sess.on('Runtime.executionContextCreated',lambda e:isolated.append(e["context"]))
            sess.send("Runtime.enable")
            page.goto("https://"+host+"/")
            page.wait_for_selector("[data-shiling]")
            page.wait_for_timeout(500)
            sess.send("DOM.enable")
            def canvas():
                doc=sess.send("DOM.getDocument",{"depth":-1,"pierce":True})
                def lookup(o):
                    if o["nodeName"]=="CANVAS":return o
                    for k in ("children","shadowRoots"):
                        for child in o.get(k,[]):
                            r=lookup(child)
                            if r:return r
                return lookup(doc["root"])
            def check():
                c=canvas()
                assert c
                quad=sess.send("DOM.getBoxModel",{"nodeId":c["nodeId"]})["model"]["border"]
                rect=page.locator(".box").bounding_box()
                assert abs(quad[0]+12-rect["x"])<1 and abs(quad[1]+110-rect["y"])<1 and abs(quad[5]-16-rect["y"]-rect["height"])<1,(quad,rect)
                assert abs(quad[2]-quad[0]-24-rect["width"])<1
                return rect
            def capture(name=None):
                r=check()
                clip={"x":r["x"]-12,"y":r["y"]-110,"width":r["width"]+24,"height":r["height"]+126}
                data=page.screenshot(clip=clip)
                if name:(dest/(name+".png")).write_bytes(data)
                return data
            first=capture("fixture-"+key)
            page.wait_for_timeout(270)
            if first==capture():
                print("inert",canvas()["attributes"])
                for context in isolated:
                    if not context["origin"].startswith("chrome-extension:"):continue
                    print("Isolated state",sess.send("Runtime.evaluate",{"contextId":context["id"],"expression":"[typeof Shiling,typeof ShilingScene,typeof ShilingCatalog,document.hidden,matchMedia('(prefers-reduced-motion: reduce)').matches,typeof __shilingV1]", "returnByValue":True}))
                    c=canvas()
                    obj=sess.send('DOM.resolveNode',{'nodeId':c['nodeId'],'executionContextId':context['id']})
                    print('Pixels',sess.send('Runtime.callFunctionOn',dict(objectId=obj['object']['objectId'],functionDeclaration="function(){return [this.toDataURL().length,this.getContext('2d').getImageData(0,0,760,189).data.filter(n=>n>0).length]}",returnByValue=True)))
                raise AssertionError("Animation did not advance")
            entry=page.locator(".box [contenteditable], .box textarea")
            entry.click();entry.fill("只在本地测试，边缘保持可点。")
            page.locator(".box").evaluate("e=>{e.style.height='165px'; e.style.width='590px';e.style.marginLeft='38px'}")
            page.wait_for_timeout(450);check()
            page.evaluate("document.querySelector('dialog').showModal()")
            page.wait_for_timeout(500)
            c=canvas()
            assert c and "display: none" in str(c["attributes"]),str(c["attributes"])
            page.evaluate("document.querySelector('dialog').close()")
            page.wait_for_timeout(500)
            page.locator("main").evaluate("e=>{let b=e.cloneNode(true);e.replaceWith(b);b.style.top='69%'}")
            page.wait_for_timeout(550);check()
            page.emulate_media(reduced_motion="reduce")
            page.wait_for_timeout(300)
            a=capture()
            page.wait_for_timeout(340)
            assert a==capture(),"Reduced motion moved"
            standard=worker.evaluate("async()=> (await chrome.storage.local.get('prefs')).prefs")
            worker.evaluate("async p => chrome.storage.local.set({prefs:{...p,pasture:true}})",standard)
            page.wait_for_timeout(240)
            farm=capture("fixture-farm-"+key)
            assert farm!=a
            page.wait_for_timeout(240)
            assert farm==capture(),"Static farm moved"
            assert page.locator(".box button").evaluate("el=>{const r=el.getBoundingClientRect();return document.elementFromPoint(r.x+5,r.y+5)===el}")
            worker.evaluate("async p => chrome.storage.local.set({prefs:{...p,paused:true}})",standard)
            page.wait_for_timeout(160)
            assert "display: none" in str(canvas()["attributes"])
            worker.evaluate("async p => chrome.storage.local.set({prefs:{...p,overrides:{"+key+":'sakura'}}})",standard)
            page.wait_for_timeout(360)
            assert a!=capture(),"site theme did not change"
            worker.evaluate("async p => chrome.storage.local.set({prefs:p})",standard)
            page.wait_for_timeout(230)
            assert a==capture(),"restored preset was not deterministic"
            worker.evaluate("async()=>chrome.storage.local.set({allowed:[]})")
            page.wait_for_selector("[data-shiling]",state="detached")
            worker.evaluate("async()=>chrome.storage.local.set({allowed:['gpt','gemini','claude','deepseek']})")
            print("OK",key,flush=True)
            page.close()
        popup.locator("[data-tab=sites]").click()
        output=base/"tmp"/"qa-panel"
        if output.exists() and list(output.glob('*/saved.json')):
            saved=max(output.glob('*/saved.json'),key=lambda f:f.stat().st_mtime)
            popup.locator("#file").set_input_files(saved)
            popup.wait_for_function("document.querySelector('#info').textContent.includes('请选择')")
            valid=json.loads(saved.read_text(encoding="utf-8"))
            valid.update(density=80,theme='tide',name='浅海')
            popup.locator("#file").set_input_files({"name":"theme.json","mimeType":"application/json","buffer":json.dumps(valid).encode()})
            popup.wait_for_function("document.querySelector('#name').textContent==='浅海'")
            with popup.expect_download() as job:
                popup.locator('#export').click()
            export=job.value
            export.save_as(root/'roundtrip.json')
            assert json.loads((root/'roundtrip.json').read_text("utf-8"))==valid
            print("Desktop theme import and JSON export OK")
        if not granted:
            popup.locator("#gpt").click();popup.wait_for_timeout(550)
            assert len(worker.evaluate("chrome.scripting.getRegisteredContentScripts()"))==3
        assert not errors,errors
        ctx.close()
        print("OK browser")
def unregister_test_host():
    if registered:
        with winreg.OpenKey(winreg.HKEY_CURRENT_USER,key) as k:
            assert winreg.QueryValueEx(k,None)[0]==registered
        winreg.DeleteKey(winreg.HKEY_CURRENT_USER,key)
if __name__=="__main__":
    try:
        run()
    finally:
        unregister_test_host()
