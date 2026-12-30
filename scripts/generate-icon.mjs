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
  ihdr[8] = 8; // bit depth
  ihdr[9] = 6; // RGBA
  ihdr[10] = 0;
  ihdr[11] = 0;
  ihdr[12] = 0;

  const stride = width * 4;
  const raw = Buffer.alloc((stride + 1) * height);
  for (let y = 0; y < height; y++) {
    raw[y * (stride + 1)] = 0; // filter None
    rgba.copy(raw, y * (stride + 1) + 1, y * stride, (y + 1) * stride);
  }
  const idat = zlib.deflateSync(raw, { level: 9 });
  return Buffer.concat([sig, pngChunk('IHDR', ihdr), pngChunk('IDAT', idat), pngChunk('IEND', Buffer.alloc(0))]);
}

function blendPixel(buf, w, h, x, y, r, g, b, a = 1) {
  if (x < 0 || y < 0 || x >= w || y >= h || a <= 0) return;
  const idx = (y * w + x) * 4;
  const sa = Math.min(1, Math.max(0, a));
  const da = buf[idx + 3] / 255;
  const oa = sa + da * (1 - sa);
  if (oa <= 0) return;
  buf[idx] = Math.round((r * sa + buf[idx] * da * (1 - sa)) / oa);
  buf[idx + 1] = Math.round((g * sa + buf[idx + 1] * da * (1 - sa)) / oa);
  buf[idx + 2] = Math.round((b * sa + buf[idx + 2] * da * (1 - sa)) / oa);
  buf[idx + 3] = Math.round(oa * 255);
}

function drawRoundedRect(buf, w, h, x0, y0, rw, rh, rad, colorFn) {
  for (let y = Math.floor(y0); y < Math.ceil(y0 + rh); y++) {
    for (let x = Math.floor(x0); x < Math.ceil(x0 + rw); x++) {
      const cx = Math.min(Math.max(x + 0.5, x0 + rad), x0 + rw - rad);
      const cy = Math.min(Math.max(y + 0.5, y0 + rad), y0 + rh - rad);
      const dist = Math.hypot(x + 0.5 - cx, y + 0.5 - cy);
      if (dist <= rad + 0.5) {
        const cov = Math.min(1, Math.max(0, rad + 0.5 - dist));
        const [r, g, b, a] = colorFn(x, y);
        blendPixel(buf, w, h, x, y, r, g, b, a * cov);
      }
    }
  }
}

function renderIcon(size) {
  const buf = Buffer.alloc(size * size * 4, 0);
  const s = size / 256;

  // Soft drop shadow
  drawRoundedRect(buf, size, size, 24 * s, 26 * s, 208 * s, 212 * s, 36 * s, () => [0, 0, 0, 0.22]);

  // Iconic fresh green Notepad++ style background
  drawRoundedRect(buf, size, size, 20 * s, 16 * s, 212 * s, 212 * s, 36 * s, (_x, y) => {
    const t = y / size;
    return [
      Math.round(115 + (68 - 115) * t),
      Math.round(212 + (168 - 212) * t),
      Math.round(62 + (36 - 62) * t),
      1,
    ];
  });

  // Subtle top glossy highlight
  drawRoundedRect(buf, size, size, 28 * s, 24 * s, 196 * s, 90 * s, 28 * s, (_x, y) => {
    const t = Math.max(0, 1 - y / (114 * s));
    return [255, 255, 255, 0.16 * t];
  });

  // Crisp notepad page inside
  drawRoundedRect(buf, size, size, 52 * s, 46 * s, 128 * s, 152 * s, 12 * s, () => [252, 253, 250, 1]);

  // Orange Notepad++ accent header bar on the page (clipped cleanly to page width)
  drawRoundedRect(buf, size, size, 52 * s, 46 * s, 128 * s, 26 * s, 12 * s, () => [255, 168, 48, 1]);
  drawRoundedRect(buf, size, size, 52 * s, 60 * s, 128 * s, 12 * s, 0, () => [255, 168, 48, 1]);

  // Ruled text lines on the page
  for (let i = 0; i < 4; i++) {
    const ly = (88 + i * 24) * s;
    const lw = (i === 3 ? 64 : 92) * s;
    drawRoundedRect(buf, size, size, 68 * s, ly, lw, 9 * s, 4 * s, () => [145, 162, 178, 0.85]);
  }

  // Diagonal pencil graphic
  for (let y = 0; y < size; y++) {
    for (let x = 0; x < size; x++) {
      // Transform into pencil local coordinates (centered near bottom-right, rotated -45 deg)
      const dx = (x + 0.5) / s - 168;
      const dy = (y + 0.5) / s - 134;
      const u = (dx * 0.7071 - dy * 0.7071); // along pencil
      const v = (dx * 0.7071 + dy * 0.7071); // across pencil

      // Body: u in [-54, 48], |v| <= 16
      if (u >= -54 && u <= 48 && Math.abs(v) <= 16.5) {
        const edge = Math.min(1, 16.5 - Math.abs(v));
        if (u > 32) {
          // Pink eraser
          blendPixel(buf, size, size, x, y, 224, 96, 102, edge);
        } else if (u > 20) {
          // Metal ferrule
          const shade = v < 0 ? 225 : 185;
          blendPixel(buf, size, size, x, y, shade, shade, shade + 6, edge);
        } else {
          // Classic yellow pencil body with subtle shading
          if (v < -5) blendPixel(buf, size, size, x, y, 255, 220, 72, edge);
          else if (v < 5) blendPixel(buf, size, size, x, y, 245, 190, 32, edge);
          else blendPixel(buf, size, size, x, y, 214, 152, 18, edge);
        }
      } else if (u >= -84 && u < -54) {
        // Wood cone tapering to tip
        const t = (u + 84) / 30; // 0 at tip, 1 at base
        const halfW = 16.5 * t;
        if (Math.abs(v) <= halfW) {
          const edge = Math.min(1, halfW - Math.abs(v));
          if (t < 0.36) {
            blendPixel(buf, size, size, x, y, 42, 42, 46, edge);
          } else {
            blendPixel(buf, size, size, x, y, 232, 196, 148, edge);
          }
        }
      }
    }
  }

  return encodePng(size, size, buf);
}

function buildIco(pngBuffers) {
  const count = pngBuffers.length;
  const header = Buffer.alloc(6);
  header.writeUInt16LE(0, 0); // reserved
  header.writeUInt16LE(1, 2); // icon type
  header.writeUInt16LE(count, 4);

  let offset = 6 + count * 16;
  const entries = [];
  for (const { size, data } of pngBuffers) {
    const entry = Buffer.alloc(16);
    entry[0] = size >= 256 ? 0 : size;
    entry[1] = size >= 256 ? 0 : size;
    entry[2] = 0; // palette
    entry[3] = 0; // reserved
    entry.writeUInt16LE(1, 4); // planes
    entry.writeUInt16LE(32, 6); // bpp
    entry.writeUInt32LE(data.length, 8);
    entry.writeUInt32LE(offset, 12);
    entries.push(entry);
    offset += data.length;
  }

  return Buffer.concat([header, ...entries, ...pngBuffers.map((p) => p.data)]);
}

const sizes = [16, 32, 48, 64, 128, 256];
const pngs = sizes.map((size) => ({ size, data: renderIcon(size) }));
fs.writeFileSync(path.join(outDir, 'icon.png'), pngs[pngs.length - 1].data);
fs.writeFileSync(path.join(outDir, 'icon.ico'), buildIco(pngs));
console.log('Generated build/icon.png and build/icon.ico successfully.');
