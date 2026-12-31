#!/usr/bin/env node
import { chromium } from "playwright";
import { mkdir, readFile } from "node:fs/promises";
import { resolve } from "node:path";
import { pathToFileURL } from "node:url";

const root = resolve(process.cwd());
const output = resolve(root, "artifacts/visual-regression/ventusample-8k-uhd.png");
const html = pathToFileURL(resolve(root, "control-center/index.html")).href;
const browser = await chromium.launch({ headless: true });
let exitCode = 0;

try {
  const context = await browser.newContext({
    viewport: { width: 2560, height: 1440 },
    deviceScaleFactor: 3,
    colorScheme: "dark",
    reducedMotion: "reduce"
  });
  const page = await context.newPage();
  await page.goto(html, { waitUntil: "networkidle" });
  await page.evaluate(async () => {
    await document.fonts.ready;
    await new Promise((done) => requestAnimationFrame(() => requestAnimationFrame(done)));
  });
  const metrics = await page.evaluate(() => ({
    devicePixelRatio: window.devicePixelRatio,
    viewport: { width: window.innerWidth, height: window.innerHeight },
    documentWidth: document.documentElement.scrollWidth
  }));
  if (metrics.devicePixelRatio !== 3) {
    throw new Error("Expected devicePixelRatio 3, received " + metrics.devicePixelRatio);
  }
  if (metrics.documentWidth > metrics.viewport.width) {
    throw new Error("8K capture viewport has horizontal overflow.");
  }

  await mkdir(resolve(root, "artifacts/visual-regression"), { recursive: true });
  await page.screenshot({ path: output, fullPage: false, animations: "disabled" });
  const imageHeader = await readFile(output);
  const width = imageHeader.readUInt32BE(16);
  const height = imageHeader.readUInt32BE(20);
  if (width !== 7680 || height !== 4320) {
    throw new Error("Saved 8K screenshot is not exactly 7680x4320 pixels.");
  }
  console.log(JSON.stringify({
    preset: "8k-uhd",
    devicePixelRatio: metrics.devicePixelRatio,
    viewport: metrics.viewport,
    screenshot: output,
    width,
    height
  }, null, 2));
  await context.close();
} catch (error) {
  console.error(error);
  exitCode = 1;
} finally {
  await browser.close();
}
process.exitCode = exitCode;
