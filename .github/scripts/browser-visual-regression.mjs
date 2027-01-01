import { chromium } from "playwright";
import { mkdir, readFile } from "node:fs/promises";
import { dirname, resolve } from "node:path";
import { fileURLToPath, pathToFileURL } from "node:url";

const scriptDirectory = dirname(fileURLToPath(import.meta.url));
const repositoryRoot = resolve(scriptDirectory, "../..");
const fixture = resolve(repositoryRoot, "tests/visual/layout-proof.html");
const output = resolve(repositoryRoot, "build/visual-regression/8k-uhd.png");

const browser = await chromium.launch({ headless: true });
try {
  const page = await browser.newPage({
    viewport: { width: 2560, height: 1440 },
    deviceScaleFactor: 3,
  });
  await page.goto(pathToFileURL(fixture).href, { waitUntil: "load" });
  await page.evaluate(async () => { await document.fonts.ready; return true; });
  const measurements = await page.evaluate(() => ({
    devicePixelRatio: window.devicePixelRatio,
    viewportWidth: window.innerWidth,
    viewportHeight: window.innerHeight,
    scrollWidth: document.documentElement.scrollWidth,
    clientWidth: document.documentElement.clientWidth,
    workspace: document.querySelector(".ui-16x9-workspace")?.getBoundingClientRect().toJSON(),
  }));
  if (measurements.devicePixelRatio !== 3) {
    throw new Error("8k-uhd capture requires devicePixelRatio 3.");
  }
  if (measurements.scrollWidth > measurements.clientWidth) {
    throw new Error("The 8k-uhd desktop fixture overflows horizontally.");
  }
  await mkdir(dirname(output), { recursive: true });
  await page.screenshot({ path: output, fullPage: false });
  const imageHeader = await readFile(output);
  const width = imageHeader.readUInt32BE(16);
  const height = imageHeader.readUInt32BE(20);
  if (width !== 7680 || height !== 4320) {
    throw new Error("Saved 8K screenshot is not exactly 7680x4320 pixels.");
  }
  console.log(JSON.stringify({
    profile: "8k-uhd",
    viewport: { width: 2560, height: 1440 },
    devicePixelRatio: measurements.devicePixelRatio,
    screenshot: output,
    pixels: { width, height },
    workspace: measurements.workspace,
  }, null, 2));
} finally {
  await browser.close();
}
