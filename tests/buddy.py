"""Exercise actual isolated content scripts and menus without opening any live sites."""
from pathlib import Path
import json, sys, time
from playwright.sync_api import sync_playwright
if "--fixture-grants" not in sys.argv:sys.argv.append("--fixture-grants")
from web import root, extension, domains, fixture, dest

def run(scale):
    with sync_playwright() as pw:
        ctx=pw.chromium.launch_persistent_context(str(root/("friend-"+str(scale))),channel="chromium",headless=True,locale="zh-CN",
            viewport={"width":1060,"height":700},device_scale_factor=scale,
            args=["--disable-extensions-except="+str(extension),"--load-extension="+str(extension),"--disable-background-networking"])
        ctx.set_default_timeout(4800)
        def respond(r):
            for s in domains:
                if r.request.url=="https://"+s[1]+"/":
                    text=fixture(s).replace('rows="2"','placeholder="给 DeepSeek 发送消息" rows="2"').replace('body{background:#f5f7f8','body{background:#ffffff')
                    r.fulfill(status=200,content_type="text/html; charset=utf-8",body=text);return
            r.abort()
        ctx.route("https://**/*",respond)
        worker=ctx.service_workers[0] if ctx.service_workers else ctx.wait_for_event("serviceworker")
        extension_id=worker.url.split("/")[2]
        popup=ctx.new_page()
        errors=[]
        def listen(p):
            p.on("pageerror",lambda e:errors.append(str(e)))
            p.on("console",lambda v: print("browser error",v.text[:170]) if v.type=="error" else None)
        listen(popup)
        popup.goto("chrome-extension://"+extension_id+"/popup.html")
        popup.wait_for_selector("#name:not(:empty)")
        popup.select_option("#theme","snow")
        popup.locator("[data-tab=buddy]").click()
        assert not popup.is_checked("#petOn")
        popup.click("#petOn")
        popup.select_option("#petAct","wave")
        popup.wait_for_timeout(600)
        popup.locator("body").screenshot(path=dest/("extension-buddy-"+str(scale)+".png"))
        assert popup.locator("body").bounding_box()["height"]<=600
        assert popup.locator("#petAct option").count()==115
        popup.click("#chat")
        assert popup.locator("#life").is_visible()
        popup.locator("[data-tab=buddy]").click()
        def saved():return worker.evaluate("async()=> (await chrome.storage.local.get('buddy')).buddy")
        assert saved()["font"]==15 and saved()["size"]==124 and saved()["enabled"]
        def hit(page,x,y):return page.evaluate("xy=>!!document.elementFromPoint(...xy)?.hasAttribute('data-shiling')",[x,y])
        def until(predicate):
            for _ in range(45):
                if predicate():return
                page.wait_for_timeout(90)
            raise AssertionError("condition not met")
        for site in domains[::-1]:
            page=ctx.new_page();listen(page)
            page.goto("https://"+site[1]+"/")
            page.wait_for_selector("[data-shiling]",state="attached")
            page.wait_for_timeout(550)
            b=page.locator(".box").bounding_box()
            x=round(b["x"]+b["width"]*.81);y=b["y"]-28
            def snap(name,full=False):
                page.screenshot(path=dest/("web-buddy-"+name+"-"+str(scale)+".png"),
                    clip=None if full else dict(x=94,y=71,width=889,height=481))
            if site[0]=="deepseek":snap("idle")
            assert hit(page,x,y),(site[0],x,y)
            assert not hit(page,x,y+40)
            assert not hit(page,x-105,y)
            page.mouse.click(x,y)
            page.wait_for_timeout(430)
            if site[0]=="deepseek":snap("saying")
            page.mouse.click(x,y,button="right")
            page.wait_for_timeout(240)
            if site[0]=="deepseek":snap("menu",True)
            assert hit(page,x+34,y+36)
            # Within the closed shadow tree, each menu focuses the first item.
            for n in range(4):page.keyboard.press("ArrowDown")
            page.keyboard.press("Enter")
            page.wait_for_timeout(100)
            if site[0]=="deepseek":snap("font-menu",True)
            for n in range(4):page.keyboard.press("ArrowDown")
            page.keyboard.press("Enter")
            until(lambda:saved()["font"]==20)
            if site[0]=="deepseek":snap("font20")
            page.mouse.click(x,y,button="right")
            page.wait_for_timeout(100)
            for n in range(2):page.keyboard.press("ArrowDown")
            page.keyboard.press("Enter");page.keyboard.press("ArrowDown");page.keyboard.press("Enter")
            page.wait_for_timeout(130)
            if site[0]=="deepseek":snap("actions",True)
            page.keyboard.press("Escape")
            assert not hit(page,x+34,y+36)
            page.evaluate("""([x,y])=>{
                let n=document.createElement("div");n.id='cover';n.setAttribute('role','menu');
                n.style.cssText='position:fixed;z-index:1;left:'+(x-98)+'px;top:'+(y-70)+'px;width:218px;height:110px;background:white;border:1px solid #eee;border-radius:8px;pointer-events:none;';document.body.append(n);
            }""",[x,y])
            until(lambda:not hit(page,x,y))
            if site[0]=="deepseek":snap("hidden")
            page.evaluate("document.querySelector('#cover').remove()")
            until(lambda:hit(page,x,y))
            page.mouse.move(x,y);page.mouse.down()
            page.mouse.move(b["x"]+b["width"]*.19,y,steps=10);page.mouse.up()
            until(lambda:saved()["side"]<30)
            editor=page.locator("main textarea,main [contenteditable]").first
            editor.fill("本地测试文本，不应传送。")
            assert "本地测试文本" not in json.dumps(worker.evaluate("chrome.storage.local.get(null)"),ensure_ascii=False)
            page.evaluate("document.querySelector('.box').style.height='196px'")
            page.wait_for_timeout(150)
            assert not hit(page,b["x"]+100,b["y"]+35)
            assert page.locator("main button").evaluate("el=>{let b=el.getBoundingClientRect();return document.elementFromPoint(b.x+7,b.y+13)===el}")
            page.close()
            popup.bring_to_front()
            popup.select_option("#petSide","81")
            popup.select_option("#petFont","15");popup.wait_for_timeout(120)
            print("OK",scale,site[0],"menu, type, drag, occlusion, popup",flush=True)
        popup.select_option("#petSize","310");popup.select_option("#petFont","22")
        popup.emulate_media(color_scheme="dark");popup.wait_for_timeout(200)
        popup.locator("body").screenshot(path=dest/("extension-buddy-dark-"+str(scale)+".png"))
        page=ctx.new_page();listen(page)
        page.goto("https://chat.deepseek.com/")
        page.wait_for_selector("[data-shiling]",state="attached")
        page.wait_for_timeout(450);page.mouse.click(x,y-30);page.wait_for_timeout(450)
        snap("large")
        page.set_viewport_size({"width":520,"height":470});page.wait_for_timeout(400)
        snap("narrow",True)
        popup.bring_to_front();popup.click("#petOn");page.bring_to_front();page.wait_for_timeout(200)
        assert not hit(page,388,174)
        assert not errors,errors
        ctx.close()
if __name__=="__main__":
    for scale in [1,1.5]:run(scale)
