"""Playwright smoke test against a disposable server. Creates a fresh account."""
import os
from playwright.sync_api import sync_playwright


with sync_playwright() as p:
    browser = p.chromium.launch(executable_path=os.getenv("CHROME_BIN"))
    page = browser.new_page(viewport={"width":360,"height":780},is_mobile=True,has_touch=True)
    errors = []
    page.on("pageerror",lambda error: errors.append(str(error)))
    page.goto("http://127.0.0.1:8787")

    def tap(action):
        page.locator(f'[data-op="{action}"]:visible').first.tap()

    def turn(number):
        page.locator(".mast small").filter(has_text=f"Turn {number}").wait_for()
        assert page.evaluate("document.body.scrollWidth<=innerWidth")

    tap("register")
    page.locator("[data-op=create]").wait_for()
    assert page.evaluate("document.body.scrollWidth")<=360
    tap("create")
    turn(0)
    tap("tab:talk")
    tap("move:share")
    turn(1)
    tap("move:accept")
    turn(2)
    tap("tab:field")
    tap("move:4")
    turn(3)
    tap("tab:talk")
    tap("move:resolve")
    turn(4)
    tap("tab:pack")
    assert page.locator('[data-panel="pack"] .stats b').nth(1).inner_text()=="1"
    tap("tab:party")
    tap("move:clock")
    turn(5)
    tap("tab:field")
    page.set_viewport_size({"width":1280,"height":820})
    page.keyboard.press("1")
    turn(6)
    tap("tab:realm")
    tap("move:mediate")
    turn(7)
    tap("move:dawn")
    turn(8)
    tap("move:buy")
    turn(9)
    tap("move:recruit")
    turn(10)
    tap("move:warden")
    turn(11)
    tap("tab:talk")
    tap("tell")
    page.locator("#story").filter(has_text="offline").wait_for()
    assert page.locator("#build").inner_text()
    tap("tab:realm")
    assert "Under your command" in page.locator('[data-panel="realm"]').inner_text()
    assert not errors,errors
    print(page.locator(".mast small").inner_text())
    browser.close()
