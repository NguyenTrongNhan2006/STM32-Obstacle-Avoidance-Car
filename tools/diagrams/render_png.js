// Render SVG -> PNG (2x) bằng Playwright Chromium.
// Dùng: node tools/diagrams/render_png.js <file.svg> [<file.svg> ...]   (PNG ghi cạnh file SVG)
const { chromium } = require('playwright');
const fs = require('fs');
(async () => {
  const b = await chromium.launch();
  for (const f of process.argv.slice(2)) {
    const svg = fs.readFileSync(f, 'utf8');
    const m = svg.match(/width="(\d+)" height="(\d+)"/) || svg.match(/viewBox="0 0 (\d+) (\d+)"/);
    const [w, h] = [+m[1], +m[2]];
    const p = await b.newPage({ viewport: { width: w, height: h }, deviceScaleFactor: 2 });
    await p.setContent(`<body style="margin:0"><div style="width:${w}px">${svg}</div></body>`);
    await p.screenshot({ path: f.replace(/\.svg$/, '.png'), clip: { x: 0, y: 0, width: w, height: h } });
    await p.close();
  }
  await b.close();
})();
