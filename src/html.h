#pragma once

const char HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>ESPHand</title>
  <style>
    *, *::before, *::after { box-sizing: border-box; margin: 0; padding: 0; }
    body {
      font-family: -apple-system, BlinkMacSystemFont, 'Helvetica Neue', Arial, sans-serif;
      background: #f2f2f7;
      min-height: 100vh;
      display: flex; flex-direction: column;
      align-items: center; justify-content: center;
      gap: 20px; padding: 32px 16px;
      -webkit-font-smoothing: antialiased;
    }
    .wordmark {
      font-size: 11px; font-weight: 600;
      letter-spacing: 0.14em; text-transform: uppercase; color: #aeaeb2;
    }
    .card {
      background: #fff; border-radius: 28px;
      padding: 36px 40px 32px;
      box-shadow: 0 1px 3px rgba(0,0,0,0.04), 0 6px 24px rgba(0,0,0,0.06);
      display: flex; flex-direction: column; align-items: center; gap: 24px;
      width: 420px;
    }
    .header {
      width: 100%; display: flex; justify-content: space-between; align-items: center;
    }
    .label {
      font-size: 12px; font-weight: 600;
      letter-spacing: 0.08em; text-transform: uppercase; color: #aeaeb2;
    }
    .status { display: flex; align-items: center; gap: 5px; font-size: 12px; color: #aeaeb2; }
    .dot { width: 6px; height: 6px; border-radius: 50%; background: #d1d1d6; transition: background 0.5s; }
    .dot.live { background: #34c759; }
    canvas { border-radius: 16px; background: #f8f8fc; display: block; }
    .imu-status { font-size: 13px; color: #aeaeb2; min-height: 18px; }
    .euler {
      width: 100%; display: grid; grid-template-columns: 1fr 1fr 1fr;
      gap: 8px; text-align: center;
    }
    .euler-axis {
      font-size: 10px; font-weight: 600;
      letter-spacing: 0.08em; text-transform: uppercase; color: #c7c7cc; margin-bottom: 4px;
    }
    .euler-val {
      font-size: 22px; font-weight: 200; color: #1c1c1e;
      font-variant-numeric: tabular-nums; letter-spacing: -0.02em;
    }
    .euler-unit { font-size: 12px; color: #aeaeb2; }
  </style>
</head>
<body>
<span class="wordmark">ESPHand</span>
<div class="card">
  <div class="header">
    <span class="label">Orientation</span>
    <div class="status">
      <div class="dot" id="dot"></div>
      <span id="status-text">Connecting</span>
    </div>
  </div>

  <canvas id="cnv" width="340" height="300"></canvas>

  <div class="imu-status" id="imu-msg">Waiting for IMU&hellip;</div>

  <div class="euler">
    <div>
      <div class="euler-axis">Roll</div>
      <div class="euler-val"><span id="roll">&mdash;</span><span class="euler-unit">&deg;</span></div>
    </div>
    <div>
      <div class="euler-axis">Pitch</div>
      <div class="euler-val"><span id="pitch">&mdash;</span><span class="euler-unit">&deg;</span></div>
    </div>
    <div>
      <div class="euler-axis">Yaw</div>
      <div class="euler-val"><span id="yaw">&mdash;</span><span class="euler-unit">&deg;</span></div>
    </div>
  </div>
</div>

<script>
// ── Pure-canvas 3D renderer — no external libraries ───────────────────────────
const cnv = document.getElementById('cnv');
const ctx = cnv.getContext('2d');
const CW = cnv.width, CH = cnv.height;

// Box half-extents (arbitrary units)
const BW = 1.7, BH = 0.07, BD = 1.05;

// 8 vertices
const VERTS = [
  [-BW,-BH,-BD], [ BW,-BH,-BD], [ BW, BH,-BD], [-BW, BH,-BD],
  [-BW,-BH, BD], [ BW,-BH, BD], [ BW, BH, BD], [-BW, BH, BD],
];

// 6 faces: vertex indices (CCW outward winding) + RGB color
const FACES = [
  { v:[4,5,6,7], c:[26, 34, 54]   },   // front  +Z
  { v:[3,2,1,0], c:[26, 34, 54]   },   // back   -Z
  { v:[3,7,6,2], c:[88, 86, 214]  },   // top    +Y  (accent)
  { v:[0,1,5,4], c:[14, 21, 32]   },   // bottom -Y
  { v:[2,6,5,1], c:[34, 48, 80]   },   // right  +X
  { v:[7,3,0,4], c:[34, 48, 80]   },   // left   -X
];

// Perspective camera
const Z_EYE = 5.5, FOCAL = 290;
const CX = CW / 2, CY = CH / 2 + 8;

function project([x, y, z]) {
  const d = Z_EYE - z;
  return [CX + x * FOCAL / d, CY - y * FOCAL / d];
}

// Quaternion math
function qmul([w1,x1,y1,z1], [w2,x2,y2,z2]) {
  return [
    w1*w2 - x1*x2 - y1*y2 - z1*z2,
    w1*x2 + x1*w2 + y1*z2 - z1*y2,
    w1*y2 - x1*z2 + y1*w2 + z1*x2,
    w1*z2 + x1*y2 - y1*x2 + z1*w2,
  ];
}

function qrot([w,x,y,z], [vx,vy,vz]) {
  const tw=-x*vx-y*vy-z*vz, tx=w*vx+y*vz-z*vy,
        ty=w*vy-x*vz+z*vx,  tz=w*vz+x*vy-y*vx;
  return [
    -tw*x + tx*w - ty*z + tz*y,
    -tw*y + tx*z + ty*w - tz*x,
    -tw*z - tx*y + ty*x + tz*w,
  ];
}

function qslerp(a, b, t) {
  let d = a[0]*b[0]+a[1]*b[1]+a[2]*b[2]+a[3]*b[3];
  if (d < 0) { b = b.map(v => -v); d = -d; }
  if (d > 0.9999) {
    const r = a.map((v,i) => v + t*(b[i]-v));
    const len = Math.hypot(...r);
    return r.map(v => v/len);
  }
  const th = Math.acos(d), s = Math.sin(th);
  return a.map((v,i) => (Math.sin((1-t)*th)/s)*v + (Math.sin(t*th)/s)*b[i]);
}

// Fixed camera tilt so we see board from slightly above
const TILT = [Math.cos(-0.22), Math.sin(-0.22), 0, 0];  // ~25° down

// Light direction (normalized)
const L = [0.4, 0.8, 0.5];
const ll = Math.hypot(...L);
L[0]/=ll; L[1]/=ll; L[2]/=ll;

let cur = [1,0,0,0], tgt = [1,0,0,0];

function render() {
  requestAnimationFrame(render);
  cur = qslerp(cur, tgt, 0.1);
  const q = qmul(TILT, cur);

  ctx.clearRect(0, 0, CW, CH);

  // Transform vertices
  const tv = VERTS.map(v => qrot(q, v));

  // Build face data
  const fd = FACES.map(f => {
    const p3 = f.v.map(i => tv[i]);
    const p2 = f.v.map(i => project(tv[i]));
    const avgZ = p3.reduce((s,p) => s + p[2], 0) / 4;

    // Face normal via cross product
    const e1 = p3[1].map((v,i) => v - p3[0][i]);
    const e2 = p3[2].map((v,i) => v - p3[0][i]);
    const n = [
      e1[1]*e2[2] - e1[2]*e2[1],
      e1[2]*e2[0] - e1[0]*e2[2],
      e1[0]*e2[1] - e1[1]*e2[0],
    ];
    const nl = Math.hypot(...n);
    const nn = n.map(v => v/nl);

    // Backface cull
    if (nn[2] <= 0) return null;

    // Lambertian lighting
    const diff   = Math.max(0, nn[0]*L[0] + nn[1]*L[1] + nn[2]*L[2]);
    const bright = 0.28 + 0.72 * diff;
    const [r,g,b] = f.c.map(v => Math.min(255, Math.round(v * bright)));

    return { p2, avgZ, color: `rgb(${r},${g},${b})` };
  }).filter(Boolean);

  // Painter's algorithm — back to front
  fd.sort((a,b) => a.avgZ - b.avgZ).forEach(f => {
    ctx.beginPath();
    ctx.moveTo(...f.p2[0]);
    f.p2.slice(1).forEach(p => ctx.lineTo(...p));
    ctx.closePath();
    ctx.fillStyle = f.color;
    ctx.fill();
  });
}

render();

// ── Euler angles ──────────────────────────────────────────────────────────────
const rollEl  = document.getElementById('roll');
const pitchEl = document.getElementById('pitch');
const yawEl   = document.getElementById('yaw');
const dotEl   = document.getElementById('dot');
const statEl  = document.getElementById('status-text');
const imuMsg  = document.getElementById('imu-msg');
let firstQuat = false;

function quatToEuler(w,x,y,z) {
  const sinr = 2*(w*x + y*z), cosr = 1 - 2*(x*x + y*y);
  const sinp = 2*(w*y - z*x);
  const siny = 2*(w*z + x*y), cosy = 1 - 2*(y*y + z*z);
  return [
    Math.atan2(sinr, cosr) * 180/Math.PI,
    Math.abs(sinp) >= 1 ? Math.sign(sinp)*90 : Math.asin(sinp)*180/Math.PI,
    Math.atan2(siny, cosy) * 180/Math.PI,
  ];
}

function updateQuat(w,x,y,z) {
  if (!firstQuat) { firstQuat = true; imuMsg.textContent = ''; }
  tgt = [w,x,y,z];
  const [roll,pitch,yaw] = quatToEuler(w,x,y,z);
  rollEl .textContent = roll .toFixed(1);
  pitchEl.textContent = pitch.toFixed(1);
  yawEl  .textContent = yaw  .toFixed(1);
}

// ── WebSocket ─────────────────────────────────────────────────────────────────
let ws;
function connect() {
  ws = new WebSocket('ws://' + location.hostname + '/ws');
  ws.onopen    = () => { dotEl.classList.add('live'); statEl.textContent = 'Live'; };
  ws.onmessage = e  => { const v = e.data.split(','); updateQuat(+v[0],+v[1],+v[2],+v[3]); };
  ws.onclose   = () => { dotEl.classList.remove('live'); statEl.textContent = 'Offline'; setTimeout(connect,2000); };
}
connect();
</script>
</body>
</html>
)rawliteral";
