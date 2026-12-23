"""Regression for a floating quota panel, tooltips and overlapping menus.
Only synthetic local pages in an isolated Chromium profile; never a signed-in site.
"""
import json
from pathlib import Path
import sys, tempfile, shutil
from playwright.sync_api import sync_playwright

base=Path.cwd()
screens=base/"build"/"review"
screens.mkdir(exist_ok=True,parents=True)
old="--baseline" in sys.argv
original=Path(sys.argv[1]).resolve()
profile=Path(tempfile.mkdtemp(prefix="overlap-",dir=base/"tmp"))
extension=profile/"extension"
shutil.copytree(original,extension)
manifest=json.loads((extension/"manifest.json").read_text(encoding="utf8"))
manifest["host_permissions"]=manifest.pop("optional_host_permissions")
(extension/"manifest.json").write_text(json.dumps(manifest),"utf8")

fixture="""<!doctype html><html lang=zh><meta charset=utf-8>
<meta http-equiv="Content-Security-Policy" content="default-src 'none';style-src 'unsafe-inline'">
<style>
*{box-sizing:border-box}
body{margin:0;background:#fcfcfc;color:#161616;font:16px/1.35 'Microsoft YaHei UI',sans-serif}
main{position:absolute;top:168px;left:184px;z-index:8}
#composer-background{position:relative;width:792px;height:148px;border-radius:34px;border:1px solid #ddd;background:white;box-shadow:0 5px 15px #0913240a;padding:22px}
#prompt-textarea{width:100%;min-height:48px;outline:none}
footer{display:flex;align-items:center;justify-content:space-between}
button{font:inherit;border:none;border-radius:50%;color:white;background:#2b62c0;width:44px;height:44px}
svg{vertical-align:middle}
.hint{position:absolute;right:144px;bottom:30px;font-size:20px}
.hint span{color:#8035c2}
#launcher{position:fixed;z-index:10;left:34px;top:266px;width:246px;height:45px}
#launcher b{display:block;margin:7px;border:2px solid #777;border-radius:50%;width:25px;height:25px}
#quota{background:white;position:fixed;left:72px;top:143px;width:340px;height:184px;padding:15px 17px;border:1px solid #ddd;border-radius:19px;box-shadow:0 7px 18px #09132410;z-index:12}
#quota div{display:flex;justify-content:space-between;padding:8px 0}
#quota .title{color:#626a74;padding:0 0 12px;border-bottom:1px solid #e6e6e6}
#quota .foot{margin-top:7px;padding-top:12px;border-top:1px solid #eee}
#launcher.hover #quota {display:none}
#launcher.hover:hover #quota {display:block}
#overlay{position:absolute;left:270px;top:150px;background:#f6fbff;color:#087578;padding:12px;width:300px;height:54px;border-radius:14px;border:1px solid #ddd;pointer-events:none}
</style>
<body><main><form><div id=composer-background><div id=prompt-textarea contenteditable=true></div><footer>
<svg width=26 height=26 viewBox="0 0 24 24"><path d="M4 12h16M12 4v16" stroke="#222" stroke-width="1.5"/></svg>
<div class=hint>选择模型　<span>Pro</span></div>
<button type="button" aria-label="发送"><svg width=20 height=20 viewBox="0 0 24 24"><path d="M12 20V4M5 11l7-7 7 7" stroke="white" stroke-width="2" fill="none"/></svg></button>
</footer></div></form></main>
<section id=launcher><b></b><div id=quota><div class=title>额度来源　我的 Pro 套餐</div><div>每周限额<span>剩余 86%</span></div>
<div>额度<span>额度　974</span></div><div class=foot>管理用量</div></div></section></body></html>"""

