"""Playwright smoke test against a disposable server. Creates a fresh account."""
import os
from playwright.sync_api import sync_playwright


with sync_playwright() as p:
    browser = p.chromium.launch(executable_path=os.getenv("CHROME_BIN"),args=["--enable-unsafe-swiftshader","--use-angle=swiftshader"])
    page = browser.new_page(viewport={"width":360,"height":780},is_mobile=True,has_touch=True)
    errors = []
    page.on("pageerror",lambda error: errors.append(str(error)))
    page.set_default_timeout(60000)
    page.emulate_media(reduced_motion="no-preference")
    page.on("console",lambda m: print(m.type,m.text[:250],flush=True))
    page.goto("http://127.0.0.1:8787")

    def tap(action):
        print("Input",action,flush=True)
        if action in ("tab:party","tab:talk","tab:pack","tab:realm"):
            page.locator('.dock [data-op="tab:menu"]').tap()
        page.locator(f'[data-op="{action}"]:visible').first.tap()

    def turn(number):
        page.locator(".mast small").filter(has_text=f"Turn {number}").wait_for()
        assert page.evaluate("document.body.scrollWidth<=innerWidth")

    tap("register")
    page.locator("[data-op=create]").wait_for()
    assert page.evaluate("document.body.scrollWidth")<=360
    tap("create")
    turn(0)
    tap("dimension")
    surface=page.locator(".worldCanvas[data-ready=true]")
    surface.wait_for()
    page.evaluate("""() => {
        const scene=BABYLON.Engine.LastCreatedScene;
        const rig=scene.skeletons[0];
        if(rig.bones.length<12)throw Error("Missing skeleton");
        scene.onAfterRenderObservable.add(()=>{
            if(Math.abs(rig.bones.find(b=>b.name==="thigh1").getRotation().x)>.01)
                document.querySelector(".worldCanvas").dataset.striding="yes";
        });
    }""")
    assert page.evaluate("""() => {
        const floor=BABYLON.Engine.LastCreatedScene.getMeshByName("district");
        return floor.material.emissiveTexture.isReady()
            && floor.material.emissiveTexture.name===landscape(state).port.art
            && document.querySelector(".worldCanvas").dataset.landscape===String(landscape(state).seed);
    }""")
    if os.getenv("CAPTURE"):
        page.screenshot(path=os.environ["CAPTURE"]+".quay.png")
    page.keyboard.press("ArrowDown")
    page.locator('[data-striding="yes"]').wait_for()
    turn(0)
    page.locator('.personTag[data-op="resident"]').tap(force=True)
    page.locator("#resident[open]").wait_for()
    tap("topic:work")
    assert page.evaluate("state.routine.task") in page.locator("#resident .answer").inner_text()
    tap("dismiss")
    page.locator(".wayfinder").tap()
    page.locator('[data-zone="camp"]').wait_for(timeout=100000)
    turn(0)
    tap("focus")
    page.locator('[data-zone="quay"]').wait_for(timeout=100000)
    turn(0)
    if os.getenv("CAPTURE"):
        page.screenshot(path=os.environ["CAPTURE"])
    tap("move:story_bridge")
    turn(1)
    tap("move:story_fight")
    turn(2)
    page.locator(".spanScene .worldCanvas[data-ready=true]").wait_for()
    tap("move:story_right")
    turn(3)
    tap("move:story_drop")
    turn(4)
    page.locator('.spanScene .worldCanvas[data-beat="settled"]').wait_for()
    assert "Cargo smashed" in page.locator(".duelReceipt").inner_text()
    assert page.evaluate("state.chapter.trap && !state.chapter.options.story_drop")
    if os.getenv("CAPTURE"):
        page.screenshot(path=os.environ["CAPTURE"]+".battle.png")
    tap("dimension")
    page.locator(".spanScene canvas").wait_for()
    assert not page.locator(".worldCanvas").count()
    # Fallback remains interactive after the renderer is disposed.
    tap("move:story_retreat")
    turn(5)
    page.locator(".plate canvas").wait_for()
    assert not errors,errors
    browser.close()
    print("WebGL and 2D fallback passed")
