import fs from 'node:fs';
import path from 'node:path';
import zlib from 'node:zlib';
import { fileURLToPath } from 'node:url';

const __dirname = path.dirname(fileURLToPath(import.meta.url));
const outDir = path.resolve(__dirname, '..', 'resources');
fs.mkdirSync(outDir, { recursive: true });

function crc32(buf) {
  let c = 0xffffffff;
  for (let i = 0; i < buf.length; i++) {
    c ^= buf[i];
    for (let k = 0; k < 8; k++) {
      c = c & 1 ? 0xedb88320 ^ (c >>> 1) : c >>> 1;
    }
  }
  return (c ^ 0xffffffff) >>> 0;
}

function pngChunk(type, data) {
  const len = Buffer.alloc(4);
  len.writeUInt32BE(data.length, 0);
  const typeBuf = Buffer.from(type, 'ascii');
  const crcBuf = Buffer.alloc(4);
  crcBuf.writeUInt32BE(crc32(Buffer.concat([typeBuf, data])), 0);
  return Buffer.concat([len, typeBuf, data, crcBuf]);
}

function encodePng(width, height, rgba) {
  const sig = Buffer.from([137, 80, 78, 71, 13, 10, 26, 10]);
  const ihdr = Buffer.alloc(13);
  ihdr.writeUInt32BE(width, 0);
  ihdr.writeUInt32BE(height, 4);
  ihdr[8] = 8;
  ihdr[9] = 6;
  const stride = width * 4;
  const raw = Buffer.alloc((stride + 1) * height);
  for (let y = 0; y < height; y++) {
    raw[y * (stride + 1)] = 0;
    rgba.copy(raw, y * (stride + 1) + 1, y * stride, (y + 1) * stride);
  }
  const idat = zlib.deflateSync(raw, { level: 9 });
  return Buffer.concat([sig, pngChunk('IHDR', ihdr), pngChunk('IDAT', idat), pngChunk('IEND', Buffer.alloc(0))]);
}

function clamp(v, lo = 0, hi = 1) {
  return v < lo ? lo : v > hi ? hi : v;
}

function smoothstep(edge0, edge1, x) {
  const t = clamp((x - edge0) / (edge1 - edge0));
  return t * t * (3 - 2 * t);
}

/** Signed distance to rounded rectangle centered at (cx, cy) with half-size (hw, hh) and radius r */
function sdRoundedBox(px, py, cx, cy, hw, hh, r) {
  const qx = Math.abs(px - cx) - hw + r;
  const qy = Math.abs(py - cy) - hh + r;
  const ox = Math.max(qx, 0);
  const oy = Math.max(qy, 0);
  return Math.hypot(ox, oy) + Math.min(Math.max(qx, qy), 0) - r;
}

function blend(dst, idx, r, g, b, a) {
  const sa = clamp(a);
  if (sa <= 0) return;
  const da = dst[idx + 3] / 255;
  const oa = sa + da * (1 - sa);
  if (oa <= 0) return;
  dst[idx] = Math.round((r * sa + dst[idx] * da * (1 - sa)) / oa);
  dst[idx + 1] = Math.round((g * sa + dst[idx + 1] * da * (1 - sa)) / oa);
  dst[idx + 2] = Math.round((b * sa + dst[idx + 2] * da * (1 - sa)) / oa);
  dst[idx + 3] = Math.round(oa * 255);
}

