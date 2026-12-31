"""Optional Playwright smoke test against a running disposable local server."""
import os
from playwright.sync_api import sync_playwright


with sync_playwright() as p:
    browser = p.chromium.launch(executable_path=os.getenv("CHROME_BIN"))
    page = browser.new_page(viewport={"width":360,"height":780},is_mobile=True,has_touch=True)
    page.goto("http://127.0.0.1:8787")
    page.locator("[data-op=register]").tap()
    page.locator("[data-op=create]").wait_for()
    assert page.evaluate("document.body.scrollWidth")<=360
    page.locator("[data-op=create]").tap()
    page.locator("#journal").wait_for()
    assert page.evaluate("document.body.scrollWidth")<=360
    page.locator('[data-op="move:2"]').first.tap()
    page.get_by_text("Turn 1",exact=False).first.wait_for()
    page.set_viewport_size({"width":1280,"height":820})
    page.keyboard.press("1")
    page.get_by_text("Turn 2",exact=False).first.wait_for()
    print(page.locator("small").first.inner_text())
    browser.close()