def run(scale):
    with sync_playwright() as pw:
        ctx=pw.chromium.launch_persistent_context(str(profile/("chrome-"+str(scale))),channel="chromium",
            headless=True,locale="zh-CN",viewport={"width":1024,"height":460},device_scale_factor=scale,
            args=["--disable-extensions-except="+str(extension),"--load-extension="+str(extension),"--disable-background-networking"])
        try:
            ctx.set_default_timeout(5000)
            ctx.route("https://**/*",lambda r:r.fulfill(content_type="text/html; charset=utf-8",body=fixture)
                      if r.request.url=="https://chatgpt.com/" else r.abort())
            worker=ctx.service_workers[0] if ctx.service_workers else ctx.wait_for_event("serviceworker")
            for _ in range(25):
                if len(worker.evaluate("chrome.scripting.getRegisteredContentScripts()"))==4:break
                ctx.pages[0].wait_for_timeout(100)
            assert len(worker.evaluate("chrome.scripting.getRegisteredContentScripts()"))==4
            worker.evaluate("chrome.storage.local.set({prefs:{theme:'dongzhi',density:148,level:120,opacity:100}})")
            page=ctx.new_page()
            errors=[]
            page.on("pageerror",lambda e:errors.append(str(e)))
            page.emulate_media(reduced_motion="reduce")
            page.goto("https://chatgpt.com/")
            page.wait_for_selector("[data-shiling]")
            page.wait_for_timeout(480)
            page.evaluate("window.quota=document.querySelector('#quota');window.launcher=document.querySelector('#launcher');window.fx=document.querySelector('[data-shiling]')")
            def setcss(js,ms=105):
                page.evaluate(js)
                page.wait_for_timeout(ms)
            def clip(x,y,w,h):
                return {"x":x,"y":y,"width":w,"height":h}
            def snap(box):return page.screenshot(clip=box)
            left=clip(97,149,302,166)
            right=clip(661,78,303,211)
            total=clip(18,50,986,301)
            def compare(box,covered=True):
                visible=snap(box)
                page.evaluate("fx.style.setProperty('opacity','0','important')")
                plain=snap(box)
                page.evaluate("fx.style.removeProperty('opacity')")
                return (visible==plain)==covered
            def assert_local(box):
                assert compare(box),"overlay visible over a sheet"
                assert compare(right,False),"uncovered edge lost"
            if scale==1:
                (screens/("overlap-before.png" if old else "overlap-after.png")).write_bytes(snap(total))
            if old:
                assert not compare(left),"baseline should reproduce the original failure"
                print("Confirmed original overlay crossed quota popup")
                return
            assert page.evaluate("document.elementFromPoint(312,186).closest('#quota')===quota"),"the actual page must put the popup on top"
            assert_local(left)
            # Same z-order as the composer (a side panel or a low-level portal).
            setcss("launcher.style.zIndex='9';quota.style.zIndex='auto';")
            assert_local(left)
            setcss("quota.style.display='none'")
            assert compare(left,False),"uncovered left side did not return"
            # Hover-only opening and closing with no DOM insertion.
            setcss("launcher.className='hover';quota.style.display=''")
            page.mouse.move(46,284)
            page.wait_for_timeout(105)
            assert_local(left)
            page.mouse.move(998,408)
            page.wait_for_timeout(120)
            assert compare(left,False),"hover mask was not cleared"
            setcss("launcher.className='';quota.style.right='auto';quota.style.left='205px';quota.style.width='245px'")
            assert_local(clip(217,154,220,137))
            # Two overlapping masks, one has pointer-events:none.
            setcss("""()=>{let n=document.createElement('div');n.id='overlay';n.setAttribute('role','tooltip');
                   n.textContent='选择可用模型'; document.body.append(n)}""")
            assert_local(clip(300,155,126,42))
            assert_local(clip(454,155,100,42))
            setcss("document.querySelector('#overlay').remove();launcher.remove()")
            assert compare(clip(300,155,218,35),False)
            # A floating child of the composer, then move and close it.
            setcss("""()=>{quota.style.cssText='position:absolute;top:-48px;left:110px;width:244px;height:181px;z-index:0';
                quota.setAttribute('role','menu');document.querySelector('#composer-background').append(quota)}""")
            assert_local(clip(305,148,215,100))
            setcss("quota.style.left='335px'")
            assert compare(clip(305,146,182,50),False),"stale mask after movement"
            assert_local(clip(524,146,110,50))
            setcss("quota.remove()")
            assert compare(clip(524,146,110,50),False)
            # Non-modal dialogs do not obscure the entire page.
            setcss("""()=>{const n=document.createElement('dialog');n.id='small';n.style.cssText='position:fixed;margin:0;left:98px;top:146px;width:332px;height:185px;background:white';
                          document.body.append(n);n.show()}""")
            assert_local(clip(119,161,280,111))
            setcss("document.querySelector('#small').close()")
            assert compare(left,False)
            # Footprints and waves occupy a thin band OUTSIDE the input. A tooltip
            # can cross that band without overlapping the input element at all.
            below=clip(270,319,100,9)
            assert compare(below,False),"fixture must include the bird's footprints"
            setcss("""()=>{quota.setAttribute("role","tooltip");
                  quota.style.cssText="position:fixed;left:250px;top:317px;width:160px;height:68px;z-index:90;pointer-events:none";
                  document.body.append(quota)}""")
            assert_local(below)
            setcss("quota.remove()")
            assert compare(below,False),"footprints did not come back"
            # Exercise the actual farm and put a menu precisely over the crops.
            worker.evaluate("""chrome.storage.local.set({prefs:{theme:'snow',density:100,level:100,opacity:100,
                interactive:true,corners:true,color:'',speed:100,pasture:true,crop:2,prop:1,planted:Date.now()-90000000}})""")
            page.wait_for_timeout(210)
            crop=clip(225,125,122,56)
            assert compare(crop,False)
            setcss("""()=>{quota.setAttribute("role","menu");
                   quota.style.cssText="position:fixed;left:191px;top:104px;width:193px;height:124px;z-index:90";
                   document.body.append(quota)}""")
            assert_local(crop)
            setcss("quota.remove()")
            assert compare(crop,False)
            assert not errors,errors
            print("OK popup coverage, hit area restored, multiple masks, menu, hover, dialog at",scale,flush=True)
        finally:ctx.close()
for dpi in ([1] if old else [1,1.5]):run(dpi)