function renderIcon(size) {
  // Coordinates normalized in 0..256 logical space
  const buf = Buffer.alloc(size * size * 4, 0);
  const aa = Math.max(0.45, 256 / size * 0.65);

  const cov = (sd) => clamp(0.5 - sd / aa);

  for (let py = 0; py < size; py++) {
    const y = ((py + 0.5) / size) * 256;
    for (let px = 0; px < size; px++) {
      const x = ((px + 0.5) / size) * 256;
      const idx = (py * size + px) * 4;

      // 1. Soft grounding drop shadow beneath squircle
      const sdShadow = sdRoundedBox(x, y, 128, 134, 108, 108, 52);
      if (sdShadow < 18) {
        const sh = (1 - smoothstep(-6, 18, sdShadow)) * 0.24;
        blend(buf, idx, 10, 22, 48, sh);
      }

      // 2. Main modern royal-blue -> teal-cyan gradient squircle
      const sdBase = sdRoundedBox(x, y, 128, 126, 108, 108, 52);
      const baseAlpha = cov(sdBase);
      if (baseAlpha > 0) {
        const t = clamp((x * 0.55 + y * 0.75) / 310);
        // Deep royal indigo-blue -> crisp vibrant teal
        let r = 27 + (14 - 27) * t;
        let g = 79 + (165 - 79) * t;
        let b = 201 + (179 - 201) * t;

        // Subtle radial glow from top-left
        const glow = Math.max(0, 1 - Math.hypot(x - 84, y - 62) / 165);
        r += glow * 26;
        g += glow * 42;
        b += glow * 34;

        // Subtle lower depth vignette
        const low = smoothstep(140, 240, y) * 0.14;
        r *= 1 - low;
        g *= 1 - low;
        b *= 1 - low;

        // Crisp inner glass border highlight
        if (sdBase > -3.5) {
          const rim = smoothstep(-3.5, -0.5, sdBase) * (1 - smoothstep(190, 236, y) * 0.6);
          r = r + (255 - r) * rim * 0.34;
          g = g + (255 - g) * rim * 0.34;
          b = b + (255 - b) * rim * 0.34;
        }

        blend(buf, idx, clamp(r, 0, 255), clamp(g, 0, 255), clamp(b, 0, 255), baseAlpha);
      }

      // 3. Soft shadow under the document sheet
      const sdDocShadow = sdRoundedBox(x, y, 114, 130, 62, 74, 16);
      if (sdDocShadow < 16) {
        const ds = (1 - smoothstep(-2, 16, sdDocShadow)) * 0.28;
        blend(buf, idx, 8, 28, 60, ds);
      }

      // 4. Clean white document sheet with subtle folded top-right corner
      const sdDoc = sdRoundedBox(x, y, 112, 123, 62, 74, 16);
      const docAlpha = cov(sdDoc);
      if (docAlpha > 0) {
        // Clip top-right fold triangle: x + (256 - y) > ... -> line from (142, 49) to (174, 81)
        const foldCut = (x - 142) - (y - 49);
        const isMainPage = foldCut <= 0;
        if (isMainPage) {
          const pt = clamp((y - 49) / 148);
          let pr = 255 - pt * 11;
          let pg = 255 - pt * 8;
          let pb = 255 - pt * 3;
          blend(buf, idx, pr, pg, pb, docAlpha);

          // Warm amber-orange top accent stripe (clipped cleanly to page shape)
          if (y < 76) {
            const stripeCov = cov(y - 74) * docAlpha;
            const st = clamp((x - 50) / 124);
            const sr = 255;
            const sg = 148 + (182 - 148) * st;
            const sb = 40 + (62 - 40) * st;
            blend(buf, idx, sr, sg, sb, stripeCov);
          }

          // Fold crease shadow strictly beneath the bottom-left edge of the corner flap
          if (x > 134 && y < 94) {
            const dRight = Math.max(0, 142 - x);
            const dBelow = Math.max(0, y - 81);
            const distFromFlap = Math.hypot(dRight, dBelow);
            if (distFromFlap < 12) {
              blend(buf, idx, 24, 58, 98, (1 - smoothstep(0, 12, distFromFlap)) * 0.14 * docAlpha);
            }
          }

          // Crisp minimalist code lines on the sheet (syntax-inspired hues!)
          const lines = [
            { y: 98, x0: 68, w: 30, col: [29, 111, 216] },
            { y: 98, x0: 104, w: 46, col: [148, 163, 184] },
            { y: 120, x0: 68, w: 72, col: [100, 116, 139] },
            { y: 142, x0: 68, w: 44, col: [13, 148, 136] },
            { y: 164, x0: 68, w: 58, col: [148, 163, 184] },
          ];
          for (const ln of lines) {
            const sdl = sdRoundedBox(x, y, ln.x0 + ln.w / 2, ln.y, ln.w / 2, 5.2, 5.2);
            const lc = cov(sdl) * docAlpha;
            if (lc > 0) blend(buf, idx, ln.col[0], ln.col[1], ln.col[2], lc);
          }
        }
      }

      // 4b. Folded corner flap triangle (soft light blue-gray)
      const sdFlap = sdRoundedBox(x, y, 158, 65, 16, 16, 5);
      const inFlapTri = (x >= 142 && y <= 81 && (x - 142) - (y - 49) <= 0);
      // Actually bottom-left half of square [142,174]x[49,81] sits inside the fold
      if (inFlapTri && cov(sdFlap) > 0) {
        blend(buf, idx, 219, 234, 254, cov(sdFlap) * docAlpha);
      }

      // 5. Distinctive modern bottom-right circular "+-" badge (warm amber -> coral gradient)
      const bx = 180;
      const by = 176;
      const br = 44;
      const sdBadgeShadow = Math.hypot(x - bx, y - (by + 6)) - br;
      if (sdBadgeShadow < 12) {
        blend(buf, idx, 6, 18, 42, (1 - smoothstep(-2, 12, sdBadgeShadow)) * 0.34);
      }

      // White crisp halo ring separating badge from page/background
      const sdHalo = Math.hypot(x - bx, y - by) - (br + 5.5);
      const haloCov = cov(sdHalo);
      if (haloCov > 0) {
        blend(buf, idx, 255, 255, 255, haloCov * 0.96);
      }

      const sdBadge = Math.hypot(x - bx, y - by) - br;
      const badgeCov = cov(sdBadge);
      if (badgeCov > 0) {
        const bt = clamp(((x - (bx - br)) * 0.5 + (y - (by - br)) * 0.8) / (br * 2.2));
        const bgr = 255 - bt * 14;
        const bgg = 158 - bt * 68;
        const bgb = 34 + bt * 30;
        blend(buf, idx, bgr, bgg, bgb, badgeCov);

        // Bold crisp white "+-" glyph inside badge (legible even at 16px!)
        const sdPlusH = sdRoundedBox(x, y, bx, by - 8, 20, 5.5, 5.5);
        const sdPlusV = sdRoundedBox(x, y, bx, by - 8, 5.5, 20, 5.5);
        const sdMinus = sdRoundedBox(x, y, bx, by + 20, 20, 5.5, 5.5);
        const glyphCov = Math.max(cov(sdPlusH), cov(sdPlusV), cov(sdMinus)) * badgeCov;
        if (glyphCov > 0) {
          blend(buf, idx, 255, 255, 255, glyphCov);
        }
      }
    }
  }

  return encodePng(size, size, buf);
}

function buildIco(pngBuffers) {
  const header = Buffer.alloc(6);
  header.writeUInt16LE(0, 0);
  header.writeUInt16LE(1, 2);
  header.writeUInt16LE(pngBuffers.length, 4);

  let offset = 6 + pngBuffers.length * 16;
  const entries = [];
  for (const { size, data } of pngBuffers) {
    const entry = Buffer.alloc(16);
    entry[0] = size >= 256 ? 0 : size;
    entry[1] = size >= 256 ? 0 : size;
    entry.writeUInt16LE(1, 4);
    entry.writeUInt16LE(32, 6);
    entry.writeUInt32LE(data.length, 8);
    entry.writeUInt32LE(offset, 12);
    entries.push(entry);
    offset += data.length;
  }
  return Buffer.concat([header, ...entries, ...pngBuffers.map((p) => p.data)]);
}

const sizes = [16, 24, 32, 48, 64, 128, 256];
const pngs = sizes.map((size) => ({ size, data: renderIcon(size) }));
fs.writeFileSync(path.join(outDir, 'icon.png'), pngs[pngs.length - 1].data);
fs.writeFileSync(path.join(outDir, 'icon.ico'), buildIco(pngs));
console.log('Generated modern resources/icon.png (256x256) and resources/icon.ico (multi-size).');
